using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using System.Reflection;
using Microsoft.Win32;
[assembly:AssemblyTitle("Cries")]
[assembly:AssemblyProduct("Cries")]
[assembly:AssemblyVersion("0.2.0.0")]
[assembly:AssemblyFileVersion("0.2.0.0")]
class Launcher {
 static string project;
 static Dictionary<string,object> Read(string path){return new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(File.ReadAllText(path));}
 static string Hash(string path){using(var f=File.OpenRead(path))using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(f)).Replace("-","");}
 static Dictionary<string,object> Release(string build){
  string pointer=Path.Combine(project,@"docs\viewmodel-runtime.json");if(!File.Exists(pointer))return null;
  var record=Read(pointer);if(!Equals(record["status"],"applied"))throw new Exception("Viewmodel runtime installation is incomplete; recover before launching.");
  string name=Convert.ToString(record["build"]);if(!Regex.IsMatch(name,@"^[A-Za-z0-9._-]+$"))throw new Exception("Invalid viewmodel runtime path.");
  string package=Path.Combine(project,"build",name),file=Path.Combine(package,"manifest.json");if(Hash(file)!=Convert.ToString(record["manifestSha256"]))throw new Exception("Viewmodel runtime manifest differs.");
  var release=Read(file);if(!Equals(release["purpose"],"persistent-viewmodel-runtime")||!Equals(release["baseline"],build)||!Equals(release["releaseViewmodel"],true)||Equals(release["ownedApplicationFixture"],true))throw new Exception("Unsupported viewmodel runtime package.");
  foreach(var entry in new[]{new[]{"Cries.Viewmodel.Runtime.exe","controllerSha256"},new[]{"Cries.Desktop.dll","desktopSha256"},new[]{"opengl32.dll","dllSha256"}})if(Hash(Path.Combine(package,entry[0]))!=Convert.ToString(release[entry[1]]))throw new Exception("Viewmodel runtime package changed: "+entry[0]);
  if(Hash(@"C:\Program Files\BlueStacks_bgp64\opengl32.dll")!=Convert.ToString(release["dllSha256"]))throw new Exception("Installed viewmodel renderer differs.");release["package"]=package;return release;
 }
 [STAThread] static int Main(string[] args){try{
  using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var root=hive.OpenSubKey(@"SOFTWARE\BlueStacks_bgp64")){
   if(root==null||(string)root.GetValue("Version")!="4.220.0.4001")throw new Exception("The matching installed base was not found.");
   string user=Path.GetFullPath((string)root.GetValue("UserDefinedDir"));project=Directory.GetParent(Directory.GetParent(user).FullName).FullName;
   if(user!=Path.GetFullPath(Path.Combine(project,@"runtime\BlueStacks_bgp64")))throw new Exception("Project runtime location mismatch.");
   var record=Read(Path.Combine(project,@"docs\runtime-build.json"));string build=Convert.ToString(record["build"]);
   if(Convert.ToString(record["status"])!="applied"||!Regex.IsMatch(build,@"^[A-Za-z0-9._-]+$"))throw new Exception("No approved installed Cries build.");
   var manifest=Read(Path.Combine(project,"build",build,"manifest.json"));string patch=Convert.ToString(manifest["patchId"]);bool v3=patch=="cries-desktop-v3";if(!v3&&patch!="cries-desktop-v2-first")throw new Exception("Unexpected build manifest.");
   if(v3){var approvals=Read(Path.Combine(project,@"docs\ui-approvals.json"));var v3approval=(Dictionary<string,object>)approvals["macosV3"];if(!Convert.ToBoolean(v3approval["approved"])||!v3approval.ContainsKey("completeUIApproved")||!Convert.ToBoolean(v3approval["completeUIApproved"]))throw new Exception("The complete V3 interface has not been approved.");}
   string client=Path.Combine(user,"Client");var allowed=new List<string>{"Bluestacks.exe","HD-Common.dll","Cries.Desktop.dll",@"Cries\icon.png",@"Cries\wordmark.png"};if(v3)allowed.Add(@"Cries\wallpaper.png");string[] allow=allowed.ToArray();var files=((System.Collections.IEnumerable)manifest["files"]).Cast<object>().ToArray();
   if(files.Length!=allow.Length)throw new Exception("Incomplete payload manifest.");
   if(files.Cast<Dictionary<string,object>>().Select(f=>Convert.ToString(f["relativePath"])).Distinct(StringComparer.OrdinalIgnoreCase).Count()!=allow.Length)throw new Exception("Duplicate payload paths.");
   var release=Release(build);
   foreach(Dictionary<string,object> file in files){string relative=Convert.ToString(file["relativePath"]);string expected=release!=null&&relative=="Cries.Desktop.dll"?Convert.ToString(release["desktopSha256"]):Convert.ToString(file["sha256"]);if(!allow.Contains(relative)||Hash(Path.Combine(client,relative))!=expected)throw new Exception("Installed build fingerprint mismatch.");}
   if(args.Contains("--instances")){string manager=Path.Combine(project,"Cries.Instances.exe");if(!File.Exists(manager))throw new Exception("Cries instance manager is not installed.");Process.Start(new ProcessStartInfo(manager){UseShellExecute=true,WorkingDirectory=project});return 0;}
   var candidates=new List<string>();using(var guests=root.OpenSubKey("Guests")){foreach(string name in guests.GetSubKeyNames()){
    if(!Regex.IsMatch(name,@"^Android(?:_[0-9]+)?$"))continue;using(var guest=guests.OpenSubKey(name)){string boot=Convert.ToString(guest.GetValue("BootParameters"));if(Regex.IsMatch(boot,@"(?:^|\s)abivalue=7(?=\s|$)")&&File.Exists(Path.Combine(user,"Engine",name,name+".bstk")))candidates.Add(name);}
   }}
   int requested=Array.IndexOf(args,"--instance");if(requested>=0){if(requested+1>=args.Length||!Regex.IsMatch(args[requested+1],@"^Android(?:_[0-9]+)?$")||!candidates.Contains(args[requested+1]))throw new Exception("Requested compatible instance is unavailable.");candidates=new List<string>{args[requested+1]};}
   else if(candidates.Contains("Android_1")){candidates=new List<string>{"Android_1"};}
   else if(candidates.Count>1){var withGame=candidates.Where(n=>{string p=Path.Combine(user,@"Engine\UserData\Gadget","apps_"+n+".json");return File.Exists(p)&&File.ReadAllText(p).Contains("com.axlebolt.standoff2");}).ToList();if(withGame.Count==1)candidates=withGame;}
   if(candidates.Count!=1)throw new Exception("Exactly one existing N64 (32 bit apps) instance must be available. No instance was created or changed.");
   var plan=new{build=build,instance=candidates[0],mode="Android N-64 (32 bit apps)",client=Path.Combine(client,"Bluestacks.exe"),createsInstance=false,viewmodelRuntime=release!=null?"persistent":"none"};
   if(args.Contains("--check")){int index=Array.IndexOf(args,"--check");string output=index+1<args.Length?Path.GetFullPath(args[index+1]):Path.Combine(project,@"build\launcher-plan.json");File.WriteAllText(output,new JavaScriptSerializer().Serialize(plan));return 0;}
   if(release!=null){
    if(candidates[0]!="Android_1"){Process.Start(new ProcessStartInfo(plan.client,"-vmname "+plan.instance){UseShellExecute=true,WorkingDirectory=client});return 0;}
    if(RuntimeLaunchGuard.HandleExisting(project,release,client))return 0;
    string package=(string)release["package"];Process.Start(new ProcessStartInfo(Path.Combine(package,"Cries.Viewmodel.Runtime.exe"),"\""+project+"\" \""+package+"\""){UseShellExecute=false,WorkingDirectory=package,CreateNoWindow=true});return 0;
   }
   Process.Start(new ProcessStartInfo(plan.client,"-vmname "+plan.instance){UseShellExecute=true,WorkingDirectory=client});return 0;
  }
 }catch(Exception e){try{if(project!=null)File.AppendAllText(Path.Combine(project,"launcher.log"),DateTime.Now.ToString("s")+" "+e.GetBaseException().Message+Environment.NewLine);}catch{}return 1;}}
}

