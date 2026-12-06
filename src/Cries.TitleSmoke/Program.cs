using System;
using System.Windows;
using System.Windows.Controls;

namespace BlueStacks.Common {
    public enum InstallationTypes { Normal = 0, App = 1 }
    public sealed class FeatureManager {
        private static readonly FeatureManager instance = new FeatureManager();
        public static FeatureManager Instance { get { return instance; } }
        public bool IsCustomUIForNCSoft { get { return false; } }
    }
    public sealed class RegistryManager {
        private static readonly RegistryManager instance = new RegistryManager();
        public static RegistryManager Instance { get { return instance; } }
        public InstallationTypes InstallationType { get; set; }
    }
    public sealed class GameConfig {
        private static readonly GameConfig instance = new GameConfig();
        public static GameConfig Instance { get { return instance; } }
        public string AppName { get { return "Test Game"; } }
    }
    public static class RegistryStrings {
        public static string InstallDir { get { return @"D:\Cries.prj\qa\title-smoke"; } }
    }
    public static class Utils {
        public static string GetDisplayName(string vmName, string oem) {
            return vmName == "Android" ? "BlueStacks (64-bit)" : "BlueStacks (64-bit) " + vmName;
        }
    }
    public sealed class CustomPictureBox { public string ImageName { get; set; } }
}
namespace BlueStacks.BlueStacksUI {
    public sealed class TopBar {
        public TextBlock mTitleText = new TextBlock();
        public BlueStacks.Common.CustomPictureBox mTitleIcon = new BlueStacks.Common.CustomPictureBox();
    }
    public sealed class MainWindow : Window {
        public TopBar mTopBar = new TopBar();
        public int TaskbarCalls;
        public void SetWindowTitle(string vmName) { throw new InvalidOperationException("Fixture method has not been populated with inspected IL."); }
        public void SetTaskbarProperties() { TaskbarCalls++; }
    }
}
namespace Cries.TitleSmoke {
    internal static class Program {
        [STAThread]
        private static int Main(string[] args) {
            try {
                bool patched = args.Length == 1 && args[0] == "patched";
                Run("Android", 0, patched ? "Cries" : "BlueStacks (64-bit)", false);
                Run("Android_1", 0, patched ? "Cries" : "BlueStacks (64-bit) Android_1", false);
                Run("Android", 1, patched ? "Cries" : "BlueStacks (64-bit)", true);
                Console.WriteLine("PASS: three title-logic cases; actual copied method IL with WPF Window/TextBlock and stubbed emulator services.");
                return 0;
            } catch (Exception error) { Console.Error.WriteLine(error); return 1; }
        }
        private static void Run(string vmName, int installationType, string expectedTitle, bool gameTitle) {
            BlueStacks.Common.RegistryManager.Instance.InstallationType = (BlueStacks.Common.InstallationTypes)installationType;
            var window = new BlueStacks.BlueStacksUI.MainWindow();
            window.SetWindowTitle(vmName);
            if (window.Title != expectedTitle) throw new Exception("Window title mismatch.");
            if (window.mTopBar.mTitleText.Text != (gameTitle ? "Test Game" : expectedTitle)) throw new Exception("Top-bar title mismatch.");
            if (window.TaskbarCalls != (gameTitle ? 1 : 0)) throw new Exception("Existing taskbar behavior changed.");
            if (gameTitle && !window.mTopBar.mTitleIcon.ImageName.EndsWith("app_icon.ico",StringComparison.Ordinal)) throw new Exception("Game icon path behavior changed.");
            window.Close();
        }
    }
}
