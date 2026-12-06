using System;
using System.IO;
using System.Reflection;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
public class OwnedBootWindow:Window {public bool mGuestBootCompleted;}
public class OwnedWelcome:UserControl {public Window ParentWindow{get;set;}public Border mBackground=new Border();}
class BootSurfaceTests {
 static int result;
 static void Shot(FrameworkElement element,string path){element.Measure(new Size(900,540));element.Arrange(new Rect(0,0,900,540));element.UpdateLayout();var image=new RenderTargetBitmap(900,540,96,96,PixelFormats.Pbgra32);image.Render(element);var png=new PngBitmapEncoder();png.Frames.Add(BitmapFrame.Create(image));using(var stream=File.Create(path))png.Save(stream);}
 [STAThread]static int Main(string[] args){
  var app=new Application();var window=new OwnedBootWindow{Width=900,Height=540,Left=-32000,Top=-32000,ShowActivated=false,ShowInTaskbar=false,WindowStyle=WindowStyle.None};
  window.Loaded+=async(s,e)=>{try{
   Directory.CreateDirectory(args[2]);var assembly=Assembly.LoadFrom(args[0]);var boot=assembly.GetType("Cries.Desktop.BootSurface",true);
   var loading=(FrameworkElement)boot.GetMethod("Create").Invoke(null,new object[]{args[1],new Action(()=>{})});window.Content=loading;await Task.Delay(250);Shot(loading,Path.Combine(args[2],"06-native-startup.png"));
   var failure=(FrameworkElement)boot.GetMethod("Failure").Invoke(null,new object[]{new Action(()=>{}),new Action(()=>{}),new Action(()=>{})});window.Content=failure;await Task.Delay(100);Shot(failure,Path.Combine(args[2],"07-native-failure.png"));
   var original=new Grid();original.Children.Add(new TextBlock{Text="Owned existing content"});var welcome=new OwnedWelcome{ParentWindow=window,Content=original};window.Content=welcome;
   assembly.GetType("Cries.Desktop.Entry",true).GetMethod("AttachLoading").Invoke(null,new object[]{welcome});var layer=welcome.Content as Grid;if(layer==null||layer.Children.Count!=2||!object.ReferenceEquals(layer.Children[0],original))throw new Exception("Owned boot overlay did not preserve native content");
   window.mGuestBootCompleted=true;await Task.Delay(500);if(layer.Children.Count!=1||!object.ReferenceEquals(layer.Children[0],original))throw new Exception("Native completion did not remove startup cover");
   File.WriteAllText(Path.Combine(args[2],"native-boot-report.json"),"{\"passed\":3,\"scope\":\"Owned WPF startup/failure rendering and existing native content preserved across actual timer completion; no emulator started\"}");
  }catch(Exception error){result=1;File.WriteAllText(Path.Combine(args[2],"native-boot-failure.txt"),error.ToString());}finally{window.Close();}};
  app.Run(window);return result;
 }
}
