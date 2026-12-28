/* Shared byte operations. Adapted from Tiniifan's Level5.cs (MIT).
 * Keep arithmetic unsigned. Never cast possibly unaligned game data. */
#ifndef HOST_TEST
#include <stdint.h>
typedef uint8_t byte;
typedef uint32_t word;
static byte data[149208], table[256];
static word primes[256];
#endif

static word read32(int p) {
    return (word)data[p] | ((word)data[p+1]<<8) | ((word)data[p+2]<<16) | ((word)data[p+3]<<24);
}
static word checksum() {
    word crc=0xffffffffu;
    for(int i=0;i<149200;i++){
        crc ^= data[i];
        for(int j=0;j<8;j++) crc=(crc>>1)^((crc&1u)!=0 ? 0xedb88320u : 0u);
    }
    return ~crc;
}
static void transform() {
    int n=0;
    for(word i=3;i<=1621 && n<256;i+=2){
        int prime=1;
        for(word j=3;j*j<=i;j+=2) if(i%j==0){prime=0;break;}
        if(prime!=0) primes[n++]=i;
    }
    for(int i=0;i<256;i++) table[i]=(byte)i;
    word a=read32(149204);
    a=1u+(a^(a>>30))*0x6c078965u;
    word b=2u+(a^(a>>30))*0x6c078965u;
    word c=3u+(b^(b>>30))*0x6c078965u;
    word d=0x03df95b3u;
    for(int i=0;i<4096;i++){
        word x=a^(a<<11);
        a=b; b=c; c=d; d=x^(x>>8)^d^(d>>19);
        int l=table[d&255u], r=table[(d>>8)&255u];
        byte tmp=table[l]; table[l]=table[r]; table[r]=tmp;
    }
    for(int i=0;i<149200;i++){
        word k=primes[table[(i>>8)&255]];
        data[i]^=table[(k*(word)(i+1))&255u];
    }
}
static int decode() {
    if(read32(149200)!=checksum()) return 0;
    transform();
    if(read32(0)!=0xfffeu || read32(4)!=0x0246c4f1u) return 0;
    int count=0;
    for(int i=0;i<336;i++){
        word key=read32(0x1c438+i*4);
        if(key==0) continue;
        if(count!=i) return 0;
        for(int j=0;j<i;j++) if(read32(0x1c438+j*4)==key) return 0;
        count++;
    }
    for(int i=0;i<count;i++){
        int pos=0x5acc+i*260;
        word key=read32(pos);
        int found=0;
        for(int j=0;j<count;j++) if(read32(0x1c438+j*4)==key) found++;
        for(int j=0;j<i;j++) if(read32(0x5acc+j*260)==key) return 0;
        if(found!=1 || read32(pos+4)==0 || data[pos+18]<1 || data[pos+18]>99) return 0;
    }
    return count;
}
static int record(int slot) {
    word id=read32(0x1c438+slot*4);
    for(int i=0;i<336;i++) if(read32(0x5acc+i*260)==id) return 0x5acc+i*260;
    return -1;
}
static void toggle(int pos) { data[pos+34]^=0x40; }
static void setlevel(int pos,int level) {
    if(level>=1 && level<=99) data[pos+18]=(byte)level;
}
static void encode() {
    transform();
    word crc=checksum();
    for(int j=0;j<4;j++) data[149200+j]=(byte)(crc>>(8*j));
}
