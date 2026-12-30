#include "RebirthPad.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace RebirthPad;
    assert(Sony(0x05c4054c)&&Sony(0x09cc054c)&&Sony(0x0ce6054c)&&Sony(0x0df2054c));
    assert(!Sony(0x028e045e)&&!Sony(0x0001054c));
    unsigned char b[128]={};
    auto read=[&](){return Decode(32768,32768,32768,32768,65535,b);};
    Edges e;
    auto frame=[&](double t){auto f=read();e.Update(f,t);return f.Pressed;};
    assert(frame(0)==0);
    b[9]=128;assert(frame(.1)==Options);assert(frame(2)==0);
    b[9]=0;assert(!frame(2.1));b[9]=128;assert(frame(2.2)==Options);
    b[9]=0;b[8]=128;assert(frame(2.4)==Share);assert(!frame(4));
    b[8]=0;
    const unsigned keys[]={Square,Cross,Circle,Triangle,L1,R1,L2,R2,Share,Options,L3};
    for(int i=0;i<11;i++){b[i]=128;assert(read().Held==keys[i]);b[i]=0;}
    auto f=Decode(65535,32768,0,65535,65535,b);
    assert(f.X>.99f && f.Y==0 && f.RX<-.99f && f.RY<-.99f && f.Held==East);
    e.Update(f,5);assert(f.Pressed==East);e.Update(f,5.1);assert(!f.Pressed);e.Update(f,5.5);assert(f.Pressed==East);
    assert(Decode(32768,32768,32768,32768,27000,b).Held==West);
    Frame absent;e.Update(absent,6);b[1]=128;assert(frame(6.1)==0);
    puts("PASS Sony IDs, buttons, sticks, D-pad, pause, Share, repeat, reconnect");
}
