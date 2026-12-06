using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Security.Cryptography;
using System.Threading;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 sealed class LiveCatalog:IDisposable {
  readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;readonly string project,path;string previous;internal string Status="Default";
  internal LiveCatalog(string channel,string root){project=Path.GetFullPath(root);path=Path.Combine(project,@"profiles\viewmodel\reviewed-source-variants.json");mapping=MemoryMappedFile.CreateNew(channel+"-catalog",8192);view=mapping.CreateViewAccessor();view.Write(0,0x43565043u);view.Write(4,2u);view.Write(8,(uint)System.Diagnostics.Process.GetCurrentProcess().Id);Refresh();}
  static byte[] Digest(object value){string text=value as string;if(text==null||!System.Text.RegularExpressions.Regex.IsMatch(text,"^[a-fA-F0-9]{64}$")||text==new string('0',64))throw new InvalidDataException("Exact nonzero source hash required");byte[] bytes=new byte[32];for(int i=0;i<32;i++)bytes[i]=Convert.ToByte(text.Substring(i*2,2),16);return bytes;}
  internal void Refresh(){
   byte[] payload=new byte[0];string key;var entries=new List<byte[]>();
   try{
    if(!File.Exists(path)){key="missing";Status="Default";}
    else{
     var info=new FileInfo(path);if(info.Length>65536)throw new InvalidDataException("Catalog too large");payload=File.ReadAllBytes(path);using(var hash=SHA256.Create())key=BitConverter.ToString(hash.ComputeHash(payload));if(key==previous)return;
     var doc=new JavaScriptSerializer().DeserializeObject(new System.Text.UTF8Encoding(false,true).GetString(payload).TrimStart('\ufeff')) as Dictionary<string,object>;
     if(doc==null||!Equals(doc["Schema"],1)||!Equals(doc["Instance"],"Android_1")||!Equals(doc["Package"],"com.axlebolt.standoff2"))throw new InvalidDataException("Catalog target/schema mismatch");
     var values=doc["Entries"] as object[];if(values==null||values.Length>62)throw new InvalidDataException("At most62 reviewed variants");var seen=new HashSet<string>();
     foreach(object raw in values){var e=raw as Dictionary<string,object>;if(e==null||!Equals(e["Reviewed"],true))throw new InvalidDataException("Unreviewed source");byte[] vertex=Digest(e["Vertex"]),fragment=Digest(e["Fragment"]);string pair=BitConverter.ToString(vertex)+BitConverter.ToString(fragment);if(!seen.Add(pair))throw new InvalidDataException("Duplicate source pair");
      uint role=Equals(e["Role"],"weapon")?1u:Equals(e["Role"],"arms")?2u:0u;if(role==0)throw new InvalidDataException("Only gun/arms variants are supported");if(e.ContainsKey("AllowDepthMasked")){if(!(e["AllowDepthMasked"] is bool))throw new InvalidDataException("Boolean pass policy required");if((bool)e["AllowDepthMasked"])role|=256;}string evidence=e["Evidence"] as string;if(string.IsNullOrEmpty(evidence))throw new InvalidDataException("Review evidence required");string full=Path.GetFullPath(Path.Combine(project,evidence));if(!full.StartsWith(Path.Combine(project,"inspect")+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase)||!File.Exists(full))throw new InvalidDataException("Missing project inspection evidence");
      if(e.ContainsKey("AllowDepthLess")){if(!(e["AllowDepthLess"] is bool))throw new InvalidDataException("Boolean LESS policy required");if((bool)e["AllowDepthLess"])role|=512;}
      if(e.ContainsKey("AllowDepthOnly")){if(!(e["AllowDepthOnly"] is bool))throw new InvalidDataException("Boolean depth-only policy required");if((bool)e["AllowDepthOnly"])role|=1024;}
      byte[] entry=new byte[72];Buffer.BlockCopy(vertex,0,entry,0,32);Buffer.BlockCopy(fragment,0,entry,32,32);Buffer.BlockCopy(BitConverter.GetBytes(role),0,entry,64,4);entries.Add(entry);
     }Status="Reviewed";
    }
   }catch(Exception e){if(!(e is InvalidDataException)&&!(e is IOException)&&!(e is UnauthorizedAccessException)&&!(e is ArgumentException)&&!(e is InvalidOperationException)&&!(e is KeyNotFoundException)&&!(e is FormatException))throw;key="invalid";entries.Clear();Status="Invalid";}
   if(key==previous)return;int seq=view.ReadInt32(12);view.Write(12,seq+1);Thread.MemoryBarrier();view.Write(16,entries.Count);for(int i=0;i<entries.Count;i++)view.WriteArray(32+i*72,entries[i],0,72);Thread.MemoryBarrier();view.Write(12,seq+2);previous=key;
  }
  public void Dispose(){view.Dispose();mapping.Dispose();}
 }
}
