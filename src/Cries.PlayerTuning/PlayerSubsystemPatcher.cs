using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
class PlayerSubsystemPatcher {
 const string Stock="51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD";
 const string Gate="CRIES_HOST_ACCELEROMETER_POLLING";
 const string Marker="Cries: unused host accelerometer polling disabled (Android_1)";
 static string Hash(byte[] bytes){using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(bytes)).Replace("-","");}
 static string HashFile(string file){return Hash(File.ReadAllBytes(file));}
 static string Fingerprint(MethodDef method,int skip){
  if(!method.HasBody)return "-";
  Func<Instruction,string> target=i=>"@"+(method.Body.Instructions.IndexOf(i)-skip);
  Func<object,string> operand=o=>o is Instruction?target((Instruction)o):o is IList<Instruction>?string.Join(",",((IList<Instruction>)o).Select(target)):o==null?"":o.ToString();
  return string.Join("\n",method.Body.Instructions.Skip(skip).Select(i=>i.OpCode.Code+" "+operand(i.Operand)))+
   "\nLOCALS:"+string.Join(",",method.Body.Variables.Select(v=>v.Type.FullName))+
   "\nEH:"+string.Join(";",method.Body.ExceptionHandlers.Select(e=>e.HandlerType+" "+(e.CatchType==null?"":e.CatchType.FullName)+" "+target(e.TryStart)+" "+(e.TryEnd==null?"END":target(e.TryEnd))+" "+target(e.HandlerStart)+" "+(e.HandlerEnd==null?"END":target(e.HandlerEnd))));
 }
 static int Main(string[] args){try{
  bool owned=args.Length==3&&args[0]=="--owned-fixture";int offset=owned?1:0;
  if(args.Length!=2+offset)throw new ArgumentException("Expected original input and fresh output");
  string input=Path.GetFullPath(args[offset]),output=Path.GetFullPath(args[offset+1]);
  if(File.Exists(output)||input==output)throw new IOException("Fresh output required");
  string inputHash=HashFile(input);
  if(!owned&&inputHash!=Stock)throw new InvalidDataException("Pinned original player differs");
  int added;
  using(var m=ModuleDefMD.Load(input)){
   if(owned&&m.Assembly.Name.String!="Cries.PlayerTuning.OwnedFixture")throw new InvalidDataException("Not an owned fixture");
   var type=m.GetTypes().Single(t=>t.FullName=="BlueStacks.Player.SensorDevice");
   var method=type.Methods.Single(x=>x.Name=="AccelerometerThreadEntry");
   if(!method.HasBody||method.MethodSig.RetType.ElementType!=ElementType.Void)throw new InvalidDataException("Worker shape differs");
   if(!owned&&(!method.Body.Instructions.Any(i=>i.Operand is IMethod&&((IMethod)i.Operand).FullName=="System.Void System.Threading.Thread::Sleep(System.Int32)")||!method.Body.Instructions.Any(i=>i.IsLdcI4()&&i.GetLdcI4Value()==200)))throw new InvalidDataException("Expected stock polling worker missing");
   var log=method.Body.Instructions.Where(i=>i.Operand is IMethod).Select(i=>(IMethod)i.Operand).First(x=>x.DeclaringType.FullName=="BlueStacks.Common.Logger"&&x.Name=="Info");
   var env=new TypeRefUser(m,"System","Environment",m.CorLibTypes.AssemblyRef);
   var text=new TypeRefUser(m,"System","String",m.CorLibTypes.AssemblyRef);
   var get=new MemberRefUser(m,"GetEnvironmentVariable",MethodSig.CreateStatic(m.CorLibTypes.String,m.CorLibTypes.String),env);
   var argv=new MemberRefUser(m,"GetCommandLineArgs",MethodSig.CreateStatic(new SZArraySig(m.CorLibTypes.String)),env);
   var equal=new MemberRefUser(m,"op_Equality",MethodSig.CreateStatic(m.CorLibTypes.Boolean,m.CorLibTypes.String,m.CorLibTypes.String),text);
   var first=method.Body.Instructions[0];
   var guard=new[]{
    Instruction.Create(OpCodes.Ldstr,Gate),Instruction.Create(OpCodes.Call,get),Instruction.Create(OpCodes.Ldstr,"1"),Instruction.Create(OpCodes.Call,equal),Instruction.Create(OpCodes.Brfalse,first),
    Instruction.Create(OpCodes.Call,argv),Instruction.Create(OpCodes.Ldlen),Instruction.Create(OpCodes.Conv_I4),Instruction.Create(OpCodes.Ldc_I4_2),Instruction.Create(OpCodes.Blt,first),
    Instruction.Create(OpCodes.Call,argv),Instruction.Create(OpCodes.Ldc_I4_1),Instruction.Create(OpCodes.Ldelem_Ref),Instruction.Create(OpCodes.Ldstr,"Android_1"),Instruction.Create(OpCodes.Call,equal),Instruction.Create(OpCodes.Brfalse,first),
    Instruction.Create(OpCodes.Ldstr,Marker),Instruction.Create(OpCodes.Call,log),Instruction.Create(OpCodes.Ret)
   };added=guard.Length;
   for(int i=0;i<guard.Length;i++)method.Body.Instructions.Insert(i,guard[i]);
   method.Body.KeepOldMaxStack=false;
   var options=new ModuleWriterOptions(m);options.MetadataOptions.Flags=MetadataFlags.PreserveAll;options.PEHeadersOptions.TimeDateStamp=0;m.Write(output,options);
  }
  int unchanged=0,resources=0;
  using(var a=ModuleDefMD.Load(input))using(var b=ModuleDefMD.Load(output)){
   if(a.Assembly.FullName!=b.Assembly.FullName||a.Mvid!=b.Mvid||a.EntryPoint.FullName!=b.EntryPoint.FullName)throw new Exception("Assembly identity changed");
   var old=a.GetTypes().SelectMany(t=>t.Methods).ToArray();var next=b.GetTypes().SelectMany(t=>t.Methods).ToDictionary(m=>m.MDToken.Raw);
   if(old.Length!=next.Count)throw new Exception("Method set changed");
   foreach(var method in old){
    var current=next[method.MDToken.Raw];bool worker=method.FullName=="System.Void BlueStacks.Player.SensorDevice::AccelerometerThreadEntry()";
    if(method.FullName!=current.FullName||Fingerprint(method,0)!=Fingerprint(current,worker?added:0))throw new Exception("Original body changed: "+method.FullName);
    if(!worker)unchanged++;
   }
   if(a.Resources.Count!=b.Resources.Count)throw new Exception("Resource count changed");
   for(int i=0;i<a.Resources.Count;i++){var x=a.Resources[i] as EmbeddedResource;var y=b.Resources[i] as EmbeddedResource;if(x!=null){if(y==null||Hash(x.CreateReader().ToArray())!=Hash(y.CreateReader().ToArray()))throw new Exception("Resource changed");resources++;}}
  }
  var report=new{purpose="guarded-host-sensor-polling-v1",ownedApplicationFixture=owned,sourceSha256=inputHash,playerSha256=HashFile(output),target="SensorDevice.AccelerometerThreadEntry",guardEnvironment=Gate,instance="Android_1",marker=Marker,changedMethods=1,unchangedMethods=unchanged,originalWorkerBodyPreserved=true,originalInputDisplayCameraBootBodiesPreserved=true,resourcesPreserved=resources,originalFallback=true,fpsGainMeasured=false};
  Console.WriteLine(new JavaScriptSerializer().Serialize(report));return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
