using System;using System.Diagnostics;using System.IO;using System.Runtime.InteropServices;using System.Threading;
namespace Cries.FovTraining {
 internal static class MeshCaptureTests {
  static int checks;[DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  static void Check(bool value){if(!value)throw new Exception("Mesh check "+checks);checks++;}
  static void Reject(byte[] h,byte[] p,uint owner,ulong request,ulong deadline){bool rejected=false;try{MeshCaptureWire.Parse(h,p,owner,request,deadline);}catch(InvalidDataException){rejected=true;}Check(rejected);}
  static int Main(string[] args){try{return Run(args);}catch(Exception e){Console.Error.WriteLine("Mesh channel checks failed: "+e.GetType().Name+": "+e.Message);return 1;}}
  static int Run(string[] args){
   if(args.Length==1&&args[0]=="--verify-failure-output")throw new InvalidOperationException("Owned fixture failure-path check");
   if(args.Length!=2)return 2;string channel=@"Local\CriesOwnedMesh-"+Guid.NewGuid().ToString("N");uint owner=(uint)Process.GetCurrentProcess().Id;
   using(var c=new MeshCaptureChannel(channel,true)){
    Check(c.view.ReadUInt64(16)==0);c.Arm(GetTickCount64());ulong deadline=c.view.ReadUInt64(16),request=c.view.ReadUInt64(24);Check(deadline>GetTickCount64()&&request==1);
    using(var p=Process.Start(new ProcessStartInfo(args[0],"\""+channel+"\" "+owner+" 1"){UseShellExecute=false,CreateNoWindow=true})){Check(p.WaitForExit(10000)&&p.ExitCode==0);}
    byte[] h=new byte[512],bytes=new byte[72];c.view.ReadArray(0,h,0,h.Length);c.view.ReadArray(512,bytes,0,bytes.Length);Check(c.view.ReadUInt32(32)==2);Check(MeshCaptureWire.Parse(h,bytes,owner,request,deadline)!=null);
    foreach(int at in new[]{0,4,8,12,16,24,32,36,40,56,60,64,200,204,212,216,220,224,228,248,260,292,368,372,376,388,392,396,400,404,408,412,504}){byte[] bad=(byte[])h.Clone();bad[at]^=0xff;Reject(bad,bytes,owner,request,deadline);}
    foreach(int at in new[]{48,160,168,176,184,188,196,232,240,256,288}){byte[] bad=(byte[])h.Clone();Array.Clear(bad,at,at==48||at==160||at==168||at==176||at==232||at==240?8:4);Reject(bad,bytes,owner,request,deadline);}
    foreach(int at in new[]{268,300}){byte[] bad=(byte[])h.Clone();Array.Copy(BitConverter.GetBytes(257u),0,bad,at,4);Reject(bad,bytes,owner,request,deadline);}
    byte[] corrupt=(byte[])bytes.Clone();corrupt[0]^=1;Reject(h,corrupt,owner,request,deadline);Reject(h,new byte[0],owner,request,deadline);
    Directory.CreateDirectory(args[1]);c.Poll(args[1],GetTickCount64());Check(c.view.ReadUInt64(16)==deadline&&c.view.ReadUInt32(392)==2&&File.Exists(Path.Combine(args[1],"mesh-capture-last.json")));
    // The same committed sequence is never consumed twice. Native refuses overwrite until ACK.
    c.Poll(args[1],GetTickCount64());Check(c.view.ReadUInt32(392)==2);
    for(int part=2;part<=8;part++){
     using(var p=Process.Start(new ProcessStartInfo(args[0],"\""+channel+"\" "+owner+" "+part){UseShellExecute=false,CreateNoWindow=true})){Check(p.WaitForExit(10000)&&p.ExitCode==0);}
     Check(c.view.ReadUInt32(32)==part*2);c.Poll(args[1],GetTickCount64());Check(c.view.ReadUInt32(392)==part*2);
    }
    Check(c.view.ReadUInt64(16)==0&&File.ReadAllText(Path.Combine(args[1],"mesh-capture-last.json")).Contains("captured-parts"));
    byte[] badMatrix=(byte[])h.Clone();Array.Copy(BitConverter.GetBytes(float.NaN),0,badMatrix,416,4);Reject(badMatrix,bytes,owner,request,deadline);
    c.Arm(GetTickCount64());deadline=c.view.ReadUInt64(16);Check(c.view.ReadUInt64(24)==2);
    using(var p=Process.Start(new ProcessStartInfo(args[0],"\""+channel+"\" "+owner+" 1"){UseShellExecute=false,CreateNoWindow=true})){Check(p.WaitForExit(10000)&&p.ExitCode==0);}
    c.Poll(args[1],GetTickCount64());Check(c.view.ReadUInt64(16)==deadline);c.Poll(args[1],deadline);Check(c.view.ReadUInt64(16)==0&&File.ReadAllText(Path.Combine(args[1],"mesh-capture-last.json")).Contains("captured-parts"));
    c.Arm(GetTickCount64());
    using(var p=Process.Start(new ProcessStartInfo(args[0],"\""+channel+"\" "+owner+" 3"){UseShellExecute=false,CreateNoWindow=true})){Check(p.WaitForExit(10000)&&p.ExitCode==0);}
    c.Poll(args[1],GetTickCount64());Check(c.view.ReadUInt64(16)==0&&File.ReadAllText(Path.Combine(args[1],"mesh-capture-last.json")).Contains("rejected"));
    c.Arm(GetTickCount64());deadline=c.view.ReadUInt64(16);Check(c.view.ReadUInt64(24)==4);c.Poll(args[1],deadline);Check(c.view.ReadUInt64(16)==0);Check(File.ReadAllText(Path.Combine(args[1],"mesh-capture-last.json")).Contains("expired-without-qualified-primitive"));
   }
   using(var unsupported=new MeshCaptureChannel(channel,false)){Check(unsupported.view==null);unsupported.Poll(args[1],GetTickCount64());}
   Console.WriteLine("{\"checks\":"+checks+",\"managedNativeMeshTransport\":true,\"gameCapture\":false}");return 0;
  }
 }
}
