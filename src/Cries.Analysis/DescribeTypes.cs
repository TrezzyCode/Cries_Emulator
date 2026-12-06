using System;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using dnlib.DotNet;
class DescribeTypes {
 static int Main(string[] args) { try { using(var m=ModuleDefMD.Load(args[0])) {
  var re=new Regex(args[1]); var data=m.GetTypes().Where(t=>re.IsMatch(t.FullName)).Select(t=>new {
   name=t.FullName,baseType=t.BaseType==null?null:t.BaseType.FullName,
   fields=t.Fields.Select(f=>new {name=f.Name.String,type=f.FieldType.FullName,access=f.Attributes.ToString()}),
   properties=t.Properties.Select(p=>new {name=p.Name.String,type=p.PropertySig.ToString()}),
   methods=t.Methods.Select(x=>new {name=x.FullName,access=x.Attributes.ToString()})});
  File.WriteAllText(args[2],new JavaScriptSerializer{MaxJsonLength=int.MaxValue}.Serialize(data)); } return 0;
 } catch(Exception e){Console.Error.WriteLine(e.Message);return 1;} }
}
