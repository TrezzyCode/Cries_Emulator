using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;

namespace Cries.Desktop {
 internal sealed class FullscreenTools:IDisposable {
  readonly Shell shell;readonly Window window;readonly Func<bool> isForeground;readonly Popup bar,volume;readonly Border barBody;readonly DispatcherTimer hideTimer,pointerTimer;readonly FullscreenRevealPolicy reveal=new FullscreenRevealPolicy();
  bool active,disposed;Popup viewmodel,handToast,crosshair;ViewmodelQuickPanel viewmodelPanel;CrosshairPanel crosshairPanel;DispatcherTimer toastTimer;Button viewTab,crosshairTab;
  internal bool IsEditing {get{return viewmodel!=null&&viewmodel.IsOpen||crosshair!=null&&crosshair.IsOpen;}}
  public FullscreenTools(Shell owner):this(owner,NativeSurface.IsForeground){}
  internal FullscreenTools(Shell owner,Func<bool> foregroundProbe){if(foregroundProbe==null)throw new ArgumentNullException("foregroundProbe");isForeground=foregroundProbe;shell=owner;window=owner.Window;
   var row=new StackPanel{Orientation=Orientation.Horizontal,VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(14,8,14,8)};row.Children.Add(UI.Logo(66));row.Children.Add(new Border{Width=1,Height=24,Background=C.Faint,Margin=new Thickness(10,0,12,0)});
   row.Children.Add(Action("fullscreen","退出全屏  F11",()=>{Collapse();shell.Bridge.Tool("FullScreenHandler");},168));row.Children.Add(Action("keyboard","键位",()=>{Collapse();shell.OpenEditor();},96));
   viewTab=Action("viewmodel","视角",()=>ToggleViewmodel(),90);row.Children.Add(viewTab);row.Children.Add(Action("swap","换手",()=>{shell.ToggleHand();},90));crosshairTab=Action("crosshair","准星",()=>ToggleCrosshair(),90);row.Children.Add(crosshairTab);
   var sound=Action("volume","音量",()=>ToggleVolume(),96);row.Children.Add(sound);row.Children.Add(Action("settings","设置",()=>{Collapse();shell.OpenSettings(SectionId.Performance);},96));
   barBody=new Border{Width=930,MinHeight=56,Background=C.Material("#F033363C","#F024272C"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(14),Child=new Viewbox{Stretch=Stretch.Uniform,StretchDirection=StretchDirection.DownOnly,Child=row}};
   bar=Popup(barBody,18);volume=new Popup{PlacementTarget=sound,Placement=PlacementMode.Bottom,HorizontalOffset=-70,VerticalOffset=8,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None};
   viewmodel=new Popup{PlacementTarget=window,Placement=PlacementMode.Relative,VerticalOffset=82,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None};
   crosshair=new Popup{PlacementTarget=window,Placement=PlacementMode.Relative,VerticalOffset=82,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None};
   hideTimer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(700)};hideTimer.Tick+=(s,e)=>{if(IsHovered())return;Collapse();};
   pointerTimer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(100)};pointerTimer.Tick+=(s,e)=>PollPointer();barBody.MouseEnter+=(s,e)=>hideTimer.Stop();barBody.MouseLeave+=(s,e)=>ScheduleHide();
   barBody.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){Collapse();e.Handled=true;}};
   window.SizeChanged+=Sized;window.LocationChanged+=Moved;window.Deactivated+=Deactivated;window.Activated+=Activated;window.StateChanged+=StateChanged;window.IsVisibleChanged+=VisibilityChanged;
  }
  Popup Popup(UIElement body,double y){return new Popup{PlacementTarget=window,Placement=PlacementMode.Relative,VerticalOffset=y,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None,Child=body};}
  Button Action(string icon,string title,System.Action work,double width){var p=new StackPanel{Orientation=Orientation.Horizontal};p.Children.Add(UI.Icon(icon,20));var label=UI.Text(title,14);label.Margin=new Thickness(10,0,0,0);p.Children.Add(label);return UI.Button(p,title,b=>shell.Guard(title,work),width,36);}
  bool IsHovered(){return IsEditing||(bar.IsOpen&&NativeSurface.PointerOver(barBody))||(volume.IsOpen&&NativeSurface.PointerOver(volume.Child as FrameworkElement));}
  void PollPointer(){if(disposed)return;Point point;bool ready=active&&window.IsVisible&&window.WindowState!=WindowState.Minimized&&isForeground();if(!ready){pointerTimer.Stop();Collapse();return;}bool near=NativeSurface.TryPointer(window,out point)&&FullscreenRevealPolicy.NearTop(point,window.ActualWidth);bool show=reveal.Observe(true,near,IsHovered(),DateTime.UtcNow);if(show&&!bar.IsOpen){Reposition();bar.IsOpen=true;}else if(!show&&bar.IsOpen)Collapse();}
  void Sized(object s,SizeChangedEventArgs e){Reposition();}void Moved(object s,EventArgs e){Reposition();}
  void Deactivated(object s,EventArgs e){if(!isForeground())UpdatePolling();else ScheduleHide();}
  void Activated(object s,EventArgs e){window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new System.Action(UpdatePolling));}void StateChanged(object s,EventArgs e){UpdatePolling();}void VisibilityChanged(object s,DependencyPropertyChangedEventArgs e){UpdatePolling();}
  void UpdatePolling(){if(disposed)return;bool ready=active&&window.IsVisible&&window.WindowState!=WindowState.Minimized&&isForeground();if(ready){if(!pointerTimer.IsEnabled)pointerTimer.Start();}else{pointerTimer.Stop();Collapse();}}
  void ScheduleHide(){if(!active)return;hideTimer.Stop();hideTimer.Start();}
  void Reposition(){if(disposed)return;double width=Math.Max(0,window.ActualWidth);barBody.Width=Math.Min(930,Math.Max(560,width-24));bar.HorizontalOffset=(width-barBody.Width)/2;if(viewmodel!=null)viewmodel.HorizontalOffset=Math.Max(12,Math.Min(width-400,bar.HorizontalOffset+20));if(crosshair!=null)crosshair.HorizontalOffset=Math.Max(12,Math.Min(width-400,bar.HorizontalOffset+20));}
  public void SetActive(bool enabled){active=enabled;if(disposed)return;Collapse();Reposition();UpdatePolling();}
  public void Expand(){if(!active||disposed)return;hideTimer.Stop();reveal.Observe(true,true,false,DateTime.UtcNow);Reposition();bar.IsOpen=true;}
  public void Collapse(){if(toastTimer!=null)toastTimer.Stop();if(handToast!=null)handToast.IsOpen=false;hideTimer.Stop();reveal.Reset();bool edited=IsEditing;CloseViewmodel(false);CloseCrosshair(false);if(edited)RestoreInput();volume.IsOpen=false;bar.IsOpen=false;}
  void MarkEditors(){if(viewTab!=null)viewTab.Background=viewmodel!=null&&viewmodel.IsOpen?C.Material("#66717B","#4D5660"):Brushes.Transparent;if(crosshairTab!=null)crosshairTab.Background=crosshair!=null&&crosshair.IsOpen?C.Material("#66717B","#4D5660"):Brushes.Transparent;}
  void RestoreInput(){if(!disposed&&!shell.HintsSuppressed&&window.IsVisible&&NativeSurface.IsForeground())window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new System.Action(()=>{if(!disposed&&!shell.HintsSuppressed&&!IsEditing&&NativeSurface.IsForeground())shell.Bridge.RestoreGameInput();}));}
  void CloseViewmodel(bool restore=true){bool wasOpen=viewmodel!=null&&viewmodel.IsOpen;if(viewmodel!=null)viewmodel.IsOpen=false;if(viewmodelPanel!=null){viewmodelPanel.Dispose();viewmodelPanel=null;}if(viewmodel!=null)viewmodel.Child=null;MarkEditors();if(wasOpen&&restore)RestoreInput();}
  void ToggleViewmodel(){if(viewmodel.IsOpen){CloseViewmodel();return;}CloseCrosshair(false);volume.IsOpen=false;if(shell.Bridge.Vm!="Android_1"||shell.Bridge.SelectedPackage!="com.axlebolt.standoff2")throw new InvalidOperationException("请先进入 Standoff 2");shell.SuspendHandShortcut();viewmodelPanel=new ViewmodelQuickPanel(shell,()=>{CloseViewmodel();ScheduleHide();});viewmodel.Child=viewmodelPanel.Root;Reposition();hideTimer.Stop();viewmodel.IsOpen=true;MarkEditors();}
  void CloseCrosshair(bool restore=true){bool wasOpen=crosshair!=null&&crosshair.IsOpen;if(crosshair!=null)crosshair.IsOpen=false;if(crosshairPanel!=null){crosshairPanel.Dispose();crosshairPanel=null;}if(crosshair!=null)crosshair.Child=null;MarkEditors();if(wasOpen&&restore)RestoreInput();}
  void ToggleCrosshair(){if(crosshair.IsOpen){CloseCrosshair();return;}CloseViewmodel(false);volume.IsOpen=false;if(shell.Bridge.Vm!="Android_1"||shell.Bridge.SelectedPackage!="com.axlebolt.standoff2")throw new InvalidOperationException("请先进入 Standoff 2");shell.SuspendHandShortcut();crosshairPanel=new CrosshairPanel(shell,()=>{CloseCrosshair();ScheduleHide();});crosshair.Child=crosshairPanel.Root;Reposition();hideTimer.Stop();crosshair.IsOpen=true;MarkEditors();}
  public void ShowHand(ViewmodelValues value){if(!active)return;if(handToast==null)handToast=Popup(null,84);if(toastTimer!=null)toastTimer.Stop();var text=UI.Text("⇄  "+(value.LeftHand?"左手":"右手")+(string.IsNullOrEmpty(value.HandShortcut)?"":"   "+value.HandShortcut),14);text.Margin=new Thickness(18,9,18,9);var body=new Border{Background=C.Material("#F033363C","#F024272C"),CornerRadius=new CornerRadius(12),BorderBrush=C.Faint,BorderThickness=new Thickness(1),Child=text,IsHitTestVisible=false};handToast.Child=body;handToast.HorizontalOffset=Math.Max(12,(window.ActualWidth-200)/2);handToast.IsOpen=true;toastTimer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(1300)};toastTimer.Tick+=(s,e)=>{toastTimer.Stop();handToast.IsOpen=false;};toastTimer.Start();}
  void ToggleVolume(){if(volume.IsOpen){volume.IsOpen=false;ScheduleHide();return;}CloseViewmodel();CloseCrosshair();var body=new StackPanel{Width=236,Margin=new Thickness(18)};body.Children.Add(UI.Text("音量",16));var controls=shell.VolumeControls(false);((FrameworkElement)controls).Margin=new Thickness(0,14,0,0);body.Children.Add(controls);var box=new Border{Background=C.Material("#F033363C","#F024272C"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(14),Child=body};box.MouseEnter+=(s,e)=>hideTimer.Stop();box.MouseLeave+=(s,e)=>ScheduleHide();box.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){volume.IsOpen=false;e.Handled=true;}};volume.Child=box;volume.IsOpen=true;}
  public void Dispose(){if(disposed)return;Collapse();pointerTimer.Stop();disposed=true;window.SizeChanged-=Sized;window.LocationChanged-=Moved;window.Deactivated-=Deactivated;window.Activated-=Activated;window.StateChanged-=StateChanged;window.IsVisibleChanged-=VisibilityChanged;}
 }
}
