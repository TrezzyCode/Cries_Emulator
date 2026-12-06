using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Threading;
using System.Web.Script.Serialization;
namespace Cries.Desktop {
 internal sealed class HandGesture {internal Key Key;internal ModifierKeys Modifiers;}
 internal static class HandShortcut {
  internal static string Format(Key key,ModifierKeys modifiers){return ((modifiers&ModifierKeys.Control)!=0?"Ctrl+":"")+((modifiers&ModifierKeys.Alt)!=0?"Alt+":"")+((modifiers&ModifierKeys.Shift)!=0?"Shift+":"")+key;}
  internal static HandGesture Parse(string text){if(string.IsNullOrEmpty(text))return null;var pieces=text.Split('+');ModifierKeys mods=ModifierKeys.None;for(int i=0;i<pieces.Length-1;i++){ModifierKeys flag;if(pieces[i]=="Ctrl")flag=ModifierKeys.Control;else if(pieces[i]=="Alt")flag=ModifierKeys.Alt;else if(pieces[i]=="Shift")flag=ModifierKeys.Shift;else throw new ArgumentException("不支持的快捷键组合");if((mods&flag)!=0)throw new ArgumentException("快捷键修饰键重复");mods|=flag;}Key key;if(!Enum.TryParse<Key>(pieces[pieces.Length-1],false,out key)||!Enum.IsDefined(typeof(Key),key)||KeyInterop.VirtualKeyFromKey(key)<=0||key==Key.F1||key==Key.F11||key==Key.Escape||key==Key.Tab||key==Key.LWin||key==Key.RWin||key==Key.LeftAlt||key==Key.RightAlt||key==Key.LeftCtrl||key==Key.RightCtrl||key==Key.LeftShift||key==Key.RightShift||(key==Key.F4&&(mods&ModifierKeys.Alt)!=0)||(key==Key.Delete&&(mods&(ModifierKeys.Control|ModifierKeys.Alt))==(ModifierKeys.Control|ModifierKeys.Alt)))throw new ArgumentException("此快捷键已保留，请使用其他按键组合");return new HandGesture{Key=key,Modifiers=mods};}
  internal static string Check(string text,string keymap=null){try{var gesture=Parse(text);if(gesture==null)return null;if(keymap!=null){var data=new JavaScriptSerializer{MaxJsonLength=1024*1024}.DeserializeObject(File.ReadAllText(keymap,Encoding.UTF8).TrimStart('\uFEFF'));if(HasKey(data,gesture.Key.ToString()))return "此按键已用于游戏键位，请选择其他按键";}return null;}catch(Exception e){if(!(e is ArgumentException)&&!(e is NotSupportedException)&&!(e is IOException)&&!(e is InvalidOperationException))throw;return e.Message;}}
  static string Normalize(string text){string v=text.Trim();int split=v.LastIndexOf('+');if(split>=0)v=v.Substring(split+1);if(v.Length==2&&v[0]=='D'&&char.IsDigit(v[1]))v=v.Substring(1);if(v=="OemPlus")v="=";if(v=="OemMinus")v="-";if(v=="OemComma")v=",";if(v=="OemPeriod")v=".";return v;}
  static bool HasKey(object node,string key){var dictionary=node as Dictionary<string,object>;if(dictionary!=null){foreach(var pair in dictionary){if(pair.Key.StartsWith("Key",StringComparison.OrdinalIgnoreCase)&&pair.Value is string){string v=(string)pair.Value;if(string.Equals(Normalize(v),Normalize(key),StringComparison.OrdinalIgnoreCase))return true;}if(HasKey(pair.Value,key))return true;}return false;}var list=node as object[];if(list!=null)foreach(var item in list)if(HasKey(item,key))return true;return false;}
 }
 internal sealed class HandHotkey:IDisposable {
  const int Id=0x4356;readonly Shell shell;readonly DispatcherTimer timer;HwndSource source;IntPtr hwnd;string current="",lastError="",configured="";bool registered,disposed;DateTime lastRead,seenWrite;
  [DllImport("user32.dll",SetLastError=true)]static extern bool RegisterHotKey(IntPtr h,int id,uint modifiers,uint key);
  [DllImport("user32.dll")]static extern bool UnregisterHotKey(IntPtr h,int id);
  internal HandHotkey(Shell owner){shell=owner;timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(200)};timer.Tick+=(s,e)=>Refresh();owner.Window.Activated+=Changed;owner.Window.Deactivated+=Changed;timer.Start();}
  void Changed(object s,EventArgs e){if(!shell.Window.IsActive)Release();else Refresh();}
  internal void Suspend(){Release();}
  bool Ready {get{return !disposed&&shell.Window.IsVisible&&shell.Window.WindowState!=WindowState.Minimized&&NativeSurface.IsForeground()&&!shell.HintsSuppressed&&!shell.ViewmodelEditing&&shell.Bridge.Vm=="Android_1"&&shell.Bridge.SelectedPackage=="com.axlebolt.standoff2"&&!(Keyboard.FocusedElement is TextBoxBase)&&!(Keyboard.FocusedElement is PasswordBox);}}
  void Refresh(){try{if((DateTime.UtcNow-lastRead).TotalSeconds>=1){lastRead=DateTime.UtcNow;var file=ViewmodelDocument.Location(shell.Bridge.Root,shell.Bridge.Vm,"com.axlebolt.standoff2");DateTime stamp=File.GetLastWriteTimeUtc(file);if(stamp!=seenWrite){seenWrite=stamp;configured=new ViewmodelDocument(file,shell.Bridge.Vm,"com.axlebolt.standoff2").Values.HandShortcut??"";}timer.Interval=TimeSpan.FromMilliseconds(string.IsNullOrEmpty(configured)?1000:200);}if(!Ready){Release();return;}string chord=configured;if(registered&&current==chord)return;Release();if(string.IsNullOrEmpty(chord))return;string invalid=HandShortcut.Check(chord,shell.Bridge.KeymapPath("com.axlebolt.standoff2"));if(invalid!=null)throw new InvalidOperationException(invalid);var gesture=HandShortcut.Parse(chord);hwnd=new WindowInteropHelper(shell.Window).Handle;if(hwnd==IntPtr.Zero)return;if(source==null){source=HwndSource.FromHwnd(hwnd);source.AddHook(Message);}uint mods=0x4000;if((gesture.Modifiers&ModifierKeys.Alt)!=0)mods|=1;if((gesture.Modifiers&ModifierKeys.Control)!=0)mods|=2;if((gesture.Modifiers&ModifierKeys.Shift)!=0)mods|=4;if(!RegisterHotKey(hwnd,Id,mods,(uint)KeyInterop.VirtualKeyFromKey(gesture.Key)))throw new InvalidOperationException("换手快捷键已被其他程序占用");registered=true;current=chord;lastError="";}catch(Exception e){Release();if(lastError!=e.Message){lastError=e.Message;Entry.Log("hand-shortcut",e);}}}
  IntPtr Message(IntPtr h,int message,IntPtr w,IntPtr l,ref bool handled){if(message==0x0312&&w.ToInt32()==Id){handled=true;if(Ready)shell.Guard("左右手切换",()=>shell.ToggleHand());}return IntPtr.Zero;}
  void Release(){if(registered){UnregisterHotKey(hwnd,Id);registered=false;}current="";}
  public void Dispose(){if(disposed)return;disposed=true;timer.Stop();shell.Window.Activated-=Changed;shell.Window.Deactivated-=Changed;Release();if(source!=null)source.RemoveHook(Message);}
 }
}
