using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;

namespace Cries.Desktop {
 internal static class PanInputValues {
  public static bool TryPositive(string text,out double value){return double.TryParse(text,NumberStyles.Float,CultureInfo.InvariantCulture,out value)&&!double.IsNaN(value)&&!double.IsInfinity(value)&&value>0;}
 }
 internal sealed partial class KeymapEditor {
  void AddPanInputControls(Dictionary<string,object> control){
   if(KeymapDocument.Text(control,"Type")!="Pan")return;
   foreach(var pair in new[]{new[]{"Sensitivity","基础灵敏度"},new[]{"SensitivityRatioY","垂直倍率 Y"}}){
    string field=pair[0];if(!control.ContainsKey(field))continue;var input=C.Input(pair[1],Convert.ToString(control[field],CultureInfo.InvariantCulture),0);properties.Children.Add(C.Row(pair[1],input));
    input.TextChanged+=(s,e)=>{if(populate)return;string id=selected+":"+field;double value;if(!PanInputValues.TryPositive(input.Text,out value)){invalidInputs.Add(id);status.Text="灵敏度需要填写大于 0 的有限数值";return;}invalidInputs.Remove(id);document.Set(selected,field,value);UpdateCaption();};
   }
   if(control.ContainsKey("SensitivityRatioY")){var help=C.Help("固定倍率调整垂直手动响应；分辨率与 DPI 改动后需重新校准");help.Margin=new Thickness(0,5,0,12);properties.Children.Add(help);}
   if(control.ContainsKey("MouseAcceleration")){var acceleration=new CheckBox{Content="鼠标加速",IsChecked=Convert.ToBoolean(control["MouseAcceleration"]),Foreground=UI.Ink,FontSize=14};C.Switch(acceleration);System.Windows.Automation.AutomationProperties.SetName(acceleration,"鼠标加速");properties.Children.Add(acceleration);RoutedEventHandler changed=(s,e)=>{if(populate)return;document.Set(selected,"MouseAcceleration",acceleration.IsChecked==true);UpdateCaption();};acceleration.Checked+=changed;acceleration.Unchecked+=changed;}
  }
 }
}
