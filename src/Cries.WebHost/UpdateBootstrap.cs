using System;
using System.Diagnostics;
using System.IO;
class UpdateBootstrap {
 [STAThread]static int Main(){try{string root=AppDomain.CurrentDomain.BaseDirectory;var process=Process.Start(new ProcessStartInfo(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows),@"System32\WindowsPowerShell\v1.0\powershell.exe"),"-NoProfile -ExecutionPolicy Bypass -File \""+Path.Combine(root,"Install-CriesReactDesktop.ps1")+"\" -PackageRoot \""+root.TrimEnd('\\')+"\""){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=root});process.WaitForExit();return process.ExitCode;}catch(Exception error){try{File.WriteAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"install-error.txt"),error.ToString());}catch{}return 1;}}
}
