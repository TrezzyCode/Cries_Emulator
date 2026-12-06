using System;
using System.Diagnostics;
using System.IO.MemoryMappedFiles;
using System.Threading;
using Cries.Live;
using Cries.Viewmodel;
namespace Cries.FovTraining {
 sealed class CommittedProfileSink:IProfileSink {internal NativeSettings Value;public bool Publish(NativeSettings value){Value=value;return true;}}
 sealed class LiveViewmodelServer:IDisposable {
  readonly MemoryMappedFile map;readonly MemoryMappedViewAccessor view;readonly EventWaitHandle signal;uint pid;ulong birth,revision;LiveRequest current;
  internal bool Active {get{return current!=null;}}
  internal LiveViewmodelServer(string name){map=MemoryMappedFile.CreateNew(name+"-viewmodel-ui",LiveWire.Bytes);view=map.CreateViewAccessor();view.Write(0,LiveWire.Magic);view.Write(4,1u);view.Write(8,(uint)Process.GetCurrentProcess().Id);signal=new EventWaitHandle(false,EventResetMode.AutoReset,name+"-viewmodel-ui-signal");}
  internal void BindClient(Process process){pid=(uint)process.Id;birth=(ulong)process.StartTime.ToUniversalTime().Ticks;view.Write(12,pid);view.Write(16,birth);}
  static LiveValues Convert(NativeSettings v){return new LiveValues{Flags=v.enabled,X=v.offset_x,Y=v.offset_y,Fov=v.target_vertical_degrees,Z=v.offset_z};}
  internal NativeSettings Select(NativeSettings committed){
   ulong now=LiveWire.GetTickCount64();var request=LiveWire.Read(view);if(LiveWire.Accept(request,pid,birth,now)&&request.Revision>revision){revision=request.Revision;current=request;}
   if(current!=null){bool alive=false;try{using(var p=Process.GetProcessById((int)pid))alive=!p.HasExited&&(ulong)p.StartTime.ToUniversalTime().Ticks==birth;}catch(ArgumentException){}
    if(!alive||!LiveWire.Accept(current,pid,birth,now)||current.Action==2||(current.Action==3&&current.Value.Same(Convert(committed))))current=null;
   }
   if(current==null)return committed;var v=current.Value;return new NativeSettings{enabled=v.Flags,offset_x=v.X,offset_y=v.Y,target_vertical_degrees=v.Fov,offset_z=v.Z};
  }
  internal void Wait(){signal.WaitOne(200);}
  public void Dispose(){view.Dispose();map.Dispose();signal.Dispose();}
 }
}
