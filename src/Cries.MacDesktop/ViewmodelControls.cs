using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;

namespace Cries.Desktop {
 internal sealed class ViewmodelControls:StackPanel {
  ViewmodelValues value;
  readonly HashSet<string> invalid=new HashSet<string>();
  bool building;
  StackPanel parameters;
  CheckBox enabled,original;
  Slider fovSlider;
  TextBox fovInput;
  Button fovPencil;
  string fovText;
  public event EventHandler Edited;
  public ViewmodelValues Values {get{return value.Copy();}}
  public bool Valid {get{return invalid.Count==0;}}
  public ViewmodelControls(ViewmodelValues initial){value=initial.Copy();Build();}
  void Notify(){if(!building&&Edited!=null)Edited(this,EventArgs.Empty);}
  static string Number(double n){return n.ToString("0.###",CultureInfo.CurrentCulture);}
  static bool Parse(string text,out double n){return double.TryParse(text,NumberStyles.Float,CultureInfo.CurrentCulture,out n)&&ViewmodelValues.Finite(n);}
  void Validity(string name,bool okay,TextBox input){if(okay)invalid.Remove(name);else invalid.Add(name);input.BorderBrush=okay?C.Faint:UI.Brush("#D87979");}
  static void SliderStyle(Slider slider){
   slider.Template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='Slider'><Grid Height='24'><Track Name='PART_Track' Minimum='{TemplateBinding Minimum}' Maximum='{TemplateBinding Maximum}' Value='{TemplateBinding Value}'><Track.DecreaseRepeatButton><RepeatButton Command='Slider.DecreaseLarge' Focusable='False'><RepeatButton.Template><ControlTemplate><Border Background='#4382CE' Height='3' CornerRadius='1'/></ControlTemplate></RepeatButton.Template></RepeatButton></Track.DecreaseRepeatButton><Track.Thumb><Thumb Width='15' Height='15'><Thumb.Template><ControlTemplate><Ellipse Fill='#F1F2F4'/></ControlTemplate></Thumb.Template></Thumb></Track.Thumb><Track.IncreaseRepeatButton><RepeatButton Command='Slider.IncreaseLarge' Focusable='False'><RepeatButton.Template><ControlTemplate><Border Background='#666B73' Height='3' CornerRadius='1'/></ControlTemplate></RepeatButton.Template></RepeatButton></Track.IncreaseRepeatButton></Track></Grid><ControlTemplate.Triggers><Trigger Property='IsEnabled' Value='False'><Setter Property='Opacity' Value='.35'/></Trigger></ControlTemplate.Triggers></ControlTemplate>");
  }
  UIElement Row(string title,string hint,Slider slider,TextBox input,Button pencil){
   var grid=new Grid{Margin=new Thickness(12,8,12,8),MinHeight=40};grid.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(120)});grid.ColumnDefinitions.Add(new ColumnDefinition());grid.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(28)});grid.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(76)});
   var label=new StackPanel{VerticalAlignment=VerticalAlignment.Center};label.Children.Add(UI.Text(title,14));label.Children.Add(C.Help(hint));grid.Children.Add(label);
   slider.Margin=new Thickness(8,0,14,0);slider.VerticalAlignment=VerticalAlignment.Center;SliderStyle(slider);Grid.SetColumn(slider,1);grid.Children.Add(slider);
   if(pencil!=null){Grid.SetColumn(pencil,2);grid.Children.Add(pencil);}Grid.SetColumn(input,3);input.TextAlignment=TextAlignment.Center;input.VerticalAlignment=VerticalAlignment.Center;grid.Children.Add(input);
   return new Border{Background=C.Material("#272A2E","#202328"),CornerRadius=new CornerRadius(8),BorderBrush=C.Faint,BorderThickness=new Thickness(1),Child=grid,Margin=new Thickness(0,0,0,8)};
  }
  static Button Pencil(TextBox input,string name){var b=UI.Button(UI.Icon("pencil",14),"编辑"+name,x=>{input.Focus();input.SelectAll();},24,32);return b;}
  UIElement OffsetRow(bool horizontal){
   string axis=horizontal?"X":"Y",name=axis+" 偏移量";double initial=(horizontal?value.OffsetX:value.OffsetY)*100;
   var slider=new Slider{Minimum=-100,Maximum=100,Value=initial,TickFrequency=.1,IsSnapToTickEnabled=true,SmallChange=.1,LargeChange=1};AutomationProperties.SetName(slider,name+"滑块");
   var input=C.Input(name+"数值",Number(initial),76);AutomationProperties.SetHelpText(input,horizontal?"相对偏移 -100 至 100；正值向右":"相对偏移 -100 至 100；正值向上");
   bool sync=false;
   input.TextChanged+=(s,e)=>{if(sync)return;double n;bool okay=Parse(input.Text,out n)&&n>=-100&&n<=100;Validity(axis,okay,input);if(okay){if(horizontal)value.OffsetX=n/100;else value.OffsetY=n/100;sync=true;slider.Value=n;sync=false;}Notify();};
   slider.ValueChanged+=(s,e)=>{if(sync)return;sync=true;input.Text=Number(slider.Value);Validity(axis,true,input);if(horizontal)value.OffsetX=slider.Value/100;else value.OffsetY=slider.Value/100;sync=false;Notify();};
   return Row(name,horizontal?"左右":"上下",slider,input,Pencil(input,name));
  }
  UIElement ZRow(){
   var slider=new Slider{Minimum=-10,Maximum=10,Value=value.OffsetZ*10,TickFrequency=.1,IsSnapToTickEnabled=true,SmallChange=.1,LargeChange=1};AutomationProperties.SetName(slider,"Z 偏移量滑块");
   var input=C.Input("Z 偏移量数值",Number(value.OffsetZ*10),76);AutomationProperties.SetHelpText(input,"相对前后距离 -10 至 10；负值远离，正值靠近");bool sync=false;
   input.TextChanged+=(s,e)=>{if(sync)return;double n;bool okay=Parse(input.Text,out n)&&n>=-10&&n<=10;Validity("Z",okay,input);if(okay){value.OffsetZ=n/10;sync=true;slider.Value=n;sync=false;}Notify();};
   slider.ValueChanged+=(s,e)=>{if(sync)return;sync=true;input.Text=Number(slider.Value);Validity("Z",true,input);value.OffsetZ=slider.Value/10;sync=false;Notify();};
   return Row("Z 偏移量","前后 · 相对量",slider,input,Pencil(input,"Z 偏移量"));
  }
  void SyncFov(){
   bool sync=building;building=true;fovSlider.IsEnabled=fovInput.IsEnabled=fovPencil.IsEnabled=!value.OriginalProjection;
   fovInput.Text=value.OriginalProjection?"原始":fovText;
   double n;bool okay=value.OriginalProjection||(Parse(fovText,out n)&&n>=35&&n<=120);Validity("FOV",okay,fovInput);building=sync;
  }
  UIElement FovRow(){
   fovSlider=new Slider{Minimum=35,Maximum=120,Value=value.VerticalDegrees??40,TickFrequency=.1,IsSnapToTickEnabled=true,SmallChange=.1,LargeChange=1};AutomationProperties.SetName(fovSlider,"枪械 FOV 滑块");
   fovInput=C.Input("枪械 FOV 数值",value.OriginalProjection?"原始":fovText,76);AutomationProperties.SetHelpText(fovInput,"垂直投影角度 35 至 120 度；数值越大，枪械显示越小");fovPencil=Pencil(fovInput,"枪械 FOV");
   bool sync=false;
   fovInput.TextChanged+=(s,e)=>{if(sync||building||value.OriginalProjection)return;fovText=fovInput.Text;double n;bool okay=Parse(fovText,out n)&&n>=35&&n<=120;Validity("FOV",okay,fovInput);if(okay){value.VerticalDegrees=n;sync=true;fovSlider.Value=n;sync=false;}Notify();};
   fovSlider.ValueChanged+=(s,e)=>{if(sync||building||value.OriginalProjection)return;sync=true;value.VerticalDegrees=fovSlider.Value;fovText=Number(fovSlider.Value);fovInput.Text=fovText;Validity("FOV",true,fovInput);sync=false;Notify();};
   var panel=new StackPanel();panel.Children.Add(Row("枪械 FOV","垂直视角",fovSlider,fovInput,fovPencil));var presets=new StackPanel{Orientation=Orientation.Horizontal,Margin=new Thickness(0,0,0,8)};
   foreach(double degrees in new[]{60.0,90.0,120.0}){double selected=degrees;var button=C.Button(degrees+"°",()=>{value.OriginalProjection=false;original.IsChecked=false;fovSlider.Value=selected;},false,65);button.Margin=new Thickness(0,0,8,0);AutomationProperties.SetName(button,"FOV "+degrees+" 度");presets.Children.Add(button);}panel.Children.Add(presets);return panel;
  }
  void Build(){building=true;Children.Clear();invalid.Clear();fovText=value.VerticalDegrees.HasValue?Number(value.VerticalDegrees.Value):"";
   enabled=new CheckBox{Content="启用自定义视角",IsChecked=value.Enabled,Foreground=UI.Ink,FontSize=14};C.Switch(enabled);AutomationProperties.SetName(enabled,"启用自定义视角");Children.Add(C.Group(null,enabled));
   parameters=new StackPanel();parameters.Children.Add(OffsetRow(true));parameters.Children.Add(OffsetRow(false));parameters.Children.Add(ZRow());parameters.Children.Add(FovRow());
   original=new CheckBox{Content="保留原始投影",IsChecked=value.OriginalProjection,Foreground=UI.Ink,FontSize=14,Margin=new Thickness(0,6,0,0)};AutomationProperties.SetName(original,"保留原始投影");
   original.Template=(ControlTemplate)XamlReader.Parse(@"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='CheckBox'><StackPanel Orientation='Horizontal' Background='Transparent'><Border Name='square' Width='18' Height='18' Background='#343B43' BorderBrush='#727983' BorderThickness='1' CornerRadius='3'><Path Name='tick' Data='M3,8L7,12 14,4' Stroke='White' StrokeThickness='2' Visibility='Collapsed'/></Border><ContentPresenter Margin='9,0,0,0'/></StackPanel><ControlTemplate.Triggers><Trigger Property='IsChecked' Value='True'><Setter TargetName='square' Property='Background' Value='#4382CE'/><Setter TargetName='tick' Property='Visibility' Value='Visible'/></Trigger><Trigger Property='IsKeyboardFocused' Value='True'><Setter TargetName='square' Property='BorderBrush' Value='White'/></Trigger></ControlTemplate.Triggers></ControlTemplate>");parameters.Children.Add(original);
   original.Checked+=(s,e)=>{value.OriginalProjection=true;SyncFov();Notify();};original.Unchecked+=(s,e)=>{value.OriginalProjection=false;SyncFov();Notify();};
   Children.Add(C.Group("视角参数",parameters));parameters.IsEnabled=value.Enabled;
   enabled.Checked+=(s,e)=>{value.Enabled=true;parameters.IsEnabled=true;Notify();};enabled.Unchecked+=(s,e)=>{value.Enabled=false;parameters.IsEnabled=false;Notify();};
   Children.Add(C.Help("关闭后恢复原始显示"));var hint=C.Help("Z 轴：负值远离，正值靠近；极端值可能裁切模型");hint.Margin=new Thickness(0,8,0,0);Children.Add(hint);SyncFov();building=false;
  }
  public void Reset(){value=new ViewmodelValues();Build();Notify();}
 }
}
