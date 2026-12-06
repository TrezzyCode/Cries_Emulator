using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Web.Script.Serialization;
using System.Windows;

namespace Cries.Desktop {
 internal sealed class RuntimeBridge {
  public readonly Window Window;
  public readonly string Vm;
  public readonly Assembly Client,Common;
  readonly string projectOverride,gadgetOverride,keymapOverride;readonly Func<bool> inputActive;readonly Func<NativeKeymapObservation> nativeKeymap;
  System.Windows.Threading.DispatcherTimer mapperRecovery;
  int mapperRecoveryAttempt;
  DateTime lastMapperRefresh=DateTime.MinValue;string lastMapperPackage,lastNativeRepairStamp;
  public RuntimeBridge(Window window):this(window,null,null,null,null,null){}
  internal RuntimeBridge(Window window,Assembly client,Assembly common,string project,string gadget,string keymaps,Func<bool> active=null,Func<NativeKeymapObservation> native=null){Window=window;Vm=Convert.ToString(R.Get(window,"mVmName"));Client=client??window.GetType().Assembly;Common=common??AppDomain.CurrentDomain.GetAssemblies().Single(a=>a.GetName().Name=="HD-Common");projectOverride=project;gadgetOverride=gadget;keymapOverride=keymaps;inputActive=active??(()=>Window.IsActive);nativeKeymap=native??ReadNativeKeymap;}
  NativeKeymapObservation ReadNativeKeymap(){object handle=R.Get(R.Get(Window,"mFrontendHandler"),"mFrontendHandle");return handle is IntPtr?NativeKeymapLog.Read(Path.Combine(Root,@"runtime\BlueStacks_bgp64\Logs\Player.log"),(IntPtr)handle,Vm):null;}
  internal bool InputActive {get{return inputActive();}}
  public object Tabs {get{return R.Get(R.Get(Window,"mTopBar"),"mAppTabButtons");}}
  public object SelectedTab {get{return R.Get(Tabs,"SelectedTab");}}
  public string SelectedPackage {get{return Convert.ToString(R.Get(SelectedTab,"PackageName"));}}
  public object HomeTab {get{return R.Get(Tabs,"mHomeAppTabButton");}}
  public object Sidebar {get{return R.Get(Window,"mSidebar");}}
  public string Root {get{return projectOverride??Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"..","..",".."));}}
  public string Gadget {get{return gadgetOverride??Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"..","Engine","UserData","Gadget"));}}
  public string KeymapPath(string package){if(string.IsNullOrWhiteSpace(package)||package.Any(c=>!char.IsLetterOrDigit(c)&&c!='.'&&c!='_'))throw new ArgumentException("应用包名无效");return keymapOverride==null?Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"..","Engine","UserData","InputMapper","UserFiles",package+".cfg")):Path.Combine(keymapOverride,package+".cfg");}
  public void Select(object tab){if(tab==null)return;R.Call(tab,"Select",true,false);if(tab!=HomeTab)Window.Dispatcher.BeginInvoke(System.Windows.Threading.DispatcherPriority.ContextIdle,new Action(()=>{if(Window.IsActive&&SelectedTab==tab)try{RestoreGameInput();}catch(Exception e){Entry.Log("tab-input-focus",e);}}));}
  internal bool HasGameInputTarget {get{return SelectedTab!=null&&SelectedTab!=HomeTab&&!string.IsNullOrWhiteSpace(SelectedPackage)&&SelectedPackage!="com.bluestacks.appmart";}}
  internal bool ShootingModeActive {get{return Convert.ToBoolean(R.Get(R.Get(Window,"mFrontendHandler"),"IsShootingModeActivated")??false);}}
  bool ClientKeymapReady(string package){
   var manager=Client.GetType("BlueStacks.BlueStacksUI.KMManager",true);
   var loaded=manager.GetField("sPackageName",BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic);
   return loaded!=null&&Convert.ToString(loaded.GetValue(null))==package&&R.Get(Window,"SelectedConfig")!=null;
  }
  internal bool RestoreGameInput(){
   bool target=HasGameInputTarget,lease=Convert.ToBoolean(R.Get(Window,"mIsFocusComeFromImap")??false);var focused=System.Windows.Input.Keyboard.FocusedElement;var element=focused as UIElement;
   Entry.Trace("restore-request","target="+target+" active="+Window.IsActive+" lease="+lease+" focusType="+(focused==null?"null":focused.GetType().Name)+" visible="+(element==null?"n/a":element.IsVisible.ToString()));
   if(!target||lease)return false;
   var frontend=R.Get(Window,"mFrontendHandler");if(frontend==null)return false;
   // RefreshKeyMap resets the native shooting/cursor state. Even refocusing
   // sends refreshWindow: leave an already active shooting session alone.
   if(ShootingModeActive){CancelGameKeymapRecovery();Entry.Trace("restore-preserved","package="+SelectedPackage+" shooting=true");return true;}
   SynchronizeGameKeymap(DateTime.UtcNow);
   System.Windows.Input.Keyboard.ClearFocus();R.Call(frontend,"FocusFrontend");Entry.Trace("restore-dispatched","package="+SelectedPackage);ScheduleGameKeymapRecovery();return true;
  }
  internal bool SynchronizeGameKeymap(DateTime now){
   if(!HasGameInputTarget||Convert.ToBoolean(R.Get(Window,"mIsFocusComeFromImap")??false))return false;
   if(ShootingModeActive){CancelGameKeymapRecovery();return false;}
   // A recovery callback is an observation, not an instruction to reload.
   // Only a missing/replaced client configuration warrants another native
   // refresh after this bridge has initialized the selected package once.
   bool clientReady=lastMapperPackage==SelectedPackage&&ClientKeymapReady(SelectedPackage);
   var native=nativeKeymap();bool nativeHome=native!=null&&native.ConflictingHome(SelectedPackage)&&native.Stamp!=lastNativeRepairStamp;
   if(clientReady&&!nativeHome)return false;
   string package=SelectedPackage;if(package==lastMapperPackage&&now>=lastMapperRefresh&&(now-lastMapperRefresh).TotalMilliseconds<500)return false;
   var frontend=R.Get(Window,"mFrontendHandler");if(frontend==null)return false;
   // Both client shortcut actions (including F1) and native touch mappings are
   // required. Refreshing only the latter leaves a cold launch dependent on
   // opening/closing a settings page to initialize client input actions.
   if(!clientReady)InvokeStatic("BlueStacks.BlueStacksUI.KMManager","LoadIMActions",Window,package);
   R.Call(frontend,"RefreshKeyMap",package);lastMapperPackage=package;lastMapperRefresh=now;if(nativeHome)lastNativeRepairStamp=native.Stamp;Entry.Trace("mapper-refresh","package="+package+" clientActions="+(clientReady?"retained":"loaded")+" nativeHome="+nativeHome);return true;
  }
  internal void ScheduleGameKeymapRecovery(){
   CancelGameKeymapRecovery();if(!InputActive||!HasGameInputTarget||ShootingModeActive)return;var tab=SelectedTab;string package=SelectedPackage;
   // The native home app can report appDisplayed just after game selection.
   // Bounded observations reconcile cold boot notifications; no healthy reload,
   // no changes during shooting, no resident polling,
   // synthetic F1, keymap-file changes or focus stealing from a later panel.
   mapperRecoveryAttempt=0;mapperRecovery=new System.Windows.Threading.DispatcherTimer{Interval=TimeSpan.FromMilliseconds(650)};
   mapperRecovery.Tick+=(s,e)=>{
    try{if(!RecoverGameKeymap(tab,package,DateTime.UtcNow)){CancelGameKeymapRecovery();return;}}catch(Exception error){Entry.Log("mapper-recovery",error);}
    int[] gaps={850,1500,3000,6000,12000};if(++mapperRecoveryAttempt>gaps.Length)CancelGameKeymapRecovery();else mapperRecovery.Interval=TimeSpan.FromMilliseconds(gaps[mapperRecoveryAttempt-1]);
   };mapperRecovery.Start();
  }
  internal bool RecoverGameKeymap(object tab,string package,DateTime now){if(!InputActive||SelectedTab!=tab||SelectedPackage!=package||!HasGameInputTarget||Convert.ToBoolean(R.Get(Window,"mIsFocusComeFromImap")??false)||ShootingModeActive)return false;SynchronizeGameKeymap(now);return true;}
  internal void CancelGameKeymapRecovery(){if(mapperRecovery!=null){mapperRecovery.Stop();mapperRecovery=null;}}
  public void OpenApp(string package){var manager=R.Get(R.Get(Window,"mWelcomeTab"),"mHomeAppManager");R.Call(manager,"OpenApp",package,true);}
  public void Tool(string action){R.Call(Sidebar,action,null,EventArgs.Empty);}
  public object InvokeStatic(string type,string method,params object[] args){var t=Client.GetType(type,true);var matches=t.GetMethods(BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic).Where(m=>m.Name==method&&m.GetParameters().Length==args.Length);foreach(var m in matches){var p=m.GetParameters();if(p.Select((a,i)=>args[i]==null||a.ParameterType.IsInstanceOfType(args[i])).All(x=>x))return m.Invoke(null,args);}throw new MissingMethodException(type,method);}
  public void ReloadKeymap(string package){CancelGameKeymapRecovery();InvokeStatic("BlueStacks.BlueStacksUI.KMManager","LoadIMActions",Window,package);R.Call(R.Get(Window,"mFrontendHandler"),"RefreshKeyMap",package);lastMapperPackage=package;lastMapperRefresh=DateTime.UtcNow;}
  public object Registry {get{return Common.GetType("BlueStacks.Common.RegistryManager",true).GetProperty("Instance",BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic).GetValue(null,null);}}
  public string MediaFolder {get{return Convert.ToString(R.Get(Registry,"ScreenShotsPath"));}}
  public string SharedFolder {get{var instance=R.Get(Window,"EngineInstanceRegistry");for(int i=0;i<6;i++){string name=Convert.ToString(R.Get(instance,"SharedFolder"+i+"Name")),path=Convert.ToString(R.Get(instance,"SharedFolder"+i+"Path"));if((name.IndexOf("BstShared",StringComparison.OrdinalIgnoreCase)>=0||name.IndexOf("SharedFolder",StringComparison.OrdinalIgnoreCase)>=0)&&!string.IsNullOrWhiteSpace(path))return path;}return null;}}
  public void OpenFolder(string path){if(string.IsNullOrWhiteSpace(path)||!Directory.Exists(path))throw new DirectoryNotFoundException("文件夹尚未创建或当前不可用");System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo{FileName=Path.GetFullPath(path),UseShellExecute=true});}
  public IEnumerable<object> OpenTabs(){var result=new List<object>();if(HomeTab!=null)result.Add(HomeTab);var dict=R.Get(Tabs,"mDictTabs") as IDictionary;if(dict!=null)foreach(DictionaryEntry pair in dict){var tab=pair.Value;if(tab!=null&&!result.Contains(tab))result.Add(tab);}return result;}
  public void Snapshot(string kind,object data){var dir=Path.Combine(Root,"backups","settings-v3");Directory.CreateDirectory(dir);var path=Path.Combine(dir,DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffZ")+"-"+kind+".json");File.WriteAllText(path,new JavaScriptSerializer().Serialize(new{instance=Vm,values=data}));}
 }
 internal sealed class SettingsBackend {
  readonly RuntimeBridge bridge;
  object engine,display;
  public SettingsBackend(RuntimeBridge b){bridge=b;}
  public object Engine {get{if(engine==null){var view=Activator.CreateInstance(bridge.Common.GetType("BlueStacks.Common.EngineSettingBase",true));engine=Activator.CreateInstance(bridge.Client.GetType("BlueStacks.BlueStacksUI.EngineSettingViewModel",true),new object[]{bridge.Window,bridge.Vm,view});R.Set(view,"DataContext",engine);R.Call(engine,"Init");}return engine;}}
  public object Display {get{if(display==null){display=Activator.CreateInstance(bridge.Common.GetType("BlueStacks.Common.DisplaySettingsBase",true),new object[]{bridge.Window,bridge.Vm,"bgp64"});R.Call(display,"Init");}return display;}}
  public object DisplayModel {get{return R.Get(Display,"CurrentDisplaySettingsModel");}}
  public void SetCpu(int cores){foreach(var option in (IEnumerable)R.Get(Engine,"CPUList")){if(Convert.ToInt32(R.Get(option,"PerformanceSettingType"))==3){R.Set(Engine,"SelectedCPU",option);break;}}R.Set(Engine,"CpuCores",cores);}
  public void SetMemoryOption(object option){R.Set(Engine,"SelectedRAM",option);if(Convert.ToInt32(R.Get(option,"PerformanceSettingType")??0)!=3)R.Set(Engine,"Ram",Convert.ToInt32(R.Get(option,"RAM")));}
  public void SetMemory(int megabytes){if(megabytes<Convert.ToInt32(R.Get(Engine,"MinRam"))||megabytes>Convert.ToInt32(R.Get(Engine,"MaxRam")))throw new ArgumentOutOfRangeException("megabytes");object custom=null;foreach(var option in (IEnumerable)R.Get(Engine,"RamList"))if(Convert.ToInt32(R.Get(option,"PerformanceSettingType")??0)==3){custom=option;break;}if(custom==null)throw new InvalidOperationException("当前引擎未提供自定义内存选项");R.Set(Engine,"SelectedRAM",custom);R.Set(Engine,"Ram",megabytes);}
  public void SavePerformance(){var e=Engine;bridge.Snapshot("engine-request",new{cpu=R.Get(e,"CpuCores"),ram=R.Get(e,"Ram"),fps=R.Get(e,"FrameRate"),high=R.Get(e,"EnableHighFrameRates"),graphics=Convert.ToString(R.Get(e,"GraphicsMode"))});R.Call(e,"SaveEngineSettings",bridge.Vm);}
  public void SaveDisplay(){var d=Display;var m=R.Get(d,"CurrentDisplaySettingsModel");bridge.Snapshot("display-request",new{dpi=R.Get(m,"Dpi"),width=R.Get(R.Get(m,"ResolutionType"),"ResolutionWidth"),height=R.Get(R.Get(m,"ResolutionType"),"ResolutionHeight")});R.Call(d,"SaveDisplaySetting");}
  public void Discard(){engine=null;display=null;}
  public bool Apply(bool performance,bool screen,Action commit){
   if(!performance&&!screen){commit();return false;}
   var native=R.Get(bridge.Window,"EngineInstanceRegistry");var before=new Dictionary<string,object>();
   foreach(string name in new[]{"VCPUs","Memory","FPS","EnableHighFPS","ShowFPS","GlMode","GlRenderMode","GuestWidth","GuestHeight","BootParameters"}){object value=R.Get(native,name);if(value==null)throw new InvalidOperationException("无法读取现有设置："+name);before[name]=value;}
   if(performance){int cpu=Convert.ToInt32(R.Get(Engine,"CpuCores")),ram=Convert.ToInt32(R.Get(Engine,"Ram")),fps=Convert.ToInt32(R.Get(Engine,"FrameRate"));bool high=Convert.ToBoolean(R.Get(Engine,"EnableHighFrameRates"));if(cpu<1||cpu>Convert.ToInt32(R.Get(Engine,"UserMachineCpuCores"))||ram<Convert.ToInt32(R.Get(Engine,"MinRam"))||ram>Convert.ToInt32(R.Get(Engine,"MaxRam"))||fps<1||fps>(high?1000:60))throw new InvalidOperationException("资源或帧率数值超出范围");}
   if(screen){int w=Convert.ToInt32(R.Get(R.Get(DisplayModel,"ResolutionType"),"ResolutionWidth")),h=Convert.ToInt32(R.Get(R.Get(DisplayModel,"ResolutionType"),"ResolutionHeight"));if(w<Convert.ToInt32(R.Get(Display,"MinResolutionWidth"))||h<Convert.ToInt32(R.Get(Display,"MinResolutionHeight"))||w>Convert.ToInt32(R.Get(Display,"MaxResolutionWidth"))||h>Convert.ToInt32(R.Get(Display,"MaxResolutionHeight")))throw new InvalidOperationException("分辨率超出范围");}
   bridge.Snapshot("before-apply",before.Where(p=>p.Key!="BootParameters").ToDictionary(p=>p.Key,p=>p.Value));
   bool restart=false;try{if(performance)SavePerformance();if(screen)SaveDisplay();string beforeBoot=Convert.ToString(before["BootParameters"]),afterBoot=Convert.ToString(R.Get(native,"BootParameters"));var pattern=@"(?:^|\s)abivalue=(\d+)(?=\s|$)";if(System.Text.RegularExpressions.Regex.Match(beforeBoot,pattern).Value!=System.Text.RegularExpressions.Regex.Match(afterBoot,pattern).Value)throw new InvalidOperationException("保存改变了 Android 模式，已撤回");if(performance&&(Convert.ToInt32(R.Get(native,"VCPUs"))!=Convert.ToInt32(R.Get(Engine,"CpuCores"))||Convert.ToInt32(R.Get(native,"Memory"))!=Convert.ToInt32(R.Get(Engine,"Ram"))||Convert.ToInt32(R.Get(native,"FPS"))!=Convert.ToInt32(R.Get(Engine,"FrameRate"))||Convert.ToInt32(R.Get(native,"EnableHighFPS"))!=(Convert.ToBoolean(R.Get(Engine,"EnableHighFrameRates"))?1:0)))throw new IOException("引擎设置回读不一致");restart=new[]{"VCPUs","Memory","GlMode","GlRenderMode","GuestWidth","GuestHeight"}.Any(name=>!object.Equals(before[name],R.Get(native,name)));var dpi=bridge.Common.GetType("BlueStacks.Common.Utils",true).GetMethod("GetDpiFromBootParameters",BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic);restart=restart||!object.Equals(dpi.Invoke(null,new[]{before["BootParameters"]}),dpi.Invoke(null,new[]{R.Get(native,"BootParameters")}));commit();}
   catch{foreach(var item in before)R.Set(native,item.Key,item.Value);try{var utils=bridge.Common.GetType("BlueStacks.Common.Utils",true);utils.GetMethod("SendChangeFPSToInstanceASync",BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic).Invoke(null,new object[]{bridge.Vm,Convert.ToInt32(before["FPS"])});}catch(Exception e){Entry.Log("settings-rollback-fps",e);}throw;}
   Discard();return restart;
  }
 }
}

