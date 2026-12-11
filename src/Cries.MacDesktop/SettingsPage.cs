using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Media;

namespace Cries.Desktop {
 internal sealed partial class SettingsPage {
  readonly Shell shell;readonly SettingsBackend backend;
  readonly Dictionary<string,Button> navigation=new Dictionary<string,Button>();
  readonly ContentControl content=new ContentControl();
  readonly TextBlock message=C.Help("");
  readonly Button save;
  readonly Button cancel;
  readonly Button restoreViewmodel;
  readonly RowDefinition footerRow;
  string section=SectionId.Performance;bool building;
  readonly HashSet<string> dirty=new HashSet<string>();
  readonly HashSet<string> invalid=new HashSet<string>();
  readonly Dictionary<string,string> raw=new Dictionary<string,string>();
  public Grid Root {get;private set;}
  public bool Dirty {get{return dirty.Count>0;}}
  public SettingsPage(Shell owner){
   shell=owner;backend=new SettingsBackend(shell.Bridge);
   Root=new Grid{Background=UI.Bg};Root.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(196)});Root.ColumnDefinitions.Add(new ColumnDefinition());
   var side=new DockPanel{Background=C.Material("#25272B","#202225"),LastChildFill=true};Root.Children.Add(side);
   var brand=UI.Logo(72);brand.HorizontalAlignment=HorizontalAlignment.Left;brand.Margin=new Thickness(20,20,20,24);DockPanel.SetDock(brand,Dock.Bottom);side.Children.Add(brand);
   var nav=new StackPanel{Margin=new Thickness(14,22,14,0)};side.Children.Add(nav);
   var search=C.Input("搜索设置","",0);search.ToolTip="搜索设置";search.Margin=new Thickness(0);search.TextChanged+=(s,e)=>{foreach(var pair in navigation)pair.Value.Visibility=(AutomationProperties.GetName(pair.Value).Contains(search.Text)?Visibility.Visible:Visibility.Collapsed);};var searchField=C.Search(search,"搜索设置");searchField.Margin=new Thickness(0,0,0,20);nav.Children.Add(searchField);
   string[,] sections={{"general","常规","settings"},{"performance","性能","performance"},{"display","显示","monitor"},{"input","键位与鼠标","keyboard"},{"viewmodel","枪械视角","viewmodel"},{"localskin","本地换肤","swap"},{"audio","声音","volume"},{"files","文件与存储","folder"},{"about","关于","info"}};
   for(int i=0;i<sections.GetLength(0);i++){string id=sections[i,0],label=sections[i,1],icon=sections[i,2];var row=new StackPanel{Orientation=Orientation.Horizontal};row.Children.Add(UI.Icon(icon,18));var text=UI.Text(label,14);text.Margin=new Thickness(12,0,0,0);row.Children.Add(text);var b=UI.Button(row,label,x=>Select(id),168,40);b.Margin=new Thickness(0,3,0,3);b.HorizontalContentAlignment=HorizontalAlignment.Left;navigation[id]=b;nav.Children.Add(b);}
   var right=new Grid{Margin=new Thickness(36,26,28,0)};Grid.SetColumn(right,1);Root.Children.Add(right);right.RowDefinitions.Add(new RowDefinition());footerRow=new RowDefinition{Height=new GridLength(76)};right.RowDefinitions.Add(footerRow);right.Children.Add(C.Scroll(content));
   var footer=new Grid{Margin=new Thickness(0,12,0,12)};Grid.SetRow(footer,1);footer.ColumnDefinitions.Add(new ColumnDefinition());footer.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});footer.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});right.Children.Add(footer);message.TextWrapping=TextWrapping.Wrap;message.Margin=new Thickness(0,0,18,0);var footerStatus=new StackPanel{VerticalAlignment=VerticalAlignment.Center};footerStatus.Children.Add(message);restoreViewmodel=C.Button("恢复原始",RestoreViewmodel,false,100);restoreViewmodel.HorizontalAlignment=HorizontalAlignment.Left;restoreViewmodel.Margin=new Thickness(0,6,0,0);restoreViewmodel.Visibility=Visibility.Collapsed;footerStatus.Children.Add(restoreViewmodel);footer.Children.Add(footerStatus);
   cancel=C.Button("取消",Cancel,false,90);Grid.SetColumn(cancel,1);footer.Children.Add(cancel);save=C.Button("保存更改",Save,true,112);save.Margin=new Thickness(10,0,0,0);Grid.SetColumn(save,2);footer.Children.Add(save);
   Select(SectionId.Performance);
  }
  void Changed(){if(building)return;dirty.Add(section);save.IsEnabled=invalid.Count==0;message.Text=invalid.Count>0?"请先修正输入的数值":"有未保存的更改";}
  public void ShowHint(string text){message.Text=text;}
  string Raw(string field,string fallback){string value;return raw.TryGetValue(field,out value)?value:fallback;}
  public void Select(string id){
   if(id==SectionId.Input){shell.OpenEditor();return;}
   if(!navigation.ContainsKey(id))return;
   section=id;building=true;try{foreach(var n in navigation)n.Value.Background=n.Key==id?C.Accent:Brushes.Transparent;switch(id){case SectionId.General:content.Content=General();break;case SectionId.Performance:content.Content=Performance();break;case SectionId.Display:content.Content=Display();break;case SectionId.Viewmodel:content.Content=Viewmodel();break;case "localskin":content.Content=LocalSkin();break;case SectionId.Audio:content.Content=Audio();break;case SectionId.Files:content.Content=Files();break;default:content.Content=About();break;}save.IsEnabled=Dirty&&invalid.Count==0;bool actions=Dirty||id==SectionId.General||id==SectionId.Performance||id==SectionId.Display||id==SectionId.Viewmodel;save.Visibility=cancel.Visibility=actions?Visibility.Visible:Visibility.Collapsed;message.Text=Dirty?(invalid.Count>0?"请先修正输入的数值":"有未保存的更改"):id==SectionId.Performance?"资源与图形更改将在重启后生效":id==SectionId.Display?"分辨率与 DPI 更改将在重启后生效":"";UpdateViewmodelFooter();shell.Reveal(content);}catch(Exception e){Entry.Log("settings-page",e);content.Content=C.Help("无法读取当前设置，请返回后重试");message.Text="读取未完成";save.IsEnabled=false;}finally{building=false;}
  }
  StackPanel Head(string title,string description){var p=new StackPanel();var heading=UI.Text(title,30);heading.FontWeight=FontWeights.SemiBold;p.Children.Add(heading);var help=C.Help(description);help.FontSize=14;help.Margin=new Thickness(0,8,0,24);p.Children.Add(help);return p;}
  ComboBox Combo(IEnumerable values,object selected,string label){var box=new ComboBox{ItemsSource=values,SelectedItem=selected,MinHeight=36,MinWidth=100};UI.DarkCombo(box);AutomationProperties.SetName(box,label);return box;}
  UIElement Performance(){
   var e=backend.Engine;var page=Head("性能","分配模拟器资源与帧率上限");
   var resources=new StackPanel();var cpu=Combo(R.Get(e,"CpuCoresList") as IEnumerable,R.Get(e,"CpuCores"),"CPU 核心数");cpu.ItemTemplate=new DataTemplate{VisualTree=new FrameworkElementFactory(typeof(TextBlock))};cpu.DisplayMemberPath="";var cpuFactory=new FrameworkElementFactory(typeof(TextBlock));cpuFactory.SetBinding(TextBlock.TextProperty,new Binding("."){StringFormat="{0} 核"});cpu.ItemTemplate=new DataTemplate{VisualTree=cpuFactory};cpu.SelectionChanged+=(s,args)=>{if(cpu.SelectedItem!=null){backend.SetCpu(Convert.ToInt32(cpu.SelectedItem));Changed();}};
   resources.Children.Add(C.Row("CPU",cpu));resources.Children.Add(C.Rule());resources.Children.Add(C.Row("内存",MemoryControls(e)));page.Children.Add(C.Group("资源分配",resources));
   var rates=new StackPanel();var high=new CheckBox{Content="高帧率模式",IsChecked=Convert.ToBoolean(R.Get(e,"EnableHighFrameRates")),Foreground=UI.Ink,FontSize=14};C.Switch(high);AutomationProperties.SetName(high,"高帧率模式");rates.Children.Add(high);var subtitle=C.Help("普通最高 60 FPS · 高帧最高 1000 FPS");subtitle.Margin=new Thickness(0,2,0,12);rates.Children.Add(subtitle);
   var row=new Grid();row.ColumnDefinitions.Add(new ColumnDefinition());row.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(100)});var slider=new Slider{Minimum=1,Maximum=high.IsChecked==true?1000:60,IsSnapToTickEnabled=true,TickFrequency=1,Value=Convert.ToInt32(R.Get(e,"FrameRate")),VerticalAlignment=VerticalAlignment.Center,Margin=new Thickness(0,0,18,0)};UI.DarkSlider(slider);AutomationProperties.SetName(slider,"帧率上限");row.Children.Add(slider);var numeric=C.Input("帧率上限数值",Raw("fps",((int)slider.Value).ToString()),100);Grid.SetColumn(numeric,1);row.Children.Add(numeric);rates.Children.Add(row);
   bool changing=false;slider.ValueChanged+=(s,args)=>{if(changing)return;changing=true;numeric.Text=((int)slider.Value).ToString();raw["fps"]=numeric.Text;invalid.Remove("fps");R.Set(e,"FrameRate",(int)slider.Value);changing=false;Changed();};numeric.TextChanged+=(s,args)=>{if(changing)return;raw["fps"]=numeric.Text;int value;if(int.TryParse(numeric.Text,out value)&&value>=1&&value<=slider.Maximum){invalid.Remove("fps");changing=true;slider.Value=value;R.Set(e,"FrameRate",value);changing=false;Changed();}else{invalid.Add("fps");Changed();}};
   high.Checked+=(s,args)=>{R.Set(e,"EnableHighFrameRates",true);slider.Maximum=1000;Changed();};high.Unchecked+=(s,args)=>{R.Set(e,"EnableHighFrameRates",false);slider.Maximum=60;slider.Value=Math.Min(slider.Value,60);numeric.Text=((int)slider.Value).ToString();Changed();};var hint=C.Help("关闭高帧率后，超过 60 的设置将回到 60");hint.Margin=new Thickness(0,10,0,0);rates.Children.Add(hint);page.Children.Add(C.Group("帧率",rates));
   var current=R.Get(e,"GraphicsMode");var graphics=Combo(Enum.GetValues(current.GetType()),current,"图形模式");graphics.SelectionChanged+=(s,args)=>{if(graphics.SelectedItem!=null){R.Set(e,"GraphicsMode",graphics.SelectedItem);Changed();}};page.Children.Add(C.Group("图形",C.Row("图形模式",graphics,"更改后需重启模拟器")));return page;
  }
  UIElement Display(){
   var model=backend.DisplayModel;var resolution=R.Get(model,"ResolutionType");var d=backend.Display;var page=Head("显示","调整游戏画面的尺寸与清晰度");
   page.Children.Add(C.Group("分辨率",ResolutionControls(model,resolution,d)));
   var dpiPanel=new WrapPanel();foreach(var value in new[]{"160","240","320"}){string dpi=value;var radio=new RadioButton{Content=value+" DPI",GroupName="cries-dpi",IsChecked=Convert.ToString(R.Get(model,"Dpi"))==value,Foreground=UI.Ink,FontSize=14,Margin=new Thickness(0,8,28,8)};C.Radio(radio);radio.Checked+=(s,args)=>{R.Set(model,"Dpi",dpi);Changed();};dpiPanel.Children.Add(radio);}var dpiGroup=new StackPanel();dpiGroup.Children.Add(dpiPanel);dpiGroup.Children.Add(C.Help("影响界面与按键提示的显示大小"));page.Children.Add(C.Group("DPI",dpiGroup));
   var windows=new StackPanel();var fullscreen=new CheckBox{Content="启动时全屏",Foreground=UI.Ink,IsChecked=shell.Preferences.StartFullscreen};C.Switch(fullscreen);fullscreen.Checked+=(s,args)=>{shell.Preferences.StartFullscreen=true;Changed();};fullscreen.Unchecked+=(s,args)=>{shell.Preferences.StartFullscreen=false;Changed();};windows.Children.Add(fullscreen);windows.Children.Add(C.Rule());var remember=new CheckBox{Content="记住窗口位置与大小",Foreground=UI.Ink,IsChecked=shell.Preferences.RememberWindow};C.Switch(remember);remember.Checked+=(s,args)=>{shell.Preferences.RememberWindow=true;Changed();};remember.Unchecked+=(s,args)=>{shell.Preferences.RememberWindow=false;Changed();};windows.Children.Add(remember);page.Children.Add(C.Group("窗口",windows));
   return page;
  }
  public void Cancel(){backend.Discard();DiscardViewmodel();shell.ReloadPreferences();dirty.Clear();invalid.Clear();raw.Clear();Select(section);}
  public void Save(){bool back=section==SectionId.Viewmodel;if(TrySave(true)&&back)shell.ReturnFromSettings();}
  bool TrySave(bool offerRestart){if(!Dirty)return true;if(invalid.Count>0){message.Text="请先修正输入的数值";return false;}save.IsEnabled=false;try{bool restart=backend.Apply(dirty.Contains(SectionId.Performance),dirty.Contains(SectionId.Display),CommitPreferences);dirty.Clear();raw.Clear();Select(section);message.Text=section==SectionId.Viewmodel?"参数已保存，尚未应用到游戏":restart?"已保存，重启后生效":"已保存";if(restart&&offerRestart)shell.OfferRestart();return true;}catch(Exception e){Entry.Log("settings-save",e);message.Text="保存未完成，草稿已保留。请重试。";save.IsEnabled=true;return false;}}
  public bool ResolvePending(){if(!Dirty)return true;int answer=Feedback.Ask(shell.Window,"保留更改？","还有未保存的设置。",new[]{"继续编辑","放弃更改","保存更改"},2);if(answer==1){Cancel();return true;}return answer==2&&TrySave(false);}
 }
}

