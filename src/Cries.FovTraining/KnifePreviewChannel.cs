using System;using System.Diagnostics;using System.IO;using System.IO.MemoryMappedFiles;using System.Threading;using System.Web.Script.Serialization;

/// <summary>
/// Reassembles the 32-byte shape digest the native side publishes as eight
/// consecutive records whose reason field carries 0x80000000|(index<<24)|chunk.
/// Ordinary reason codes never set the high bit, so they are easy to tell apart.
/// </summary>
internal sealed class KnifeDigestChunk {
 readonly byte[] bytes=new byte[32];readonly bool[] seen=new bool[8];int count;
 public bool Accept(uint reason){
  if((reason&0x80000000u)==0)return false;
  int index=(int)((reason>>24)&0xFu);if(index<0||index>7)return false;
  if(seen[index])return false;
  uint chunk=reason&0x00FFFFFFu;
  bytes[index*4+0]=(byte)(chunk&0xFF);bytes[index*4+1]=(byte)((chunk>>8)&0xFF);bytes[index*4+2]=(byte)((chunk>>16)&0xFF);
  seen[index]=true;count++;return true;
 }
 public bool Complete{get{return count==8;}}
 public string HexText(){
  char[] hex=new char[64];const string digits="0123456789abcdef";
  for(int i=0;i<32;i++){hex[i*2]=digits[(bytes[i]>>4)&15];hex[i*2+1]=digits[bytes[i]&15];}
  return new string(hex);
 }
 public void Reset(){Array.Clear(seen,0,seen.Length);Array.Clear(bytes,0,bytes.Length);count=0;}
}

