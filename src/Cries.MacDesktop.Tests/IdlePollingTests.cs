using System;
using System.IO;
using System.Reflection;
using System.Windows;
using System.Windows.Threading;
using Cries.Desktop;

class IdlePollingTests {
 static int count;
 static void Check(bool value,string label){if(!value)throw new Exception(label);count++;Console.WriteLine("PASS "+label);}
 static object Field(object value,string name){return value.GetType().GetField(name,BindingFlags.Instance|BindingFlags.NonPublic).GetValue(value);}
 static void Pump(){Dispatcher.CurrentDispatcher.Invoke(DispatcherPriority.ApplicationIdle,new Action(()=>{}));}
 static void FocusEvent(Window window,string name){typeof(Window).GetMethod(name,BindingFlags.Instance|BindingFlags.NonPublic).Invoke(window,new object[]{EventArgs.Empty});Pump();}
 static void Wait(int milliseconds){var frame=new DispatcherFrame();var timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(milliseconds)};timer.Tick+=(s,e)=>{timer.Stop();frame.Continue=false;};timer.Start();Dispatcher.PushFrame(frame);}
 [STAThread]static int Main(){try{
  new Application();var w=new PreviewWindow{WindowStartupLocation=WindowStartupLocation.Manual,Left=-10000,Top=-10000,ShowInTaskbar=false};
  var assembly=Assembly.GetExecutingAssembly();string root=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"fixture-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);
  File.Copy(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"source-keymap.cfg"),Path.Combine(root,"com.axlebolt.standoff2.cfg"));
  var bridge=new RuntimeBridge(w,assembly,assembly,root,root,root);var shell=new Shell(w,bridge);w.ShowGame("com.axlebolt.standoff2");w.Show();w.Activate();Pump();
  bool foreground=true;var tools=new FullscreenTools(shell,()=>foreground);var pointer=(DispatcherTimer)Field(tools,"pointerTimer");int ticks=0;pointer.Tick+=(s,e)=>ticks++;
  tools.SetActive(true);Wait(350);Check(pointer.IsEnabled&&ticks>=2,"foreground fullscreen proximity monitoring continues at existing cadence");
  w.WindowState=WindowState.Minimized;Pump();int before=ticks;Wait(350);Check(!pointer.IsEnabled&&ticks==before,"minimized fullscreen creates zero proximity callbacks");
  w.WindowState=WindowState.Normal;w.Activate();Pump();before=ticks;Wait(350);Check(pointer.IsEnabled&&ticks>before,"restored active fullscreen resumes monitoring without manual refresh");
  w.Hide();Pump();before=ticks;Wait(350);Check(!pointer.IsEnabled&&ticks==before,"hidden fullscreen creates zero proximity callbacks");
  w.Show();w.Activate();Pump();Check(pointer.IsEnabled,"showing active fullscreen resumes polling");
  foreground=false;FocusEvent(w,"OnDeactivated");Check(!pointer.IsEnabled,"losing process foreground stops fullscreen polling");foreground=true;FocusEvent(w,"OnActivated");Check(pointer.IsEnabled,"returning to foreground resumes fullscreen polling");
  foreground=false;Wait(250);Check(!pointer.IsEnabled,"pointer check stops polling even when a foreground event is delayed");foreground=true;FocusEvent(w,"OnActivated");Check(pointer.IsEnabled,"activation rearms polling after fallback suspension");
  tools.SetActive(false);w.WindowState=WindowState.Minimized;w.WindowState=WindowState.Normal;w.Activate();Pump();Check(!pointer.IsEnabled,"window lifecycle cannot re-enable tools outside fullscreen");
  tools.Dispose();tools.SetActive(true);w.Hide();w.Show();w.Activate();Pump();Check(!pointer.IsEnabled,"disposed fullscreen stays stopped after lifecycle events");
  var store=new KeyHintStore(Path.Combine(root,"profiles","key-hints","Preview.json"));store.Get("com.axlebolt.standoff2").Enabled=true;store.Get("com.axlebolt.standoff2").Opacity=.65;store.Save();
  var hints=new GameKeyHints(shell,()=>foreground);var hintTimer=(DispatcherTimer)Field(hints,"timer");hints.Sync();Check(hintTimer.IsEnabled,"enabled foreground game hints retain automatic synchronization");
  w.WindowState=WindowState.Minimized;Pump();Check(!hintTimer.IsEnabled,"minimizing stops hint polling through lifecycle event");
  w.WindowState=WindowState.Normal;w.Activate();Pump();Check(hintTimer.IsEnabled,"restoring resumes hints through lifecycle event");
  w.Hide();Pump();Check(!hintTimer.IsEnabled,"hiding stops hint polling");w.Show();w.Activate();Pump();Check(hintTimer.IsEnabled,"showing resumes enabled game hints");
  foreground=false;FocusEvent(w,"OnDeactivated");Check(!hintTimer.IsEnabled,"losing process foreground stops hint polling");foreground=true;FocusEvent(w,"OnActivated");Check(hintTimer.IsEnabled,"returning to foreground resumes enabled hints");
  var liveStore=(KeyHintStore)Field(hints,"store");liveStore.Get("com.axlebolt.standoff2").Opacity=0;hints.Sync();Check(!hintTimer.IsEnabled,"zero-opacity hints have no polling timer");
  liveStore.Get("com.axlebolt.standoff2").Opacity=.65;hints.Sync();Check(hintTimer.IsEnabled,"nonzero hint opacity resumes synchronization");
  typeof(Shell).GetField("inSettings",BindingFlags.Instance|BindingFlags.NonPublic).SetValue(shell,true);hints.Sync();Check(!hintTimer.IsEnabled,"settings suppression stops hint polling");
  typeof(Shell).GetField("inSettings",BindingFlags.Instance|BindingFlags.NonPublic).SetValue(shell,false);hints.Sync();Check(hintTimer.IsEnabled,"leaving suppression resumes enabled hints");
  liveStore.Get("com.axlebolt.standoff2").Enabled=false;hints.Sync();Check(!hintTimer.IsEnabled,"disabled hints remain stopped");
  hints.Dispose();w.Hide();w.Show();w.Activate();Pump();Check(!hintTimer.IsEnabled,"disposed hints do not restart after lifecycle events");
  Check(File.ReadAllBytes(Path.Combine(root,"com.axlebolt.standoff2.cfg")).Length==File.ReadAllBytes(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"source-keymap.cfg")).Length&&Convert.ToBase64String(File.ReadAllBytes(Path.Combine(root,"com.axlebolt.standoff2.cfg")))==Convert.ToBase64String(File.ReadAllBytes(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"source-keymap.cfg"))),"lifecycle changes preserve exact keymap fixture bytes");
  shell.Dispose();w.Close();Console.WriteLine(count+" idle polling checks passed; isolated fixture only.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
