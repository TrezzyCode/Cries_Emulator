using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Text.RegularExpressions;

namespace Cries.Desktop {
 internal sealed partial class SettingsPage {
  CheckBox Preference(string title,bool initial,Action<bool> write){var check=new CheckBox{Content=title,Foreground=UI.Ink,FontSize=14,IsChecked=initial};C.Switch(check);check.Checked+=(s,e)=>{write(true);Changed();};check.Unchecked+=(s,e)=>{write(false);Changed();};return check;}
  UIElement General(){var page=Head("常规","设置启动、窗口与交互偏好");var startup=new StackPanel();startup.Children.Add(C.Row("启动后进入",UI.Text("我的游戏",14,UI.Muted)));startup.Children.Add(C.Rule());startup.Children.Add(Preference("启动时全屏",shell.Preferences.StartFullscreen,v=>shell.Preferences.StartFullscreen=v));page.Children.Add(C.Group("启动",startup));page.Children.Add(C.Group("窗口",Preference("记住窗口位置与大小",shell.Preferences.RememberWindow,v=>shell.Preferences.RememberWindow=v)));page.Children.Add(C.Group("交互",Preference("减少动画",shell.Preferences.ReduceMotion,v=>shell.Preferences.ReduceMotion=v)));return page;}
  UIElement Audio(){var page=Head("声音","调整模拟器声音");var body=new StackPanel();body.Children.Add(shell.VolumeControls(false));var hint=C.Help("立即生效");hint.Margin=new Thickness(0,12,0,0);body.Children.Add(hint);page.Children.Add(C.Group("音量",body));return page;}
  UIElement FolderRow(string label,string path){var open=C.Button("打开",()=>shell.Guard(label,()=>shell.Bridge.OpenFolder(path)),false,90);open.HorizontalAlignment=HorizontalAlignment.Right;open.IsEnabled=!string.IsNullOrWhiteSpace(path);if(!open.IsEnabled)open.ToolTip="尚未配置此文件夹";return C.Row(label,open);}
  UIElement Files(){var page=Head("文件与存储","安装应用与访问共享文件");var install=C.Button("安装 APK",shell.InstallApk,true,140);install.HorizontalAlignment=HorizontalAlignment.Left;page.Children.Add(C.Group("应用安装",install));var folders=new StackPanel();folders.Children.Add(FolderRow("共享文件夹",shell.Bridge.SharedFolder));folders.Children.Add(C.Rule());folders.Children.Add(FolderRow("截图文件夹",shell.Bridge.MediaFolder));page.Children.Add(C.Group("文件",folders));return page;}
  UIElement About(){var page=Head("关于 Cries","");var logo=UI.Logo(220);logo.HorizontalAlignment=HorizontalAlignment.Center;logo.Margin=new Thickness(0,10,0,20);page.Children.Add(logo);var version=UI.Text("Cries 0.3 开发版",18);version.HorizontalAlignment=HorizontalAlignment.Center;version.Margin=new Thickness(0,0,0,28);page.Children.Add(version);var details=new StackPanel();details.Children.Add(C.Row("底座",UI.Text("BlueStacks "+shell.Bridge.Client.GetName().Version,14)));details.Children.Add(C.Rule());string boot=Convert.ToString(R.Get(R.Get(shell.Window,"EngineInstanceRegistry"),"BootParameters"));var abi=Regex.Match(boot,@"(?:^|\s)(?:abivalue|abi)=(\d+)");details.Children.Add(C.Row("Android 模式",UI.Text(abi.Success&&abi.Groups[1].Value=="7"?"N-64 (32 bit apps)":"当前实例",14)));details.Children.Add(C.Rule());details.Children.Add(C.Row("项目",UI.Text("Standoff 2",14)));page.Children.Add(C.Group(null,details));return page;}
 }
}
