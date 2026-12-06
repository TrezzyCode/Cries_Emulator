using System;
using System.Collections.Generic;
using Cries.WebHost;
class InstanceBackendTests {
 static int passed;static void Check(bool value){if(!value)throw new Exception("Owned instance guard regression");passed++;}
 static void Refuse(Action action){try{action();}catch(ArgumentException){passed++;return;}catch(InvalidOperationException){passed++;return;}throw new Exception("Unsafe instance action accepted");}
 static int Main(){try{
  foreach(string id in new[]{"Android","Android_1","Android_225"})Check(InstanceRules.Id(id)==id);
  foreach(string bad in new[]{"",null,"..","Android/../Android_1","Android_1\\Config","Android_1_bgpx","Android_1?","Android_1 ","C:\\Android","Android_１２"})Refuse(()=>InstanceRules.Id(bad));
  foreach(string name in new[]{"Cries 主实例","Cries 03","训练  🎮"})Check(InstanceRules.Name(" "+name+" ")==name);
  foreach(string bad in new[]{"",null,"  ","a/b","a\\b","a\nb",new string('x',49)})Refuse(()=>InstanceRules.Name(bad));
  InstanceRules.Resources(1,512,8,16384);passed++;InstanceRules.Resources(8,16384,8,16384);passed++;
  foreach(var pair in new[]{new[]{0,4096},new[]{9,4096},new[]{4,511},new[]{4,16385}})Refuse(()=>InstanceRules.Resources(pair[0],pair[1],8,16384));
  var ledger=new List<CreatedInstance>{new CreatedInstance{id="Android_2",name="Cries 03"}};
  var item=new InstanceItem{id="Android_2",name="Cries 03"};InstanceRules.Delete(item,ledger,"Cries 03");passed++;
  item.running=true;Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 03"));item.running=false;
  item.protectedInstance=true;Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 03"));item.protectedInstance=false;
  Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 02"));Refuse(()=>InstanceRules.Delete(item,new List<CreatedInstance>(),"Cries 03"));
  ledger.Add(new CreatedInstance{id="Android_3",parent="Android_2"});Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 03"));ledger[1].deleted=true;InstanceRules.Delete(item,ledger,"Cries 03");passed++;
  item.id="Android_1";Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 03"));item.id="Android";Refuse(()=>InstanceRules.Delete(item,ledger,"Cries 03"));
  Console.WriteLine("{\"passed\":"+passed+",\"scope\":\"Owned instance identifier, resource and protected-delete guards; no registry writes or agent requests\"}");return 0;
 }catch(Exception error){Console.Error.WriteLine(error);return 1;}}
}
