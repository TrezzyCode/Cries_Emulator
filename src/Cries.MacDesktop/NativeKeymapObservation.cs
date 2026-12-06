using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
namespace Cries.Desktop {
 internal sealed class NativeKeymapObservation {
  internal readonly string Package,Stamp;
  internal NativeKeymapObservation(string package,string stamp){Package=package;Stamp=stamp;}
  internal bool ConflictingHome(string selected){return !string.IsNullOrEmpty(Stamp)&&selected!="com.bluestacks.appmart"&&Package=="com.bluestacks.appmart";}
 }
 internal static class NativeKeymapLog {
  const int Budget=65536;
  static readonly Regex Entry=new Regex(@"^(?<time>\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3}) (?<pid>\d+):[0-9A-Fa-f]+ \(HD-Player\) INFO: (?<vm>[A-Za-z0-9_]+): Package name is (?<package>[A-Za-z0-9_.]+)\s*$",RegexOptions.CultureInvariant);
  [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
  internal static NativeKeymapObservation Parse(string text,uint pid,string vm,DateTime startedUtc){
   NativeKeymapObservation result=null;if(text==null||pid==0||string.IsNullOrWhiteSpace(vm))return null;
   using(var reader=new StringReader(text)){string line;while((line=reader.ReadLine())!=null){var match=Entry.Match(line);uint actor;DateTime time;if(!match.Success||!uint.TryParse(match.Groups["pid"].Value,out actor)||actor!=pid||match.Groups["vm"].Value!=vm||!DateTime.TryParseExact(match.Groups["time"].Value,"yyyy-MM-dd HH:mm:ss.fff",CultureInfo.InvariantCulture,DateTimeStyles.AssumeLocal,out time)||time.ToUniversalTime()<startedUtc)continue;string package=match.Groups["package"].Value;result=new NativeKeymapObservation(package,pid+"|"+match.Groups["time"].Value+"|"+package);}}
   return result;
  }
  static string Tail(string path){
   try{using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
    long length=file.Length;int size=(int)Math.Min(Budget,length);file.Seek(length-size,SeekOrigin.Begin);byte[] bytes=new byte[size];int read=0,n;while(read<size&&(n=file.Read(bytes,read,size-read))>0)read+=n;
    return Encoding.UTF8.GetString(bytes,0,read).TrimStart('\ufeff');
   }}catch(IOException){return "";}catch(UnauthorizedAccessException){return "";}
  }
  internal static NativeKeymapObservation ReadFiles(string path,uint pid,string vm,DateTime startedUtc){
   // Rotation can move the last Package event into .1 while current contains
   // only unrelated diagnostics. Preserve logger order, never poll endlessly:
   // at most64KiB from each of two files during existing bounded observations.
   return Parse(Tail(path+".1")+Environment.NewLine+Tail(path),pid,vm,startedUtc);
  }
  internal static NativeKeymapObservation Read(string path,IntPtr frontend,string vm){
   if(frontend==IntPtr.Zero)return null;try{
    uint pid;GetWindowThreadProcessId(frontend,out pid);if(pid==0||pid>int.MaxValue)return null;DateTime started;
    using(var process=Process.GetProcessById((int)pid)){if(process.ProcessName!="HD-Player")return null;started=process.StartTime.ToUniversalTime();}
    return ReadFiles(path,pid,vm,started);
   }catch(IOException){return null;}catch(UnauthorizedAccessException){return null;}catch(ArgumentException){return null;}catch(InvalidOperationException){return null;}catch(System.ComponentModel.Win32Exception){return null;}
  }
 }
}
