using System;using System.Globalization;using Cries.Desktop;
class NativeInputLogTests {
 static int count;static void Check(bool value,string text){if(!value)throw new Exception(text);count++;}
 static string Line(string time,string pid,string vm,string package){return "2026-12-06 "+time+" "+pid+":0000000E (HD-Player) INFO: "+vm+": Package name is "+package+"\r\n";}
 static int Main(){try{
  DateTime started=DateTime.SpecifyKind(DateTime.ParseExact("2026-12-06 16:00:00","yyyy-MM-dd HH:mm:ss",CultureInfo.InvariantCulture),DateTimeKind.Local).ToUniversalTime();
  string game=Line("16:00:01.000","123","Android_1","com.axlebolt.standoff2"),home=Line("16:00:19.000","123","Android_1","com.bluestacks.appmart");
  var result=NativeKeymapLog.Parse(game+home,123,"Android_1",started);Check(result!=null&&result.ConflictingHome("com.axlebolt.standoff2"),"late native home supersedes earlier successful client/game initialization");
  string stamp=result.Stamp;Check(NativeKeymapLog.Parse(game+home,123,"Android_1",started).Stamp==stamp,"observation stamp is stable across rereads");
  result=NativeKeymapLog.Parse(home+game,123,"Android_1",started);Check(result.Package=="com.axlebolt.standoff2"&&!result.ConflictingHome("com.axlebolt.standoff2"),"serial log order describes the last queued native configuration");
  Check(NativeKeymapLog.Parse(home,124,"Android_1",started)==null,"foreign process ignored");Check(NativeKeymapLog.Parse(home,123,"Android_2",started)==null,"foreign instance ignored");Check(NativeKeymapLog.Parse(home,123,"Android_1",started.AddMinutes(1))==null,"reused PID cannot inherit records from before current process start");
  Check(NativeKeymapLog.Parse(game+Line("16:00:20.000","124","Android_1","com.bluestacks.appmart"),123,"Android_1",started).Package=="com.axlebolt.standoff2","later unrelated process does not override current game observation");
  Check(NativeKeymapLog.Parse("prefix "+home,123,"Android_1",started)==null,"partial first tail line cannot fabricate a native event");Check(NativeKeymapLog.Parse("2026-12-06 16:00:20.000 123:0000000E (HD-Player) INFO: Android_1: Got response: Package name is com.bluestacks.appmart",123,"Android_1",started)==null,"quoted diagnostic text is not a native configuration event");
  Check(NativeKeymapLog.Parse(home.Replace("16:00:19","99:99:99"),123,"Android_1",started)==null,"invalid timestamp ignored");Check(NativeKeymapLog.Parse(null,123,"Android_1",started)==null,"missing log gives no repair permission");Check(!new NativeKeymapObservation("com.android.vending","x").ConflictingHome("com.axlebolt.standoff2"),"only the observed legacy home package can qualify");
  Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned current-PID/current-instance native late-home log evidence; no process or game input writes\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
