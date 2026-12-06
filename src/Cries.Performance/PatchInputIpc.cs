using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;

namespace Cries.Performance {
    internal static class PatchInputIpc {
        const string BaseHash="51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD";
        static int Main(string[] args) {
            try {
                if(args.Length!=3) throw new ArgumentException("Usage: PatchInputIpc.exe patch|fixture <input> <output>");
                if(File.Exists(args[2])) throw new InvalidOperationException("Output exists; use a new destination.");
                if(args[0]=="patch") Patch(args[1],args[2]);
                else if(args[0]=="fixture") Fixture(args[1],args[2]);
                else if(args[0]=="pipeline") PipelineFixture(args[1],args[2]);
                else throw new ArgumentException("Unknown operation.");
                return 0;
            } catch(Exception e) {Console.Error.WriteLine(e);return 1;}
        }
        static void Patch(string input,string output) {
            using(var sha=SHA256.Create()) using(var stream=File.OpenRead(input)) {
                if(BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","")!=BaseHash) throw new InvalidOperationException("Pinned HD-Player input hash mismatch.");
            }
            using(var module=ModuleDefMD.Load(input)) {
                if(module.IsStrongNameSigned) throw new InvalidOperationException("Unexpected strong-name signature.");
                var type=module.Find("BlueStacks.Player.VMWindow",false);
                var mouse=type.Methods.Single(m=>m.Name=="VMWindow_MouseMove");
                var reset=type.Methods.Single(m=>m.Name=="FullScreenStateChanged");
                var sideVisible=type.Fields.Single(f=>f.Name=="mIsSideBarVisible");
                var topVisible=type.Fields.Single(f=>f.Name=="mIsTopBarVisible");
                var sideTick=AddField(type,"mCriesSidebarShowTick",module.CorLibTypes.Int32);
                var sideInit=AddField(type,"mCriesSidebarShowInitialized",module.CorLibTypes.Boolean);
                var topTick=AddField(type,"mCriesTopbarShowTick",module.CorLibTypes.Int32);
                var topInit=AddField(type,"mCriesTopbarShowInitialized",module.CorLibTypes.Boolean);
                var gate=AddGate(module,type);
                var original=mouse.Body.Instructions.ToArray();
                var sideStart=original.Single(i=>i.Offset==93 && i.OpCode==OpCodes.Ldstr && (string)i.Operand=="showFullscreenSidebarButton");
                var sideExit=original.Single(i=>i.Offset==209);
                var topStart=original.Single(i=>i.Offset==219 && i.OpCode==OpCodes.Ldstr && (string)i.Operand=="showFullscreenTopbarButton");
                var topExit=original.Single(i=>i.Offset==335 && i.OpCode==OpCodes.Leave_S);
                // Reuse the engine's original corlib member, avoiding a newer framework reference.
                var clock=module.GetMemberRefs().First(m=>m.IsMethodRef && m.FullName=="System.Int32 System.Environment::get_TickCount()");
                InsertGate(mouse,sideStart,sideExit,sideTick,sideInit,sideVisible,gate,clock);
                InsertGate(mouse,topStart,topExit,topTick,topInit,topVisible,gate,clock);
                // A fullscreen transition invalidates both notification histories.
                var resetPrefix=new [] {
                    Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldc_I4_0),Instruction.Create(OpCodes.Stfld,sideInit),
                    Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldc_I4_0),Instruction.Create(OpCodes.Stfld,topInit)
                };
                for(int n=0;n<resetPrefix.Length;n++) reset.Body.Instructions.Insert(n,resetPrefix[n]);
                foreach(var m in new[]{mouse,reset}) {m.Body.SimplifyBranches();m.Body.OptimizeBranches();m.Body.KeepOldMaxStack=false;}
                var options=new ModuleWriterOptions(module);
                options.MetadataOptions.Flags=MetadataFlags.PreserveAll;
                options.PEHeadersOptions.TimeDateStamp=0;
                module.Write(output,options);
            }
            Console.WriteLine("Built engine IPC coalescing experiment; no installed files changed.");
        }
        static FieldDef AddField(TypeDef type,string name,TypeSig sig) {
            var field=new FieldDefUser(name,new FieldSig(sig),FieldAttributes.Private);
            type.Fields.Add(field);return field;
        }
        static MethodDef AddGate(ModuleDef module,TypeDef type) {
            var method=new MethodDefUser("CriesAllowRepeatedShow",MethodSig.CreateStatic(module.CorLibTypes.Boolean,module.CorLibTypes.Int32,new ByRefSig(module.CorLibTypes.Int32),new ByRefSig(module.CorLibTypes.Boolean),module.CorLibTypes.Boolean),MethodImplAttributes.IL|MethodImplAttributes.Managed,MethodAttributes.Private|MethodAttributes.Static|MethodAttributes.HideBySig);
            var body=new CilBody();method.Body=body;type.Methods.Add(method);
            var allow=Instruction.Create(OpCodes.Ldarg_1);
            var deny=Instruction.Create(OpCodes.Ldc_I4_0);
            var il=body.Instructions;
            il.Add(Instruction.Create(OpCodes.Ldarg_2));il.Add(Instruction.Create(OpCodes.Ldind_U1));il.Add(Instruction.Create(OpCodes.Brfalse,allow));
            il.Add(Instruction.Create(OpCodes.Ldarg_3));il.Add(Instruction.Create(OpCodes.Brfalse,allow));
            il.Add(Instruction.Create(OpCodes.Ldarg_0));il.Add(Instruction.Create(OpCodes.Ldarg_1));il.Add(Instruction.Create(OpCodes.Ldind_I4));il.Add(Instruction.Create(OpCodes.Sub));il.Add(Instruction.Create(OpCodes.Ldc_I4_8));il.Add(Instruction.Create(OpCodes.Blt_Un,deny));
            il.Add(allow);il.Add(Instruction.Create(OpCodes.Ldarg_0));il.Add(Instruction.Create(OpCodes.Stind_I4));
            il.Add(Instruction.Create(OpCodes.Ldarg_2));il.Add(Instruction.Create(OpCodes.Ldc_I4_1));il.Add(Instruction.Create(OpCodes.Stind_I1));il.Add(Instruction.Create(OpCodes.Ldc_I4_1));il.Add(Instruction.Create(OpCodes.Ret));
            il.Add(deny);il.Add(Instruction.Create(OpCodes.Ret));
            return method;
        }
        static void InsertGate(MethodDef method,Instruction start,Instruction exit,FieldDef tick,FieldDef initialized,FieldDef visible,MethodDef gate,IMethod clock) {
            var prefix=new [] {
                Instruction.Create(OpCodes.Call,clock),
                Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldflda,tick),
                Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldflda,initialized),
                Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldfld,visible),
                Instruction.Create(OpCodes.Call,gate),Instruction.Create(OpCodes.Brfalse,exit)
            };
            int index=method.Body.Instructions.IndexOf(start);
            foreach(var instruction in prefix) method.Body.Instructions.Insert(index++,instruction);
        }
        static void Fixture(string input,string output) {
            // input is the built payload. The template is a separately compiled, emulator-free test.
            string template=Path.Combine(Path.GetDirectoryName(output),"GateTests.template.exe");
            using(var source=ModuleDefMD.Load(input)) using(var target=ModuleDefMD.Load(template)) {
                var from=source.Find("BlueStacks.Player.VMWindow",false).Methods.Single(m=>m.Name=="CriesAllowRepeatedShow");
                var to=target.Find("Cries.Performance.GateTests",false).Methods.Single(m=>m.Name=="Allow");
                if(from.Body.Variables.Count!=0||from.Body.ExceptionHandlers.Count!=0) throw new InvalidOperationException("Unexpected gate body shape.");
                var body=new CilBody();var map=new Dictionary<Instruction,Instruction>();
                foreach(var i in from.Body.Instructions) {var copy=new Instruction(i.OpCode,i.Operand);map.Add(i,copy);body.Instructions.Add(copy);}
                foreach(var i in body.Instructions) {
                    var branch=i.Operand as Instruction;
                    if(branch!=null)i.Operand=map[branch];
                    else if(i.Operand is IMethod || i.Operand is IField || i.Operand is ITypeDefOrRef)throw new InvalidOperationException("Gate must have no emulator/external dependencies.");
                }
                to.Body=body;target.Write(output);
            }
        }
        static void PipelineFixture(string input,string output) {
            var folder=Path.GetDirectoryName(output);
            using(var original=ModuleDefMD.Load(Path.Combine(folder,"HD-Player.original.exe")))
            using(var patched=ModuleDefMD.Load(input))
            using(var target=ModuleDefMD.Load(Path.Combine(folder,"PipelineTests.template.exe"))) {
                var type=target.Find("BlueStacks.Player.VMWindow",false);
                CopyBody(original.Find("BlueStacks.Player.VMWindow",false).Methods.Single(m=>m.Name=="VMWindow_MouseMove"),type.Methods.Single(m=>m.Name=="OriginalMove"),target);
                CopyBody(patched.Find("BlueStacks.Player.VMWindow",false).Methods.Single(m=>m.Name=="VMWindow_MouseMove"),type.Methods.Single(m=>m.Name=="PatchedMove"),target);
                CopyBody(patched.Find("BlueStacks.Player.VMWindow",false).Methods.Single(m=>m.Name=="CriesAllowRepeatedShow"),type.Methods.Single(m=>m.Name=="CriesAllowRepeatedShow"),target);
                target.Write(output);
            }
        }
        static void CopyBody(MethodDef from,MethodDef to,ModuleDef target) {
            if(from.Body.Variables.Count!=0)throw new InvalidOperationException("Unexpected fixture locals.");
            var methods=target.GetTypes().SelectMany(t=>t.Methods).ToDictionary(m=>m.FullName);
            var fields=target.GetTypes().SelectMany(t=>t.Fields).ToDictionary(f=>f.FullName);
            var importer=new Importer(target);
            var body=new CilBody {InitLocals=from.Body.InitLocals};
            var map=new Dictionary<Instruction,Instruction>();
            foreach(var i in from.Body.Instructions){var copy=new Instruction(i.OpCode,i.Operand);map.Add(i,copy);body.Instructions.Add(copy);}
            foreach(var i in body.Instructions){
                var method=i.Operand as IMethod;var field=i.Operand as IField;var branch=i.Operand as Instruction;
                if(method!=null){
                    MethodDef replacement;
                    if(method.FullName=="System.Int32 System.Environment::get_TickCount()")i.Operand=target.Find("Cries.Performance.FakeClock",false).Methods.Single(m=>m.Name=="get_Now");
                    else if(methods.TryGetValue(method.FullName,out replacement))i.Operand=replacement;
                    else if(method.DeclaringType.FullName.StartsWith("BlueStacks.")||method.DeclaringType.FullName.StartsWith("System.Windows.Forms."))throw new InvalidOperationException("Unmapped fixture method: "+method.FullName);
                    else i.Operand=importer.Import(method);
                }else if(field!=null){FieldDef replacement;if(!fields.TryGetValue(field.FullName,out replacement))throw new InvalidOperationException("Unmapped fixture field: "+field.FullName);i.Operand=replacement;}
                else if(branch!=null)i.Operand=map[branch];
                else if(i.Operand is ITypeDefOrRef)i.Operand=importer.Import((ITypeDefOrRef)i.Operand);
            }
            foreach(var h in from.Body.ExceptionHandlers){
                body.ExceptionHandlers.Add(new ExceptionHandler(h.HandlerType){TryStart=map[h.TryStart],TryEnd=h.TryEnd==null?null:map[h.TryEnd],HandlerStart=map[h.HandlerStart],HandlerEnd=h.HandlerEnd==null?null:map[h.HandlerEnd],FilterStart=h.FilterStart==null?null:map[h.FilterStart],CatchType=h.CatchType==null?null:importer.Import(h.CatchType)});
            }
            to.Body=body;
        }
    }
}
