using System;
using System.Collections.Generic;
using System.Linq;
using dnlib.DotNet;
using dnlib.DotNet.Emit;

namespace Cries.TitleSmoke {
    internal static class FixtureBuilder {
        private static int Main(string[] args) {
            try {
                if (args.Length != 3) throw new ArgumentException("Usage: FixtureBuilder.exe <inspected-client> <template> <output>");
                using (var source = ModuleDefMD.Load(args[0]))
                using (var target = ModuleDefMD.Load(args[1])) {
                    var from = source.Find("BlueStacks.BlueStacksUI.MainWindow",false).Methods.Single(m => m.Name == "SetWindowTitle");
                    var to = target.Find("BlueStacks.BlueStacksUI.MainWindow",false).Methods.Single(m => m.Name == "SetWindowTitle");
                    if (from.Body.Variables.Count != 0 || from.Body.ExceptionHandlers.Count != 0) throw new InvalidOperationException("Unexpected source locals or exception handlers.");
                    var methods = target.GetTypes().SelectMany(t => t.Methods).ToDictionary(m => m.FullName);
                    var fields = target.GetTypes().SelectMany(t => t.Fields).ToDictionary(f => f.FullName);
                    var importer = new Importer(target);
                    var unmapped = new List<string>();
                    var body = new CilBody { InitLocals = from.Body.InitLocals, MaxStack = from.Body.MaxStack, KeepOldMaxStack = true };
                    var map = new Dictionary<Instruction,Instruction>();
                    foreach (var instruction in from.Body.Instructions) {
                        var clone = new Instruction(instruction.OpCode,instruction.Operand);
                        map.Add(instruction,clone);
                        body.Instructions.Add(clone);
                    }
                    foreach (var instruction in body.Instructions) {
                        var method = instruction.Operand as IMethod;
                        var field = instruction.Operand as IField;
                        var branch = instruction.Operand as Instruction;
                        var type = instruction.Operand as ITypeDefOrRef;
                        if (method != null) {
                            MethodDef mapped;
                            if (method.DeclaringType.FullName.StartsWith("BlueStacks.",StringComparison.Ordinal) && !methods.ContainsKey(method.FullName)) unmapped.Add(method.FullName);
                            instruction.Operand = methods.TryGetValue(method.FullName,out mapped) ? (IMethod)mapped : importer.Import(method);
                        } else if (field != null) {
                            FieldDef mapped;
                            if (field.DeclaringType.FullName.StartsWith("BlueStacks.",StringComparison.Ordinal) && !fields.ContainsKey(field.FullName)) unmapped.Add(field.FullName);
                            instruction.Operand = fields.TryGetValue(field.FullName,out mapped) ? (IField)mapped : importer.Import(field);
                        } else if (branch != null) instruction.Operand = map[branch];
                        else if (type != null) instruction.Operand = importer.Import(type);
                    }
                    if (unmapped.Count != 0) throw new InvalidOperationException("Emulator references must be explicitly stubbed: " + String.Join("; ",unmapped));
                    to.Body = body;
                    target.Write(args[2]);
                    Console.WriteLine("Copied inspected SetWindowTitle IL into isolated WPF logic fixture.");
                }
                return 0;
            } catch (Exception error) { Console.Error.WriteLine(error); return 1; }
        }
    }
}
