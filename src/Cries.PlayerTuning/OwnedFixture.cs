using System;
using System.Threading;
using System.Web.Script.Serialization;
namespace BlueStacks.Common {public static class Logger {public static int Disabled;public static void Info(string message){if(message.StartsWith("Cries:"))Interlocked.Increment(ref Disabled);}}}
namespace BlueStacks.Player {
 public sealed class SensorDevice {
  public static int Ticks;public static volatile bool Stop;
  public void AccelerometerThreadEntry(){BlueStacks.Common.Logger.Info("Starting accelerometer sensor thread");while(!Stop){Interlocked.Increment(ref Ticks);Thread.Sleep(10);}}
  public int InputSentinel(){return 71;}public int OrientationSentinel(){return 93;}
 }
 class Fixture {
  static int Main(string[] args){try{var sensor=new SensorDevice();var thread=new Thread(sensor.AccelerometerThreadEntry){IsBackground=true};thread.Start();Thread.Sleep(90);SensorDevice.Stop=true;if(!thread.Join(1500))throw new Exception("Owned worker did not stop");Console.WriteLine(new JavaScriptSerializer().Serialize(new{ticks=SensorDevice.Ticks,disabled=BlueStacks.Common.Logger.Disabled,input=sensor.InputSentinel(),orientation=sensor.OrientationSentinel(),argv=Environment.GetCommandLineArgs().Length}));return 0;}catch(Exception e){Console.Error.WriteLine(e);return 1;}}
 }
}
