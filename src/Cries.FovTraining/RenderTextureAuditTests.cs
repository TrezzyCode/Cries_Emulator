using System;using System.IO;using System.IO.MemoryMappedFiles;using System.Linq;using System.Web.Script.Serialization;
namespace Cries.FovTraining {
class RenderTextureAuditTests {
 static int checks;static void Check(bool v,string message){if(!v)throw new Exception(message);checks++;}
 static void Record(ProgramAudit audit,long serial,uint length,uint width,uint height,uint bytes){
  var v=audit.view;long o=64+(serial-1)%256*65664;v.Write(o,0L);v.Write(o+16,8u);v.Write(o+20,23u);v.Write(o+36,length);
  uint[] h={1,23,99,0,16,8,0,16,8,width,height,0x8058,bytes,0,1,0};v.WriteArray(o+128,h,0,h.Length);byte[] digest=Enumerable.Repeat((byte)0xaa,32).ToArray();v.WriteArray(o+192,digest,0,32);byte[] pixels={1,2,3,4,5,6,7,8};v.WriteArray(o+224,pixels,0,8);v.Write(o,serial);v.Write(24,serial);
 }
 static int Main(){try{
  string channel="Local\\CriesOwnedTexture-"+Guid.NewGuid().ToString("N"),folder=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"audit-"+Guid.NewGuid().ToString("N"));
  using(var audit=new ProgramAudit(channel)){
   Check(audit.view.ReadUInt64(40)==0&&audit.view.ReadUInt64(48)==0,"capture and trim are disabled by default");audit.BeginTextureCapture(12345);Check(audit.view.ReadUInt64(40)==12345,"explicit capture publishes its expiry");audit.BeginTextureCapture(0);Check(audit.view.ReadUInt64(40)==0,"capture can immediately revoke");audit.BeginTrimPreview(23456);Check(audit.view.ReadUInt64(48)==23456,"trim has a separate explicit expiry");audit.BeginTrimPreview(0);
   Record(audit,1,104,2,1,8);audit.Drain(folder);string preview=Directory.GetFiles(folder,"*.rgba").Single();Check(File.ReadAllBytes(preview).SequenceEqual(new byte[]{1,2,3,4,5,6,7,8}),"exact private RGBA bytes saved");
   Check(File.ReadAllText(Path.Combine(folder,"program-events.jsonl")).Contains("sampledMipSha256"),"texture preview retains its material identity and mip metadata");
   Record(audit,2,95,2,1,8);audit.Drain(folder);Record(audit,3,104,uint.MaxValue,1,8);audit.Drain(folder);Record(audit,4,104,2,1,4);audit.Drain(folder);
   var summary=new JavaScriptSerializer().DeserializeObject(File.ReadAllText(Path.Combine(folder,"summary.json"))) as System.Collections.Generic.Dictionary<string,object>;
   Check(Convert.ToInt32(summary["lost"])==3&&Convert.ToInt32(summary["texturePreviews"])==1,"malformed texture sizes are rejected without additional image writes");Check(Directory.GetFiles(folder,"*.rgba").Length==1,"invalid metadata cannot create extra files");
   long row=64+4*65664;audit.view.Write(row+16,9u);audit.view.Write(row+36,64u);audit.view.Write(row+168,7UL);audit.view.Write(row,5L);audit.view.Write(24,5L);audit.Drain(folder);Check(File.ReadAllText(Path.Combine(folder,"summary.json")).Contains("\"drawsZeroed\":7"),"native trim counters decode independently from FOV and texture records");
   row=64+5*65664;byte[] cause=System.Text.Encoding.UTF8.GetBytes("glTexSubImage2D");audit.view.Write(row+16,10u);audit.view.Write(row+36,(uint)cause.Length);audit.view.WriteArray(row+128,cause,0,cause.Length);audit.view.Write(row,6L);audit.view.Write(24,6L);audit.Drain(folder);Check(File.ReadAllText(Path.Combine(folder,"summary.json")).Contains("glTexSubImage2D"),"resource invalidation reports its actual API cause");
   row=64+6*65664;audit.view.Write(row+16,9u);audit.view.Write(row+36,104u);audit.view.Write(row+192,11UL);audit.view.Write(row+200,9UL);audit.view.Write(row+208,2UL);audit.view.Write(row+216,0x1234567887654321UL);audit.view.Write(row+224,71u);audit.view.Write(row+228,1u);audit.view.Write(row,7L);audit.view.Write(24,7L);audit.Drain(folder);
   var copySummary=new JavaScriptSerializer().DeserializeObject(File.ReadAllText(Path.Combine(folder,"summary.json"))) as System.Collections.Generic.Dictionary<string,object>;var trim=copySummary["trimPreview"] as System.Collections.Generic.Dictionary<string,object>;
   Check(Convert.ToUInt64(trim["copyChecks"])==11&&Convert.ToUInt64(trim["unrelatedCopies"])==9&&Convert.ToUInt64(trim["copyRevocations"])==2,"extended copy counters decode");Check(Convert.ToUInt64(trim["copyGroup"])==0x1234567887654321UL&&Convert.ToUInt32(trim["copyDestination"])==71&&Convert.ToUInt32(trim["copyKnown"])==1,"copy group and destination retain all bits");
   row=64+7*65664;audit.view.Write(row+16,9u);audit.view.Write(row+36,103u);audit.view.Write(row,8L);audit.view.Write(24,8L);audit.Drain(folder);Check(File.ReadAllText(Path.Combine(folder,"summary.json")).Contains("\"lost\":4"),"partial copy payload refused");
   row=64+8*65664;audit.view.Write(row+16,9u);audit.view.Write(row+36,144u);audit.view.Write(row+232,41UL);audit.view.Write(row+240,40UL);audit.view.Write(row+248,1UL);audit.view.Write(row+256,0x8765432112345678UL);audit.view.Write(row+264,91u);audit.view.Write(row+268,1u);audit.view.Write(row,9L);audit.view.Write(24,9L);audit.Drain(folder);
   var parameterSummary=new JavaScriptSerializer().DeserializeObject(File.ReadAllText(Path.Combine(folder,"summary.json"))) as System.Collections.Generic.Dictionary<string,object>;var parameterInfo=parameterSummary["trimPreview"] as System.Collections.Generic.Dictionary<string,object>;
   Check(Convert.ToUInt64(parameterInfo["parameterChecks"])==41&&Convert.ToUInt64(parameterInfo["unrelatedParameters"])==40&&Convert.ToUInt64(parameterInfo["parameterRevocations"])==1,"parameter counters decode independently");Check(Convert.ToUInt64(parameterInfo["parameterGroup"])==0x8765432112345678UL&&Convert.ToUInt32(parameterInfo["parameterDestination"])==91&&Convert.ToUInt32(parameterInfo["parameterKnown"])==1,"parameter group and destination retain all bits");
   row=64+9*65664;audit.view.Write(row+16,9u);audit.view.Write(row+36,143u);audit.view.Write(row,10L);audit.view.Write(24,10L);audit.Drain(folder);Check(File.ReadAllText(Path.Combine(folder,"summary.json")).Contains("\"lost\":5"),"partial parameter payload refused");
   using(var other=MemoryMappedFile.OpenExisting(channel+"-programs"))using(var view=other.CreateViewAccessor()){audit.BeginTextureCapture(9999);audit.BeginTrimPreview(9999);audit.Dispose();Check(view.ReadUInt64(40)==0&&view.ReadUInt64(48)==0,"dispose revokes capture and trim leases");}
  }
  Console.WriteLine("{\"passed\":"+checks+",\"scope\":\"Owned texture diagnostic transport, bounded payloads and explicit capture lease; no game filtering\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
}
