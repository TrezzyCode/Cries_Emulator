using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace Cries.Desktop {
 internal sealed class ViewmodelValues {
  public bool Enabled=false,OriginalProjection=true,LeftHand=false;
  public string HandShortcut="";
  // Normalized clip offsets. UI relative units are this value multiplied by 100.
  public double OffsetX=0,OffsetY=0,OffsetZ=0;
  public double? VerticalDegrees=null;
  public ViewmodelValues Copy(){return new ViewmodelValues{Enabled=Enabled,OriginalProjection=OriginalProjection,LeftHand=LeftHand,HandShortcut=HandShortcut,OffsetX=OffsetX,OffsetY=OffsetY,OffsetZ=OffsetZ,VerticalDegrees=VerticalDegrees};}
  public static bool Finite(double n){return !double.IsNaN(n)&&!double.IsInfinity(n);}
  public void Validate(){
   if(HandShortcut==null||HandShortcut.Length>64)throw new ArgumentException("换手快捷键无效");
   if(!Finite(OffsetX)||!Finite(OffsetY)||Math.Abs(OffsetX)>1||Math.Abs(OffsetY)>1)throw new ArgumentException("X/Y 偏移量应在 -100 至 100 之间");
   if(!Finite(OffsetZ)||Math.Abs(OffsetZ)>1)throw new ArgumentException("Z 偏移量应在 -10 至 10 之间");
   if(VerticalDegrees.HasValue&&(!Finite(VerticalDegrees.Value)||VerticalDegrees.Value<35||VerticalDegrees.Value>120))throw new ArgumentException("枪械 FOV 应在 35° 至 120° 之间");
   if(!OriginalProjection&&!VerticalDegrees.HasValue)throw new ArgumentException("请输入枪械 FOV，或选择保留原始投影");
  }
  public bool Same(ViewmodelValues other){return other!=null&&Enabled==other.Enabled&&OriginalProjection==other.OriginalProjection&&LeftHand==other.LeftHand&&HandShortcut==other.HandShortcut&&OffsetX==other.OffsetX&&OffsetY==other.OffsetY&&OffsetZ==other.OffsetZ&&VerticalDegrees==other.VerticalDegrees;}
  public double NativeVerticalDegrees {get{return OriginalProjection?0:VerticalDegrees.Value;}}
 }
 internal sealed class ViewmodelEnvelope {
  public int Schema=2;
  public string Instance,Package;
  public ViewmodelValues Values;
 }
 // Explicitly unavailable until a real renderer adapter is implemented and accepted.
 // No saved preference, local status file or DLL presence can mark this connected.
 internal static class ViewmodelRuntime {
  public static bool Available {get{return TrainingLiveStatus.Available;}}
  public static string Status {get{return TrainingLiveStatus.Status;}}
 }
 internal sealed class ViewmodelDocument {
  readonly string path,instance,package;
  byte[] baseline;
  ViewmodelValues committed;
  public ViewmodelValues Values {get{return committed.Copy();}}
  public string PathName {get{return path;}}
  public static string Location(string project,string vm,string app){
   foreach(string value in new[]{vm,app})if(string.IsNullOrWhiteSpace(value)||value=="."||value==".."||System.Text.RegularExpressions.Regex.IsMatch(value,@"[^A-Za-z0-9_.-]"))throw new ArgumentException("实例或应用标识无效");
   return Path.Combine(project,"profiles","viewmodel",vm,app+".json");
  }
  public ViewmodelDocument(string file,string vm,string app){path=Path.GetFullPath(file);instance=vm;package=app;
   if(!File.Exists(path)){committed=new ViewmodelValues();return;}
   if(new FileInfo(path).Length>65536)throw new IOException("视角配置过大");
   baseline=File.ReadAllBytes(path);
   var envelope=new JavaScriptSerializer().Deserialize<ViewmodelEnvelope>(new UTF8Encoding(false,true).GetString(baseline));
   if(envelope==null||(envelope.Schema!=1&&envelope.Schema!=2)||envelope.Instance!=instance||envelope.Package!=package||envelope.Values==null)throw new IOException("视角配置版本或目标不匹配");
   envelope.Values.Validate();committed=envelope.Values.Copy();
  }
  static string Hash(byte[] bytes){if(bytes==null)return null;using(var sha=SHA256.Create())return Convert.ToBase64String(sha.ComputeHash(bytes));}
  byte[] ReadCurrent(){return File.Exists(path)?File.ReadAllBytes(path):null;}
  public void Save(ViewmodelValues value,Action otherCommit){
   value.Validate();if(Hash(ReadCurrent())!=Hash(baseline))throw new IOException("视角参数已被其他操作更改，请重新打开设置");
   if(value.Same(committed)){if(otherCommit!=null)otherCommit();return;}
   string parent=Path.GetDirectoryName(path);Directory.CreateDirectory(parent);
   // Cooperating writers serialize before the final conflict check/atomic replace.
   using(var lease=new FileStream(path+".lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
    if(Hash(ReadCurrent())!=Hash(baseline))throw new IOException("视角参数已被其他操作更改，请重新打开设置");
    var payload=new UTF8Encoding(false).GetBytes(new JavaScriptSerializer().Serialize(new ViewmodelEnvelope{Instance=instance,Package=package,Values=value.Copy()}));
    string stage=path+"."+Guid.NewGuid().ToString("N")+".tmp";bool installed=false;
    try{
     using(var output=new FileStream(stage,FileMode.CreateNew,FileAccess.Write,FileShare.None)){output.Write(payload,0,payload.Length);output.Flush(true);}
     if(baseline==null)File.Move(stage,path);else File.Replace(stage,path,null);installed=true;
     if(otherCommit!=null)otherCommit();
     baseline=payload;committed=value.Copy();
    }catch{
     // Do not overwrite an unrelated concurrent writer during rollback.
     if(installed){if(Hash(ReadCurrent())!=Hash(payload))throw new IOException("保存中断且配置已被其他操作更改，未覆盖新内容");
      if(baseline==null)File.Delete(path);
      else{File.WriteAllBytes(stage,baseline);File.Replace(stage,path,null);}
     }throw;
    }finally{if(File.Exists(stage))File.Delete(stage);}
   }
  }
 }
}
