using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using Cries.BootWeb;
class StartupViewTests {
 static int passed,result;static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
 static void Check(bool value,string message){if(!value)throw new Exception(message);passed++;}
 static Dictionary<string,object> Read(string value){var first=Json.DeserializeObject(value);return first is string?Json.Deserialize<Dictionary<string,object>>((string)first):(Dictionary<string,object>)first;}
 static int Number(Dictionary<string,object> value,string key){object n;return value.TryGetValue(key,out n)&&n!=null?Convert.ToInt32(n):0;}
 [STAThread]static int Main(string[] args){
  var app=new Application();var window=new Window{Width=900,Height=590,Left=-32000,Top=-32000,WindowStartupLocation=WindowStartupLocation.Manual,WindowStyle=WindowStyle.None,ShowInTaskbar=false,ShowActivated=false};
  window.Loaded+=async(s,e)=>{try{
   Directory.CreateDirectory(args[2]);var view=new StartupView(args[0],new Border(),"Android_1",true,args[1]);window.Content=view;
   var first=await Task.WhenAny(view.Ready,Task.Delay(18000));Check(first==view.Ready&&view.Ready.Result,"Electric page not ready");
   await Task.Delay(1800);var a=Read(await view.Inspect());File.WriteAllText(Path.Combine(args[2],"initial-state.json"),Json.Serialize(a));await view.Capture(Path.Combine(args[2],"initial-state.png"));Check(!Convert.ToBoolean(a["failed"]),"WebGL logo fell back");Check(Number(a,"canvases")==1&&Number(a,"frames")>5,"No live electric canvas frames");
   await view.Capture(Path.Combine(args[2],"01-electric-loading.png"));int before=Number(Read(await view.Inspect()),"frames");var watch=Stopwatch.StartNew();await Task.Delay(1000);var b=Read(await view.Inspect());int delta=Number(b,"frames")-before;double observedRate=delta/watch.Elapsed.TotalSeconds;File.WriteAllText(Path.Combine(args[2],"frame-sample.json"),Json.Serialize(new{delta=delta,wallMilliseconds=watch.Elapsed.TotalMilliseconds,rate=observedRate}));Check(delta>0&&observedRate<=33,"Electric render cap exceeded or stalled");
   var web=(Microsoft.Web.WebView2.Wpf.WebView2)typeof(StartupView).GetField("browser",System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic).GetValue(view);
   var alpha=Read(await web.CoreWebView2.ExecuteScriptAsync("JSON.stringify(window.__criesBootProbe.transparency())"));File.WriteAllText(Path.Combine(args[2],"transparency.json"),Json.Serialize(alpha));
   Check(Number(alpha,"samples")>=3&&Number(alpha,"borderMaxAlpha")==0,"Logo canvas border contains background alpha");
   Check(Number(alpha,"transparentPixels")>Number(alpha,"totalPixels")/2&&Number(alpha,"foregroundPixels")>500&&Convert.ToBoolean(alpha["premultiplied"]),"Logo foreground missing or transparent premultiplication incorrect");
   await view.SetActive(false);await Task.Delay(150);var paused=Read(await view.Inspect());await Task.Delay(350);var pausedAfter=Read(await view.Inspect());Check(Number(paused,"frames")==Number(pausedAfter,"frames"),"Hidden startup still renders");
   await view.SetActive(true);await Task.Delay(250);Check(Number(Read(await view.Inspect()),"frames")>Number(pausedAfter,"frames"),"Electric logo did not resume");
   await view.SetReducedForOwnedTest();var reduced=Read(await view.Inspect());Check(Convert.ToBoolean(reduced["reduced"])&&Number(reduced,"canvases")==0,"Reduced animation retained a WebGL canvas");
   var ids=view.ProcessIds();view.Dispose();window.Content=null;await Task.Delay(1600);int remaining=0;foreach(int id in ids){try{using(var process=Process.GetProcessById(id))if(!process.HasExited)remaining++;}catch{}}Check(remaining==0,"Startup browser processes still alive after disposal");
   // Completion while environment creation is still pending must not recreate a view.
   var early=new StartupView(args[0],new Border(),"Android_1",true,args[1]);window.Content=early;await Task.Delay(15);early.Dispose();window.Content=null;await Task.Delay(1400);Check(early.IsDisposed&&early.ProcessIds().Length==0,"Early completion left a browser alive");
   File.WriteAllText(Path.Combine(args[2],"report.json"),Json.Serialize(new{passed=passed,scope="Owned actual ElectricLogo/WebGL2 readiness, bounded rendering, hidden pause/resume, normal and early browser disposal; no emulator started",normalFrameDelta=delta,canvasWidth=Number(a,"width"),canvasHeight=Number(a,"height"),startupProcessesAfterDispose=remaining}));
  }catch(Exception error){result=1;File.WriteAllText(Path.Combine(args[2],"failure.txt"),error.ToString());}finally{window.Close();}};
  app.Run(window);return result;
 }
}
