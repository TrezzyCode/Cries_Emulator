using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Web.Script.Serialization;
using Microsoft.Win32;

namespace Cries.Performance {
    internal static class CaptureRender {
        const string ToolHash="B2A706BC6AD475749E3B7E3409263AA1E6906D45BDCF993F6DBC0F660188F1AF";
        internal static string Hash(string path){using(var sha=SHA256.Create())using(var stream=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","");}
        internal static SortedDictionary<string,object> ReadRenderConfig(RegistryKey installed){
            using(var guests=installed.OpenSubKey("Guests",false)){
                var matches=new List<string>();
                foreach(string name in guests.GetSubKeyNames())using(var guest=guests.OpenSubKey(name,false)){
                    var abi=Regex.Matches((string)guest.GetValue("BootParameters", ""),@"(?:^|\s)abivalue=(\d+)(?=\s|$)");
                    if(abi.Count==1&&abi[0].Groups[1].Value=="7")matches.Add(name);
                }
                if(matches.Count!=1)throw new InvalidOperationException("Capture requires one unambiguous ABI-7 configuration.");
                using(var guest=guests.OpenSubKey(matches[0],false))
                using(var config=guest.OpenSubKey("Config",false))
                using(var frame=guest.OpenSubKey(@"FrameBuffer\0",false)){
                    var boot=Regex.Matches((string)guest.GetValue("BootParameters",""),@"(?:^|\s)GlMode=(\d+)(?=\s|$)");
                    int mode=(int)config.GetValue("GlMode",0);
                    if(boot.Count!=1||boot[0].Groups[1].Value!=mode.ToString())throw new InvalidOperationException("Render registry and boot mode differ.");
                    return new SortedDictionary<string,object>{
                        {"instance",matches[0]},{"engineMode",mode},{"graphicsRenderMode",config.GetValue("GlRenderMode")},
                        {"astcOption",guest.GetValue("ASTCOption")},{"guestWidth",frame.GetValue("GuestWidth")},{"guestHeight",frame.GetValue("GuestHeight")},
                        {"configuredFps",config.GetValue("FPS")},{"vcpus",config.GetValue("VCPUs")},{"memoryMB",guest.GetValue("Memory")}
                    };
                }
            }
        }
        static int Main(string[] args){
            string project=args.Length==1?Path.GetFullPath(args[0]):@"D:\Cries.prj";
            string folder=Path.Combine(project,"inspect","performance","render-"+DateTime.UtcNow.ToString("yyyyMMddTHHmmssZ")+"-"+Guid.NewGuid().ToString("N").Substring(0,6));
            try {
                Directory.CreateDirectory(folder);
                var principal=new WindowsPrincipal(WindowsIdentity.GetCurrent());
                if(!principal.IsInRole(WindowsBuiltInRole.Administrator))throw new InvalidOperationException("ETW capture requires an elevated launch. No system settings were changed.");
                string tool=Path.Combine(project,@".tools\presentmon\2.6.0\PresentMon.exe");
                if(Hash(tool)!=ToolHash)throw new InvalidOperationException("Official PresentMon release digest mismatch.");
                using(var registry=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))
                using(var installed=registry.OpenSubKey(@"SOFTWARE\BlueStacks_bgp64",false)){
                    if(installed==null||(string)installed.GetValue("Version")!="4.220.0.4001")throw new InvalidOperationException("Pinned BS4 installation not found.");
                    string expected=Path.GetFullPath(Path.Combine((string)installed.GetValue("InstallDir"),"HD-Player.exe"));
                    var engines=Process.GetProcessesByName("HD-Player");
                    try {
                        if(engines.Length!=1)throw new InvalidOperationException("Capture requires exactly one running emulator engine.");
                        var engine=engines[0];
                        if(!String.Equals(Path.GetFullPath(engine.MainModule.FileName),expected,StringComparison.OrdinalIgnoreCase))throw new InvalidOperationException("Running engine path does not match the installed base.");
                        var startConfig=ReadRenderConfig(installed);
                        var backendLibraries=engine.Modules.Cast<ProcessModule>().Where(m=>String.Equals(m.ModuleName,"libOpenglRender.dll",StringComparison.OrdinalIgnoreCase)||String.Equals(m.ModuleName,"HD-OpenGl-Native.dll",StringComparison.OrdinalIgnoreCase)).Select(m=>m.ModuleName).ToArray();
                        WriteStatus(folder,new {status="Capturing",helperVersion=2,processId=engine.Id,renderConfigAtStart=startConfig});
                        string csv=Path.Combine(folder,"engine-frames.csv");
                        string session="CriesRender_"+Guid.NewGuid().ToString("N");
                        var info=new ProcessStartInfo(tool,"--process_id "+engine.Id+" --output_file \""+csv+"\" --timed 20 --terminate_after_timed --no_console_stats --no_track_input --v1_metrics --session_name "+session){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true};
                        using(var capture=Process.Start(info)){
                            var stdout=capture.StandardOutput.ReadToEndAsync();var stderr=capture.StandardError.ReadToEndAsync();
                            if(!capture.WaitForExit(45000)){
                                // Stop only the uniquely named trace owned by this capture.
                                var cleanup=new ProcessStartInfo(tool,"--session_name "+session+" --terminate_existing_session"){UseShellExecute=false,CreateNoWindow=true};
                                using(var stop=Process.Start(cleanup))stop.WaitForExit(5000);
                                if(!capture.HasExited)capture.Kill();
                                throw new InvalidOperationException("Owned capture timed out and was stopped.");
                            }
                            File.WriteAllText(Path.Combine(folder,"capture.log"),stdout.Result+stderr.Result);
                            if(capture.ExitCode!=0)throw new InvalidOperationException("PresentMon exited with code "+capture.ExitCode+"; see local capture.log.");
                        }
                        int rows=File.Exists(csv)?Math.Max(0,File.ReadLines(csv).Count()-1):0;
                        if(rows==0)throw new InvalidOperationException("Capture completed without frame rows; no FPS result is established.");
                        var endConfig=ReadRenderConfig(installed);
                        bool stable=new JavaScriptSerializer().Serialize(startConfig)==new JavaScriptSerializer().Serialize(endConfig);
                        engine.Refresh();
                        WriteStatus(folder,new {status=stable&&!engine.HasExited?"Captured":"CapturedConfigurationOrProcessChanged",helperVersion=2,processId=engine.Id,engineSha256=Hash(expected),renderConfigAtStart=startConfig,renderConfigAtEnd=endConfig,renderConfigStable=stable,loadedBackendLibraries=backendLibraries,rows=rows,secondsRequested=20,metricScope="HD-Player frame presentation; not yet verified as unique game frames",windowsSettingsChanged=false,inputTracking=false});
                    }finally{foreach(var engine in engines)engine.Dispose();}
                }
                return 0;
            }catch(Exception e){try{Directory.CreateDirectory(folder);WriteStatus(folder,new {status="Failed",reason=e.Message,windowsSettingsChanged=false});}catch{}return 1;}
        }
        static void WriteStatus(string folder,object value){File.WriteAllText(Path.Combine(folder,"status.json"),new JavaScriptSerializer().Serialize(value));}
    }
}
