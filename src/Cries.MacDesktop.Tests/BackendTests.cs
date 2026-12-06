using System;
using System.IO;
using System.Reflection;
using System.Windows;
using Cries.Desktop;

class BackendTests {
 static void Check(bool value,string name){if(!value)throw new Exception(name);Console.WriteLine("PASS "+name);}
 [STAThread] static int Main(){try{
  new Application();var window=new PreviewWindow();string root=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"backend-fixture-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);var asm=Assembly.GetExecutingAssembly();var bridge=new RuntimeBridge(window,asm,asm,root,root,root);var backend=new SettingsBackend(bridge);bool committed=false;
  R.Set(backend.Engine,"FrameRate",59);bool restart=backend.Apply(true,false,()=>committed=true);Check(committed&&!restart&&window.EngineInstanceRegistry.FPS==59,"FPS-only apply is immediate");
  R.Set(backend.Engine,"EnableHighFrameRates",true);R.Set(backend.Engine,"FrameRate",1000);restart=backend.Apply(true,false,()=>{});Check(!restart&&window.EngineInstanceRegistry.FPS==1000&&window.EngineInstanceRegistry.EnableHighFPS==1,"high mode accepts 1000 without restart");
  R.Set(backend.Engine,"EnableHighFrameRates",false);R.Set(backend.Engine,"FrameRate",1000);bool rejected=false;try{backend.Apply(true,false,()=>{});}catch(InvalidOperationException){rejected=true;}Check(rejected&&window.EngineInstanceRegistry.FPS==1000,"normal mode rejects over 60 before mutation");backend.Discard();
  string boot=window.EngineInstanceRegistry.BootParameters;int cpu=window.EngineInstanceRegistry.VCPUs;R.Set(backend.Engine,"FrameRate",500);backend.SetCpu(4);rejected=false;try{backend.Apply(true,false,()=>{throw new IOException("injected preferences failure");});}catch(IOException){rejected=true;}Check(rejected&&window.EngineInstanceRegistry.FPS==1000&&window.EngineInstanceRegistry.VCPUs==cpu&&window.EngineInstanceRegistry.BootParameters==boot,"commit failure restores native settings and ABI");backend.Discard();
  backend.SetCpu(4);restart=backend.Apply(true,false,()=>{});Check(restart&&window.EngineInstanceRegistry.VCPUs==4,"CPU apply requests restart");
  R.Set(R.Get(backend.DisplayModel,"ResolutionType"),"ResolutionWidth",1600);restart=backend.Apply(false,true,()=>{});Check(restart&&window.EngineInstanceRegistry.GuestWidth==1600&&window.EngineInstanceRegistry.BootParameters.Contains("abivalue=7"),"display apply preserves ABI and requests restart");
  committed=false;restart=backend.Apply(false,false,()=>committed=true);Check(committed&&!restart,"preferences-only commit skips engine writes");
  using(var lease=new NativeInputLease(bridge)){Check(window.mIsFocusComeFromImap,"editor temporarily suppresses renderer focus");}Check(!window.mIsFocusComeFromImap,"editor restores original focus flag");window.mIsFocusComeFromImap=true;using(var lease=new NativeInputLease(bridge)){}Check(window.mIsFocusComeFromImap,"nested dialog preserves existing editor focus lease");window.mIsFocusComeFromImap=false;
  window.ShowGame("com.axlebolt.standoff2");bridge.Select(bridge.HomeTab);Check(((PreviewTab)bridge.HomeTab).LastSelection&&((PreviewTab)bridge.HomeTab).IsSelected&&window.Home.Visibility==Visibility.Visible,"tab adapter selects home instead of deselecting it");
  Console.WriteLine("11 backend checks passed; offline fixture only.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
