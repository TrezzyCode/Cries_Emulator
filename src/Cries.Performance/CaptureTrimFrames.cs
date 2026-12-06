using System;
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Linq;
using System.Security.Principal;
using System.Web.Script.Serialization;
using Microsoft.Win32;
namespace Cries.Performance {
 internal static class CaptureTrimFrames {
  const string Root=@"D:\Cries.prj",Build="viewmodel-runtime-v1-rc25-upload-01";
  static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
  static object Read(string p){return Json.DeserializeObject(File.ReadAllText(p));}
  static System.Collections.Generic.Dictionary<string,object> Object(string p){return (System.Collections.Generic.Dictionary<string,object>)Read(p);}
  static void Save(string p,object v){string temp=p+".tmp";File.WriteAllText(temp,Json.Serialize(v));if(File.Exists(p))File.Replace(temp,p,null);else File.Move(temp,p);}
  static void Pin(string path,string hash){if(CaptureRender.Hash(path)!=hash)throw new InvalidDataException("Image mismatch: "+Path.GetFileName(path));}
  static int Main(string[] args){string folder=null;try{
   bool preflight=args.Length==1&&args[0]=="--preflight";if(args.Length>0&&!preflight)throw new ArgumentException("Unsupported arguments");
   var installed=Object(Path.Combine(Root,@"docs\viewmodel-runtime.json"));if((string)installed["status"]!="applied"||(string)installed["build"]!=Build)throw new InvalidOperationException("Expected installed RC25");
   string package=Path.Combine(Root,"build",Build);Pin(Path.Combine(package,"manifest.json"),(string)installed["manifestSha256"]);var manifest=Object(Path.Combine(package,"manifest.json"));
   var active=Object(Path.Combine(Root,@"inspect\viewmodel-runtime\active-session.json"));if((string)active["package"]!=package)throw new InvalidOperationException("Unexpected active runtime");int controller=Convert.ToInt32(active["controllerPid"]);
   using(var p=Process.GetProcessById(controller))Pin(p.MainModule.FileName,(string)manifest["controllerSha256"]);
   using(var mm=MemoryMappedFile.OpenExisting((string)active["channel"]+"-programs"))using(var v=mm.CreateViewAccessor())if(v.ReadUInt32(0)!=0x43565041||v.ReadUInt32(8)!=controller||v.ReadUInt64(40)!=0||v.ReadUInt64(48)!=0)throw new InvalidOperationException("An experiment is active or the actor differs");
   var latest=Object(Path.Combine(Root,@"inspect\viewmodel-runtime\latest-status.json"));var native=(System.Collections.Generic.Dictionary<string,object>)latest["native"];int engineId=Convert.ToInt32(native["Pid"]);if((string)latest["status"]!="running"||(string)latest["profileStatus"]!="Valid"||Convert.ToUInt32(native["Flags"])!=7)throw new InvalidOperationException("Renderer not ready");
   string tool=Path.Combine(Root,@".tools\presentmon\2.6.0\PresentMon.exe");Pin(tool,"B2A706BC6AD475749E3B7E3409263AA1E6906D45BDCF993F6DBC0F660188F1AF");
   string phaseScript=Path.Combine(Root,@"scripts\Measure-CriesTrimAB.ps1");Pin(phaseScript,TrimPhaseTrust.Sha256);
   using(var engine=Process.GetProcessById(engineId)){
    if(engine.ProcessName!="HD-Player"||!engine.Modules.Cast<ProcessModule>().Any(m=>String.Equals(m.FileName,@"C:\Program Files\BlueStacks_bgp64\opengl32.dll",StringComparison.OrdinalIgnoreCase)))throw new InvalidOperationException("Expected loaded native player");Pin(@"C:\Program Files\BlueStacks_bgp64\opengl32.dll",(string)manifest["dllSha256"]);
    if(preflight){Console.WriteLine("{\"status\":\"preflight-passed\",\"runtimeChanged\":false,\"requiresAdministratorForEtw\":true}");return 0;}
    if(!new WindowsPrincipal(WindowsIdentity.GetCurrent()).IsInRole(WindowsBuiltInRole.Administrator))throw new InvalidOperationException("Windows ETW permission requires elevation; emulator privilege is unchanged");
    bool created;using(var mutex=new System.Threading.Mutex(true,@"Local\CriesTrimFrameCapture",out created)){
     if(!created)throw new InvalidOperationException("Another trim capture is active");try{
      folder=Path.Combine(Root,@"inspect\performance","trim-ab-"+DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffZ"));Directory.CreateDirectory(folder);
      using(var registry=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var bs=registry.OpenSubKey(@"SOFTWARE\BlueStacks_bgp64",false)){
       var config=CaptureRender.ReadRenderConfig(bs);string csv=Path.Combine(folder,"frames.csv"),session="CriesTrimAB_"+Guid.NewGuid().ToString("N");
       var info=new ProcessStartInfo(tool,"--process_id "+engineId+" --output_file \""+csv+"\" --timed 58 --terminate_after_timed --no_console_stats --no_track_input --v1_metrics --qpc_time --session_name "+session){UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden,RedirectStandardOutput=true,RedirectStandardError=true};
       using(var capture=Process.Start(info)){
        var stdout=capture.StandardOutput.ReadToEndAsync();var stderr=capture.StandardError.ReadToEndAsync();
        Save(Path.Combine(Root,@"inspect\performance\trim-ab-current.json"),new{schema=1,status="capturing",folder=folder,controllerPid=controller,nativePid=engineId,nativeStartUtc=engine.StartTime.ToUniversalTime().ToString("o"),capturePid=capture.Id,captureSha256=CaptureRender.Hash(tool),qpcFrequency=Stopwatch.Frequency,build=Build,utc=DateTime.UtcNow.ToString("o")});
        Save(Path.Combine(folder,"capture.json"),new{schema=1,status="capturing",controllerPid=controller,nativePid=engineId,build=Build,qpcFrequency=Stopwatch.Frequency,configAtStart=config});
        Pin(phaseScript,TrimPhaseTrust.Sha256);
        var phaseInfo=new ProcessStartInfo(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows),@"System32\WindowsPowerShell\v1.0\powershell.exe"),"-NoProfile -ExecutionPolicy Bypass -File \""+phaseScript+"\" -WaitForCollectorSeconds 1"){UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden,RedirectStandardOutput=true,RedirectStandardError=true};
        using(var phase=Process.Start(phaseInfo)){
        var phaseOut=phase.StandardOutput.ReadToEndAsync();var phaseError=phase.StandardError.ReadToEndAsync();
        if(!capture.WaitForExit(65000)){var stop=new ProcessStartInfo(tool,"--session_name "+session+" --terminate_existing_session"){UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden};using(var cleanup=Process.Start(stop))cleanup.WaitForExit(3000);throw new TimeoutException("Only this capture's ETW session was asked to stop");}
        File.WriteAllText(Path.Combine(folder,"capture.log"),stdout.Result+stderr.Result);if(capture.ExitCode!=0)throw new InvalidOperationException("PresentMon capture failed; see capture.log");
        if(!phase.WaitForExit(1000)){File.WriteAllText(Path.Combine(folder,"abort.request"),"phase-timeout");throw new TimeoutException("Phase controller did not finish");}
        File.WriteAllText(Path.Combine(folder,"phase.log"),phaseOut.Result+phaseError.Result);if(phase.ExitCode!=0)throw new InvalidOperationException("Phase comparison failed; see phase.log");
        var end=CaptureRender.ReadRenderConfig(bs);bool stable=Json.Serialize(config)==Json.Serialize(end);Save(Path.Combine(folder,"capture.json"),new{schema=1,status=stable&&!engine.HasExited?"captured":"changed",nativePid=engineId,controllerPid=controller,build=Build,qpcFrequency=Stopwatch.Frequency,configAtStart=config,configAtEnd=end,configStable=stable,scope="Host presentation QPCs, not verified unique game frames",inputTracking=false});
        }
       }
      }
     }finally{mutex.ReleaseMutex();}
    }
   }return 0;
  }catch(Exception e){if(folder!=null)try{File.WriteAllText(Path.Combine(folder,"abort.request"),"collector-error");Save(Path.Combine(folder,"capture.json"),new{schema=1,status="error",error=e.Message});}catch{}else try{File.WriteAllText(Path.Combine(Root,@"inspect\performance\trim-ab-error.txt"),DateTime.UtcNow.ToString("o")+" "+e.Message);}catch{}return 1;}}
 }
}
