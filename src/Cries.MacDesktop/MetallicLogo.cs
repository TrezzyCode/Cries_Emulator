using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Xml;

namespace Cries.Desktop {
 internal sealed class MetallicLogo {
  static readonly List<MetallicLogo> loaded=new List<MetallicLogo>();static bool reduced;static Window host;
  // Embed the original SVG so every size uses the same approved paths, without bitmap resampling.
  static readonly Geometry outline=ReadOutline();
  static Geometry ReadOutline(){var document=new XmlDocument();using(var stream=typeof(MetallicLogo).Assembly.GetManifestResourceStream("Cries.Wordmark.svg")){if(stream==null)throw new InvalidOperationException("Embedded Cries wordmark is missing.");document.Load(stream);}var group=new GeometryGroup{FillRule=FillRule.Nonzero};foreach(XmlNode node in document.GetElementsByTagName("path")){var geometry=Geometry.Parse(node.Attributes["d"].Value);var path=geometry as PathGeometry;if(path!=null&&node.Attributes["fill-rule"]!=null)path.FillRule=node.Attributes["fill-rule"].Value=="evenodd"?FillRule.EvenOdd:FillRule.Nonzero;group.Children.Add(geometry);}group.Freeze();return group;}
  readonly Image image;readonly TranslateTransform flow=new TranslateTransform();GeometryDrawing fill;LinearGradientBrush animatedBrush;bool running;
  MetallicLogo(Image target){image=target;var gradient=new LinearGradientBrush{StartPoint=new Point(0,0),EndPoint=new Point(1,0),SpreadMethod=GradientSpreadMethod.Repeat,RelativeTransform=flow};foreach(var stop in new[]{new[]{"0","#667D9B"},new[]{"0.24","#7FA6CA"},new[]{"0.38","#9CDBFF"},new[]{"0.50","#FFFFFF"},new[]{"0.62","#9CDBFF"},new[]{"0.76","#7FA6CA"},new[]{"1","#667D9B"}})gradient.GradientStops.Add(new GradientStop(((SolidColorBrush)UI.Brush(stop[1])).Color,double.Parse(stop[0],System.Globalization.CultureInfo.InvariantCulture)));var drawing=new DrawingGroup();var clipped=new DrawingGroup{ClipGeometry=outline};animatedBrush=gradient;fill=new GeometryDrawing(gradient,null,new RectangleGeometry(new Rect(0,0,948,300)));clipped.Children.Add(fill);drawing.Children.Add(clipped);drawing.Children.Add(new GeometryDrawing(Brushes.Transparent,null,new RectangleGeometry(new Rect(0,0,948,300))));image.Source=new DrawingImage(drawing);image.Loaded+=(s,e)=>{if(!loaded.Contains(this))loaded.Add(this);Update();};image.Unloaded+=(s,e)=>{Stop();loaded.Remove(this);};image.IsVisibleChanged+=(s,e)=>Update();}
  public static Image Create(double width){var image=new Image{Width=width,Stretch=Stretch.Uniform,Margin=new Thickness(10,3,12,3)};new MetallicLogo(image);return image;}
  public static void Configure(Window window,bool reduce){if(host!=window){if(host!=null)host.StateChanged-=StateChanged;host=window;if(host!=null)host.StateChanged+=StateChanged;}reduced=reduce;foreach(var logo in loaded.ToArray())logo.Update();}
  static void StateChanged(object s,EventArgs e){foreach(var logo in loaded.ToArray())logo.Update();}
  void Update(){bool animate=image.IsVisible&&image.IsLoaded&&!reduced&&(host==null||host.WindowState!=WindowState.Minimized);if(!animate){Stop();return;}if(running)return;if(fill!=null)fill.Brush=animatedBrush;var sweep=new DoubleAnimation(0,1,TimeSpan.FromSeconds(5)){RepeatBehavior=RepeatBehavior.Forever};Timeline.SetDesiredFrameRate(sweep,30);flow.BeginAnimation(TranslateTransform.XProperty,sweep);running=true;}
  void Stop(){flow.BeginAnimation(TranslateTransform.XProperty,null);flow.X=0.18;if(fill!=null)fill.Brush=UI.Brush("#CCD8E3");running=false;}
  public static void Release(Window window){if(host!=window)return;foreach(var logo in loaded.ToArray())logo.Stop();loaded.Clear();host.StateChanged-=StateChanged;host=null;}
 }
}
