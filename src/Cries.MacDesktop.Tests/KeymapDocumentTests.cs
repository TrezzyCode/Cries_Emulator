using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;
namespace Cries.Desktop {
 class KeymapDocumentTests {
  static void Check(bool condition,string label){if(!condition)throw new Exception(label);Console.WriteLine("PASS "+label);}
  static int Main(string[] args){try{
   var root=Path.GetFullPath(args[0]);Directory.CreateDirectory(root);var target=Path.Combine(root,"runtime.cfg");var backup=Path.Combine(root,"backups");
   var text="{\n \"ControlSchemes\":[{\"Name\":\"成熟方案\",\"Selected\":true,\"Tweaks\":{\"FutureField\":[1,2,3]},\"GameControls\":[{\"Type\":\"Tap\",\"Key\":\"R\",\"X\":93.42,\"Y\":14.35,\"Unknown\":{\"nested\":true}}]}],\"FutureRoot\":{\"preserve\":7}}\n";
   var original=new UTF8Encoding(true).GetPreamble().Concat(Encoding.UTF8.GetBytes(text)).ToArray();File.WriteAllBytes(target,original);
   var d=new KeymapDocument(target);Check(d.Bytes().SequenceEqual(original),"untouched bytes and BOM preserved");Check(!d.Save(backup)&&!Directory.Exists(backup),"no-op save does not write or create backup");
   d.Set(0,"X",50.0);d.Set(0,"X",93.42);Check(!d.Dirty&&d.Bytes().SequenceEqual(original),"reverting an edit restores no-op byte identity");
   d.Set(0,"Key","F");d.Save(backup);var saved=File.ReadAllText(target);Check(saved.Contains("FutureRoot")&&saved.Contains("FutureField")&&saved.Contains("nested"),"unknown fields and Tweaks preserved after real edit");Check(Directory.GetFiles(backup).Length==1&&File.ReadAllBytes(Directory.GetFiles(backup)[0]).SequenceEqual(original),"backup is exact pre-edit bytes");
   var reopened=new KeymapDocument(target);Check(KeymapDocument.Text(reopened.Controls[0],"Key")=="F","saved binding reads back");
   reopened.Set(0,"Key","G");var external=Encoding.UTF8.GetBytes(text.Replace("93.42","92.42"));File.WriteAllBytes(target,external);bool rejected=false;try{reopened.Save(backup);}catch(IOException){rejected=true;}Check(rejected&&File.ReadAllBytes(target).SequenceEqual(external),"external edits reject overwrite");
   var source=Path.Combine(root,"import.cfg");File.WriteAllText(source,text.Replace("\"R\"","\"Q\""),new UTF8Encoding(false));var inputBytes=File.ReadAllBytes(source);var imported=KeymapDocument.Import(target,source);imported.Save(backup);Check(File.ReadAllBytes(source).SequenceEqual(inputBytes)&&KeymapDocument.Text(new KeymapDocument(target).Controls[0],"Key")=="Q","import writes target and preserves source");
   var export=Path.Combine(root,"export.cfg");new KeymapDocument(target).Export(export);Check(File.ReadAllBytes(target).SequenceEqual(File.ReadAllBytes(export)),"untouched export is exact");
   bool invalid=false;try{new KeymapDocument(target).Set(0,"NewUnintendedField",1);}catch(InvalidOperationException){invalid=true;}Check(invalid,"invalid control property is rejected");
   Console.WriteLine("10 keymap data safety checks passed.");return 0;
  }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
 }
}
