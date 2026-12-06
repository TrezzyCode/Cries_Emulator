// Offline visual harness: real V3 UI classes with local fixture adapters.
// Never loads the installed emulator, registry, engine process or Android disk.
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.IO;
using System.Reflection;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using Cries.Desktop;

class PreviewApp {
 [STAThread] static void Main(){try{var app=new Application();app.DispatcherUnhandledException+=(s,e)=>{File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"preview-startup-error.txt"),e.Exception.ToString());e.Handled=true;};var w=new PreviewWindow();var asm=Assembly.GetExecutingAssembly();string data=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"fixture");Directory.CreateDirectory(data);var bridge=new RuntimeBridge(w,asm,asm,data,Path.Combine(data,"Gadget"),Path.Combine(data,"Keymaps"));var shell=new Shell(w,bridge);w.Closed+=(s,e)=>shell.Dispose();w.Loaded+=(s,e)=>{shell.Attach();shell.AttachHome(w.Home);w.Title="Cries V3 · 离线预览";};app.Run(w);}catch(Exception error){File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"preview-startup-error.txt"),error.ToString());}}
}
public class PreviewWindow:Window {
 public bool mIsFocusComeFromImap;public string mVmName="Preview";public PreviewTop mTopBar=new PreviewTop();public PreviewSidebar mSidebar=new PreviewSidebar();public Grid mFrontendGrid=new Grid();public PreviewFrontend mFrontendHandler=new PreviewFrontend();public PreviewWelcome mWelcomeTab;public Border OuterBorder=new Border();public PreviewRegistry EngineInstanceRegistry {get;private set;}
 public object SelectedConfig {get;set;}public int ParentWindowHeightDiff {get;set;}public ContentControl Home=new ContentControl();
 public PreviewWindow(){EngineInstanceRegistry=new PreviewRegistry();Width=1180;Height=760;WindowStartupLocation=WindowStartupLocation.CenterScreen;WindowStyle=WindowStyle.None;ResizeMode=ResizeMode.CanResize;Background=UI.Bg;Foreground=UI.Ink;var root=new Grid();root.RowDefinitions.Add(new RowDefinition{Height=GridLength.Auto});root.RowDefinitions.Add(new RowDefinition());root.Children.Add(mTopBar);var stack=new Grid();Grid.SetRow(stack,1);root.Children.Add(stack);mFrontendGrid.Background=UI.Brush("#303236");mFrontendGrid.Children.Add(new TextBlock{Text="离线预览 · 游戏视口",Foreground=UI.Muted,FontSize=22,HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Center});stack.Children.Add(mFrontendGrid);stack.Children.Add(Home);mWelcomeTab=new PreviewWelcome(this);mTopBar.mAppTabButtons.Owner=this;OuterBorder.Child=root;OuterBorder.BorderThickness=new Thickness(1);Content=OuterBorder;}
 public void HandleDisplaySettingsChanged(){}
 public PreviewUtils Utils {get{return new PreviewUtils(this);}}
 public void MainWindow_CloseWindowConfirmationAcceptedHandler(object s,EventArgs e){Close();}
 public void MainWindow_RestartEngineConfirmationAcceptedHandler(object s,EventArgs e){}
 public void TopBar_MouseDown(object s,System.Windows.Input.MouseButtonEventArgs e){}
 public void ShowGame(string package){mTopBar.mAppTabButtons.Game.PackageName=package;mTopBar.mAppTabButtons.Game.Select(true,false);}
}
public class PreviewRegistry {public PreviewRegistry(){VCPUs=6;Memory=4096;FPS=60;GlMode=1;GlRenderMode=1;GuestWidth=1280;GuestHeight=1080;BootParameters="abivalue=7 dpi=240 fps=60";}public int VCPUs{get;set;}public int Memory{get;set;}public int FPS{get;set;}public int EnableHighFPS{get;set;}public int ShowFPS{get;set;}public int GlMode{get;set;}public int GlRenderMode{get;set;}public int GuestWidth{get;set;}public int GuestHeight{get;set;}public string BootParameters{get;set;}}
public class PreviewTop:ContentControl {public PreviewTabs mAppTabButtons=new PreviewTabs();public PreviewTop(){Content=mAppTabButtons;}}
public class PreviewTabs:Grid {
 public PreviewWindow Owner;public PreviewTab mHomeAppTabButton;public PreviewTab Game;public Dictionary<string,PreviewTab> mDictTabs=new Dictionary<string,PreviewTab>();public EventHandler<EventArgs> EventOnTabChanged {get;set;}public PreviewTab SelectedTab {get;set;}
 public PreviewTabs(){mHomeAppTabButton=new PreviewTab(this){AppName="我的游戏",PackageName="com.bluestacks.appmart",IsSelected=true};Game=new PreviewTab(this){AppName="Standoff 2",PackageName="com.axlebolt.standoff2"};mDictTabs["home"]=mHomeAppTabButton;mDictTabs["game"]=Game;SelectedTab=mHomeAppTabButton;}
 public void Changed(PreviewTab tab){SelectedTab.IsSelected=false;tab.IsSelected=true;SelectedTab=tab;if(Owner!=null)Owner.Home.Visibility=tab==mHomeAppTabButton?Visibility.Visible:Visibility.Collapsed;if(EventOnTabChanged!=null)EventOnTabChanged(this,EventArgs.Empty);}
}
public class PreviewTab {readonly PreviewTabs parent;public string AppName{get;set;}public string AppLabel{get{return AppName;}}public string PackageName{get;set;}public bool IsSelected{get;set;}public bool LastSelection{get;private set;}public PreviewTab(PreviewTabs p){parent=p;}public void Select(bool selected,bool b){LastSelection=selected;if(selected)parent.Changed(this);else IsSelected=false;}}
public class PreviewWelcome {public PreviewManager mHomeAppManager;public PreviewWelcome(PreviewWindow w){mHomeAppManager=new PreviewManager(w);}}
public class PreviewManager {readonly PreviewWindow window;public PreviewManager(PreviewWindow w){window=w;}public void OpenApp(string package,bool flag){window.ShowGame(package);}}
public class PreviewSidebar:Grid {public Slider mVolumeSlider=new Slider{Minimum=0,Maximum=100,Value=50};public void SidebarVisiblityChanged(Visibility value){}public void FullScreenHandler(object s,EventArgs e){}public void LockCursorHandler(object s,EventArgs e){}}
public class PreviewFrontend {public bool IsShootingModeActivated;public int FocusCalls,DeactivateCalls,RefreshCalls,ClientActionCalls;public string CurrentMapperPackage,ClientActionPackage;public void DeactivateFrontend(){DeactivateCalls++;}public void FocusFrontend(){FocusCalls++;}public void ResizeWindow(){}public void RefreshKeyMap(string p){if(ClientActionPackage!=p)throw new InvalidOperationException("Client actions must load before native mapping");RefreshCalls++;CurrentMapperPackage=p;IsShootingModeActivated=false;}}
public class PreviewUtils {readonly PreviewWindow window;public PreviewUtils(PreviewWindow w){window=w;}public void SetVolumeInFrontendAsync(int value){window.mSidebar.mVolumeSlider.Value=value;}}

