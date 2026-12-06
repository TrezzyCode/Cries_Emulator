using System;using System.IO;using System.Reflection;using System.Windows;using System.Windows.Threading;using Cries.Desktop;
class ColdInputTests {
 static int count;static void Check(bool okay,string text){if(!okay)throw new Exception(text);count++;}
 static void Pump(){Dispatcher.CurrentDispatcher.Invoke(DispatcherPriority.SystemIdle,new Action(()=>{}));}
 [STAThread]static int Main(){try{
  new Application();var w=new PreviewWindow();var asm=Assembly.GetExecutingAssembly();string root=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"cold-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);bool active=true;
  var bridge=new RuntimeBridge(w,asm,asm,root,root,root,()=>active);var shell=new Shell(w,bridge);shell.Attach();shell.AttachHome(w.Home);Pump();Check(w.mFrontendHandler.ClientActionCalls==0,"home must not initialize game actions");
  w.ShowGame("com.axlebolt.standoff2");Pump();Check(w.mFrontendHandler.ClientActionPackage=="com.axlebolt.standoff2"&&w.mFrontendHandler.CurrentMapperPackage=="com.axlebolt.standoff2"&&w.mFrontendHandler.FocusCalls>0,"native game selection initializes client actions AND engine mapping without opening settings");
  object tab=bridge.SelectedTab;string package=bridge.SelectedPackage;int loaded=w.mFrontendHandler.ClientActionCalls;var now=DateTime.UtcNow.AddSeconds(21);
  int refreshes=w.mFrontendHandler.RefreshCalls,focuses=w.mFrontendHandler.FocusCalls;
  foreach(int seconds in new[]{1,3,6,12,24,60})Check(bridge.RecoverGameKeymap(tab,package,now.AddSeconds(seconds))&&w.mFrontendHandler.RefreshCalls==refreshes&&w.mFrontendHandler.ClientActionCalls==loaded,"healthy mapping is observed without destructive reload at "+seconds+"s");
  w.mFrontendHandler.IsShootingModeActivated=true;
  Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(61))&&w.mFrontendHandler.IsShootingModeActivated&&w.mFrontendHandler.RefreshCalls==refreshes,"delayed recovery preserves shooting and cancels its retry chain");
  Check(bridge.RestoreGameInput()&&w.mFrontendHandler.IsShootingModeActivated&&w.mFrontendHandler.FocusCalls==focuses&&w.mFrontendHandler.RefreshCalls==refreshes,"activation while shooting neither refreshes mapper nor native focus");
  Check(!bridge.SynchronizeGameKeymap(now.AddSeconds(62))&&w.mFrontendHandler.IsShootingModeActivated,"direct automatic synchronization cannot reset shooting");
  bridge.ScheduleGameKeymapRecovery();Check(R.Get(bridge,"mapperRecovery")==null,"shooting cannot start another delayed recovery chain");
  BlueStacks.BlueStacksUI.KMManager.sPackageName="com.bluestacks.appmart";w.SelectedConfig=null;
  Check(!bridge.SynchronizeGameKeymap(now.AddSeconds(63))&&w.mFrontendHandler.IsShootingModeActivated&&w.mFrontendHandler.RefreshCalls==refreshes,"even stale client metadata cannot reset an active shooting session");
  w.mFrontendHandler.IsShootingModeActivated=false;
  w.mFrontendHandler.CurrentMapperPackage="com.bluestacks.appmart";w.mFrontendHandler.ClientActionPackage="com.bluestacks.appmart";
  Check(bridge.RecoverGameKeymap(tab,package,now)&&w.mFrontendHandler.ClientActionCalls==loaded+1&&w.mFrontendHandler.CurrentMapperPackage==package&&w.mFrontendHandler.ClientActionPackage==package,"late home notification beyond twenty seconds can restore both mappings");
  loaded=w.mFrontendHandler.ClientActionCalls;Check(bridge.RecoverGameKeymap(tab,package,now.AddMilliseconds(100))&&w.mFrontendHandler.ClientActionCalls==loaded,"duplicate callbacks are debounced");
  w.SelectedConfig=null;Check(bridge.SynchronizeGameKeymap(now.AddSeconds(1))&&w.SelectedConfig!=null,"missing client configuration still repairs F1 initialization");loaded=w.mFrontendHandler.ClientActionCalls;
  bridge.ReloadKeymap(package);loaded=w.mFrontendHandler.ClientActionCalls;refreshes=w.mFrontendHandler.RefreshCalls;
  Check(!bridge.SynchronizeGameKeymap(now.AddSeconds(2))&&w.mFrontendHandler.RefreshCalls==refreshes,"explicit saved-keymap reload records its state and is not reloaded again by recovery");
  w.mIsFocusComeFromImap=true;Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(1))&&w.mFrontendHandler.ClientActionCalls==loaded,"editor lease blocks delayed initialization");w.mIsFocusComeFromImap=false;
  active=false;Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(2))&&w.mFrontendHandler.ClientActionCalls==loaded,"background window cannot reload mappings");active=true;
  w.mTopBar.mAppTabButtons.mHomeAppTabButton.Select(true,false);Pump();Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(3))&&w.mFrontendHandler.ClientActionCalls==loaded,"switching home cancels stale game recovery");
  w.ShowGame("com.android.vending");Pump();Check(w.mFrontendHandler.ClientActionPackage=="com.android.vending"&&!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(4)),"new selected app cannot inherit old package recovery");
  loaded=w.mFrontendHandler.ClientActionCalls;shell.Dispose();w.ShowGame("com.axlebolt.standoff2");Pump();Check(w.mFrontendHandler.ClientActionCalls==loaded,"disposing shell removes native tab change handler");w.Close();
  var nativeWindow=new PreviewWindow();NativeKeymapObservation native=new NativeKeymapObservation("com.bluestacks.appmart","boot-home");int reads=0;
  var nativeBridge=new RuntimeBridge(nativeWindow,asm,asm,root,root,root,()=>active,()=>{reads++;return native;});nativeWindow.ShowGame("com.axlebolt.standoff2");Check(nativeBridge.RestoreGameInput(),"initial native target still initializes normally");
  int actions=nativeWindow.mFrontendHandler.ClientActionCalls,refresh=nativeWindow.mFrontendHandler.RefreshCalls;var later=DateTime.UtcNow.AddSeconds(21);
  native=new NativeKeymapObservation("com.bluestacks.appmart","late-home");Check(nativeBridge.SynchronizeGameKeymap(later)&&nativeWindow.mFrontendHandler.RefreshCalls==refresh+1&&nativeWindow.mFrontendHandler.ClientActionCalls==actions,"native late-home overwrite is repaired even when client config remains healthy, without reloading client actions");
  refresh=nativeWindow.mFrontendHandler.RefreshCalls;Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(1))&&nativeWindow.mFrontendHandler.RefreshCalls==refresh,"same stale native log record cannot cause repeated reloads");
  native=new NativeKeymapObservation("com.axlebolt.standoff2","native-game");Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(2)),"confirmed native game retains healthy mapping");native=null;Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(3)),"missing native evidence does not authorize refresh");
  native=new NativeKeymapObservation("com.android.vending","other-app");Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(4)),"unrelated native foreground app is not overridden as a late-home race");
  native=new NativeKeymapObservation("com.bluestacks.appmart","next-late-home");nativeWindow.mFrontendHandler.IsShootingModeActivated=true;int beforeReads=reads;Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(5))&&reads==beforeReads&&nativeWindow.mFrontendHandler.RefreshCalls==refresh,"shooting blocks even native overwrite repair and avoids log IO");
  nativeWindow.mFrontendHandler.IsShootingModeActivated=false;nativeWindow.mIsFocusComeFromImap=true;Check(!nativeBridge.SynchronizeGameKeymap(later.AddSeconds(6)),"editor also blocks native recovery");nativeWindow.mIsFocusComeFromImap=false;
  Check(nativeBridge.SynchronizeGameKeymap(later.AddSeconds(7))&&nativeWindow.mFrontendHandler.RefreshCalls==refresh+1,"new independent native home event can recover once after input lease releases");nativeBridge.CancelGameKeymapRecovery();nativeWindow.Close();
  Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned cold native-tab/client-action/native-mapper lifecycle, not actual F1 acceptance\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
