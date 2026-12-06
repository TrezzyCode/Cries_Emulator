using System;
using System.Collections.Generic;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

namespace Cries.Desktop {
 public static class Entry {
  static readonly Dictionary<Window,Shell> shells=new Dictionary<Window,Shell>();
  internal static string Assets {get{return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Cries");}}
  internal static void Log(string operation,Exception exception){
   try{File.AppendAllText(Path.Combine(Assets,"desktop-v3.log"),DateTime.Now.ToString("s")+" "+operation+": "+exception.GetBaseException().GetType().Name+" "+exception.GetBaseException().Message+Environment.NewLine);}catch{}
  }
  internal static void Trace(string operation,string details){try{string file=Path.Combine(Assets,"input-focus.log");if(File.Exists(file)&&new FileInfo(file).Length>1048576)return;File.AppendAllText(file,DateTime.Now.ToString("s")+" "+operation+" "+details+Environment.NewLine);}catch{}}
  static Shell Get(Window window){Shell shell;if(!shells.TryGetValue(window,out shell)){shell=new Shell(window);shells.Add(window,shell);window.Closed+=(s,e)=>{shell.Dispose();shells.Remove(window);};}return shell;}
  public static void PrepareWindow(object instance){var window=instance as Window;if(window==null)return;try{EarlyBootCurtain.Attach(window);}catch(Exception error){Log("early-loading",error);}}
  public static void AttachWindow(object instance){var window=instance as Window;if(window==null)return;window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new Action(()=>{try{Get(window).Attach();}catch(Exception e){Log("attach",e);}}));}
  public static void AttachHome(object instance){var home=instance as ContentControl;if(home==null)return;home.Dispatcher.BeginInvoke(DispatcherPriority.Loaded,new Action(()=>{try{var window=R.Get(home,"mMainWindow") as Window;if(window!=null)Get(window).AttachHome(home);}catch(Exception e){Log("home",e);}}));}
  public static void AttachLoading(object instance){try{BootSurface.Attach(instance);}catch(Exception error){Log("loading",error);}}
  internal static void RestoreInputAfterLoading(Window window){Shell shell;if(shells.TryGetValue(window,out shell))shell.RestoreGameInput();}
  public static void RouteSettings(object instance,string section){var window=instance as Window;if(window==null)return;window.Dispatcher.BeginInvoke(new Action(()=>{try{Get(window).OpenSettings(SectionId.FromLegacy(section));}catch(Exception e){Log("settings-route",e);}}));}
  public static void RouteEditor(object instance){var window=instance as Window;if(window==null)return;window.Dispatcher.BeginInvoke(new Action(()=>{try{Get(window).OpenEditor();}catch(Exception e){Log("editor-route",e);}}));}
  public static void RouteClose(object instance){var window=instance as Window;if(window==null)return;window.Dispatcher.BeginInvoke(new Action(()=>{try{Get(window).RequestClose();}catch(Exception e){Log("close-route",e);}}));}
  public static void RouteFullscreenEvent(object control,object args){var window=R.Get(control,"ParentWindow") as Window;if(window==null)return;bool enabled=Convert.ToBoolean(R.Get(args,"IsFullscreen"));window.Dispatcher.BeginInvoke(DispatcherPriority.Loaded,new Action(()=>{try{Get(window).FullscreenChanged(enabled);}catch(Exception e){Log("fullscreen-route",e);}}));}
 }
 internal static class SectionId {
  public const string General="general",Performance="performance",Display="display",Input="input",Viewmodel="viewmodel",Audio="audio",Files="files",About="about";
  public static string FromLegacy(string value){switch(value){case "STRING_DISPLAY_SETTINGS":return Display;case "STRING_ENGINE_SETTING":case "STRING_ENGINE_SETTINGS":return Performance;case "STRING_GAME_SETTINGS":return Input;default:return Performance;}}
 }
}
