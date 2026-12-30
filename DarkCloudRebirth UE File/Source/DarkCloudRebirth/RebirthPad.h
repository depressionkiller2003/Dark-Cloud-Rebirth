#pragma once
namespace RebirthPad
{
enum Key : unsigned { Cross=1, Circle=2, Square=4, Triangle=8, Options=16, L1=32, R1=64, L2=128, R2=256, L3=512, Share=16384,
    North=1024, South=2048, West=4096, East=8192 };
struct Frame
{
    float X=0,Y=0,RX=0,RY=0;
    unsigned Held=0, Pressed=0;
    bool Connected=false;
};
inline bool Sony(unsigned Product)
{
    if ((Product & 65535u)!=0x054c) return false;
    switch(Product>>16)
    {
    case 0x05c4: case 0x09cc: case 0x0ba0: case 0x0ce6: case 0x0df2: return true;
    default: return false;
    }
}
inline float Axis(long V)
{
    const float A=float(V)/32767.5f-1.f;
    return A>.18f ? (A-.18f)/.82f : A<-.18f ? (A+.18f)/.82f : 0.f;
}
inline Frame Decode(long X,long Y,long Z,long Rz,unsigned Hat,const unsigned char* Buttons)
{
    Frame F{Axis(X),-Axis(Y),Axis(Z),-Axis(Rz),0,0,true};
    constexpr unsigned Map[]={Square,Cross,Circle,Triangle,L1,R1,L2,R2,Share,Options,L3};
    for(unsigned i=0;i<11;++i) if(Buttons[i]&128) F.Held|=Map[i];
    constexpr unsigned Directions[]={North,North|East,East,South|East,South,South|West,West,North|West};
    if(Hat<36000) F.Held|=Directions[((Hat+2250)/4500)%8];
    else if(F.X*F.X>F.Y*F.Y) { if(F.X>.52f) F.Held|=East; else if(F.X<-.52f) F.Held|=West; }
    else if(F.Y>.52f) F.Held|=North; else if(F.Y<-.52f) F.Held|=South;
    return F;
}
struct Edges
{
    unsigned Last=0;
    bool Ready=false;
    double Next=0;
    void Update(Frame& F,double Now)
    {
        const unsigned Nav=North|South|East|West;
        F.Pressed=Ready ? F.Held&~Last : 0;
        if(!Ready || ((F.Held^Last)&Nav)) Next=Now+.39;
        else if(Now>=Next) { F.Pressed|=F.Held&Nav; Next=Now+.115; }
        Ready=F.Connected;
        Last=F.Held;
    }
};
Frame Poll();
bool Native();
}
