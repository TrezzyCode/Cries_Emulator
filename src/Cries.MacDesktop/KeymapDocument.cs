using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace Cries.Desktop {
 internal sealed class KeymapDocument {
  readonly string path;
  readonly byte[] original;
  readonly Dictionary<string,object> root;
  readonly HashSet<string> edits=new HashSet<string>();
  readonly Dictionary<string,object> originals=new Dictionary<string,object>();
  public readonly List<Dictionary<string,object>> Controls;
  public string SchemeName {get;private set;}
  public bool Dirty {get{return edits.Count>0;}}
  public KeymapDocument(string file):this(file,null){}
  KeymapDocument(string file,byte[] imported){path=file;original=File.ReadAllBytes(file);if(imported!=null)edits.Add("import");root=new JavaScriptSerializer{MaxJsonLength=int.MaxValue}.DeserializeObject(Encoding.UTF8.GetString(imported??original).TrimStart('\uFEFF')) as Dictionary<string,object>;if(root==null||!root.ContainsKey("ControlSchemes"))throw new InvalidDataException("键位配置格式不正确");var schemes=((IEnumerable)root["ControlSchemes"]).Cast<Dictionary<string,object>>().Where(s=>s.ContainsKey("Selected")&&Convert.ToBoolean(s["Selected"])).ToArray();if(schemes.Length!=1)throw new InvalidDataException("需要且只能有一个当前方案");var selected=schemes[0];SchemeName=Convert.ToString(selected["Name"]);Controls=((IEnumerable)selected["GameControls"]).Cast<Dictionary<string,object>>().ToList();}
  public static KeymapDocument Import(string target,string source){return new KeymapDocument(target,File.ReadAllBytes(source));}
  public static double Number(Dictionary<string,object> c,string field){object value;return c.TryGetValue(field,out value)?Convert.ToDouble(value,CultureInfo.InvariantCulture):0;}
  public static string Text(Dictionary<string,object> c,string field){object value;return c.TryGetValue(field,out value)?Convert.ToString(value):"";}
  public static string Caption(Dictionary<string,object> c){var type=Text(c,"Type");if(type=="Dpad")return "W A S D";if(type=="Pan")return "鼠标";var key=Text(c,"Key");if(key=="MouseLButton")return "鼠标左键";if(key=="MouseRButton")return "鼠标右键";if(key=="Space")return "Space";return string.IsNullOrEmpty(key)?type:key;}
  public static string Label(Dictionary<string,object> c){switch(Text(c,"Type")){case "Dpad":return "移动";case "Pan":return "视角与射击";case "Tap":return Caption(c)=="R"?"换弹":"点击按键";case "FreeLook":return "自由视角";case "TapRepeat":return "连续按键";default:return Text(c,"Type");}}
  public void Set(int index,string field,object value){if(index<0||index>=Controls.Count)throw new ArgumentOutOfRangeException("index");var c=Controls[index];if(!c.ContainsKey(field))throw new InvalidOperationException("此控件不包含该属性");var old=c[field];if(Convert.ToString(old,CultureInfo.InvariantCulture)==Convert.ToString(value,CultureInfo.InvariantCulture))return;string id=index+":"+field;if(!originals.ContainsKey(id))originals[id]=old;if(Convert.ToString(originals[id],CultureInfo.InvariantCulture)==Convert.ToString(value,CultureInfo.InvariantCulture)){c[field]=originals[id];edits.Remove(id);}else{c[field]=value;edits.Add(id);}}
  public byte[] Bytes(){return Dirty?new UTF8Encoding(false).GetBytes(new JavaScriptSerializer{MaxJsonLength=int.MaxValue}.Serialize(root)):original;}
  static string Hash(byte[] bytes){using(var sha=SHA256.Create())return Convert.ToBase64String(sha.ComputeHash(bytes));}
  public bool Save(string backupDirectory){if(!Dirty)return false;if(Hash(File.ReadAllBytes(path))!=Hash(original))throw new IOException("配置已被其他操作更改，请重新打开后再编辑");Directory.CreateDirectory(backupDirectory);var backup=Path.Combine(backupDirectory,DateTime.UtcNow.ToString("yyyyMMddTHHmmssfffZ")+"-"+Guid.NewGuid().ToString("N")+"-"+Path.GetFileName(path));File.WriteAllBytes(backup,original);string temporary=path+".cries-v3-stage";if(File.Exists(temporary))throw new IOException("存在未完成的键位保存，请先恢复");byte[] candidate=Bytes();try{File.WriteAllBytes(temporary,candidate);File.Replace(temporary,path,null);return true;}finally{if(File.Exists(temporary)&&Hash(File.ReadAllBytes(temporary))==Hash(candidate))File.Delete(temporary);}}
  public void RestoreOriginal(){string temporary=path+".cries-v3-restore";if(File.Exists(temporary))throw new IOException("存在未完成的恢复文件");File.WriteAllBytes(temporary,original);File.Replace(temporary,path,null);}
  public void Export(string destination){File.WriteAllBytes(destination,Bytes());}
 }
}
