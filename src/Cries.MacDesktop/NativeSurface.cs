using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Input;

namespace Cries.Desktop {
 internal static class NativeSurface {
  [StructLayout(LayoutKind.Sequential)] internal struct ScreenPoint {public int X,Y;}
  [DllImport("user32.dll")] static extern bool GetCursorPos(out ScreenPoint point);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] static extern IntPtr SetFocus(IntPtr window);
  [DllImport("user32.dll")] static extern IntPtr GetFocus();
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);
  [DllImport("kernel32.dll")] static extern uint GetCurrentProcessId();
  static readonly uint currentProcessId=GetCurrentProcessId();
  [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")] static extern IntPtr GetWindowLong64(IntPtr window,int index);
  [DllImport("user32.dll",EntryPoint="SetWindowLongPtrW")] static extern IntPtr SetWindowLong64(IntPtr window,int index,IntPtr value);
  [DllImport("user32.dll",EntryPoint="GetWindowLongW")] static extern int GetWindowLong32(IntPtr window,int index);
  [DllImport("user32.dll",EntryPoint="SetWindowLongW")] static extern int SetWindowLong32(IntPtr window,int index,int value);
  internal static bool IsForeground(){uint process;GetWindowThreadProcessId(GetForegroundWindow(),out process);return process==currentProcessId;}
  // HwndHost can retain native keyboard focus while WPF reports a logically
  // focused popup button. Transfer only our foreground UI thread's HWND; do
  // not activate another app, inject a key or reload the game's mapper.
  internal static bool FocusControl(UIElement element){if(element==null||!element.IsVisible||!IsForeground()||!element.Dispatcher.CheckAccess())return false;var source=PresentationSource.FromVisual(element) as HwndSource;if(source==null||source.Handle==IntPtr.Zero)return false;uint owner;GetWindowThreadProcessId(source.Handle,out owner);if(owner!=currentProcessId)return false;SetFocus(source.Handle);Keyboard.Focus(element);return GetFocus()==source.Handle&&element.IsKeyboardFocused;}
  internal static bool TryPointer(Window window,out Point point){ScreenPoint screen;point=new Point();if(!GetCursorPos(out screen)||PresentationSource.FromVisual(window)==null)return false;point=window.PointFromScreen(new Point(screen.X,screen.Y));return true;}
  internal static bool PointerOver(FrameworkElement element){if(element==null||!element.IsVisible||PresentationSource.FromVisual(element)==null)return false;ScreenPoint screen;if(!GetCursorPos(out screen))return false;var point=element.PointFromScreen(new Point(screen.X,screen.Y));return point.X>=0&&point.Y>=0&&point.X<=element.ActualWidth&&point.Y<=element.ActualHeight;}
  internal const long PassiveStyles=0x20L|0x08000000L|0x80L;
  internal static long ExtendedStyle(Window window){var handle=new WindowInteropHelper(window).Handle;return IntPtr.Size==8?GetWindowLong64(handle,-20).ToInt64():GetWindowLong32(handle,-20);}
  internal static void MakePassive(Window window){var handle=new WindowInteropHelper(window).Handle;long style=ExtendedStyle(window)|PassiveStyles;if(IntPtr.Size==8)SetWindowLong64(handle,-20,new IntPtr(style));else SetWindowLong32(handle,-20,(int)style);HwndSource.FromHwnd(handle).AddHook((IntPtr h,int message,IntPtr w,IntPtr l,ref bool handled)=>{if(message==0x84){handled=true;return new IntPtr(-1);}if(message==0x21){handled=true;return new IntPtr(3);}return IntPtr.Zero;});}
 }
 internal sealed class FullscreenRevealPolicy {
  DateTime? departed;
  public bool Open {get;private set;}
  internal static bool NearTop(Point point,double width){return width>0&&point.Y>=0&&point.Y<=14&&Math.Abs(point.X-width/2)<=Math.Min(160,width/3);}
  public bool Observe(bool ready,bool near,bool hovered,DateTime now){if(!ready){Reset();return false;}if(near||hovered){Open=true;departed=null;}else if(Open){if(!departed.HasValue)departed=now;if((now-departed.Value).TotalMilliseconds>=700)Reset();}return Open;}
  public void Reset(){Open=false;departed=null;}
 }
}
