// Convert both unscaled PNGs to native tiled RGBA4, preserving transparent pixels.
using System;
using System.Drawing;
using System.IO;

class ItemSheets {
    static int Spread(int n) { return (n&1)|((n&2)<<1)|((n&4)<<2); }
    static void Main(string[] args) {
        using(var writer=new BinaryWriter(File.Create(args[0]))) {
            for(int s=0;s<2;s++)using(var image=new Bitmap(args[s+1])) {
                int h=s==0?512:128;
                if(image.Width!=512||image.Height!=h)throw new InvalidDataException(args[s+1]);
                var pixels=new ushort[512*h];
                for(int y=0;y<h;y++)for(int x=0;x<512;x++) {
                    Color c=image.GetPixel(x,y);
                    int p=((y/8)*64+x/8)*64+Spread(x)+2*Spread(y);
                    pixels[p]=(ushort)(((c.R>>4)<<12)|((c.G>>4)<<8)|((c.B>>4)<<4)|(c.A>>4));
                }
                foreach(var pixel in pixels)writer.Write(pixel);
            }
        }
    }
}