namespace BlueStacks.Common {
 public sealed class RegistryManager {static readonly RegistryManager instance=new RegistryManager();public static RegistryManager Instance{get{return instance;}}public string ScreenShotsPath{get{return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"fixture");}}}
 public class EngineSettingBase:ContentControl{}
 public enum GraphicsMode {OpenGL,DirectX}
 public class EngineSettingModel {public int RAM{get;set;}public int CoreCount{get;set;}public int PerformanceSettingType{get;set;}}
 public class DisplaySettingsBaseModel {public DisplaySettingsBaseModel(){Dpi="240";ResolutionType=new ResolutionModel();}public string Dpi{get;set;}public ResolutionModel ResolutionType{get;set;}}
 public class ResolutionModel {public ResolutionModel(){ResolutionWidth=1280;ResolutionHeight=1080;}public int ResolutionWidth{get;set;}public int ResolutionHeight{get;set;}}
 public class DisplaySettingsBase {
  readonly PreviewWindow window;public DisplaySettingsBaseModel CurrentDisplaySettingsModel{get;set;}public int MinResolutionWidth{get{return 320;}}public int MinResolutionHeight{get{return 240;}}public int MaxResolutionWidth{get{return 7680;}}public int MaxResolutionHeight{get{return 4320;}}
  public DisplaySettingsBase(Window w,string vm,string oem){window=(PreviewWindow)w;CurrentDisplaySettingsModel=new DisplaySettingsBaseModel();CurrentDisplaySettingsModel.ResolutionType.ResolutionWidth=window.EngineInstanceRegistry.GuestWidth;CurrentDisplaySettingsModel.ResolutionType.ResolutionHeight=window.EngineInstanceRegistry.GuestHeight;}
  public void Init(){}public void SaveDisplaySetting(){window.EngineInstanceRegistry.GuestWidth=CurrentDisplaySettingsModel.ResolutionType.ResolutionWidth;window.EngineInstanceRegistry.GuestHeight=CurrentDisplaySettingsModel.ResolutionType.ResolutionHeight;window.EngineInstanceRegistry.BootParameters="abivalue=7 dpi="+CurrentDisplaySettingsModel.Dpi;}
 }
 public static class Utils {public static string GetDpiFromBootParameters(string s){var m=System.Text.RegularExpressions.Regex.Match(s,@"dpi=(\d+)");return m.Groups[1].Value;}public static void SendChangeFPSToInstanceASync(string vm,int fps){}}
}
namespace BlueStacks.BlueStacksUI {
 public class EngineSettingViewModel {
  readonly PreviewWindow window;public int CpuCores{get;set;}public int Ram{get;set;}public int FrameRate{get;set;}public bool EnableHighFrameRates{get;set;}public BlueStacks.Common.GraphicsMode GraphicsMode{get;set;}public int UserMachineCpuCores{get{return 12;}}public int MinRam{get{return 512;}}public int MaxRam{get{return 16384;}}
  public int[] CpuCoresList{get{return new[]{1,2,4,6,8,12};}}public BlueStacks.Common.EngineSettingModel[] CPUList{get{return new[]{new BlueStacks.Common.EngineSettingModel{PerformanceSettingType=3}};}}public BlueStacks.Common.EngineSettingModel SelectedCPU{get;set;}
  public BlueStacks.Common.EngineSettingModel[] RamList{get;private set;}public BlueStacks.Common.EngineSettingModel SelectedRAM{get;set;}
  public EngineSettingViewModel(Window w,string vm,BlueStacks.Common.EngineSettingBase parent){window=(PreviewWindow)w;CpuCores=6;Ram=4096;FrameRate=60;RamList=new[]{new BlueStacks.Common.EngineSettingModel{RAM=2048},new BlueStacks.Common.EngineSettingModel{RAM=4096},new BlueStacks.Common.EngineSettingModel{RAM=8192},new BlueStacks.Common.EngineSettingModel{PerformanceSettingType=3}};Ram=window.EngineInstanceRegistry.Memory;SelectedRAM=System.Linq.Enumerable.FirstOrDefault(RamList,option=>option.RAM==Ram)??RamList[3];FrameRate=window.EngineInstanceRegistry.FPS;EnableHighFrameRates=window.EngineInstanceRegistry.EnableHighFPS==1;}
  public void Init(){}public void SaveEngineSettings(string vm){window.EngineInstanceRegistry.VCPUs=CpuCores;window.EngineInstanceRegistry.Memory=SelectedRAM.PerformanceSettingType==3?Ram:SelectedRAM.RAM;window.EngineInstanceRegistry.FPS=FrameRate;window.EngineInstanceRegistry.EnableHighFPS=EnableHighFrameRates?1:0;}
 }
 public static class KMManager {public static string sPackageName;public static void CloseWindows(){}public static void LoadIMActions(Window w,string p){sPackageName=p;var native=w as PreviewWindow;if(native!=null){native.SelectedConfig=new object();native.mFrontendHandler.ClientActionCalls++;native.mFrontendHandler.ClientActionPackage=p;}}}
}

