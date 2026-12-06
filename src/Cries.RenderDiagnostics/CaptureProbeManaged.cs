using System;
using System.Runtime.InteropServices;
class CaptureProbeManaged {
 [DllImport("Cries.CaptureProbe.dll",CallingConvention=CallingConvention.Cdecl,CharSet=CharSet.Ansi)]
 static extern int CriesCaptureProbe(string mode,string path);
 static int Main(string[] args) {
  if(args.Length!=2)return 2;
  Console.WriteLine("Managed probe pointer size: "+IntPtr.Size);
  return CriesCaptureProbe(args[0],args[1]);
 }
}
