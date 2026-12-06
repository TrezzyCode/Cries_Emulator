using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.Wpf;
class WebViewProbe {
 static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
 readonly Dictionary<string,object> report=new Dictionary<string,object>();
 readonly string assets,output; readonly Window window;readonly WebView2 browser;
 readonly Stopwatch clock=Stopwatch.StartNew();bool finishing;CoreWebView2Environment environment;
 WebViewProbe(string dir,string result){assets=Path.GetFullPath(dir);output=Path.GetFullPath(result);window=new Window{Width=960,Height=600,Left=-32000,Top=-32000,ShowInTaskbar=false,ShowActivated=false,WindowStyle=WindowStyle.None,Title="Cries isolated compatibility probe"};browser=new WebView2();window.Content=browser;window.Loaded+=async(s,e)=>{try{await Start();}catch(Exception ex){Fail(ex);}};}
 void Save(){File.WriteAllText(output,Json.Serialize(report));}
 void Fail(Exception error){if(finishing)return;finishing=true;report["success"]=false;report["error"]=error.ToString();Save();browser.Dispose();window.Close();}
 async Task Start(){
  report["scope"]="Offscreen owned compatibility fixture; no emulator injection or product UI deployment; timings are not game-FPS measurements";
  report["userDataFolderFresh"]=true;
  environment=await CoreWebView2Environment.CreateAsync(null,Path.Combine(Path.GetDirectoryName(output),"profile-"+Guid.NewGuid().ToString("N")));
  await browser.EnsureCoreWebView2Async(environment);report["webviewReadyMs"]=clock.Elapsed.TotalMilliseconds;report["browserVersion"]=environment.BrowserVersionString;
  var core=browser.CoreWebView2;core.Settings.AreDevToolsEnabled=false;core.Settings.AreDefaultContextMenusEnabled=false;
  core.NavigationStarting+=(s,e)=>{if(!e.Uri.StartsWith("https://cries-probe.invalid/",StringComparison.Ordinal))e.Cancel=true;};
  core.WebMessageReceived+=async(s,e)=>{try{
   if(e.Source!="https://cries-probe.invalid/index.html")throw new InvalidDataException("Unexpected probe message source");
   var data=Json.Deserialize<Dictionary<string,object>>(e.WebMessageAsJson);
   if(Equals(data["kind"],"ready")){report["reactReady"]=data;report["reactReadyMs"]=clock.Elapsed.TotalMilliseconds;core.PostWebMessageAsJson("{\"kind\":\"probe.request\",\"value\":73}");}
   else if(Equals(data["kind"],"ack")&&!finishing){
    if(Convert.ToInt32(data["value"])!=73||!Equals(data["domValue"],"73"))throw new InvalidDataException("React render/bridge acknowledgement mismatch");
    report["bridgeAck"]=data;report["bridgeRoundTripCompleteMs"]=clock.Elapsed.TotalMilliseconds;await Finish();
   }
  }catch(Exception error){Fail(error);}};
  core.SetVirtualHostNameToFolderMapping("cries-probe.invalid",assets,CoreWebView2HostResourceAccessKind.DenyCors);
  browser.Source=new Uri("https://cries-probe.invalid/index.html");
  await Task.Delay(20000);if(!finishing)Fail(new TimeoutException("Owned WebView2 probe did not complete"));
 }
 Dictionary<int,double> Cpu(){var values=new Dictionary<int,double>();foreach(var info in environment.GetProcessInfos()){try{using(var p=Process.GetProcessById(info.ProcessId))values[p.Id]=p.TotalProcessorTime.TotalMilliseconds;}catch{}}return values;}
 object Memory(){long working=0,privateBytes=0;int processes=0;foreach(var info in environment.GetProcessInfos()){try{using(var p=Process.GetProcessById(info.ProcessId)){working+=p.WorkingSet64;privateBytes+=p.PrivateMemorySize64;processes++;}}catch{}}return new{observedProcesses=processes,workingSetMiB=working/1048576d,privateMiB=privateBytes/1048576d};}
 static double Delta(Dictionary<int,double> before,Dictionary<int,double> after){double result=0;foreach(var p in after)if(before.ContainsKey(p.Key))result+=Math.Max(0,p.Value-before[p.Key]);return result;}
 async Task Finish(){
  finishing=true;
  try{
   report["memoryImmediatelyAfterReady"]=Memory();await Task.Delay(3000);report["settleDelayMs"]=3000;
   report["memoryBeforeSuspend"]=Memory();var before=Cpu();var sample=Stopwatch.StartNew();await Task.Delay(1000);report["idleSampleWallMs"]=sample.Elapsed.TotalMilliseconds;report["idleProcessCpuMs"]=Delta(before,Cpu());
   browser.Visibility=Visibility.Collapsed;await Task.Delay(250);report["suspended"]=await browser.CoreWebView2.TrySuspendAsync();await Task.Delay(3000);report["suspendSettleDelayMs"]=3000;
   before=Cpu();sample.Restart();await Task.Delay(1000);report["suspendedSampleWallMs"]=sample.Elapsed.TotalMilliseconds;report["suspendedProcessCpuMs"]=Delta(before,Cpu());report["memoryAfterSuspend"]=Memory();
   var children=environment.GetProcessInfos().Select(p=>p.ProcessId).ToArray();browser.Dispose();await Task.Delay(1200);
   int remaining=0;foreach(int pid in children){try{using(var child=Process.GetProcessById(pid))if(!child.HasExited)remaining++;}catch{}}
   report["observedBrowserProcessesRemainingAfterDispose1200ms"]=remaining;
   report["success"]=true;report["hostWorkingSetMiB"]=Process.GetCurrentProcess().WorkingSet64/1048576d;Save();
  }catch(Exception error){report["success"]=false;report["error"]=error.ToString();Save();}
  finally{browser.Dispose();window.Close();}
 }
 [STAThread]static int Main(string[] args){if(args.Length!=2)return 2;var app=new Application();var probe=new WebViewProbe(args[0],args[1]);app.DispatcherUnhandledException+=(s,e)=>{e.Handled=true;probe.Fail(e.Exception);};app.Run(probe.window);return probe.report.ContainsKey("success")&&Equals(probe.report["success"],true)?0:1;}
}
