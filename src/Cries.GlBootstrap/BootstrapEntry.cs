using System;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

namespace Cries.GlBootstrap {
 public static class Entry {
  [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern IntPtr GetModuleHandle(string module);
  [DllImport("kernel32.dll")]static extern uint GetCurrentThreadId();
  [DllImport("kernel32.dll",CharSet=CharSet.Ansi,ExactSpelling=true)]static extern IntPtr GetProcAddress(IntPtr module,string name);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate IntPtr CurrentContext();
  public static void Prepare(string manifestPath){
   // Audit checkpoint only. No LoadLibrary, native bind, context creation,
   // renderer call, game data or graphics setting writes in this revision.
   if(string.IsNullOrWhiteSpace(manifestPath)||!Path.IsPathRooted(manifestPath))throw new ArgumentException("Expected absolute audit manifest");
   string manifest=Path.GetFullPath(manifestPath);if(new FileInfo(manifest).Length>65536)throw new IOException("Manifest too large");
   var json=new JavaScriptSerializer();var config=json.Deserialize<AuditConfig>(File.ReadAllText(manifest));
   if(config!=null&&config.Schema==1&&config.Mode=="host-record"){HostDiagnostic.Prepare(manifest);return;}
   if(config==null||config.Schema!=1||config.Mode!="audit-only"||string.IsNullOrWhiteSpace(config.OutputName)||Path.GetFileName(config.OutputName)!=config.OutputName)throw new InvalidDataException("Audit-only manifest required");
   string output=Path.Combine(Path.GetDirectoryName(manifest),config.OutputName);
   if(File.Exists(output))throw new IOException("Refusing to replace existing audit output");
   IntPtr renderer=GetModuleHandle("HD-OpenGl-Native.dll"),gl=GetModuleHandle("opengl32.dll"),current=IntPtr.Zero;
   string state=gl==IntPtr.Zero?"opengl-module-not-loaded":"unknown";
   if(gl!=IntPtr.Zero){IntPtr pointer=GetProcAddress(gl,"wglGetCurrentContext");if(pointer!=IntPtr.Zero){current=((CurrentContext)Marshal.GetDelegateForFunctionPointer(pointer,typeof(CurrentContext)))();state=current==IntPtr.Zero?"no-current-context-on-calling-thread":"current-context-on-calling-thread";}}
   var record=new{schema=1,mode="audit-only",processId=System.Diagnostics.Process.GetCurrentProcess().Id,callingThreadId=GetCurrentThreadId(),utc=DateTime.UtcNow.ToString("o"),entryAssembly=Assembly.GetEntryAssembly().GetName().Name,processPointerBytes=IntPtr.Size,rendererAlreadyLoaded=renderer!=IntPtr.Zero,callingThreadContextState=state,callingThreadHasContext=current!=IntPtr.Zero,nativeBindingPerformed=false,fovApplied=false,scope="Managed constructor checkpoint only. No claim about other threads or DLL initializer graphics."};
   using(var stream=new FileStream(output,FileMode.CreateNew,FileAccess.Write,FileShare.Read))using(var writer=new StreamWriter(stream))writer.Write(json.Serialize(record));
  }
  public sealed class AuditConfig {public int Schema;public string Mode,OutputName;}
 }
}
