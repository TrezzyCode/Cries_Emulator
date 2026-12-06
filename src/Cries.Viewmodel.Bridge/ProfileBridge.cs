using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace Cries.Viewmodel {
 [StructLayout(LayoutKind.Sequential)]public struct NativeSettings {
  public uint enabled;
  public float offset_x,offset_y,target_vertical_degrees,offset_z;
 }
 [StructLayout(LayoutKind.Sequential)]public struct ProfileSnapshot {
  public uint abi,reserved;
  public ulong revision;
  public NativeSettings settings;
 }
 public interface IProfileSink {bool Publish(NativeSettings value);}
 // Binds an ALREADY verified/loaded application module. Never loads a DLL,
 // grants draw identity, sets UI availability or treats preferences as consent.
 public sealed class NativeProfileSink:IProfileSink {
  [DllImport("kernel32.dll",ExactSpelling=true)]static extern IntPtr GetProcAddress(IntPtr m,string name);
  [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int Read(out ProfileSnapshot value,UIntPtr bytes);
  [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int Write(ref NativeSettings value,UIntPtr bytes,ulong expected);
  readonly Read read;readonly Write write;
  public NativeProfileSink(IntPtr module){
   if(module==IntPtr.Zero||Marshal.SizeOf(typeof(NativeSettings))!=20||Marshal.SizeOf(typeof(ProfileSnapshot))!=40)throw new ArgumentException("Profile ABI mismatch");
   IntPtr r=GetProcAddress(module,"CvProfileRead"),w=GetProcAddress(module,"CvProfilePublish");
   if(r==IntPtr.Zero||w==IntPtr.Zero)throw new EntryPointNotFoundException("Native profile exports are unavailable");
   read=(Read)Marshal.GetDelegateForFunctionPointer(r,typeof(Read));write=(Write)Marshal.GetDelegateForFunctionPointer(w,typeof(Write));
   Snapshot();
  }
  public ProfileSnapshot Snapshot(){ProfileSnapshot p;if(read(out p,(UIntPtr)40u)==0||p.abi!=2||p.reserved!=0)throw new InvalidDataException("Native profile ABI mismatch");return p;}
  public bool Publish(NativeSettings value){for(int i=0;i<3;i++){var p=Snapshot();if(write(ref value,(UIntPtr)20u,p.revision)!=0)return true;}return false;}
 }
 // One control-side owner per renderer process/target. Owner schedules Refresh
 // away from render threads and stops application on PublishFailed/Dispose fault.
 public sealed class ProfileBridge:IDisposable {
  readonly string file,instance,package;readonly IProfileSink sink;
  readonly object gate=new object();string lastKey;bool disposed;
  public string Status {get;private set;}
  public string PathName {get{return file;}}
  public ProfileBridge(string projectRoot,string vm,string app,IProfileSink target){
   if(!Path.IsPathRooted(projectRoot)||target==null)throw new ArgumentException("Absolute owned project root and native sink required");
   foreach(string id in new[]{vm,app})if(string.IsNullOrWhiteSpace(id)||id=="."||id==".."||System.Text.RegularExpressions.Regex.IsMatch(id,@"[^A-Za-z0-9_.-]"))throw new ArgumentException("Invalid profile target");
   file=Path.Combine(Path.GetFullPath(projectRoot),"profiles","viewmodel",vm,app+".json");instance=vm;package=app;sink=target;Status="NotRead";
  }
  static void RejectReparse(string p){
   for(string current=p;!string.IsNullOrEmpty(current);current=Path.GetDirectoryName(current)){
    try{if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException("Reparse profile paths are not supported");}
    catch(FileNotFoundException){}catch(DirectoryNotFoundException){}
   }
  }
  static byte[] ReadBounded(string p){
   RejectReparse(p);
   using(var f=new FileStream(p,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
    byte[] data=new byte[65537];int total=0,n;
    while(total<data.Length&&(n=f.Read(data,total,data.Length-total))!=0)total+=n;
    if(total>65536)throw new InvalidDataException("Profile exceeds size bound");
    Array.Resize(ref data,total);return data;
   }
  }
  static bool Flag(Dictionary<string,object> v,string key){object x;if(!v.TryGetValue(key,out x)||!(x is bool))throw new InvalidDataException("Missing boolean profile field");return (bool)x;}
  static double Number(object x){
   if(!(x is double)&&!(x is decimal)&&!(x is int)&&!(x is long))throw new InvalidDataException("Numeric profile value required");
   double n=Convert.ToDouble(x,System.Globalization.CultureInfo.InvariantCulture);
   if(double.IsNaN(n)||double.IsInfinity(n))throw new InvalidDataException("Finite profile value required");return n;
  }
  NativeSettings Parse(byte[] data){
   string text=new UTF8Encoding(false,true).GetString(data);if(text.Length>0&&text[0]=='\ufeff')text=text.Substring(1);
   var parser=new JavaScriptSerializer{MaxJsonLength=65536,RecursionLimit=16};
   var top=parser.DeserializeObject(text) as Dictionary<string,object>;
   if(top==null||!top.ContainsKey("Schema")||!(top["Schema"] is int)||((int)top["Schema"]!=1&&(int)top["Schema"]!=2)||!top.ContainsKey("Instance")||!Equals(top["Instance"],instance)||!top.ContainsKey("Package")||!Equals(top["Package"],package)||!top.ContainsKey("Values"))throw new InvalidDataException("Profile schema or target mismatch");
   var v=top["Values"] as Dictionary<string,object>;
   if(v==null||!v.ContainsKey("OffsetX")||!v.ContainsKey("OffsetY")||!v.ContainsKey("VerticalDegrees"))throw new InvalidDataException("Profile fields are missing");
   bool enabled=Flag(v,"Enabled"),original=Flag(v,"OriginalProjection"),left=v.ContainsKey("LeftHand")&&Flag(v,"LeftHand");
   double x=Number(v["OffsetX"]),y=Number(v["OffsetY"]),z=v.ContainsKey("OffsetZ")?Number(v["OffsetZ"]):0;if((int)top["Schema"]==2&&!v.ContainsKey("OffsetZ"))throw new InvalidDataException("Missing Z field");double? degrees=v["VerticalDegrees"]==null?(double?)null:Number(v["VerticalDegrees"]);
   if(Math.Abs(x)>1||Math.Abs(y)>1||Math.Abs(z)>1||(degrees.HasValue&&(degrees<35||degrees>120))||(!original&&!degrees.HasValue))throw new InvalidDataException("Profile values outside supported bounds");
   return new NativeSettings{enabled=enabled?(left?3u:1u):0u,offset_x=(float)x,offset_y=(float)y,offset_z=(float)z,target_vertical_degrees=original?0:(float)degrees.Value};
  }
  public bool Refresh(){lock(gate){
   if(disposed)throw new ObjectDisposedException("ProfileBridge");
   NativeSettings value=new NativeSettings();string key,state;
   try{
    byte[] bytes=ReadBounded(file);using(var sha=SHA256.Create())key=Convert.ToBase64String(sha.ComputeHash(bytes));
    value=Parse(bytes);state="Valid";
   }catch(FileNotFoundException){key="missing";state="Missing";}
    catch(DirectoryNotFoundException){key="missing";state="Missing";}
    catch(Exception e){if(!(e is InvalidDataException)&&!(e is IOException)&&!(e is UnauthorizedAccessException)&&!(e is ArgumentException)&&!(e is InvalidOperationException)&&!(e is OverflowException))throw;key="invalid";state="Invalid";}
   if(key==lastKey){Status=state;return true;}
   if(!sink.Publish(value)){Status="PublishFailed";return false;}
   lastKey=key;Status=state;return true;
  }}
  public void Dispose(){lock(gate){if(disposed)return;if(!sink.Publish(new NativeSettings())){Status="PublishFailed";throw new IOException("Could not disable native profile");}disposed=true;Status="Disposed";}}
 }
}
