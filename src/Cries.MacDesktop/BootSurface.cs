using System;
using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Threading;

namespace Cries.Desktop {
 // Native first-frame fallback; a verified temporary web surface may replace
 // it during loading. Completion follows the existing native boot flag.
 internal static class BootSurface {
  public static Grid Create(string project,Action logs){
   var root=new Grid{Background=UI.Brush("#0B0F14")};string wallpaper=Path.Combine(project,@"assets\desktop\macos-charcoal-v3.png");
   if(File.Exists(wallpaper))root.Children.Add(new Border{Background=new ImageBrush(UI.Bitmap(wallpaper)){Stretch=Stretch.UniformToFill},Opacity=.48});
   var body=new StackPanel{HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(32)};
   body.Children.Add(UI.Logo(225));var title=UI.Text("正在启动 Android…",23);title.HorizontalAlignment=HorizontalAlignment.Center;title.Margin=new Thickness(0,24,0,10);body.Children.Add(title);
   var detail=UI.Text("首次启动可能需要片刻",14,UI.Muted);detail.HorizontalAlignment=HorizontalAlignment.Center;body.Children.Add(detail);
   var track=new Grid{Width=320,Height=3,ClipToBounds=true,Background=UI.Brush("#35424E"),Margin=new Thickness(0,40,0,26)};
   var beam=new Border{Width=85,Height=3,HorizontalAlignment=HorizontalAlignment.Left,Background=new LinearGradientBrush(new GradientStopCollection{new GradientStop(Colors.Transparent,0),new GradientStop(Color.FromRgb(151,218,255),.65),new GradientStop(Colors.White,1)},0),CornerRadius=new CornerRadius(2)};
   track.Children.Add(beam);var flow=new TranslateTransform();beam.RenderTransform=flow;
   bool reduce=false;try{var file=Path.Combine(project,@"runtime\BlueStacks_bgp64\Client\Cries\preferences-Android_1.json");if(File.Exists(file)){var p=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<DesktopPreferences>(File.ReadAllText(file));reduce=p!=null&&p.ReduceMotion;}}catch{}
   Action sync=()=>{flow.BeginAnimation(TranslateTransform.XProperty,null);flow.X=110;if(!reduce&&track.IsLoaded&&track.IsVisible){var animation=new DoubleAnimation(-85,320,TimeSpan.FromSeconds(1.8)){RepeatBehavior=RepeatBehavior.Forever};Timeline.SetDesiredFrameRate(animation,30);flow.BeginAnimation(TranslateTransform.XProperty,animation);}};
   track.Loaded+=(s,e)=>sync();track.Unloaded+=(s,e)=>flow.BeginAnimation(TranslateTransform.XProperty,null);track.IsVisibleChanged+=(s,e)=>sync();body.Children.Add(track);
   var link=C.Button("查看日志  ›",logs,false,120);link.HorizontalAlignment=HorizontalAlignment.Center;body.Children.Add(link);root.Children.Add(body);return root;
  }
  public static UIElement Failure(Action back,Action logs,Action retry){
   var body=new StackPanel{Width=500,HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(32)};
   var symbol=UI.Text("△",36,UI.Brush("#F08C84"));symbol.HorizontalAlignment=HorizontalAlignment.Center;body.Children.Add(symbol);
   var title=UI.Text("未能启动实例",24);title.HorizontalAlignment=HorizontalAlignment.Center;title.Margin=new Thickness(0,16,0,12);body.Children.Add(title);
   var message=UI.Text("实例尚未完成启动，请重试或查看日志。",14,UI.Muted);message.HorizontalAlignment=HorizontalAlignment.Center;body.Children.Add(message);
   var actions=new StackPanel{Orientation=Orientation.Horizontal,HorizontalAlignment=HorizontalAlignment.Center,Margin=new Thickness(0,32,0,0)};foreach(var pair in new[]{new object[]{"返回",back},new object[]{"查看日志",logs},new object[]{"重试  ›",retry}}){var button=C.Button((string)pair[0],(Action)pair[1],false,120);button.Margin=new Thickness(6,0,6,0);actions.Children.Add(button);}body.Children.Add(actions);return new Grid{Background=UI.Brush("#0B0F14"),Children={body}};
  }
  public static void Attach(object instance){
   var welcome=instance as ContentControl;if(welcome==null)return;var window=R.Get(welcome,"ParentWindow") as Window;if(window==null)return;
   var oldBackground=R.Get(welcome,"mBackground") as UIElement;if(oldBackground!=null)oldBackground.Visibility=Visibility.Collapsed;
   if(Convert.ToBoolean(R.Get(window,"mGuestBootCompleted")??false))return;
   string project=Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"..","..",".."));
   var previous=welcome.Content as UIElement;if(previous==null)return;welcome.Content=null;var layer=new Grid();layer.Children.Add(previous);welcome.Content=layer;
   var cover=new ContentControl{HorizontalContentAlignment=HorizontalAlignment.Stretch,VerticalContentAlignment=VerticalAlignment.Stretch};Panel.SetZIndex(cover,100);layer.Children.Add(cover);
   Action logs=()=>{try{string path=Path.Combine(project,@"runtime\BlueStacks_bgp64\Engine\Android_1\Logs");if(!Directory.Exists(path))path=Path.Combine(project,"inspect");Process.Start(new ProcessStartInfo(path){UseShellExecute=true});}catch(Exception error){Entry.Log("boot-logs",error);}};
   string instanceName=Convert.ToString(R.Get(window,"mVmName"));if(!System.Text.RegularExpressions.Regex.IsMatch(instanceName??"",@"^Android(?:_[0-9]+)?$"))instanceName="Android_1";
   Action disposeWeb=()=>{var disposable=cover.Content as IDisposable;if(disposable!=null)disposable.Dispose();};
   Action reset=()=>{disposeWeb();var native=Create(project,logs);try{cover.Content=StartupWebLoader.Create(project,native,instanceName);}catch(Exception error){Entry.Log("loading-web-fallback",error);cover.Content=native;}};reset();EarlyBootCurtain.LoadingReady(window);DateTime deadline=DateTime.UtcNow.AddMinutes(2);bool failed=false;
   var timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(200)};EventHandler closed=null;
   Action stop=()=>{timer.Stop();disposeWeb();layer.Children.Remove(cover);EarlyBootCurtain.LoadingEnded(window);if(closed!=null)window.Closed-=closed;};closed=(s,e)=>stop();window.Closed+=closed;
   timer.Tick+=(s,e)=>{try{
    if(Convert.ToBoolean(R.Get(window,"mGuestBootCompleted")??false)){stop();Entry.RestoreInputAfterLoading(window);return;}
    if(!failed&&DateTime.UtcNow>deadline){failed=true;disposeWeb();cover.Content=Failure(()=>{failed=false;deadline=DateTime.UtcNow.AddMinutes(2);reset();},logs,()=>{try{R.Call(window,"MainWindow_RestartEngineConfirmationAcceptedHandler",null,EventArgs.Empty);}catch(Exception error){Entry.Log("boot-retry",error);}});}
   }catch(Exception error){stop();Entry.Log("boot-state",error);}};timer.Start();
  }
 }
}
