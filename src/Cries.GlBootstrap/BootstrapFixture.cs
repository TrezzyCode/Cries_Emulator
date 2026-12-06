using System;
using System.IO;
using System.Linq;
using System.Web.Script.Serialization;

class Fixture {
 public static string Marker;
 public static bool NativeRan,AuditBeforeNative;
 static int Main(string[] args){try{
  Marker=args[0];bool expected=args[1]=="1";
  var backend=new BlueStacks.Player.SysPGA();backend.NativeInitialize();
  if(!NativeRan||AuditBeforeNative!=expected)throw new Exception("Constructor checkpoint ordering mismatch");
  Console.WriteLine(new JavaScriptSerializer().Serialize(new{originalBackendRan=NativeRan,auditBeforeFirstOwnedBackendCall=AuditBeforeNative,companionLoaded=AppDomain.CurrentDomain.GetAssemblies().Any(a=>a.GetName().Name=="Cries.GlBootstrap"),fixtureOnly=true,nativeRendererExecuted=false}));return 0;
 }catch(Exception error){Console.Error.WriteLine(error);return 1;}}
}
namespace BlueStacks.Player {
 public class SysPGA {
  public SysPGA(){}
  // Owned managed stand-in: no real native DLL or emulator is executed.
  public void NativeInitialize(){Fixture.AuditBeforeNative=File.Exists(Fixture.Marker);Fixture.NativeRan=true;}
 }
}
