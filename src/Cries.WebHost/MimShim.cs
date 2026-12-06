using System;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using Microsoft.Win32;
[assembly:AssemblyTitle("Cries 实例管理")]
[assembly:AssemblyProduct("Cries")]
[assembly:AssemblyVersion("0.4.0.0")]
class MimShim {
 static string Hash(string path){using(var file=File.OpenRead(path))using(var hash=SHA256.Create())return BitConverter.ToString(hash.ComputeHash(file)).Replace("-","");}
 [STAThread]static int Main(){string project=null;try{
  using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var key=hive.OpenSubKey(@"SOFTWARE\BlueStacks_bgp64")){
   if(key==null||Convert.ToString(key.GetValue("Version"))!="4.220.0.4001")throw new InvalidDataException("Matching installed base missing");
   string user=Path.GetFullPath(Convert.ToString(key.GetValue("UserDefinedDir")));project=Directory.GetParent(Directory.GetParent(user).FullName).FullName;
   if(!user.Equals(Path.Combine(project,@"runtime\BlueStacks_bgp64"),StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Runtime layout differs");
  }
  var json=new JavaScriptSerializer();var state=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(Path.Combine(project,@"docs\react-ui-runtime.json")));
  if(!Equals(state["status"],"applied"))throw new InvalidDataException("UI installation unfinished");
  string folder=Path.GetFullPath(Path.Combine(project,Convert.ToString(state["appFolder"]))),prefix=Path.Combine(project,"apps")+"\\";
  if(!folder.StartsWith(prefix,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Unexpected UI package location");
  string manifest=Path.Combine(folder,"manifest.json");if(Hash(manifest)!=Convert.ToString(state["manifestSha256"]))throw new InvalidDataException("UI manifest hash differs");
  var data=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(manifest));if(!Equals(data["build"],"react-liquid-obsidian-v5")&&!Equals(data["build"],"react-electric-loading-v6"))throw new InvalidDataException("Unexpected UI package");
  foreach(Dictionary<string,object> entry in (IEnumerable)data["files"]){string path=Path.GetFullPath(Path.Combine(folder,Convert.ToString(entry["path"])));if(!path.StartsWith(folder+"\\",StringComparison.OrdinalIgnoreCase)||Hash(path)!=Convert.ToString(entry["sha256"]))throw new InvalidDataException("UI package file differs");}
  Process.Start(new ProcessStartInfo(Path.Combine(folder,"Cries.Instances.Host.exe"),"\""+project+"\" \""+Path.Combine(folder,"ui")+"\""){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=folder});return 0;
 }catch(Exception error){try{if(project!=null){string logs=Path.Combine(project,@"inspect\web-ui");Directory.CreateDirectory(logs);File.WriteAllText(Path.Combine(logs,"entry-error.txt"),error.ToString());}}catch{}return 1;}}
}
