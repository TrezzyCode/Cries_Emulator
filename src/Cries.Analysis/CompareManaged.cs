using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;

namespace Cries.Analysis {
    internal static class CompareManaged {
        static int Main(string[] args) {
            try {
                if (args.Length != 3) throw new ArgumentException("Usage: CompareManaged.exe <original> <reference> <report.json>");
                using (var original = ModuleDefMD.Load(args[0]))
                using (var reference = ModuleDefMD.Load(args[1])) {
                    var oldMethods = IndexNames(original.GetTypes().SelectMany(t => t.Methods),m => m.FullName);
                    var newMethods = IndexNames(reference.GetTypes().SelectMany(t => t.Methods),m => m.FullName);
                    var changed = new List<object>();
                    foreach (var entry in oldMethods) {
                        MethodDef candidate;
                        if (!newMethods.TryGetValue(entry.Key,out candidate)) continue;
                        var before = entry.Value;
                        if (Fingerprint(before) == Fingerprint(candidate)) continue;
                        var a = before.HasBody ? before.Body.Instructions.Select(i => InstructionKey(before,i)).ToArray() : new string[0];
                        var b = candidate.HasBody ? candidate.Body.Instructions.Select(i => InstructionKey(candidate,i)).ToArray() : new string[0];
                        int prefix=0;
                        while (prefix < Math.Min(a.Length,b.Length) && a[prefix] == b[prefix]) prefix++;
                        int suffix=0;
                        while (suffix < Math.Min(a.Length,b.Length)-prefix && a[a.Length-suffix-1] == b[b.Length-suffix-1]) suffix++;
                        changed.Add(new { method=entry.Key, originalInstructionCount=a.Length, referenceInstructionCount=b.Length, originalFlags=before.Attributes.ToString(), referenceFlags=candidate.Attributes.ToString(), firstDifferentInstruction=prefix, originalDelta=a.Skip(Math.Max(0,prefix-2)).Take(Math.Min(100,a.Length-Math.Max(0,prefix-2)-Math.Max(0,suffix-2))).ToArray(), referenceDelta=b.Skip(Math.Max(0,prefix-2)).Take(Math.Min(100,b.Length-Math.Max(0,prefix-2)-Math.Max(0,suffix-2))).ToArray() });
                    }
                    var oldResources = original.Resources.OfType<EmbeddedResource>().ToDictionary(r=>r.Name.String,r=>Digest(r.CreateReader().ToArray()));
                    var newResources = reference.Resources.OfType<EmbeddedResource>().ToDictionary(r=>r.Name.String,r=>Digest(r.CreateReader().ToArray()));
                    var resourceChanges = oldResources.Keys.Union(newResources.Keys).Where(k=>!oldResources.ContainsKey(k)||!newResources.ContainsKey(k)||oldResources[k]!=newResources[k]).Select(k=>new {name=k,originalSha256=oldResources.ContainsKey(k)?oldResources[k]:null,referenceSha256=newResources.ContainsKey(k)?newResources[k]:null}).ToArray();
                    var oldFields=IndexNames(original.GetTypes().SelectMany(t=>t.Fields),f=>f.FullName).ToDictionary(x=>x.Key,x=>x.Value.Attributes.ToString()+"|"+(x.Value.Constant==null?"":Convert.ToString(x.Value.Constant.Value,CultureInfo.InvariantCulture)));
                    var newFields=IndexNames(reference.GetTypes().SelectMany(t=>t.Fields),f=>f.FullName).ToDictionary(x=>x.Key,x=>x.Value.Attributes.ToString()+"|"+(x.Value.Constant==null?"":Convert.ToString(x.Value.Constant.Value,CultureInfo.InvariantCulture)));
                    var fieldChanges=oldFields.Keys.Intersect(newFields.Keys).Where(k=>oldFields[k]!=newFields[k]).Select(k=>new {field=k,original=oldFields[k],reference=newFields[k]}).ToArray();
                    var report=new {
                        original=Path.GetFullPath(args[0]), reference=Path.GetFullPath(args[1]),
                        originalVersion=original.Assembly.Version.ToString(),referenceVersion=reference.Assembly.Version.ToString(),
                        originalMachine=original.Machine.ToString(),referenceMachine=reference.Machine.ToString(),
                        originalMethodCount=oldMethods.Count,referenceMethodCount=newMethods.Count,
                        changedMethods=changed,
                        addedMethods=newMethods.Keys.Except(oldMethods.Keys).ToArray(),removedMethods=oldMethods.Keys.Except(newMethods.Keys).ToArray(),
                        addedAssemblyReferences=reference.GetAssemblyRefs().Select(r=>r.FullName).Except(original.GetAssemblyRefs().Select(r=>r.FullName)).ToArray(),
                        resourceChanges=resourceChanges,fieldChanges=fieldChanges,
                        execution="Static metadata/IL analysis only; target assemblies were not loaded for execution."
                    };
                    var serializer=new JavaScriptSerializer {MaxJsonLength=Int32.MaxValue};
                    File.WriteAllText(args[2],serializer.Serialize(report));
                    Console.WriteLine("Methods changed: {0}; added: {1}; removed: {2}; resources changed: {3}; fields changed: {4}",changed.Count,report.addedMethods.Length,report.removedMethods.Length,resourceChanges.Length,fieldChanges.Length);
                }
                return 0;
            } catch(Exception error) { Console.Error.WriteLine(error); return 1; }
        }
        static string Fingerprint(MethodDef m) {
            if(!m.HasBody)return m.Attributes+"|NO_BODY";
            var body=m.Body;
            return m.Attributes+"|"+body.InitLocals+"|"+String.Join(",",body.Variables.Select(v=>v.Type.FullName))+"|"+
                String.Join(";",body.ExceptionHandlers.Select(h=>h.HandlerType+":"+Index(body,h.TryStart)+":"+Index(body,h.TryEnd)+":"+Index(body,h.HandlerStart)+":"+Index(body,h.HandlerEnd)+":"+Index(body,h.FilterStart)+":"+(h.CatchType==null?"":h.CatchType.FullName)))+"\n"+
                String.Join("\n",body.Instructions.Select(i=>InstructionKey(m,i)));
        }
        static string InstructionKey(MethodDef owner,Instruction i) {
            var value=i.Operand; string text;
            if(value==null)text="";
            else if(value is Instruction)text="branch:"+Index(owner.Body,(Instruction)value);
            else if(value is IList<Instruction>)text="switch:"+String.Join(",",((IList<Instruction>)value).Select(x=>Index(owner.Body,x)));
            else if(value is IFullName)text=((IFullName)value).FullName;
            else if(value is Local)text="local:"+((Local)value).Index;
            else if(value is Parameter)text="arg:"+((Parameter)value).Index;
            else if(value is float)text=((float)value).ToString("R",CultureInfo.InvariantCulture);
            else if(value is double)text=((double)value).ToString("R",CultureInfo.InvariantCulture);
            else text=Convert.ToString(value,CultureInfo.InvariantCulture);
            return i.OpCode.Code+" "+text;
        }
        static int Index(CilBody body,Instruction i){return i==null?-1:body.Instructions.IndexOf(i);}
        static Dictionary<string,T> IndexNames<T>(IEnumerable<T> items,Func<T,string> name) {
            var result=new Dictionary<string,T>();
            foreach(var group in items.GroupBy(name)) {
                int occurrence=0;
                foreach(var item in group) { occurrence++; result.Add(group.Key+(occurrence>1?" [duplicate "+occurrence+"]":""),item); }
            }
            return result;
        }
        static string Digest(byte[] data){using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","");}
    }
}
