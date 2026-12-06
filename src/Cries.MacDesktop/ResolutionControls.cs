using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

namespace Cries.Desktop {
 internal sealed partial class SettingsPage {
  UIElement ResolutionControls(object model,object resolution,object limits){
   var grid=new Grid();grid.ColumnDefinitions.Add(new ColumnDefinition());grid.ColumnDefinitions.Add(new ColumnDefinition{Width=new GridLength(158)});
   var fields=new StackPanel{Margin=new Thickness(0,0,18,0)};grid.Children.Add(fields);
   var width=C.Input("宽度",Raw("width",Convert.ToString(R.Get(resolution,"ResolutionWidth"))),100);var height=C.Input("高度",Raw("height",Convert.ToString(R.Get(resolution,"ResolutionHeight"))),100);
   int initialW=Convert.ToInt32(R.Get(resolution,"ResolutionWidth")),initialH=Convert.ToInt32(R.Get(resolution,"ResolutionHeight"));double ratio=(double)initialW/initialH;bool updating=false;
   int[][] sizes={new[]{1280,720},new[]{1600,900},new[]{1920,1080}};bool customMode=!sizes.Any(s=>s[0]==initialW&&s[1]==initialH);
   var options=new WrapPanel();fields.Children.Add(options);var buttons=new List<KeyValuePair<int[],Button>>();Button custom=null;Action validate=null;
   var previewText=UI.Text("",12);previewText.HorizontalAlignment=HorizontalAlignment.Center;
   var screen=new Border{Background=UI.Brush("#454951"),Child=previewText,HorizontalAlignment=HorizontalAlignment.Center,VerticalAlignment=VerticalAlignment.Center};
   var preview=new Border{Width=150,Height=100,BorderBrush=UI.Muted,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(4),Child=screen,VerticalAlignment=VerticalAlignment.Center};Grid.SetColumn(preview,1);grid.Children.Add(preview);
   Action<int,int> draw=(w,h)=>{screen.Width=Math.Min(146,96.0*w/h);screen.Height=Math.Min(96,146.0*h/w);previewText.Text=w+" × "+h;foreach(var entry in buttons)entry.Value.Background=!customMode&&entry.Key[0]==w&&entry.Key[1]==h?C.Accent:C.Panel;if(custom!=null)custom.Background=customMode?C.Accent:C.Panel;};
   foreach(var size in sizes){var target=size;var b=C.Button(target[0]+" × "+target[1],()=>{updating=true;try{width.Text=target[0].ToString();height.Text=target[1].ToString();ratio=(double)target[0]/target[1];customMode=false;}finally{updating=false;}validate();},false,116);b.Margin=new Thickness(0,0,6,6);buttons.Add(new KeyValuePair<int[],Button>(target,b));options.Children.Add(b);}
   custom=C.Button("自定义",()=>{customMode=true;draw(Convert.ToInt32(R.Get(resolution,"ResolutionWidth")),Convert.ToInt32(R.Get(resolution,"ResolutionHeight")));width.Focus();width.SelectAll();},false,88);custom.Margin=new Thickness(0,0,6,6);options.Children.Add(custom);
   var row=new WrapPanel{Margin=new Thickness(0,10,0,0)};row.Children.Add(UI.Text("宽度",13));width.Margin=new Thickness(8,0,14,0);row.Children.Add(width);row.Children.Add(UI.Text("高度",13));height.Margin=new Thickness(8,0,0,0);row.Children.Add(height);fields.Children.Add(row);
   var locked=new CheckBox{Content="锁定比例",Foreground=UI.Ink,FontSize=13,Width=128,HorizontalAlignment=HorizontalAlignment.Left,Margin=new Thickness(0,10,0,0)};C.Switch(locked);locked.Checked+=(s,e)=>{int w,h;if(int.TryParse(width.Text,out w)&&int.TryParse(height.Text,out h)&&w>0&&h>0)ratio=(double)w/h;else locked.IsChecked=false;};fields.Children.Add(locked);
   validate=()=>{raw["width"]=width.Text;raw["height"]=height.Text;if(!building)dirty.Add(section);int w,h;if(!int.TryParse(width.Text,out w)||!int.TryParse(height.Text,out h)){invalid.Add("dimensions");save.IsEnabled=false;message.Text="宽度和高度需要填写整数";return;}int minW=Convert.ToInt32(R.Get(limits,"MinResolutionWidth")),minH=Convert.ToInt32(R.Get(limits,"MinResolutionHeight")),maxW=Convert.ToInt32(R.Get(limits,"MaxResolutionWidth")),maxH=Convert.ToInt32(R.Get(limits,"MaxResolutionHeight"));if(w<minW||h<minH||w>maxW||h>maxH){invalid.Add("dimensions");save.IsEnabled=false;message.Text="分辨率超出可用范围 "+minW+"–"+maxW+" × "+minH+"–"+maxH;return;}invalid.Remove("dimensions");R.Set(resolution,"ResolutionWidth",w);R.Set(resolution,"ResolutionHeight",h);draw(w,h);Changed();};
   Action<bool> edit=horizontal=>{if(updating)return;customMode=true;int value;var changed=horizontal?width:height;var other=horizontal?height:width;if(locked.IsChecked==true&&int.TryParse(changed.Text,out value)&&value>0){double paired=horizontal?value/ratio:value*ratio;if(paired>=1&&paired<=int.MaxValue){updating=true;try{other.Text=Math.Round(paired).ToString(CultureInfo.InvariantCulture);}finally{updating=false;}}}validate();};
   width.TextChanged+=(s,e)=>edit(true);height.TextChanged+=(s,e)=>edit(false);draw(initialW,initialH);return grid;
  }
 }
}
