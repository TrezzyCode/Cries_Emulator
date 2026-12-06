using System;using System.IO;using System.Reflection;using System.Windows;using System.Windows.Threading;using Cries.Desktop;
class ColdInputTests {
 static int count;static void Check(bool okay,string text){if(!okay)throw new Exception(text);count++;}
 static void Pump(){Dispatcher.CurrentDispatcher.Invoke(DispatcherPriority.SystemIdle,new Action(()=>{}));}
 [STAThread]static int Main(){try{
  new Application();var w=new PreviewWindow();var asm=Assembly.GetExecutingAssembly();string root=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"cold-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);bool active=true;
  var bridge=new RuntimeBridge(w,asm,asm,root,root,root,()=>active);var shell=new Shell(w,bridge);shell.Attach();shell.AttachHome(w.Home);Pump();Check(w.mFrontendHandler.ClientActionCalls==0,"home must not initialize game actions");
  w.ShowGame("com.axlebolt.standoff2");Pump();Check(w.mFrontendHandler.ClientActionPackage=="com.axlebolt.standoff2"&&w.mFrontendHandler.CurrentMapperPackage=="com.axlebolt.standoff2"&&w.mFrontendHandler.FocusCalls>0,"native game selection initializes client actions AND engine mapping without opening settings");
  object tab=bridge.SelectedTab;string package=bridge.SelectedPackage;int loaded=w.mFrontendHandler.ClientActionCalls;var now=DateTime.UtcNow.AddSeconds(21);w.mFrontendHandler.CurrentMapperPackage="com.bluestacks.appmart";w.mFrontendHandler.ClientActionPackage="com.bluestacks.appmart";
  Check(bridge.RecoverGameKeymap(tab,package,now)&&w.mFrontendHandler.ClientActionCalls==loaded+1&&w.mFrontendHandler.CurrentMapperPackage==package&&w.mFrontendHandler.ClientActionPackage==package,"late home notification beyond twenty seconds can restore both mappings");
  loaded=w.mFrontendHandler.ClientActionCalls;Check(bridge.RecoverGameKeymap(tab,package,now.AddMilliseconds(100))&&w.mFrontendHandler.ClientActionCalls==loaded,"duplicate callbacks are debounced");
  w.mIsFocusComeFromImap=true;Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(1))&&w.mFrontendHandler.ClientActionCalls==loaded,"editor lease blocks delayed initialization");w.mIsFocusComeFromImap=false;
  active=false;Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(2))&&w.mFrontendHandler.ClientActionCalls==loaded,"background window cannot reload mappings");active=true;
  w.mTopBar.mAppTabButtons.mHomeAppTabButton.Select(true,false);Pump();Check(!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(3))&&w.mFrontendHandler.ClientActionCalls==loaded,"switching home cancels stale game recovery");
  w.ShowGame("com.android.vending");Pump();Check(w.mFrontendHandler.ClientActionPackage=="com.android.vending"&&!bridge.RecoverGameKeymap(tab,package,now.AddSeconds(4)),"new selected app cannot inherit old package recovery");
  loaded=w.mFrontendHandler.ClientActionCalls;shell.Dispose();w.ShowGame("com.axlebolt.standoff2");Pump();Check(w.mFrontendHandler.ClientActionCalls==loaded,"disposing shell removes native tab change handler");w.Close();
  Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned cold native-tab/client-action/native-mapper lifecycle, not actual F1 acceptance\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
