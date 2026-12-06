using System;using System.IO;using System.Text;using System.Security.Cryptography;using System.Text.RegularExpressions;using System.Web.Script.Serialization;
namespace Cries.Desktop {
 internal sealed class CrosshairValues {
  public bool Enabled=false,CenterDot=false,Outline=false;public string Shape="Cross",ColorHex="#80FFB0",Shortcut="";
  public double Length=8,Thickness=2,Gap=4,Opacity=1,DotSize=2,OffsetX=0,OffsetY=0;
  public CrosshairValues Copy(){return (CrosshairValues)MemberwiseClone();}
  static bool Bound(double value,double lo,double hi){return ViewmodelValues.Finite(value)&&value>=lo&&value<=hi;}
  public void Validate(){if(Shape!="Cross"&&Shape!="Dot"&&Shape!="Ring"&&Shape!="T")throw new ArgumentException("准星形状无效");if(ColorHex==null||!Regex.IsMatch(ColorHex,@"^#[0-9A-Fa-f]{6}$"))throw new ArgumentException("颜色应为 #RRGGBB");if(Shortcut==null||Shortcut.Length>64)throw new ArgumentException("准星快捷键无效");if(!Bound(Length,1,30)||!Bound(Thickness,1,8)||!Bound(Gap,0,20)||!Bound(Opacity,0,1)||!Bound(DotSize,1,8)||!Bound(OffsetX,-300,300)||!Bound(OffsetY,-300,300))throw new ArgumentException("准星数值超出范围");}
  public bool Same(CrosshairValues v){return v!=null&&Enabled==v.Enabled&&CenterDot==v.CenterDot&&Outline==v.Outline&&Shape==v.Shape&&ColorHex==v.ColorHex&&Shortcut==v.Shortcut&&Length==v.Length&&Thickness==v.Thickness&&Gap==v.Gap&&Opacity==v.Opacity&&DotSize==v.DotSize&&OffsetX==v.OffsetX&&OffsetY==v.OffsetY;}
 }
 internal sealed class CrosshairEnvelope {public int Schema=1;public string Instance,Package="com.axlebolt.standoff2";public CrosshairValues Values;}
 internal sealed class CrosshairDocument {
  readonly string file,instance;byte[] baseline;CrosshairValues committed;
  public CrosshairValues Values {get{return committed.Copy();}}
  public static string Location(string root,string vm){if(string.IsNullOrEmpty(vm)||!Regex.IsMatch(vm,@"^[A-Za-z0-9_]+$"))throw new ArgumentException("实例无效");return Path.Combine(root,"profiles","crosshair",vm+".json");}
  public CrosshairDocument(string path,string vm){file=path;instance=vm;committed=new CrosshairValues();if(!File.Exists(file))return;if(new FileInfo(file).Length>65536)throw new IOException("准星配置过大");baseline=File.ReadAllBytes(file);var envelope=new JavaScriptSerializer().Deserialize<CrosshairEnvelope>(new UTF8Encoding(false,true).GetString(baseline));if(envelope==null||envelope.Schema!=1||envelope.Instance!=vm||envelope.Package!="com.axlebolt.standoff2"||envelope.Values==null)throw new IOException("准星配置版本或目标不匹配");envelope.Values.Validate();committed=envelope.Values.Copy();}
  static string Hash(byte[] data){if(data==null)return null;using(var h=SHA256.Create())return Convert.ToBase64String(h.ComputeHash(data));}
  byte[] Current(){return File.Exists(file)?File.ReadAllBytes(file):null;}
  public void Save(CrosshairValues value){value.Validate();if(Hash(Current())!=Hash(baseline))throw new IOException("准星配置已被其他操作更改，请重新打开");if(value.Same(committed))return;Directory.CreateDirectory(Path.GetDirectoryName(file));using(var lease=new FileStream(file+".lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){if(Hash(Current())!=Hash(baseline))throw new IOException("准星配置已被其他操作更改，请重新打开");byte[] bytes=new UTF8Encoding(false).GetBytes(new JavaScriptSerializer().Serialize(new CrosshairEnvelope{Instance=instance,Values=value.Copy()}));string stage=file+"."+Guid.NewGuid().ToString("N")+".tmp";try{using(var f=new FileStream(stage,FileMode.CreateNew,FileAccess.Write,FileShare.None)){f.Write(bytes,0,bytes.Length);f.Flush(true);}if(baseline==null)File.Move(stage,file);else File.Replace(stage,file,null);baseline=bytes;committed=value.Copy();}finally{if(File.Exists(stage))File.Delete(stage);}}}
 }
}
