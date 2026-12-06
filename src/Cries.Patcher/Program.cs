using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;

namespace Cries.Patcher {
    internal static class Program {
        internal const string BaseHash = "6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA";
        internal const string TargetType = "BlueStacks.BlueStacksUI.MainWindow";
        internal const string TargetMethod = "SetWindowTitle";

        private static int Main(string[] args) {
            try {
                if (args.Length != 3 || (args[0] != "patch" && args[0] != "verify"))
                    throw new ArgumentException("Usage: Cries.Patcher.exe patch|verify <original.exe> <patched.exe>");
                string original = Path.GetFullPath(args[1]);
                string output = Path.GetFullPath(args[2]);
                if (String.Equals(original, output, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidOperationException("Original and output paths must differ.");
                Require(HashFile(original) == BaseHash, "Input hash is not the pinned BlueStacks 4.220.0.4001 client.");
                if (args[0] == "patch") {
                    Require(!File.Exists(output), "Output already exists; use a fresh build directory.");
                    Patch(original, output);
                }
                var report = Verify(original, output);
                Console.WriteLine(new JavaScriptSerializer().Serialize(report));
                return 0;
            } catch (Exception error) {
                Console.Error.WriteLine(error.GetType().Name + ": " + error.Message);
                return 1;
            }
        }

        private static void Patch(string input, string output) {
            using (var module = ModuleDefMD.Load(input)) {
                Require(module.Assembly.Version.ToString() == "4.220.0.4001", "Unexpected assembly version.");
                Require(!module.IsStrongNameSigned, "Strong-named input requires a separately reviewed signing strategy.");
                var method = FindMethod(module);
                CheckOriginalPrefix(method);
                var il = method.Body.Instructions;
                // Keep instruction identities and the rest of the method. The stack
                // before Window.set_Title remains [this, string]. No registry or
                // installation identifiers are renamed.
                il[1].OpCode = OpCodes.Ldstr;
                il[1].Operand = "Cries";
                il[2].OpCode = OpCodes.Nop;
                il[2].Operand = null;
                il[3].OpCode = OpCodes.Nop;
                il[3].Operand = null;
                method.Body.KeepOldMaxStack = true;
                var options = new ModuleWriterOptions(module);
                options.MetadataOptions.Flags = MetadataFlags.PreserveAll;
                options.PEHeadersOptions.TimeDateStamp = 0;
                module.Write(output, options);
            }
        }

        private static Dictionary<string, object> Verify(string original, string patched) {
            using (var before = ModuleDefMD.Load(original))
            using (var after = ModuleDefMD.Load(patched)) {
                Require(before.Assembly.FullName == after.Assembly.FullName, "Assembly identity changed.");
                Require(before.Mvid == after.Mvid, "Module MVID changed.");
                Require(before.Machine == after.Machine, "PE machine changed.");
                Require(before.Cor20HeaderFlags == after.Cor20HeaderFlags, "CLR flags changed.");
                Require(before.GetAssemblyRefs().Select(r => r.FullName).SequenceEqual(after.GetAssemblyRefs().Select(r => r.FullName)), "Assembly references changed.");
                var oldMethods = before.GetTypes().SelectMany(t => t.Methods).ToArray();
                var newMethods = after.GetTypes().SelectMany(t => t.Methods).ToArray();
                Require(oldMethods.Length == newMethods.Length, "Method count changed.");
                var newByToken = newMethods.ToDictionary(m => m.MDToken.Raw);
                int changed = 0;
                foreach (var oldMethod in oldMethods) {
                    MethodDef newMethod;
                    Require(newByToken.TryGetValue(oldMethod.MDToken.Raw, out newMethod), "Method token was not preserved.");
                    Require(oldMethod.FullName == newMethod.FullName, "Method identity changed.");
                    if (BodyFingerprint(oldMethod) != BodyFingerprint(newMethod)) {
                        changed++;
                        Require(oldMethod.DeclaringType.FullName == TargetType && oldMethod.Name == TargetMethod, "Unexpected changed method: " + oldMethod.FullName);
                        VerifyTitleChange(oldMethod, newMethod);
                    }
                }
                Require(changed == 1, "Expected exactly one changed method.");
                Require(before.Resources.Count == after.Resources.Count, "Resource count changed.");
                int embeddedResources = 0;
                for (int i = 0; i < before.Resources.Count; i++) {
                    var oldResource = before.Resources[i];
                    var newResource = after.Resources[i];
                    Require(oldResource.Name == newResource.Name && oldResource.Attributes == newResource.Attributes && oldResource.ResourceType == newResource.ResourceType, "Resource identity changed.");
                    var oldEmbedded = oldResource as EmbeddedResource;
                    var newEmbedded = newResource as EmbeddedResource;
                    if (oldEmbedded != null) {
                        Require(newEmbedded != null, "Embedded resource type changed.");
                        Require(Hash(oldEmbedded.CreateReader().ToArray()) == Hash(newEmbedded.CreateReader().ToArray()), "Embedded WPF resource data changed.");
                        embeddedResources++;
                    }
                }
                return new Dictionary<string, object> {
                    { "patchId", "cries-title-v1" },
                    { "originalSha256", HashFile(original) },
                    { "patchedSha256", HashFile(patched) },
                    { "assemblyVersion", after.Assembly.Version.ToString() },
                    { "comparedMethods", oldMethods.Length },
                    { "changedMethods", changed },
                    { "embeddedResourcesPreserved", embeddedResources },
                    { "visibleTitle", "Cries" },
                    { "authenticode", "Modified output is not signed by BlueStacks" },
                    { "runtimeVerified", false }
                };
            }
        }

        private static void VerifyTitleChange(MethodDef before, MethodDef after) {
            CheckOriginalPrefix(before);
            var a = before.Body.Instructions;
            var b = after.Body.Instructions;
            Require(a.Count == b.Count, "Instruction count changed.");
            Require(b[1].OpCode == OpCodes.Ldstr && (string)b[1].Operand == "Cries", "Cries title literal missing.");
            Require(b[2].OpCode == OpCodes.Nop && b[2].Operand == null && b[3].OpCode == OpCodes.Nop && b[3].Operand == null, "Unexpected title prefix.");
            for (int i = 0; i < a.Count; i++) {
                if (i >= 1 && i <= 3) continue;
                Require(InstructionFingerprint(before, a[i]) == InstructionFingerprint(after, b[i]), "Unexpected instruction change at index " + i);
            }
            Require(BodyMetadata(before) == BodyMetadata(after), "Local variables or exception handlers changed.");
        }

        private static void CheckOriginalPrefix(MethodDef method) {
            Require(method.HasBody && method.Body.Instructions.Count >= 5, "Target has no expected body.");
            Require(method.MethodSig.Params.Count == 1 && method.MethodSig.Params[0].FullName == "System.String", "Unexpected title method signature.");
            var il = method.Body.Instructions;
            Require(il[0].OpCode == OpCodes.Ldarg_0 && il[1].OpCode == OpCodes.Ldarg_1, "Unexpected original title arguments.");
            Require(il[2].OpCode == OpCodes.Ldstr && (string)il[2].Operand == "bgp64", "Unexpected original OEM literal.");
            var display = il[3].Operand as IMethod;
            var title = il[4].Operand as IMethod;
            Require(il[3].OpCode == OpCodes.Call && display != null && display.DeclaringType.FullName == "BlueStacks.Common.Utils" && display.Name == "GetDisplayName", "Original display-name call missing.");
            Require(il[4].OpCode == OpCodes.Call && title != null && title.DeclaringType.FullName == "System.Windows.Window" && title.Name == "set_Title", "Original title setter missing.");
        }

        private static MethodDef FindMethod(ModuleDef module) {
            var type = module.Find(TargetType, false);
            Require(type != null, "MainWindow type not found.");
            var methods = type.Methods.Where(m => m.Name == TargetMethod).ToArray();
            Require(methods.Length == 1, "Title method is missing or ambiguous.");
            return methods[0];
        }

        private static string BodyFingerprint(MethodDef method) {
            if (!method.HasBody) return "NO_BODY";
            return BodyMetadata(method) + "\n" + String.Join("\n", method.Body.Instructions.Select(i => InstructionFingerprint(method, i)));
        }

        private static string BodyMetadata(MethodDef method) {
            if (!method.HasBody) return "NO_BODY";
            var body = method.Body;
            return body.InitLocals.ToString() + "|" + String.Join(",", body.Variables.Select(v => v.Type.FullName)) + "|" +
                String.Join(";", body.ExceptionHandlers.Select(h => h.HandlerType + ":" + Index(body, h.TryStart) + ":" + Index(body, h.TryEnd) + ":" + Index(body, h.HandlerStart) + ":" + Index(body, h.HandlerEnd) + ":" + Index(body, h.FilterStart) + ":" + (h.CatchType == null ? "" : h.CatchType.FullName)));
        }

        private static string InstructionFingerprint(MethodDef owner, Instruction instruction) {
            object value = instruction.Operand;
            string label;
            if (value == null) label = "";
            else if (value is Instruction) label = "branch:" + Index(owner.Body, (Instruction)value);
            else if (value is IList<Instruction>) label = "switch:" + String.Join(",", ((IList<Instruction>)value).Select(i => Index(owner.Body, i)));
            else if (value is IFullName) label = ((IFullName)value).FullName;
            else if (value is Local) label = "local:" + ((Local)value).Index;
            else if (value is Parameter) label = "arg:" + ((Parameter)value).Index;
            else if (value is float) label = ((float)value).ToString("R", CultureInfo.InvariantCulture);
            else if (value is double) label = ((double)value).ToString("R", CultureInfo.InvariantCulture);
            else label = Convert.ToString(value, CultureInfo.InvariantCulture);
            return instruction.OpCode.Code.ToString() + " " + label;
        }

        private static int Index(CilBody body, Instruction instruction) { return instruction == null ? -1 : body.Instructions.IndexOf(instruction); }
        private static void Require(bool condition, string message) { if (!condition) throw new InvalidOperationException(message); }
        private static string HashFile(string path) { return Hash(File.ReadAllBytes(path)); }
        private static string Hash(byte[] bytes) { using (var sha = SHA256.Create()) { return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", ""); } }
    }
}
