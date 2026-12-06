using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace Cries.Desktop {
 internal static class Feedback {
  public static int Ask(Window owner,string title,string description,string[] choices,int primary){
   int result=0;
   var dialog=new Window{Owner=owner,Title=title,Width=460,SizeToContent=SizeToContent.Height,WindowStartupLocation=WindowStartupLocation.CenterOwner,WindowStyle=WindowStyle.None,ResizeMode=ResizeMode.NoResize,AllowsTransparency=true,Background=Brushes.Transparent,ShowInTaskbar=false,Foreground=UI.Ink,FontFamily=new FontFamily("Segoe UI, Microsoft YaHei UI")};
   var body=new StackPanel{Margin=new Thickness(24)};
   var heading=UI.Text(title,22);heading.FontWeight=FontWeights.SemiBold;heading.HorizontalAlignment=HorizontalAlignment.Center;body.Children.Add(heading);
   var detail=UI.Text(description,14,UI.Muted);detail.TextWrapping=TextWrapping.Wrap;detail.TextAlignment=TextAlignment.Center;detail.Margin=new Thickness(0,12,0,24);body.Children.Add(detail);
   var actions=new System.Windows.Controls.Primitives.UniformGrid{Columns=choices.Length};Button safe=null;
   for(int i=0;i<choices.Length;i++){int selected=i;var b=C.Button(choices[i],()=>{result=selected;dialog.Close();},i==primary,112);b.Width=double.NaN;b.Margin=new Thickness(4,0,4,0);if(i==0)safe=b;actions.Children.Add(b);}
   body.Children.Add(actions);dialog.Content=new Border{Child=body,Background=C.Material("#34373D","#24272C"),BorderBrush=C.Faint,BorderThickness=new Thickness(1),CornerRadius=new CornerRadius(16)};
   dialog.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){dialog.Close();e.Handled=true;}};
   dialog.Loaded+=(s,e)=>{if(safe!=null)safe.Focus();};Window nativeOwner=owner;while(nativeOwner!=null&&R.Get(nativeOwner,"mVmName")==null)nativeOwner=nativeOwner.Owner;NativeInputLease lease=nativeOwner==null?null:new NativeInputLease(nativeOwner);try{dialog.ShowDialog();}finally{if(lease!=null)lease.Dispose();}return result;
  }
 }
}
