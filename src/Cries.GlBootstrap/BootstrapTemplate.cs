using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;

public static class BootstrapTemplate {
 public static void TryStart(){
  try{
   string manifest=Environment.GetEnvironmentVariable("CRIES_GL_BOOTSTRAP_AUDIT");
   if(string.IsNullOrWhiteSpace(manifest))return;
   string companion=Path.Combine(Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location),"Cries.GlBootstrap.dll");
   string hash;using(var sha=SHA256.Create())using(var input=File.OpenRead(companion))hash=BitConverter.ToString(sha.ComputeHash(input)).Replace("-","");
   if(hash!="CRIES_MANAGED_BOOTSTRAP_SHA256")throw new InvalidDataException("Cries bootstrap hash mismatch");
   var assembly=Assembly.LoadFrom(companion);var type=assembly.GetType("Cries.GlBootstrap.Entry",true);
   type.GetMethod("Prepare",BindingFlags.Public|BindingFlags.Static).Invoke(null,new object[]{manifest});
  }catch(Exception exception){Trace.WriteLine("Cries optional GL audit skipped: "+exception.GetType().Name);}
 }
}
