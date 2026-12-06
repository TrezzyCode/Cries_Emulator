using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;
using Microsoft.Win32;

namespace Cries.Desktop {
 internal sealed partial class KeymapEditor:Window {
  readonly Shell shell;readonly Window main;readonly string package;
  readonly FrameworkElement viewport;readonly Thickness originalMargin;
  readonly Canvas canvas=new Canvas{Background=Brushes.Transparent,ClipToBounds=true};
  readonly StackPanel properties=new StackPanel();readonly StackPanel controlList=new StackPanel();
  readonly TextBlock status=C.Help("拖动游戏画面中的控件以调整位置");
  readonly Dictionary<int,Border> chips=new Dictionary<int,Border>();
  readonly HashSet<string> invalidInputs=new HashSet<string>();KeymapDocument document;int selected;bool populate,closing,captureKey;Rect fit;
  TextBox xInput,yInput,keyInput;
  NativeInputLease inputLease;
  const double Inspector=300,Toolbar=52;
  public KeymapEditor(Shell owner,Window parent,string app){
   shell=owner;main=parent;package=app;document=new KeymapDocument(shell.Bridge.KeymapPath(package));
   viewport=R.Get(main,"mFrontendGrid") as FrameworkElement;if(viewport==null||viewport.ActualWidth<1)throw new InvalidOperationException("游戏画面尚未就绪");originalMargin=viewport.Margin;
   Title="Cries 键位编辑";Owner=main;WindowStyle=WindowStyle.None;ResizeMode=ResizeMode.NoResize;AllowsTransparency=true;Background=Brushes.Transparent;ShowInTaskbar=false;FontFamily=new FontFamily("Segoe UI, Microsoft YaHei UI");Foreground=UI.Ink;
   var root=new Grid();root.RowDefinitions.Add(new RowDefinition{Height=new GridLength(Toolbar)});root.RowDefinitions.Add(new RowDefinition());root.ColumnDefinitions.Add(new ColumnDefinition());root.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(Inspector)});
   var toolbar=new Grid{Background=C.Material("#2B2D31","#22252A")};toolbar.ColumnDefinitions.Add(new ColumnDefinition());toolbar.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});Grid.SetColumnSpan(toolbar,2);root.Children.Add(toolbar);var title=UI.Text("键位编辑",17);title.FontWeight=FontWeights.SemiBold;title.Margin=new Thickness(22,0,0,0);toolbar.Children.Add(title);var actions=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(0,7,14,7)};Grid.SetColumn(actions,1);toolbar.Children.Add(actions);actions.Children.Add(C.Button("取消",()=>{closing=true;Close();},false,82));var save=C.Button("保存",Save,true,82);save.Margin=new Thickness(10,0,0,0);actions.Children.Add(save);
   Grid.SetRow(canvas,1);root.Children.Add(canvas);canvas.SizeChanged+=(s,e)=>DrawChips();
   var inspector=new Grid{Background=C.Material("#25272B","#1B1D20"),Margin=new Thickness(0)};inspector.RowDefinitions.Add(new RowDefinition());inspector.RowDefinitions.Add(new RowDefinition{Height=new GridLength(128)});Grid.SetColumn(inspector,1);Grid.SetRow(inspector,1);root.Children.Add(inspector);
   var body=new StackPanel{Margin=new Thickness(18,20,18,12)};body.Children.Add(UI.Text("属性",19));body.Children.Add(C.Rule());body.Children.Add(properties);body.Children.Add(C.Rule());body.Children.Add(shell.HintControls(package));body.Children.Add(C.Rule());body.Children.Add(UI.Text("现有控件",17));body.Children.Add(new ScrollViewer{Content=controlList,MaxHeight=220,VerticalScrollBarVisibility=ScrollBarVisibility.Auto});inspector.Children.Add(C.Scroll(body));
   var footer=new StackPanel{Margin=new Thickness(18,8,18,12)};Grid.SetRow(footer,1);inspector.Children.Add(footer);footer.Children.Add(status);var files=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(0,14,0,0)};files.Children.Add(C.Button("导入配置",Import,false,124));var export=C.Button("导出配置",Export,false,124);export.Margin=new Thickness(8,0,0,0);files.Children.Add(export);footer.Children.Add(files);Content=root;
   Loaded+=(s,e)=>{try{inputLease=new NativeInputLease(shell.Bridge);shell.Bridge.InvokeStatic("BlueStacks.BlueStacksUI.KMManager","CloseWindows");viewport.Margin=new Thickness(originalMargin.Left,originalMargin.Top+Toolbar,originalMargin.Right+Inspector,originalMargin.Bottom);main.UpdateLayout();UpdateBounds();Select(0);}catch(Exception error){Entry.Log("keymap-initialize",error);closing=true;Close();shell.Notify("键位编辑暂时无法启动，请重试");}};
   Activated+=(s,e)=>{if(inputLease!=null)shell.Guard("编辑器焦点",inputLease.Deactivate);};
   GotKeyboardFocus+=(s,e)=>{if(inputLease!=null)shell.Guard("编辑器输入",inputLease.Deactivate);};
   main.LocationChanged+=MainMoved;main.SizeChanged+=MainSized;viewport.SizeChanged+=ViewportSized;
   PreviewKeyDown+=EditorKeyDown;
   Closing+=(s,e)=>{if(document.Dirty&&!closing)e.Cancel=!ResolvePending();};
   Closed+=(s,e)=>{main.LocationChanged-=MainMoved;main.SizeChanged-=MainSized;viewport.SizeChanged-=ViewportSized;viewport.Margin=originalMargin;main.UpdateLayout();shell.Guard("恢复游戏画面",()=>{if(inputLease!=null)inputLease.Dispose();R.Call(R.Get(main,"mFrontendHandler"),"ResizeWindow");});};
  }
  void MainMoved(object s,EventArgs e){UpdateBounds();}
  bool ResolvePending(){int answer=Feedback.Ask(this,"保留更改？","还有未保存的键位设置。",new[]{"继续编辑","放弃更改","保存更改"},2);if(answer==1){closing=true;return true;}if(answer==2)return SaveCore(false);return false;}
  public bool RequestFinish(){if(document.Dirty&&!ResolvePending())return false;closing=true;Close();return true;}
  public void CloseForShutdown(){closing=true;Close();}
  void MainSized(object s,SizeChangedEventArgs e){Dispatcher.BeginInvoke(new Action(UpdateBounds));}
  void ViewportSized(object s,SizeChangedEventArgs e){Dispatcher.BeginInvoke(new Action(UpdateBounds));}
  void UpdateBounds(){if(!IsLoaded||!viewport.IsLoaded)return;var source=PresentationSource.FromVisual(main);if(source==null)return;var point=viewport.PointToScreen(new Point(0,0));var dip=source.CompositionTarget.TransformFromDevice.Transform(point);Left=dip.X;Top=dip.Y-Toolbar;Width=Math.Max(560,viewport.ActualWidth+Inspector);Height=Math.Max(400,viewport.ActualHeight+Toolbar);shell.Guard("调整游戏画面",()=>R.Call(R.Get(main,"mFrontendHandler"),"ResizeWindow"));DrawChips();}
  void DrawChips(){
   if(canvas.ActualWidth<1||canvas.ActualHeight<1)return;canvas.Children.Clear();chips.Clear();var registry=R.Get(main,"EngineInstanceRegistry");double w=Convert.ToDouble(R.Get(registry,"GuestWidth")),h=Convert.ToDouble(R.Get(registry,"GuestHeight"));if(w<1||h<1)return;double scale=Math.Min(canvas.ActualWidth/w,canvas.ActualHeight/h);fit=new Rect((canvas.ActualWidth-w*scale)/2,(canvas.ActualHeight-h*scale)/2,w*scale,h*scale);
   for(int index=0;index<document.Controls.Count;index++){var control=document.Controls[index];if(!control.ContainsKey("X")||!control.ContainsKey("Y"))continue;int id=index;var label=UI.Text(KeymapDocument.Caption(control),12);label.HorizontalAlignment=HorizontalAlignment.Center;var chip=new Border{Child=label,MinWidth=38,Height=36,Padding=new Thickness(8,0,8,0),CornerRadius=new CornerRadius(9),Background=UI.Brush("#DD30343A"),BorderThickness=new Thickness(id==selected?2:1),BorderBrush=id==selected?C.Accent:UI.Muted,Cursor=Cursors.SizeAll};AutomationProperties.SetName(chip,"键位 "+KeymapDocument.Caption(control));canvas.Children.Add(chip);chips[id]=chip;Position(id);
    Point? grab=null;chip.MouseLeftButtonDown+=(s,e)=>{Select(id);grab=e.GetPosition(canvas);chip.CaptureMouse();e.Handled=true;};chip.MouseMove+=(s,e)=>{if(!grab.HasValue||e.LeftButton!=MouseButtonState.Pressed)return;var point=e.GetPosition(canvas);double dx=(point.X-grab.Value.X)/fit.Width*100,dy=(point.Y-grab.Value.Y)/fit.Height*100;document.Set(id,"X",Math.Round(Math.Max(0,Math.Min(100,KeymapDocument.Number(control,"X")+dx)),2));document.Set(id,"Y",Math.Round(Math.Max(0,Math.Min(100,KeymapDocument.Number(control,"Y")+dy)),2));grab=point;Position(id);UpdatePositionInputs();status.Text="有未保存的键位更改";e.Handled=true;};chip.MouseLeftButtonUp+=(s,e)=>{grab=null;chip.ReleaseMouseCapture();e.Handled=true;};chip.LostMouseCapture+=(s,e)=>grab=null;
   }
  }
  void Position(int id){Border chip;if(!chips.TryGetValue(id,out chip))return;var c=document.Controls[id];chip.Measure(new Size(double.PositiveInfinity,36));Canvas.SetLeft(chip,Math.Max(fit.Left,Math.Min(fit.Right-chip.DesiredSize.Width,fit.Left+fit.Width*KeymapDocument.Number(c,"X")/100-chip.DesiredSize.Width/2)));Canvas.SetTop(chip,Math.Max(fit.Top,Math.Min(fit.Bottom-36,fit.Top+fit.Height*KeymapDocument.Number(c,"Y")/100-18)));}
  void UpdatePositionInputs(){if(xInput==null||yInput==null)return;populate=true;xInput.Text=KeymapDocument.Number(document.Controls[selected],"X").ToString("0.##",CultureInfo.InvariantCulture);yInput.Text=KeymapDocument.Number(document.Controls[selected],"Y").ToString("0.##",CultureInfo.InvariantCulture);populate=false;}
  void Select(int id){
   if(document.Controls.Count==0)return;selected=Math.Max(0,Math.Min(id,document.Controls.Count-1));populate=true;properties.Children.Clear();var c=document.Controls[selected];var title=UI.Text(KeymapDocument.Label(c),17);title.Margin=new Thickness(0,0,0,14);properties.Children.Add(title);
   if(c.ContainsKey("Key")){keyInput=C.Input("按键",KeymapDocument.Text(c,"Key"),0);properties.Children.Add(C.Row("按键",keyInput));keyInput.TextChanged+=(s,e)=>{if(!populate){string field=selected+":Key";if(keyInput.Text.Trim().Length==0){invalidInputs.Add(field);status.Text="按键不能为空";return;}invalidInputs.Remove(field);document.Set(selected,"Key",keyInput.Text.Trim());UpdateCaption();}};var bind=C.Button("重新绑定",()=>{captureKey=true;status.Text="按下要绑定的按键，Esc 取消";Focus();},false,132);bind.HorizontalAlignment=HorizontalAlignment.Left;bind.Margin=new Thickness(0,8,0,8);properties.Children.Add(bind);}else keyInput=null;
   if(c.ContainsKey("X")&&c.ContainsKey("Y")){var coordinates=new Grid{Margin=new Thickness(0,8,0,8)};coordinates.ColumnDefinitions.Add(new ColumnDefinition());coordinates.ColumnDefinitions.Add(new ColumnDefinition());xInput=C.Input("X 百分比",KeymapDocument.Number(c,"X").ToString("0.##",CultureInfo.InvariantCulture),112);yInput=C.Input("Y 百分比",KeymapDocument.Number(c,"Y").ToString("0.##",CultureInfo.InvariantCulture),112);coordinates.Children.Add(xInput);Grid.SetColumn(yInput,1);coordinates.Children.Add(yInput);properties.Children.Add(C.Help("位置 X / Y (%)"));properties.Children.Add(coordinates);xInput.TextChanged+=(s,e)=>SetCoordinate("X",xInput);yInput.TextChanged+=(s,e)=>SetCoordinate("Y",yInput);}else{xInput=null;yInput=null;}
   foreach(var field in new[]{new[]{"KeyUp","向前"},new[]{"KeyLeft","向左"},new[]{"KeyDown","向后"},new[]{"KeyRight","向右"},new[]{"KeyStartStop","射击模式按键"},new[]{"SensitivityX","水平灵敏度"},new[]{"SensitivityY","垂直灵敏度"},new[]{"XRadius","移动范围"}}){if(!c.ContainsKey(field[0]))continue;string name=field[0];object original=c[name];var input=C.Input(field[1],Convert.ToString(original,CultureInfo.InvariantCulture),0);properties.Children.Add(C.Row(field[1],input));input.TextChanged+=(s,e)=>{if(populate)return;if(original is string)document.Set(selected,name,input.Text);else{double number;if(!double.TryParse(input.Text,NumberStyles.Float,CultureInfo.InvariantCulture,out number)||double.IsNaN(number)||double.IsInfinity(number))return;document.Set(selected,name,number);}UpdateCaption();};}
   AddPanInputControls(c);populate=false;foreach(var pair in chips){pair.Value.BorderBrush=pair.Key==selected?C.Accent:UI.Muted;pair.Value.BorderThickness=new Thickness(pair.Key==selected?2:1);}RefreshList();
  }
  void RefreshList(){controlList.Children.Clear();for(int i=0;i<document.Controls.Count;i++){int id=i;var c=document.Controls[id];var row=new Grid();row.ColumnDefinitions.Add(new ColumnDefinition());row.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});row.Children.Add(UI.Text(KeymapDocument.Label(c),13));var key=UI.Text(KeymapDocument.Caption(c),12,UI.Muted);key.MaxWidth=96;key.TextTrimming=TextTrimming.CharacterEllipsis;Grid.SetColumn(key,1);row.Children.Add(key);var b=UI.Button(row,KeymapDocument.Caption(c),x=>Select(id),250,38);b.Background=id==selected?UI.Raised:Brushes.Transparent;controlList.Children.Add(b);}}
  void SetCoordinate(string field,TextBox input){if(populate)return;double value;if(!double.TryParse(input.Text,NumberStyles.Float,CultureInfo.InvariantCulture,out value)||double.IsNaN(value)||double.IsInfinity(value)||value<0||value>100){invalidInputs.Add(selected+":"+field);status.Text="位置需要填写 0 到 100 之间的数字";return;}invalidInputs.Remove(selected+":"+field);document.Set(selected,field,Math.Round(value,2));Position(selected);status.Text="有未保存的键位更改";}
  void UpdateCaption(){Border chip;if(chips.TryGetValue(selected,out chip))((TextBlock)chip.Child).Text=KeymapDocument.Caption(document.Controls[selected]);status.Text="有未保存的键位更改";RefreshList();}
  void EditorKeyDown(object sender,KeyEventArgs e){if(captureKey){if(e.Key==Key.Escape){captureKey=false;status.Text="已取消重新绑定";e.Handled=true;return;}string value=e.Key==Key.System?e.SystemKey.ToString():e.Key.ToString();if(value=="LeftCtrl"||value=="RightCtrl")value="Ctrl";if(value=="LeftShift"||value=="RightShift")value="Shift";if(value=="LeftAlt"||value=="RightAlt")value="Alt";document.Set(selected,"Key",value);captureKey=false;if(keyInput!=null)keyInput.Text=value;UpdateCaption();e.Handled=true;}else if(e.Key==Key.Escape&&!document.Dirty){closing=true;Close();e.Handled=true;}}
  void Save(){SaveCore(true);}
  bool SaveCore(bool close){if(invalidInputs.Count>0){status.Text="请先修正键位属性中的输入";return false;}try{bool changed=document.Save(System.IO.Path.Combine(shell.Bridge.Root,"backups","keymaps-v3"));if(changed){try{shell.Bridge.ReloadKeymap(package);}catch{document.RestoreOriginal();shell.Bridge.ReloadKeymap(package);throw;}}closing=true;if(close)Close();return true;}catch(Exception e){Entry.Log("keymap-save",e);status.Text="保存未完成，编辑内容已保留。请重试。";return false;}}
  void Export(){var picker=new SaveFileDialog{Title="导出键位配置",Filter="键位配置 (*.cfg)|*.cfg",FileName=package+".cfg"};if(picker.ShowDialog(this)==true){document.Export(picker.FileName);status.Text="已导出配置";}}
  void Import(){var picker=new OpenFileDialog{Title="导入键位配置",Filter="键位配置 (*.cfg)|*.cfg"};if(picker.ShowDialog(this)==true){try{document=KeymapDocument.Import(shell.Bridge.KeymapPath(package),picker.FileName);invalidInputs.Clear();DrawChips();Select(0);status.Text="配置已读入，保存后应用";}catch(Exception e){Entry.Log("keymap-import",e);status.Text="无法导入该配置，请检查格式";}}}
 }
}

