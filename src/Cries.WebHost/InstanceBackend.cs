using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Management;
using System.Net.Http;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Xml;
using Microsoft.Win32;

namespace Cries.WebHost {
 public sealed class InstanceItem {
  public string id,name,mode;public bool compatible,running,isDefault,protectedInstance;public int cpu,memory,width,height,dpi;
  public object Wire(){return new Dictionary<string,object>{{"id",id},{"name",name},{"mode",mode},{"compatible",compatible},{"running",running},{"isDefault",isDefault},{"protected",protectedInstance},{"cpu",cpu},{"memory",memory}};}
 }
 public sealed class InstanceLedger {public int schema=1;public List<CreatedInstance> entries=new List<CreatedInstance>();}
 public sealed class CreatedInstance {public string id,parent,name,createdUtc;public bool deleted;}
 public static class InstanceRules {
  public static string Id(string value){if(value==null||!Regex.IsMatch(value,@"^Android(?:_[0-9]{1,6})?$"))throw new ArgumentException("实例标识无效。");return value;}
  public static string Name(string value){value=(value??"").Trim();if(value.Length<1||value.Length>48||value.IndexOfAny(Path.GetInvalidFileNameChars())>=0||value.Any(char.IsControl))throw new ArgumentException("实例名称应为 1–48 个有效字符。");return value;}
  public static void Resources(int cpu,int memory,int cpuMax,int memoryMax){if(cpu<1||cpu>cpuMax||memory<512||memory>memoryMax)throw new ArgumentException("CPU 或内存超出可用范围。");}
  public static void Delete(InstanceItem item,IEnumerable<CreatedInstance> ledger,string confirmation){
   Id(item.id);if(item.isDefault||item.protectedInstance||item.id=="Android"||item.id=="Android_1")throw new InvalidOperationException("默认或现有实例受保护。");
   if(item.running)throw new InvalidOperationException("请先停止实例。");
   if(confirmation!=item.name)throw new InvalidOperationException("实例名称确认不匹配。");
   if(!ledger.Any(x=>x.id==item.id&&!x.deleted)||ledger.Any(x=>x.parent==item.id&&!x.deleted))throw new InvalidOperationException("实例来源未知，或仍被其他实例引用。");
  }
 }
 public sealed class InstanceBackend {
  readonly string project,user,ledgerPath;readonly bool readOnly;readonly SemaphoreSlim mutation=new SemaphoreSlim(1,1);
  static readonly JavaScriptSerializer Json=new JavaScriptSerializer{MaxJsonLength=1024*1024};
  const string Key=@"SOFTWARE\BlueStacks_bgp64";
  public int CpuMax {get{return Math.Max(1,Environment.ProcessorCount);}}
  public int MemoryMax {get;private set;}
  public InstanceBackend(string root,bool onlyRead){
   project=Path.GetFullPath(root);user=Path.Combine(project,@"runtime\BlueStacks_bgp64");ledgerPath=Path.Combine(project,@"profiles\instances\created.json");readOnly=onlyRead;
   using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var key=hive.OpenSubKey(Key)){
    if(key==null||Convert.ToString(key.GetValue("Version"))!="4.220.0.4001"||!Path.GetFullPath(Convert.ToString(key.GetValue("UserDefinedDir"))).Equals(user,StringComparison.OrdinalIgnoreCase))throw new InvalidOperationException("没有找到匹配的 Cries 运行环境。");
   }
   MemoryMax=32768;try{using(var search=new ManagementObjectSearcher("SELECT TotalPhysicalMemory FROM Win32_ComputerSystem"))using(var rows=search.Get())foreach(ManagementObject row in rows)MemoryMax=(int)Math.Max(512,Math.Min(32768,Convert.ToUInt64(row["TotalPhysicalMemory"])/1048576UL-1024));}catch{MemoryMax=4096;}
  }
  static int Integer(RegistryKey key,string name,int fallback){try{return Convert.ToInt32(key.GetValue(name,fallback));}catch{return fallback;}}
  InstanceLedger Ledger(){if(!File.Exists(ledgerPath))return new InstanceLedger();var value=Json.Deserialize<InstanceLedger>(File.ReadAllText(ledgerPath));if(value==null||value.schema!=1||value.entries==null)throw new InvalidDataException("实例保护记录无法读取，未进行任何更改。");return value;}
  void Save(InstanceLedger ledger){Directory.CreateDirectory(Path.GetDirectoryName(ledgerPath));string temp=ledgerPath+"."+Guid.NewGuid().ToString("N")+".tmp";try{File.WriteAllText(temp,Json.Serialize(ledger),new UTF8Encoding(false));if(File.Exists(ledgerPath))File.Replace(temp,ledgerPath,null);else File.Move(temp,ledgerPath);}finally{if(File.Exists(temp))File.Delete(temp);}}
  static HashSet<string> Running(){
   var found=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
   using(var query=new ManagementObjectSearcher("SELECT CommandLine FROM Win32_Process WHERE Name='Bluestacks.exe' OR Name='HD-Player.exe'"))using(var processes=query.Get())foreach(ManagementObject process in processes){string line=Convert.ToString(process["CommandLine"]);var match=Regex.Match(line,@"(?:^|\s)-(?:vmname|instance)\s+""?(Android(?:_[0-9]+)?)""?(?=\s|$)",RegexOptions.IgnoreCase);if(match.Success)found.Add(match.Groups[1].Value);}
   return found;
  }
  public List<InstanceItem> Items(){
   var running=Running();var ledger=Ledger();var result=new List<InstanceItem>();
   using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var guests=hive.OpenSubKey(Key+@"\Guests")){
    if(guests==null)throw new InvalidDataException("无法读取实例列表。");
    foreach(string id in guests.GetSubKeyNames().Where(n=>Regex.IsMatch(n,@"^Android(?:_[0-9]+)?$"))){
     if(!File.Exists(Path.Combine(user,"Engine",id,id+".bstk")))continue;
     using(var guest=guests.OpenSubKey(id))using(var config=guest.OpenSubKey("Config"))using(var frame=guest.OpenSubKey(@"FrameBuffer\0")){
      string boot=Convert.ToString(guest.GetValue("BootParameters"));bool compatible=Regex.IsMatch(boot,@"(?:^|\s)abivalue=7(?=\s|$)");var dpi=Regex.Match(boot,@"(?:^|\s)DPI=([0-9]+)(?=\s|$)",RegexOptions.IgnoreCase);
      string display=config==null?"":Convert.ToString(config.GetValue("DisplayName"));
      if(string.IsNullOrWhiteSpace(display)||display.IndexOf("BlueStacks",StringComparison.OrdinalIgnoreCase)>=0)display=id=="Android_1"?"Cries 主实例":id=="Android"?"Cries 基础实例":"Cries "+id.Substring(8);
      var item=new InstanceItem{id=id,name=display,compatible=compatible,mode=compatible?"N-64 (32 bit apps)":"其他 Android 模式",isDefault=id=="Android_1",running=running.Contains(id),cpu=config==null?4:Integer(config,"VCPUs",4),memory=Integer(guest,"Memory",4096),width=frame==null?0:Integer(frame,"GuestWidth",0),height=frame==null?0:Integer(frame,"GuestHeight",0),dpi=dpi.Success?int.Parse(dpi.Groups[1].Value):0};
      item.protectedInstance=id=="Android"||id=="Android_1"||!ledger.entries.Any(x=>x.id==id&&!x.deleted);result.Add(item);
     }
    }
   }
   return result.OrderByDescending(x=>x.isDefault).ThenBy(x=>x.id).ToList();
  }
  InstanceItem Item(string id){InstanceRules.Id(id);var item=Items().SingleOrDefault(x=>x.id==id);if(item==null)throw new InvalidOperationException("实例已不存在，请刷新列表。");return item;}
  public object Snapshot(){var items=Items();var main=items.FirstOrDefault(x=>x.isDefault);bool reduce=false;try{var preferences=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(Path.Combine(user,@"Client\Cries\preferences-Android_1.json")));object value;if(preferences.TryGetValue("ReduceMotion",out value))reduce=Convert.ToBoolean(value);}catch{}return new {preview=false,cpuMax=CpuMax,memoryMax=MemoryMax,defaults=new{cpu=Math.Max(1,Math.Min(CpuMax,main==null?4:main.cpu)),memory=Math.Max(512,Math.Min(MemoryMax,main==null?4096:main.memory))},reduceMotion=reduce,instances=items.Select(x=>x.Wire()).ToArray()};}
  static string String(Dictionary<string,object> value,string name){object result;return value.TryGetValue(name,out result)?Convert.ToString(result):"";}
  bool HasDiskDependents(string id){
   string engine=Path.Combine(user,"Engine"),own=Path.Combine(engine,InstanceRules.Id(id)),file=Path.Combine(own,id+".bstk");
   var settings=new XmlReaderSettings{DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null};
   Func<string,XmlDocument> read=path=>{var document=new XmlDocument{XmlResolver=null};using(var reader=XmlReader.Create(path,settings))document.Load(reader);return document;};
   try{
    var owned=new HashSet<string>(StringComparer.OrdinalIgnoreCase);var document=read(file);
    foreach(XmlNode node in document.SelectNodes("//*[local-name()='HardDisk']")){
     var location=node.Attributes["location"];var uuid=node.Attributes["uuid"];if(location==null||uuid==null)continue;
     string path=Path.GetFullPath(Path.Combine(own,location.Value));if(path.StartsWith(own+"\\",StringComparison.OrdinalIgnoreCase))owned.Add(uuid.Value);
    }
    if(owned.Count==0)return true; // An unknown storage layout is protected.
    foreach(string directory in Directory.GetDirectories(engine)){
     string other=Path.GetFileName(directory);if(other==id||!Regex.IsMatch(other,@"^Android(?:_[0-9]+)?$"))continue;
     string config=Path.Combine(directory,other+".bstk");if(!File.Exists(config))continue;
     foreach(XmlNode node in read(config).SelectNodes("//*"))foreach(XmlAttribute attribute in node.Attributes){if(attribute.LocalName=="uuid"&&owned.Contains(attribute.Value))return true;if(attribute.LocalName=="location"&&Path.GetFullPath(Path.Combine(directory,attribute.Value)).StartsWith(own+"\\",StringComparison.OrdinalIgnoreCase))return true;}
    }
    return false;
   }catch{return true;}
  }
  static int Number(Dictionary<string,object> value,string name){object result;if(!value.TryGetValue(name,out result)||result is bool)throw new ArgumentException("缺少资源数值。");double number=Convert.ToDouble(result);if(double.IsNaN(number)||double.IsInfinity(number)||number!=Math.Truncate(number)||number<int.MinValue||number>int.MaxValue)throw new ArgumentException("资源数值必须为整数。");return (int)number;}
  async Task<Dictionary<string,object>> Agent(string endpoint,Dictionary<string,string> form,int seconds){
   if(!new[]{"createInstance","deleteInstance","stopInstance"}.Contains(endpoint))throw new ArgumentException("不支持的实例服务操作。");
   string token;int port;using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var root=hive.OpenSubKey(Key))using(var config=root.OpenSubKey("Config")){token=Convert.ToString(root.GetValue("ApiToken"));port=Integer(config,"AgentServerPort",0);}
   if(port<1||port>65535||string.IsNullOrWhiteSpace(token))throw new InvalidOperationException("模拟器实例服务尚未就绪。");
   using(var handler=new HttpClientHandler{UseProxy=false,AllowAutoRedirect=false})using(var client=new HttpClient(handler)){client.Timeout=TimeSpan.FromSeconds(seconds);client.DefaultRequestHeaders.TryAddWithoutValidation("x_api_token",token);token=null;
    using(var body=new FormUrlEncodedContent(form))using(var response=await client.PostAsync("http://127.0.0.1:"+port+"/"+endpoint,body)){
     if(!response.IsSuccessStatusCode)throw new IOException("实例服务未完成操作，请刷新后重试。");string text=await response.Content.ReadAsStringAsync();if(text.Length>1024*1024)throw new InvalidDataException("实例服务响应异常。");return string.IsNullOrWhiteSpace(text)?new Dictionary<string,object>():Json.Deserialize<Dictionary<string,object>>(text);
    }
   }
  }
  static void Success(Dictionary<string,object> reply){object ok;if(!reply.TryGetValue("success",out ok)||!Convert.ToBoolean(ok))throw new InvalidOperationException("实例服务未完成操作。请查看日志并刷新列表。");}
  async Task Start(string id){var item=Item(id);if(!item.compatible)throw new InvalidOperationException("此版本仅启动 N-64 (32 bit apps) 实例。");string exe=Path.Combine(project,"Cries.exe");if(!File.Exists(exe))throw new FileNotFoundException("Cries 启动器未安装。");
   Process.Start(new ProcessStartInfo(exe,"--instance "+id){UseShellExecute=true,WorkingDirectory=project});
   for(int i=0;i<40;i++){if(Running().Contains(id))return;await Task.Delay(500);}throw new TimeoutException("实例尚未完成启动，请稍后刷新或查看日志。");
  }
  async Task Stop(string id){var item=Item(id);if(!item.running)return;try{await Agent("stopInstance",new Dictionary<string,string>{{"vmname",id}},10);}catch(HttpRequestException){}for(int i=0;i<40;i++){if(!Running().Contains(id))return;await Task.Delay(500);}throw new TimeoutException("实例仍在退出，未强制结束进程。");}
  void Rename(string id,string requested){var item=Item(id);string name=InstanceRules.Name(requested);if(Items().Any(x=>x.id!=id&&x.name.Equals(name,StringComparison.OrdinalIgnoreCase)))throw new ArgumentException("实例名称已被使用。");using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))using(var config=hive.OpenSubKey(Key+@"\Guests\"+id+@"\Config",true)){if(config==null)throw new InvalidDataException("实例配置不存在。");config.SetValue("DisplayName",name,RegistryValueKind.String);if(Convert.ToString(config.GetValue("DisplayName"))!=name)throw new IOException("实例名称回读不一致。");}var ledger=Ledger();var entry=ledger.entries.FirstOrDefault(x=>x.id==item.id&&!x.deleted);if(entry!=null){entry.name=name;Save(ledger);}}
  async Task Create(Dictionary<string,object> payload){
   string name=InstanceRules.Name(String(payload,"name")),source=String(payload,"source");int cpu=Number(payload,"cpu"),memory=Number(payload,"memory");InstanceRules.Resources(cpu,memory,CpuMax,MemoryMax);
   var before=Items();if(before.Any(x=>x.name.Equals(name,StringComparison.OrdinalIgnoreCase)))throw new ArgumentException("实例名称已被使用。");
   var basis=string.IsNullOrEmpty(source)?before.SingleOrDefault(x=>x.isDefault):Item(source);if(basis==null||!basis.compatible)throw new InvalidOperationException("缺少兼容的默认实例。");if(!string.IsNullOrEmpty(source)&&basis.running)throw new InvalidOperationException("请先停止来源实例，再进行复制。");
   if(basis.width<320||basis.height<240||basis.dpi<72||basis.dpi>960)throw new InvalidOperationException("无法读取当前显示设置，未创建实例。");
   var settings=new Dictionary<string,object>{{"cpu",cpu},{"ram",memory},{"abi",7},{"dpi",basis.dpi},{"resolutionwidth",basis.width},{"resolutionheight",basis.height}};
   var form=new Dictionary<string,string>{{"vmtype",string.IsNullOrEmpty(source)?"fresh":"clone"},{"vmname",source},{"isMim","true"},{"settings",Json.Serialize(settings)}};if(!string.IsNullOrEmpty(source))form["clonefromvm"]=source;
   var reply=await Agent("createInstance",form,240);Success(reply);object configValue;if(!reply.TryGetValue("vmconfig",out configValue))throw new InvalidDataException("实例可能已创建，请刷新列表后查看日志。");
   var vmconfig=configValue as Dictionary<string,object>??Json.Deserialize<Dictionary<string,object>>(Convert.ToString(configValue));string id=InstanceRules.Id(String(vmconfig,"vmname"));if(before.Any(x=>x.id==id))throw new InvalidDataException("实例服务返回现有标识，未改动其名称或数据。");
   var created=Item(id);if(!created.compatible)throw new InvalidDataException("新实例模式与请求不一致，已保留现场，未自动删除。");
   var ledger=Ledger();ledger.entries.Add(new CreatedInstance{id=id,parent=string.IsNullOrEmpty(source)?"Android":source,name=created.name,createdUtc=DateTime.UtcNow.ToString("o")});Save(ledger);Rename(id,name);
  }
  async Task Delete(string id,string confirmation){var item=Item(id);var ledger=Ledger();InstanceRules.Delete(item,ledger.entries,confirmation);if(HasDiskDependents(id))throw new InvalidOperationException("磁盘仍被引用，或存储关系无法确认，未删除实例。");var reply=await Agent("deleteInstance",new Dictionary<string,string>{{"vmname",id},{"isMim","true"}},120);Success(reply);if(File.Exists(Path.Combine(user,"Engine",id,id+".bstk")))throw new IOException("实例仍在删除，请刷新后确认结果。");ledger.entries.Single(x=>x.id==id&&!x.deleted).deleted=true;Save(ledger);}
  void Shortcut(string id){var item=Item(id);if(!item.compatible)throw new InvalidOperationException("此实例模式不受支持。");string shortcut=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),"Cries - "+InstanceRules.Name(item.name)+".lnk");if(File.Exists(shortcut))throw new IOException("同名快捷方式已存在。");var type=Type.GetTypeFromProgID("WScript.Shell");dynamic shell=Activator.CreateInstance(type);dynamic link=shell.CreateShortcut(shortcut);link.TargetPath=Path.Combine(project,"Cries.exe");link.Arguments="--instance "+id;link.WorkingDirectory=project;link.Description="Cries · "+item.name;link.IconLocation=Path.Combine(project,"Cries.exe")+",0";link.Save();System.Runtime.InteropServices.Marshal.FinalReleaseComObject(link);System.Runtime.InteropServices.Marshal.FinalReleaseComObject(shell);}
  public async Task<object> Execute(string action,Dictionary<string,object> payload){
   if(action=="instances.list")return await Task.Run(()=>Snapshot());
   if(readOnly)throw new InvalidOperationException("只读验证中，未执行实例操作。");
   if(!await mutation.WaitAsync(0))throw new InvalidOperationException("另一个实例操作正在进行。");
   bool owned=false;Mutex gate=null;try{
    gate=new Mutex(false,@"Local\CriesInstanceMutation-bgp64");try{owned=gate.WaitOne(0);}catch(AbandonedMutexException){owned=true;}if(!owned)throw new InvalidOperationException("另一个管理窗口正在处理实例。");
    if(action=="instances.create")await Create(payload);
    else if(action=="instances.start")await Start(String(payload,"id"));
    else if(action=="instances.stop")await Stop(String(payload,"id"));
    else if(action=="instances.rename")Rename(String(payload,"id"),String(payload,"name"));
    else if(action=="instances.delete")await Delete(String(payload,"id"),String(payload,"confirmation"));
    else if(action=="instances.shortcut")Shortcut(String(payload,"id"));
    else if(action=="instances.batch"){
     string operation=String(payload,"operation");if(operation!="start"&&operation!="stop")throw new ArgumentException("批量操作无效。");object raw;if(!payload.TryGetValue("ids",out raw))throw new ArgumentException("缺少实例选择。");var ids=((System.Collections.IEnumerable)raw).Cast<object>().Select(Convert.ToString).ToArray();if(ids.Length<1||ids.Length>32||ids.Distinct().Count()!=ids.Length)throw new ArgumentException("批量实例选择无效。");foreach(string id in ids)Item(id);foreach(string id in ids){if(operation=="start")await Start(id);else await Stop(id);}
    }else throw new ArgumentException("未知实例操作。");return new{completed=true};
   }finally{if(owned)gate.ReleaseMutex();if(gate!=null)gate.Dispose();mutation.Release();}
  }
 }
}
