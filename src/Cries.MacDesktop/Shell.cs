using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Globalization;
using System.Linq;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;
using System.Web.Script.Serialization;
using System.Windows.Media.Animation;

namespace Cries.Desktop {
 internal sealed class DesktopPreferences {
  public bool StartFullscreen=false,RememberWindow=true,ReduceMotion=false;
  public double Width=1180,Height=760;
  public double? Left,Top;
 }
 internal sealed class Shell:IDisposable {
  readonly Window window;
  ContentControl home,top;
  Grid desktop;
  StackPanel tabs,dock;
  TextBlock clock,date,status,headerTitle;
  FrameworkElement headerTools;
  Button settingsBack;
  TextBox search;
  Popup appsPopup;
  Popup controlCenter;
  FullscreenTools fullscreenTools;bool fullscreenActive,restoreFullscreenAfterSettings;GameKeyHints keyHints;
  HandHotkey handHotkey;
  CrosshairOverlay crosshair;CrosshairHotkey crosshairHotkey;
  internal CrosshairOverlay Crosshair {get{return crosshair??(crosshair=new CrosshairOverlay(this));}}
  internal string CheckShortcut(string text,bool hand){string problem=HandShortcut.Check(text,Bridge.KeymapPath("com.axlebolt.standoff2"));if(problem!=null||string.IsNullOrEmpty(text))return problem;var gesture=HandShortcut.Parse(text);string other=hand?Crosshair.Value.Shortcut:new ViewmodelDocument(ViewmodelDocument.Location(Bridge.Root,Bridge.Vm,"com.axlebolt.standoff2"),Bridge.Vm,"com.axlebolt.standoff2").Values.HandShortcut;if(!string.IsNullOrEmpty(other)){var used=HandShortcut.Parse(other);if(used.Key==gesture.Key&&used.Modifiers==gesture.Modifiers)return hand?"此快捷键已用于准星显示":"此快捷键已用于左右手切换";}return null;}
  internal bool ViewmodelEditing {get{return fullscreenTools!=null&&fullscreenTools.IsEditing;}}
  internal bool HintsSuppressed {get{return inSettings||editor!=null||disposed||confirmingClose;}}
  GameKeyHints Hints {get{return keyHints??(keyHints=new GameKeyHints(this));}}
  internal UIElement HintControls(string package=null){return Hints.Controls(string.IsNullOrWhiteSpace(package)||package=="com.bluestacks.appmart"?"com.axlebolt.standoff2":package);}
  WrapPanel applications;
  DispatcherTimer timer,editorWait;
  FileSystemWatcher watcher;
  EventHandler<EventArgs> onTabsChanged;
  object tabController,returnTab;
  SettingsPage settings;
  KeymapEditor editor;
  bool attached,disposed,inSettings,confirmingClose;
  DesktopPreferences committed;
  int lastAudible=50;
  List<AppItem> apps=new List<AppItem>();
  public RuntimeBridge Bridge {get;private set;}
  public DesktopPreferences Preferences {get;private set;}
  string preferencesPath {get{return System.IO.Path.Combine(Entry.Assets,"preferences-"+Bridge.Vm+".json");}}
  public Shell(Window instance):this(instance,new RuntimeBridge(instance)){}
  internal Shell(Window instance,RuntimeBridge bridge){window=instance;Bridge=bridge;ReloadPreferences();}
  static DesktopPreferences Copy(DesktopPreferences source){var json=new JavaScriptSerializer();return json.Deserialize<DesktopPreferences>(json.Serialize(source));}
  public void ReloadPreferences(){Preferences=new DesktopPreferences();try{if(File.Exists(preferencesPath))Preferences=new JavaScriptSerializer().Deserialize<DesktopPreferences>(File.ReadAllText(preferencesPath))??new DesktopPreferences();}catch(Exception e){Entry.Log("preferences-read",e);}committed=Copy(Preferences);MetallicLogo.Configure(window,Preferences.ReduceMotion);}
  void RememberGeometry(DesktopPreferences value){if(value.RememberWindow&&window.WindowState==WindowState.Normal){value.Width=window.Width;value.Height=window.Height;value.Left=window.Left;value.Top=window.Top;}}
  void WritePreferences(DesktopPreferences value){Directory.CreateDirectory(Entry.Assets);string temporary=preferencesPath+"."+Guid.NewGuid().ToString("N")+".tmp";try{File.WriteAllText(temporary,new JavaScriptSerializer().Serialize(value));if(File.Exists(preferencesPath))File.Replace(temporary,preferencesPath,null);else File.Move(temporary,preferencesPath);}finally{if(File.Exists(temporary))File.Delete(temporary);}}
  public void SavePreferences(){RememberGeometry(Preferences);WritePreferences(Preferences);committed=Copy(Preferences);MetallicLogo.Configure(window,Preferences.ReduceMotion);}
  public void Reveal(UIElement element){if(Preferences.ReduceMotion)return;element.BeginAnimation(UIElement.OpacityProperty,new DoubleAnimation(0,1,TimeSpan.FromMilliseconds(110)));}
  internal void Guard(string action,Action work){try{work();}catch(Exception e){Entry.Log(action,e);Notify(action+"未完成，请重试");}}
  public void Notify(string text){if(inSettings&&settings!=null){settings.ShowHint(text);return;}if(status!=null){status.Text=text;status.Visibility=string.IsNullOrEmpty(text)?Visibility.Collapsed:Visibility.Visible;}}
  public void Attach(){if(attached||disposed)return;attached=true;
   Guard("界面初始化",()=>{
    var side=Bridge.Sidebar as FrameworkElement;if(side!=null){side.Visibility=Visibility.Collapsed;side.Width=0;var parent=side.Parent as Grid;int col=Grid.GetColumn(side);if(parent!=null&&col>0&&col<parent.ColumnDefinitions.Count)parent.ColumnDefinitions[col].Width=new GridLength(0);R.Call(side,"SidebarVisiblityChanged",Visibility.Collapsed);}
    top=R.Get(window,"mTopBar") as ContentControl;if(top==null)throw new InvalidOperationException("缺少标题栏宿主");BuildHeader();
    var outer=R.Get(window,"OuterBorder") as Border;if(outer!=null){outer.Background=UI.Bg;outer.BorderBrush=C.Faint;outer.CornerRadius=new CornerRadius(16);}
    window.Title="Cries";window.Background=UI.Bg;window.Icon=UI.Bitmap(System.IO.Path.Combine(Entry.Assets,"icon.png"));window.MinWidth=840;window.MinHeight=560;UI.Chrome(window);
    if(Preferences.RememberWindow){window.Width=Math.Min(Math.Max(840,Preferences.Width),SystemParameters.WorkArea.Width);window.Height=Math.Min(Math.Max(560,Preferences.Height),SystemParameters.WorkArea.Height);if(Preferences.Left.HasValue&&Preferences.Top.HasValue){var area=SystemParameters.WorkArea;window.Left=Math.Max(area.Left,Math.Min(Preferences.Left.Value,area.Right-window.Width));window.Top=Math.Max(area.Top,Math.Min(Preferences.Top.Value,area.Bottom-window.Height));}}
    window.PreviewKeyDown+=OnKeyDown;window.Activated+=OnActivated;Hints.Sync();handHotkey=new HandHotkey(this);Crosshair.Sync();crosshairHotkey=new CrosshairHotkey(this);
    timer=new DispatcherTimer{Interval=TimeSpan.FromSeconds(30)};timer.Tick+=(s,e)=>TickClock();timer.Start();
    if(Preferences.StartFullscreen)window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new Action(()=>Guard("启动全屏",()=>Bridge.Tool("FullScreenHandler"))));
    EarlyBootCurtain.ChromeReady(window);
   });
  }
  void OnKeyDown(object sender,KeyEventArgs e){if(e.Key==Key.Escape&&appsPopup!=null&&appsPopup.IsOpen){appsPopup.IsOpen=false;e.Handled=true;}}
  void OnActivated(object sender,EventArgs e){RestoreGameInput();}
  internal void RestoreGameInput(){
   if(disposed||inSettings||editor!=null||ViewmodelEditing||(appsPopup!=null&&appsPopup.IsOpen)||(controlCenter!=null&&controlCenter.IsOpen))return;
   window.Dispatcher.BeginInvoke(DispatcherPriority.ContextIdle,new Action(()=>{if(!disposed&&Bridge.InputActive&&!inSettings&&editor==null&&!ViewmodelEditing&&(appsPopup==null||!appsPopup.IsOpen)&&(controlCenter==null||!controlCenter.IsOpen))Guard("恢复游戏输入",()=>{Bridge.RestoreGameInput();});}));
  }
  UIElement Traffic(string color,string label,Action action){var symbol=label=="关闭"?"M8,8L16,16 M16,8L8,16":label=="最小化"?"M8,12H16":"M8,13V8H13 M16,11V16H11";var dot=new Grid{Width=14,Height=14};dot.Children.Add(new Ellipse{Fill=UI.Brush(color)});dot.Children.Add(new System.Windows.Shapes.Path{Data=Geometry.Parse(symbol),Stroke=UI.Brush(label=="关闭"?"#53262A":label=="最小化"?"#60481D":"#174E32"),StrokeThickness=1.7,Stretch=Stretch.Uniform,Width=7,Height=7,HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Center});var b=UI.Button(dot,label,x=>action(),22,30);b.Background=Brushes.Transparent;return b;}
  void BuildHeader(){
   var method=window.GetType().GetMethod("TopBar_MouseDown",System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic|System.Reflection.BindingFlags.Public);
   if(method!=null){var handler=Delegate.CreateDelegate(typeof(MouseButtonEventHandler),window,method);for(DependencyObject item=top;item!=null;item=VisualTreeHelper.GetParent(item)){var element=item as UIElement;if(element==null)continue;foreach(var routed in new[]{UIElement.MouseDownEvent,UIElement.PreviewMouseDownEvent,UIElement.MouseLeftButtonDownEvent,UIElement.PreviewMouseLeftButtonDownEvent,Control.MouseDoubleClickEvent,Control.PreviewMouseDoubleClickEvent})element.RemoveHandler(routed,handler);}}
   tabController=Bridge.Tabs;var native=tabController as FrameworkElement;if(native==null)throw new InvalidOperationException("缺少会话控制器");UI.Detach(native);
   var root=new Grid{Background=C.Material("#2A2C30","#202225"),ClipToBounds=true};root.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(210)});root.ColumnDefinitions.Add(new ColumnDefinition());root.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(184)});
   // Compatibility controller stays loaded, but none of its UI is displayed.
   native.Visibility=Visibility.Hidden;native.Width=1000;native.Height=40;root.Children.Add(native);
   var brand=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(12,0,0,0),VerticalAlignment=VerticalAlignment.Center};brand.Children.Add(Traffic("#FF5F57","关闭",RequestClose));brand.Children.Add(Traffic("#FEBC2E","最小化",()=>window.WindowState=WindowState.Minimized));brand.Children.Add(Traffic("#28C840","最大化",ToggleWindowSize));brand.Children.Add(new Border{Width=1,Height=25,Background=C.Faint,Margin=new Thickness(10,0,8,0)});brand.Children.Add(UI.Logo(78));root.Children.Add(brand);
   tabs=new StackPanel{Orientation=Orientation.Horizontal,VerticalAlignment=VerticalAlignment.Center,HorizontalAlignment=HorizontalAlignment.Center};var scroll=new ScrollViewer{Content=tabs,HorizontalScrollBarVisibility=ScrollBarVisibility.Hidden,VerticalScrollBarVisibility=ScrollBarVisibility.Disabled};Grid.SetColumn(scroll,1);root.Children.Add(scroll);
   headerTitle=UI.Text("设置",18);headerTitle.FontWeight=FontWeights.SemiBold;headerTitle.HorizontalAlignment=HorizontalAlignment.Center;headerTitle.Visibility=Visibility.Collapsed;Grid.SetColumn(headerTitle,1);root.Children.Add(headerTitle);
   var tools=new StackPanel{Orientation=Orientation.Horizontal,HorizontalAlignment=HorizontalAlignment.Right,VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(0,0,14,0)};Grid.SetColumn(tools,2);root.Children.Add(tools);
   headerTools=tools;settingsBack=C.Button("返回我的游戏",()=>ReturnFromSettings(),false,154);settingsBack.Visibility=Visibility.Collapsed;settingsBack.HorizontalAlignment=HorizontalAlignment.Right;settingsBack.Margin=new Thickness(0,0,14,0);Grid.SetColumn(settingsBack,2);root.Children.Add(settingsBack);
   tools.Children.Add(UI.Button(UI.Icon("keyboard"),"键位编辑",b=>OpenEditor(),38,36));tools.Children.Add(UI.Button(UI.Icon("fullscreen"),"全屏",b=>Defer(()=>Bridge.Tool("FullScreenHandler")),38,36));
   tools.Children.Add(UI.Button(UI.Icon("controls"),"控制中心",b=>OpenControlCenter(b),38,36));tools.Children.Add(UI.Button(UI.Icon("settings"),"设置",b=>OpenSettings(SectionId.Performance),38,36));
   bool previousCaptionClick=false,captionInitialMax=false;int previousCaptionTime=0;Point previousCaptionPoint=new Point();
   root.AddHandler(UIElement.MouseLeftButtonDownEvent,new MouseButtonEventHandler((s,e)=>{
    if(!IsCaptionSurface(e.OriginalSource as DependencyObject,root)){previousCaptionClick=false;return;}e.Handled=true;
    var point=window.PointToScreen(e.GetPosition(window));uint elapsed=unchecked((uint)(e.Timestamp-previousCaptionTime));
    bool doubleClick=e.ClickCount>=2||(previousCaptionClick&&elapsed<=GetDoubleClickTime()&&Math.Abs(point.X-previousCaptionPoint.X)<=GetSystemMetrics(36)&&Math.Abs(point.Y-previousCaptionPoint.Y)<=GetSystemMetrics(37));
    if(!doubleClick)captionInitialMax=IsWindowMaximized();previousCaptionTime=e.Timestamp;previousCaptionPoint=point;previousCaptionClick=!doubleClick;
    if(doubleClick){SetWindowMaximized(!captionInitialMax);return;}
    if(e.LeftButton==MouseButtonState.Pressed){var before=window.PointToScreen(new Point());window.DragMove();var after=window.PointToScreen(new Point());if(Math.Abs(after.X-before.X)>1||Math.Abs(after.Y-before.Y)>1)previousCaptionClick=false;}
   }),true);
   top.Content=root;top.Height=54;top.MinWidth=0;
   var parent=top.Parent as Grid;if(parent!=null){int row=Grid.GetRow(top);if(row<parent.RowDefinitions.Count)parent.RowDefinitions[row].Height=GridLength.Auto;}
   R.Set(window,"ParentWindowHeightDiff",56);R.Call(window,"HandleDisplaySettingsChanged");
   var previous=R.Get(tabController,"EventOnTabChanged") as EventHandler<EventArgs>;onTabsChanged=(s,e)=>window.Dispatcher.BeginInvoke(new Action(()=>{RefreshTabs();RestoreGameInput();}));R.Set(tabController,"EventOnTabChanged",previous+onTabsChanged);RefreshTabs();RestoreGameInput();
  }
  bool IsWindowMaximized(){return window.WindowState==WindowState.Maximized||Convert.ToBoolean(R.Get(window,"mIsDmmMaximised")??false);}
  void ToggleWindowSize(){SetWindowMaximized(!IsWindowMaximized());}
  void SetWindowMaximized(bool maximize){Guard("窗口大小",()=>{if(IsWindowMaximized()==maximize)return;var sizing=R.Get(window,"mResizeHandler");if(sizing==null){window.WindowState=maximize?WindowState.Maximized:WindowState.Normal;return;}if(!Convert.ToBoolean(R.Get(sizing,"IsMinMaxEnabled")??false)){Notify("窗口正在初始化，请稍候再试");return;}if(maximize)R.Call(window,"MaximizeWindow");else R.Call(window,"RestoreWindows",false);});}
  void Defer(Action action){window.Dispatcher.BeginInvoke(DispatcherPriority.Background,new Action(()=>Guard("操作",action)));}
  [System.Runtime.InteropServices.DllImport("user32.dll")] static extern uint GetDoubleClickTime();
  [System.Runtime.InteropServices.DllImport("user32.dll")] static extern int GetSystemMetrics(int index);
  internal static bool IsCaptionSurface(DependencyObject source,DependencyObject caption){for(var node=source;node!=null;){if(node is ButtonBase||node is TextBoxBase||node is Selector||node is Slider||node is ScrollBar||node is Thumb||node is MenuItem||node is System.Windows.Documents.Hyperlink)return false;if(node==caption)return true;var text=node as FrameworkContentElement;node=text!=null?text.Parent:node is Visual?VisualTreeHelper.GetParent(node):LogicalTreeHelper.GetParent(node);}return false;}
  void RefreshTabs(){if(tabs==null)return;tabs.Children.Clear();foreach(var tab in Bridge.OpenTabs()){var current=tab;bool isHome=tab==Bridge.HomeTab;string name=isHome?"我的游戏":Convert.ToString(R.Get(tab,"AppName"));if(string.IsNullOrWhiteSpace(name))name=Convert.ToString(R.Get(tab,"AppLabel"));if(string.IsNullOrWhiteSpace(name))continue;var content=new StackPanel{Orientation=Orientation.Horizontal};if(!isHome){string pkg=Convert.ToString(R.Get(tab,"PackageName"));var app=apps.FirstOrDefault(a=>a.Package==pkg);if(app!=null){var img=C.AppImage(System.IO.Path.Combine(Bridge.Gadget,System.IO.Path.GetFileName(app.Image)),22);img.Margin=new Thickness(0,0,8,0);content.Children.Add(img);}}var label=UI.Text(name,14);label.MaxWidth=130;label.TextTrimming=TextTrimming.CharacterEllipsis;content.Children.Add(label);var b=UI.Button(content,name,x=>{if(inSettings&&!ReturnFromSettings())return;if(editor!=null&&!editor.RequestFinish())return;Bridge.Select(current);},isHome?155:170,34);b.Margin=new Thickness(2,0,2,0);b.Background=Convert.ToBoolean(R.Get(tab,"IsSelected")??false)?C.Accent:UI.Surface;tabs.Children.Add(b);}tabs.Visibility=inSettings?Visibility.Collapsed:Visibility.Visible;headerTitle.Visibility=inSettings?Visibility.Visible:Visibility.Collapsed;headerTools.Visibility=inSettings?Visibility.Collapsed:Visibility.Visible;settingsBack.Visibility=inSettings?Visibility.Visible:Visibility.Collapsed;if(keyHints!=null)keyHints.Sync();if(crosshair!=null)crosshair.Sync();}
  public void AttachHome(ContentControl view){if(home==view)return;if(home!=null)home.Content=null;home=view;if(desktop==null)BuildDesktop();else home.Content=inSettings&&settings!=null?settings.Root:desktop;EarlyBootCurtain.HomeReady(window);}
  void BuildDesktop(){
   desktop=new Grid{Background=new ImageBrush(UI.Bitmap(System.IO.Path.Combine(Entry.Assets,"wallpaper.png"))){Stretch=Stretch.UniformToFill},ClipToBounds=true};
   var info=new StackPanel{Margin=new Thickness(40,34,0,0),HorizontalAlignment=HorizontalAlignment.Left,VerticalAlignment=VerticalAlignment.Top};clock=UI.Text("",52);clock.FontWeight=FontWeights.Light;date=UI.Text("",17,UI.Muted);date.Margin=new Thickness(0,6,0,20);info.Children.Add(clock);info.Children.Add(date);search=C.Input("搜索应用","",0);search.BorderThickness=new Thickness(1);search.TextChanged+=(s,e)=>FilterApps();var searchField=C.Search(search,"搜索应用");searchField.Width=280;info.Children.Add(searchField);
   ReadApps();var game=apps.FirstOrDefault(a=>a.Package=="com.axlebolt.standoff2");if(game!=null){var quick=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(0,28,0,0)};quick.Children.Add(C.AppImage(System.IO.Path.Combine(Bridge.Gadget,System.IO.Path.GetFileName(game.Image)),64));var details=new StackPanel{Margin=new Thickness(16,0,0,0)};details.Children.Add(UI.Text("Standoff 2",21));details.Children.Add(C.Help("已安装"));var launch=C.Button("启动游戏",()=>OpenApp(game.Package),true,112);launch.Margin=new Thickness(0,10,0,0);launch.HorizontalAlignment=HorizontalAlignment.Left;details.Children.Add(launch);quick.Children.Add(details);info.Children.Add(quick);}desktop.Children.Add(info);
   status=C.Help("");status.Visibility=Visibility.Collapsed;status.Margin=new Thickness(40,0,40,136);status.VerticalAlignment=VerticalAlignment.Bottom;desktop.Children.Add(status);
   dock=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(14,7,14,7)};var deck=new Border{Child=dock,CornerRadius=new CornerRadius(18),Background=C.Material("#CE34363A","#E025272B"),BorderBrush=UI.Brush("#62676E"),BorderThickness=new Thickness(1),HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Bottom,Margin=new Thickness(20,0,20,24)};desktop.Children.Add(deck);RefreshDock();
   applications=new WrapPanel{MaxWidth=520,Margin=new Thickness(12)};appsPopup=new Popup{PlacementTarget=search,Placement=PlacementMode.Bottom,AllowsTransparency=true,StaysOpen=false,PopupAnimation=PopupAnimation.None,Child=UI.Box(C.Scroll(applications),UI.Surface,12)};
   home.Content=desktop;TickClock();
   if(watcher==null&&Directory.Exists(Bridge.Gadget)){watcher=new FileSystemWatcher(Bridge.Gadget,"apps_"+Bridge.Vm+".json"){NotifyFilter=NotifyFilters.LastWrite|NotifyFilters.FileName};FileSystemEventHandler refresh=(s,e)=>window.Dispatcher.BeginInvoke(new Action(()=>Guard("应用列表",()=>{ReadApps();RefreshDock();})));watcher.Changed+=refresh;watcher.Created+=refresh;watcher.Renamed+=(s,e)=>refresh(s,e);watcher.EnableRaisingEvents=true;}
  }
  void TickClock(){if(clock==null)return;clock.Text=DateTime.Now.ToString("HH:mm");date.Text=DateTime.Now.ToString("M月d日  dddd",CultureInfo.GetCultureInfo("zh-CN"));}
  void ReadApps(){string path=System.IO.Path.Combine(Bridge.Gadget,"apps_"+Bridge.Vm+".json");var loaded=new List<AppItem>();if(File.Exists(path)){var rows=new JavaScriptSerializer().DeserializeObject(File.ReadAllText(path)) as IEnumerable;if(rows!=null)foreach(var row in rows){var value=row as IDictionary<string,object>;if(value==null||!value.ContainsKey("package"))continue;string package=Convert.ToString(value["package"]);if(package=="com.bluestacks.appmart")continue;loaded.Add(new AppItem{Package=package,Name=value.ContainsKey("name")?Convert.ToString(value["name"]):package,Image=value.ContainsKey("img")?Convert.ToString(value["img"]):package+".png"});}}apps=loaded.OrderBy(a=>a.Package=="com.axlebolt.standoff2"?0:1).ThenBy(a=>a.Name).ToList();}
  Button AppButton(string icon,string label,Action action,string image=null){var body=new StackPanel{Orientation=Orientation.Vertical};if(image!=null&&File.Exists(image))body.Children.Add(C.AppImage(image,42));else{var tile=new Border{Width=42,Height=42,CornerRadius=new CornerRadius(11),Background=icon=="folder"?C.Accent:UI.Raised,Child=UI.Icon(icon,25)};body.Children.Add(tile);}var text=UI.Text(label,11);text.TextTrimming=TextTrimming.CharacterEllipsis;text.MaxWidth=90;text.HorizontalAlignment=HorizontalAlignment.Center;text.Margin=new Thickness(0,8,0,0);body.Children.Add(text);return UI.Button(body,label,b=>action(),96,78);}
  void RefreshDock(){if(dock==null)return;dock.Children.Clear();var game=apps.FirstOrDefault(a=>a.Package=="com.axlebolt.standoff2");if(game!=null)dock.Children.Add(AppButton("play","Standoff 2",()=>OpenApp(game.Package),System.IO.Path.Combine(Bridge.Gadget,System.IO.Path.GetFileName(game.Image))));dock.Children.Add(AppButton("play","Google Play",()=>OpenApp("com.android.vending"),System.IO.Path.Combine(Bridge.Gadget,"com.android.vending.png")));dock.Children.Add(AppButton("folder","文件",()=>OpenApp("com.bluestacks.filemanager")));dock.Children.Add(new Border{Width=1,Height=42,Background=C.Faint,Margin=new Thickness(8,0,8,0)});dock.Children.Add(AppButton("install","安装 APK",()=>Defer(()=>R.Call(R.Get(window,"mAppInstaller"),"ChooseAndInstallApk"))));dock.Children.Add(AppButton("apps","应用",()=>{FilterApps(true);appsPopup.PlacementTarget=dock;appsPopup.Placement=PlacementMode.Top;appsPopup.IsOpen=true;}));}
  void FilterApps(bool all=false){if(applications==null)return;applications.Children.Clear();string query=all?"":search.Text.Trim();foreach(var app in apps.Where(a=>a.Name.IndexOf(query,StringComparison.OrdinalIgnoreCase)>=0||a.Package.IndexOf(query,StringComparison.OrdinalIgnoreCase)>=0)){var item=app;applications.Children.Add(AppButton("apps",item.Name,()=>OpenApp(item.Package),System.IO.Path.Combine(Bridge.Gadget,System.IO.Path.GetFileName(item.Image))));}if(applications.Children.Count==0)applications.Children.Add(C.Help("没有匹配的已安装应用"));if(!all){appsPopup.PlacementTarget=search;appsPopup.Placement=PlacementMode.Bottom;appsPopup.IsOpen=query.Length>0;}}
  void OpenApp(string package){if(editor!=null&&!editor.RequestFinish())return;if(inSettings&&!ReturnFromSettings())return;if(appsPopup!=null)appsPopup.IsOpen=false;Guard("启动应用",()=>Bridge.OpenApp(package));}
  public void OpenSettings(string id){SuspendHandShortcut();if(home==null)return;if(fullscreenActive){restoreFullscreenAfterSettings=true;Bridge.Tool("FullScreenHandler");window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new Action(()=>OpenSettings(id)));return;}if(editor!=null&&!editor.RequestFinish())return;if(!inSettings){returnTab=Bridge.SelectedTab;Bridge.Select(Bridge.HomeTab);settings=new SettingsPage(this);home.Content=settings.Root;inSettings=true;}settings.Select(id);RefreshTabs();}
  public bool ReturnFromSettings(){if(!inSettings)return true;if(settings.Dirty&&!settings.ResolvePending())return false;inSettings=false;home.Content=desktop;RefreshTabs();if(returnTab!=null)Bridge.Select(returnTab);RestoreGameInput();if(restoreFullscreenAfterSettings){restoreFullscreenAfterSettings=false;window.Dispatcher.BeginInvoke(DispatcherPriority.ApplicationIdle,new Action(()=>Guard("恢复全屏",()=>Bridge.Tool("FullScreenHandler"))));}return true;}
  public void OpenEditor(){Guard("键位编辑",()=>{if(inSettings){if(!ReturnFromSettings())return;}if(string.IsNullOrWhiteSpace(Bridge.SelectedPackage)||Bridge.SelectedPackage=="com.bluestacks.appmart"){var game=apps.FirstOrDefault(a=>a.Package=="com.axlebolt.standoff2");if(game==null)return;Bridge.OpenApp(game.Package);WaitForEditor(game.Package);return;}if(editor!=null){editor.Activate();return;}editor=new KeymapEditor(this,window,Bridge.SelectedPackage);editor.Closed+=(s,e)=>editor=null;if(fullscreenTools!=null)fullscreenTools.SetActive(false);if(keyHints!=null)keyHints.Sync();try{editor.ShowDialog();}finally{if(fullscreenTools!=null)fullscreenTools.SetActive(fullscreenActive);if(keyHints!=null)keyHints.Sync();if(crosshair!=null)crosshair.Sync();}});}
  void WaitForEditor(string package){if(editorWait!=null)editorWait.Stop();int attempts=0;editorWait=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(150)};editorWait.Tick+=(s,e)=>{if(disposed||++attempts>100){editorWait.Stop();return;}var view=R.Get(window,"mFrontendGrid") as FrameworkElement;if(Bridge.SelectedPackage==package&&view!=null&&view.ActualWidth>0){editorWait.Stop();OpenEditor();}};editorWait.Start();}
  public void FullscreenChanged(bool enabled){fullscreenActive=enabled;Cries.Chrome.WindowEdgeSmoothing.Suspend(window,enabled);foreach(string name in new[]{"mFullscreenTopbarPopupButton","mFullscreenTopbarPopup","mFullscreenSidebarPopup","mTopBarPopup"}){var old=R.Get(window,name) as Popup;if(old!=null)old.IsOpen=false;}if(fullscreenTools==null)fullscreenTools=new FullscreenTools(this);fullscreenTools.SetActive(enabled);}
  public Window Window {get{return window;}}
  internal void SuspendHandShortcut(){if(handHotkey!=null)handHotkey.Suspend();if(crosshairHotkey!=null)crosshairHotkey.Suspend();}
  public void ToggleHand(){if(HintsSuppressed||ViewmodelEditing||Bridge.Vm!="Android_1"||Bridge.SelectedPackage!="com.axlebolt.standoff2"||!NativeSurface.IsForeground())return;var document=new ViewmodelDocument(ViewmodelDocument.Location(Bridge.Root,Bridge.Vm,"com.axlebolt.standoff2"),Bridge.Vm,"com.axlebolt.standoff2");var value=document.Values;value.LeftHand=!value.LeftHand;value.Enabled=true;document.Save(value,null);using(var live=LiveViewmodelClient.Connect())live.Publish(value,3);if(fullscreenTools!=null)fullscreenTools.ShowHand(value);}
  public int Volume {get{var slider=R.Get(Bridge.Sidebar,"mVolumeSlider") as Slider;if(slider==null)throw new InvalidOperationException("音量控制尚未就绪");return (int)Math.Round(slider.Value);}}
  public void SetVolume(int volume){volume=Math.Max(0,Math.Min(100,volume));R.Call(R.Get(window,"Utils"),"SetVolumeInFrontendAsync",volume);var slider=R.Get(Bridge.Sidebar,"mVolumeSlider") as Slider;if(slider!=null)slider.Value=volume;if(volume>0)lastAudible=volume;}
  public UIElement VolumeControls(bool compact){var panel=new StackPanel();var level=new TextBlock{Foreground=UI.Ink,VerticalAlignment=VerticalAlignment.Center};var slider=new Slider{Minimum=0,Maximum=100,Value=Volume,TickFrequency=1,IsSnapToTickEnabled=true,VerticalAlignment=VerticalAlignment.Center,MinWidth=130};UI.DarkSlider(slider);var row=new Grid();row.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(50)});row.ColumnDefinitions.Add(new ColumnDefinition());row.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(52)});row.Children.Add(UI.Text("音量",14));Grid.SetColumn(slider,1);row.Children.Add(slider);Grid.SetColumn(level,2);level.HorizontalAlignment=HorizontalAlignment.Right;row.Children.Add(level);level.Text=Volume+"%";panel.Children.Add(row);var mute=new CheckBox{Content="静音",Foreground=UI.Ink,IsChecked=Volume==0,Margin=new Thickness(0,12,0,0)};C.Switch(mute);bool sync=false;slider.ValueChanged+=(s,e)=>{level.Text=((int)slider.Value)+"%";sync=true;mute.IsChecked=slider.Value==0;sync=false;if(!slider.IsMouseCaptureWithin)Guard("音量",()=>SetVolume((int)slider.Value));};slider.PreviewMouseLeftButtonUp+=(s,e)=>Guard("音量",()=>SetVolume((int)slider.Value));mute.Checked+=(s,e)=>{if(!sync){if(slider.Value>0)lastAudible=(int)slider.Value;slider.Value=0;}};mute.Unchecked+=(s,e)=>{if(!sync&&slider.Value==0)slider.Value=Math.Max(1,lastAudible);};if(!compact)panel.Children.Add(mute);return panel;}
  public void InstallApk(){Defer(()=>R.Call(R.Get(window,"mAppInstaller"),"ChooseAndInstallApk"));}
  void OpenControlCenter(FrameworkElement anchor){if(controlCenter!=null&&controlCenter.IsOpen){controlCenter.IsOpen=false;return;}Guard("控制中心",()=>{var body=new StackPanel{Width=320,Margin=new Thickness(20)};body.Children.Add(UI.Text("控制中心",21));var quick=new System.Windows.Controls.Primitives.UniformGrid{Columns=2,Margin=new Thickness(0,16,0,12)};foreach(var item in new[]{new[]{"全屏","FullScreenHandler"},new[]{"光标锁定","LockCursorHandler"}}){var command=item;var button=C.Button(command[0],()=>{controlCenter.IsOpen=false;Defer(()=>Bridge.Tool(command[1]));},false,150);button.Margin=new Thickness(4);quick.Children.Add(button);}body.Children.Add(quick);body.Children.Add(C.Rule());body.Children.Add(VolumeControls(true));body.Children.Add(C.Rule());body.Children.Add(HintControls(Bridge.SelectedPackage));body.Children.Add(C.Rule());var files=new System.Windows.Controls.Primitives.UniformGrid{Columns=3};Action close=()=>controlCenter.IsOpen=false;files.Children.Add(C.Button("截图",()=>{close();Defer(()=>Bridge.Tool("ScreenshotHandler"));},false,98));files.Children.Add(C.Button("安装 APK",()=>{close();InstallApk();},false,98));files.Children.Add(C.Button("共享文件",()=>{close();Guard("共享文件",()=>Bridge.OpenFolder(Bridge.SharedFolder));},false,98));body.Children.Add(files);controlCenter=new Popup{PlacementTarget=anchor,Placement=PlacementMode.Bottom,HorizontalOffset=anchor.ActualWidth-362,AllowsTransparency=true,StaysOpen=false,Child=new Border{Background=C.Material("#33363B","#24272B"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(16),Child=body}};controlCenter.IsOpen=true;Reveal(body);});}
  public void OfferRestart(){if(Feedback.Ask(window,"需要重启模拟器","资源、图形或显示更改将在重启后生效。\n重启会结束当前游戏会话。",new[]{"稍后","现在重启"},1)==1)Guard("重启",()=>R.Call(window,"MainWindow_RestartEngineConfirmationAcceptedHandler",null,EventArgs.Empty));}
  public void RequestClose(){if(confirmingClose||disposed)return;confirmingClose=true;try{if(editor!=null&&!editor.RequestFinish())return;if(inSettings&&settings.Dirty&&!settings.ResolvePending())return;if(Feedback.Ask(window,"退出 Cries？","退出将结束当前模拟器会话。",new[]{"取消","退出"},1)!=1)return;R.Call(window,"MainWindow_CloseWindowConfirmationAcceptedHandler",null,EventArgs.Empty);}finally{confirmingClose=false;}}
  public void Dispose(){disposed=true;if(crosshairHotkey!=null)crosshairHotkey.Dispose();if(crosshair!=null)crosshair.Dispose();if(handHotkey!=null)handHotkey.Dispose();Bridge.CancelGameKeymapRecovery();if(keyHints!=null)keyHints.Dispose();MetallicLogo.Release(window);if(fullscreenTools!=null)fullscreenTools.Dispose();if(editorWait!=null)editorWait.Stop();if(timer!=null)timer.Stop();if(watcher!=null)watcher.Dispose();window.PreviewKeyDown-=OnKeyDown;window.Activated-=OnActivated;if(onTabsChanged!=null&&tabController!=null){var handlers=R.Get(tabController,"EventOnTabChanged") as EventHandler<EventArgs>;R.Set(tabController,"EventOnTabChanged",handlers-onTabsChanged);}if(controlCenter!=null)controlCenter.IsOpen=false;if(editor!=null)editor.CloseForShutdown();try{RememberGeometry(committed);WritePreferences(committed);}catch(Exception e){Entry.Log("preferences-close",e);}}
 }
}

