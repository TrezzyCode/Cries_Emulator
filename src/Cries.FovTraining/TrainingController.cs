using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using Cries.Viewmodel;
namespace Cries.FovTraining {
 sealed class Channel:IDisposable,IProfileSink {
  [DllImport("kernel32.dll")]internal static extern ulong GetTickCount64();
  readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;
  readonly ActionEvents events;
  internal void BeginActionTrace(){events.Begin(Deadline==0?GetTickCount64()+12000:Deadline);}
  internal void DrainActions(string run){events.Drain(Path.Combine(run,"action-events.csv"));}
  internal readonly string Name;internal readonly ulong Deadline;
  internal ulong Revision;internal NativeSettings Settings;internal bool Armed,Stop;
  public Channel():this(false){}
  internal Channel(bool release){Name=(release?"Local\\CriesViewmodel-":"Local\\CriesFovTraining-")+Guid.NewGuid().ToString("N");Deadline=release?0:GetTickCount64()+900000;mapping=MemoryMappedFile.CreateNew(Name,256);view=mapping.CreateViewAccessor(0,256);view.Write(0,0x43544635u);view.Write(4,release?3u:2u);view.Write(8,(uint)Process.GetCurrentProcess().Id);view.Write(16,Deadline);events=new ActionEvents(Name);}
  public bool Publish(NativeSettings v){Settings=v;Revision++;Write();return true;}
  internal void Write(){int seq=view.ReadInt32(24);view.Write(24,seq+1);Thread.MemoryBarrier();view.Write(12,Settings.offset_z);view.Write(28,(Armed?1u:0u)|(Stop?2u:0u));view.Write(32,GetTickCount64()+2000);view.Write(40,Revision);view.Write(48,Settings.enabled);view.Write(52,Settings.offset_x);view.Write(56,Settings.offset_y);view.Write(60,Settings.target_vertical_degrees);Thread.MemoryBarrier();view.Write(24,seq+2);}
internal Snapshot Read(){for(int i=0;i<3;i++){int a=view.ReadInt32(128);if(a<=0||(a&1)!=0)continue;Thread.MemoryBarrier();var s=new Snapshot{Pid=view.ReadUInt32(132),Heartbeat=view.ReadUInt64(136),Flags=view.ReadUInt32(144),Reason=view.ReadUInt32(148),Applied=view.ReadUInt64(152),Restored=view.ReadUInt64(160),Refused=view.ReadUInt64(168),Requested=view.ReadUInt64(176),AppliedRevision=view.ReadUInt64(184),QualifiedRevision=view.ReadUInt64(192),Matches=view.ReadUInt64(200),Coverage=view.ReadUInt64(208),ResetSources=view.ReadUInt64(64),ResetPackets=view.ReadUInt64(72),ResetRejected=view.ReadUInt64(80),ResetCalibrations=view.ReadUInt64(88),ResetRefusedContexts=view.ReadUInt64(96),ResetRejectStage=view.ReadUInt64(104),SceneReferences=view.ReadUInt64(112),CandidateFlags=view.ReadUInt64(120),ResetCacheHits=view.ReadUInt32(248),ResetPrefixFailure=view.ReadUInt32(252)};byte[] b=new byte[32];view.ReadArray(216,b,0,b.Length);s.Diagnostic=Encoding.ASCII.GetString(b).TrimEnd('\0');Thread.MemoryBarrier();if(a==view.ReadInt32(128))return s;}return null;}
  public void Dispose(){Stop=true;Armed=false;Write();events.Dispose();view.Dispose();mapping.Dispose();}
 }
 public sealed class Snapshot {public uint Pid,Flags,Reason,ResetPrefixFailure;public ulong Heartbeat,Applied,Restored,Refused,Requested,AppliedRevision,QualifiedRevision,Matches,Coverage,ResetSources,ResetPackets,ResetRejected,ResetCalibrations,ResetRefusedContexts,ResetRejectStage,SceneReferences,CandidateFlags,ResetCacheHits;public ulong CameraRecoveries {get{return (CandidateFlags>>10)&0x3fffff;}}public string Diagnostic;}
 sealed class ProbeSink:IProfileSink {public bool Publish(NativeSettings v){return true;}}
 static class Program {
  static volatile bool quit;static readonly UTF8Encoding Utf8=new UTF8Encoding(false);static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
  static string Hash(byte[] b){if(b==null)return null;using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(b)).Replace("-","");}
  static void Save(string p,object o){string tmp=p+"."+Guid.NewGuid().ToString("N")+".tmp";File.WriteAllText(tmp,Json.Serialize(o),Utf8);if(File.Exists(p))File.Replace(tmp,p,null);else File.Move(tmp,p);}
  static void Pin(string path,string sha){if(!File.Exists(path)||Hash(File.ReadAllBytes(path))!=sha)throw new InvalidDataException("Preview file hash differs: "+path);}
  static int Main(string[] args){try{return Run(args);}catch(Exception e){Console.Error.WriteLine(e.GetType().Name+": "+e.Message);return 1;}}
  static int Run(string[] args){
   if(args.Length==1&&args[0]=="--self-test")return SelfTest();
   if(args.Length!=2)throw new ArgumentException("Expected absolute project root and preview package directory");
   if(new WindowsPrincipal(WindowsIdentity.GetCurrent()).IsInRole(WindowsBuiltInRole.Administrator))throw new InvalidOperationException("Run the preview controller at normal user privilege; elevate only guarded installation/recovery");
   string root=Path.GetFullPath(args[0]),package=Path.GetFullPath(args[1]);
   var manifest=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(Path.Combine(package,"manifest.json")));
   if(!Equals(manifest["purpose"],"manual-training-viewmodel-preview")||!Equals(manifest["controllerSha256"],Hash(File.ReadAllBytes(Process.GetCurrentProcess().MainModule.FileName))))throw new InvalidDataException("Controller package identity mismatch");
   Pin(@"C:\Program Files\BlueStacks_bgp64\opengl32.dll",(string)manifest["dllSha256"]);
   string profile=Path.Combine(root,"profiles","viewmodel","Android_1","com.axlebolt.standoff2.json");
   using(var probe=new ProfileBridge(root,"Android_1","com.axlebolt.standoff2",new ProbeSink())){if(!probe.Refresh()||probe.Status=="Invalid")throw new InvalidDataException("Existing viewmodel profile is invalid; left untouched");}
   string run=Path.Combine(root,"inspect","fov-training",DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffZ"));Directory.CreateDirectory(run);
   string locator=Path.Combine(root,"inspect","fov-training","active-session.json");byte[] original=File.Exists(profile)?File.ReadAllBytes(profile):null;byte[] staged=null;
   bool profileWritten=false;Channel channel=null;ProfileBridge bridge=null;
   try{
    Dictionary<string,object> doc=original==null?new Dictionary<string,object>{{"Schema",2},{"Instance","Android_1"},{"Package","com.axlebolt.standoff2"},{"Values",new Dictionary<string,object>{{"Enabled",true},{"OriginalProjection",false},{"OffsetX",.04},{"OffsetY",-.04},{"VerticalDegrees",44}}}}:Json.Deserialize<Dictionary<string,object>>(Encoding.UTF8.GetString(original).TrimStart('\ufeff'));
    var values=(Dictionary<string,object>)doc["Values"];doc["Schema"]=2;if(!values.ContainsKey("OffsetZ"))values["OffsetZ"]=0;values["Enabled"]=true;
    if(Convert.ToDouble(values["OffsetX"])==0&&Convert.ToDouble(values["OffsetY"])==0&&Convert.ToDouble(values["OffsetZ"])==0&&(bool)values["OriginalProjection"]){values["OffsetX"]=.04;values["OffsetY"]=-.04;values["OriginalProjection"]=false;values["VerticalDegrees"]=44;}
    staged=Utf8.GetBytes(Json.Serialize(doc));Directory.CreateDirectory(Path.GetDirectoryName(profile));
    if(original!=null)File.WriteAllBytes(Path.Combine(run,"profile-before.json"),original);
    Save(Path.Combine(run,"profile-journal.json"),new{path=profile,existed=original!=null,originalSha256=Hash(original),stagedSha256=Hash(staged),restored=false});
    using(var lease=new FileStream(profile+".lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
     if(Hash(File.Exists(profile)?File.ReadAllBytes(profile):null)!=Hash(original))throw new IOException("Profile changed before preview; left untouched");
     string temp=profile+"."+Guid.NewGuid().ToString("N")+".tmp";using(var f=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){f.Write(staged,0,staged.Length);f.Flush(true);}if(original==null)File.Move(temp,profile);else File.Replace(temp,profile,null);profileWritten=true;
    }
    channel=new Channel();bridge=new ProfileBridge(root,"Android_1","com.axlebolt.standoff2",channel);if(!bridge.Refresh())throw new IOException("Initial profile publish failed");
    Save(locator,new{schema=1,channel=channel.Name,controllerPid=Process.GetCurrentProcess().Id,controllerSha256=Hash(File.ReadAllBytes(Process.GetCurrentProcess().MainModule.FileName)),run=run});
    Console.OutputEncoding=Encoding.UTF8;Console.WriteLine("Cries FOV 训练场体验（最长 15 分钟）");
    Console.WriteLine("进入训练场后回到本窗口按 Enter 启用；再次 Enter 暂停，Q 或 Ctrl+C 结束并恢复。进入菜单/开镜前先暂停。");
    Console.WriteLine("设置页可保存 X/Y/Z/FOV，约 0.2 秒同步；Z 正值靠近、负值远离。不要关闭此窗口。");
    Console.WriteLine("初始 X={0:F1}, Y={1:F1}, Z={2:F1}, FOV={3}",channel.Settings.offset_x*100,channel.Settings.offset_y*100,channel.Settings.offset_z*10,channel.Settings.target_vertical_degrees==0?"原始":channel.Settings.target_vertical_degrees.ToString());
    Console.CancelKeyPress+=(sender,e)=>{e.Cancel=true;quit=true;};
    var start=new ProcessStartInfo(Path.Combine(root,"runtime","BlueStacks_bgp64","Client","Bluestacks.exe"),"-vmname Android_1"){UseShellExecute=false,WorkingDirectory=Path.Combine(root,"runtime","BlueStacks_bgp64","Client")};start.EnvironmentVariables["CRIES_FOV_TRAINING_CHANNEL"]=channel.Name;Process.Start(start);
    ulong began=Channel.GetTickCount64(),lastPrint=0;string previous="";bool connected=false;uint nativePid=0;int result=0;
    while(!quit&&Channel.GetTickCount64()<channel.Deadline){
     while(Console.KeyAvailable){var key=Console.ReadKey(true).Key;if(key==ConsoleKey.Enter){channel.Armed=!channel.Armed;if(channel.Armed)channel.BeginActionTrace();Console.WriteLine(channel.Armed?"训练预览已启用；仅匹配的枪械绘制会调整。":"已暂停，使用原始投影。");}else if(key==ConsoleKey.Q||key==ConsoleKey.Escape)quit=true;}
     if(!bridge.Refresh()||bridge.Status!="Valid"){channel.Armed=false;Console.WriteLine("配置无效，已停止预览。");result=2;break;}channel.Write();channel.DrainActions(run);
     var state=channel.Read();ulong now=Channel.GetTickCount64();
     if(state!=null){connected=true;nativePid=state.Pid;Save(Path.Combine(run,"latest-status.json"),state);
      if((state.Flags&8)!=0||((state.Flags&1)==0&&state.Reason>=0x10000)){Console.WriteLine("宿主接线停止：reason={0:X}, API={1}；恢复原版。",state.Reason,state.Diagnostic);result=3;break;}
      string status=string.Format("宿主 {0} | 匹配 {1} | 覆盖 {2} | 已调整/恢复 {3}/{4} | 拒绝 {5} | 版本 {6}/{7} | 重置 {8}/{9}/{10} 阶段{11}",state.Pid,state.Matches,state.Coverage,state.Applied,state.Restored,state.Refused,state.AppliedRevision,state.Requested,state.ResetSources,state.ResetPackets,state.ResetRejected,state.ResetRejectStage);
      if(now-lastPrint>2000&&status!=previous){Console.WriteLine(status);lastPrint=now;previous=status;}
     }
     if(connected){bool alive;try{alive=!Process.GetProcessById((int)nativePid).HasExited;}catch(ArgumentException){alive=false;}if(!alive){Console.WriteLine("模拟器已退出，结束体验。");break;}}
     if(!connected&&now-began>90000){Console.WriteLine("90 秒内没有宿主握手；停止并恢复，未声称 FOV 已生效。");result=4;break;}
     if(state!=null&&now>=state.Heartbeat&&now-state.Heartbeat>20000){Console.WriteLine("宿主状态 20 秒未更新，停止并恢复。");result=5;break;}
     Thread.Sleep(200);
    }
    return result;
   }finally{
    if(channel!=null){channel.Armed=false;channel.Stop=true;channel.Write();}if(bridge!=null)bridge.Dispose();if(channel!=null)channel.Dispose();
    if(profileWritten){using(var lease=new FileStream(profile+".lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
     bool unchanged=Hash(File.Exists(profile)?File.ReadAllBytes(profile):null)==Hash(staged);if(unchanged){if(original==null)File.Delete(profile);else{string temp=profile+"."+Guid.NewGuid().ToString("N")+".tmp";File.WriteAllBytes(temp,original);File.Replace(temp,profile,null);}}Save(Path.Combine(run,"profile-journal.json"),new{path=profile,restored=unchanged,userEditsPreserved=!unchanged});
    }}
    // Keep the recovery locator until profile recovery actually completes.
    if(File.Exists(locator)){var current=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(locator));if(Convert.ToInt32(current["controllerPid"])==Process.GetCurrentProcess().Id)File.Delete(locator);}
   }
  }
  static int SelfTest(){ActionEvents.SelfTest();using(var c=new Channel()){
   if(c.view.Capacity!=256||c.view.ReadUInt32(0)!=0x43544635u||c.view.ReadUInt32(8)!=(uint)Process.GetCurrentProcess().Id)throw new Exception("Header ABI");
   c.Publish(new NativeSettings{enabled=1,offset_x=.073f,offset_y=-.073f,target_vertical_degrees=120,offset_z=-.3f});c.Armed=true;c.Write();
   if(c.view.ReadUInt64(40)!=1||c.view.ReadUInt32(28)!=1||c.view.ReadSingle(52)!=.073f||c.view.ReadSingle(56)!=-.073f||c.view.ReadSingle(12)!=-.3f||c.view.ReadSingle(60)!=120||c.view.ReadUInt32(4)!=2||(c.view.ReadInt32(24)&1)!=0)throw new Exception("Control ABI");
   c.view.Write(128,1);if(c.Read()!=null)throw new Exception("Torn snapshot accepted");c.view.Write(132,42u);c.view.Write(152,7UL);c.view.Write(160,7UL);c.view.Write(128,2);var s=c.Read();if(s==null||s.Pid!=42||s.Applied!=7||s.Restored!=7)throw new Exception("Status ABI");
  }Console.WriteLine("{\"passed\":4,\"scope\":\"controller mapping ABI and seqlock, not game\"}");return 0;}
 }
}
