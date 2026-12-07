using System;
using System.Collections.Generic;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Threading;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 static class ForegroundBatchWire {
  internal const int Header=256,Record=192,MaxDraws=64,Capacity=Record*MaxDraws;
  static uint U(byte[] b,int at){return BitConverter.ToUInt32(b,at);}static ulong L(byte[] b,int at){return BitConverter.ToUInt64(b,at);}
  internal static object Parse(byte[] h,byte[] data,uint owner,uint native,ulong request,ulong deadline){
   if(h==null||h.Length!=Header||data==null||owner==0||native==0||request==0||
      U(h,0)!=0x43464742u||U(h,4)!=1||U(h,8)!=owner||U(h,12)!=Capacity||
      L(h,16)!=deadline||L(h,24)!=request||U(h,32)==0||(U(h,32)&1)!=0||U(h,36)<1||U(h,36)>4||L(h,40)!=request||L(h,48)!=deadline||
      U(h,56)!=data.Length||U(h,60)!=native||L(h,64)<1||L(h,64)>256||L(h,72)==0||L(h,80)==0||
      L(h,88)==0||L(h,88)>=L(h,96)||L(h,96)>=L(h,104)||L(h,104)>L(h,112)||
      L(h,120)>L(h,128)||L(h,128)>=deadline||U(h,136)<1||U(h,136)>MaxDraws||
      U(h,56)!=U(h,136)*Record||U(h,140)>256||U(h,144)!=Record||U(h,148)!=1)
    throw new InvalidDataException("Foreground cohort header/owner/nonce/time bounds");
   for(int i=156;i<Header;i++)if(h[i]!=0)throw new InvalidDataException("Foreground reserved header bytes");
   var draws=new List<object>();ulong previous=0,lastTick=L(h,120);
   for(int i=0;i<(int)U(h,136);i++){
    int at=i*Record;ulong draw=L(data,at),tick=L(data,at+184);uint role=U(data,at+28),count=U(data,at+40);
    if(draw<=previous||draw<L(h,104)||draw>L(h,112)||L(data,at+8)==0||L(data,at+16)==0||
       U(data,at+24)==0||(role!=1&&role!=2)||(U(data,at+32)&127)!=127||U(data,at+36)!=4||
       count<3||count>1000000||count%3!=0||U(data,at+44)>1||U(data,at+48)!=1||U(data,at+52)!=0||
       tick<lastTick||tick>L(h,128))throw new InvalidDataException("Foreground draw identity/order/state bounds");
    float[] matrix=new float[16];for(int j=0;j<16;j++){float v=BitConverter.ToSingle(data,at+120+j*4);if(float.IsNaN(v)||float.IsInfinity(v)||Math.Abs(v)>1000000)throw new InvalidDataException("Foreground matrix values");matrix[j]=v;}
    byte[] vertex=new byte[32],fragment=new byte[32];Buffer.BlockCopy(data,at+56,vertex,0,32);Buffer.BlockCopy(data,at+88,fragment,0,32);
    draws.Add(new{draw=draw,tick=tick,programGeneration=L(data,at+8),linkGeneration=L(data,at+16),program=U(data,at+24),role=role,
     flags=U(data,at+32),mode=U(data,at+36),count=count,indexed=U(data,at+44)!=0,
     vertexSourceSha256=BitConverter.ToString(vertex).Replace("-","").ToLowerInvariant(),fragmentSourceSha256=BitConverter.ToString(fragment).Replace("-","").ToLowerInvariant(),candidateMatrix=matrix});
    previous=draw;lastTick=tick;
   }
   if(L(data,0)!=L(h,104)||previous!=L(h,112))throw new InvalidDataException("Foreground endpoint mismatch");
   return new{schema=1,scope="Observed qualified core-triangle subset in one scene/reset cohort; not complete frame or action evidence",
    nativePid=native,request=request,deadline=deadline,ordinal=L(h,64),contextGeneration=L(h,72),shareGroup=L(h,80),scene=L(h,88),reset=L(h,96),
    firstDraw=L(h,104),lastDraw=L(h,112),started=L(h,120),ended=L(h,128),closure=U(h,36),count=U(h,136),droppedBeforeThisBatch=U(h,140),
    actionEvidence=false,completeFrameCoverage=false,modelReplacementEnabled=false,draws=draws.ToArray()};
  }
 }
 sealed class ForegroundBatchChannel:IDisposable {
  readonly MemoryMappedFile mapping;readonly MemoryMappedViewAccessor view;readonly uint owner;
  ulong request,deadline,lastOrdinal;uint consumed;int batches;string directory;bool disposed;
  internal ForegroundBatchChannel(string name,bool supported){
   if(!supported)return;owner=(uint)System.Diagnostics.Process.GetCurrentProcess().Id;
   mapping=MemoryMappedFile.CreateNew(name+"-foreground",ForegroundBatchWire.Header+ForegroundBatchWire.Capacity);view=mapping.CreateViewAccessor();
   view.Write(0,0x43464742u);view.Write(4,1u);view.Write(8,owner);view.Write(12,(uint)ForegroundBatchWire.Capacity);
  }
  internal bool Active {get{return deadline!=0;}}
  internal void Arm(ulong now){
   if(view==null||disposed||request==ulong.MaxValue||now>ulong.MaxValue-12500)throw new InvalidOperationException("Foreground batch channel unavailable");
   Revoke();consumed=view.ReadUInt32(32);if((consumed&1)!=0)throw new InvalidDataException("Foreground writer busy");
   view.Write(152,consumed);request++;lastOrdinal=0;batches=0;directory=null;
   view.Write(24,request);Thread.MemoryBarrier();deadline=now+12500;view.Write(16,deadline);
  }
  internal void Poll(string output,ulong now,uint native){
   if(!Active||view==null||disposed)return;
   try{
    uint before=view.ReadUInt32(32);
    if(native!=0&&before!=0&&before!=consumed&&(before&1)==0){
     Thread.MemoryBarrier();byte[] h=new byte[ForegroundBatchWire.Header];view.ReadArray(0,h,0,h.Length);
     uint bytes=BitConverter.ToUInt32(h,56);if(bytes>ForegroundBatchWire.Capacity)throw new InvalidDataException("Foreground wire capacity");
     byte[] data=new byte[bytes];view.ReadArray(ForegroundBatchWire.Header,data,0,data.Length);Thread.MemoryBarrier();
     if(before!=view.ReadUInt32(32))return;
     object value=ForegroundBatchWire.Parse(h,data,owner,native,request,deadline);ulong ordinal=BitConverter.ToUInt64(h,64);
     if(ordinal<=lastOrdinal)throw new InvalidDataException("Foreground batch ordinal regressed");
     if(directory==null){directory=Path.Combine(output,"foreground-batches-"+DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffffffZ"));Directory.CreateDirectory(directory);}
     string prefix=Path.Combine(directory,"cohort-"+ordinal.ToString("D3"));
     File.WriteAllBytes(prefix+".header.bin",h);File.WriteAllBytes(prefix+".records.bin",data);Write(prefix+".json",value);
     lastOrdinal=ordinal;batches++;consumed=before;Thread.MemoryBarrier();view.Write(152,before);
     Write(Path.Combine(output,"foreground-batch-last.json"),new{schema=1,status="collecting",request=request,nativePid=native,directory=directory,cohorts=batches,actionEvidence=false,modelReplacementEnabled=false});
    }
    if(now>=deadline){Revoke();Write(Path.Combine(output,"foreground-batch-last.json"),new{schema=1,status=batches>0?"captured-cohorts":"expired-without-qualified-cohort",request=request,nativePid=native,directory=directory,cohorts=batches,actionEvidence=false,completeFrameCoverage=false,modelReplacementEnabled=false});}
   }catch(InvalidDataException e){Revoke();Write(Path.Combine(output,"foreground-batch-last.json"),new{schema=1,status="rejected",request=request,message=e.Message});}
  }
  static void Write(string path,object value){File.WriteAllText(path,new JavaScriptSerializer().Serialize(value));}
  internal void Revoke(){if(view!=null&&!disposed)view.Write(16,0UL);deadline=0;}
  public void Dispose(){if(disposed)return;Revoke();disposed=true;if(view!=null)view.Dispose();if(mapping!=null)mapping.Dispose();}
 }
}
