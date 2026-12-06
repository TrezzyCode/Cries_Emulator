using System;
using System.Collections;
using System.Collections.Generic;
using System.ComponentModel;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Data;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Markup;
using System.Windows.Shapes;
using System.Windows.Shell;
using System.Windows.Threading;
using System.Web.Script.Serialization;

namespace Cries.Desktop {
 internal static class R {
  const BindingFlags Flags=BindingFlags.Instance|BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic;
  public static object Get(object obj,string name){if(obj==null)return null;for(var t=obj.GetType();t!=null;t=t.BaseType){var f=t.GetField(name,Flags|BindingFlags.DeclaredOnly);if(f!=null)return f.GetValue(obj);var p=t.GetProperty(name,Flags|BindingFlags.DeclaredOnly);if(p!=null)return p.GetValue(obj,null);}return null;}
  public static void Set(object obj,string name,object value){for(var t=obj.GetType();t!=null;t=t.BaseType){var p=t.GetProperty(name,Flags|BindingFlags.DeclaredOnly);if(p!=null){p.SetValue(obj,value,null);return;}}throw new MissingMemberException(name);}
  public static object Call(object obj,string name,params object[] args){if(obj==null)throw new InvalidOperationException("Native controller is not ready: "+name);for(var t=obj.GetType();t!=null;t=t.BaseType){var ms=t.GetMethods(Flags|BindingFlags.DeclaredOnly).Where(m=>m.Name==name&&m.GetParameters().Length==args.Length);foreach(var m in ms){var p=m.GetParameters();if(p.Select((v,i)=>args[i]==null||v.ParameterType.IsInstanceOfType(args[i])).All(v=>v))return m.Invoke(obj,args);}}throw new MissingMethodException(obj.GetType().FullName,name);}
 }
 internal static class UI {
  public static readonly Brush Bg=Brush("#101113"),Surface=Brush("#202225"),Raised=Brush("#2B2E32"),Line=Brush("#41454B"),Ink=Brush("#F1F2F4"),Muted=Brush("#A6ABB1");
  public static Brush Brush(string hex){var b=(SolidColorBrush)new BrushConverter().ConvertFromString(hex);b.Freeze();return b;}
  public static TextBlock Text(string s,double size=14,Brush color=null){return new TextBlock{Text=s,FontSize=size,Foreground=color??Ink,FontFamily=new FontFamily("Segoe UI, Microsoft YaHei UI"),VerticalAlignment=VerticalAlignment.Center};}
  public static Border Box(UIElement child,Brush bg=null,double radius=8){return new Border{Background=bg??Surface,BorderBrush=Line,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(radius),Child=child};}
  public static BitmapImage Bitmap(string path){if(!File.Exists(path))return null;var b=new BitmapImage();b.BeginInit();b.CacheOption=BitmapCacheOption.OnLoad;b.UriSource=new Uri(path,UriKind.Absolute);b.EndInit();b.Freeze();return b;}
  public static void DarkCombo(ComboBox box){
   box.Foreground=Ink;box.Background=Raised;box.BorderBrush=Line;
   box.Template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='ComboBox'><Grid><Border Background='#1C2025' BorderBrush='#343B43' BorderThickness='1' CornerRadius='6'/><ContentPresenter IsHitTestVisible='False' Content='{TemplateBinding SelectionBoxItem}' ContentTemplate='{TemplateBinding SelectionBoxItemTemplate}' Margin='12,0,28,0' VerticalAlignment='Center'/><ToggleButton IsChecked='{Binding IsDropDownOpen,RelativeSource={RelativeSource TemplatedParent},Mode=TwoWay}' Focusable='False' HorizontalAlignment='Stretch' Background='Transparent' BorderThickness='0'><ToggleButton.Template><ControlTemplate TargetType='ToggleButton'><Border Background='Transparent'><Path Data='M0,0 L4,4 L8,0' Stroke='#EDF0F2' StrokeThickness='1.4' HorizontalAlignment='Right' Margin='0,0,12,0' VerticalAlignment='Center'/></Border></ControlTemplate></ToggleButton.Template></ToggleButton><Popup Name='PART_Popup' IsOpen='{TemplateBinding IsDropDownOpen}' Placement='Bottom' AllowsTransparency='True' Focusable='False' PopupAnimation='None'><Border Background='#1C2025' BorderBrush='#343B43' BorderThickness='1' Padding='4' MinWidth='{Binding ActualWidth,RelativeSource={RelativeSource TemplatedParent}}'><ScrollViewer MaxHeight='240'><ItemsPresenter/></ScrollViewer></Border></Popup></Grid></ControlTemplate>");
   var style=new Style(typeof(ComboBoxItem));style.Setters.Add(new Setter(Control.ForegroundProperty,Ink));style.Setters.Add(new Setter(Control.PaddingProperty,new Thickness(10,7,10,7)));var template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='ComboBoxItem'><Border Name='box' Background='Transparent' Padding='{TemplateBinding Padding}' CornerRadius='4'><ContentPresenter/></Border><ControlTemplate.Triggers><Trigger Property='IsHighlighted' Value='True'><Setter TargetName='box' Property='Background' Value='#343B43'/></Trigger><Trigger Property='IsSelected' Value='True'><Setter TargetName='box' Property='Background' Value='#343B43'/></Trigger></ControlTemplate.Triggers></ControlTemplate>");style.Setters.Add(new Setter(Control.TemplateProperty,template));box.ItemContainerStyle=style;
  }
  public static void DarkSlider(Slider slider){slider.Template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='Slider'><Grid Height='22'><Track Name='PART_Track' Minimum='{TemplateBinding Minimum}' Maximum='{TemplateBinding Maximum}' Value='{TemplateBinding Value}'><Track.DecreaseRepeatButton><RepeatButton Command='Slider.DecreaseLarge' Focusable='False'><RepeatButton.Template><ControlTemplate><Border Background='#EDF0F2' Height='3' CornerRadius='1'/></ControlTemplate></RepeatButton.Template></RepeatButton></Track.DecreaseRepeatButton><Track.Thumb><Thumb Width='15' Height='15'><Thumb.Template><ControlTemplate><Ellipse Fill='#EDF0F2'/></ControlTemplate></Thumb.Template></Thumb></Track.Thumb><Track.IncreaseRepeatButton><RepeatButton Command='Slider.IncreaseLarge' Focusable='False'><RepeatButton.Template><ControlTemplate><Border Background='#343B43' Height='3' CornerRadius='1'/></ControlTemplate></RepeatButton.Template></RepeatButton></Track.IncreaseRepeatButton></Track></Grid></ControlTemplate>");}
  public static void DarkCheck(CheckBox check){check.Template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='CheckBox'><StackPanel Orientation='Horizontal' Background='Transparent'><Border Name='track' Width='36' Height='20' Background='#343B43' CornerRadius='10'><Ellipse Name='knob' Fill='#A6AFB8' Width='14' Height='14' Margin='3' HorizontalAlignment='Left'/></Border><ContentPresenter Margin='12,0,0,0' VerticalAlignment='Center'/></StackPanel><ControlTemplate.Triggers><Trigger Property='IsChecked' Value='True'><Setter TargetName='track' Property='Background' Value='#EDF0F2'/><Setter TargetName='knob' Property='Fill' Value='#101216'/><Setter TargetName='knob' Property='HorizontalAlignment' Value='Right'/></Trigger></ControlTemplate.Triggers></ControlTemplate>");}
  public static Image Logo(double width){return MetallicLogo.Create(width);}
  public static void Chrome(Window window){window.UseLayoutRounding=true;window.SnapsToDevicePixels=true;WindowChrome.SetWindowChrome(window,new WindowChrome{CaptionHeight=0,GlassFrameThickness=new Thickness(0),ResizeBorderThickness=new Thickness(5),CornerRadius=new CornerRadius(0),UseAeroCaptionButtons=false});Cries.Chrome.WindowEdgeSmoothing.Attach(window,16,Color.FromRgb(65,69,75),Color.FromRgb(37,40,45),Color.FromRgb(16,18,22));}
  public static Button Button(UIElement content,string label,Action<Button> action,double width=34,double height=32){var b=new Button{Content=content,Width=width,Height=height,Background=Brushes.Transparent,Foreground=Ink,BorderThickness=new Thickness(0),Padding=new Thickness(5),ToolTip=new ToolTip{Content=label,Background=Surface,Foreground=Ink,BorderBrush=Line,Padding=new Thickness(8,5,8,5)},Cursor=Cursors.Hand,Focusable=true};AutomationProperties.SetName(b,label);bool pressed=false;b.Click+=(s,e)=>action(b);b.PreviewMouseLeftButtonDown+=(s,e)=>{e.Handled=true;pressed=true;b.Focus();};b.MouseLeave+=(s,e)=>pressed=false;b.PreviewMouseLeftButtonUp+=(s,e)=>{e.Handled=true;if(pressed){pressed=false;b.RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));}};var template=new ControlTemplate(typeof(Button));var border=new FrameworkElementFactory(typeof(Border));border.SetValue(Border.CornerRadiusProperty,new CornerRadius(8));border.SetBinding(Border.BackgroundProperty,new Binding("Background"){RelativeSource=new RelativeSource(RelativeSourceMode.TemplatedParent)});var cp=new FrameworkElementFactory(typeof(ContentPresenter));cp.SetValue(FrameworkElement.HorizontalAlignmentProperty,HorizontalAlignment.Center);cp.SetValue(FrameworkElement.VerticalAlignmentProperty,VerticalAlignment.Center);border.AppendChild(cp);template.VisualTree=border;var hover=new Trigger{Property=UIElement.IsMouseOverProperty,Value=true};hover.Setters.Add(new Setter(Control.BackgroundProperty,Raised));template.Triggers.Add(hover);var focus=new Trigger{Property=UIElement.IsKeyboardFocusedProperty,Value=true};focus.Setters.Add(new Setter(Control.BackgroundProperty,Raised));template.Triggers.Add(focus);var disabled=new Trigger{Property=UIElement.IsEnabledProperty,Value=false};disabled.Setters.Add(new Setter(UIElement.OpacityProperty,0.4));template.Triggers.Add(disabled);b.Template=template;return b;}
  public static FrameworkElement Icon(string key,double size=19){string d;switch(key){
   case "back":d="M21,12H3 M10,5L3,12 10,19";break;
   case "home":d="M2,11L12,2 22,11 M5,9V22H19V9 M9,22V14H15V22";break;
   case "keyboard":d="M2,5H22V19H2Z M5,9H7 M10,9H12 M15,9H17 M19,9H20 M5,12H7 M10,12H12 M15,12H17 M5,16H19";break;
   case "cursor":d="M4,2L20,12 12,14 8,22Z M16,17V23 M13,20H19";break;
   case "fullscreen":d="M9,3H3V9 M15,3H21V9 M21,15V21H15 M9,21H3V15";break;
   case "volume":d="M3,9H7L12,4V20L7,15H3Z M16,8Q21,12 16,16 M19,4Q28,12 19,20";break;
   case "camera":d="M2,7H7L9,4H15L17,7H22V20H2Z M16,13A4,4 0 1 1 8,13A4,4 0 1 1 16,13";break;
   case "video":d="M2,5H16V19H2Z M16,10L22,6V18L16,14";break;
   case "settings":d="M12,2L15,5 19,4 20,8 23,10 21,14 22,18 18,20 15,20 12,23 9,20 5,20 3,16 4,12 2,9 5,6 8,6Z M16,12A4,4 0 1 1 8,12A4,4 0 1 1 16,12";break;
   case "apps":d="M3,3H9V9H3Z M15,3H21V9H15Z M3,15H9V21H3Z M15,15H21V21H15Z";break;
   case "folder":d="M2,6H10L12,9H22V21H2Z M2,6V3H10L12,6H21V9";break;
   case "install":d="M4,8H2V22H22V8H20 M12,2V16 M7,11L12,16 17,11";break;
   case "multi":d="M3,8H17V22H3Z M8,8V2H22V17H17";break;
   case "macro":d="M3,3H21V21H3Z M9,7L17,12 9,17Z";break;
   case "rotate":d="M8,4H17V21H8Z M3,8Q0,13 4,17 M4,13V17H0 M21,8Q25,12 21,17 M21,12V8H25";break;
   case "play":d="M5,2L22,12 5,22Z M5,2L16,16 M5,22L16,8";break;
   case "controls":d="M3,5H21 M3,12H21 M3,19H21 M8,2V8 M16,9V15 M10,16V22";break;
   case "monitor":d="M2,3H22V17H2Z M12,17V22 M7,22H17";break;
   case "performance":d="M4,19A10,10 0 1 1 20,19 M12,12L18,6 M5,12H7 M12,3V5 M19,12H21";break;
   case "info":d="M22,12A10,10 0 1 1 2,12A10,10 0 1 1 22,12 M12,10V18 M12,6V7";break;
   case "viewmodel":d="M20,12A8,8 0 1 1 4,12A8,8 0 1 1 20,12 M12,1V6 M12,18V23 M1,12H6 M18,12H23";break;
   case "swap":d="M3,7H21 M16,2L21,7 16,12 M21,17H3 M8,12L3,17 8,22";break;
   case "crosshair":d="M12,2V8 M12,16V22 M2,12H8 M16,12H22";break;
   case "pencil":d="M4,16L15,5 20,10 9,21 3,22Z M13,7L18,12 M16,4L18,2 23,7 21,9";break;
   case "search":d="M17,10A7,7 0 1 1 3,10A7,7 0 1 1 17,10 M15,15L23,23";break;
   case "close":d="M5,5L19,19 M5,19L19,5";break;
   case "max":d="M4,4H20V20H4Z";break;
   case "min":d="M4,16H20";break;
   default:d="M3,3H21V21H3Z";break;
  }return new Viewbox{Width=size,Height=size,Child=new System.Windows.Shapes.Path{Data=Geometry.Parse(d),Stroke=Ink,StrokeThickness=1.5,StrokeLineJoin=PenLineJoin.Round,Width=26,Height=26,Stretch=Stretch.Uniform}};}
  public static void Detach(FrameworkElement e){var parent=e.Parent;if(parent is Panel)((Panel)parent).Children.Remove(e);else if(parent is ContentControl)((ContentControl)parent).Content=null;else if(parent is Decorator)((Decorator)parent).Child=null;}
 }
 internal sealed class AppItem {public string Name,Package,Image;}
 internal sealed class ModelLabel:IValueConverter {readonly object vm;readonly bool cpu;public ModelLabel(object viewModel,bool isCpu){vm=viewModel;cpu=isCpu;}public object Convert(object value,Type t,object p,CultureInfo c){if(value==null)return "";if(!cpu&&System.Convert.ToInt32(R.Get(value,"PerformanceSettingType")??0)==3)return "自定义";int n=System.Convert.ToInt32(R.Get(value,cpu?"CoreCount":"RAM")??0);if(n<=0)n=System.Convert.ToInt32(R.Get(vm,cpu?"CoreCount":"Ram")??0);return n>0?n+(cpu?" 核":" MB"):System.Convert.ToString(R.Get(value,"DisplayText"));}public object ConvertBack(object value,Type t,object p,CultureInfo c){throw new NotSupportedException();}}

}

