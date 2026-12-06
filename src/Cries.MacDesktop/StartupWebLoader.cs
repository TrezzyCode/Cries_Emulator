using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using System.Windows;
namespace Cries.Desktop {
 internal static class StartupWebLoader {
  static string Hash(string file){using(var stream=File.OpenRead(file))using(var hash=SHA256.Create())return BitConverter.ToString(hash.ComputeHash(stream)).Replace("-","");}
  public static FrameworkElement Create(string project,UIElement fallback,string instance){
   string preferences=Path.Combine(project,@"runtime\BlueStacks_bgp64\Client\Cries","preferences-"+instance+".json");try{if(File.Exists(preferences)&&new JavaScriptSerializer().Deserialize<DesktopPreferences>(File.ReadAllText(preferences)).ReduceMotion)return fallback as FrameworkElement;}catch{}
   string statePath=Path.Combine(project,@"docs\react-ui-runtime.json");if(!File.Exists(statePath))return fallback as FrameworkElement;
   var json=new JavaScriptSerializer();var record=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(statePath));if(!Equals(record["status"],"applied"))return fallback as FrameworkElement;
   string folder=Path.GetFullPath(Path.Combine(project,Convert.ToString(record["appFolder"])));if(!folder.StartsWith(Path.Combine(project,"apps")+"\\",StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Unexpected loading package folder");
   string path=Path.Combine(folder,"manifest.json");if(Hash(path)!=Convert.ToString(record["manifestSha256"]))throw new InvalidDataException("Loading package manifest differs");
   var manifest=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(path));if(!Equals(manifest["build"],"react-electric-loading-v6"))return fallback as FrameworkElement;
   foreach(Dictionary<string,object> entry in (IEnumerable)manifest["files"]){string file=Path.GetFullPath(Path.Combine(folder,Convert.ToString(entry["path"])));if(!file.StartsWith(folder+"\\",StringComparison.OrdinalIgnoreCase)||Hash(file)!=Convert.ToString(entry["sha256"]))throw new InvalidDataException("Loading asset differs");}
   Assembly.LoadFrom(Path.Combine(folder,"Microsoft.Web.WebView2.Core.dll"));Assembly.LoadFrom(Path.Combine(folder,"Microsoft.Web.WebView2.Wpf.dll"));
   return (FrameworkElement)Assembly.LoadFrom(Path.Combine(folder,"Cries.BootWeb.dll")).GetType("Cries.BootWeb.Entry",true).GetMethod("Create").Invoke(null,new object[]{project,fallback,instance});
  }
 }
}
