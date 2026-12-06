using System;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

// Queries OS-owned launch metadata only. No VM_READ/VM_WRITE rights, process
// memory reads, injection, debugger attachment, or changes to the target.
class ProcessLaunchMetadata {
 [DllImport("kernel32.dll",SetLastError=true)] static extern IntPtr OpenProcess(uint access,bool inherit,int pid);
 [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
 [DllImport("ntdll.dll")] static extern int NtQueryInformationProcess(IntPtr process,int kind,IntPtr data,uint length,out uint needed);
 [DllImport("shell32.dll",SetLastError=true)] static extern IntPtr CommandLineToArgvW([MarshalAs(UnmanagedType.LPWStr)]string line,out int argc);
 [DllImport("kernel32.dll")] static extern IntPtr LocalFree(IntPtr p);
 static int Main(string[] args) {
  IntPtr process=IntPtr.Zero,buffer=IntPtr.Zero,argv=IntPtr.Zero;
  try {
   if(args.Length!=1)throw new ArgumentException("Expected one known HD-Player PID");
   int pid=int.Parse(args[0]);
   if(System.Diagnostics.Process.GetProcessById(pid).ProcessName!="HD-Player")throw new Exception("Not HD-Player");
   process=OpenProcess(0x1000,false,pid);
   if(process==IntPtr.Zero)throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
   uint needed;NtQueryInformationProcess(process,60,IntPtr.Zero,0,out needed);
   if(needed<16||needed>131072)throw new Exception("Unexpected metadata length");
   buffer=Marshal.AllocHGlobal((int)needed);
   int status=NtQueryInformationProcess(process,60,buffer,needed,out needed);
   if(status<0)throw new Exception("Metadata query NTSTATUS 0x"+status.ToString("x8"));
   int bytes=(ushort)Marshal.ReadInt16(buffer);
   IntPtr text=Marshal.ReadIntPtr(buffer,IntPtr.Size==8?8:4);
   long begin=buffer.ToInt64(),address=text.ToInt64();
   if(address<begin||address+bytes>begin+needed||(bytes&1)!=0)throw new Exception("String was not returned inside local metadata buffer");
   string line=Marshal.PtrToStringUni(text,bytes/2);int count;
   argv=CommandLineToArgvW(line,out count);
   if(argv==IntPtr.Zero||count<2||count>20)throw new Exception("Unexpected arguments");
   string[] values=new string[count];
   for(int i=0;i<count;i++)values[i]=Marshal.PtrToStringUni(Marshal.ReadIntPtr(argv,i*IntPtr.Size));
   // Only recognized development arguments are allowed into tool output.
   for(int i=1;i<count;i++)if(!System.Text.RegularExpressions.Regex.IsMatch(values[i],@"^(Android_1|bgp64|[-/]?[hw]|-?vmname[:=]?|0|1|-1)$"))
       throw new Exception("Unrecognized launch argument at position "+i+"; value withheld");
   Console.WriteLine(new JavaScriptSerializer().Serialize(new{pid=pid,source="OS process command-line metadata",argv=values}));
   return 0;
  }catch(Exception error){Console.Error.WriteLine(error.Message);return 1;}
  finally{if(argv!=IntPtr.Zero)LocalFree(argv);if(buffer!=IntPtr.Zero)Marshal.FreeHGlobal(buffer);if(process!=IntPtr.Zero)CloseHandle(process);}
 }
}
