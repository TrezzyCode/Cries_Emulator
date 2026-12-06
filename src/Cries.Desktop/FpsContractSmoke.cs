using System;
using System.IO;
using System.Reflection;
using System.Runtime.Serialization;
class FpsContractSmoke {
 static void Require(bool b,string s){if(!b)throw new Exception(s);}
 static int Main(string[] args){try{
  AppDomain.CurrentDomain.AssemblyResolve+=(s,e)=>{string p=Path.Combine(args[1],new AssemblyName(e.Name).Name+".dll");return File.Exists(p)?Assembly.LoadFrom(p):null;};
  var asm=Assembly.LoadFrom(args[0]);var t=asm.GetType("BlueStacks.Common.EngineSettingBaseViewModel",true);
  var client=Assembly.LoadFrom(Path.Combine(args[1],"Bluestacks.exe"));var concrete=client.GetType("BlueStacks.BlueStacksUI.EngineSettingViewModel",true);
  var o=FormatterServices.GetUninitializedObject(concrete);var rate=t.GetProperty("FrameRate");var max=t.GetProperty("MaxFPS");var high=t.GetProperty("EnableHighFrameRates");
  rate.SetValue(o,240,null);high.SetValue(o,true,null);Require((int)max.GetValue(o,null)==1000,"High max must be 1000");Require((int)rate.GetValue(o,null)==240,"Enabling high mode must preserve target");
  rate.SetValue(o,1000,null);high.SetValue(o,false,null);Require((int)max.GetValue(o,null)==60,"Normal max must be 60");Require((int)rate.GetValue(o,null)==60,"Disabling must clamp to60");
  rate.SetValue(o,30,null);high.SetValue(o,false,null);Require((int)rate.GetValue(o,null)==30,"Lower targets must be preserved");
  high.SetValue(o,true,null);Require((int)max.GetValue(o,null)==1000&&(int)rate.GetValue(o,null)==30,"Re-enable must expand range without forcing1000");
  Console.WriteLine("Patched original VM: 60/1000 range, clamp and preserve-target checks passed; no constructor or settings-save invoked.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
