using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;

class PatchGlBootstrap {
 const string PlayerHash="51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD";
 static string Hash(string path){using(var sha=SHA256.Create())using(var file=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(file)).Replace("-","");}
 static void Check(bool okay,string message){if(!okay)throw new InvalidOperationException(message);}
 static string Operand(object value){var instruction=value as Instruction;if(instruction!=null)return "IL_"+instruction.Offset.ToString("x");var named=value as IFullName;if(named!=null)return named.FullName;var local=value as Local;if(local!=null)return "local_"+local.Index;return Convert.ToString(value,System.Globalization.CultureInfo.InvariantCulture);}
 static string Body(MethodDef method){return method.HasBody?string.Join("|",method.Body.Instructions.Select(i=>i.OpCode.Name+":"+Operand(i.Operand))):"extern";}
 static string Token(MethodDef method){return method.MDToken.Raw.ToString("x8");}
 static int Main(string[] args){try{
  if(args.Length!=6)throw new ArgumentException("patch|fixture input output template companion report");
  bool fixture=args[0]=="fixture";Check(fixture||args[0]=="patch","Unknown mode");Check(!File.Exists(args[2]),"Output exists");Check(fixture||Hash(args[1])==PlayerHash,"Pinned player hash mismatch");
  using(var module=ModuleDefMD.Load(args[1]))using(var template=ModuleDefMD.Load(args[3])){
   Check(!module.IsStrongNameSigned,"Unexpected strong name");
   Check(!fixture||module.Assembly.Name=="bootstrap-fixture","Owned fixture assembly required");
   var type=module.Find("BlueStacks.Player.SysPGA",false);Check(type!=null,"SysPGA missing");
   var ctor=type.Methods.Single(m=>m.IsInstanceConstructor&&m.MethodSig.Params.Count==0);Check(ctor.HasBody&&ctor.Body.Instructions.Count==3&&ctor.Body.Instructions[0].OpCode==OpCodes.Ldarg_0&&ctor.Body.Instructions[1].OpCode==OpCodes.Call&&Convert.ToString(ctor.Body.Instructions[1].Operand)=="System.Void System.Object::.ctor()"&&ctor.Body.Instructions[2].OpCode==OpCodes.Ret,"Constructor shape changed");
   Check(!type.Methods.Any(m=>m.Name=="CriesTryStartGlAudit"),"Already patched");
   var prior=module.GetTypes().SelectMany(t=>t.Methods).ToDictionary(Token,Body);
   var callsites=module.GetTypes().SelectMany(t=>t.Methods).Where(m=>m.HasBody&&m.Body.Instructions.Any(i=>i.Operand is IMethod&&((IMethod)i.Operand).FullName==ctor.FullName)).Select(m=>m.FullName).ToArray();
   if(!fixture)Check(callsites.Length==1&&callsites[0]=="BlueStacks.Player.IGraphics BlueStacks.Player.Opengl::get_Graphics()","Unexpected backend construction path");
   var source=template.Find("BootstrapTemplate",false).Methods.Single(m=>m.Name=="TryStart");
   var destination=new MethodDefUser("CriesTryStartGlAudit",MethodSig.CreateStatic(module.CorLibTypes.Void),MethodImplAttributes.IL|MethodImplAttributes.Managed,MethodAttributes.Private|MethodAttributes.Static|MethodAttributes.HideBySig);type.Methods.Add(destination);
   var importer=new Importer(module);var body=new CilBody{InitLocals=source.Body.InitLocals};destination.Body=body;
   var locals=new Dictionary<Local,Local>();foreach(var old in source.Body.Variables){var copy=new Local(importer.Import(old.Type));locals[old]=copy;body.Variables.Add(copy);}
   var instructions=new Dictionary<Instruction,Instruction>();foreach(var old in source.Body.Instructions){var copy=new Instruction(old.OpCode);instructions[old]=copy;body.Instructions.Add(copy);}
   string companionHash=Hash(args[4]);
   foreach(var old in source.Body.Instructions){object operand=old.Operand;
    if(operand is Instruction)operand=instructions[(Instruction)operand];
    else if(operand is Instruction[])operand=((Instruction[])operand).Select(i=>instructions[i]).ToArray();
    else if(operand is Local)operand=locals[(Local)operand];
    else if(operand is IMethod)operand=importer.Import((IMethod)operand);
    else if(operand is IField)operand=importer.Import((IField)operand);
    else if(operand is ITypeDefOrRef)operand=importer.Import((ITypeDefOrRef)operand);
    else if(operand is string&&(string)operand=="CRIES_MANAGED_BOOTSTRAP_SHA256")operand=companionHash;
    instructions[old].Operand=operand;
   }
   foreach(var old in source.Body.ExceptionHandlers)body.ExceptionHandlers.Add(new ExceptionHandler(old.HandlerType){TryStart=old.TryStart==null?null:instructions[old.TryStart],TryEnd=old.TryEnd==null?null:instructions[old.TryEnd],HandlerStart=old.HandlerStart==null?null:instructions[old.HandlerStart],HandlerEnd=old.HandlerEnd==null?null:instructions[old.HandlerEnd],FilterStart=old.FilterStart==null?null:instructions[old.FilterStart],CatchType=old.CatchType==null?null:importer.Import(old.CatchType)});
   body.KeepOldMaxStack=false;body.SimplifyBranches();body.OptimizeBranches();
   ctor.Body.Instructions.Insert(2,Instruction.Create(OpCodes.Call,destination));ctor.Body.KeepOldMaxStack=false;
   var options=new ModuleWriterOptions(module);options.MetadataOptions.Flags=MetadataFlags.PreserveAll;options.PEHeadersOptions.TimeDateStamp=0;module.Write(args[2],options);
   using(var actual=ModuleDefMD.Load(args[2])){
    var updated=actual.GetTypes().SelectMany(t=>t.Methods).ToDictionary(Token,Body);var changed=prior.Where(pair=>!updated.ContainsKey(pair.Key)||updated[pair.Key]!=pair.Value).Select(pair=>pair.Key).ToArray();
    Check(changed.Length==1&&changed[0]==Token(ctor),"Unexpected original method changes");Check(actual.Assembly.FullName==module.Assembly.FullName&&actual.Mvid==module.Mvid,"Assembly identity changed");
    Check(!actual.GetAssemblyRefs().Any(a=>a.Name=="Cries.GlBootstrap"||a.Name=="BootstrapTemplate"),"Optional bootstrap must not add mandatory companion reference");
    File.WriteAllText(args[5],new JavaScriptSerializer().Serialize(new{input=Path.GetFullPath(args[1]),inputSha256=Hash(args[1]),output=Path.GetFullPath(args[2]),outputSha256=Hash(args[2]),companionSha256=companionHash,changedOriginalMethodTokens=changed,addedMethods=updated.Count-prior.Count,constructorCallsites=callsites,assemblyIdentityPreserved=true,mandatoryCompanionReference=false,execution="Metadata transformation only. Player output not executed.",runtimeInstalled=false,fixture=fixture}));
   }
  }return 0;
 }catch(Exception exception){Console.Error.WriteLine(exception);return 1;}}
}
