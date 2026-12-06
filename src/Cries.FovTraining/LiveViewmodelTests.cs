using System;using System.Diagnostics;using System.IO.MemoryMappedFiles;using System.Threading;using Cries.Live;using Cries.Viewmodel;
namespace Cries.FovTraining {class LiveViewmodelTests {
 static int count;static void Check(bool value){if(!value)throw new Exception("live case "+count);count++;}
 static int Main(){try{string name="Local\\CriesOwnedLive-"+Guid.NewGuid().ToString("N");using(var server=new LiveViewmodelServer(name))using(var actor=Process.GetCurrentProcess()){
 server.BindClient(actor);uint pid=(uint)actor.Id;ulong birth=(ulong)actor.StartTime.ToUniversalTime().Ticks;var saved=new NativeSettings{enabled=1,offset_x=.501f,offset_y=-.363f,offset_z=.33f,target_vertical_degrees=120};
 using(var map=MemoryMappedFile.OpenExisting(name+"-viewmodel-ui"))using(var view=map.CreateViewAccessor()){
 Check(server.Select(saved).Equals(saved)&&!server.Active);var request=new LiveRequest{Action=1,Pid=pid,Birth=birth,Revision=1,Until=LiveWire.GetTickCount64()+1000,Value=new LiveValues{Flags=3,X=-.2f,Y=.3f,Fov=90,Z=.1f}};LiveWire.Write(view,request);Check(LiveWire.Read(view).Value.Same(request.Value));var preview=server.Select(saved);Check(preview.enabled==3&&preview.offset_x==-.2f&&server.Active);Check(saved.enabled==1&&saved.offset_x==.501f);
 request.Revision=2;request.Action=2;LiveWire.Write(view,request);Check(server.Select(saved).Equals(saved)&&!server.Active);
 request.Revision=3;request.Action=3;request.Value=new LiveValues{Flags=1,X=saved.offset_x,Y=saved.offset_y,Z=saved.offset_z,Fov=saved.target_vertical_degrees};LiveWire.Write(view,request);Check(server.Select(saved).Equals(saved)&&!server.Active);
 request.Action=1;request.Revision=4;request.Value.Flags=3;request.Until=LiveWire.GetTickCount64()+15;LiveWire.Write(view,request);Check(server.Select(saved).enabled==3);Thread.Sleep(35);Check(server.Select(saved).Equals(saved)&&!server.Active);
 ulong now=LiveWire.GetTickCount64();request.Until=now+1000;Check(LiveWire.Accept(request,pid,birth,now));Check(!LiveWire.Accept(request,pid+1,birth,now));Check(!LiveWire.Accept(request,pid,birth+1,now));request.Until=now;Check(!LiveWire.Accept(request,pid,birth,now));request.Until=now+2001;Check(!LiveWire.Accept(request,pid,birth,now));request.Until=now+1000;request.Value.Flags=2;Check(!LiveWire.Accept(request,pid,birth,now));request.Value.Flags=3;request.Value.X=float.NaN;Check(!LiveWire.Accept(request,pid,birth,now));request.Value.X=0;request.Value.Fov=121;Check(!LiveWire.Accept(request,pid,birth,now));
 view.Write(32,99);Check(LiveWire.Read(view)==null);
 }}Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned temporary live control identity, complete request, cancel, commit and expiry; no game acceptance\"}");return 0;}catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}}
