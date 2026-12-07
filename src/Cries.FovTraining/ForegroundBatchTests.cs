using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 static class ForegroundBatchTests {
  static int passed;static bool poseMode;static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
  [DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  static void Check(bool value,string name){if(!value)throw new Exception(name);passed++;}
  static void Put(byte[] b,int at,uint value){Buffer.BlockCopy(BitConverter.GetBytes(value),0,b,at,4);}
  static void Put(byte[] b,int at,ulong value){Buffer.BlockCopy(BitConverter.GetBytes(value),0,b,at,8);}
  static byte[] Header(){byte[] h=new byte[256];Put(h,0,0x43464742u);Put(h,4,1u);Put(h,8,11u);Put(h,12,12288u);Put(h,16,500UL);Put(h,24,9UL);Put(h,32,2u);Put(h,36,1u);Put(h,40,9UL);Put(h,48,500UL);Put(h,56,384u);Put(h,60,22u);Put(h,64,1UL);Put(h,72,2UL);Put(h,80,1UL);Put(h,88,10UL);Put(h,96,20UL);Put(h,104,21UL);Put(h,112,22UL);Put(h,120,100UL);Put(h,128,200UL);Put(h,136,2u);Put(h,144,192u);Put(h,148,1u);return h;}
  static byte[] Records(){byte[] data=new byte[384];for(int i=0;i<2;i++){int at=i*192;Put(data,at,(ulong)(21+i));Put(data,at+8,3UL);Put(data,at+16,4UL);Put(data,at+24,5u);Put(data,at+28,(uint)(i+1));Put(data,at+32,127u);Put(data,at+36,4u);Put(data,at+40,3u);Put(data,at+44,1u);Put(data,at+48,1u);for(int j=0;j<64;j++)data[at+56+j]=(byte)(j+1);for(int j=0;j<16;j++)Buffer.BlockCopy(BitConverter.GetBytes(j%5==0?1f:0f),0,data,at+120+j*4,4);Put(data,at+184,(ulong)(150+i));}return data;}
  static object Parse(byte[] h,byte[] d){return ForegroundBatchWire.Parse(h,d,11,22,9,500);}
  static void Refuse(byte[] h,byte[] d,string name){bool refused=false;try{Parse(h,d);}catch(InvalidDataException){refused=true;}Check(refused,name);}
  static Dictionary<string,object> Object(object value){return (Dictionary<string,object>)Json.DeserializeObject(Json.Serialize(value));}
  static void PoseTests(){
   byte[] h=Header(),old=Records(),data=new byte[928];Put(h,4,2u);Put(h,12,29696u);Put(h,56,928u);Put(h,144,464u);
   for(int i=0;i<2;i++){
    int at=i*464;Buffer.BlockCopy(old,i*192,data,at,192);int p=at+192;
    Put(data,p,1u);Put(data,p+8,1u);Put(data,p+12,2u);Put(data,p+16,3u);Put(data,p+20,5126u);Put(data,p+24,3u);Put(data,p+28,20u);Put(data,p+48,5123u);Put(data,p+256,8u);
    for(int j=0;j<16;j++)Buffer.BlockCopy(BitConverter.GetBytes(j%5==0?1f:0f),0,data,p+64+j*4,4);
    for(int j=0;j<8;j++){Put(data,p+128+j*4,(uint)j);Buffer.BlockCopy(BitConverter.GetBytes((float)j),0,data,p+160+j*12,4);}
   }
   var parsed=Object(Parse(h,data));var draws=(object[])parsed["draws"];Check((bool)((Dictionary<string,object>)((Dictionary<string,object>)draws[0])["pose"])["valid"],"pose parsed");
   foreach(int offset in new[]{0,12,16,20,24,28,256}){byte[] copy=(byte[])data.Clone();Put(copy,192+offset,0u);Refuse(h,copy,"pose field "+offset);}
   foreach(var change in new Action<byte[]>[]{d=>Put(d,196,8u),d=>Put(d,192,2u),d=>Put(d,192+48,666u),d=>Put(d,192+36,32u),d=>Put(d,192+260,1u),d=>Buffer.BlockCopy(BitConverter.GetBytes(float.NaN),0,d,192+160,4),d=>Buffer.BlockCopy(BitConverter.GetBytes(2f),0,d,192+124,4)}){byte[] copy=(byte[])data.Clone();change(copy);Refuse(h,copy,"invalid pose payload");}
   byte[] absent=(byte[])data.Clone();Array.Clear(absent,192,272);Check(Parse(h,absent)!=null,"unsampled pose allowed");Put(absent,196,4u);Check(Parse(h,absent)!=null,"explicit refusal allowed");Put(absent,200,1u);Refuse(h,absent,"refused pose partial data");
   byte[] unknown=(byte[])h.Clone();Put(unknown,4,3u);Refuse(unknown,data,"unknown pose schema");
  }
  static void WireTests(){
   var valid=Object(Parse(Header(),Records()));Check(Convert.ToInt32(valid["count"])==2,"valid cohort count");Check(!(bool)valid["actionEvidence"]&&!(bool)valid["completeFrameCoverage"]&&!(bool)valid["modelReplacementEnabled"],"no synthetic permissions");
   foreach(int at in new[]{0,4,8,12,16,24,32,36,40,48,56,60,64,72,80,88,96,104,112,128,136,144,148}){byte[] h=Header();for(int j=0;j<(at==16||at==24||at==40||at==48||at==64||at==72||at==80||at==88||at==96||at==104||at==112||at==128?8:4);j++)h[at+j]=0;Refuse(h,Records(),"header field "+at);}
   byte[] bad=Header();Put(bad,32,3u);Refuse(bad,Records(),"odd commit");bad=Header();Put(bad,128,500UL);Refuse(bad,Records(),"deadline end");bad=Header();bad[255]=1;Refuse(bad,Records(),"header reserved");
   foreach(int at in new[]{0,8,16,24,28,32,36,40,48}){byte[] d=Records();for(int j=0;j<(at==0||at==8||at==16?8:4);j++)d[at+j]=0;Refuse(Header(),d,"record field "+at);}
   byte[] bytes=Records();Put(bytes,44,2u);Refuse(Header(),bytes,"indexed");bytes=Records();Put(bytes,52,1u);Refuse(Header(),bytes,"record reserved");bytes=Records();Buffer.BlockCopy(BitConverter.GetBytes(float.NaN),0,bytes,120,4);Refuse(Header(),bytes,"finite matrix");
   bytes=Records();Put(bytes,192,21UL);Refuse(Header(),bytes,"draw duplicate");bytes=Records();Put(bytes,184,99UL);Refuse(Header(),bytes,"early record");bytes=Records();Put(bytes,376,149UL);Refuse(Header(),bytes,"record tick regressed");
   Refuse(Header(),new byte[383],"payload truncation");Refuse(null,Records(),"missing header");
  }
  static int Probe(string exe,string name,uint owner){
   var info=new ProcessStartInfo(exe,"\""+name+"\" "+owner){UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden,RedirectStandardOutput=true,RedirectStandardError=true};
   using(var p=Process.Start(info)){string output=p.StandardOutput.ReadToEnd(),error=p.StandardError.ReadToEnd();if(!p.WaitForExit(5000)||p.ExitCode!=0)throw new Exception("Owned native writer failed: "+output+error);return p.Id;}
  }
  static void Transport(string probe,string output){
   string name="Local\\CriesOwnedForeground-"+Guid.NewGuid().ToString("N");
   using(var channel=new ForegroundBatchChannel(name,true,poseMode))using(var shared=MemoryMappedFile.OpenExisting(name+"-foreground"))using(var view=shared.CreateViewAccessor()){
    Check(!channel.Active&&view.ReadUInt64(16)==0,"default lease off");Probe(probe,name,(uint)Process.GetCurrentProcess().Id);Check(view.ReadUInt32(32)==0,"dormant native path writes no records");ulong now=GetTickCount64();channel.Arm(now);Check(channel.Active&&view.ReadUInt64(16)-now==12500,"bounded lease");
    uint native=(uint)Probe(probe,name,(uint)Process.GetCurrentProcess().Id);Check(view.ReadUInt32(32)==2,"unacknowledged batch never overwritten");
    channel.Poll(output,GetTickCount64(),native);Check(view.ReadUInt32(152)==2,"ACK after parse and persistence");
    var status=(Dictionary<string,object>)Json.DeserializeObject(File.ReadAllText(Path.Combine(output,"foreground-batch-last.json")));Check(Convert.ToInt32(status["cohorts"])==1,"one committed cohort");
    string directory=(string)status["directory"];var data=(Dictionary<string,object>)Json.DeserializeObject(File.ReadAllText(Directory.GetFiles(directory,"cohort-*.json")[0]));Check(Convert.ToInt32(data["count"])==1&&!(bool)data["actionEvidence"],"native-to-managed record");
    if(poseMode){var draws=(object[])data["draws"];Check((bool)((Dictionary<string,object>)((Dictionary<string,object>)draws[0])["pose"])["valid"],"native pose transport");}
    channel.Poll(output,now+12501,native);Check(!channel.Active&&view.ReadUInt64(16)==0,"expiry revokes lease");
   }
   name="Local\\CriesOwnedForeground-"+Guid.NewGuid().ToString("N");
   using(var channel=new ForegroundBatchChannel(name,true,poseMode))using(var shared=MemoryMappedFile.OpenExisting(name+"-foreground"))using(var view=shared.CreateViewAccessor()){
    channel.Arm(GetTickCount64());Probe(probe,name,(uint)Process.GetCurrentProcess().Id+1);Check(view.ReadUInt32(32)==0,"wrong mapping owner refused");channel.Revoke();
   }
   using(var unsupported=new ForegroundBatchChannel(name,false)){Check(!unsupported.Active,"unsupported dormant");bool refused=false;try{unsupported.Arm(GetTickCount64());}catch(InvalidOperationException){refused=true;}Check(refused,"unsupported cannot arm");}
  }
  public static int Main(string[] args){try{if(args.Length!=2&&args.Length!=3)return 2;poseMode=args.Length==3&&args[2]=="poses";Directory.CreateDirectory(args[1]);WireTests();PoseTests();Transport(args[0],args[1]);Console.WriteLine(Json.Serialize(new{passed=passed,poseTransport=poseMode,scope="Owned foreground protocol, rejection and native MMF/ACK transport; no game admission"}));return 0;}catch(Exception e){Console.Error.WriteLine(e);return 1;}}
 }
}
