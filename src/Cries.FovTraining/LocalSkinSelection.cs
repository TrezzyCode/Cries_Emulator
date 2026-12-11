using System;using System.Collections.Generic;using System.IO;using System.Web.Script.Serialization;
namespace Cries.FovTraining {
 // User-facing local skin selection written by the desktop settings page.
 // Read-only here: it can only ask the existing bounded knife lease to be
 // renewed; every native guard and revocation still applies.
 internal sealed class LocalSkinSelection {
  readonly string file;long stamp=-1;bool enabled;string knife="original";
  internal bool OwnsLease;
  internal LocalSkinSelection(string root,string vm){file=Path.Combine(root,"profiles","localskin",vm+".json");}
  internal bool WantsCsKnife{get{return enabled&&knife=="cs-karambit";}}
  internal static bool Parse(string json,out bool on,out string selected){
   on=false;selected="original";
   try{
    if(json==null||json.Length>4096)return false;
    var map=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(json);
    object schema,flag,name;
    if(map==null||!map.TryGetValue("schema",out schema)||!(schema is int)||(int)schema!=1)return false;
    if(!map.TryGetValue("enabled",out flag)||!(flag is bool))return false;
    if(!map.TryGetValue("knife",out name)||!(name is string))return false;
    string value=(string)name;if(value!="original"&&value!="cs-karambit")return false;
    on=(bool)flag;selected=value;return true;
   }catch(Exception){on=false;selected="original";return false;}
  }
  internal void Refresh(){
   try{
    if(!File.Exists(file)){stamp=-1;enabled=false;knife="original";return;}
    long modified=File.GetLastWriteTimeUtc(file).Ticks;if(modified==stamp)return;stamp=modified;
    if(new FileInfo(file).Length>4096){enabled=false;return;}
    bool on;string selected;if(!Parse(File.ReadAllText(file),out on,out selected)){enabled=false;knife="original";return;}
    enabled=on;knife=selected;
   }catch(IOException){stamp=-1;}catch(UnauthorizedAccessException){stamp=-1;}
  }
 }
}
