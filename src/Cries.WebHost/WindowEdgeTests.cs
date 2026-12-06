using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Shell;
using Cries.Chrome;
class WindowEdgeTests {
 static int passed,result;static void Check(bool okay,string name){if(!okay)throw new Exception(name);passed++;}
 [DllImport("user32.dll")]static extern bool IsWindow(IntPtr h);
 [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")]static extern IntPtr Style(IntPtr h,int index);
 [DllImport("user32.dll")]static extern int GetWindowRgn(IntPtr h,IntPtr r);
 [DllImport("gdi32.dll")]static extern IntPtr CreateRectRgn(int l,int t,int r,int b);
 [DllImport("gdi32.dll")]static extern bool DeleteObject(IntPtr r);
 static void Raster(){foreach(int radius in new[]{16,20,24,25,30,40}){
  var colors=new[]{Color.FromRgb(71,81,91),Color.FromRgb(15,20,25)};var basePixels=WindowEdgeSmoothing.Raster(radius,0,colors[0],colors[1],1.25);
  Check(Enumerable.Range(0,radius*radius).Count(i=>basePixels[i*4+3]>0&&basePixels[i*4+3]<255)>4,"fractional antialias coverage missing");
  Check(Enumerable.Range(0,radius*radius).All(i=>basePixels[i*4]<=basePixels[i*4+3]&&basePixels[i*4+1]<=basePixels[i*4+3]&&basePixels[i*4+2]<=basePixels[i*4+3]),"invalid premultiplied alpha");
  for(int corner=1;corner<4;corner++){var mirror=WindowEdgeSmoothing.Raster(radius,corner,colors[0],colors[1],1.25);bool same=true;for(int y=0;y<radius;y++)for(int x=0;x<radius;x++)for(int c=0;c<4;c++){int sx=(corner&1)==0?x:radius-1-x,sy=(corner&2)==0?y:radius-1-y;if(mirror[(y*radius+x)*4+c]!=basePixels[(sy*radius+sx)*4+c])same=false;}Check(same,"corner reflection differs");}
 }}
 [STAThread]static int Main(string[] args){try{
  Raster();if(args.Contains("--raster-only")){Console.WriteLine("{\"passed\":"+passed+",\"scope\":\"Owned fractional-alpha/premultiplication/mirror checks across six physical radii\"}");return 0;}
  var app=new Application();var window=new Window{Width=480,Height=360,Left=-32000,Top=-32000,WindowStartupLocation=WindowStartupLocation.Manual,ShowInTaskbar=false,ShowActivated=false,WindowStyle=WindowStyle.None,Background=Brushes.DarkSlateGray};
  WindowChrome.SetWindowChrome(window,new WindowChrome{CaptionHeight=0,CornerRadius=new CornerRadius(0),ResizeBorderThickness=new Thickness(5)});
  var edge=WindowEdgeSmoothing.Attach(window,16,Color.FromRgb(65,69,75),Color.FromRgb(37,40,45),Color.FromRgb(16,18,22));
  window.Loaded+=async(s,e)=>{try{
   await Task.Delay(250);Check(edge.VisibleCorners==4,"passive corner windows not ready");var handle=new WindowInteropHelper(window).Handle;
   Check((Style(handle,-20).ToInt64()&0x80000)==0,"main window became layered");
   var corners=(IntPtr[])typeof(WindowEdgeSmoothing).GetField("corners",BindingFlags.Instance|BindingFlags.NonPublic).GetValue(edge);
   Check(corners.All(h=>IsWindow(h)&&(Style(h,-20).ToInt64()&(0x80000|0x20|0x8000000|0x80))==(0x80000|0x20|0x8000000|0x80)),"passive/input-transparent layer styles missing");
   int moves=edge.Moves,rebuilds=edge.Rebuilds;await Task.Delay(500);Check(edge.Moves-moves<=1&&edge.Rebuilds==rebuilds,"idle window keeps rebuilding");
   window.Width+=40;await Task.Delay(200);Check(edge.Rebuilds==rebuilds+1,"resize not reconciled once");
   WindowEdgeSmoothing.Suspend(window,true);await Task.Delay(200);Check(edge.VisibleCorners==0,"fullscreen corner surfaces still visible");
   var region=CreateRectRgn(0,0,0,0);try{Check(GetWindowRgn(handle,region)==0,"fullscreen retains rounded clipping");}finally{DeleteObject(region);}
   WindowEdgeSmoothing.Suspend(window,false);await Task.Delay(200);Check(edge.VisibleCorners==4,"windowed corners not restored");
   window.Close();Check(corners.All(h=>!IsWindow(h)),"corner windows leaked after owner close");
   File.WriteAllText(args[0],"{\"passed\":"+passed+",\"scope\":\"Owned Win10 window lifecycle, opaque main HWND, passive tiny corners, idle stability, resize, fullscreen and destruction\"}");
  }catch(Exception error){result=1;File.WriteAllText(args[0],error.ToString());window.Close();}};
  app.Run(window);return result;
 }catch(Exception error){Console.Error.WriteLine(error);return 1;}}
}
