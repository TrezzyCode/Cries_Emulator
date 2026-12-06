using System;
using System.Net;
using System.Web.Script.Serialization;
class HostEnvironmentProbe {
 static int Main() {
  bool supported=HttpListener.IsSupported,constructed=false;string error=null;
  try{using(var listener=new HttpListener())constructed=true;}catch(Exception e){error=e.GetType().FullName;}
  Console.WriteLine(new JavaScriptSerializer().Serialize(new{
   httpListenerSupported=supported,httpListenerConstructed=constructed,
   error=error,pointerSize=IntPtr.Size,
   scope="Constructor probe only; no listener started or port bound."}));
  return supported&&constructed?0:3;
 }
}
