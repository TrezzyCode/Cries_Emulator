using System;
using System.Diagnostics;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Threading;
using System.IO;
using System.Security.Cryptography;
namespace Cries.Desktop {
 internal interface ILiveViewmodelSink:IDisposable {void Publish(ViewmodelValues value,uint action=1);}
 internal sealed class LiveViewmodelClient:ILiveViewmodelSink {
  [DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  readonly MemoryMappedFile map;readonly MemoryMappedViewAccessor view;readonly EventWaitHandle signal;readonly uint pid;readonly ulong birth;ulong revision;
  public static LiveViewmodelClient Connect(){
#if CRIES_RELEASE_VIEWMODEL
   string name=Environment.GetEnvironmentVariable("CRIES_VIEWMODEL_CHANNEL");if(string.IsNullOrEmpty(name)||!System.Text.RegularExpressions.Regex.IsMatch(name,@"^Local\\CriesViewmodel-[a-f0-9]{32}$"))throw new InvalidOperationException("实时视角组件尚未连接");
   using(var main=MemoryMappedFile.OpenExisting(name,MemoryMappedFileRights.Read))using(var v=main.CreateViewAccessor(0,256,MemoryMappedFileAccess.Read)){if(v.ReadUInt32(0)!=0x43544635||v.ReadUInt32(4)!=3||(v.ReadUInt32(144)&27)!=3)throw new InvalidOperationException("渲染宿主尚未就绪");using(var controller=Process.GetProcessById((int)v.ReadUInt32(8)))using(var h=SHA256.Create())using(var file=File.OpenRead(controller.MainModule.FileName))if(BitConverter.ToString(h.ComputeHash(file)).Replace("-","")!=TrainingPreviewTrust.ControllerSha256)throw new InvalidOperationException("实时视角组件版本不匹配");}
   return new LiveViewmodelClient(name);
#else
   throw new InvalidOperationException("当前版本不包含实时视角组件");
#endif
  }
  LiveViewmodelClient(string name){
   using(var process=Process.GetCurrentProcess()){pid=(uint)process.Id;birth=(ulong)process.StartTime.ToUniversalTime().Ticks;}
   map=MemoryMappedFile.OpenExisting(name+"-viewmodel-ui");try{view=map.CreateViewAccessor();if(view.ReadUInt32(0)!=0x43564c31||view.ReadUInt32(4)!=1||view.ReadUInt32(12)!=pid||view.ReadUInt64(16)!=birth)throw new InvalidOperationException("实时视角会话身份不匹配");signal=EventWaitHandle.OpenExisting(name+"-viewmodel-ui-signal");revision=view.ReadUInt64(56);}catch{if(view!=null)view.Dispose();map.Dispose();throw;}
  }
  public void Publish(ViewmodelValues value,uint action=1){
   value.Validate();if(revision==ulong.MaxValue)throw new InvalidOperationException("实时视角序号已用尽");int seq=view.ReadInt32(32);if(seq<0||seq>int.MaxValue-4)throw new InvalidOperationException("实时视角需要重新打开");view.Write(32,seq|1);Thread.MemoryBarrier();view.Write(36,action);view.Write(40,pid);view.Write(48,birth);view.Write(56,++revision);view.Write(64,GetTickCount64()+1500);view.Write(72,value.Enabled?(value.LeftHand?3u:1u):0u);view.Write(76,(float)value.OffsetX);view.Write(80,(float)value.OffsetY);view.Write(84,(float)value.NativeVerticalDegrees);view.Write(88,(float)value.OffsetZ);Thread.MemoryBarrier();view.Write(32,(seq+2)&~1);signal.Set();
  }
  public void Dispose(){signal.Dispose();view.Dispose();map.Dispose();}
 }
}
