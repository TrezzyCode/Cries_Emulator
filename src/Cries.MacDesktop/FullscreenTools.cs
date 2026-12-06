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
  bool active,disposed;
  public FullscreenTools(Shell owner):this(owner,NativeSurface.IsForeground){}
  internal FullscreenTools(Shell owner,Func<bool> foregroundProbe){if(foregroundProbe==null)throw new ArgumentNullException("foregroundProbe");isForeground=foregroundProbe;shell=owner;window=owner.Window;
   var row=new StackPanel{Orientation=Orientation.Horizontal,VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(14,8,14,8)};row.Children.Add(UI.Logo(66));row.Children.Add(new Border{Width=1,Height=24,Background=C.Faint,Margin=new Thickness(10,0,12,0)});
   row.Children.Add(Action("fullscreen","退出全屏  F11",()=>{Collapse();shell.Bridge.Tool("FullScreenHandler");},168));row.Children.Add(Action("keyboard","键位",()=>{Collapse();shell.OpenEditor();},96));
   var sound=Action("volume","音量",()=>ToggleVolume(),96);row.Children.Add(sound);row.Children.Add(Action("settings","设置",()=>{Collapse();shell.OpenSettings(SectionId.Performance);},96));
   barBody=new Border{Width=640,MinHeight=56,Background=C.Material("#F033363C","#F024272C"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(14),Child=row};
   bar=Popup(barBody,18);volume=new Popup{PlacementTarget=sound,Placement=PlacementMode.Bottom,HorizontalOffset=-70,VerticalOffset=8,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None};
   hideTimer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(700)};hideTimer.Tick+=(s,e)=>{if(IsHovered())return;Collapse();};
   pointerTimer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(100)};pointerTimer.Tick+=(s,e)=>PollPointer();barBody.MouseEnter+=(s,e)=>hideTimer.Stop();barBody.MouseLeave+=(s,e)=>ScheduleHide();
   barBody.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){Collapse();e.Handled=true;}};
   window.SizeChanged+=Sized;window.LocationChanged+=Moved;window.Deactivated+=Deactivated;window.Activated+=Activated;window.StateChanged+=StateChanged;window.IsVisibleChanged+=VisibilityChanged;
  }
  Popup Popup(UIElement body,double y){return new Popup{PlacementTarget=window,Placement=PlacementMode.Relative,VerticalOffset=y,AllowsTransparency=true,StaysOpen=true,PopupAnimation=PopupAnimation.None,Child=body};}
  Button Action(string icon,string title,System.Action work,double width){var p=new StackPanel{Orientation=Orientation.Horizontal};p.Children.Add(UI.Icon(icon,20));var label=UI.Text(title,14);label.Margin=new Thickness(10,0,0,0);p.Children.Add(label);return UI.Button(p,title,b=>shell.Guard(title,work),width,36);}
  bool IsHovered(){return (bar.IsOpen&&NativeSurface.PointerOver(barBody))||(volume.IsOpen&&NativeSurface.PointerOver(volume.Child as FrameworkElement));}
  void PollPointer(){if(disposed)return;Point point;bool ready=active&&window.IsVisible&&window.WindowState!=WindowState.Minimized&&isForeground();if(!ready){pointerTimer.Stop();Collapse();return;}bool near=NativeSurface.TryPointer(window,out point)&&FullscreenRevealPolicy.NearTop(point,window.ActualWidth);bool show=reveal.Observe(true,near,IsHovered(),DateTime.UtcNow);if(show&&!bar.IsOpen){Reposition();bar.IsOpen=true;}else if(!show&&bar.IsOpen)Collapse();}
  void Sized(object s,SizeChangedEventArgs e){Reposition();}void Moved(object s,EventArgs e){Reposition();}
  void Deactivated(object s,EventArgs e){if(!isForeground())UpdatePolling();else ScheduleHide();}
  void Activated(object s,EventArgs e){window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new System.Action(UpdatePolling));}void StateChanged(object s,EventArgs e){UpdatePolling();}void VisibilityChanged(object s,DependencyPropertyChangedEventArgs e){UpdatePolling();}
  void UpdatePolling(){if(disposed)return;bool ready=active&&window.IsVisible&&window.WindowState!=WindowState.Minimized&&isForeground();if(ready){if(!pointerTimer.IsEnabled)pointerTimer.Start();}else{pointerTimer.Stop();Collapse();}}
  void ScheduleHide(){if(!active)return;hideTimer.Stop();hideTimer.Start();}
  void Reposition(){if(disposed)return;double width=Math.Max(0,window.ActualWidth);barBody.Width=Math.Min(640,Math.Max(560,width-24));bar.HorizontalOffset=(width-barBody.Width)/2;}
  public void SetActive(bool enabled){active=enabled;if(disposed)return;Collapse();Reposition();UpdatePolling();}
  public void Expand(){if(!active||disposed)return;hideTimer.Stop();reveal.Observe(true,true,false,DateTime.UtcNow);Reposition();bar.IsOpen=true;}
  public void Collapse(){hideTimer.Stop();reveal.Reset();volume.IsOpen=false;bar.IsOpen=false;}
  void ToggleVolume(){if(volume.IsOpen){volume.IsOpen=false;ScheduleHide();return;}var body=new StackPanel{Width=236,Margin=new Thickness(18)};body.Children.Add(UI.Text("音量",16));var controls=shell.VolumeControls(false);((FrameworkElement)controls).Margin=new Thickness(0,14,0,0);body.Children.Add(controls);var box=new Border{Background=C.Material("#F033363C","#F024272C"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(14),Child=body};box.MouseEnter+=(s,e)=>hideTimer.Stop();box.MouseLeave+=(s,e)=>ScheduleHide();box.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){volume.IsOpen=false;e.Handled=true;}};volume.Child=box;volume.IsOpen=true;}
  public void Dispose(){if(disposed)return;Collapse();pointerTimer.Stop();disposed=true;window.SizeChanged-=Sized;window.LocationChanged-=Moved;window.Deactivated-=Deactivated;window.Activated-=Activated;window.StateChanged-=StateChanged;window.IsVisibleChanged-=VisibilityChanged;}
 }
}
