using System;
using System.Globalization;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Threading;
namespace Cries.FovTraining {
 // Optional diagnostics only. The 256-byte permission/status channel is unchanged.
 sealed class ActionEvents:IDisposable {
  readonly MemoryMappedFile mapping;readonly MemoryMappedViewAccessor view;
  ulong consumed;internal ulong Dropped;StreamWriter output;
  internal ActionEvents(string name){mapping=MemoryMappedFile.CreateNew(name+"-events",64+1024*128);view=mapping.CreateViewAccessor();view.Write(0,0x43544645u);view.Write(4,1u);view.Write(8,(uint)System.Diagnostics.Process.GetCurrentProcess().Id);view.Write(12,128u);view.Write(16,1024u);}
  internal void Begin(ulong deadline){int seq=view.ReadInt32(20);view.Write(20,seq+1);Thread.MemoryBarrier();view.Write(32,Math.Min(deadline,Channel.GetTickCount64()+12000));Thread.MemoryBarrier();view.Write(20,seq+2);}
  internal void Drain(string path){
   ulong written=view.ReadUInt64(40);if(written<consumed)throw new IOException("Action event sequence regressed");
   if(written-consumed>1024){Dropped+=written-consumed-1024;consumed=written-1024;}
   while(consumed<written){ulong expected=consumed+1;long at=64+(long)((expected-1)%1024)*128;ulong first=view.ReadUInt64(at);if(first!=expected)break;Thread.MemoryBarrier();
    byte[] row=new byte[120];view.ReadArray(at+8,row,0,row.Length);Thread.MemoryBarrier();if(view.ReadUInt64(at)!=first)break;
    if(output==null){output=new StreamWriter(path,false,new System.Text.UTF8Encoding(false));output.WriteLine("sequence,tick,revision,scene,reset,draw,kind,program,role,reason,flags,applied,restored,applyReason,ratioX,ratioY,centerDistanceSquared,basisDifference,context");}
    object[] values={expected,BitConverter.ToUInt64(row,0),BitConverter.ToUInt64(row,8),BitConverter.ToUInt64(row,16),BitConverter.ToUInt64(row,24),BitConverter.ToUInt64(row,32),BitConverter.ToUInt32(row,40),BitConverter.ToUInt32(row,44),BitConverter.ToUInt32(row,48),BitConverter.ToUInt32(row,52),BitConverter.ToUInt32(row,56),BitConverter.ToUInt32(row,60),BitConverter.ToUInt32(row,64),BitConverter.ToUInt32(row,68),BitConverter.ToDouble(row,72),BitConverter.ToDouble(row,80),BitConverter.ToDouble(row,88),BitConverter.ToDouble(row,96),BitConverter.ToUInt64(row,104)};
    string[] text=new string[values.Length];for(int i=0;i<values.Length;i++)text[i]=values[i] is double?((double)values[i]).ToString("R",CultureInfo.InvariantCulture):Convert.ToString(values[i],CultureInfo.InvariantCulture);output.WriteLine(string.Join(",",text));consumed=expected;
   }if(output!=null)output.Flush();
  }
  public void Dispose(){if(output!=null)output.Dispose();view.Dispose();mapping.Dispose();}
  internal static void SelfTest(){
   string name="Local\\CriesFovTraining-test-"+Guid.NewGuid().ToString("N"),path=Path.Combine(Path.GetTempPath(),"cries-action-test-"+Guid.NewGuid().ToString("N")+".csv");
   try{using(var events=new ActionEvents(name))using(var shared=MemoryMappedFile.OpenExisting(name+"-events"))using(var raw=shared.CreateViewAccessor()){
    if(raw.Capacity<64+1024*128||raw.ReadUInt32(0)!=0x43544645||raw.ReadUInt32(12)!=128||raw.ReadUInt32(16)!=1024)throw new Exception("Action mapping ABI");events.Begin(Channel.GetTickCount64()+900000);if(raw.ReadUInt64(32)<=Channel.GetTickCount64()||(raw.ReadInt32(20)&1)!=0)throw new Exception("Action capture lease");
    raw.Write(40,1UL);events.Drain(path);if(File.Exists(path))throw new Exception("Uncommitted action record accepted");
    raw.Write(72,1234UL);raw.Write(80,7UL);raw.Write(112,1u);raw.Write(116,143u);raw.Write(124,8u);raw.Write(144,1.5862566);raw.Write(168,.04);raw.Write(64,1UL);events.Drain(path);
    string content;using(var input=new StreamReader(new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite)))content=input.ReadToEnd();string[] lines=content.TrimEnd().Split('\n');if(lines.Length!=2||!lines[1].Contains(",1,143,0,8,")||!lines[1].Contains(",1.5862566,")||!lines[1].Contains(",0.04,"))throw new Exception("Action diagnostic payload");
    raw.Write(40,1026UL);events.Drain(path);if(events.Dropped!=1)throw new Exception("Action ring overflow not reported");
   }}finally{if(File.Exists(path))File.Delete(path);}
  }
 }
}
