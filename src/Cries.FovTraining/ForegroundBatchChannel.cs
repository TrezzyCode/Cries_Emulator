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
  static object Pose(byte[] data,int at){
   uint valid=U(data,at),reason=U(data,at+4);
   if(valid==0){if(reason>7)throw new InvalidDataException("Pose refusal reason");for(int i=0;i<272;i++)if((i<4||i>=8)&&data[at+i]!=0)throw new InvalidDataException("Refused pose contains partial data");return new{valid=false,attempted=reason!=0,reason=reason};}
   uint type=U(data,at+48),stride=U(data,at+28);int first=BitConverter.ToInt32(data,at+52);
   if(valid!=1||reason!=0||U(data,at+256)!=8||(type!=0&&type!=5121&&type!=5123&&type!=5125)||
      (type!=0&&U(data,at+12)==0)||(type==0&&first<0)||U(data,at+16)==0||(U(data,at+20)&65535)!=5126||
      U(data,at+24)<3||U(data,at+24)>4||stride<1||stride>256||U(data,at+36)>=32||U(data,at+32)>int.MaxValue||
      L(data,at+40)>long.MaxValue||L(data,at+56)>long.MaxValue||U(data,at+260)!=0||U(data,at+264)!=0||U(data,at+268)!=0)
    throw new InvalidDataException("Pose layout bounds");
   float[] world=new float[16];uint[] indices=new uint[8];float[][] points=new float[8][];
   for(int i=0;i<16;i++){world[i]=BitConverter.ToSingle(data,at+64+i*4);if(float.IsNaN(world[i])||float.IsInfinity(world[i])||Math.Abs(world[i])>1000000)throw new InvalidDataException("Pose object transform");}
   if(Math.Abs(world[3])>0.00001||Math.Abs(world[7])>0.00001||Math.Abs(world[11])>0.00001||Math.Abs(world[15]-1)>0.00001)throw new InvalidDataException("Pose affine transform");
   for(int i=0;i<8;i++){indices[i]=U(data,at+128+i*4);points[i]=new float[3];for(int j=0;j<3;j++){float v=BitConverter.ToSingle(data,at+160+i*12+j*4);if(float.IsNaN(v)||float.IsInfinity(v)||Math.Abs(v)>1000000)throw new InvalidDataException("Pose point values");points[i][j]=v;}}
   return new{valid=true,attempted=true,reason=0,samples=8,vao=U(data,at+8),elementBuffer=U(data,at+12),positionBuffer=U(data,at+16),positionType=U(data,at+20),positionComponents=U(data,at+24),
    positionStride=stride,positionRelativeOffset=U(data,at+32),positionBinding=U(data,at+36),positionOffset=L(data,at+40),indexType=type,first=first,indexOffset=L(data,at+56),objectToWorldColumns=world,indices=indices,points=points,
    scope="Eight submitted sample positions; not undeformed mesh, skeleton, action label or immutable identity"};
  }
  internal static object Parse(byte[] h,byte[] data,uint owner,uint native,ulong request,ulong deadline){
   int record=h!=null&&h.Length==Header&&U(h,4)==2?464:Record;
   if(h==null||h.Length!=Header||data==null||owner==0||native==0||request==0||
      U(h,0)!=0x43464742u||(U(h,4)!=1&&U(h,4)!=2)||U(h,8)!=owner||U(h,12)!=record*MaxDraws||
      L(h,16)!=deadline||L(h,24)!=request||U(h,32)==0||(U(h,32)&1)!=0||U(h,36)<1||U(h,36)>4||L(h,40)!=request||L(h,48)!=deadline||
      U(h,56)!=data.Length||U(h,60)!=native||L(h,64)<1||L(h,64)>256||L(h,72)==0||L(h,80)==0||
      L(h,88)==0||L(h,88)>=L(h,96)||L(h,96)>=L(h,104)||L(h,104)>L(h,112)||
      L(h,120)>L(h,128)||L(h,128)>=deadline||U(h,136)<1||U(h,136)>MaxDraws||
      U(h,56)!=U(h,136)*record||U(h,140)>256||U(h,144)!=record||U(h,148)!=1)
    throw new InvalidDataException("Foreground cohort header/owner/nonce/time bounds");
   for(int i=156;i<Header;i++)if(h[i]!=0)throw new InvalidDataException("Foreground reserved header bytes");
   var draws=new List<object>();ulong previous=0,lastTick=L(h,120);
   for(int i=0;i<(int)U(h,136);i++){
    int at=i*record;ulong draw=L(data,at),tick=L(data,at+184);uint role=U(data,at+28),count=U(data,at+40);
    if(draw<=previous||draw<L(h,104)||draw>L(h,112)||L(data,at+8)==0||L(data,at+16)==0||
       U(data,at+24)==0||(role!=1&&role!=2)||(U(data,at+32)&127)!=127||U(data,at+36)!=4||
       count<3||count>1000000||count%3!=0||U(data,at+44)>1||U(data,at+48)!=1||U(data,at+52)!=0||
       tick<lastTick||tick>L(h,128))throw new InvalidDataException("Foreground draw identity/order/state bounds");
    float[] matrix=new float[16];for(int j=0;j<16;j++){float v=BitConverter.ToSingle(data,at+120+j*4);if(float.IsNaN(v)||float.IsInfinity(v)||Math.Abs(v)>1000000)throw new InvalidDataException("Foreground matrix values");matrix[j]=v;}
    byte[] vertex=new byte[32],fragment=new byte[32];Buffer.BlockCopy(data,at+56,vertex,0,32);Buffer.BlockCopy(data,at+88,fragment,0,32);
    draws.Add(new{draw=draw,tick=tick,programGeneration=L(data,at+8),linkGeneration=L(data,at+16),program=U(data,at+24),role=role,
     flags=U(data,at+32),mode=U(data,at+36),count=count,indexed=U(data,at+44)!=0,
     vertexSourceSha256=BitConverter.ToString(vertex).Replace("-","").ToLowerInvariant(),fragmentSourceSha256=BitConverter.ToString(fragment).Replace("-","").ToLowerInvariant(),candidateMatrix=matrix,pose=record==464?Pose(data,at+192):null});
    previous=draw;lastTick=tick;
   }
   if(L(data,0)!=L(h,104)||previous!=L(h,112))throw new InvalidDataException("Foreground endpoint mismatch");
   return new{schema=U(h,4),scope="Observed qualified core-triangle subset in one scene/reset cohort; not complete frame or action evidence",
    nativePid=native,request=request,deadline=deadline,ordinal=L(h,64),contextGeneration=L(h,72),shareGroup=L(h,80),scene=L(h,88),reset=L(h,96),
    firstDraw=L(h,104),lastDraw=L(h,112),started=L(h,120),ended=L(h,128),closure=U(h,36),count=U(h,136),droppedBeforeThisBatch=U(h,140),
    actionEvidence=false,completeFrameCoverage=false,modelReplacementEnabled=false,draws=draws.ToArray()};
  }
 }
 sealed class ForegroundBatchChannel:IDisposable {
  readonly MemoryMappedFile mapping;readonly MemoryMappedViewAccessor view;readonly uint owner;readonly int capacity;
  ulong request,deadline,lastOrdinal;uint consumed;int batches;string directory;bool disposed;
  internal ForegroundBatchChannel(string name,bool supported,bool poses=false){
   if(!supported)return;owner=(uint)System.Diagnostics.Process.GetCurrentProcess().Id;
   capacity=(poses?464:192)*ForegroundBatchWire.MaxDraws;
   mapping=MemoryMappedFile.CreateNew(name+"-foreground",ForegroundBatchWire.Header+capacity);view=mapping.CreateViewAccessor();
   view.Write(0,0x43464742u);view.Write(4,poses?2u:1u);view.Write(8,owner);view.Write(12,(uint)capacity);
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
     uint bytes=BitConverter.ToUInt32(h,56);if(bytes>capacity)throw new InvalidDataException("Foreground wire capacity");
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
