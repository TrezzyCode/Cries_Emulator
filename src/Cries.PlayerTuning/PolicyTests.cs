using System;
using Cries.FovTraining;
class PolicyTests {
 static int passed;static void Check(bool value){if(!value)throw new Exception("Policy check "+passed);passed++;}
 static int Main(){try{
  string reason,p="{\"schema\":1,\"instance\":\"Android_1\",\"package\":\"com.axlebolt.standoff2\",\"disableUnusedHostAccelerometerPolling\":true}";
  string k="{\"ControlSchemes\":[{\"GameControls\":[{\"Type\":\"Dpad\"},{\"Type\":\"Pan\"},{\"Type\":\"Tap\"},{\"Type\":\"Swipe\"}]}]}";
  Check(PlayerSubsystemPolicy.Evaluate(p,k,out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p.Replace("true","false"),k,out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p.Replace("Android_1","Android_2"),k,out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p.Replace("com.axlebolt.standoff2","other.game"),k,out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p,k.Replace("Dpad","Tilt"),out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p,k.Replace("Dpad","Script"),out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p,"{\"ControlSchemes\":[]}",out reason));
  Check(!PlayerSubsystemPolicy.Evaluate("{}",k,out reason));
  Check(!PlayerSubsystemPolicy.Evaluate(p,"invalid",out reason));
  Console.WriteLine("{\"passed\":"+passed+",\"scope\":\"Owned host sensor policy, unknown/tilt/script keymaps retain stock behavior\"}");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
