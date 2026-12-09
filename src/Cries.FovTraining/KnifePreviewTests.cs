using System;using System.Diagnostics;using System.IO;using System.IO.MemoryMappedFiles;using System.Runtime.InteropServices;using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 internal static class KnifePreviewTests {
  static int checks;static void Check(bool value){checks++;if(!value)throw new Exception("Knife preview check "+checks);}
  [DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  static int Main(string[] args){try{if(args.Length!=2)return 2;string name=@"Local\CriesOwnedKnife-"+Guid.NewGuid().ToString("N");using(var channel=new KnifePreviewChannel(name,false)){channel.BindClient(1);Check(!channel.Active);bool failed=false;try{channel.Arm(GetTickCount64());}catch(InvalidOperationException){failed=true;}Check(failed);}
   using(var channel=new KnifePreviewChannel(name,true))using(var map=MemoryMappedFile.OpenExisting(name+"-knife-preview"))using(var view=map.CreateViewAccessor()){
    Check(view.ReadUInt32(0)==0x43564b50u&&view.ReadUInt32(4)==1&&view.ReadUInt32(8)==(uint)Process.GetCurrentProcess().Id&&view.ReadUInt32(12)==128&&view.ReadUInt64(16)==0);
    bool failed=false;try{channel.Arm(GetTickCount64());}catch(InvalidOperationException){failed=true;}Check(failed);channel.BindClient(Process.GetCurrentProcess().Id);ulong now=GetTickCount64();channel.Arm(now);Check(channel.Active&&view.ReadUInt64(16)==now+12500&&view.ReadUInt64(24)==1&&(view.ReadInt32(32)&1)==0&&view.ReadUInt32(36)==1);
    failed=false;try{channel.Arm(now);}catch(InvalidOperationException){failed=true;}Check(failed);
    var info=new ProcessStartInfo(args[0],"\""+name+"\" "+Process.GetCurrentProcess().Id){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true};
    using(var probe=Process.Start(info)){var ready=probe.StandardOutput.ReadLineAsync();Check(ready.Wait(5000)&&ready.Result=="ready");channel.Poll(args[1],GetTickCount64(),(uint)probe.Id);var record=new JavaScriptSerializer().DeserializeObject(File.ReadAllText(Path.Combine(args[1],"knife-preview-last.json"))) as System.Collections.Generic.Dictionary<string,object>;Check(Convert.ToInt32(record["replaced"])==1&&Convert.ToBoolean(record["active"]));channel.Revoke();Check(!channel.Active&&view.ReadUInt64(16)==0&&view.ReadUInt32(36)==0);Check(probe.WaitForExit(5000)&&probe.ExitCode==0);}
    channel.Arm(now);Check(view.ReadUInt64(24)==2);channel.Poll(args[1],now+12501,0);Check(!channel.Active&&view.ReadUInt64(16)==0);
   }
   using(var channel=new KnifePreviewChannel(name+"-cs",true,true))using(var map=MemoryMappedFile.OpenExisting(name+"-cs-knife-preview"))using(var view=map.CreateViewAccessor()){
    channel.BindClient(Process.GetCurrentProcess().Id);channel.Arm(GetTickCount64(),true);Check(view.ReadUInt32(4)==2&&view.ReadUInt32(44)==2);channel.Revoke();Check(!channel.Active&&view.ReadUInt64(16)==0);channel.Arm(GetTickCount64());Check(view.ReadUInt32(44)==1);channel.Revoke();
   }
   using(var channel=new KnifePreviewChannel(name+"-rigid",true)){channel.BindClient(1);bool rejected=false;try{channel.Arm(GetTickCount64(),true);}catch(InvalidOperationException){rejected=true;}Check(rejected&&!channel.Active);}
   using(var channel=new KnifePreviewChannel(name+"-long",true,true))using(var map=MemoryMappedFile.OpenExisting(name+"-long-knife-preview"))using(var view=map.CreateViewAccessor()){
    channel.BindClient(Process.GetCurrentProcess().Id);ulong now=GetTickCount64();channel.Arm(now,true,true);Check(channel.Active&&view.ReadUInt64(16)==now+60000&&view.ReadUInt32(44)==2);channel.Poll(args[1],now+12501,0);Check(channel.Active);channel.Poll(args[1],now+60000,0);Check(!channel.Active&&view.ReadUInt64(16)==0);
    bool failed=false;try{channel.Arm(ulong.MaxValue-100,true,true);}catch(InvalidOperationException){failed=true;}Check(failed&&!channel.Active);failed=false;try{channel.Arm(now,false,true);}catch(InvalidOperationException){failed=true;}Check(failed&&!channel.Active);
   }
   using(var channel=new KnifePreviewChannel(name+"-short-only",true)){channel.BindClient(1);bool failed=false;try{channel.Arm(GetTickCount64(),true,true);}catch(InvalidOperationException){failed=true;}Check(failed&&!channel.Active);}
   Console.WriteLine(new JavaScriptSerializer().Serialize(new{knifeManagedTransportChecks=checks,realNativeMapping=true,gameAccess=false}));return 0;
  }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
 }
}
