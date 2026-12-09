using System;using System.Diagnostics;using System.IO;using System.IO.MemoryMappedFiles;using System.Threading;using System.Web.Script.Serialization;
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
  void ArmCore(ulong now,ulong duration){if(view==null||disposed||client==0||Active||revision==ulong.MaxValue||sequence>int.MaxValue-4||now>ulong.MaxValue-duration)throw new InvalidOperationException("Knife preview unavailable");revision++;deadline=now+duration;Write(true);lastSave=0;}
  void Write(bool enabled){if(view==null||disposed)return;view.Write(32,++sequence);Thread.MemoryBarrier();view.Write(16,enabled?deadline:0UL);view.Write(24,revision);view.Write(36,enabled?1u:0u);view.Write(40,client);view.Write(44,csRig?mode:0u);Thread.MemoryBarrier();view.Write(32,++sequence);}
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
