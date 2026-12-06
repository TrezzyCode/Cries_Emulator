using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;

namespace Cries.Chrome {
 // Keep the game/WebView HWND opaque. Four tiny, passive layered windows draw
 // only the fractional boundary pixels missing from Win10's binary HRGN mask.
 // There is no frame timer, game capture, full-window alpha or render hook.
 public sealed class WindowEdgeSmoothing:IDisposable {
  static readonly Dictionary<Window,WindowEdgeSmoothing> attached=new Dictionary<Window,WindowEdgeSmoothing>();
  static readonly WndProc cornerProcedure=CornerProc;static ushort registered;
  readonly Window owner;readonly double logicalRadius;readonly Color stroke,top,bottom;
  readonly IntPtr[] corners=new IntPtr[4];IntPtr desired;HwndSource source;bool queued,closed,suspended;
  int cachedWidth,cachedHeight,cachedRadius;double cachedDpi;
  public int Rebuilds {get;private set;}public int Moves {get;private set;}public int VisibleCorners {get;private set;}
  [StructLayout(LayoutKind.Sequential)]struct Rect {public int Left,Top,Right,Bottom;}
  [StructLayout(LayoutKind.Sequential)]struct Point {public int X,Y;public Point(int x,int y){X=x;Y=y;}}
  [StructLayout(LayoutKind.Sequential)]struct Size {public int Width,Height;public Size(int w,int h){Width=w;Height=h;}}
  [StructLayout(LayoutKind.Sequential,Pack=1)]struct Blend {public byte Op,Flags,Alpha,Format;}
  [StructLayout(LayoutKind.Sequential)]struct BitmapHeader {public uint Size;public int Width,Height;public ushort Planes,BitCount;public uint Compression,ImageSize;public int XPels,YPels;public uint Used,Important;}
  [StructLayout(LayoutKind.Sequential)]struct BitmapInfo {public BitmapHeader Header;public uint Color;}
  [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)]struct WindowClass {public uint Size,Style;public WndProc Procedure;public int ClassExtra,WindowExtra;public IntPtr Instance,Icon,Cursor,Background;public string Menu,Name;public IntPtr SmallIcon;}
  delegate IntPtr WndProc(IntPtr h,int m,IntPtr w,IntPtr l);
  [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern IntPtr GetModuleHandle(string name);
  [DllImport("user32.dll",CharSet=CharSet.Unicode,SetLastError=true)]static extern ushort RegisterClassEx(ref WindowClass c);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern IntPtr CreateWindowEx(int ex,string cls,string name,uint style,int x,int y,int w,int h,IntPtr parent,IntPtr menu,IntPtr instance,IntPtr data);
  [DllImport("user32.dll")]static extern IntPtr DefWindowProc(IntPtr h,int m,IntPtr w,IntPtr l);
  [DllImport("user32.dll")]static extern bool DestroyWindow(IntPtr h);
  [DllImport("user32.dll")]static extern bool ShowWindow(IntPtr h,int command);
  [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect rect);
  [DllImport("user32.dll")]static extern uint GetDpiForWindow(IntPtr h);
  [DllImport("user32.dll")]static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int width,int height,uint flags);
  [DllImport("user32.dll")]static extern bool UpdateLayeredWindow(IntPtr h,IntPtr destination,ref Point position,ref Size size,IntPtr source,ref Point origin,uint key,ref Blend blend,uint flags);
  [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
  [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
  [DllImport("user32.dll")]static extern int GetWindowRgn(IntPtr h,IntPtr region);
  [DllImport("user32.dll")]static extern int SetWindowRgn(IntPtr h,IntPtr region,bool redraw);
  [DllImport("gdi32.dll")]static extern IntPtr CreateRectRgn(int left,int top,int right,int bottom);
  [DllImport("gdi32.dll")]static extern IntPtr CreateEllipticRgn(int left,int top,int right,int bottom);
  [DllImport("gdi32.dll")]static extern IntPtr CreateRoundRectRgn(int left,int top,int right,int bottom,int width,int height);
  [DllImport("gdi32.dll")]static extern int CombineRgn(IntPtr result,IntPtr first,IntPtr second,int mode);
  [DllImport("gdi32.dll")]static extern bool EqualRgn(IntPtr a,IntPtr b);
  [DllImport("gdi32.dll")]static extern bool PtInRegion(IntPtr region,int x,int y);
  [DllImport("gdi32.dll")]static extern bool DeleteObject(IntPtr value);
  [DllImport("gdi32.dll")]static extern IntPtr CreateCompatibleDC(IntPtr dc);
  [DllImport("gdi32.dll")]static extern bool DeleteDC(IntPtr dc);
  [DllImport("gdi32.dll")]static extern IntPtr SelectObject(IntPtr dc,IntPtr value);
  [DllImport("gdi32.dll")]static extern IntPtr CreateDIBSection(IntPtr dc,ref BitmapInfo info,uint usage,out IntPtr bits,IntPtr section,uint offset);

  public static WindowEdgeSmoothing Attach(Window window,double radius,Color border,Color upper,Color lower){WindowEdgeSmoothing current;if(attached.TryGetValue(window,out current))return current;current=new WindowEdgeSmoothing(window,radius,border,upper,lower);attached.Add(window,current);return current;}
  public static void Suspend(Window window,bool value){WindowEdgeSmoothing current;if(attached.TryGetValue(window,out current)){current.suspended=value;current.Queue();}}
  WindowEdgeSmoothing(Window window,double radius,Color border,Color upper,Color lower){owner=window;logicalRadius=radius;stroke=border;top=upper;bottom=lower;owner.SourceInitialized+=Initialized;owner.LocationChanged+=Changed;owner.SizeChanged+=Sized;owner.StateChanged+=Changed;owner.IsVisibleChanged+=VisibilityChanged;owner.Closed+=Closed;if(new WindowInteropHelper(owner).Handle!=IntPtr.Zero)Connect();}
  void Initialized(object s,EventArgs e){Connect();}void Changed(object s,EventArgs e){Queue();}void Sized(object s,SizeChangedEventArgs e){Queue();}void VisibilityChanged(object s,DependencyPropertyChangedEventArgs e){Queue();}void Closed(object s,EventArgs e){Dispose();}
  void Connect(){if(source!=null)return;source=HwndSource.FromHwnd(new WindowInteropHelper(owner).Handle);if(source!=null)source.AddHook(Message);Queue();}
  IntPtr Message(IntPtr h,int m,IntPtr w,IntPtr l,ref bool handled){if(m==0x47||m==0x2E0||m==0x18||m==0x86)Queue();return IntPtr.Zero;}
  void Queue(){if(closed||queued)return;queued=true;owner.Dispatcher.BeginInvoke(DispatcherPriority.Render,new Action(()=>{queued=false;if(!closed)try{Update();}catch{Fallback();}}));}
  static IntPtr CornerProc(IntPtr h,int m,IntPtr w,IntPtr l){if(m==0x84)return new IntPtr(-1);if(m==0x21)return new IntPtr(3);return DefWindowProc(h,m,w,l);}
  static void Register(){if(registered!=0)return;var c=new WindowClass{Size=(uint)Marshal.SizeOf(typeof(WindowClass)),Procedure=cornerProcedure,Instance=GetModuleHandle(null),Name="CriesPassiveCornerAA-v1"};registered=RegisterClassEx(ref c);if(registered==0&&Marshal.GetLastWin32Error()!=1410)throw new InvalidOperationException("Corner class unavailable");if(registered==0)registered=1;}
  void EnsureCorners(IntPtr parent){Register();for(int i=0;i<4;i++)if(corners[i]==IntPtr.Zero){corners[i]=CreateWindowEx(0x00080000|0x00000020|0x08000000|0x00000080,"CriesPassiveCornerAA-v1","",0x80000000,0,0,1,1,parent,IntPtr.Zero,GetModuleHandle(null),IntPtr.Zero);if(corners[i]==IntPtr.Zero)throw new InvalidOperationException("Corner surface unavailable");}}
  static void Position(int i,int width,int height,int radius,out int x,out int y){x=(i&1)==0?0:width-radius;y=(i&2)==0?0:height-radius;}
  static IntPtr Inner(int radius){return CreateEllipticRgn(2,2,2*radius-2,2*radius-2);}
  // Public pure raster for the owned alpha/mirror/DPI tests. Premultiplied BGRA.
  public static byte[] Raster(int radius,int corner,Color border,Color fill,double thickness){
   if(radius<4||radius>256||corner<0||corner>3)throw new ArgumentOutOfRangeException();
   var pixels=new byte[radius*radius*4];IntPtr inner=Inner(radius);try{
    for(int y=0;y<radius;y++)for(int x=0;x<radius;x++){
     int sx=(corner&1)==0?x:radius-1-x,sy=(corner&2)==0?y:radius-1-y;
     if(PtInRegion(inner,sx,sy))continue;int outerCount=0,fillCount=0;
     for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){double dx=sx+(xx+.5)/8-radius,dy=sy+(yy+.5)/8-radius,d=dx*dx+dy*dy;if(d<=radius*radius){outerCount++;if(d<=(radius-thickness)*(radius-thickness))fillCount++;}}
     int edgeCount=outerCount-fillCount,index=(y*radius+x)*4;
     pixels[index]=(byte)((fillCount*fill.B+edgeCount*border.B+32)/64);pixels[index+1]=(byte)((fillCount*fill.G+edgeCount*border.G+32)/64);pixels[index+2]=(byte)((fillCount*fill.R+edgeCount*border.R+32)/64);pixels[index+3]=(byte)((outerCount*255+32)/64);
    }
   }finally{DeleteObject(inner);}return pixels;
  }
  IntPtr Geometry(int width,int height,int radius){
   var result=CreateRectRgn(0,0,width,height);IntPtr inner=Inner(radius);try{
    for(int i=0;i<4;i++){int x,y;Position(i,width,height,radius,out x,out y);var cut=CreateRectRgn(x,y,x+radius,y+radius);try{CombineRgn(result,result,cut,4);}finally{DeleteObject(cut);}
     // The same mirrored binary predicate used by Raster owns every opaque
     // interior pixel. Scanline regions avoid GDI ellipse off-by-one reflection.
     for(int row=0;row<radius;row++){int first=-1,last=-1;for(int column=0;column<radius;column++){int sx=(i&1)==0?column:radius-1-column,sy=(i&2)==0?row:radius-1-row;if(PtInRegion(inner,sx,sy)){if(first<0)first=column;last=column;}}if(first>=0){var run=CreateRectRgn(x+first,y+row,x+last+1,y+row+1);try{CombineRgn(result,result,run,2);}finally{DeleteObject(run);}}}
    }return result;
   }catch{DeleteObject(result);throw;}finally{DeleteObject(inner);}
  }
  void Upload(int i,int radius,double dpi){
   var pixels=Raster(radius,i,stroke,i<2?top:bottom,dpi);IntPtr screen=GetDC(IntPtr.Zero),dc=IntPtr.Zero,bitmap=IntPtr.Zero,previous=IntPtr.Zero;
   try{dc=CreateCompatibleDC(screen);var info=new BitmapInfo{Header=new BitmapHeader{Size=40,Width=radius,Height=-radius,Planes=1,BitCount=32}};IntPtr bits;bitmap=CreateDIBSection(screen,ref info,0,out bits,IntPtr.Zero,0);if(bitmap==IntPtr.Zero||bits==IntPtr.Zero)throw new InvalidOperationException("Corner bitmap unavailable");Marshal.Copy(pixels,0,bits,pixels.Length);previous=SelectObject(dc,bitmap);var position=new Point(0,0);var size=new Size(radius,radius);var origin=new Point(0,0);var blend=new Blend{Alpha=255,Format=1};if(!UpdateLayeredWindow(corners[i],IntPtr.Zero,ref position,ref size,dc,ref origin,0,ref blend,2))throw new InvalidOperationException("Corner composition unavailable");
   }finally{if(previous!=IntPtr.Zero)SelectObject(dc,previous);if(bitmap!=IntPtr.Zero)DeleteObject(bitmap);if(dc!=IntPtr.Zero)DeleteDC(dc);if(screen!=IntPtr.Zero)ReleaseDC(IntPtr.Zero,screen);}
  }
  void Hide(){VisibleCorners=0;foreach(var h in corners)if(h!=IntPtr.Zero)ShowWindow(h,0);}
  void ApplyRegion(IntPtr handle){var current=CreateRectRgn(0,0,0,0);try{bool same=GetWindowRgn(handle,current)!=0&&EqualRgn(current,desired);if(same)return;var copy=CreateRectRgn(0,0,0,0);CombineRgn(copy,desired,IntPtr.Zero,5);if(SetWindowRgn(handle,copy,true)==0){DeleteObject(copy);throw new InvalidOperationException("Corner clipping unavailable");}}finally{DeleteObject(current);}}
  void Update(){
   IntPtr handle=new WindowInteropHelper(owner).Handle;if(handle==IntPtr.Zero)return;
   if(!owner.IsVisible||owner.WindowState==WindowState.Minimized){Hide();return;}
   if(suspended||owner.WindowState==WindowState.Maximized){Hide();var current=CreateRectRgn(0,0,0,0);try{if(GetWindowRgn(handle,current)!=0)SetWindowRgn(handle,IntPtr.Zero,true);}finally{DeleteObject(current);}return;}
   Rect bounds;if(!GetWindowRect(handle,out bounds))return;int width=bounds.Right-bounds.Left,height=bounds.Bottom-bounds.Top;double dpi=Math.Max(1,GetDpiForWindow(handle)/96d);int radius=(int)Math.Round(logicalRadius*dpi);if(width<radius*2||height<radius*2)return;
   EnsureCorners(handle);if(desired==IntPtr.Zero||width!=cachedWidth||height!=cachedHeight||radius!=cachedRadius||dpi!=cachedDpi){var next=Geometry(width,height,radius);for(int i=0;i<4;i++)Upload(i,radius,dpi);if(desired!=IntPtr.Zero)DeleteObject(desired);desired=next;cachedWidth=width;cachedHeight=height;cachedRadius=radius;cachedDpi=dpi;Rebuilds++;}
   ApplyRegion(handle);for(int i=0;i<4;i++){int x,y;Position(i,width,height,radius,out x,out y);SetWindowPos(corners[i],IntPtr.Zero,bounds.Left+x,bounds.Top+y,radius,radius,0x10|0x4|0x40);}
   VisibleCorners=4;Moves++;
  }
  void Fallback(){Hide();var handle=new WindowInteropHelper(owner).Handle;if(handle==IntPtr.Zero)return;Rect bounds;if(!GetWindowRect(handle,out bounds))return;int r=(int)Math.Round(logicalRadius*Math.Max(1,GetDpiForWindow(handle)/96d));var region=CreateRoundRectRgn(0,0,bounds.Right-bounds.Left,bounds.Bottom-bounds.Top,r*2,r*2);if(SetWindowRgn(handle,region,true)==0)DeleteObject(region);}
  public void Dispose(){if(closed)return;closed=true;Hide();foreach(var h in corners)if(h!=IntPtr.Zero)DestroyWindow(h);if(desired!=IntPtr.Zero){DeleteObject(desired);desired=IntPtr.Zero;}if(source!=null)source.RemoveHook(Message);owner.SourceInitialized-=Initialized;owner.LocationChanged-=Changed;owner.SizeChanged-=Sized;owner.StateChanged-=Changed;owner.IsVisibleChanged-=VisibilityChanged;owner.Closed-=Closed;attached.Remove(owner);}
 }
}
