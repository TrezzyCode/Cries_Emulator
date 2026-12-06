using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Automation;
using Cries.Desktop;

class ViewmodelTests {
 static int count;
 static void Check(bool condition,string text){if(!condition)throw new Exception(text);count++;Console.WriteLine("PASS "+text);}
 static bool Reject(Action action){try{action();return false;}catch{return true;}}
 static IEnumerable<DependencyObject> Nodes(DependencyObject root){yield return root;for(int i=0;i<VisualTreeHelper.GetChildrenCount(root);i++)foreach(var child in Nodes(VisualTreeHelper.GetChild(root,i)))yield return child;}
 static T Find<T>(DependencyObject root,string name)where T:DependencyObject{return Nodes(root).OfType<T>().Single(x=>AutomationProperties.GetName(x)==name);}
 static void Layout(FrameworkElement root,double width=1180,double height=704){root.Measure(new Size(width,height));root.Arrange(new Rect(0,0,width,height));root.UpdateLayout();}
 static void Render(FrameworkElement root,string file,double width,double height,double scale){Layout(root,width,height);var bitmap=new RenderTargetBitmap((int)(width*scale),(int)(height*scale),96*scale,96*scale,PixelFormats.Pbgra32);bitmap.Render(root);var png=new PngBitmapEncoder();png.Frames.Add(BitmapFrame.Create(bitmap));using(var stream=File.Create(file))png.Save(stream);}
 [STAThread] static int Main(){try{
  new Application();string output=AppDomain.CurrentDomain.BaseDirectory;string root=Path.Combine(output,"fixture-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);
  string file=ViewmodelDocument.Location(root,"Android_1","com.axlebolt.standoff2");var doc=new ViewmodelDocument(file,"Android_1","com.axlebolt.standoff2");
  Check(!File.Exists(file)&&!doc.Values.Enabled&&doc.Values.OriginalProjection&&!doc.Values.VerticalDegrees.HasValue,"missing profile preserves disabled original values without writing");
  var alias=doc.Values;alias.Enabled=true;Check(!doc.Values.Enabled,"draft copies cannot mutate committed values");
  doc.Save(doc.Values,null);Check(!File.Exists(file),"unchanged defaults do not create a profile");
  var desired=new ViewmodelValues{Enabled=true,OffsetX=.073,OffsetY=-.073,OriginalProjection=false,VerticalDegrees=44.2};doc.Save(desired,null);byte[] saved=File.ReadAllBytes(file);
  var restored=new ViewmodelDocument(file,"Android_1","com.axlebolt.standoff2");Check(restored.Values.Same(desired),"requested viewmodel parameters persist in separate per-instance/app profile");
  Check(!ViewmodelRuntime.Available&&ViewmodelRuntime.Status.Contains("尚不改变"),"saved preference cannot report a live renderer connection");
  restored.Save(restored.Values,null);Check(saved.SequenceEqual(File.ReadAllBytes(file)),"no-op save preserves exact bytes");
  var other=desired.Copy();other.OffsetX=-.02;Check(Reject(()=>restored.Save(other,()=>{throw new IOException("fixture commit failure");}))&&saved.SequenceEqual(File.ReadAllBytes(file))&&restored.Values.Same(desired),"later commit failure restores prior profile and committed draft");
  restored.Save(other,null);Check(new ViewmodelDocument(file,"Android_1","com.axlebolt.standoff2").Values.Same(other),"retry succeeds after rollback");
  Check(Reject(()=>doc.Save(desired,null))&&new ViewmodelDocument(file,"Android_1","com.axlebolt.standoff2").Values.Same(other),"concurrent profile change is rejected without overwrite");
  string fresh=Path.Combine(root,"fresh.json");var freshDoc=new ViewmodelDocument(fresh,"Android_1","com.axlebolt.standoff2");Check(Reject(()=>freshDoc.Save(desired,()=>{throw new IOException();}))&&!File.Exists(fresh),"failed first save restores absence of profile");
  Check(Reject(()=>ViewmodelDocument.Location(root,"..","com.axlebolt.standoff2"))&&Reject(()=>ViewmodelDocument.Location(root,"Android_1","../game")),"profile path rejects parent traversal and separators");
  Check(Reject(()=>new ViewmodelDocument(file,"Android_2","com.axlebolt.standoff2")),"profile target mismatch is rejected");
  foreach(double n in new[]{double.NaN,double.PositiveInfinity,1.0001,-1.0001}){var bad=desired.Copy();bad.OffsetY=n;Check(Reject(()=>bad.Validate()),"invalid normalized offset rejected: "+n);}
  foreach(double n in new[]{double.NaN,34.99,120.01}){var bad=desired.Copy();bad.VerticalDegrees=n;Check(Reject(()=>bad.Validate()),"invalid degree rejected: "+n);}
  var source=desired.Copy();source.OriginalProjection=true;Check(source.NativeVerticalDegrees==0,"source projection maps to preserve sentinel, never forced 40 degrees");
  source.OriginalProjection=false;source.VerticalDegrees=null;Check(Reject(()=>source.Validate()),"custom projection requires explicit valid degree");
  string corrupt=Path.Combine(root,"corrupt.json");File.WriteAllText(corrupt,"{broken");Check(Reject(()=>new ViewmodelDocument(corrupt,"Android_1","com.axlebolt.standoff2"))&&File.ReadAllText(corrupt)=="{broken","corrupt profile is not silently reset or overwritten");
  File.WriteAllText(corrupt,"{\"Schema\":3,\"Instance\":\"Android_1\",\"Package\":\"com.axlebolt.standoff2\",\"Values\":{}}");Check(Reject(()=>new ViewmodelDocument(corrupt,"Android_1","com.axlebolt.standoff2")),"future schema is not downgraded");

  var w=new PreviewWindow();var asm=Assembly.GetExecutingAssembly();string pageRoot=Path.Combine(root,"page");Directory.CreateDirectory(pageRoot);var bridge=new RuntimeBridge(w,asm,asm,pageRoot,pageRoot,pageRoot);var shell=new Shell(w,bridge);var page=new SettingsPage(shell);page.Select(SectionId.Viewmodel);Layout(page.Root);
  Check(Find<Button>(page.Root,"枪械视角")!=null&&Find<Button>(page.Root,"保存并返回游戏")!=null,"approved viewmodel page registers in existing settings and save footer");
  var enable=Find<CheckBox>(page.Root,"启用自定义视角");Check(enable.IsChecked==false&&!Find<Slider>(page.Root,"X 偏移量滑块").IsEnabled,"initial disabled preference is shown accurately");
  enable.IsChecked=true;var x=Find<TextBox>(page.Root,"X 偏移量数值");var y=Find<TextBox>(page.Root,"Y 偏移量数值");x.Text="7.3";y.Text="-7.3";
  Check(Find<Slider>(page.Root,"X 偏移量滑块").Value==7.3&&Find<Slider>(page.Root,"Y 偏移量滑块").Value==-7.3,"numeric edits update independent signed X/Y sliders");
  x.Text="100";y.Text="-100";Check(Find<Slider>(page.Root,"X 偏移量滑块").Value==100&&Find<Slider>(page.Root,"Y 偏移量滑块").Value==-100&&Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"expanded X/Y endpoints synchronize and can save");
  x.Text="100.1";Check(!Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"expanded X limit rejects out-of-range input rather than silently clamping");x.Text="7.3";y.Text="-7.3";
  Check(Find<Slider>(page.Root,"Z 偏移量滑块").IsEnabled&&Find<TextBox>(page.Root,"Z 偏移量数值").IsEnabled,"approved independent Z row is enabled");
  var zInput=Find<TextBox>(page.Root,"Z 偏移量数值");zInput.Text="-3";Check(Find<Slider>(page.Root,"Z 偏移量滑块").Value==-3,"Z input independently synchronizes its relative slider");zInput.Text="10.1";Check(!Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"out of bounds Z blocks save");zInput.Text="0";
  var original=Find<CheckBox>(page.Root,"保留原始投影");Check(original.IsChecked==true&&!Find<TextBox>(page.Root,"枪械 FOV 数值").IsEnabled,"original projection disables FOV editing");original.IsChecked=false;
  Check(Find<TextBox>(page.Root,"枪械 FOV 数值").Text==""&&!Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"unchecking original projection does not secretly select 40 degrees");
  Find<TextBox>(page.Root,"枪械 FOV 数值").Text="44.2";Check(Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"explicit degree completes a valid draft");
  foreach(double degrees in new[]{60.0,90.0,120.0}){Find<Button>(page.Root,"FOV "+degrees+" 度").RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));Check(Find<Slider>(page.Root,"枪械 FOV 滑块").Value==degrees&&Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"approved FOV preset selects valid explicit degrees: "+degrees);}Find<TextBox>(page.Root,"枪械 FOV 数值").Text="44.2";
  x.Text="bad";Check(!Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"invalid relative offset blocks save");
  page.Select(SectionId.General);page.Select(SectionId.Viewmodel);Layout(page.Root);Check(Find<TextBox>(page.Root,"X 偏移量数值").Text=="bad"&&!Find<Button>(page.Root,"保存并返回游戏").IsEnabled,"invalid raw draft survives page navigation");
  Find<TextBox>(page.Root,"X 偏移量数值").Text="7.3";
  int cpu=w.EngineInstanceRegistry.VCPUs,ram=w.EngineInstanceRegistry.Memory,fps=w.EngineInstanceRegistry.FPS,width=w.EngineInstanceRegistry.GuestWidth,height=w.EngineInstanceRegistry.GuestHeight;string boot=w.EngineInstanceRegistry.BootParameters;
  page.Save();Layout(page.Root);string pageFile=ViewmodelDocument.Location(pageRoot,"Preview","com.axlebolt.standoff2");var pageDoc=new ViewmodelDocument(pageFile,"Preview","com.axlebolt.standoff2");
  Check(pageDoc.Values.Same(desired)&&!page.Dirty,"page save persists exact mapped offsets and explicit degrees");
  Check(cpu==w.EngineInstanceRegistry.VCPUs&&ram==w.EngineInstanceRegistry.Memory&&fps==w.EngineInstanceRegistry.FPS&&width==w.EngineInstanceRegistry.GuestWidth&&height==w.EngineInstanceRegistry.GuestHeight&&boot==w.EngineInstanceRegistry.BootParameters,"viewmodel save preserves CPU RAM FPS resolution and Android boot mode");
  Check(!File.Exists(Path.Combine(Entry.Assets,"preferences-Preview.json")),"viewmodel-only save does not rewrite general preferences");
  Find<TextBox>(page.Root,"X 偏移量数值").Text="1.5";page.Cancel();Layout(page.Root);Check(Find<TextBox>(page.Root,"X 偏移量数值").Text=="7.3"&&!page.Dirty,"cancel reloads saved viewmodel values");
  Find<Button>(page.Root,"恢复原始").RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));Layout(page.Root);Check(page.Dirty&&!Find<CheckBox>(page.Root,"启用自定义视角").IsChecked.Value&&Find<TextBox>(page.Root,"X 偏移量数值").Text=="0"&&Find<CheckBox>(page.Root,"保留原始投影").IsChecked.Value,"restore original button resets the whole draft, not live game or unrelated settings");page.Cancel();Layout(page.Root);
  Render(page.Root,Path.Combine(output,"viewmodel-1180.png"),1180,704,1);
  Render(page.Root,Path.Combine(output,"viewmodel-840.png"),840,504,1);
  foreach(string name in new[]{"恢复原始","取消","保存并返回游戏"}){var b=Find<Button>(page.Root,name);var rect=b.TransformToAncestor(page.Root).TransformBounds(new Rect(0,0,b.ActualWidth,b.ActualHeight));Check(rect.Left>=0&&rect.Top>=0&&rect.Right<=840&&rect.Bottom<=504,"minimum-size footer reachable: "+name);}
  Render(page.Root,Path.Combine(output,"viewmodel-render-125.png"),1180,704,1.25);
  var concurrent=new ViewmodelDocument(pageFile,"Preview","com.axlebolt.standoff2");var newest=concurrent.Values;newest.OffsetX=.02;concurrent.Save(newest,null);
  Find<TextBox>(page.Root,"X 偏移量数值").Text="1.5";page.Save();Layout(page.Root);
  Check(page.Dirty&&Find<TextBox>(page.Root,"X 偏移量数值").Text=="1.5"&&Nodes(page.Root).OfType<TextBlock>().Any(label=>label.Text.Contains("草稿已保留")),"save conflict retains draft and displays failure rather than returning success");
  page.Select(SectionId.Performance);Layout(page.Root);var cpuChoice=Find<ComboBox>(page.Root,"CPU 核心数");cpuChoice.SelectedItem=4;page.Select(SectionId.Viewmodel);Layout(page.Root);page.Save();
  Check(w.EngineInstanceRegistry.VCPUs==cpu&&new ViewmodelDocument(pageFile,"Preview","com.axlebolt.standoff2").Values.OffsetX==.02,"viewmodel commit conflict rolls back a mixed native CPU apply");page.Cancel();Layout(page.Root);
  Check(Find<TextBox>(page.Root,"X 偏移量数值").Text=="2","cancel reloads newer saved profile instead of restoring a historical snapshot");
  var returnWindow=new PreviewWindow();string returnRoot=Path.Combine(root,"return");Directory.CreateDirectory(returnRoot);var returnBridge=new RuntimeBridge(returnWindow,asm,asm,returnRoot,returnRoot,returnRoot);var returnShell=new Shell(returnWindow,returnBridge);
  returnWindow.ShowGame("com.axlebolt.standoff2");returnShell.Attach();returnShell.AttachHome(returnWindow.Home);returnShell.OpenSettings(SectionId.Viewmodel);var settingsRoot=(Grid)returnWindow.Home.Content;Layout(settingsRoot);
  Find<CheckBox>(settingsRoot,"启用自定义视角").IsChecked=true;Find<TextBox>(settingsRoot,"X 偏移量数值").Text="3";Find<Button>(settingsRoot,"保存并返回游戏").RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));
  Check(returnBridge.SelectedTab==returnWindow.mTopBar.mAppTabButtons.Game&&returnWindow.Home.Visibility==Visibility.Collapsed,"save-and-return button restores the same preexisting game tab in owned shell fixture");returnShell.Dispose();returnWindow.Close();
  var focusWindow=new PreviewWindow();var focusBridge=new RuntimeBridge(focusWindow,asm,asm,root,root,root);Check(!focusBridge.RestoreGameInput()&&focusWindow.mFrontendHandler.FocusCalls==0,"home/search focus is not replaced by a native game focus request");focusWindow.ShowGame("com.axlebolt.standoff2");Check(focusBridge.RestoreGameInput()&&focusWindow.mFrontendHandler.FocusCalls==1,"selected native game can restore frontend focus instead of retaining hidden home textbox focus");focusWindow.mIsFocusComeFromImap=true;Check(!focusBridge.RestoreGameInput()&&focusWindow.mFrontendHandler.FocusCalls==1,"editor/dialog input lease prevents game from stealing keyboard focus");focusWindow.mIsFocusComeFromImap=false;Check(focusBridge.RestoreGameInput()&&focusWindow.mFrontendHandler.FocusCalls==2,"releasing editor lease allows the same game frontend focus to be restored");Check(focusWindow.mFrontendHandler.RefreshCalls==1&&focusWindow.mFrontendHandler.CurrentMapperPackage=="com.axlebolt.standoff2","native game focus reasserts selected game mapper while repeated activation is debounced");focusWindow.mFrontendHandler.CurrentMapperPackage="com.bluestacks.appmart";BlueStacks.BlueStacksUI.KMManager.sPackageName="com.bluestacks.appmart";Check(focusBridge.SynchronizeGameKeymap(DateTime.UtcNow.AddSeconds(1))&&focusWindow.mFrontendHandler.CurrentMapperPackage=="com.axlebolt.standoff2","late native home notification is repaired by bounded selected-game reconciliation");focusWindow.mIsFocusComeFromImap=true;Check(!focusBridge.SynchronizeGameKeymap(DateTime.UtcNow.AddSeconds(2))&&focusWindow.mFrontendHandler.RefreshCalls==2,"editor lease also blocks delayed mapper refresh");focusWindow.mIsFocusComeFromImap=false;focusBridge.Select(focusBridge.HomeTab);Check(!focusBridge.SynchronizeGameKeymap(DateTime.UtcNow.AddSeconds(3))&&focusWindow.mFrontendHandler.RefreshCalls==2,"home tab keeps its own input mapping and does not reassert the game");focusBridge.CancelGameKeymapRecovery();focusWindow.Close();
  var culture=CultureInfo.CurrentCulture;try{System.Threading.Thread.CurrentThread.CurrentCulture=CultureInfo.GetCultureInfo("de-DE");var localized=new ViewmodelControls(desired);Layout(localized,800,600);Find<TextBox>(localized,"X 偏移量数值").Text="2,5";Check(localized.Valid&&Math.Abs(localized.Values.OffsetX-.025)<1e-10,"numeric fields follow current decimal culture");}finally{System.Threading.Thread.CurrentThread.CurrentCulture=culture;}
  shell.Dispose();w.Close();Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned WPF/store fixture; no emulator runtime integration\",\"runtimeIntegrated\":false}");return 0;
 }catch(Exception error){Console.Error.WriteLine(error);return 1;}}
}
