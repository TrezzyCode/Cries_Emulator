using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.Wpf;

namespace Cries.BootWeb {
 public static class Entry {
  public static FrameworkElement Create(string project,UIElement fallback,string instance){return new StartupView(project,fallback,instance,false);}
 }
 public sealed class StartupView:Grid,IDisposable {
  const string Origin="https://cries.loading.invalid";
  static string configuredLoader;
  readonly string project,folder,instance;readonly bool diagnostics;readonly UIElement fallback;
  readonly TaskCompletionSource<bool> ready=new TaskCompletionSource<bool>();readonly JavaScriptSerializer json=new JavaScriptSerializer();
  WebView2 browser;CoreWebView2Environment environment;Window owner;bool started,disposed,reported;
  public Task<bool> Ready {get{return ready.Task;}}public bool IsDisposed {get{return disposed;}}
  public StartupView(string root,UIElement initial,string vm,bool inspect,string ownedPackageFolder=null){
   project=Path.GetFullPath(root);folder=inspect&&ownedPackageFolder!=null?Path.GetFullPath(ownedPackageFolder):Path.GetDirectoryName(typeof(StartupView).Assembly.Location);instance=vm;diagnostics=inspect;fallback=initial;
   if(!System.Text.RegularExpressions.Regex.IsMatch(instance??"",@"^Android(?:_[0-9]+)?$"))throw new ArgumentException("Invalid startup instance");
   Background=new SolidColorBrush(Color.FromRgb(11,15,20));Children.Add(fallback);
   Loaded+=LoadedView;Unloaded+=(s,e)=>Dispose();
  }
  void Log(Exception error){try{string path=Path.Combine(project,@"inspect\react-ui\loading.log");Directory.CreateDirectory(Path.GetDirectoryName(path));File.AppendAllText(path,DateTime.UtcNow.ToString("s")+" "+error.GetBaseException().GetType().Name+": "+error.GetBaseException().Message+Environment.NewLine);}catch{}}
  async void LoadedView(object sender,RoutedEventArgs e){if(started||disposed)return;started=true;owner=Window.GetWindow(this);if(owner!=null){owner.StateChanged+=State;owner.Activated+=State;owner.Deactivated+=State;owner.Closed+=Closed;}
   try{await Initialize();}catch(Exception error){if(!disposed){Log(error);if(browser!=null){Children.Remove(browser);browser.Dispose();browser=null;}ready.TrySetResult(false);}}
  }
  bool ReduceMotion(){try{string file=Path.Combine(project,@"runtime\BlueStacks_bgp64\Client\Cries\preferences-Android_1.json");var preferences=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(file));object value;return preferences.TryGetValue("ReduceMotion",out value)&&Convert.ToBoolean(value);}catch{return false;}}
  async Task Initialize(){
   if(configuredLoader==null){CoreWebView2Environment.SetLoaderDllFolderPath(folder);configuredLoader=folder;}else if(!configuredLoader.Equals(folder,StringComparison.OrdinalIgnoreCase))throw new InvalidOperationException("Different startup SDK folder already active");
   environment=await CoreWebView2Environment.CreateAsync(null,Path.Combine(project,@"runtime\CriesWebView\loading"));if(disposed)return;
   browser=new WebView2{DefaultBackgroundColor=System.Drawing.Color.FromArgb(255,11,15,20),Visibility=Visibility.Hidden};Children.Add(browser);
   await browser.EnsureCoreWebView2Async(environment);if(disposed)return;
   var core=browser.CoreWebView2;core.Settings.AreDevToolsEnabled=false;core.Settings.AreDefaultContextMenusEnabled=false;core.Settings.AreBrowserAcceleratorKeysEnabled=false;core.Settings.IsStatusBarEnabled=false;core.Settings.IsZoomControlEnabled=false;
   core.NavigationStarting+=(s,e)=>{if(!e.Uri.StartsWith(Origin+"/",StringComparison.Ordinal))e.Cancel=true;};core.NewWindowRequested+=(s,e)=>e.Handled=true;core.DownloadStarting+=(s,e)=>e.Cancel=true;core.PermissionRequested+=(s,e)=>e.State=CoreWebView2PermissionState.Deny;
   core.WebMessageReceived+=Message;core.ProcessFailed+=(s,e)=>{if(!disposed){browser.Visibility=Visibility.Hidden;if(!Children.Contains(fallback))Children.Insert(0,fallback);ready.TrySetResult(false);}};
   core.SetVirtualHostNameToFolderMapping("cries.loading.invalid",Path.Combine(folder,"ui"),CoreWebView2HostResourceAccessKind.DenyCors);
   browser.Source=new Uri(Origin+"/index.html?surface=startup&embedded=1&motion="+(ReduceMotion()?"reduce":"full")+(diagnostics?"&diagnostics=1":""));
   await Task.WhenAny(ready.Task,Task.Delay(15000));if(!disposed&&!ready.Task.IsCompleted){Log(new TimeoutException("Electric loading page did not become ready; native startup remains available"));browser.Visibility=Visibility.Hidden;ready.TrySetResult(false);}
  }
  void ShowPage(){if(disposed||browser==null)return;browser.Visibility=Visibility.Visible;Children.Remove(fallback);State(this,EventArgs.Empty);}
  void Message(object sender,CoreWebView2WebMessageReceivedEventArgs e){try{
   if(disposed||new Uri(e.Source).GetLeftPart(UriPartial.Path)!=Origin+"/index.html"||e.WebMessageAsJson.Length>4096)return;
   var message=json.Deserialize<Dictionary<string,object>>(e.WebMessageAsJson);object kind;
   if(message.TryGetValue("kind",out kind)&&Convert.ToString(kind)=="boot.domready"){ShowPage();return;}
   if(message.TryGetValue("kind",out kind)&&Convert.ToString(kind)=="boot.ready"){ShowPage();ready.TrySetResult(true);if(!reported){reported=true;try{object electric,mode;message.TryGetValue("electric",out electric);message.TryGetValue("mode",out mode);string path=Path.Combine(project,@"inspect\react-ui\loading-last.json");Directory.CreateDirectory(Path.GetDirectoryName(path));File.WriteAllText(path,json.Serialize(new{ready=true,electric=Equals(electric,true),mode=Convert.ToString(mode),pid=Process.GetCurrentProcess().Id,browserVersion=environment.BrowserVersionString,diagnostics=diagnostics,utc=DateTime.UtcNow.ToString("o")}));}catch{}}return;}
   object action,id;if(message.TryGetValue("action",out action)&&Convert.ToString(action)=="logs.open"&&message.TryGetValue("id",out id)&&System.Text.RegularExpressions.Regex.IsMatch(Convert.ToString(id),@"^[0-9]{1,12}$")){
    string logs=Path.Combine(project,@"runtime\BlueStacks_bgp64\Engine",instance,"Logs");if(!Directory.Exists(logs))logs=Path.Combine(project,"inspect");Process.Start(new ProcessStartInfo(logs){UseShellExecute=true});browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{id=Convert.ToString(id),ok=true,value=new{completed=true}}));
   }
  }catch(Exception error){Log(error);}}
  void Closed(object s,EventArgs e){Dispose();}
  void State(object s,EventArgs e){if(disposed||browser==null||browser.CoreWebView2==null)return;bool active=owner!=null&&owner.IsVisible&&owner.WindowState!=WindowState.Minimized&&(diagnostics||owner.IsActive);try{browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{kind="visibility",active=active}));}catch{}}
  public async Task<string> Inspect(){if(browser==null||browser.CoreWebView2==null)return "null";return await browser.CoreWebView2.ExecuteScriptAsync("JSON.stringify({ready:!!window.__criesBootProbe,frames:window.__criesBootProbe?.frames(),failed:window.__criesBootProbe?.failed(),reduced:window.__criesBootProbe?.reduced(),canvases:document.querySelectorAll('canvas').length,width:window.__criesBootProbe?.canvas()?.width,height:window.__criesBootProbe?.canvas()?.height,active:document.documentElement.dataset.active,visibility:document.visibilityState,systemReduced:matchMedia('(prefers-reduced-motion: reduce)').matches,motion:document.documentElement.dataset.motion})");}
  public async Task SetActive(bool value){if(browser!=null&&browser.CoreWebView2!=null){browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{kind="visibility",active=value}));await Task.Delay(80);}}
  public async Task SetReducedForOwnedTest(){if(!diagnostics)throw new InvalidOperationException("Owned fixture only");await browser.CoreWebView2.ExecuteScriptAsync("document.documentElement.dataset.motion='reduce'");await Task.Delay(150);}
  public async Task Capture(string path){using(var output=File.Create(path))await browser.CoreWebView2.CapturePreviewAsync(CoreWebView2CapturePreviewImageFormat.Png,output);}
  public int[] ProcessIds(){try{if(environment!=null){var result=new List<int>();foreach(var info in environment.GetProcessInfos())result.Add(info.ProcessId);return result.ToArray();}}catch{}return new int[0];}
  public void Dispose(){if(disposed)return;disposed=true;if(owner!=null){owner.StateChanged-=State;owner.Activated-=State;owner.Deactivated-=State;owner.Closed-=Closed;}if(browser!=null){browser.Dispose();browser=null;}Children.Clear();ready.TrySetResult(false);}
 }
}
