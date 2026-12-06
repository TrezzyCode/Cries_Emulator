using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;
namespace Cries.Desktop {
 internal sealed class ViewmodelQuickPanel:IDisposable {
  readonly Shell shell;readonly ViewmodelDocument document;readonly ViewmodelControls controls;readonly ILiveViewmodelSink live;readonly DispatcherTimer timer;readonly TextBlock message;readonly Button save;readonly Action close;bool dirty,disposed;DateTime lastEdit;bool pending;
  public readonly Border Root;
  public ViewmodelQuickPanel(Shell owner,Action dismiss):this(owner,dismiss,null){}
  internal ViewmodelQuickPanel(Shell owner,Action dismiss,ILiveViewmodelSink ownedSink){shell=owner;close=dismiss;document=new ViewmodelDocument(ViewmodelDocument.Location(shell.Bridge.Root,shell.Bridge.Vm,"com.axlebolt.standoff2"),shell.Bridge.Vm,"com.axlebolt.standoff2");live=ownedSink??LiveViewmodelClient.Connect();
   try{controls=new ViewmodelControls(document.Values,true);controls.ShortcutValidator=s=>HandShortcut.Check(s,shell.Bridge.KeymapPath("com.axlebolt.standoff2"));var body=new StackPanel{Width=342,Margin=new Thickness(20,16,20,16)};var heading=new Grid();heading.ColumnDefinitions.Add(new ColumnDefinition());heading.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});heading.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});heading.Children.Add(UI.Text("枪械视角",18));var active=UI.Text("● 实时预览",11);active.Foreground=UI.Brush("#A8D4EE");active.Margin=new Thickness(8,0,12,0);active.VerticalAlignment=VerticalAlignment.Center;Grid.SetColumn(active,1);heading.Children.Add(active);Grid.SetColumn(controls.EnabledControl,2);heading.Children.Add(controls.EnabledControl);body.Children.Add(heading);
   controls.Margin=new Thickness(0,12,0,0);body.Children.Add(controls);message=C.Help("拖动即时预览 · 保存后记住");message.TextWrapping=TextWrapping.Wrap;message.Margin=new Thickness(0,8,0,8);body.Children.Add(message);
   var footer=new StackPanel{Orientation=Orientation.Horizontal,HorizontalAlignment=HorizontalAlignment.Right};footer.Children.Add(C.Button("取消",()=>Finish(false),false,70));save=C.Button("保存",()=>Finish(true),true,76);save.Background=C.Material("#F5F7F8","#DCE4E9");((TextBlock)save.Content).Foreground=UI.Brush("#171A1D");save.Margin=new Thickness(8,0,0,0);footer.Children.Add(save);body.Children.Add(footer);
   Root=new Border{Background=C.Material("#F52B2E32","#F3191B1F"),BorderBrush=UI.Brush("#697078"),BorderThickness=new Thickness(.7),CornerRadius=new CornerRadius(18),Child=body,MaxHeight=720};Root.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape&&!controls.RecordingShortcut){Finish(false);e.Handled=true;}};
   controls.Edited+=(s,e)=>{dirty=true;pending=true;lastEdit=DateTime.UtcNow;save.IsEnabled=controls.Valid;message.Text=controls.Valid?"拖动即时预览 · 保存后记住":"请修正输入后保存";};
   timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(33)};int ticks=0;timer.Tick+=(s,e)=>{if(disposed)return;try{if(controls.Valid&&dirty&&((pending&&(DateTime.UtcNow-lastEdit).TotalMilliseconds>=30)||++ticks>=8)){live.Publish(controls.Values);pending=false;ticks=0;}}catch(Exception ex){message.Text=ex.Message;save.IsEnabled=false;timer.Stop();}};timer.Start();}catch{live.Dispose();throw;}
  }
  void Finish(bool commit){if(disposed)return;try{if(commit){if(!controls.Valid)return;document.Save(controls.Values,null);live.Publish(controls.Values,3);}else live.Publish(document.Values,2);dirty=false;close();}catch(Exception e){message.Text=e.Message;}}
  public void Dispose(){if(disposed)return;timer.Stop();try{if(dirty)live.Publish(document.Values,2);}catch(Exception e){Entry.Log("live-viewmodel-cancel",e);}disposed=true;live.Dispose();}
 }
}
