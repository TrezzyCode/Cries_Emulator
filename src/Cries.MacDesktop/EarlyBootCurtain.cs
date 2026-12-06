using System;
using System.Collections.Generic;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Web.Script.Serialization;
using System.Windows.Threading;
namespace Cries.Desktop {
 // Installed at the end of the original constructor, before the caller can Show.
 // Hide the original visual subtree, including native child surfaces, until both
 // the replacement chrome and replacement content have been attached.
 internal static class EarlyBootCurtain {
  sealed class State {
   public Window Window;public UIElement Original;public Visibility Visibility;
   public Grid Layer;public UIElement Cover;public bool Chrome,Loading,Home,Released;
   public EventHandler Frame,Closed;public string Project;
   public DispatcherTimer Wait;
  }
  static readonly Dictionary<Window,State> states=new Dictionary<Window,State>();
  static readonly DependencyProperty loadingReady=DependencyProperty.RegisterAttached("LoadingReady",typeof(bool),typeof(EarlyBootCurtain),new PropertyMetadata(false));
  static readonly DependencyProperty homeReady=DependencyProperty.RegisterAttached("HomeReady",typeof(bool),typeof(EarlyBootCurtain),new PropertyMetadata(false));
  public static void Attach(Window window){
   if(states.ContainsKey(window))return;var original=window.Content as UIElement;if(original==null)return;
   string project=Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"..","..",".."));
   var state=new State{Window=window,Original=original,Visibility=original.Visibility,Project=project,Loading=(bool)window.GetValue(loadingReady),Home=(bool)window.GetValue(homeReady)};
   state.Cover=BootSurface.Create(project,()=>{try{System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(Path.Combine(project,"inspect")){UseShellExecute=true});}catch{}});
   state.Layer=new Grid{Background=UI.Bg};window.Content=null;original.Visibility=Visibility.Hidden;
   state.Layer.Children.Add(original);Panel.SetZIndex(state.Cover,Int32.MaxValue);state.Layer.Children.Add(state.Cover);window.Content=state.Layer;
   window.Title="Cries";window.Background=UI.Bg;
   string icon=Path.Combine(Entry.Assets,"icon.png");if(File.Exists(icon))window.Icon=UI.Bitmap(icon);
   UI.Chrome(window);states.Add(window,state);
   state.Frame=(s,e)=>{CompositionTarget.Rendering-=state.Frame;try{if(File.Exists(Path.Combine(project,"project.json"))){string folder=Path.Combine(project,@"inspect\react-ui");Directory.CreateDirectory(folder);File.WriteAllText(Path.Combine(folder,"first-frame-last.json"),new JavaScriptSerializer().Serialize(new{pid=System.Diagnostics.Process.GetCurrentProcess().Id,utc=DateTime.UtcNow.ToString("o"),coveredAtFirstRender=(!state.Released&&state.Original.Visibility==Visibility.Hidden&&state.Layer.Children.Contains(state.Cover))||(state.Released&&state.Chrome&&(state.Loading||state.Home)),replacementChromeReady=state.Chrome,replacementLoadingReady=state.Loading,replacementHomeReady=state.Home,released=state.Released}));}}catch{}};
   state.Wait=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(200)};state.Wait.Tick+=(s,e)=>Release(state);state.Wait.Start();
   state.Closed=(s,e)=>{state.Wait.Stop();CompositionTarget.Rendering-=state.Frame;window.Closed-=state.Closed;states.Remove(window);};
   CompositionTarget.Rendering+=state.Frame;window.Closed+=state.Closed;
  }
  public static void ChromeReady(Window window){State state;if(states.TryGetValue(window,out state)){state.Chrome=true;Release(state);}}
  public static void LoadingReady(Window window){window.SetValue(loadingReady,true);State state;if(states.TryGetValue(window,out state)){state.Loading=true;Release(state);}}
  public static void LoadingEnded(Window window){window.SetValue(loadingReady,false);State state;if(states.TryGetValue(window,out state)){state.Loading=false;Release(state);}}
  public static void HomeReady(Window window){window.SetValue(homeReady,true);State state;if(states.TryGetValue(window,out state)){state.Home=true;Release(state);}}
  static void Release(State state){
   if(state.Released||!state.Chrome||(!state.Loading&&!(state.Home&&Convert.ToBoolean(R.Get(state.Window,"mGuestBootCompleted")??false))))return;
   state.Original.Visibility=state.Visibility;state.Layer.Children.Remove(state.Cover);state.Released=true;state.Wait.Stop();
  }
 }
}
