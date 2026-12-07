using System;using System.Collections.Generic;using System.Diagnostics;using System.IO;using System.IO.MemoryMappedFiles;using System.Security.Cryptography;using System.Threading;using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 internal static class MeshCaptureWire {
  internal const int Header=512,Capacity=2097152,MaxParts=8;
  static uint U(byte[] b,int n){return BitConverter.ToUInt32(b,n);}static ulong Q(byte[] b,int n){return BitConverter.ToUInt64(b,n);}
  static string Hex(byte[] b,int at,int count){return BitConverter.ToString(b,at,count).Replace("-","").ToLowerInvariant();}
  static bool UvFormat(uint code){uint type=code&65535;return (code&0xfffe0000)==0&&(type==5120||type==5121||type==5122||type==5123||type==5124||type==5125||type==5126||type==5131);}
  internal static object Parse(byte[] h,byte[] payload,uint owner,ulong request,ulong deadline){
   if(h==null||h.Length!=Header||payload==null||U(h,0)!=0x434d4553u||U(h,4)!=2||U(h,8)!=owner||U(h,12)!=Capacity||Q(h,16)!=deadline||Q(h,24)!=request||Q(h,40)!=request||U(h,32)==0||(U(h,32)&1)!=0||U(h,36)>7||Q(h,48)==0||Q(h,48)>=deadline||U(h,56)!=payload.Length||payload.Length>Capacity||U(h,60)!=4||U(h,224)!=0||U(h,228)!=0||Q(h,160)==0||Q(h,168)==0||Q(h,176)==0||U(h,184)==0||U(h,196)==0||Q(h,232)==0||Q(h,240)==0||Q(h,248)!=0)throw new InvalidDataException("Mesh capture header");
   float[] transform=new float[4];for(int i=0;i<4;i++){transform[i]=BitConverter.ToSingle(h,352+i*4);if(float.IsNaN(transform[i])||float.IsInfinity(transform[i])||Math.Abs(transform[i])>1000000)throw new InvalidDataException("Mesh texture transform");}
   int[] state=new int[6];for(int i=0;i<6;i++)state[i]=BitConverter.ToInt32(h,368+i*4);
   if((U(h,392)&1)!=0||U(h,392)>=U(h,32)||U(h,396)!=0||U(h,400)!=MaxParts||U(h,404)!=0||U(h,408)<1||U(h,408)>MaxParts||U(h,412)!=0||Q(h,504)!=0)throw new InvalidDataException("Mesh part metadata");
   float[] world=new float[16];for(int i=0;i<16;i++){world[i]=BitConverter.ToSingle(h,416+i*4);if(float.IsNaN(world[i])||float.IsInfinity(world[i])||Math.Abs(world[i])>1000000)throw new InvalidDataException("Mesh object transform");}
   uint reason=U(h,36),vertices=U(h,200),indices=U(h,204),vb=U(h,216),ib=U(h,220);
   if(reason==0){
    if(vertices<1||vertices>65536||indices<3||indices>196608||indices%3!=0||vb!=vertices*20||ib!=indices*4||payload.Length!=(long)vb+ib||state[0]!=U(h,184)||state[1]<0||(uint)state[1]!=U(h,188)||state[2]!=0||state[3]<1||state[5]<0||state[5]>1||state[4]!=1&&state[4]!=2&&!(state[4]==0&&state[5]==1)||U(h,188)==0&&!(state[4]==2||state[4]==0&&state[5]==1))throw new InvalidDataException("Mesh geometry bounds");
    if(U(h,256)==0||(U(h,260)&65535)!=5126||!UvFormat(U(h,260))||U(h,264)<3||U(h,264)>4||U(h,268)<1||U(h,268)>256||U(h,276)>=32||U(h,288)==0||!UvFormat(U(h,292))||U(h,296)<2||U(h,296)>4||U(h,300)<1||U(h,300)>256||U(h,308)>=32||U(h,212)!=0&&U(h,212)!=5121&&U(h,212)!=5123&&U(h,212)!=5125||(U(h,212)==0)!=(U(h,192)==0))throw new InvalidDataException("Mesh attribute representation");
    using(var hash=SHA256.Create())if(Hex(hash.ComputeHash(payload),0,32)!=Hex(h,64,32))throw new InvalidDataException("Mesh payload digest");
    for(int i=0;i<vertices*5;i++){float f=BitConverter.ToSingle(payload,i*4);if(float.IsNaN(f)||float.IsInfinity(f)||Math.Abs(f)>(i%5<3?1000000:16))throw new InvalidDataException("Mesh finite coordinates");}
    for(int i=0;i<indices;i++)if(U(payload,(int)vb+i*4)>=vertices)throw new InvalidDataException("Mesh index range");
   }else if(payload.Length!=0)throw new InvalidDataException("Failed capture carried geometry");
   return new{schema=2,part=U(h,408),objectToWorldColumns=world,sceneSequence=Q(h,480),resetSequence=Q(h,488),drawSequence=Q(h,496),reason=reason,capturedTick=Q(h,48),request=request,deadline=deadline,payloadBytes=payload.Length,payloadSha256=Hex(h,64,32),vertexSourceSha256=Hex(h,96,32),fragmentSourceSha256=Hex(h,128,32),textureSha256=Hex(h,320,32),textureTransform=transform,rawState=state,context=Q(h,160),shareGroup=Q(h,168),contextGeneration=Q(h,176),programGeneration=Q(h,232),linkGeneration=Q(h,240),program=U(h,184),vao=U(h,188),elementBuffer=U(h,192),texture=U(h,196),vertices=vertices,indices=indices,sourceFirst=U(h,208),originalIndexType=U(h,212),vertexBytes=vb,indexBytes=ib,position=new{buffer=U(h,256),type=U(h,260),components=U(h,264),stride=U(h,268),relativeOffset=U(h,272),binding=U(h,276),offset=Q(h,280)},uv=new{buffer=U(h,288),type=U(h,292),components=U(h,296),stride=U(h,300),relativeOffset=U(h,304),binding=U(h,308),offset=Q(h,312)},representation="float32 XYZUV followed by rebased uint32 triangle indices; one submitted primitive; no undeformed/whole-weapon claim"};
  }
 }
 internal sealed class MeshCaptureChannel:IDisposable {
  readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;readonly uint owner;ulong request,deadline;uint consumed;string batch;readonly List<object> parts=new List<object>();bool disposed;
  internal MeshCaptureChannel(string channel,bool supported){if(!supported)return;owner=(uint)Process.GetCurrentProcess().Id;mapping=MemoryMappedFile.CreateNew(channel+"-mesh",MeshCaptureWire.Header+MeshCaptureWire.Capacity);view=mapping.CreateViewAccessor();view.Write(0,0x434d4553u);view.Write(4,2u);view.Write(8,owner);view.Write(12,(uint)MeshCaptureWire.Capacity);view.Write(400,(uint)MeshCaptureWire.MaxParts);}
  internal bool Active {get{return deadline!=0;}}
  internal void Arm(ulong now){if(view==null||disposed||request==ulong.MaxValue||now>ulong.MaxValue-12500)throw new InvalidDataException("Mesh capture unavailable");view.Write(16,0UL);parts.Clear();batch=null;consumed=view.ReadUInt32(32);if((consumed&1)!=0)throw new InvalidDataException("Mesh writer busy");view.Write(392,consumed);request++;view.Write(24,request);Thread.MemoryBarrier();deadline=now+12500;view.Write(16,deadline);}
  internal void Poll(string output,ulong now){
   if(deadline==0||view==null||disposed)return;
   if(now>=deadline){Finish(output,parts.Count==0?"expired-without-qualified-primitive":"captured-parts");return;}
   try{
    uint before=view.ReadUInt32(32);if(before!=0&&before!=consumed&&(before&1)==0){Thread.MemoryBarrier();byte[] h=new byte[MeshCaptureWire.Header];view.ReadArray(0,h,0,h.Length);uint size=BitConverter.ToUInt32(h,56);if(size>MeshCaptureWire.Capacity)throw new InvalidDataException("Mesh wire capacity");byte[] bytes=new byte[size];view.ReadArray(MeshCaptureWire.Header,bytes,0,bytes.Length);Thread.MemoryBarrier();if(before!=view.ReadUInt32(32)||BitConverter.ToUInt64(h,40)!=request)return;
     object info=MeshCaptureWire.Parse(h,bytes,owner,request,deadline);uint ordinal=BitConverter.ToUInt32(h,408);if(ordinal!=parts.Count+1||parts.Count>=MeshCaptureWire.MaxParts)throw new InvalidDataException("Mesh part ordering");
     if(batch==null){batch=Path.Combine(output,"mesh-parts-"+DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffffffZ"));Directory.CreateDirectory(batch);}
     string directory=Path.Combine(batch,"part-"+ordinal.ToString("D2"));Directory.CreateDirectory(directory);if(bytes.Length>0)File.WriteAllBytes(Path.Combine(directory,"geometry.bin"),bytes);File.WriteAllBytes(Path.Combine(directory,"header.bin"),h);Write(Path.Combine(directory,"geometry.json"),info);
     parts.Add(new{part=ordinal,reason=BitConverter.ToUInt32(h,36),directory=directory,payloadBytes=bytes.Length});consumed=before;Thread.MemoryBarrier();view.Write(392,before);
     Write(Path.Combine(output,"mesh-capture-last.json"),new{schema=2,status="collecting-parts",directory=batch,parts=parts.ToArray()});if(parts.Count==MeshCaptureWire.MaxParts)Finish(output,"captured-parts");return;
    }
    if(now>=deadline)Finish(output,parts.Count==0?"expired-without-qualified-primitive":"captured-parts");
   }catch(InvalidDataException e){Revoke();Write(Path.Combine(output,"mesh-capture-last.json"),new{schema=1,status="rejected",message=e.Message});}
  }
  void Finish(string output,string status){Revoke();object info=new{schema=2,status=status,directory=batch,parts=parts.ToArray(),assembly="Separate submitted parts; frames/pose may differ; completeness unverified"};if(batch!=null)Write(Path.Combine(batch,"parts.json"),info);Write(Path.Combine(output,"mesh-capture-last.json"),info);}
  static void Write(string path,object value){File.WriteAllText(path,new JavaScriptSerializer().Serialize(value));}
  internal void Revoke(){if(view!=null&&!disposed)view.Write(16,0UL);deadline=0;}
  public void Dispose(){if(disposed)return;Revoke();disposed=true;if(view!=null)view.Dispose();if(mapping!=null)mapping.Dispose();}
 }
}
