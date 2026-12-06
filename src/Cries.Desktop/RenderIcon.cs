using System;
using System.IO;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
class RenderIcon {
 [STAThread] static int Main(string[] args){var visual=new DrawingVisual();using(var dc=visual.RenderOpen()){
  dc.DrawRoundedRectangle((Brush)new BrushConverter().ConvertFromString("#0C0D10"),null,new Rect(0,0,256,256),52,52);
  dc.PushTransform(new MatrixTransform(.96,0,0,.96,-22.72,-20.96));dc.DrawGeometry((Brush)new BrushConverter().ConvertFromString("#F3F0E9"),null,Geometry.Parse("M240 60 258 78 234 102H154C118 102 98 125 98 151S118 200 154 200H247L213 242H154C93 242 56 204 56 151S93 60 154 60Z"));dc.Pop();}
  var bitmap=new RenderTargetBitmap(256,256,96,96,PixelFormats.Pbgra32);bitmap.Render(visual);var encoder=new PngBitmapEncoder();encoder.Frames.Add(BitmapFrame.Create(bitmap));using(var f=File.Create(args[0]))encoder.Save(f);
  if(args.Length>1){byte[] png=File.ReadAllBytes(args[0]);using(var output=File.Create(args[1]))using(var writer=new BinaryWriter(output)){writer.Write((ushort)0);writer.Write((ushort)1);writer.Write((ushort)1);writer.Write((byte)0);writer.Write((byte)0);writer.Write((byte)0);writer.Write((byte)0);writer.Write((ushort)1);writer.Write((ushort)32);writer.Write((uint)png.Length);writer.Write((uint)22);writer.Write(png);}}
  return 0;}
}
