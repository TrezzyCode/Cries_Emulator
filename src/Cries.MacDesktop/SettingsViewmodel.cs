using System;
using System.Linq;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;

namespace Cries.Desktop {
 internal sealed partial class SettingsPage {
  ViewmodelDocument viewmodelDocument;
  ViewmodelControls viewmodelControls;
  UIElement Viewmodel(){
   if(viewmodelControls==null){
    const string package="com.axlebolt.standoff2";
    viewmodelDocument=new ViewmodelDocument(ViewmodelDocument.Location(shell.Bridge.Root,shell.Bridge.Vm,package),shell.Bridge.Vm,package);
    viewmodelControls=new ViewmodelControls(viewmodelDocument.Values);viewmodelControls.ShortcutValidator=s=>HandShortcut.Check(s,shell.Bridge.KeymapPath(package));viewmodelControls.Edited+=(s,e)=>ViewmodelChanged();
   }
   var page=Head("枪械视角","位置与视角参数");UI.Detach(viewmodelControls);page.Children.Add(viewmodelControls);return page;
  }
  void ViewmodelChanged(){if(building)return;
   if(viewmodelControls.Valid)invalid.Remove(SectionId.Viewmodel);else invalid.Add(SectionId.Viewmodel);
   if(!viewmodelControls.Valid||!viewmodelControls.Values.Same(viewmodelDocument.Values))dirty.Add(SectionId.Viewmodel);else dirty.Remove(SectionId.Viewmodel);
   save.IsEnabled=Dirty&&invalid.Count==0;UpdateViewmodelFooter();
  }
  void RestoreViewmodel(){if(viewmodelControls!=null)viewmodelControls.Reset();}
  void UpdateViewmodelFooter(){
   bool active=section==SectionId.Viewmodel;restoreViewmodel.Visibility=active?Visibility.Visible:Visibility.Collapsed;
   footerRow.Height=new GridLength(active?112:76);
   string label=active?"保存并返回游戏":"保存更改";save.Content=UI.Text(label,14);save.Width=active?156:112;save.ToolTip=label;AutomationProperties.SetName(save,label);
   if(active)message.Text=invalid.Count>0?"请修正输入：X/Y -100 至 100，Z -10 至 10，FOV 35° 至 120°":ViewmodelRuntime.Status+(Dirty?" · 有未保存更改":"");
  }
  void DiscardViewmodel(){viewmodelControls=null;viewmodelDocument=null;}
  void CommitPreferences(){
   if(dirty.Contains(SectionId.Viewmodel)){
    Action other=dirty.Any(id=>id!=SectionId.Viewmodel)?(Action)shell.SavePreferences:null;
    viewmodelDocument.Save(viewmodelControls.Values,other);
   }else shell.SavePreferences();
  }
 }
}
