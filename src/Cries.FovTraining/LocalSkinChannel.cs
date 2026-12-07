using System;using System.IO;using System.IO.MemoryMappedFiles;using System.Security.Cryptography;using System.Text;using System.Threading;
namespace Cries.FovTraining {
 internal sealed class LocalSkinChannel:IDisposable {
  internal const int PixelBytes=256*256*4,HeaderBytes=128;readonly MemoryMappedFile mapping;internal readonly MemoryMappedViewAccessor view;long sequence;ulong revision;bool disposed;
  internal LocalSkinChannel(string channel,bool supported){if(!supported)return;mapping=MemoryMappedFile.CreateNew(channel+"-local-skin",HeaderBytes+PixelBytes);view=mapping.CreateViewAccessor();view.Write(0,0x43534b50u);view.Write(4,1u);view.Write(8,(uint)System.Diagnostics.Process.GetCurrentProcess().Id);view.Write(12,(uint)PixelBytes);}
  static byte[] Digest(byte[] bytes){using(var h=SHA256.Create())return h.ComputeHash(bytes);}
  internal ulong Publish(LocalSkinData pack,ulong deadline){
   if(view==null||disposed||pack==null||pack.Rgba==null||pack.Rgba.Length!=PixelBytes||deadline==0||revision==ulong.MaxValue||sequence>int.MaxValue-4)throw new InvalidDataException("Local skin channel publication");
   byte[] hash=Digest(pack.Rgba),identity=Digest(Encoding.UTF8.GetBytes(pack.Id));revision++;
   view.Write(16,(uint)++sequence);Thread.MemoryBarrier();view.Write(20,0u);view.Write(24,0UL);view.Write(32,revision);view.Write(40,256u);view.Write(44,256u);view.Write(48,1024u);view.Write(52,(uint)PixelBytes);view.Write(56,1u);view.Write(60,0u);view.WriteArray(64,hash,0,32);view.WriteArray(96,identity,0,32);view.WriteArray(HeaderBytes,pack.Rgba,0,pack.Rgba.Length);view.Write(24,deadline);view.Write(20,1u);Thread.MemoryBarrier();view.Write(16,(uint)++sequence);return revision;
  }
  internal void Revoke(){if(view==null||disposed)return;view.Write(20,0u);Thread.MemoryBarrier();view.Write(24,0UL);}
  public void Dispose(){if(disposed)return;Revoke();disposed=true;if(view!=null)view.Dispose();if(mapping!=null)mapping.Dispose();}
 }
}