namespace Cries.FovTraining {
 internal sealed class KnifePreviewChannel:IDisposable {
  readonly bool csRig;uint mode=1;readonly string scope;readonly MemoryMappedFile mapping;readonly MemoryMappedViewAccessor view;ulong deadline,revision;uint client;int sequence;bool disposed;ulong lastSave;
  internal KnifePreviewChannel(string name,bool enabled):this(name,enabled,false){}
  internal KnifePreviewChannel(string name,bool enabled,bool csRig){this.csRig=csRig;scope=csRig?"Temporary grouped CS arms/karambit action demonstration; not game-synchronized or final materials":"Temporary rigid knife geometry preview; SO2 hands/actions retained; not CS animation integration";if(!enabled)return;mapping=MemoryMappedFile.CreateNew(name+"-knife-preview",128);view=mapping.CreateViewAccessor();view.Write(0,0x43564b50u);view.Write(4,csRig?2u:1u);view.Write(44,csRig?mode:0u);view.Write(8,(uint)Process.GetCurrentProcess().Id);view.Write(12,128u);}
  internal bool Active{get{return deadline!=0;}}
  internal void BindClient(int pid){if(pid<=0)throw new ArgumentOutOfRangeException("pid");client=(uint)pid;}
  internal void Arm(ulong now){Arm(now,false);}
  internal void Arm(ulong now,bool intent){Arm(now,intent,false);}
  internal void Arm(ulong now,bool intent,bool extended){if((intent&&!csRig)||(extended&&(!csRig||!intent)))throw new InvalidOperationException("Extended cosmetic input requires grouped CS intent trial");mode=intent?2u:1u;ArmCore(now,extended?60000UL:12500UL);}
  void TraceArm(string stage,ulong now,ulong duration,int extra){
  try{
   string dir=Path.Combine(@"D:\Cries.prj",@"inspect\viewmodel-runtime");
   Directory.CreateDirectory(dir);
   string line="{\"utc\":\""+DateTime.UtcNow.ToString("o")+"\",\"stage\":\""+stage+"\",\"csRig\":"+(csRig?"true":"false")
     +",\"view\":"+(view!=null?"true":"false")+",\"disposed\":"+(disposed?"true":"false")+",\"client\":"+client
     +",\"active\":"+(Active?"true":"false")+",\"revision\":"+revision+",\"duration\":"+duration+",\"extra\":"+extra+"}";
   File.AppendAllText(Path.Combine(dir,"arm-trace.jsonl"),line+"\n");
  }catch{}
 }
 void ArmCore(ulong now,ulong duration){TraceArm("enter",now,duration,0);if(view==null||disposed||client==0||Active||revision==ulong.MaxValue||sequence>int.MaxValue-4||now>ulong.MaxValue-duration)throw new InvalidOperationException("Knife preview unavailable");revision++;deadline=now+duration;Write(true);lastSave=0;}
  void Write(bool enabled){if(view==null||disposed)return;view.Write(32,++sequence);Thread.MemoryBarrier();view.Write(16,enabled?deadline:0UL);view.Write(24,revision);view.Write(36,enabled?1u:0u);view.Write(40,client);view.Write(44,csRig?mode:0u);Thread.MemoryBarrier();view.Write(32,++sequence);}
  /* Seamless renewal of a lease that is already active: same revision (no native state reset), only the deadline moves. */
  internal bool Extend(ulong now){if(view==null||disposed||!Active||now>ulong.MaxValue-60000UL||deadline>now+20000UL)return false;deadline=now+60000UL;Write(true);return true;}
  internal void Revoke(){if(view==null||disposed)return;deadline=0;Write(false);}
  internal void Poll(string inspect,ulong now,uint native){if(view==null||disposed||revision==0)return;bool ended=deadline!=0&&now>=deadline;if(ended)Revoke();if(!ended&&now-lastSave<1000)return;lastSave=now;
   int before=view.ReadInt32(64);if(before<=0||(before&1)!=0)return;Thread.MemoryBarrier();uint actor=view.ReadUInt32(68);ulong beat=view.ReadUInt64(72),r=view.ReadUInt64(80),d=view.ReadUInt64(88),matches=view.ReadUInt64(96),draws=view.ReadUInt64(104),refused=view.ReadUInt64(112);uint reason=view.ReadUInt32(120),drawInfo=view.ReadUInt32(124);Thread.MemoryBarrier();if(before!=view.ReadInt32(64)||actor!=native||r!=revision)return;
   var report=new{schema=1,controllerPid=Process.GetCurrentProcess().Id,nativePid=actor,revision=r,deadline=d,heartbeat=beat,matched=matches,replaced=draws,refused=refused,reason=reason,drawInfo=drawInfo,active=Active,cosmeticInputIntent=csRig&&mode==2,scope=scope};
   string path=Path.Combine(inspect,"knife-preview-last.json"),tmp=path+".tmp";File.WriteAllText(tmp,new JavaScriptSerializer().Serialize(report));if(File.Exists(path))File.Replace(tmp,path,null);else File.Move(tmp,path);
  }
  public void Dispose(){if(disposed)return;Revoke();disposed=true;if(view!=null)view.Dispose();if(mapping!=null)mapping.Dispose();}
 }
 // Near-miss signature channel. The producer publishes the shape it saw when a
 // weapon draw cleared every entry condition but matched no reviewed identity.
 // Records are only persisted while an explicit learning request is active, and
 // nothing here can grant replacement on its own.
 internal sealed class KnifeSignatureChannel:IDisposable {
  readonly MemoryMappedFile mapping;readonly MemoryMappedViewAccessor view;readonly string file;uint seen;
  internal KnifeSignatureChannel(string name,bool enabled){
   if(!enabled)return;
   mapping=MemoryMappedFile.CreateNew(name+"-signature",256);view=mapping.CreateViewAccessor();
   view.Write(0,0x47534b43u);view.Write(4,1u);view.Write(8,(uint)Process.GetCurrentProcess().Id);view.Write(12,256u);
   file=Process.GetCurrentProcess().Id+"-"+DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffZ")+".jsonl";
  }
  internal bool Drain(string inspect,bool persist){
   if(view==null)return false;
   int before=view.ReadInt32(16);if(before<=0||(before&1)!=0)return false;Thread.MemoryBarrier();
   uint stage=view.ReadUInt32(20),vertexCount=view.ReadUInt32(24),indexCount=view.ReadUInt32(28),vertexBytes=view.ReadUInt32(32),indexBytes=view.ReadUInt32(36),records=view.ReadUInt32(56);
   byte[] digest=new byte[stage==21?32:16],vertexShader=new byte[16],fragmentShader=new byte[16];
   view.ReadArray(40,digest,0,digest.Length);view.ReadArray(64,vertexShader,0,vertexShader.Length);view.ReadArray(80,fragmentShader,0,fragmentShader.Length);Thread.MemoryBarrier();
   if(before!=view.ReadInt32(16))return false;
   if(records==seen)return false;
   seen=records;
   if(!persist)return true;
   string dir=Path.Combine(inspect,"cs-knife-signatures");Directory.CreateDirectory(dir);
   var record=new{schema=1,utc=DateTime.UtcNow.ToString("o"),controllerPid=Process.GetCurrentProcess().Id,records=records,stage=stage,
    vertexCount=vertexCount,indexCount=indexCount,vertexBytes=vertexBytes,indexBytes=indexBytes,
    payloadPrefix=BitConverter.ToString(digest).Replace("-","").ToLowerInvariant(),
    vertexShaderPrefix=BitConverter.ToString(vertexShader).Replace("-","").ToLowerInvariant(),
    fragmentShaderPrefix=BitConverter.ToString(fragmentShader).Replace("-","").ToLowerInvariant(),reviewed=false};
   File.AppendAllText(Path.Combine(dir,file),new JavaScriptSerializer().Serialize(record)+"\n");
   return true;
  }
  public void Dispose(){if(view!=null)view.Dispose();if(mapping!=null)mapping.Dispose();}
 }
}

