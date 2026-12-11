using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Threading;
using System.Web.Script.Serialization;
using Cries.Viewmodel;

namespace Cries.FovTraining {
 internal static class RuntimeProgram {
  static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
  static string Hash(string path){using(var f=File.OpenRead(path))using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(f)).Replace("-","");}
  static void Save(string path,object value){string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";File.WriteAllText(temp,Json.Serialize(value));if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);}
  static void Pin(string path,string expected){if(!File.Exists(path)||Hash(path)!=expected)throw new InvalidDataException("Runtime payload mismatch: "+Path.GetFileName(path));}
  static bool Enabled(Dictionary<string,object> manifest,string key){return manifest.ContainsKey(key)&&Equals(manifest[key],true);}
  static bool Exists(string name){var all=Process.GetProcessesByName(name);bool result=all.Length>0;foreach(var p in all)p.Dispose();return result;}
  static void SkinStatus(string inspect,object value){try{Save(Path.Combine(inspect,"local-skin-last.json"),value);}catch(IOException){}catch(UnauthorizedAccessException){}}
  static bool PrepareSkinPreview(string root,string inspect,Dictionary<string,object> manifest,LocalSkinChannel skins,out ulong until){
   until=Channel.GetTickCount64()+12500;if(!manifest.ContainsKey("localSkinPacks")||!Equals(manifest["localSkinPacks"],true))return true;
   try{var pack=LocalSkinPack.LoadSelected(root);until=Channel.GetTickCount64()+12500;ulong revision=skins.Publish(pack,until);SkinStatus(inspect,new{schema=1,status="published-for-preview",revision=revision,deadline=until,pack=pack.Info(),gameFilesChanged=false});return true;}
   catch(Exception e){skins.Revoke();until=0;SkinStatus(inspect,new{schema=1,status="original-rendering-pack-unavailable",reason=e.GetType().Name+": "+e.Message,previewEnabled=false});return false;}
  }
  [STAThread] static int Main(string[] args){
   if(args.Length==2&&args[0]=="--self-test")return SelfTest(args[1]);
   string status=null;try{
    if(args.Length!=2)throw new ArgumentException("Expected installed project root and release package");
    if(new WindowsPrincipal(WindowsIdentity.GetCurrent()).IsInRole(WindowsBuiltInRole.Administrator))throw new InvalidOperationException("Start Cries as an ordinary user; installation alone is elevated");
    string root=Path.GetFullPath(args[0]),package=Path.GetFullPath(args[1]);
    if(!string.Equals(root,@"D:\Cries.prj",StringComparison.OrdinalIgnoreCase)||!package.StartsWith(root+@"\build\",StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Unexpected installed project/package");
    var manifest=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(Path.Combine(package,"manifest.json")));
    if(!Equals(manifest["purpose"],"persistent-viewmodel-runtime")||!Equals(manifest["controllerSha256"],Hash(Process.GetCurrentProcess().MainModule.FileName)))throw new InvalidDataException("Controller identity mismatch");
    Pin(@"C:\Program Files\BlueStacks_bgp64\HD-Player.exe",PlayerRuntimeTrust.PlayerSha256);
    Pin(@"C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll","F3858993196244A24F55845AEC1E4677F7488A41D68F3780725BC9C48D12EC97");
    Pin(@"C:\Program Files\BlueStacks_bgp64\opengl32.dll",(string)manifest["dllSha256"]);
    bool csRig=Enabled(manifest,"csKnifeRigPreview"),knifeEnabled=Enabled(manifest,"knifeModelPreview")||csRig;
    if(csRig){if(Enabled(manifest,"knifeModelPreview"))throw new InvalidDataException("Mixed knife renderers");Pin(Path.Combine(package,"cs-knife-actions.bin"),(string)manifest["csKnifeActionPackSha256"]);}
    string client=Path.Combine(root,@"runtime\BlueStacks_bgp64\Client");Pin(Path.Combine(client,"Cries.Desktop.dll"),(string)manifest["desktopSha256"]);
    bool created;using(var mutex=new Mutex(true,@"Local\CriesViewmodelRuntime-Android_1",out created)){
     if(!created)return 0;
     try{
      // Do not attach after GL initialization, inherit an unknown session or
      // create a second Android instance. The normal launcher starts us first.
      if(Exists("Bluestacks")||Exists("HD-Player"))throw new InvalidOperationException("Close the existing emulator normally before first persistent launch");
      string inspect=Path.Combine(root,@"inspect\viewmodel-runtime");Directory.CreateDirectory(inspect);status=Path.Combine(inspect,"latest-status.json");
      var committed=new CommittedProfileSink();using(var channel=new Channel(true))using(var live=new LiveViewmodelServer(channel.Name))using(var audit=new ProgramAudit(channel.Name,manifest.ContainsKey("drawCensus")&&Equals(manifest["drawCensus"],true)))using(var skins=new LocalSkinChannel(channel.Name,manifest.ContainsKey("localSkinPacks")&&Equals(manifest["localSkinPacks"],true)))using(var mesh=new MeshCaptureChannel(channel.Name,manifest.ContainsKey("weaponMeshCapture")&&Equals(manifest["weaponMeshCapture"],true)))using(var foreground=new ForegroundBatchChannel(channel.Name,manifest.ContainsKey("foregroundBatchTrace")&&Equals(manifest["foregroundBatchTrace"],true),manifest.ContainsKey("foregroundPoseSamples")&&Equals(manifest["foregroundPoseSamples"],true)))using(var knife=new KnifePreviewChannel(channel.Name,knifeEnabled,csRig))using(var signature=new KnifeSignatureChannel(channel.Name,knifeEnabled))using(var catalog=new LiveCatalog(channel.Name,root))using(var bridge=new ProfileBridge(root,"Android_1","com.axlebolt.standoff2",committed)){
       if(!bridge.Refresh())throw new IOException("Initial profile read failed");channel.Publish(committed.Value);channel.Armed=true;channel.Write();
       string locator=Path.Combine(inspect,"active-session.json");Save(locator,new{schema=3,channel=channel.Name,controllerPid=Process.GetCurrentProcess().Id,controllerSha256=(string)manifest["controllerSha256"],package=package});
       var localSkin=new LocalSkinSelection(root,"Android_1");
       try{
        string subsystemReason="stock-player";bool disableHostPolling=PlayerRuntimeTrust.Tuned&&PlayerSubsystemPolicy.Read(root,out subsystemReason);
        string performanceInspect=Path.Combine(root,@"inspect\performance");Directory.CreateDirectory(performanceInspect);Save(Path.Combine(performanceInspect,"host-subsystems-last.json"),new{schema=1,requested=disableHostPolling,reason=subsystemReason,playerSha256=PlayerRuntimeTrust.PlayerSha256,controllerPid=Process.GetCurrentProcess().Id});
        var start=new ProcessStartInfo(Path.Combine(client,"Bluestacks.exe"),"-vmname Android_1"){UseShellExecute=false,WorkingDirectory=client};start.EnvironmentVariables["CRIES_VIEWMODEL_CHANNEL"]=channel.Name;start.EnvironmentVariables.Remove("CRIES_HOST_ACCELEROMETER_POLLING");if(disableHostPolling)start.EnvironmentVariables["CRIES_HOST_ACCELEROMETER_POLLING"]="1";
        using(var launched=Process.Start(start)){live.BindClient(launched);knife.BindClient(launched.Id);}ulong began=Channel.GetTickCount64(),lastSave=0,closedSince=0,traceUntil=0,textureUntil=0,trimUntil=0,censusUntil=0;long knifeLongRequest=DateTime.UtcNow.Ticks,knifeStopRequest=DateTime.UtcNow.Ticks,knifeIntentRequest=DateTime.UtcNow.Ticks,knifeRequest=DateTime.UtcNow.Ticks,meshRequest=DateTime.UtcNow.Ticks,localMaterialRequest=DateTime.UtcNow.Ticks,weaponMaterialRequest=DateTime.UtcNow.Ticks,censusRequest=DateTime.UtcNow.Ticks,traceRequest=DateTime.UtcNow.Ticks,foregroundRequest=DateTime.UtcNow.Ticks,textureRequest=DateTime.UtcNow.Ticks,trimRequest=DateTime.UtcNow.Ticks;bool connected=false,renderUnavailable=false,trimPreviewAllowed=manifest.ContainsKey("decorativeTrimPreview")&&Equals(manifest["decorativeTrimPreview"],true);uint seenNative=0;ulong signatureUntil=0;long signatureRequest=DateTime.UtcNow.Ticks;
        while(true){
         if(!bridge.Refresh())throw new IOException("Profile publisher stopped");
         var desired=live.Select(committed.Value);if(!desired.Equals(channel.Settings))channel.Publish(desired);
         catalog.Refresh();
         // Missing/corrupt preferences publish disabled settings. Keep the
         // service available so the existing settings page can repair them.
         channel.Armed=(bridge.Status=="Valid"||live.Active)&&!renderUnavailable;channel.Write();var state=channel.Read();ulong now=Channel.GetTickCount64();
         string knifePath=Path.Combine(inspect,csRig?"preview-cs-knife-rig.request":"preview-knife-model.request");if(knifeEnabled&&File.Exists(knifePath)){long modified=File.GetLastWriteTimeUtc(knifePath).Ticks;if(modified>knifeRequest){knifeRequest=modified;if(channel.Armed&&state!=null&&(state.Flags&7)==7&&!renderUnavailable&&textureUntil==0&&trimUntil==0&&censusUntil==0&&!mesh.Active&&!foreground.Active&&!knife.Active)knife.Arm(now);}}
         string intentPath=Path.Combine(inspect,"preview-cs-knife-intent.request");if(csRig&&File.Exists(intentPath)){long modified=File.GetLastWriteTimeUtc(intentPath).Ticks;if(modified>knifeIntentRequest){knifeIntentRequest=modified;if(channel.Armed&&state!=null&&(state.Flags&7)==7&&!renderUnavailable&&textureUntil==0&&trimUntil==0&&censusUntil==0&&!mesh.Active&&!foreground.Active&&!knife.Active)knife.Arm(now,true);}}
         string longKnifePath=Path.Combine(inspect,"preview-cs-knife-intent-long.request");if(csRig&&File.Exists(longKnifePath)){long modified=File.GetLastWriteTimeUtc(longKnifePath).Ticks;if(modified>knifeLongRequest){knifeLongRequest=modified;if(channel.Armed&&state!=null&&(state.Flags&7)==7&&!renderUnavailable&&textureUntil==0&&trimUntil==0&&censusUntil==0&&!mesh.Active&&!foreground.Active&&!knife.Active)knife.Arm(now,true,true);}}
         string stopKnifePath=Path.Combine(inspect,"stop-cs-knife-preview.request");if(knifeEnabled&&File.Exists(stopKnifePath)){long modified=File.GetLastWriteTimeUtc(stopKnifePath).Ticks;if(modified>knifeStopRequest){knifeStopRequest=modified;knife.Revoke();}}
         string signaturePath=Path.Combine(inspect,"learn-cs-rig-signature.request");if(csRig&&File.Exists(signaturePath)){long modified=File.GetLastWriteTimeUtc(signaturePath).Ticks;if(modified>signatureRequest){signatureRequest=modified;signatureUntil=now+20000UL;}}if(signatureUntil>now)signature.Drain(inspect,true);
         localSkin.Refresh();
         if(!knife.Active)localSkin.OwnsLease=false;
         else if(localSkin.OwnsLease&&localSkin.WantsCsKnife&&channel.Armed&&state!=null&&(state.Flags&7)==7&&!renderUnavailable)knife.Extend(now);
         else if(localSkin.OwnsLease&&!localSkin.WantsCsKnife)knife.Revoke();
         if(csRig&&localSkin.WantsCsKnife&&!knife.Active&&channel.Armed&&state!=null&&(state.Flags&7)==7&&!renderUnavailable&&textureUntil==0&&trimUntil==0&&censusUntil==0&&!mesh.Active&&!foreground.Active){try{knife.Arm(now,true,true);localSkin.OwnsLease=true;}catch(InvalidOperationException){}}
         try{knife.Poll(inspect,now,state==null?0:state.Pid);}catch(IOException){knife.Revoke();}catch(UnauthorizedAccessException){knife.Revoke();}
         string meshPath=Path.Combine(inspect,"capture-weapon-mesh.request");if(manifest.ContainsKey("weaponMeshCapture")&&Equals(manifest["weaponMeshCapture"],true)&&File.Exists(meshPath)){long modified=File.GetLastWriteTimeUtc(meshPath).Ticks;if(modified>meshRequest){meshRequest=modified;if(textureUntil==0&&trimUntil==0&&censusUntil==0&&!foreground.Active&&!knife.Active)mesh.Arm(now);}}
         try{mesh.Poll(inspect,now);}catch(IOException){mesh.Revoke();}catch(UnauthorizedAccessException){mesh.Revoke();}
         string foregroundPath=Path.Combine(inspect,"capture-foreground-batches.request");if(manifest.ContainsKey("foregroundBatchTrace")&&Equals(manifest["foregroundBatchTrace"],true)&&File.Exists(foregroundPath)){long modified=File.GetLastWriteTimeUtc(foregroundPath).Ticks;if(modified>foregroundRequest){foregroundRequest=modified;if(textureUntil==0&&trimUntil==0&&censusUntil==0&&!mesh.Active&&!knife.Active){try{foreground.Arm(now);}catch(InvalidDataException){foreground.Revoke();}catch(InvalidOperationException){foreground.Revoke();}}}}
         try{foreground.Poll(inspect,now,state==null?0:state.Pid);}catch(IOException){foreground.Revoke();}catch(UnauthorizedAccessException){foreground.Revoke();}
         string request=Path.Combine(inspect,"capture-actions.request"),actions=Path.Combine(inspect,"actions-"+Process.GetCurrentProcess().Id);if(File.Exists(request)){long modified=File.GetLastWriteTimeUtc(request).Ticks;if(modified>traceRequest){traceRequest=modified;channel.BeginActionTrace();traceUntil=now+12500;Directory.CreateDirectory(actions);}}if(now<=traceUntil)channel.DrainActions(actions);
         string textureRequestPath=Path.Combine(inspect,"capture-render-textures.request");if(File.Exists(textureRequestPath)){long modified=File.GetLastWriteTimeUtc(textureRequestPath).Ticks;if(modified>textureRequest){textureRequest=modified;if(censusUntil==0&&!foreground.Active&&!knife.Active){textureUntil=now+12500;audit.BeginTextureCapture(textureUntil);}}}if(textureUntil!=0&&now>textureUntil){audit.BeginTextureCapture(0);textureUntil=0;}
         string trimRequestPath=Path.Combine(inspect,"preview-render-trim.request");if(trimPreviewAllowed&&File.Exists(trimRequestPath)){long modified=File.GetLastWriteTimeUtc(trimRequestPath).Ticks;if(modified>trimRequest){trimRequest=modified;if(censusUntil==0&&!foreground.Active&&!knife.Active){trimUntil=now+12500;audit.BeginTrimPreview(trimUntil);}}}if(trimUntil!=0&&now>trimUntil){audit.BeginTrimPreview(0);skins.Revoke();trimUntil=0;}
         string censusPath=Path.Combine(inspect,"capture-draw-census.request");if(manifest.ContainsKey("drawCensus")&&Equals(manifest["drawCensus"],true)&&File.Exists(censusPath)){long modified=File.GetLastWriteTimeUtc(censusPath).Ticks;if(modified>censusRequest){censusRequest=modified;if(textureUntil==0&&trimUntil==0&&!foreground.Active&&!knife.Active){censusUntil=now+12500;audit.BeginDrawCensus(censusUntil);}}}if(censusUntil!=0&&now>censusUntil){audit.BeginDrawCensus(0);censusUntil=0;}
         // Explicit content qualification only, not a frame-time benchmark:
         // the paired weapon-only candidate can collect bindings and bounded
         // previews together. No trim or replacement is enabled by this lease.
         string weaponPath=Path.Combine(inspect,"capture-weapon-materials.request");if(manifest.ContainsKey("weaponMaterialSamples")&&Equals(manifest["weaponMaterialSamples"],true)&&!trimPreviewAllowed&&File.Exists(weaponPath)){long modified=File.GetLastWriteTimeUtc(weaponPath).Ticks;if(modified>weaponMaterialRequest){weaponMaterialRequest=modified;if(textureUntil==0&&trimUntil==0&&censusUntil==0&&!foreground.Active&&!knife.Active){textureUntil=censusUntil=now+12500;audit.BeginDrawCensus(censusUntil);audit.BeginTextureCapture(textureUntil);}}}
         string localMaterialPath=Path.Combine(inspect,"preview-local-material.request");if(manifest.ContainsKey("localMaterialPreview")&&Equals(manifest["localMaterialPreview"],true)&&!trimPreviewAllowed&&File.Exists(localMaterialPath)){long modified=File.GetLastWriteTimeUtc(localMaterialPath).Ticks;if(modified>localMaterialRequest){localMaterialRequest=modified;if(textureUntil==0&&trimUntil==0&&censusUntil==0&&!foreground.Active&&!knife.Active){ulong prepared;if(PrepareSkinPreview(root,inspect,manifest,skins,out prepared)){textureUntil=trimUntil=prepared;audit.BeginTrimPreview(trimUntil);audit.BeginTextureCapture(textureUntil);}}}}
         try{audit.Drain(Path.Combine(inspect,"program-audit-"+Process.GetCurrentProcess().Id));}catch(IOException){/* diagnostics never revoke a valid render lease */}catch(UnauthorizedAccessException){}
         if(state!=null){
          connected=true;
          if(state.Pid!=seenNative){seenNative=state.Pid;renderUnavailable=false;}
          if(now-lastSave>=1000){Save(status,new{schema=3,status=(state.Flags&8)!=0?"unavailable-original-rendering":"running",profileStatus=bridge.Status,native=state});lastSave=now;}
          if((state.Flags&16)!=0){
           channel.Armed=false;channel.Stop=true;channel.Write();Save(status,new{schema=3,status="faulted",profileStatus=bridge.Status,native=state});
           // A partial upload/restore fault is not a safe renderer fallback.
           // Ask the original agent for normal shutdown, never force-kill.
           var stop=new ProcessStartInfo("powershell.exe","-NoProfile -ExecutionPolicy Bypass -File \""+Path.Combine(root,@"scripts\Stop-CriesDevelopmentInstance.ps1")+"\""){UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden};using(var p=Process.Start(stop))p.WaitForExit(15000);
           return 3;
          }
          if((state.Flags&8)!=0||((state.Flags&1)==0&&state.Reason>=0x10000)){
           // Loss of classification/history BEFORE writes is a safe original-
           // rendering fallback. Keep the game running and disable only this
           // feature until a new native instance establishes fresh history.
           renderUnavailable=true;channel.Armed=false;channel.Write();
           if(now-lastSave>=1000){Save(status,new{schema=3,status="unavailable-original-rendering",profileStatus=bridge.Status,native=state});lastSave=now;}
          }
         }
         if(connected){bool any=Exists("Bluestacks")||Exists("HD-Player");if(any)closedSince=0;else if(closedSince==0)closedSince=now;else if(now-closedSince>3000)break;}
         if(!connected&&now-began>90000)throw new TimeoutException("Native runtime did not connect in 90 seconds");
         // A minimized/occluded game can stop presenting for arbitrarily long.
         // Do not end the service solely because the renderer heartbeat is old.
         live.Wait();
        }
        Save(status,new{schema=3,status="stopped",profileStatus=bridge.Status});return 0;
       }finally{if(File.Exists(locator)){var active=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(locator));if(Convert.ToInt32(active["controllerPid"])==Process.GetCurrentProcess().Id)File.Delete(locator);}}
      }
     }finally{mutex.ReleaseMutex();}
    }
   }catch(Exception e){try{if(status!=null)Save(status,new{schema=3,status="error",message=e.Message});else File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"runtime-error.log"),DateTime.UtcNow.ToString("o")+" "+e+Environment.NewLine);}catch{}return 1;}
  }
  static int SelfTest(string output){try{
   using(var c=new Channel(true)){
    if(c.Deadline!=0||c.view.ReadUInt32(4)!=3||!c.Name.StartsWith(@"Local\CriesViewmodel-"))throw new Exception("Release channel identity");
    c.Publish(new NativeSettings{enabled=1,offset_x=-1,offset_y=1,target_vertical_degrees=120,offset_z=-.3f});c.Armed=true;c.Write();
    if(c.view.ReadSingle(52)!=-1||c.view.ReadSingle(56)!=1||c.view.ReadSingle(60)!=120||c.view.ReadSingle(12)!=-.3f||c.view.ReadUInt32(28)!=1||c.view.ReadUInt64(32)<=Channel.GetTickCount64()||(c.view.ReadInt32(24)&1)!=0)throw new Exception("Complete settings/renewable lease");
    c.Armed=false;c.Write();if(c.view.ReadUInt32(28)!=0)throw new Exception("Immediate disable");c.Stop=true;c.Write();if(c.view.ReadUInt32(28)!=2)throw new Exception("Stop gate");
   }
   using(var old=new Channel()){if(old.Deadline<=Channel.GetTickCount64()||old.view.ReadUInt32(4)!=2||!old.Name.StartsWith(@"Local\CriesFovTraining-"))throw new Exception("Legacy preview isolation");}
   Save(output,new{passed=5,scope="Owned release control channel lifecycle, no game acceptance"});return 0;
  }catch(Exception e){Save(output,new{error=e.ToString()});return 1;}}
 }
}
