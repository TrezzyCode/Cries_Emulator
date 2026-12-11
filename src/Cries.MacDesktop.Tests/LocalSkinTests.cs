using System;using System.IO;using System.Windows;using Cries.Desktop;
class LocalSkinTests {
 static int count;static void Check(bool yes,string label){if(!yes)throw new Exception(label);count++;}
 [STAThread]static int Main(){try{
  string dir=Path.Combine(Path.GetTempPath(),"cries-localskin-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(dir);
  try{
   string path=LocalSkinStore.Location(dir,"Android_1");Check(path.EndsWith(@"profiles\localskin\Android_1.json"),"location");
   bool bad=false;try{LocalSkinStore.Location(dir,"..\\x");}catch(ArgumentException){bad=true;}Check(bad,"instance traversal rejected");
   var empty=new LocalSkinStore(path);Check(!empty.Enabled&&empty.Knife==LocalSkinStore.Original,"missing file is disabled/original");
   empty.Enabled=true;empty.Knife=LocalSkinStore.CsKarambit;empty.Save();
   var back=new LocalSkinStore(path);Check(back.Enabled&&back.Knife==LocalSkinStore.CsKarambit,"round trip");
   Check(File.ReadAllText(path)=="{\"schema\":1,\"enabled\":true,\"knife\":\"cs-karambit\"}","exact bytes");
   Check(!File.Exists(path+".tmp"),"no temp left");
   empty.Knife="evil";bad=false;try{empty.Save();}catch(ArgumentException){bad=true;}Check(bad,"unknown skin rejected");
   File.WriteAllText(path,"{\"schema\":1,\"enabled\":true,\"knife\":\"..\\\\x\"}");var wrong=new LocalSkinStore(path);Check(!wrong.Enabled&&wrong.Knife==LocalSkinStore.Original,"unknown skin on disk ignored");
   File.WriteAllText(path,"not json");var junk=new LocalSkinStore(path);Check(!junk.Enabled,"corrupt file disabled");
   File.WriteAllText(path,new string(' ',5000));var big=new LocalSkinStore(path);Check(!big.Enabled,"oversize file disabled");
  }finally{try{Directory.Delete(dir,true);}catch(IOException){}}
  Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned local skin selection store round trip and rejection checks; not game acceptance\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
