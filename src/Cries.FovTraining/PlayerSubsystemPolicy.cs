using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 internal static class PlayerSubsystemPolicy {
  public static bool Evaluate(string policy,string keymap,out string reason){
   reason="invalid-policy-or-keymap";
   try{
    var json=new JavaScriptSerializer{MaxJsonLength=4000000};var p=json.Deserialize<Dictionary<string,object>>(policy);
    if(!Equals(p["schema"],1)||!Equals(p["instance"],"Android_1")||!Equals(p["package"],"com.axlebolt.standoff2"))return false;
    if(!Equals(p["disableUnusedHostAccelerometerPolling"],true)){reason="disabled";return false;}
    var k=json.Deserialize<Dictionary<string,object>>(keymap);int count=0;
    foreach(Dictionary<string,object> scheme in (IEnumerable)k["ControlSchemes"])
     foreach(Dictionary<string,object> control in (IEnumerable)scheme["GameControls"]){
      object value;if(!control.TryGetValue("Type",out value)){reason="unrecognized-keymap";return false;}
      string type=Convert.ToString(value);if(type!="Dpad"&&type!="Pan"&&type!="Swipe"&&type!="Tap"){reason="sensor-or-unrecognized-control";return false;}count++;
     }
    if(count==0){reason="empty-keymap";return false;}reason="enabled-known-so2-keymap";return true;
   }catch{return false;}
  }
  public static bool Read(string root,out string reason){
   try{return Evaluate(File.ReadAllText(Path.Combine(root,@"profiles\performance\host-subsystems-v1.json")),File.ReadAllText(Path.Combine(root,@"runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg")),out reason);}
   catch{reason="missing-policy-or-keymap";return false;}
  }
 }
}