internal enum RuntimeLaunchDecision {Start,Wait,Handled,Reject}
internal sealed class RuntimeReuseEvidence {
 internal bool ControllerImage,Package,NativeImage;internal int ControllerPid,LocatorPid,NativePid,ReportedPid;
 internal uint Flags;internal ulong NowTick,Heartbeat;internal DateTime ControllerStart,NativeStart,NowUtc;
 internal bool Matches(){
  if(!ControllerImage||!Package||!NativeImage||ControllerPid<1||ControllerPid!=LocatorPid||NativePid<1||NativePid!=ReportedPid||(Flags&1)==0||(Flags&16)!=0||Heartbeat==0||Heartbeat>NowTick||NativeStart<ControllerStart)return false;
  // Paused/minimized renderers may have an old pulse. The SAME process must
  // nevertheless predate that pulse: a reused PID/new unowned player cannot.
  double age=NowTick-Heartbeat;if(age>TimeSpan.MaxValue.TotalMilliseconds)return false;
  try{return NativeStart.AddMilliseconds(50)<=NowUtc.Subtract(TimeSpan.FromMilliseconds(age));}catch(ArgumentOutOfRangeException){return false;}
 }
}
internal static class RuntimeLaunchGuard {
 delegate bool EnumChild(IntPtr window,IntPtr data);
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr parent,EnumChild callback,IntPtr data);
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern bool ShowWindowAsync(IntPtr window,int command);
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern bool IsIconic(IntPtr window);
 [System.Runtime.InteropServices.DllImport("user32.dll")]static extern bool SetForegroundWindow(IntPtr window);
 [System.Runtime.InteropServices.DllImport("kernel32.dll")]static extern ulong GetTickCount64();
 internal static RuntimeLaunchDecision Decide(int controllers,bool game,bool window,bool starting,bool expired){if(controllers==0)return game?RuntimeLaunchDecision.Reject:RuntimeLaunchDecision.Start;if(window)return RuntimeLaunchDecision.Handled;if(!expired)return RuntimeLaunchDecision.Wait;return starting?RuntimeLaunchDecision.Handled:RuntimeLaunchDecision.Reject;}
 internal static bool HasNativeChild(IntPtr window,uint pid){if(window==IntPtr.Zero||pid==0)return false;bool found=false;EnumChild callback=(child,data)=>{uint actor;GetWindowThreadProcessId(child,out actor);if(actor==pid){found=true;return false;}return true;};EnumChildWindows(window,callback,IntPtr.Zero);GC.KeepAlive(callback);return found;}
 static Dictionary<string,object> Read(string path){return new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(File.ReadAllText(path));}
 static string Hash(string path){using(var file=File.OpenRead(path))using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(file)).Replace("-","");}
 static bool SamePath(string a,string b){return string.Equals(Path.GetFullPath(a),Path.GetFullPath(b),StringComparison.OrdinalIgnoreCase);}
 static bool Any(string name){var all=Process.GetProcessesByName(name);try{return all.Length>0;}finally{foreach(var p in all)p.Dispose();}}
 static bool Probe(string project,Dictionary<string,object> release,Process controller,out int nativePid,out bool starting){
  nativePid=0;starting=false;try{
   string package=(string)release["package"],image=Path.Combine(package,"Cries.Viewmodel.Runtime.exe");var locator=Read(Path.Combine(project,@"inspect\viewmodel-runtime\active-session.json"));int owner=Convert.ToInt32(locator["controllerPid"]);
   bool identity=owner==controller.Id&&SamePath(controller.MainModule.FileName,image)&&SamePath(Convert.ToString(locator["package"]),package)&&Hash(controller.MainModule.FileName)==Convert.ToString(release["controllerSha256"])&&Equals(locator["controllerSha256"],release["controllerSha256"]);
   if(!identity)return false;DateTime began=controller.StartTime.ToUniversalTime();starting=DateTime.UtcNow>=began&&(DateTime.UtcNow-began).TotalSeconds<30;
   string statusPath=Path.Combine(project,@"inspect\viewmodel-runtime\latest-status.json");if(!File.Exists(statusPath)||File.GetLastWriteTimeUtc(statusPath)<began)return false;
   var status=Read(statusPath);object data;if(!status.TryGetValue("native",out data))return false;var state=data as Dictionary<string,object>;if(state==null)return false;
   int pid=Convert.ToInt32(state["Pid"]);if(pid<1)return false;starting=false;
   using(var native=Process.GetProcessById(pid)){
    var evidence=new RuntimeReuseEvidence{ControllerImage=identity,Package=true,NativeImage=native.ProcessName=="HD-Player"&&SamePath(native.MainModule.FileName,@"C:\Program Files\BlueStacks_bgp64\HD-Player.exe"),ControllerPid=controller.Id,LocatorPid=owner,NativePid=native.Id,ReportedPid=pid,Flags=Convert.ToUInt32(state["Flags"]),NowTick=GetTickCount64(),Heartbeat=Convert.ToUInt64(state["Heartbeat"]),ControllerStart=began,NativeStart=native.StartTime.ToUniversalTime(),NowUtc=DateTime.UtcNow};
    if(!evidence.Matches())return false;nativePid=pid;return true;
   }
  }catch{return false;}
 }
 static IntPtr ExistingWindow(string client,int nativePid){var all=Process.GetProcessesByName("Bluestacks");try{foreach(var process in all)try{IntPtr handle=process.MainWindowHandle;if(handle!=IntPtr.Zero&&SamePath(process.MainModule.FileName,Path.Combine(client,"Bluestacks.exe"))&&HasNativeChild(handle,(uint)nativePid))return handle;}catch{}return IntPtr.Zero;}finally{foreach(var p in all)p.Dispose();}}
 internal static bool HandleExisting(string project,Dictionary<string,object> release,string client){
  DateTime deadline=DateTime.UtcNow.AddSeconds(10);
  while(true){var controllers=Process.GetProcessesByName("Cries.Viewmodel.Runtime");bool verifiedWindow=false,starting=false;IntPtr window=IntPtr.Zero;
   try{foreach(var controller in controllers){int pid;bool pending;if(Probe(project,release,controller,out pid,out pending)){window=ExistingWindow(client,pid);if(window!=IntPtr.Zero){verifiedWindow=true;break;}}starting|=pending;}
    bool game=Any("HD-Player")||Any("Bluestacks");var decision=Decide(controllers.Length,game,verifiedWindow,game&&starting,DateTime.UtcNow>=deadline);
    if(decision==RuntimeLaunchDecision.Start)return false;
    if(decision==RuntimeLaunchDecision.Handled){if(window!=IntPtr.Zero){ShowWindowAsync(window,IsIconic(window)?9:5);SetForegroundWindow(window);}return true;}
    if(decision==RuntimeLaunchDecision.Reject)throw new InvalidOperationException("Existing emulator/controller has no verified matching renderer. Close Cries normally before starting a fresh persistent session; no standalone player was launched.");
   }finally{foreach(var p in controllers)p.Dispose();}
   System.Threading.Thread.Sleep(100);
  }
 }
}
