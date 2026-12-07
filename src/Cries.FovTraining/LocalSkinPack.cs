using System;using System.Collections.Generic;using System.Drawing;using System.Drawing.Imaging;using System.IO;using System.Runtime.InteropServices;using System.Security.Cryptography;using System.Text;using System.Text.RegularExpressions;using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 internal sealed class LocalSkinData {
  internal string Id,Name,ImageSha256,RgbaSha256,ManifestSha256,Origin;internal byte[] Rgba,Png,Manifest;
  internal object Info(){return new{schema=1,id=Id,name=Name,target="stock-rifle-material-v1",width=256,height=256,imageOrigin=Origin,imageSha256=ImageSha256,rgbaSha256=RgbaSha256,manifestSha256=ManifestSha256};}
 }
 public static class LocalSkinPack {
  const int MaxPng=4*1024*1024;static readonly Regex IdPattern=new Regex(@"^[a-z0-9][a-z0-9-]{0,47}\z",RegexOptions.CultureInvariant);static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
  [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]static extern uint GetFinalPathNameByHandle(IntPtr file,StringBuilder path,uint count,uint flags);
  internal static string Hash(byte[] b){using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(b)).Replace("-","").ToLowerInvariant();}
  internal static void CheckId(string id){if(id==null||!IdPattern.IsMatch(id)||Regex.IsMatch(id,@"^(con|prn|aux|nul|com[1-9]|lpt[1-9])\z",RegexOptions.CultureInvariant))throw new InvalidDataException("Invalid local skin pack ID");}
  static string OrdinaryDirectory(string path){string full=Path.GetFullPath(path).TrimEnd(Path.DirectorySeparatorChar);if(!Regex.IsMatch(full,@"^[A-Za-z]:\\")||!Directory.Exists(full))throw new InvalidDataException("Expected existing local skin directory");for(var d=new DirectoryInfo(full);d!=null;d=d.Parent)if((d.Attributes&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException("Skin directories cannot be links/junctions");return full;}
  static string ChildDirectory(string parent,string leaf){parent=OrdinaryDirectory(parent);string child=Path.Combine(parent,leaf);if(!Directory.Exists(child))Directory.CreateDirectory(child);return OrdinaryDirectory(child);}
  static void CreateFile(string path,byte[] bytes){using(var file=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None))file.Write(bytes,0,bytes.Length);}
  static byte[] Read(string directory,string name,int maximum){
   string path=Path.Combine(directory,name);if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException("Skin files cannot be links");
   using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.Read)){
    var resolved=new StringBuilder(32768);uint n=GetFinalPathNameByHandle(f.SafeFileHandle.DangerousGetHandle(),resolved,(uint)resolved.Capacity,0);string final=resolved.ToString();if(final.StartsWith(@"\\?\"))final=final.Substring(4);
    if(n==0||n>=resolved.Capacity||!string.Equals(final,path,StringComparison.OrdinalIgnoreCase)||f.Length<1||f.Length>maximum)throw new InvalidDataException("Redirected or excessive skin file");
    byte[] b=new byte[(int)f.Length];int at=0;while(at<b.Length){int got=f.Read(b,at,b.Length-at);if(got==0)throw new EndOfStreamException();at+=got;}return b;
   }
  }
  internal static Dictionary<string,object> Json(byte[] bytes,string[] fields){
   string text=Utf8.GetString(bytes);if(text.Length>0&&text[0]=='\ufeff')text=text.Substring(1);var json=new JavaScriptSerializer{MaxJsonLength=8192,RecursionLimit=8};var keys=new HashSet<string>(StringComparer.Ordinal);
   foreach(Match match in Regex.Matches(text,"\"((?:\\\\.|[^\"\\\\])*)\"\\s*:")){string key=json.Deserialize<string>("\""+match.Groups[1].Value+"\"");if(!keys.Add(key))throw new InvalidDataException("Duplicate skin manifest field");}
   var row=json.Deserialize<Dictionary<string,object>>(text);if(row==null||row.Count!=fields.Length||keys.Count!=fields.Length)throw new InvalidDataException("Skin manifest fields");foreach(string key in fields)if(!row.ContainsKey(key))throw new InvalidDataException("Unknown/missing skin manifest field");return row;
  }
  static string Text(Dictionary<string,object> r,string key){string s=r[key] as string;if(s==null)throw new InvalidDataException("Skin string: "+key);return s;}
  static bool Integer(Dictionary<string,object> r,string key,int expected){return r[key] is int&&(int)r[key]==expected;}
  static uint Be(byte[] b,int p){return ((uint)b[p]<<24)|((uint)b[p+1]<<16)|((uint)b[p+2]<<8)|b[p+3];}
  static uint Crc(byte[] b,int at,int count){uint c=0xffffffff;for(int i=at;i<at+count;i++){c^=b[i];for(int j=0;j<8;j++)c=(c>>1)^((c&1)!=0?0xedb88320u:0);}return ~c;}
  static void ValidatePng(byte[] b){
   byte[] signature={137,80,78,71,13,10,26,10};if(b.Length<45)throw new InvalidDataException("Truncated PNG");for(int i=0;i<8;i++)if(b[i]!=signature[i])throw new InvalidDataException("Only PNG skin images are supported");
   int at=8,chunks=0;bool header=false,data=false,endedData=false,end=false;while(at<b.Length){if(++chunks>1024||b.Length-at<12)throw new InvalidDataException("PNG chunk budget");uint length=Be(b,at);if(length>(uint)(b.Length-at-12))throw new InvalidDataException("Truncated PNG chunk");int n=(int)length;string type=Encoding.ASCII.GetString(b,at+4,4);if(Crc(b,at+4,n+4)!=Be(b,at+8+n))throw new InvalidDataException("PNG CRC mismatch");
    if(!header){if(type!="IHDR"||n!=13||Be(b,at+8)!=256||Be(b,at+12)!=256||b[at+16]!=8||(b[at+17]!=2&&b[at+17]!=6)||b[at+18]!=0||b[at+19]!=0||b[at+20]!=0)throw new InvalidDataException("Expected noninterlaced 256x256 RGB/RGBA8 PNG");header=true;}
    else if(type=="IDAT"){if(endedData)throw new InvalidDataException("Noncontiguous PNG data");data=true;}
    else if(type=="IEND"){if(n!=0||!data||at+12!=b.Length)throw new InvalidDataException("PNG end/trailing data");end=true;break;}
    else{if(type!="sRGB"&&type!="gAMA"&&type!="cHRM"&&type!="pHYs"&&type!="tIME"&&type!="tEXt")throw new InvalidDataException("Unsupported PNG chunk: "+type);if(data)endedData=true;}
    at+=n+12;
   }if(!end)throw new InvalidDataException("Missing PNG end");
  }
  internal static LocalSkinData LoadDirectory(string folder,string expectedId){
   string directory=OrdinaryDirectory(folder);byte[] manifest=Read(directory,"manifest.json",8192);var r=Json(manifest,new[]{"schema","id","name","target","image","width","height","format","imageOrigin","sha256","colorSpace"});
   string id=Text(r,"id"),name=Text(r,"name"),origin=Text(r,"imageOrigin"),sha=Text(r,"sha256");CheckId(id);if(expectedId!=null&&id!=expectedId)throw new InvalidDataException("Pack directory/manifest ID mismatch");
   if(!Integer(r,"schema",1)||!Integer(r,"width",256)||!Integer(r,"height",256)||Text(r,"target")!="stock-rifle-material-v1"||Text(r,"image")!="albedo.png"||Text(r,"format")!="rgba8"||Text(r,"colorSpace")!="raw"||(origin!="top-left"&&origin!="bottom-left")||!Regex.IsMatch(sha,@"^[a-fA-F0-9]{64}\z"))throw new InvalidDataException("Unsupported local skin manifest");
   if(name.Length<1||name.Length>80)throw new InvalidDataException("Skin name length");foreach(char c in name)if(char.IsControl(c))throw new InvalidDataException("Skin name control character");
   byte[] png=Read(directory,"albedo.png",MaxPng);if(!string.Equals(Hash(png),sha,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Skin PNG hash mismatch");ValidatePng(png);byte[] rgba=new byte[256*256*4];
   using(var memory=new MemoryStream(png,false))using(var image=Image.FromStream(memory,false,true)){
    if(image.Width!=256||image.Height!=256||image.RawFormat.Guid!=ImageFormat.Png.Guid)throw new InvalidDataException("Decoded skin image differs");
    using(var bitmap=((Bitmap)image).Clone(new Rectangle(0,0,256,256),PixelFormat.Format32bppArgb)){
     BitmapData bits=bitmap.LockBits(new Rectangle(0,0,256,256),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);try{
      if(Math.Abs((long)bits.Stride)<1024)throw new InvalidDataException("Invalid decoded row stride");byte[] row=new byte[1024];for(int y=0;y<256;y++){Marshal.Copy(IntPtr.Add(bits.Scan0,y*bits.Stride),row,0,1024);int destination=(origin=="top-left"?255-y:y)*1024;for(int x=0;x<256;x++){int i=x*4;if(row[i+3]!=255)throw new InvalidDataException("This opaque rifle material requires opaque PNG pixels");rgba[destination+i]=row[i+2];rgba[destination+i+1]=row[i+1];rgba[destination+i+2]=row[i];rgba[destination+i+3]=255;}}
     }finally{bitmap.UnlockBits(bits);}
    }
   }
   return new LocalSkinData{Id=id,Name=name,Origin=origin,ImageSha256=Hash(png),RgbaSha256=Hash(rgba),ManifestSha256=Hash(manifest),Rgba=rgba,Png=png,Manifest=manifest};
  }
  internal static LocalSkinData LoadSelected(string root){string project=OrdinaryDirectory(root);string selection=OrdinaryDirectory(Path.Combine(project,@"profiles\local-skins"));var r=Json(Read(selection,"selection.json",1024),new[]{"schema","packId"});if(!Integer(r,"schema",1))throw new InvalidDataException("Skin selection schema");string id=Text(r,"packId");CheckId(id);return LoadDirectory(Path.Combine(project,@"local-skins\packs",id),id);}
  public static object Validate(string directory){return LoadDirectory(directory,null).Info();}
  public static object Import(string root,string source,bool select){
   string project=OrdinaryDirectory(root);LocalSkinData pack=LoadDirectory(source,null);string packs=ChildDirectory(ChildDirectory(project,"local-skins"),"packs");string target=Path.Combine(packs,pack.Id);bool existed=Directory.Exists(target);
   if(existed){var current=LoadDirectory(target,pack.Id);if(current.ManifestSha256!=pack.ManifestSha256||current.ImageSha256!=pack.ImageSha256)throw new InvalidDataException("Pack ID already exists with different contents; use a new version ID");}
   else{
    string stage=Path.Combine(packs,"."+pack.Id+"."+Guid.NewGuid().ToString("N")+".tmp");if(Directory.Exists(stage))throw new IOException("Skin staging directory exists");Directory.CreateDirectory(stage);stage=OrdinaryDirectory(stage);try{CreateFile(Path.Combine(stage,"manifest.json"),pack.Manifest);CreateFile(Path.Combine(stage,"albedo.png"),pack.Png);LoadDirectory(stage,pack.Id);Directory.Move(stage,target);}finally{if(Directory.Exists(stage)){OrdinaryDirectory(stage);if(!Path.GetFullPath(stage).StartsWith(packs+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Skin staging cleanup escaped");foreach(string leaf in new[]{"manifest.json","albedo.png"}){string file=Path.Combine(stage,leaf);if(File.Exists(file)){if((File.GetAttributes(file)&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException("Unexpected staging link");File.Delete(file);}}Directory.Delete(stage,false);}}
   }
   if(select){string directory=ChildDirectory(ChildDirectory(project,"profiles"),"local-skins");string path=Path.Combine(directory,"selection.json"),temp=Path.Combine(directory,"selection-"+Guid.NewGuid().ToString("N")+".tmp");if(File.Exists(path)&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException("Skin selection cannot be a link");CreateFile(temp,Utf8.GetBytes(new JavaScriptSerializer().Serialize(new{schema=1,packId=pack.Id})));if(File.Exists(path)){string backup=Path.Combine(directory,"selection-backup-"+Guid.NewGuid().ToString("N")+".json");File.Replace(temp,path,backup);}else File.Move(temp,path);}
   return new{status=existed?"already-imported":"imported",selected=select,pack=pack.Info(),previewEnabled=false};
  }
 }
}
