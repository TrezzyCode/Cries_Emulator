using System;using System.Collections.Generic;using System.Windows;using System.Windows.Media;using System.Windows.Threading;
namespace Cries.Desktop {
 internal static class CrosshairLayout {
  public static Rect Position(double width,double height,double guestWidth,double guestHeight,double x,double y){var fit=KeyHintLayout.Fit(width,height,guestWidth,guestHeight);const double side=128;if(fit.IsEmpty||fit.Width<side||fit.Height<side)return Rect.Empty;return new Rect(Math.Max(fit.Left,Math.Min(fit.Right-side,fit.X+fit.Width/2+x-side/2)),Math.Max(fit.Top,Math.Min(fit.Bottom-side,fit.Y+fit.Height/2+y-side/2)),side,side);}
  public static bool Show(bool game,bool enabled,bool visible,bool minimized,bool foreground,bool suppressed){return game&&enabled&&visible&&!minimized&&foreground&&!suppressed;}
 }
 internal sealed class CrosshairDrawing:FrameworkElement {
  CrosshairValues value=new CrosshairValues();public CrosshairValues Value {get{return value.Copy();}set{value.Validate();this.value=value.Copy();InvalidateVisual();}}
  readonly Func<Matrix> deviceScale;
  public CrosshairDrawing():this(null){}
  internal CrosshairDrawing(Func<Matrix> scale){deviceScale=scale;Width=Height=128;IsHitTestVisible=false;SnapsToDevicePixels=true;}
  static Rect Snap(Rect r,double sx,double sy){return new Rect(Math.Round(r.X*sx,MidpointRounding.AwayFromZero)/sx,Math.Round(r.Y*sy,MidpointRounding.AwayFromZero)/sy,Math.Max(1,Math.Round(r.Width*sx,MidpointRounding.AwayFromZero))/sx,Math.Max(1,Math.Round(r.Height*sy,MidpointRounding.AwayFromZero))/sy);}
  protected override void OnRender(DrawingContext dc){
   base.OnRender(dc);var v=value;var brush=new SolidColorBrush((Color)ColorConverter.ConvertFromString(v.ColorHex));brush.Freeze();
   var source=PresentationSource.FromVisual(this);var scale=deviceScale!=null?deviceScale():source!=null?source.CompositionTarget.TransformToDevice:Matrix.Identity;double sx=Math.Abs(scale.M11),sy=Math.Abs(scale.M22);if(!ViewmodelValues.Finite(sx)||!ViewmodelValues.Finite(sy)||sx<=0||sy<=0)return;double ex=1/sx,ey=1/sy;
   dc.PushOpacity(v.Opacity);double cx=ActualWidth/2,cy=ActualHeight/2,t=v.Thickness,l=v.Length,g=v.Gap;bool joinedDot=false;var borders=new List<Action>();var fills=new List<Action>();
   // Build the whole silhouette first. A later arm's black outline must never
   // paint over an earlier arm's color at the zero-gap intersection.
   Action<Rect> rectangle=r=>{r=Snap(r,sx,sy);if(v.Outline)borders.Add(()=>dc.DrawRectangle(Brushes.Black,null,new Rect(r.X-ex,r.Y-ey,r.Width+2*ex,r.Height+2*ey)));fills.Add(()=>dc.DrawRectangle(brush,null,r));};
   Action<double,double,double> dot=(x,y,r)=>{var box=Snap(new Rect(x-r,y-r,2*r,2*r),sx,sy);
    if(joinedDot){double w=box.Width*sx,h=box.Height*sy,tw=Math.Max(1,Math.Round(t*sx,MidpointRounding.AwayFromZero)),th=Math.Max(1,Math.Round(t*sy,MidpointRounding.AwayFromZero));if((int)Math.Round(w)%2!=(int)tw%2)w++;if((int)Math.Round(h)%2!=(int)th%2)h++;box=new Rect(x-w/(2*sx),y-h/(2*sy),w/sx,h/sy);}
    // At one/two physical pixels, an AA ellipse has no solid interior. Over
    // black outline it becomes gray even at 100% opacity. Use the solid pixel
    // footprint at that scale; larger dots and rings retain smooth curves.
    // A crosshair's center mark shares the arm grid. Its solid pixel footprint
    // avoids a separately antialiased circle introducing directional coverage.
    if(joinedDot||box.Width*sx<=2.01&&box.Height*sy<=2.01){rectangle(box);return;}var center=new Point(box.X+box.Width/2,box.Y+box.Height/2);if(v.Outline)borders.Add(()=>dc.DrawEllipse(Brushes.Black,null,center,box.Width/2+ex,box.Height/2+ey));fills.Add(()=>dc.DrawEllipse(brush,null,center,box.Width/2,box.Height/2));
   };
   if(v.Shape=="Dot")dot(cx,cy,v.DotSize/2);else if(v.Shape=="Ring"){double r=g+l/2;if(v.Outline)borders.Add(()=>dc.DrawEllipse(null,new Pen(Brushes.Black,t+2*ex),new Point(cx,cy),r,r));fills.Add(()=>dc.DrawEllipse(null,new Pen(brush,t),new Point(cx,cy),r,r));}else{
    // Quantize one center band, then mirror equal lengths/gaps from its edges.
    // Independent rounding of the four arms shifts odd widths by half a pixel.
    double tw=Math.Max(1,Math.Round(t*sx,MidpointRounding.AwayFromZero)),th=Math.Max(1,Math.Round(t*sy,MidpointRounding.AwayFromZero));double bx=Math.Round(cx*sx-tw/2,MidpointRounding.AwayFromZero),by=Math.Round(cy*sy-th/2,MidpointRounding.AwayFromZero);double lx=Math.Max(1,Math.Round(l*sx,MidpointRounding.AwayFromZero)),ly=Math.Max(1,Math.Round(l*sy,MidpointRounding.AwayFromZero)),gx=Math.Round(g*sx,MidpointRounding.AwayFromZero),gy=Math.Round(g*sy,MidpointRounding.AwayFromZero);cx=(bx+tw/2)/sx;cy=(by+th/2)/sy;
    rectangle(new Rect((bx-gx-lx)/sx,by/sy,lx/sx,th/sy));rectangle(new Rect((bx+tw+gx)/sx,by/sy,lx/sx,th/sy));rectangle(new Rect(bx/sx,(by+th+gy)/sy,tw/sx,ly/sy));if(v.Shape!="T")rectangle(new Rect(bx/sx,(by-gy-ly)/sy,tw/sx,ly/sy));if(gx==0||gy==0)rectangle(new Rect(bx/sx,by/sy,tw/sx,th/sy));joinedDot=true;
   }
   if(v.CenterDot&&v.Shape!="Dot")dot(cx,cy,v.DotSize/2);foreach(var border in borders)border();foreach(var fill in fills)fill();dc.Pop();
  }
 }
 internal sealed class CrosshairOverlay:IDisposable {
  readonly Shell shell;readonly Func<bool> foreground;readonly DispatcherTimer timer;Window layer;CrosshairDrawing drawing;CrosshairValues preview;bool disposed,failed;
  internal bool Calibrating;public CrosshairDocument Document {get;private set;}public string LoadError {get;private set;}
  public CrosshairValues Value {get{return preview!=null?preview.Copy():Document!=null?Document.Values:new CrosshairValues();}}
  public CrosshairOverlay(Shell owner):this(owner,NativeSurface.IsForeground){}
  internal CrosshairOverlay(Shell owner,Func<bool> probe){shell=owner;foreground=probe;try{Document=new CrosshairDocument(CrosshairDocument.Location(shell.Bridge.Root,shell.Bridge.Vm),shell.Bridge.Vm);}catch(Exception e){LoadError=e.Message;Entry.Log("crosshair-read",e);}timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(200)};timer.Tick+=(s,e)=>Sync();owner.Window.Activated+=Lifecycle;owner.Window.Deactivated+=Lifecycle;owner.Window.StateChanged+=Lifecycle;owner.Window.LocationChanged+=Lifecycle;owner.Window.SizeChanged+=Sized;owner.Window.IsVisibleChanged+=Visible;}
  void Lifecycle(object s,EventArgs e){Sync();}void Sized(object s,SizeChangedEventArgs e){Sync();}void Visible(object s,DependencyPropertyChangedEventArgs e){Sync();}
  public void Preview(CrosshairValues value){value.Validate();preview=value.Copy();if(drawing!=null)drawing.Value=preview;Sync();}
  public void Cancel(){preview=null;if(drawing!=null)drawing.Value=Value;Sync();}
  public void Commit(CrosshairValues value){if(Document==null)throw new InvalidOperationException(LoadError??"准星配置不可用");Document.Save(value);Cancel();}
  public void Toggle(){if(Document==null)throw new InvalidOperationException(LoadError??"准星配置不可用");var v=Document.Values;v.Enabled=!v.Enabled;Commit(v);}
  void Ensure(){if(layer!=null)return;drawing=new CrosshairDrawing{Value=Value};layer=new Window{Title="Cries 准星",Owner=shell.Window,WindowStyle=WindowStyle.None,ResizeMode=ResizeMode.NoResize,AllowsTransparency=true,Background=Brushes.Transparent,ShowInTaskbar=false,ShowActivated=false,Focusable=false,IsHitTestVisible=false,Content=drawing,Width=128,Height=128,Left=-10000,Top=-10000};layer.SourceInitialized+=(s,e)=>NativeSurface.MakePassive(layer);}
  public void Sync(){if(disposed)return;try{var v=Value;bool game=shell.Bridge.SelectedPackage=="com.axlebolt.standoff2"&&shell.Bridge.SelectedTab!=shell.Bridge.HomeTab;if(Calibrating||!CrosshairLayout.Show(game,v.Enabled&&v.Opacity>0,shell.Window.IsVisible,shell.Window.WindowState==WindowState.Minimized,foreground(),shell.HintsSuppressed)){timer.Stop();Hide();return;}if(!timer.IsEnabled)timer.Start();var viewport=R.Get(shell.Window,"mFrontendGrid") as FrameworkElement;if(viewport==null||!viewport.IsVisible){Hide();return;}var registry=R.Get(shell.Window,"EngineInstanceRegistry");var fit=CrosshairLayout.Position(viewport.ActualWidth,viewport.ActualHeight,Convert.ToDouble(R.Get(registry,"GuestWidth")),Convert.ToDouble(R.Get(registry,"GuestHeight")),v.OffsetX,v.OffsetY);var source=PresentationSource.FromVisual(shell.Window);if(fit.IsEmpty||source==null){Hide();return;}var point=source.CompositionTarget.TransformFromDevice.Transform(viewport.PointToScreen(fit.TopLeft));Ensure();if(layer.Left!=point.X)layer.Left=point.X;if(layer.Top!=point.Y)layer.Top=point.Y;if(!drawing.Value.Same(v))drawing.Value=v;if(!layer.IsVisible)layer.Show();failed=false;}catch(Exception e){Hide();if(!failed)Entry.Log("crosshair-overlay",e);failed=true;}}
  void Hide(){if(layer!=null&&layer.IsVisible)layer.Hide();}
  public void Dispose(){if(disposed)return;disposed=true;preview=null;timer.Stop();var w=shell.Window;w.Activated-=Lifecycle;w.Deactivated-=Lifecycle;w.StateChanged-=Lifecycle;w.LocationChanged-=Lifecycle;w.SizeChanged-=Sized;w.IsVisibleChanged-=Visible;if(layer!=null)layer.Close();}
 }
}
