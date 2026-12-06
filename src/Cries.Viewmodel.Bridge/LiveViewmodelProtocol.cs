using System;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Threading;
namespace Cries.Live {
 public struct LiveValues {
  public uint Flags;public float X,Y,Fov,Z;
  public bool Valid {get{return (Flags==0||Flags==1||Flags==3)&&Finite(X)&&Finite(Y)&&Finite(Z)&&Finite(Fov)&&Math.Abs(X)<=1&&Math.Abs(Y)<=1&&Math.Abs(Z)<=1&&(Fov==0||Fov>=35&&Fov<=120);}}
  static bool Finite(float n){return !float.IsNaN(n)&&!float.IsInfinity(n);}
  public bool Same(LiveValues v){return Flags==v.Flags&&X==v.X&&Y==v.Y&&Fov==v.Fov&&Z==v.Z;}
 }
 public sealed class LiveRequest {public uint Action,Pid;public ulong Birth,Revision,Until;public LiveValues Value;}
 public static class LiveWire {
  public const uint Magic=0x43564c31;public const int Bytes=256;
  [DllImport("kernel32.dll")]public static extern ulong GetTickCount64();
  public static void Write(MemoryMappedViewAccessor v,LiveRequest r){int seq=v.ReadInt32(32);if(seq<0||seq>int.MaxValue-4)throw new InvalidOperationException("Live request sequence exhausted");v.Write(32,(seq|1));Thread.MemoryBarrier();v.Write(36,r.Action);v.Write(40,r.Pid);v.Write(48,r.Birth);v.Write(56,r.Revision);v.Write(64,r.Until);v.Write(72,r.Value.Flags);v.Write(76,r.Value.X);v.Write(80,r.Value.Y);v.Write(84,r.Value.Fov);v.Write(88,r.Value.Z);Thread.MemoryBarrier();v.Write(32,(seq+2)&~1);}
  public static LiveRequest Read(MemoryMappedViewAccessor v){for(int i=0;i<3;i++){int seq=v.ReadInt32(32);if(seq<=0||(seq&1)!=0)continue;Thread.MemoryBarrier();var r=new LiveRequest{Action=v.ReadUInt32(36),Pid=v.ReadUInt32(40),Birth=v.ReadUInt64(48),Revision=v.ReadUInt64(56),Until=v.ReadUInt64(64),Value=new LiveValues{Flags=v.ReadUInt32(72),X=v.ReadSingle(76),Y=v.ReadSingle(80),Fov=v.ReadSingle(84),Z=v.ReadSingle(88)}};Thread.MemoryBarrier();if(seq==v.ReadInt32(32))return r;}return null;}
  public static bool Accept(LiveRequest r,uint pid,ulong birth,ulong now){return r!=null&&r.Pid==pid&&r.Birth==birth&&r.Revision>0&&r.Action>=1&&r.Action<=3&&r.Until>now&&r.Until-now<=2000&&r.Value.Valid;}
 }
}
