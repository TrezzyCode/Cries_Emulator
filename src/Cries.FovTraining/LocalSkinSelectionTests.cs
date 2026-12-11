using System;using System.IO;
namespace Cries.FovTraining {
 internal static class LocalSkinSelectionTests {
  static int count;static void Check(bool yes,string label){if(!yes)throw new Exception(label);count++;}
  static int Main(){try{
   bool on;string name;
   Check(LocalSkinSelection.Parse("{\"schema\":1,\"enabled\":true,\"knife\":\"cs-karambit\"}",out on,out name)&&on&&name=="cs-karambit","valid");
   Check(LocalSkinSelection.Parse("{\"schema\":1,\"enabled\":false,\"knife\":\"original\"}",out on,out name)&&!on&&name=="original","disabled valid");
   Check(!LocalSkinSelection.Parse("{\"schema\":2,\"enabled\":true,\"knife\":\"cs-karambit\"}",out on,out name)&&!on,"schema");
   Check(!LocalSkinSelection.Parse("{\"schema\":1,\"enabled\":\"true\",\"knife\":\"cs-karambit\"}",out on,out name)&&!on,"enabled type");
   Check(!LocalSkinSelection.Parse("{\"schema\":1,\"enabled\":true,\"knife\":\"other\"}",out on,out name)&&!on,"unknown skin");
   Check(!LocalSkinSelection.Parse("{\"schema\":1,\"enabled\":true}",out on,out name)&&!on,"missing knife");
   Check(!LocalSkinSelection.Parse("garbage",out on,out name)&&!on,"garbage");
   Check(!LocalSkinSelection.Parse(null,out on,out name)&&!on,"null");
   Check(!LocalSkinSelection.Parse(new string('x',5000),out on,out name),"oversize");
   string dir=Path.Combine(Path.GetTempPath(),"cries-selection-"+Guid.NewGuid().ToString("N"));
   try{
    var selection=new LocalSkinSelection(dir,"Android_1");selection.Refresh();Check(!selection.WantsCsKnife,"missing file");
    string file=Path.Combine(dir,"profiles","localskin","Android_1.json");Directory.CreateDirectory(Path.GetDirectoryName(file));
    File.WriteAllText(file,"{\"schema\":1,\"enabled\":true,\"knife\":\"cs-karambit\"}");selection.Refresh();Check(selection.WantsCsKnife,"enabled");
    File.WriteAllText(file,"{\"schema\":1,\"enabled\":false,\"knife\":\"cs-karambit\"}");File.SetLastWriteTimeUtc(file,DateTime.UtcNow.AddSeconds(5));selection.Refresh();Check(!selection.WantsCsKnife,"disabled applies");
    File.WriteAllText(file,"broken");File.SetLastWriteTimeUtc(file,DateTime.UtcNow.AddSeconds(10));selection.Refresh();Check(!selection.WantsCsKnife,"corrupt disables");
    File.Delete(file);selection.Refresh();Check(!selection.WantsCsKnife,"deleted disables");
   }finally{try{Directory.Delete(dir,true);}catch(IOException){}}
   Console.WriteLine("{\"passed\":"+count+",\"scope\":\"Owned local skin selection parser; not game acceptance\"}");return 0;
  }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
 }
}
