using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Threading;
using System.Web.Script.Serialization;
namespace Cries.GlBootstrap {
 public static class HostDiagnostic {
  const string NativeHash="8DD718F4B08ED6607B011CA2943DEB30E7DD0FFCAAB836566CCA9C6F9B9EFE17";
  const string NativePath=@"C:\Program Files\BlueStacks_bgp64\Cries.GLHost.dll";
  static IntPtr module;
  static Timer timer;
  static GetReport getReport;
  static SymbolCount getCount,getOverflow;
  static SymbolGet getSymbol;
  static SymbolCalls getCalls;
  static GetOverlap getOverlap;
  static GetOverlap getConflict;
  static GetConcurrency getConcurrency;
  static Stop stop;
  static readonly object gate=new object();
  static string output;
  static DateTime started;
  static bool ended;
  [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]static extern IntPtr LoadLibraryEx(string path,IntPtr file,uint flags);
  [DllImport("kernel32.dll",CharSet=CharSet.Ansi,ExactSpelling=true)]static extern IntPtr GetProcAddress(IntPtr library,string name);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate int Start([In]byte[] expected);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate int GetReport(out HostReport report,UIntPtr bytes);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate uint SymbolCount();
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate void Stop();
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate int SymbolGet(uint index,out ResolvedSymbol symbol,UIntPtr bytes);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate ulong SymbolCalls(uint index);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate int GetOverlap(out Overlap value,UIntPtr bytes);
  [UnmanagedFunctionPointer(CallingConvention.Winapi)]delegate int GetConcurrency(out Concurrency value,UIntPtr bytes);
  [StructLayout(LayoutKind.Sequential)]public struct Concurrency {
   public uint abi,policy_enabled;
   public ulong independent_pairs,conflicting_pairs,unknown_pairs,capacity_failures;
  }
  [StructLayout(LayoutKind.Sequential)]public struct ProducerReport {
   public uint abi,recording,read_only,coverage_incomplete,history_lost;
   public ulong calls,draw_calls,swap_calls,created_contexts,recognized_matrix_draws;
   public ulong context_mismatches,overlapping_calls,pointer_conflicts,unwrapped_symbols,write_plans;
  }
  [StructLayout(LayoutKind.Sequential)]public struct HostReport {
   public uint abi,stage,error,bound,patches,conflicts;
   public uint gl_before,gl_after_renderer,renderer_preexisting,read_only,fov_applied;
   public ProducerReport producer;
  }
  [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Ansi)]public struct ResolvedSymbol {
   public uint kind;
   [MarshalAs(UnmanagedType.ByValTStr,SizeConst=96)]public string name;
   public ulong requests;
  }
  [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Ansi)]public struct Overlap {
   public uint captured,history_lost_before,first_thread,second_thread;
   public ulong first_context,second_context,first_group,second_group;
   [MarshalAs(UnmanagedType.ByValTStr,SizeConst=48)]public string first_function;
   [MarshalAs(UnmanagedType.ByValTStr,SizeConst=48)]public string second_function;
  }
  public sealed class Config {public int Schema;public string Mode,OutputName,PlayerSha256;}
  static string Hash(string file){using(var input=File.OpenRead(file))using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(input)).Replace("-","");}
  static byte[] Hex(string text){if(text==null||text.Length!=64)throw new InvalidDataException("Invalid host SHA256");byte[] bytes=new byte[32];for(int i=0;i<32;i++)bytes[i]=Convert.ToByte(text.Substring(i*2,2),16);return bytes;}
  static T Export<T>(string name) where T:class {IntPtr address=GetProcAddress(module,name);if(address==IntPtr.Zero)throw new EntryPointNotFoundException(name);return (T)(object)Marshal.GetDelegateForFunctionPointer(address,typeof(T));}
  public static void Prepare(string manifest){
   if(!Path.IsPathRooted(manifest)||new FileInfo(manifest).Length>65536)throw new InvalidDataException("Absolute bounded diagnostic manifest required");
   var json=new JavaScriptSerializer();var config=json.Deserialize<Config>(File.ReadAllText(manifest));
   if(config==null||config.Schema!=1||config.Mode!="host-record"||string.IsNullOrWhiteSpace(config.OutputName)||Path.GetFileName(config.OutputName)!=config.OutputName||config.OutputName=="."||config.OutputName=="..")throw new InvalidDataException("Host-record developer mode required");
   if(IntPtr.Size!=8||Marshal.SizeOf(typeof(HostReport))!=152||Marshal.SizeOf(typeof(ProducerReport))!=104||Marshal.SizeOf(typeof(ResolvedSymbol))!=112||Marshal.SizeOf(typeof(Overlap))!=144||Marshal.SizeOf(typeof(Concurrency))!=40)throw new InvalidDataException("Native diagnostic ABI mismatch");
   string player=Assembly.GetEntryAssembly().Location;
   if(!string.Equals(Path.GetFullPath(player),@"C:\Program Files\BlueStacks_bgp64\HD-Player.exe",StringComparison.OrdinalIgnoreCase)||Hash(player)!=config.PlayerSha256)throw new InvalidDataException("Not the pinned developer host");
   if(Hash(NativePath)!=NativeHash)throw new InvalidDataException("Native diagnostic hash mismatch");
   lock(gate){
    if(module!=IntPtr.Zero)throw new InvalidOperationException("Diagnostic already initialized");
    output=Path.Combine(Path.GetDirectoryName(Path.GetFullPath(manifest)),config.OutputName);
    using(var stream=new FileStream(output,FileMode.CreateNew,FileAccess.Write,FileShare.Read))using(var writer=new StreamWriter(stream))writer.Write(json.Serialize(new{schema=1,phase="before-native",pid=Process.GetCurrentProcess().Id,utc=DateTime.UtcNow.ToString("o"),fovApplied=false,scope="Developer host startup diagnostic only"}));
    started=DateTime.UtcNow;
    // Keep the native module loaded for this process's entire lifetime. Driver
    // pointers cached by the original renderer may outlive active recording.
    module=LoadLibraryEx(NativePath,IntPtr.Zero,0x100|0x1000);if(module==IntPtr.Zero)throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
    var start=Export<Start>("CvHostStart");getReport=Export<GetReport>("CvHostReportGet");
    getCount=Export<SymbolCount>("CvProducerSymbolCount");getOverflow=Export<SymbolCount>("CvProducerSymbolOverflow");getSymbol=Export<SymbolGet>("CvProducerSymbolGet");stop=Export<Stop>("CvProducerStop");
    getCalls=Export<SymbolCalls>("CvProducerSymbolCalls");getOverlap=Export<GetOverlap>("CvProducerOverlapGet");
    getConflict=Export<GetOverlap>("CvProducerConflictGet");getConcurrency=Export<GetConcurrency>("CvProducerConcurrencyGet");
    int bound=start(Hex(config.PlayerSha256));
    Save(bound!=0?"host-observing":"host-refused");
    if(bound!=0)timer=new Timer(Tick,null,1000,1000);
   }
  }
  static void Save(string phase){
   HostReport report;if(getReport(out report,(UIntPtr)(uint)Marshal.SizeOf(typeof(HostReport)))==0)throw new IOException("Native diagnostic report unavailable");
   var symbols=new List<object>();uint count=Math.Min(getCount(),512u);
   for(uint i=0;i<count;i++){ResolvedSymbol symbol;if(getSymbol(i,out symbol,(UIntPtr)112u)!=0)symbols.Add(new{symbol.kind,symbol.name,symbol.requests,invocations=getCalls(i)});}
   Overlap overlap;if(getOverlap(out overlap,(UIntPtr)144u)==0)throw new IOException("Overlap diagnostic ABI mismatch");
   Overlap conflict;if(getConflict(out conflict,(UIntPtr)144u)==0)throw new IOException("Conflict diagnostic ABI mismatch");
   Concurrency concurrency;if(getConcurrency(out concurrency,(UIntPtr)40u)==0)throw new IOException("Concurrency diagnostic ABI mismatch");
   var document=new{schema=3,phase=phase,pid=Process.GetCurrentProcess().Id,utc=DateTime.UtcNow.ToString("o"),elapsedSeconds=(DateTime.UtcNow-started).TotalSeconds,host=report,firstOverlap=overlap,firstConflict=conflict,concurrency=concurrency,symbolOverflow=getOverflow(),symbols=symbols,fovApplied=false,runtimeFeatureReady=false,scope="Read-only host diagnostic with typed invocations and separate local-overlap/conflict metadata; no viewmodel writes or identity acceptance"};
   string temporary=output+".tmp";
   try{using(var file=new FileStream(temporary,FileMode.CreateNew,FileAccess.Write,FileShare.None))using(var writer=new StreamWriter(file))writer.Write(new JavaScriptSerializer().Serialize(document));File.Replace(temporary,output,null);}
   finally{if(File.Exists(temporary))File.Delete(temporary);}
  }
  static void Tick(object state){lock(gate){if(ended)return;try{Save("host-observing");}catch(Exception exception){Trace.WriteLine("Cries host diagnostic report failed: "+exception.GetType().Name);}
   if((DateTime.UtcNow-started).TotalSeconds>=90){ended=true;stop();try{Save("recording-ended-forwarders-retained");}catch(Exception exception){Trace.WriteLine(exception.GetType().Name);}if(timer!=null)timer.Dispose();}
  }}
 }
}
