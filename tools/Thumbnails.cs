// Offline conversion. Each record is a 96x96 RGBA4 texture in PICA tile order.
// A run header encodes 1..128 pixels. Its high bit selects repeat vs literal.
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Runtime.InteropServices;

class Thumbnails {
    const int Side=96;
    static int Spread(int x) { return (x&1) | ((x&2)<<1) | ((x&4)<<2); }
    static ushort[] ConvertImage(string path) {
        using(var src=Image.FromFile(path))
        using(var dst=new Bitmap(Side,Side,PixelFormat.Format32bppArgb)) {
            using(var g=Graphics.FromImage(dst)) {
                g.InterpolationMode=InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                float scale=(float)Side/Math.Max(src.Width,src.Height);
                float w=scale*src.Width,h=scale*src.Height;
                g.DrawImage(src,(Side-w)/2,(Side-h)/2,w,h);
            }
            var pixels=new int[Side*Side];
            var b=dst.LockBits(new Rectangle(0,0,Side,Side),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);
            Marshal.Copy(b.Scan0,pixels,0,pixels.Length);
            dst.UnlockBits(b);
            var tiled=new ushort[pixels.Length];
            for(int y=0;y<Side;y++)for(int x=0;x<Side;x++) {
                int c=pixels[y*Side+x], a=(c>>28)&15;
                int off=((y/8)*(Side/8)+x/8)*64+Spread(x)+2*Spread(y);
                tiled[off]=(ushort)(a==0?0:((c>>8)&0xf000)|((c>>4)&0xf00)|(c&0xf0)|a);
            }
            return tiled;
        }
    }
    static void WritePixels(BinaryWriter w,ushort[] p) {
        for(int i=0;i<p.Length;) {
            int start=i++;
            while(i<p.Length && i-start<128 && p[i]==p[start])i++;
            if(i-start>=2) {
                w.Write((byte)(127+i-start));w.Write(p[start]);
            } else {
                while(i<p.Length && i-start<128 && (i+1==p.Length || p[i]!=p[i+1]))i++;
                w.Write((byte)(i-start-1));
                for(int j=start;j<i;j++)w.Write(p[j]);
            }
        }
    }
    static void Main(string[] args) {
        var lines=File.ReadAllLines(args[0]);
        using(var w=new BinaryWriter(File.Create(args[1]))) {
            w.Write(0x31504853);w.Write(lines.Length);
            long pos=8+16*lines.Length;
            var seen=new Dictionary<string,Tuple<int,int>>();
            foreach(string line in lines) {
                var f=line.Split('\t');
                Tuple<int,int> chunk;
                if(!seen.TryGetValue(f[2],out chunk)) {
                    long index=w.BaseStream.Position;
                    w.BaseStream.Position=pos;
                    WritePixels(w,ConvertImage(f[2]));
                    chunk=Tuple.Create((int)pos,(int)(w.BaseStream.Position-pos));
                    seen.Add(f[2],chunk);
                    pos=w.BaseStream.Position;
                    w.BaseStream.Position=index;
                }
                w.Write(uint.Parse(f[0]));w.Write(uint.Parse(f[1]));
                w.Write(chunk.Item1);w.Write(chunk.Item2);
            }
            Console.WriteLine("{0} entries, {1} unique textures, {2} bytes",lines.Length,seen.Count,pos);
        }
    }
}
