using System;
using System.Collections.Generic;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Security.Cryptography;
using System.Threading;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 sealed class ProgramAudit:IDisposable {
  const int Capacity=256,Stride=65664;readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;readonly JavaScriptSerializer json=new JavaScriptSerializer();long read,lost;int sources,links,binaries,draws,textures;object lastTrim;string lastTrimInvalidation;
  readonly bool censusSupported;object lastCensus,lastMaterialSample,lastLocalMaterial;
  internal ProgramAudit(string channel,bool drawCensus=false){censusSupported=drawCensus;mapping=MemoryMappedFile.CreateNew(channel+"-programs",64L+Capacity*Stride);view=mapping.CreateViewAccessor();view.Write(0,0x43565041u);view.Write(4,1u);view.Write(8,(uint)System.Diagnostics.Process.GetCurrentProcess().Id);view.Write(12,Capacity);view.Write(16,Stride);view.Write(20,drawCensus?1u:0u);}
  static string Hex(byte[] bytes){return BitConverter.ToString(bytes).Replace("-","").ToLowerInvariant();}
  static double? Finite(double n){return double.IsNaN(n)||double.IsInfinity(n)?(double?)null:n;}
  internal void BeginTextureCapture(ulong deadline){view.Write(40,0UL);Thread.MemoryBarrier();view.Write(40,deadline);}
  internal void BeginTrimPreview(ulong deadline){view.Write(48,0UL);Thread.MemoryBarrier();view.Write(48,deadline);}
  internal void BeginDrawCensus(ulong deadline){if(!censusSupported)throw new InvalidOperationException("This native package does not support draw census");view.Write(56,deadline);Thread.MemoryBarrier();}
  internal void Drain(string output){
   long written=view.ReadInt64(24);if(written<=read)return;Directory.CreateDirectory(output);if(written-read>Capacity){lost+=written-read-Capacity;read=written-Capacity;}
   using(var log=new StreamWriter(Path.Combine(output,"program-events.jsonl"),true)){
    while(read<written){long serial=read+1,offset=64+(serial-1)%Capacity*Stride;long before=view.ReadInt64(offset);if(before!=serial){lost++;read=serial;continue;}
     Thread.MemoryBarrier();uint kind=view.ReadUInt32(offset+16),id=view.ReadUInt32(offset+20),pid=view.ReadUInt32(offset+32),length=view.ReadUInt32(offset+36),flags=view.ReadUInt32(offset+120),extra=view.ReadUInt32(offset+124);ulong tick=view.ReadUInt64(offset+8),context=view.ReadUInt64(offset+24);byte[] v=new byte[32],f=new byte[32];view.ReadArray(offset+40,v,0,32);view.ReadArray(offset+72,f,0,32);double? ratioX=Finite(view.ReadDouble(offset+104)),ratioY=Finite(view.ReadDouble(offset+112));byte[] source=null;if(kind==1&&length>0&&length<=65536){source=new byte[length];view.ReadArray(offset+128,source,0,source.Length);}Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}
     string vertex=Hex(v),fragment=Hex(f),file=null;int? framebuffer=null,depthTest=null,depthFunction=null,depthWrite=null,scissor=null;uint? rawKnown=null;int[] viewport=null,color=null;double?[] sceneMatrix=null,candidateMatrix=null;
     if(kind==4&&(length==20||length==184)){framebuffer=view.ReadInt32(offset+128);viewport=new int[4];view.ReadArray(offset+132,viewport,0,4);if(length==184){rawKnown=view.ReadUInt32(offset+148);depthTest=view.ReadInt32(offset+152);depthFunction=view.ReadInt32(offset+156);depthWrite=view.ReadInt32(offset+160);color=new int[4];view.ReadArray(offset+164,color,0,4);scissor=view.ReadInt32(offset+180);sceneMatrix=new double?[16];candidateMatrix=new double?[16];for(int i=0;i<16;i++){sceneMatrix[i]=Finite(view.ReadSingle(offset+184+i*4));candidateMatrix[i]=Finite(view.ReadSingle(offset+248+i*4));}}Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}}
     if(source!=null){using(var hash=SHA256.Create())if(Hex(hash.ComputeHash(source))!=vertex){lost++;read=serial;continue;}file=vertex+".glsl";string path=Path.Combine(output,file);if(!File.Exists(path))File.WriteAllBytes(path,source);sources++;}
     ulong[] resetIdentities=null;int[] resetState=null;float[] resetMatrices=null;if(kind==7&&length==600){resetIdentities=new ulong[9];resetState=new int[64];resetMatrices=new float[34];view.ReadArray(offset+136,resetIdentities,0,9);view.ReadArray(offset+272,resetState,0,64);view.ReadArray(offset+528,resetMatrices,0,34);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}}
     object textureInfo=null;
     if(kind==8){
      if(length<96||length>57696){lost++;read=serial;continue;}
      uint[] h=new uint[16];view.ReadArray(offset+128,h,0,16);uint bytes=h[12];
      if(h[0]!=1||h[13]!=0||h[9]<1||h[9]>120||h[10]<1||h[10]>120||bytes!=h[9]*h[10]*4||length!=96+bytes){lost++;read=serial;continue;}
      byte[] digest=new byte[32],preview=new byte[bytes];view.ReadArray(offset+192,digest,0,32);view.ReadArray(offset+224,preview,0,preview.Length);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}
      string sha=Hex(digest),previewFile="texture-"+sha+"-"+h[9]+"x"+h[10]+".rgba",path=Path.Combine(output,previewFile);if(!File.Exists(path))File.WriteAllBytes(path,preview);
      textureInfo=new{texture=h[1],program=h[2],unit=h[3],baseWidth=h[4],baseHeight=h[5],level=h[6],width=h[7],height=h[8],previewWidth=h[9],previewHeight=h[10],format=h[11],bytes=bytes,blendSource=h[14],blendDestination=h[15],sampledMipSha256=sha,preview=previewFile};textures++;
     }
     object trimInfo=null;
     if(kind==9){
      if(length!=64&&length!=104&&length!=144&&length!=176&&length!=224&&length!=264){lost++;read=serial;continue;}
      ulong[] counts=new ulong[7],copies=new ulong[4],parameters=new ulong[4],framebufferWrites=new ulong[3],attachments=new ulong[5],uploads=new ulong[4];
      view.ReadArray(offset+128,counts,0,7);
      uint valid=view.ReadUInt32(offset+184),unsafePath=view.ReadUInt32(offset+188),destination=0,known=0,parameterDestination=0,parameterKnown=0,writeFramebuffer=0,writeKnown=0,attachmentCount=0,attachmentReason=0,uploadDestination=0,uploadKnown=0;
      if(length>=104){view.ReadArray(offset+192,copies,0,4);destination=view.ReadUInt32(offset+224);known=view.ReadUInt32(offset+228);}
      if(length>=144){view.ReadArray(offset+232,parameters,0,4);parameterDestination=view.ReadUInt32(offset+264);parameterKnown=view.ReadUInt32(offset+268);}
      if(length>=176){view.ReadArray(offset+272,framebufferWrites,0,3);writeFramebuffer=view.ReadUInt32(offset+296);writeKnown=view.ReadUInt32(offset+300);}
      if(length>=224){view.ReadArray(offset+304,attachments,0,5);attachmentCount=view.ReadUInt32(offset+344);attachmentReason=view.ReadUInt32(offset+348);}
      if(length==264){view.ReadArray(offset+352,uploads,0,4);uploadDestination=view.ReadUInt32(offset+384);uploadKnown=view.ReadUInt32(offset+388);}
      Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}
      trimInfo=new{epoch=counts[0],learnedEpoch=counts[1],capturedTick=counts[2],considered=counts[3],matched=counts[4],drawsZeroed=counts[5],invalidations=counts[6],valid=valid,unsafePath=unsafePath,copyChecks=copies[0],unrelatedCopies=copies[1],copyRevocations=copies[2],copyGroup=copies[3],copyDestination=destination,copyKnown=known,parameterChecks=parameters[0],unrelatedParameters=parameters[1],parameterRevocations=parameters[2],parameterGroup=parameters[3],parameterDestination=parameterDestination,parameterKnown=parameterKnown,framebufferWriteChecks=framebufferWrites[0],framebufferWriteRevocations=framebufferWrites[1],framebufferWriteGroup=framebufferWrites[2],writeFramebuffer=writeFramebuffer,writeFramebufferKnown=writeKnown,attachmentQueries=attachments[0],attachmentCacheHits=attachments[1],independentWrites=attachments[2],selectedAttachmentWrites=attachments[3],unknownAttachmentWrites=attachments[4],attachmentCount=attachmentCount,attachmentReason=attachmentReason,uploadChecks=uploads[0],unrelatedUploads=uploads[1],uploadRevocations=uploads[2],uploadGroup=uploads[3],uploadDestination=uploadDestination,uploadKnown=uploadKnown};lastTrim=trimInfo;
     }
     string trimInvalidation=null;if(kind==10){if(length<1||length>=96){lost++;read=serial;continue;}byte[] name=new byte[length];view.ReadArray(offset+128,name,0,name.Length);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}trimInvalidation=System.Text.Encoding.UTF8.GetString(name);lastTrimInvalidation=trimInvalidation;}
     object censusInfo=null;if(kind==11){if(!censusSupported||length<80||length>18512){lost++;read=serial;continue;}byte[] payload=new byte[length];view.ReadArray(offset+128,payload,0,payload.Length);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}try{censusInfo=DrawCensusWire.Parse(payload);lastCensus=censusInfo;}catch(InvalidDataException){lost++;read=serial;continue;}}
     object materialInfo=null;if(kind==12){if(!censusSupported||length!=96){lost++;read=serial;continue;}byte[] payload=new byte[96];view.ReadArray(offset+128,payload,0,96);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before){lost++;read=serial;continue;}try{materialInfo=MaterialSampleWire.Parse(payload);lastMaterialSample=materialInfo;}catch(InvalidDataException){lost++;read=serial;continue;}}
     object localMaterialInfo=null;if(kind==13){if(!censusSupported||length!=64){lost++;read=serial;continue;}ulong[] counts=new ulong[6];uint[] values=new uint[4];view.ReadArray(offset+128,counts,0,6);view.ReadArray(offset+176,values,0,4);Thread.MemoryBarrier();if(view.ReadInt64(offset)!=before||extra!=1||flags!=values[2]||id!=values[0]||values[2]>1||values[3]!=0||counts[5]==0||counts[2]>counts[1]||counts[1]>counts[0]||counts[3]!=counts[0]-counts[1]||counts[4]>counts[0]||counts[1]>0&&values[0]==0){lost++;read=serial;continue;}localMaterialInfo=new{considered=counts[0],applied=counts[1],restored=counts[2],refused=counts[3],faulted=counts[4],deadline=counts[5],originalTexture=values[0],privateTexture=values[1],active=values[2],scope="Temporary exact-material private texture preview; no game files or mesh replacement"};lastLocalMaterial=localMaterialInfo;}
     if(kind==2)links++;if(kind==3)binaries++;if(kind==4)draws++;
     log.WriteLine(json.Serialize(new{serial=serial,tick=tick,kind=kind,id=id,pid=pid,context=context,length=length,vertex=vertex,fragment=fragment,flags=flags,extra=extra,ratioX=ratioX,ratioY=ratioY,framebuffer=framebuffer,viewport=viewport,rawKnown=rawKnown,depthTest=depthTest,depthFunction=depthFunction,depthWrite=depthWrite,color=color,scissor=scissor,sceneMatrix=sceneMatrix,candidateMatrix=candidateMatrix,source=file,cacheCapacity=kind==6?(uint?)id:null,cacheActive=kind==6?(uint?)flags:null,cacheEvictions=kind==6?(uint?)extra:null,cacheBlocked=kind==6?ratioX:null,cacheThrottled=kind==6?ratioY:null,resetIdentities=resetIdentities,resetState=resetState,resetMatrices=resetMatrices,texture=textureInfo,trim=trimInfo,trimInvalidation=trimInvalidation,census=censusInfo,materialSample=materialInfo,localMaterial=localMaterialInfo}));read=serial;
    }
   }
   string temp=Path.Combine(output,"summary.json.tmp"),target=Path.Combine(output,"summary.json");File.WriteAllText(temp,json.Serialize(new{schema=1,written=written,read=read,lost=lost,nativeError=view.ReadInt64(32),sources=sources,links=links,programBinaries=binaries,programDrawSamples=draws,texturePreviews=textures,trimPreview=lastTrim,trimInvalidation=lastTrimInvalidation,drawCensus=lastCensus,materialSample=lastMaterialSample,localMaterial=lastLocalMaterial,scope="Renderer source/camera/explicit texture diagnostics; optional short-lived trim counters do not establish FPS benefit"}));if(File.Exists(target))File.Replace(temp,target,null);else File.Move(temp,target);
  }
  bool disposed;public void Dispose(){if(disposed)return;disposed=true;view.Write(40,0UL);view.Write(48,0UL);view.Write(56,0UL);view.Dispose();mapping.Dispose();}
 }
}
