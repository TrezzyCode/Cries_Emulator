using System;
using System.Collections;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Data;

namespace Cries.Desktop {
 internal sealed partial class SettingsPage {
  UIElement MemoryControls(object engine){
   var body=new StackPanel();var row=new Grid();row.ColumnDefinitions.Add(new ColumnDefinition());row.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});
   var options=Combo(R.Get(engine,"RamList") as IEnumerable,R.Get(engine,"SelectedRAM"),"内存分配方式");var template=new FrameworkElementFactory(typeof(TextBlock));template.SetBinding(TextBlock.TextProperty,new Binding("."){Converter=new ModelLabel(engine,false)});options.ItemTemplate=new DataTemplate{VisualTree=template};row.Children.Add(options);
   var custom=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(12,0,0,0)};Grid.SetColumn(custom,1);row.Children.Add(custom);var input=C.Input("自定义内存 MB",Raw("ram",Convert.ToString(R.Get(engine,"Ram"))),96);custom.Children.Add(input);var unit=UI.Text("MB",13,UI.Muted);unit.Margin=new Thickness(8,0,0,0);custom.Children.Add(unit);body.Children.Add(row);
   int min=Convert.ToInt32(R.Get(engine,"MinRam")),max=Convert.ToInt32(R.Get(engine,"MaxRam"));var help=C.Help("允许范围 "+min+"–"+max+" MB · 重启后生效");help.Margin=new Thickness(0,8,0,0);body.Children.Add(help);
   Action validate=()=>{raw["ram"]=input.Text;int value;if(int.TryParse(input.Text,out value)&&value>=min&&value<=max){invalid.Remove("ram");backend.SetMemory(value);help.Text="允许范围 "+min+"–"+max+" MB · 重启后生效";help.Foreground=UI.Muted;}else{invalid.Add("ram");help.Text="请输入 "+min+"–"+max+" 之间的整数 MB";help.Foreground=UI.Brush("#FF9B92");}};
   Action refresh=()=>{bool isCustom=Convert.ToInt32(R.Get(options.SelectedItem,"PerformanceSettingType")??0)==3;custom.Visibility=isCustom?Visibility.Visible:Visibility.Collapsed;if(isCustom)validate();else invalid.Remove("ram");};
   options.SelectionChanged+=(s,e)=>{if(options.SelectedItem==null)return;backend.SetMemoryOption(options.SelectedItem);refresh();Changed();};input.TextChanged+=(s,e)=>{if(custom.Visibility!=Visibility.Visible)return;validate();Changed();};refresh();return body;
  }
 }
}
