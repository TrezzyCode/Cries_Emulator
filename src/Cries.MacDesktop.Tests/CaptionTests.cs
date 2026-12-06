using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Documents;
using Cries.Desktop;

class CaptionTests {
 static int checks;
 static void Check(bool result,string title){if(!result)throw new Exception(title);checks++;Console.WriteLine("PASS "+title);}
 [STAThread]static int Main(){try{new Application();var caption=new Grid();var brand=new StackPanel();caption.Children.Add(brand);var logo=new Image();brand.Children.Add(logo);var title=new TextBlock();caption.Children.Add(title);var run=new Run("Cries");title.Inlines.Add(run);var label=new TextBlock{Text="我的游戏"};var tab=new Button{Content=label};caption.Children.Add(tab);tab.ApplyTemplate();
  Check(Shell.IsCaptionSurface(caption,caption),"empty caption supports drag");Check(Shell.IsCaptionSurface(brand,caption),"brand container supports drag");Check(Shell.IsCaptionSurface(logo,caption),"logo supports drag");Check(Shell.IsCaptionSurface(title,caption),"title text supports drag");Check(Shell.IsCaptionSurface(run,caption),"inline text supports drag");Check(!Shell.IsCaptionSurface(tab,caption),"tab button keeps click handling");Check(!Shell.IsCaptionSurface(label,caption),"text inside a button never starts drag");var input=new TextBox();caption.Children.Add(input);Check(!Shell.IsCaptionSurface(input,caption),"text input keeps selection");var combo=new ComboBox();caption.Children.Add(combo);Check(!Shell.IsCaptionSurface(combo,caption),"dropdown keeps interaction");Check(!Shell.IsCaptionSurface(new Grid(),caption),"outside elements cannot drag this window");Console.WriteLine(checks+" caption checks passed.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
