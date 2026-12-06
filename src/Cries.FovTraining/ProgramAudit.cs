using System;
using System.Collections.Generic;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Security.Cryptography;
using System.Threading;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 sealed class ProgramAudit:IDisposable {
  const int Capacity=256,Stride=65664;readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;readonly JavaScriptSerializer json=new JavaScriptSerializer();long read,lost;int sources,links,binaries,draws;
  internal ProgramAudit(string channel){mapping=MemoryMappedFile.CreateNew(channel+"-programs",64L+Capacity*Stride);view=mapping.CreateViewAccessor();view.Write(0,0x43565041u);view.Write(4,1u);view.Write(8,(uint)System.Diagnostics.Process.GetCurrentProcess().Id);view.Write(12,Capacity);view.Write(16,Stride);}
  static string Hex(byte[] bytes){return BitConverter.ToString(bytes).Replace("-","").ToLowerInvariant();}
  static double? Finite(double n){return double.IsNaN(n)||double.IsInfinity(n)?(double?)null:n;}
  internal void Drain(string output){
   long written=view.ReadInt64(24);if(written<=read)return;Directory.CreateDirectory(output);if(written-read>Capacity){lost+=written-read-Capacity;read=written-Capacity;}
   using(var log=new StreamWriter(Path.Combine(output,"program-events.jsonl"),true)){
    while(read<written){long serial=read+1,offset=64+(serial-1)%Capacity*Stride;long before=view.ReadInt64(offset);if(before!=serial){lost++;read=serial;continue;}
     Thread.MemoryBarrier();uint kind=view.ReadUInt32(offset+16),id=view.ReadUInt32(offset+20),pid=view.ReadUInt32(offset+32),length=view.ReadUInt32(offset+36),flags=view.ReadUInt32(offset+120),extra=view.ReadUInt32(offset+124);ulong tick=view.ReadUInt64(offset+8),context=view.ReadUInt64(offset+24);byte[] v=new byte[32],f=new byte[32];view.ReadArray(offset+40,v,0,32);view.ReadArray(offset+72,f,0,32);double? ratioX=Finite(view.ReadDouble(offset+104)),ratioY=Finite(view.ReadDouble(offset+112));byte[] source=null;if(kind==1&&length>0&&length<=65536){source=new byte[length];view.ReadArray(offset+128,source,0,source.Length);}Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}
     string vertex=Hex(v),fragment=Hex(f),file=null;int? framebuffer=null,depthTest=null,depthFunction=null,depthWrite=null,scissor=null;uint? rawKnown=null;int[] viewport=null,color=null;double?[] sceneMatrix=null,candidateMatrix=null;
     if(kind==4&&(length==20||length==184)){framebuffer=view.ReadInt32(offset+128);viewport=new int[4];view.ReadArray(offset+132,viewport,0,4);if(length==184){rawKnown=view.ReadUInt32(offset+148);depthTest=view.ReadInt32(offset+152);depthFunction=view.ReadInt32(offset+156);depthWrite=view.ReadInt32(offset+160);color=new int[4];view.ReadArray(offset+164,color,0,4);scissor=view.ReadInt32(offset+180);sceneMatrix=new double?[16];candidateMatrix=new double?[16];for(int i=0;i<16;i++){sceneMatrix[i]=Finite(view.ReadSingle(offset+184+i*4));candidateMatrix[i]=Finite(view.ReadSingle(offset+248+i*4));}}Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}}
     if(source!=null){using(var hash=SHA256.Create())if(Hex(hash.ComputeHash(source))!=vertex){lost++;read=serial;continue;}file=vertex+".glsl";string path=Path.Combine(output,file);if(!File.Exists(path))File.WriteAllBytes(path,source);sources++;}
     ulong[] resetIdentities=null;int[] resetState=null;float[] resetMatrices=null;if(kind==7&&length==600){resetIdentities=new ulong[9];resetState=new int[64];resetMatrices=new float[34];view.ReadArray(offset+136,resetIdentities,0,9);view.ReadArray(offset+272,resetState,0,64);view.ReadArray(offset+528,resetMatrices,0,34);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}}
     if(kind==2)links++;if(kind==3)binaries++;if(kind==4)draws++;
     log.WriteLine(json.Serialize(new{serial=serial,tick=tick,kind=kind,id=id,pid=pid,context=context,length=length,vertex=vertex,fragment=fragment,flags=flags,extra=extra,ratioX=ratioX,ratioY=ratioY,framebuffer=framebuffer,viewport=viewport,rawKnown=rawKnown,depthTest=depthTest,depthFunction=depthFunction,depthWrite=depthWrite,color=color,scissor=scissor,sceneMatrix=sceneMatrix,candidateMatrix=candidateMatrix,source=file,cacheCapacity=kind==6?(uint?)id:null,cacheActive=kind==6?(uint?)flags:null,cacheEvictions=kind==6?(uint?)extra:null,cacheBlocked=kind==6?ratioX:null,cacheThrottled=kind==6?ratioY:null,resetIdentities=resetIdentities,resetState=resetState,resetMatrices=resetMatrices}));read=serial;
    }
   }
   string temp=Path.Combine(output,"summary.json.tmp"),target=Path.Combine(output,"summary.json");File.WriteAllText(temp,json.Serialize(new{schema=1,written=written,read=read,lost=lost,nativeError=view.ReadInt64(32),sources=sources,links=links,programBinaries=binaries,programDrawSamples=draws,scope="Read-only renderer source/program/camera diagnostics; no added application permissions"}));if(File.Exists(target))File.Replace(temp,target,null);else File.Move(temp,target);
  }
  public void Dispose(){view.Dispose();mapping.Dispose();}
 }
}
