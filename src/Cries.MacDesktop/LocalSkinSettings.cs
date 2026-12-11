using System;using System.Collections.Generic;using System.IO;using System.Text;using System.Windows;using System.Windows.Controls;using System.Windows.Media;using System.Web.Script.Serialization;
namespace Cries.Desktop {
 // Built-in local skin selection. Applied immediately: the page writes a tiny
 // validated JSON file that the ordinary controller turns into the existing
 // bounded knife lease. No packs are imported by the user.
 internal sealed class LocalSkinStore {
  public const string Original="original",CsKarambit="cs-karambit";
  readonly string file;
  public bool Enabled;public string Knife=Original;
  public static string Location(string root,string vm){if(string.IsNullOrEmpty(vm)||!System.Text.RegularExpressions.Regex.IsMatch(vm,@"^[A-Za-z0-9_]+$"))throw new ArgumentException("实例无效");return Path.Combine(root,"profiles","localskin",vm+".json");}
  public LocalSkinStore(string path){
   file=path;
   try{
    if(!File.Exists(file)||new FileInfo(file).Length>4096)return;
    var map=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(File.ReadAllText(file));
    object flag,name;
    if(map!=null&&map.TryGetValue("enabled",out flag)&&flag is bool&&map.TryGetValue("knife",out name)&&(Equals(name,Original)||Equals(name,CsKarambit))){Enabled=(bool)flag;Knife=(string)name;}
   }catch(Exception){Enabled=false;Knife=Original;}
  }
  public void Save(){
   if(Knife!=Original&&Knife!=CsKarambit)throw new ArgumentException("皮肤无效");
   Directory.CreateDirectory(Path.GetDirectoryName(file));
   string text=new JavaScriptSerializer().Serialize(new Dictionary<string,object>{{"schema",1},{"enabled",Enabled},{"knife",Knife}});
   string tmp=file+".tmp";File.WriteAllText(tmp,text,new UTF8Encoding(false));
   if(File.Exists(file))File.Replace(tmp,file,null);else File.Move(tmp,file);
  }
 }
 internal sealed partial class SettingsPage {
  UIElement LocalSkin(){
   var page=Head("本地换肤","用 Cries 内置的模型替换游戏中的刀具");
   LocalSkinStore store;try{store=new LocalSkinStore(LocalSkinStore.Location(shell.Bridge.Root,shell.Bridge.Vm));}catch(Exception e){Entry.Log("local-skin",e);page.Children.Add(C.Help("本地换肤配置无法读取。"));return page;}
   var status=C.Help("");
   Action<string> fail=text=>{status.Text=text;};
   var enable=new CheckBox{Content="启用本地换肤",IsChecked=store.Enabled,Foreground=UI.Ink,FontSize=14};C.Switch(enable);System.Windows.Automation.AutomationProperties.SetName(enable,"启用本地换肤");
   var choice=store.Knife;var cards=new Dictionary<string,Border>();
   Action refresh=()=>{foreach(var pair in cards)pair.Value.BorderBrush=pair.Key==choice?C.Accent:C.Faint;};
   Func<string,string,string,Border> card=(id,title,note)=>{
    var body=new StackPanel{Margin=new Thickness(12)};var name=UI.Text(title,14);name.FontWeight=FontWeights.SemiBold;body.Children.Add(name);body.Children.Add(C.Help(note));
    var border=new Border{Child=body,Background=UI.Raised,BorderThickness=new Thickness(1.5),CornerRadius=new CornerRadius(10),Margin=new Thickness(0,0,10,10),Width=190,Cursor=System.Windows.Input.Cursors.Hand,Focusable=true};
    System.Windows.Automation.AutomationProperties.SetName(border,title);
    border.MouseLeftButtonUp+=(s,a)=>{choice=id;refresh();};cards[id]=border;return border;};
   var grid=new WrapPanel();grid.Children.Add(card(LocalSkinStore.CsKarambit,"卡兰比 · CS","含检视与挥刀动作"));grid.Children.Add(card(LocalSkinStore.Original,"游戏原版","不替换"));refresh();
   var apply=C.Button("应用",()=>{try{store.Enabled=enable.IsChecked==true;store.Knife=choice;store.Save();fail(store.Enabled&&store.Knife!=LocalSkinStore.Original?"已应用，进入射击模式后自动生效":"已应用，显示游戏原版");}catch(Exception e){Entry.Log("local-skin-save",e);fail("保存失败，请重试");}},true,96);apply.HorizontalAlignment=HorizontalAlignment.Left;apply.Margin=new Thickness(0,6,0,0);
   var inner=new StackPanel();inner.Children.Add(C.Row("启用",enable,"关闭或选择“游戏原版”后立即恢复原版"));inner.Children.Add(C.Rule());var heading=UI.Text("刀具",15);heading.FontWeight=FontWeights.SemiBold;heading.Margin=new Thickness(0,0,0,10);inner.Children.Add(heading);inner.Children.Add(grid);inner.Children.Add(apply);status.Margin=new Thickness(0,10,0,0);inner.Children.Add(status);
   page.Children.Add(C.Group(null,inner));
   var footnote=C.Help("枪械模型暂未支持，之后加入。皮肤由 Cries 提供，随更新增加。");footnote.Margin=new Thickness(0,12,0,0);page.Children.Add(footnote);
   return page;
  }
 }
}
