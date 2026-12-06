using System;
using System.Reflection;
using System.Windows;

namespace Cries.Desktop {
 // Prevent the native activation handler from moving keyboard focus back to
 // the renderer while the custom editor owns text/key input. No saved setting
 // or global keyboard hook is changed.
 internal sealed class NativeInputLease:IDisposable {
  readonly object window,frontend;readonly FieldInfo field;readonly bool previous;bool disposed;
  public NativeInputLease(RuntimeBridge bridge):this(bridge.Window){}
  public NativeInputLease(Window nativeWindow){window=nativeWindow;frontend=R.Get(window,"mFrontendHandler");field=window.GetType().GetField("mIsFocusComeFromImap",BindingFlags.Instance|BindingFlags.Public|BindingFlags.NonPublic);if(field==null||field.FieldType!=typeof(bool))throw new MissingFieldException("mIsFocusComeFromImap");previous=(bool)field.GetValue(window);field.SetValue(window,true);try{Deactivate();}catch{field.SetValue(window,previous);throw;}}
  public void Deactivate(){if(!disposed)R.Call(frontend,"DeactivateFrontend");}
  public void Dispose(){if(disposed)return;disposed=true;field.SetValue(window,previous);try{R.Call(frontend,"FocusFrontend");}catch(Exception e){Entry.Log("input-lease-restore",e);}}
 }
}
