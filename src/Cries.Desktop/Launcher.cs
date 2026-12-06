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
    if(Process.GetProcessesByName("Cries.Viewmodel.Runtime").Length>0){Process.Start(new ProcessStartInfo(plan.client,"-vmname "+plan.instance){UseShellExecute=true,WorkingDirectory=client});return 0;}
    string package=(string)release["package"];Process.Start(new ProcessStartInfo(Path.Combine(package,"Cries.Viewmodel.Runtime.exe"),"\""+project+"\" \""+package+"\""){UseShellExecute=false,WorkingDirectory=package,CreateNoWindow=true});return 0;
   }
   Process.Start(new ProcessStartInfo(plan.client,"-vmname "+plan.instance){UseShellExecute=true,WorkingDirectory=client});return 0;
  }
 }catch(Exception e){try{if(project!=null)File.AppendAllText(Path.Combine(project,"launcher.log"),DateTime.Now.ToString("s")+" "+e.GetBaseException().Message+Environment.NewLine);}catch{}return 1;}}
}
