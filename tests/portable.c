#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/neppuu/save.h"
int main(void){
    data[0]=0xfe; data[1]=0xff; data[4]=0xf1; data[5]=0xc4; data[6]=0x46; data[7]=2;
    data[0x1c438]=1;
    int p=0x5acc;
    data[p]=1;data[p+4]=5;data[p+18]=82;data[p+34]=0x59;
    encode();
    assert(decode()==1 && record(0)==p);
    toggle(p);setlevel(p,67);setlevel(p,100);
    encode();
    assert(decode()==1 && data[p+34]==0x19 && data[p+18]==67);
    encode();data[42]^=1;
    assert(!decode());
    puts("OK");
}
