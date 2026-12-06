using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shell;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.Wpf;

namespace Cries.WebHost {
 sealed class Program {
  const string Origin="https://cries.desktop.invalid";
  readonly JavaScriptSerializer json=new JavaScriptSerializer{MaxJsonLength=16384};
  readonly string project,assets,verify;readonly Window window;readonly WebView2 browser;readonly InstanceBackend backend;
  bool ready,closed;static int result;CoreWebView2Environment environment;
  [DllImport("user32.dll")]static extern bool ReleaseCapture();
  [DllImport("user32.dll")]static extern IntPtr SendMessage(IntPtr handle,int message,IntPtr wparam,IntPtr lparam);
  [DllImport("gdi32.dll")]static extern IntPtr CreateRoundRectRgn(int l,int t,int r,int b,int w,int h);
  [DllImport("user32.dll")]static extern int SetWindowRgn(IntPtr window,IntPtr region,bool redraw);
  [DllImport("gdi32.dll")]static extern bool DeleteObject(IntPtr handle);
  [DllImport("user32.dll")]static extern uint GetDpiForWindow(IntPtr handle);
  Program(string root,string content,string check){
   project=Path.GetFullPath(root);assets=Path.GetFullPath(content);verify=check;
   backend=new InstanceBackend(project,verify!=null);
   window=new Window{Title="Cries · 实例管理",Width=1000,Height=650,MinWidth=800,MinHeight=520,WindowStyle=WindowStyle.None,ResizeMode=ResizeMode.CanResize,Background=new SolidColorBrush(Color.FromRgb(11,15,20)),WindowStartupLocation=WindowStartupLocation.CenterScreen,ShowInTaskbar=verify==null,ShowActivated=verify==null};
   string icon=Path.Combine(assets,"app-icon.png");if(File.Exists(icon))window.Icon=new BitmapImage(new Uri(icon));
   WindowChrome.SetWindowChrome(window,new WindowChrome{CaptionHeight=0,ResizeBorderThickness=new Thickness(7),GlassFrameThickness=new Thickness(0),CornerRadius=new CornerRadius(20)});
   browser=new WebView2{DefaultBackgroundColor=System.Drawing.Color.FromArgb(255,11,15,20)};window.Content=browser;
   window.SourceInitialized+=(s,e)=>Round();window.SizeChanged+=(s,e)=>Round();window.StateChanged+=(s,e)=>{Round();Visibility();};
   window.IsVisibleChanged+=(s,e)=>Visibility();window.Activated+=(s,e)=>Visibility();window.Deactivated+=(s,e)=>Visibility();
   window.Closed+=(s,e)=>{closed=true;browser.Dispose();};
   window.Loaded+=async(s,e)=>{try{await Start();}catch(Exception error){Fail(error);}};
   if(verify!=null){window.WindowStartupLocation=WindowStartupLocation.Manual;window.Left=-32000;window.Top=-32000;}
  }
  void Round(){var handle=new WindowInteropHelper(window).Handle;if(handle==IntPtr.Zero)return;double dpi=GetDpiForWindow(handle)/96d;int corner=window.WindowState==WindowState.Maximized?0:(int)(40*dpi);var region=CreateRoundRectRgn(0,0,(int)(window.ActualWidth*dpi)+1,(int)(window.ActualHeight*dpi)+1,corner,corner);if(SetWindowRgn(handle,region,true)==0)DeleteObject(region);}
  void Log(Exception error){try{string path=Path.Combine(project,@"inspect\web-ui\host.log");Directory.CreateDirectory(Path.GetDirectoryName(path));File.AppendAllText(path,DateTime.UtcNow.ToString("s")+" "+error.GetType().Name+": "+error.GetBaseException().Message+Environment.NewLine);}catch{}}
  void Fail(Exception error){Log(error);result=1;if(verify!=null){Directory.CreateDirectory(verify);File.WriteAllText(Path.Combine(verify,"failure.txt"),error.ToString());}window.Close();}
  async void Visibility(){if(!ready||closed)return;bool visible=window.IsVisible&&window.WindowState!=WindowState.Minimized;try{browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{kind="visibility",active=visible&&window.IsActive}));if(!visible){browser.Visibility=System.Windows.Visibility.Collapsed;await browser.CoreWebView2.TrySuspendAsync();}else{browser.CoreWebView2.Resume();browser.Visibility=System.Windows.Visibility.Visible;}}catch{}}
  async Task Start(){
   if(!File.Exists(Path.Combine(assets,"index.html")))throw new FileNotFoundException("Cries 界面资源不完整。");
   var profile=Path.Combine(project,@"runtime\CriesWebView\instances");environment=await CoreWebView2Environment.CreateAsync(null,profile);
   await browser.EnsureCoreWebView2Async(environment);var core=browser.CoreWebView2;
   core.Settings.AreDevToolsEnabled=false;core.Settings.AreDefaultContextMenusEnabled=false;core.Settings.AreBrowserAcceleratorKeysEnabled=false;core.Settings.IsStatusBarEnabled=false;core.Settings.IsZoomControlEnabled=false;
   core.NavigationStarting+=(s,e)=>{if(!e.Uri.StartsWith(Origin+"/",StringComparison.Ordinal))e.Cancel=true;};
   core.NewWindowRequested+=(s,e)=>e.Handled=true;core.DownloadStarting+=(s,e)=>e.Cancel=true;
   core.PermissionRequested+=(s,e)=>e.State=CoreWebView2PermissionState.Deny;
   core.WebMessageReceived+=Message;
   core.ProcessFailed+=(s,e)=>Fail(new InvalidOperationException("界面进程已停止，请重新打开实例管理器。"));
   core.SetVirtualHostNameToFolderMapping("cries.desktop.invalid",assets,CoreWebView2HostResourceAccessKind.DenyCors);
   core.NavigationCompleted+=async(s,e)=>{if(!e.IsSuccess){Fail(new IOException("本地界面未完成加载。"));return;}ready=true;Visibility();if(verify!=null){try{await Verify();}catch(Exception error){Fail(error);}}};
   browser.Source=new Uri(Origin+"/index.html");
  }
  async void Message(object sender,CoreWebView2WebMessageReceivedEventArgs e){
   string id=null;try{
    if(new Uri(e.Source).GetLeftPart(UriPartial.Path)!=Origin+"/index.html"||e.WebMessageAsJson.Length>16384)throw new InvalidDataException("界面消息来源无效。");
    var message=json.Deserialize<Dictionary<string,object>>(e.WebMessageAsJson);id=Convert.ToString(message["id"]);string action=Convert.ToString(message["action"]);
    if(!Regex.IsMatch(id??"",@"^[0-9]{1,12}$")||!Regex.IsMatch(action??"",@"^(window\.(drag|close|minimize|maximize)|logs\.open|instances\.(list|create|start|stop|rename|shortcut|delete|batch))$"))throw new ArgumentException("未知界面操作。");
    var payload=message["payload"] as Dictionary<string,object>;if(payload==null)throw new ArgumentException("界面操作参数无效。");
    object value;
    if(action.StartsWith("window.",StringComparison.Ordinal)){value=new{completed=true};if(action=="window.close"){window.Close();return;}if(action=="window.minimize")window.WindowState=WindowState.Minimized;if(action=="window.maximize")window.WindowState=window.WindowState==WindowState.Maximized?WindowState.Normal:WindowState.Maximized;if(action=="window.drag"){ReleaseCapture();SendMessage(new WindowInteropHelper(window).Handle,0xA1,new IntPtr(2),IntPtr.Zero);}}
    else if(action=="logs.open"){string folder=Path.Combine(project,@"inspect\web-ui");Directory.CreateDirectory(folder);Process.Start(new ProcessStartInfo(folder){UseShellExecute=true});value=new{completed=true};}
    else value=await backend.Execute(action,payload);
    if(!closed)browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{id=id,ok=true,value=value}));
   }catch(Exception error){Log(error);if(!closed&&id!=null)browser.CoreWebView2.PostWebMessageAsJson(json.Serialize(new{id=id,ok=false,error=error.GetBaseException().Message}));}
  }
  async Task<string> Script(string source){return await browser.CoreWebView2.ExecuteScriptAsync(source);}
  async Task Shot(string name){using(var file=File.Create(Path.Combine(verify,name+".png")))await browser.CoreWebView2.CapturePreviewAsync(CoreWebView2CapturePreviewImageFormat.Png,file);}
  async Task Verify(){
   Directory.CreateDirectory(verify);int attempts=0;while(await Script("Boolean(document.querySelector('[data-instance]'))")!="true"){if(++attempts>100)throw new TimeoutException("真实实例列表未加载。");await Task.Delay(100);}
   await Task.Delay(200);await Shot("01-instances");
   string state=await Script("JSON.stringify({rows:document.querySelectorAll('[data-instance]').length,origin:location.origin,glassDisplacement:CSS.supports('backdrop-filter','url(#probe)'),font:getComputedStyle(document.body).fontFamily})");
   await Script("document.querySelector('.row-actions button[aria-haspopup]').click()");await Task.Delay(200);await Shot("02-context-menu");
   await Script("document.querySelector('.context-menu button').click()");await Task.Delay(150);if(await Script("Boolean(document.querySelector('.rename input'))")!="true")throw new InvalidOperationException("Inline rename did not open");await Shot("03-rename");
   await Script("document.querySelector('.rename input').dispatchEvent(new KeyboardEvent('keydown',{key:'Escape',bubbles:true}));document.querySelector('.toolbar-actions .primary').click()");await Task.Delay(200);
   if(await Script("Boolean(document.querySelector('[role=dialog] input[type=number]'))")!="true")throw new InvalidOperationException("Custom memory field missing");await Shot("04-create");
   await Script("document.querySelector('[role=dialog]').dispatchEvent(new KeyboardEvent('keydown',{key:'Escape',bubbles:true}));document.querySelector('.search input').focus();Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,'value').set.call(document.querySelector('.search input'),'no-such-cries-fixture');document.querySelector('.search input').dispatchEvent(new Event('input',{bubbles:true}))");await Task.Delay(150);
   if(await Script("document.body.innerText.includes('没有匹配的实例')")!="true")throw new InvalidOperationException("Empty search state missing");await Shot("05-empty-search");
   var report=new{success=true,scope="Real read-only registry/process list and owned UI interactions; no instances changed",page=state,browserVersion=environment.BrowserVersionString,mutationsAllowed=false};
   File.WriteAllText(Path.Combine(verify,"report.json"),new JavaScriptSerializer().Serialize(report));window.Close();
  }
  [STAThread]static int Main(string[] args){
   try{if(args.Length<2)throw new ArgumentException("Project and static asset paths required");string verify=null;if(args.Length==4&&args[2]=="--verify")verify=Path.GetFullPath(args[3]);
    if(args.Length==3&&args[2]=="--check"){var backend=new InstanceBackend(args[0],true);Console.WriteLine(new JavaScriptSerializer().Serialize(backend.Snapshot()));return 0;}
    var app=new Application();var host=new Program(args[0],args[1],verify);app.DispatcherUnhandledException+=(s,e)=>{e.Handled=true;host.Fail(e.Exception);};app.Run(host.window);return result;
   }catch(Exception error){try{string root=args.Length>0?args[0]:AppDomain.CurrentDomain.BaseDirectory;string output=Path.Combine(root,@"inspect\web-ui\startup-error.txt");Directory.CreateDirectory(Path.GetDirectoryName(output));File.WriteAllText(output,error.ToString());}catch{}return 1;}
  }
 }
}
