using System;
using System.Web.Script.Serialization;

namespace Cries.Performance {
    internal static class GateTests {
        static int checks;
        // Replaced with the actual helper IL extracted from the patched engine before execution.
        public static bool Allow(int now,ref int tick,ref bool initialized,bool visible) {throw new InvalidOperationException("Unbuilt fixture");}
        static void Check(bool condition,string label){if(!condition)throw new Exception(label);checks++;}
        static int Main() {
            try {
                int tick=0;bool initialized=false;
                Check(Allow(0,ref tick,ref initialized,false),"initial event");
                Check(!Allow(0,ref tick,ref initialized,true),"same timestamp duplicate");
                Check(!Allow(7,ref tick,ref initialized,true),"inside interval");
                Check(Allow(8,ref tick,ref initialized,true),"interval boundary refresh");
                Check(Allow(9,ref tick,ref initialized,false),"reenter after hide is immediate");
                initialized=false;Check(Allow(10,ref tick,ref initialized,true),"fullscreen transition reset");
                initialized=false;int start=Int32.MaxValue-3;
                Check(Allow(start,ref tick,ref initialized,true),"wrap initial");
                Check(!Allow(unchecked(start+7),ref tick,ref initialized,true),"wrap duplicate");
                Check(Allow(unchecked(start+8),ref tick,ref initialized,true),"wrap boundary");
                var results=new object[2];
                for(int sample=0;sample<2;sample++) {
                    int hz=sample==0?500:1000;int step=1000/hz;int sent=0;tick=0;initialized=false;
                    for(int n=0;n<hz;n++)if(Allow(n*step,ref tick,ref initialized,n!=0))sent++;
                    Check(sent==125,"repeated show rate cap");
                    results[sample]=new {syntheticMouseEvents=hz,originalShowRequests=hz,patchedShowRequests=sent,reductionPercent=100.0*(hz-sent)/hz};
                }
                // Independent per-instance/channel histories must not suppress each other.
                int otherTick=0;bool otherInitialized=false;
                Check(Allow(tick,ref otherTick,ref otherInitialized,true),"independent history");
                // Enter/leave/enter within the interval: hide is outside this helper, as in the patched engine.
                tick=0;initialized=false;bool shown=false;int sends=0;int hides=0;
                if(Allow(0,ref tick,ref initialized,shown)){shown=true;sends++;}
                shown=false;hides++;
                if(Allow(1,ref tick,ref initialized,shown)){shown=true;sends++;}
                Check(sends==2&&hides==1&&shown,"visibility transitions preserved");
                Console.WriteLine(new JavaScriptSerializer().Serialize(new {passed=checks,scope="Actual patched helper IL in isolated fixture; synthetic event counts, not live FPS",samples=results}));
                return 0;
            }catch(Exception e){Console.Error.WriteLine(e);return 1;}
        }
    }
}
