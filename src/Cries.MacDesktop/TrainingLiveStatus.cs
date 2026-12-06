using System;
#if CRIES_FOV_TRAINING
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Threading;
#endif
namespace Cries.Desktop {
 // Data for the already-approved existing viewmodel footer, no new UI surface.
 internal static class TrainingLiveStatus {
#if CRIES_FOV_TRAINING
  [DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  static int verifiedController;static string verifiedName;
  static string Inspect(out bool available){
#if CRIES_RELEASE_VIEWMODEL
   const string variable="CRIES_VIEWMODEL_CHANNEL",pattern=@"^Local\\CriesViewmodel-[a-f0-9]{32}$",actor="Cries.Viewmodel.Runtime.exe";const uint schema=3;
#else
   const string variable="CRIES_FOV_TRAINING_CHANNEL",pattern=@"^Local\\CriesFovTraining-[a-f0-9]{32}$",actor="Cries.FovTraining.exe";const uint schema=2;
#endif
   available=false;string name=Environment.GetEnvironmentVariable(variable);
   if(string.IsNullOrEmpty(name)||!System.Text.RegularExpressions.Regex.IsMatch(name,pattern))return "当前版本仅保存参数，尚不改变游戏视角";
   try{using(var map=MemoryMappedFile.OpenExisting(name,MemoryMappedFileRights.Read))using(var v=map.CreateViewAccessor(0,256,MemoryMappedFileAccess.Read)){
    if(v.ReadUInt32(0)!=0x43544635u||v.ReadUInt32(4)!=schema)return "渲染宿主未连接";int owner=(int)v.ReadUInt32(8);
    using(var process=Process.GetProcessById(owner)){
     if(process.HasExited)return "体验控制端已退出";
     if(verifiedController!=owner||verifiedName!=name){string file=process.MainModule.FileName;if(Path.GetFileName(file)!=actor)return "渲染控制端身份不匹配";using(var h=SHA256.Create())using(var f=File.OpenRead(file))if(BitConverter.ToString(h.ComputeHash(f)).Replace("-","")!=TrainingPreviewTrust.ControllerSha256)return "渲染控制端版本不匹配";verifiedController=owner;verifiedName=name;}
    }
    for(int i=0;i<3;i++){
     int a=v.ReadInt32(128);if(a<=0||(a&1)!=0)continue;Thread.MemoryBarrier();uint pid=v.ReadUInt32(132),flags=v.ReadUInt32(144);ulong heartbeat=v.ReadUInt64(136),applied=v.ReadUInt64(152),restored=v.ReadUInt64(160),requested=v.ReadUInt64(176),revision=v.ReadUInt64(184);Thread.MemoryBarrier();if(a!=v.ReadInt32(128))continue;
     ulong now=GetTickCount64();if(heartbeat>now||now-heartbeat>2000)return "渲染宿主等待新画面";
#if CRIES_RELEASE_VIEWMODEL
     if((flags&16)!=0)return "渲染恢复异常 · 正在正常关闭实例";
     if((flags&8)!=0)return "当前渲染通道不兼容 · 已恢复原始显示";
#else
     if((flags&8)!=0)return "体验宿主已停止，等待恢复";
#endif
     if((flags&3)!=3)return "渲染宿主尚未通过接线检查";
     using(var native=Process.GetProcessById((int)pid))if(native.HasExited||!string.Equals(native.MainModule.FileName,@"C:\Program Files\BlueStacks_bgp64\HD-Player.exe",StringComparison.OrdinalIgnoreCase))return "体验宿主身份不匹配";
     if((flags&4)==0){
#if CRIES_RELEASE_VIEWMODEL
      return "枪械视角未应用 · 等待有效参数";
#else
      return "训练预览已暂停 · 回到体验窗口按 Enter 启用";
#endif
     }
     available=applied>0&&applied==restored&&revision==requested;
#if CRIES_RELEASE_VIEWMODEL
     return available?"枪械视角已生效 · 保存后实时同步":"枪械视角已启用 · 等待兼容的第一人称绘制";
#else
     return available?"训练场预览已生效 · 保存后实时同步":"训练预览已启用 · 等待匹配的枪械绘制";
#endif
    }return "体验宿主等待完整状态";
   }}catch(Exception e){if(!(e is IOException)&&!(e is UnauthorizedAccessException)&&!(e is ArgumentException)&&!(e is InvalidOperationException)&&!(e is System.ComponentModel.Win32Exception))throw;return "体验宿主未连接";}
  }
  public static bool Available {get{bool a;Inspect(out a);return a;}}
  public static string Status {get{bool a;return Inspect(out a);}}
#else
  public static bool Available {get{return false;}}
  public static string Status {get{return "当前版本仅保存参数，尚不改变游戏视角";}}
#endif
 }
}
