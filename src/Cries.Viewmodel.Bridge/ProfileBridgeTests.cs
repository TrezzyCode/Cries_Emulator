using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using Cries.Desktop;
using Cries.Viewmodel;
class ProfileBridgeTests {
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]static extern IntPtr LoadLibrary(string p);
 [DllImport("kernel32.dll",ExactSpelling=true)]static extern IntPtr GetProcAddress(IntPtr m,string p);
 [DllImport("kernel32.dll")]static extern uint SetErrorMode(uint value);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int Publish(ref NativeSettings s,UIntPtr bytes,ulong expected);
 [UnmanagedFunctionPointer(CallingConvention.Winapi,CharSet=CharSet.Ansi)]delegate int Gpu([MarshalAs(UnmanagedType.LPStr)]string p);
 static int passed;
 static void Check(bool okay){if(!okay)throw new Exception("Profile bridge assertion failed");}
 static void Pass(string name){passed++;Console.WriteLine("PASS "+name);}
 static bool Close(float a,double b){return Math.Abs(a-b)<1e-6;}
 static int Main(string[] args){
  // Only this owned test process: report managed failures to stderr, never let
  // deliberately malformed configuration tests trigger Windows crash dialogs.
  SetErrorMode(0x0001u|0x0002u);
  try{return Run(args);}catch(Exception e){Console.Error.WriteLine(e.ToString());return 1;}
 }
 static int Run(string[] args){
  Check(args.Length==2);string build=Path.GetFullPath(args[0]),owned=Path.GetFullPath(args[1]);Directory.CreateDirectory(owned);
  IntPtr module=LoadLibrary(Path.Combine(build,"Cries.Viewmodel.Apply.dll"));Check(module!=IntPtr.Zero);
  var sink=new NativeProfileSink(module);var start=sink.Snapshot();Check(start.revision==0&&start.settings.enabled==0);Pass("native profile defaults to disabled without granting draw admission");
  string root=Path.Combine(owned,"project"),vm="Android_1",app="com.axlebolt.standoff2";
  var bridge=new ProfileBridge(root,vm,app,sink);Check(bridge.Refresh()&&bridge.Status=="Missing"&&sink.Snapshot().settings.enabled==0);Pass("missing owned profile publishes disabled settings");
  string file=ViewmodelDocument.Location(root,vm,app);Check(bridge.PathName==file);
  var doc=new ViewmodelDocument(file,vm,app);doc.Save(new ViewmodelValues{Enabled=true,OriginalProjection=true,OffsetX=.073,OffsetY=-.073},null);
  byte[] good=File.ReadAllBytes(file);Check(bridge.Refresh()&&bridge.Status=="Valid");var p=sink.Snapshot();Check(p.settings.enabled==1&&Close(p.settings.offset_x,.073)&&Close(p.settings.offset_y,-.073)&&p.settings.target_vertical_degrees==0);Pass("real Desktop serializer reaches native X Y and original projection values");
  Check(bridge.Refresh()&&sink.Snapshot().revision==p.revision);Pass("unchanged file does not republish on every control poll");
  doc=new ViewmodelDocument(file,vm,app);doc.Save(new ViewmodelValues{Enabled=true,OriginalProjection=false,OffsetX=-.1,OffsetY=.1,VerticalDegrees=44},null);
  Check(bridge.Refresh()&&sink.Snapshot().settings.target_vertical_degrees==44&&Close(sink.Snapshot().settings.offset_x,-.1));Pass("real Desktop FOV and independent axes map to native ABI units");
  string goodText=Encoding.UTF8.GetString(good);
  var wideDoc=new ViewmodelDocument(file,vm,app);wideDoc.Save(new ViewmodelValues{Enabled=true,OriginalProjection=false,OffsetX=-.1,OffsetY=.1,OffsetZ=-.3,VerticalDegrees=120},null);Check(bridge.Refresh()&&Close(sink.Snapshot().settings.offset_z,-.3)&&sink.Snapshot().settings.target_vertical_degrees==120);Pass("approved wide FOV and independent Z persist through actual desktop serializer and native ABI2");
  var xyDoc=new ViewmodelDocument(file,vm,app);xyDoc.Save(new ViewmodelValues{Enabled=true,OriginalProjection=false,OffsetX=-1,OffsetY=1,OffsetZ=-.3,VerticalDegrees=120},null);Check(bridge.Refresh()&&Close(sink.Snapshot().settings.offset_x,-1)&&Close(sink.Snapshot().settings.offset_y,1)&&Close(sink.Snapshot().settings.offset_z,-.3)&&sink.Snapshot().settings.target_vertical_degrees==120);Pass("expanded X/Y endpoints reach native publisher with independent wide FOV and Z unchanged");
  File.WriteAllText(file,goodText.Replace("\"Schema\":2","\"Schema\":1").Replace("\"OffsetZ\":0,",""),new UTF8Encoding(false));Check(bridge.Refresh()&&bridge.Status=="Valid"&&sink.Snapshot().settings.offset_z==0);Pass("legacy schema1 profiles remain readable with neutral Z and unchanged X Y FOV");
  string[] invalid={"{",goodText.Replace("\"Schema\":2","\"Schema\":3"),goodText.Replace(vm,"Android_2"),goodText.Replace(app,"other.app"),goodText.Replace("\"Enabled\":true,",""),goodText.Replace("0.073","1.001"),goodText.Replace("0.073","\"0.073\""),goodText.Replace("\"OriginalProjection\":true","\"OriginalProjection\":false"),goodText.Replace("\"VerticalDegrees\":null","\"VerticalDegrees\":34"),goodText.Replace("\"Enabled\":true","\"Enabled\":1"),new string(' ',65537)};
  for(int i=0;i<invalid.Length;i++){
   File.WriteAllBytes(file,good);Check(bridge.Refresh()&&sink.Snapshot().settings.enabled==1);
   File.WriteAllText(file,invalid[i],new UTF8Encoding(false));Check(bridge.Refresh()&&bridge.Status=="Invalid"&&sink.Snapshot().settings.enabled==0);
  }Pass("malformed schema target missing fields types bounds and oversized input disable previous request: eleven cases");
  File.WriteAllBytes(file,good);Check(bridge.Refresh());File.WriteAllBytes(file,new byte[]{0xff,0xfe,0xff});Check(bridge.Refresh()&&bridge.Status=="Invalid"&&sink.Snapshot().settings.enabled==0);Pass("invalid text encoding disables request without accepting replacement characters");
  File.WriteAllBytes(file,good);Check(bridge.Refresh());File.Delete(file);Check(bridge.Refresh()&&bridge.Status=="Missing"&&sink.Snapshot().settings.enabled==0);Pass("deleting an enabled profile requests original view");
  bool traversal=false;try{new ProfileBridge(root,"../Android_1",app,sink);}catch(ArgumentException){traversal=true;}Check(traversal);Pass("instance path traversal rejected before reading a file");
  var raw=(Publish)Marshal.GetDelegateForFunctionPointer(GetProcAddress(module,"CvProfilePublish"),typeof(Publish));
  p=sink.Snapshot();var bad=new NativeSettings{enabled=2};Check(raw(ref bad,(UIntPtr)20u,p.revision)==0&&sink.Snapshot().revision==p.revision);
  bad=new NativeSettings{enabled=1,offset_x=float.NaN};Check(raw(ref bad,(UIntPtr)20u,p.revision)==0&&sink.Snapshot().revision==p.revision);Pass("native publisher independently rejects nonfinite and invalid boolean ABI values");
  foreach(float n in new[]{-1.001f,1.001f}){bad=new NativeSettings{enabled=1,offset_x=n};Check(raw(ref bad,(UIntPtr)20u,p.revision)==0&&sink.Snapshot().revision==p.revision);bad=new NativeSettings{enabled=1,offset_y=n};Check(raw(ref bad,(UIntPtr)20u,p.revision)==0&&sink.Snapshot().revision==p.revision);}Pass("native publisher independently refuses both expanded axis bounds without changing revision");
  var fresh=new NativeSettings{enabled=1,offset_x=.09f,offset_y=-.09f,target_vertical_degrees=44};Check(sink.Publish(fresh));var stale=new NativeSettings();Check(raw(ref stale,(UIntPtr)20u,p.revision)==0&&sink.Snapshot().settings.enabled==1);Pass("stale revision cannot overwrite a newer complete snapshot");
  Exception problem=null;var go=new ManualResetEvent(false);
  var writer=new Thread(()=>{try{go.WaitOne();for(int i=0;i<3000;i++){Check(sink.Publish(new NativeSettings{enabled=1,offset_x=i%2==0?.09f:-.07f,offset_y=i%2==0?-.09f:.07f,target_vertical_degrees=i%2==0?44:36}));}}catch(Exception e){problem=e;}});
  var reader=new Thread(()=>{try{go.WaitOne();for(int i=0;i<3000;i++){var s=sink.Snapshot().settings;Check((Close(s.offset_x,.09)&&Close(s.offset_y,-.09)&&s.target_vertical_degrees==44)||(Close(s.offset_x,-.07)&&Close(s.offset_y,.07)&&s.target_vertical_degrees==36));}}catch(Exception e){problem=e;}});
  writer.Start();reader.Start();go.Set();Check(writer.Join(5000)&&reader.Join(5000));go.Dispose();if(problem!=null)throw problem;Pass("concurrent control writes and render reads never mix fields across snapshots");
  File.WriteAllBytes(file,good);Check(bridge.Refresh()&&sink.Snapshot().settings.enabled==1);
  // File content was last missing, so this refresh publishes the actual Desktop
  // serialized offsets. The owned GPU library consumes the same native module.
  var gpuModule=LoadLibrary(Path.Combine(build,"Cries.OwnedProfileGpu.dll"));Check(gpuModule!=IntPtr.Zero);
  var gpu=(Gpu)Marshal.GetDelegateForFunctionPointer(GetProcAddress(gpuModule,"CvRunOwnedProfileGpu"),typeof(Gpu));
  string images=Path.Combine(owned,"gpu");Directory.CreateDirectory(images);Check(gpu(images)==0);Pass("Desktop JSON to managed reader to native snapshot to actual GPU draw and restore");
  bridge.Dispose();Check(sink.Snapshot().settings.enabled==0&&bridge.Status=="Disposed");Pass("bridge shutdown publishes original view request");
  Console.WriteLine("{\"passed\":"+passed+",\"runtimeInstalled\":false,\"gameAccepted\":false,\"scope\":\"Owned profile-to-native-to-OpenGL pipeline, no game provider\"}");return 0;
 }
}
