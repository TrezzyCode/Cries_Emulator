using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
class V3Patcher {
 static string Hash(string p){using(var s=File.OpenRead(p))using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(s)).Replace("-","");}
 static MethodDef Method(ModuleDef m,string type,string name){return m.GetTypes().Single(t=>t.FullName==type).Methods.Single(x=>x.Name==name);}
 static void ConstReturn(MethodDef method,bool value){method.Body=new CilBody();method.Body.Instructions.Add(Instruction.Create(value?OpCodes.Ldc_I4_1:OpCodes.Ldc_I4_0));method.Body.Instructions.Add(Instruction.Create(OpCodes.Ret));}
 static void Noop(MethodDef method){if(method.MethodSig.RetType.ElementType!=ElementType.Void)throw new Exception("Not void: "+method.FullName);method.Body=new CilBody();method.Body.Instructions.Add(Instruction.Create(OpCodes.Ret));}
 static IMethod EntryMethod(ModuleDef m,string name,bool section){var ar=new AssemblyRefUser(new AssemblyNameInfo("Cries.Desktop, Version=0.2.0.0, Culture=neutral, PublicKeyToken=null"));var tr=new TypeRefUser(m,"Cries.Desktop","Entry",ar);return new MemberRefUser(m,name,section?MethodSig.CreateStatic(m.CorLibTypes.Void,m.CorLibTypes.Object,m.CorLibTypes.String):MethodSig.CreateStatic(m.CorLibTypes.Void,m.CorLibTypes.Object),tr);}
 static void Redirect(ModuleDef m,MethodDef method,string route,bool section,bool commonHandler){var body=new CilBody();body.Instructions.Add(Instruction.Create(OpCodes.Ldarg_0));if(commonHandler){var field=method.DeclaringType.Fields.Single(f=>f.Name=="ParentWindow");body.Instructions.Add(Instruction.Create(OpCodes.Ldfld,field));}if(section)body.Instructions.Add(Instruction.Create(OpCodes.Ldarg_1));body.Instructions.Add(Instruction.Create(OpCodes.Call,EntryMethod(m,route,section)));body.Instructions.Add(Instruction.Create(OpCodes.Ret));method.Body=body;}
 static void Hook(ModuleDef m,MethodDef method,string hook){
  var ar=new AssemblyRefUser(new AssemblyNameInfo("Cries.Desktop, Version=0.2.0.0, Culture=neutral, PublicKeyToken=null"));
  var tr=new TypeRefUser(m,"Cries.Desktop","Entry",ar);var mr=new MemberRefUser(m,hook,MethodSig.CreateStatic(m.CorLibTypes.Void,m.CorLibTypes.Object),tr);
  foreach(var ret in method.Body.Instructions.Where(i=>i.OpCode==OpCodes.Ret).ToArray()){
   int index=method.Body.Instructions.IndexOf(ret);ret.OpCode=OpCodes.Ldarg_0;ret.Operand=null;method.Body.Instructions.Insert(index+1,Instruction.Create(OpCodes.Call,mr));method.Body.Instructions.Insert(index+2,Instruction.Create(OpCodes.Ret));
  }method.Body.KeepOldMaxStack=false;
 }
 static string Fingerprint(MethodDef m){if(!m.HasBody)return "-";return string.Join("\n",m.Body.Instructions.Select(i=>i.OpCode.Code+" "+(i.Operand==null?"":i.Operand is Instruction?"@"+m.Body.Instructions.IndexOf((Instruction)i.Operand):i.Operand.ToString())));}
 static object Patch(string input,string output,bool common){
  string expected=common?"C027DB65ADBC794DECC1C3AF2A702184E8140C3E431A0CB324574E33C6BAF9FC":"6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA";
  if(Hash(input)!=expected)throw new Exception("Pinned original hash mismatch: "+input);if(File.Exists(output))throw new Exception("Output exists");
  using(var m=ModuleDefMD.Load(input)){
   if(m.IsStrongNameSigned)throw new Exception("Unexpected strong-name signature");
   if(common){
    var fps=Method(m,"BlueStacks.Common.EngineSettingBaseViewModel","set_EnableHighFrameRates");var caps=fps.Body.Instructions.Where(i=>i.IsLdcI4()&&i.GetLdcI4Value()==240).ToArray();if(caps.Length!=1)throw new Exception("Unexpected FPS high-mode shape");caps[0].OpCode=OpCodes.Ldc_I4;caps[0].Operand=1000;
    ConstReturn(Method(m,"BlueStacks.Common.FeatureManager","get_IsHtmlHome"),false);
    ConstReturn(Method(m,"BlueStacks.Common.FeatureManager","get_IsPromotionDisabled"),true);
   }else{
    Redirect(m,Method(m,"BlueStacks.BlueStacksUI.CommonHandlers","LaunchSettingsWindow"),"RouteSettings",true,true);
    Redirect(m,Method(m,"BlueStacks.BlueStacksUI.MainWindow","OpenSettingsWindow"),"RouteSettings",true,false);
    Redirect(m,Method(m,"BlueStacks.BlueStacksUI.MainWindow","CloseWindow"),"RouteClose",false,false);
    Noop(Method(m,"BlueStacks.BlueStacksUI.MainWindow","ToggleFullScreenToastVisibility"));
    foreach(string name in new[]{"HideTopBarInFullscreen","ToggleTopbarButtonVisibilityInFullscreen","ToggleTopbarVisibilityInFullscreen"})Noop(Method(m,"BlueStacks.BlueStacksUI.TopbarOptions",name));
    foreach(string name in new[]{"ToggleSidebarVisibilityInFullscreen","ToggleSidebarButtonVisibilityInFullscreen"})Noop(Method(m,"BlueStacks.BlueStacksUI.Sidebar",name));
    var fullscreen=Method(m,"BlueStacks.BlueStacksUI.TopbarOptions","ParentWindow_FullScreenChangedEvent");var route=EntryMethod(m,"RouteFullscreenEvent",false);var fullRoute=new MemberRefUser(m,"RouteFullscreenEvent",MethodSig.CreateStatic(m.CorLibTypes.Void,m.CorLibTypes.Object,m.CorLibTypes.Object),route.DeclaringType);fullscreen.Body=new CilBody();fullscreen.Body.Instructions.Add(Instruction.Create(OpCodes.Ldarg_0));fullscreen.Body.Instructions.Add(Instruction.Create(OpCodes.Ldarg_2));fullscreen.Body.Instructions.Add(Instruction.Create(OpCodes.Call,fullRoute));fullscreen.Body.Instructions.Add(Instruction.Create(OpCodes.Ret));
    Redirect(m,Method(m,"BlueStacks.BlueStacksUI.CommonHandlers","KeyMapButtonHandler"),"RouteEditor",false,true);
    Redirect(m,Method(m,"BlueStacks.BlueStacksUI.KMManager","ShowAdvancedSettings"),"RouteEditor",false,false);
    foreach(string name in new[]{"ShowOverlayWindow","ShowOverlayWindowAfterReparenting","ShowDynamicOverlay","HandleInputMapperWindow"})Noop(Method(m,"BlueStacks.BlueStacksUI.KMManager",name));
    var constructor=Method(m,"BlueStacks.BlueStacksUI.MainWindow",".ctor");
    if(constructor.Body.Instructions.Any(i=>i.Operand is IMethod&&new[]{"Show","ShowDialog"}.Contains(((IMethod)i.Operand).Name.String)))throw new Exception("Window shows before constructor curtain");
    Hook(m,constructor,"PrepareWindow");
    Hook(m,Method(m,"BlueStacks.BlueStacksUI.MainWindow","MainWindow_Loaded"),"AttachWindow");
    Hook(m,Method(m,"BlueStacks.BlueStacksUI.HomeApp",".ctor"),"AttachHome");
    var title=Method(m,"BlueStacks.BlueStacksUI.MainWindow","SetWindowTitle");var il=title.Body.Instructions;if(il.Count<5||il[0].OpCode!=OpCodes.Ldarg_0)throw new Exception("Unexpected title method");il[1].OpCode=OpCodes.Ldstr;il[1].Operand="Cries";for(int i=2;i<=3;i++){il[i].OpCode=OpCodes.Nop;il[i].Operand=null;}
    var boot=Method(m,"BlueStacks.BlueStacksUI.WelcomeTab","Init");var image=boot.Body.Instructions.Single(i=>i.OpCode==OpCodes.Ldstr&&(string)i.Operand=="Promo\\boot_promo_0.png");image.Operand="Cries\\icon.png";
    Hook(m,boot,"AttachLoading");
    // Keep native viewport accounting for a collapsed sidebar, but remove the
    // legacy +/-60 window resizing. Cries has no visible vertical sidebar.
    var sidebar=Method(m,"BlueStacks.BlueStacksUI.Sidebar","SidebarVisiblityChanged");sidebar.Body.SimplifyBranches();
    var sizing=sidebar.Body.Instructions.Where(i=>i.Operand is IMethod&&(((IMethod)i.Operand).FullName=="System.Void System.Windows.FrameworkElement::set_Width(System.Double)"||((IMethod)i.Operand).FullName=="System.Void System.Windows.FrameworkElement::set_Height(System.Double)")).ToArray();
    if(sizing.Length!=3)throw new Exception("Unexpected native sidebar resize contract");
    foreach(var instruction in sizing){int n=sidebar.Body.Instructions.IndexOf(instruction);instruction.OpCode=OpCodes.Pop;instruction.Operand=null;sidebar.Body.Instructions.Insert(n+1,Instruction.Create(OpCodes.Pop));}
    sidebar.Body.Instructions.Insert(0,Instruction.Create(OpCodes.Ldc_I4_2));sidebar.Body.Instructions.Insert(1,Instruction.Create(OpCodes.Starg,sidebar.Parameters[1]));sidebar.Body.KeepOldMaxStack=true;
    foreach(var pair in new[]{new[]{"PromotionManager","ReloadPromotionsAsync"},new[]{"HomeAppManager","InitAppPromotionEvents"},new[]{"HomeAppManager","AddAppSuggestionIcon"},new[]{"HomeAppManager","InitiateHtmlSidePanel"},new[]{"HomeApp","InitUIAppPromotionEvents"},new[]{"HomeApp","InitiateSideHtmlBrowser"},new[]{"HomeApp","OpenSearchSuggestions"}})Noop(Method(m,"BlueStacks.BlueStacksUI."+pair[0],pair[1]));
    // The replacement desktop does not use stock promotion/usage reporting.
    // Stop the collector and persistence together, not only its HTTP sender.
    // Keep query APIs, dictionary initialization and diagnostic Logger intact.
    foreach(var pair in new[]{new[]{"AppUsageTimer","StartTimer"},new[]{"AppUsageTimer","StopTimer"},new[]{"AppUsageTimer","StartTimerAfterResume"},new[]{"AppUsageTimer","SessionEventHandler"},new[]{"AppUsageTimer","SaveData"},new[]{"PromotionManager","SendAppUsageStats"},new[]{"ClientStats","SendStatsAsync"},new[]{"ClientStats","SendStats"}})Noop(Method(m,"BlueStacks.BlueStacksUI."+pair[0],pair[1]));
   }
   var options=new ModuleWriterOptions(m);options.MetadataOptions.Flags=MetadataFlags.PreserveAll;options.PEHeadersOptions.TimeDateStamp=0;m.Write(output,options);
  }
  using(var a=ModuleDefMD.Load(input))using(var b=ModuleDefMD.Load(output)){
   if(a.Assembly.FullName!=b.Assembly.FullName||a.Mvid!=b.Mvid)throw new Exception("Assembly identity changed");
   var changes=new List<string>();var byToken=b.GetTypes().SelectMany(t=>t.Methods).ToDictionary(x=>x.MDToken.Raw);
   foreach(var old in a.GetTypes().SelectMany(t=>t.Methods)){var current=byToken[old.MDToken.Raw];if(old.FullName!=current.FullName)throw new Exception("Token changed");if(Fingerprint(old)!=Fingerprint(current))changes.Add(old.FullName);}
   int expectedCount=common?3:37;if(changes.Count!=expectedCount)throw new Exception("Unexpected changed method count "+changes.Count+" / "+expectedCount);
   if(a.Resources.Count!=b.Resources.Count)throw new Exception("Resource count changed");for(int i=0;i<a.Resources.Count;i++){var x=a.Resources[i] as EmbeddedResource;var y=b.Resources[i] as EmbeddedResource;if(x!=null&&(y==null||!x.CreateReader().ToArray().SequenceEqual(y.CreateReader().ToArray())))throw new Exception("Embedded resource changed");}
   if(common){var setter=Method(b,"BlueStacks.Common.EngineSettingBaseViewModel","set_EnableHighFrameRates");if(setter.Body.Instructions.Count(i=>i.IsLdcI4()&&i.GetLdcI4Value()==1000)!=1||setter.Body.Instructions.Count(i=>i.IsLdcI4()&&i.GetLdcI4Value()==60)!=3)throw new Exception("FPS 60/1000 contract failed");}
   return new{input=input,output=output,originalSha256=expected,patchedSha256=Hash(output),changedMethods=changes,resourcesPreserved=true};
  }
 }
 static int Main(string[] args){try{Directory.CreateDirectory(args[2]);var r=new[]{Patch(args[0],Path.Combine(args[2],"Bluestacks.exe"),false),Patch(args[1],Path.Combine(args[2],"HD-Common.dll"),true)};Console.WriteLine(new JavaScriptSerializer{MaxJsonLength=int.MaxValue}.Serialize(r));return 0;}catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
