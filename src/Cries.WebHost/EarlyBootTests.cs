using System;
using System.IO;
using System.Reflection;
using System.Reflection.Emit;
using System.Collections;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
public class FirstFrameWindow:Window{public bool mGuestBootCompleted;}
public class FirstFrameWelcome:UserControl{public Window ParentWindow{get;set;}public Border mBackground=new Border();}
class EarlyBootTests {
 static int passed,result;static void Check(bool condition,string message){if(!condition)throw new Exception(message);passed++;}
 static RenderTargetBitmap Shot(FrameworkElement element,string file){element.UpdateLayout();var image=new RenderTargetBitmap(900,540,96,96,PixelFormats.Pbgra32);image.Render(element);var png=new PngBitmapEncoder();png.Frames.Add(BitmapFrame.Create(image));using(var stream=File.Create(file))png.Save(stream);return image;}
 static bool Red(RenderTargetBitmap image){var pixel=new byte[4];image.CopyPixels(new Int32Rect(20,200,1,1),pixel,4,0);return pixel[2]>180&&pixel[1]<80&&pixel[0]<80;}
 [STAThread]static int Main(string[] a){
  Directory.CreateDirectory(a[1]);var asm=Assembly.LoadFrom(a[0]);var entry=asm.GetType("Cries.Desktop.Entry",true);var curtain=asm.GetType("Cries.Desktop.EarlyBootCurtain",true);
  AppDomain.CurrentDomain.DefineDynamicAssembly(new AssemblyName("HD-Common"),AssemblyBuilderAccess.Run);
  var shells=(IDictionary)entry.GetField("shells",BindingFlags.Static|BindingFlags.NonPublic).GetValue(null);bool deferred=false,nativeLoaded=false,nativeBeforeReplacement=false;
  var app=new Application();var window=new FirstFrameWindow{Width=900,Height=540,Left=-32000,Top=-32000,WindowStartupLocation=WindowStartupLocation.Manual,ShowActivated=false,ShowInTaskbar=false,WindowStyle=WindowStyle.None};
  var before=new FirstFrameWindow();var prior=new FirstFrameWelcome{ParentWindow=before,Content=new Grid{Background=Brushes.Red}};before.Content=prior;
  entry.GetMethod("AttachLoading").Invoke(null,new object[]{prior});entry.GetMethod("PrepareWindow").Invoke(null,new object[]{before});
  Check(prior.Visibility==Visibility.Hidden,"Pre-constructor loading bypassed the initial curtain");
  curtain.GetMethod("ChromeReady").Invoke(null,new object[]{before});Check(prior.Visibility==Visibility.Visible,"Already attached loading readiness was lost across curtain creation");before.Close();
  var original=new Grid{Background=Brushes.Red};var welcome=new FirstFrameWelcome{ParentWindow=window,Content=original};window.Content=welcome;
  entry.GetMethod("PrepareWindow").Invoke(null,new object[]{window});
  Check(welcome.Visibility==Visibility.Hidden,"Original content was not hidden before Show");
  window.Loaded+=(s,e)=>{entry.GetMethod("AttachWindow").Invoke(null,new object[]{window});deferred=!shells.Contains(window);};
  welcome.Loaded+=(s,e)=>{nativeLoaded=true;nativeBeforeReplacement=!shells.Contains(window);};
  window.ContentRendered+=async(s,e)=>{try{
   Check(deferred,"Replacement shell ran synchronously inside the parent Loaded event");
   Check(nativeLoaded&&nativeBeforeReplacement,"Original child Loaded callback ran after replacement initialization");
   Check(!Red(Shot((FrameworkElement)window.Content,Path.Combine(a[1],"first-frame.png"))),"Original red sentinel leaked into the first rendered frame");
   curtain.GetMethod("ChromeReady").Invoke(null,new object[]{window});Check(welcome.Visibility==Visibility.Hidden,"Chrome readiness alone exposed old content");
   entry.GetMethod("AttachLoading").Invoke(null,new object[]{welcome});Check(welcome.Visibility==Visibility.Visible,"Ready replacement content did not reveal the original preserved subtree");
   var layer=welcome.Content as Grid;Check(layer!=null&&layer.Children.Count==2&&object.ReferenceEquals(layer.Children[0],original),"Boot replacement did not preserve original content");
   await Task.Delay(100);Check(shells.Contains(window),"Replacement shell did not resume after native Loaded callbacks");
   Check(!Red(Shot((FrameworkElement)window.Content,Path.Combine(a[1],"replacement-loading.png"))),"Native replacement left an uncovered old frame");
   window.mGuestBootCompleted=true;await Task.Delay(450);Check(layer.Children.Count==1&&object.ReferenceEquals(layer.Children[0],original),"Completion did not restore preserved content");
   File.WriteAllText(Path.Combine(a[1],"report.json"),"{\"passed\":"+passed+",\"scope\":\"Owned WPF first-frame legacy sentinel hidden; actual Entry defers replacement until original child Loaded callbacks; chrome AND content handoff and preserved native completion\"}");
  }catch(Exception error){result=1;File.WriteAllText(Path.Combine(a[1],"failure.txt"),error.ToString());}finally{window.Close();}};
  window.Show();app.Run();return result;
 }
}
