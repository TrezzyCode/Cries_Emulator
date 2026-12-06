using System;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;

namespace Cries.Analysis {
    internal static class FindManagedReferences {
        static int Main(string[] args) {
            try {
                if (args.Length != 3) throw new ArgumentException("Usage: FindManaged.exe <assembly> <regex> <report.json>");
                var pattern = new Regex(args[1], RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
                using (var module = ModuleDefMD.Load(args[0])) {
                    var methods = module.GetTypes().SelectMany(t => t.Methods).Where(m =>
                        pattern.IsMatch(m.FullName) || (m.HasBody && m.Body.Instructions.Any(i =>
                            ((i.OpCode == OpCodes.Ldstr && pattern.IsMatch((string)i.Operand)) || (i.Operand is IFullName && pattern.IsMatch(((IFullName)i.Operand).FullName)))))).ToArray();
                    var report = new {
                        input = Path.GetFullPath(args[0]), version = module.Assembly.Version.ToString(),
                        execution = "Metadata and IL only; input assembly not executed.",
                        methods = methods.Select(m => new {
                            name = m.FullName,
                            nativeModule = m.ImplMap == null ? null : m.ImplMap.Module.Name.String,
                            instructions = m.HasBody ? m.Body.Instructions.Select(i => new {
                                offset = i.Offset, opcode = i.OpCode.Name,
                                operand = Format(i.Operand)
                            }).ToArray() : null
                        }).ToArray()
                    };
                    var destination = Path.GetFullPath(args[2]);
                    Directory.CreateDirectory(Path.GetDirectoryName(destination));
                    File.WriteAllText(destination, new JavaScriptSerializer { MaxJsonLength = Int32.MaxValue }.Serialize(report));
                    Console.WriteLine("Matched methods: " + methods.Length);
                }
                return 0;
            } catch (Exception e) { Console.Error.WriteLine(e.Message); return 1; }
        }
        static string Format(object value) {
            if (value == null) return null;
            var instruction = value as Instruction;
            if (instruction != null) return "IL_" + instruction.Offset.ToString("X4");
            var named = value as IFullName;
            return named == null ? Convert.ToString(value, System.Globalization.CultureInfo.InvariantCulture) : named.FullName;
        }
    }
}

