using System;
using System.Collections.Generic;
using System.Web.Script.Serialization;
namespace System.Windows.Forms {
    public class Control {public int Width {get;set;}}
    public class MouseEventArgs {public int X {get;set;} public int Y {get;set;}}
}
namespace BlueStacks.Common {
    public class FeatureManager {
        public static readonly FeatureManager Singleton=new FeatureManager();
        public static FeatureManager Instance {get{return Singleton;}}
        public bool IsCustomUIForDMM {get;set;}
    }
    public static class MultiInstanceStrings {public static string VmName {get{return "Fixture";}}}
    public static class Logger {public static int Errors;public static void Fatal(string message){Errors++;}}
    public static class HTTPUtils {
        public static readonly List<string> Calls=new List<string>();
        public static bool Fail;
        public static void SendRequestToClientAsync(string route,Dictionary<string,string> data,string vm,int timeout,Dictionary<string,string> headers,bool print,int retries,int sleep,string oem){
            if(Fail)throw new InvalidOperationException("Fixture failure");
            Calls.Add(route+"="+data["visible"]);
        }
    }
}
namespace BlueStacks.Player {
    public class VMWindow:System.Windows.Forms.Control {
        public bool mIsSideBarVisible,mIsTopBarVisible;
        public int mCriesSidebarShowTick,mCriesTopbarShowTick;
        public bool mCriesSidebarShowInitialized,mCriesTopbarShowInitialized;
        public static bool CriesAllowRepeatedShow(int now,ref int tick,ref bool initialized,bool visible){throw new Exception("Not built");}
        public void OriginalMove(object sender,System.Windows.Forms.MouseEventArgs args){throw new Exception("Not built");}
        public void PatchedMove(object sender,System.Windows.Forms.MouseEventArgs args){throw new Exception("Not built");}
    }
}
namespace Cries.Performance {
    public static class FakeClock {public static int Value;public static int Now {get{return Value;}}}
    internal static class PipelineTests {
        static int checks;
        static void Check(bool value,string name){if(!value)throw new Exception(name);checks++;}
        static string[] Run(bool patched,int hz,bool dmm,bool transitions,bool fail) {
            var vm=new BlueStacks.Player.VMWindow {Width=1000};
            BlueStacks.Common.FeatureManager.Singleton.IsCustomUIForDMM=dmm;
            BlueStacks.Common.HTTPUtils.Calls.Clear();BlueStacks.Common.HTTPUtils.Fail=fail;BlueStacks.Common.Logger.Errors=0;
            for(int n=0;n<hz;n++) {
                FakeClock.Value=n*(1000/hz);
                var e=new System.Windows.Forms.MouseEventArgs {X=990,Y=10};
                if(transitions){e.X=n%2==0?990:500;e.Y=n%2==0?10:500;}
                if(patched)vm.PatchedMove(null,e);else vm.OriginalMove(null,e);
            }
            return BlueStacks.Common.HTTPUtils.Calls.ToArray();
        }
        static string[] TransitionsOnly(string[] calls){
            var last=new Dictionary<string,string>();var result=new List<string>();
            foreach(string call in calls){var parts=call.Split('=');string old;if(!last.TryGetValue(parts[0],out old)||old!=parts[1]){last[parts[0]]=parts[1];result.Add(call);}}
            return result.ToArray();
        }
        static int Main(){try{
            var samples=new List<object>();
            foreach(int hz in new[]{500,1000}){
                var a=Run(false,hz,false,false,false);var b=Run(true,hz,false,false,false);
                Check(a.Length==hz*2&&b.Length==250,"actual handler request reduction");
                Check(String.Join(";",TransitionsOnly(a))==String.Join(";",TransitionsOnly(b)),"same resulting visibility transitions");
                samples.Add(new {events=hz,originalRequests=a.Length,patchedRequests=b.Length});
            }
            var before=Run(false,1000,false,true,false);var after=Run(true,1000,false,true,false);
            Check(String.Join(";",before)==String.Join(";",after),"rapid enter/leave transitions forwarded without suppression");
            before=Run(false,1000,true,false,false);after=Run(true,1000,true,false,false);
            Check(String.Join(";",before)==String.Join(";",after),"DMM path unchanged");
            Run(false,500,false,false,true);int oldErrors=BlueStacks.Common.Logger.Errors;
            Run(true,500,false,false,true);Check(BlueStacks.Common.Logger.Errors==oldErrors,"original error handler retained");
            Console.WriteLine(new JavaScriptSerializer().Serialize(new {passed=checks,scope="Actual original/patched mouse-handler IL, stubbed transport and deterministic clock; not a live emulator",samples=samples}));return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
    }
}
