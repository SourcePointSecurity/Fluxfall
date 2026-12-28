#pragma once
#include <cmath>

// Slot order is creature's left arm (-Y), middle,
// and opposite, except the Kraken's two arms are 0/1 with pilot at 2.
namespace Maelstrom
{
constexpr int Kraken=11,Hydra=21,Samples=6;
constexpr float Expose=1.8f;
enum class ECast { None, Undertow, Lash, Ripples, Trident, Crossfire, Chorus };
inline int CountBits(int Mask){return (Mask&1)+((Mask>>1)&1)+((Mask>>2)&1);}
inline int Bit(int Slot){return Slot>=0&&Slot<=2?1<<Slot:0;}
struct FMonster
{
    ECast Pattern=ECast::None;
    int Lit=0,Broken=0,Want=0,Order=1,Initiated=0,Interrupts=0,Severs=0,Salvos=0,Contacts=0,Denied=0,Assists=0;
    float Charge=0,Open=0,Beat=0,Struck=0,Raise=0;
    bool Rage=false,SpellUsed=false,Deep=false;
    int Schools=0,Primed=0,Spent=0;
    float Travel=0;
    float LastTell=0,Full=0,Cap=0;
    double ScanX=1.e8,ScanY=0,ScanZ=0;
    int Type=0;
    bool Marked(int Slot)const{return (Lit&~Broken&Bit(Slot))!=0;}
    bool Charging()const{return Want!=0&&Pattern!=ECast::None;}
    bool Complete()const{return Charging()&&(Want&~Broken)==0;}
    int First()const
    {
        if(!Charging())return -1;
        for(int I=0;I<3;++I)if(Marked(Order>0?I:2-I))return Order>0?I:2-I;
        return -1;
    }
    // Winding a new attack is the only route to a fresh set of sockets.
    // No firing from a stale opening or spending a disabled socket twice.
    float Begin(int Enemy,int Sequence,int Wave,bool Warden)
    {
        Type=Enemy;
        Deep=Warden&&Wave>=16;
        const bool Early=!Warden||Wave<9;
        ++Initiated;
        Want=Broken=Lit=Schools=Primed=Spent=0;
        Open=Struck=Raise=Travel=Charge=0;
        SpellUsed=false;
        Order=((Sequence/3)%2?-1:1)*(Rage?-1:1);
        if(Type==Kraken)
        {
            switch(Sequence%3)
            {
            case 0:Pattern=ECast::Undertow;Want=3;break;
            case 1:Pattern=ECast::Lash;Want=Deep&&Rage?3:Order>0?1:2;break;
            default:Pattern=ECast::Ripples;Want=Order>0?2:1;break;
            }
        }
        else
        {
            switch(Sequence%3)
            {
            case 0:Pattern=ECast::Trident;Want=7;break;
            case 1:Pattern=ECast::Crossfire;Want=Deep||Rage?5:Order>0?1:4;break;
            default:Pattern=ECast::Chorus;Want=Deep&&Rage?(Order>0?3:6):2;break;
            }
        }
        const float Wide=CountBits(Want)>1?.22f:0.f;
        LastTell=(Early?1.66f:Deep&&Rage?1.36f:1.50f)+Wide+(Want==7?.18f:0.f);
        return LastTell;
    }
    int Reveal(float Elapsed)
    {
        if(!Charging())return 0;
        int New=0;
        int Rank=0;
        for(int K=0;K<3;++K)
        {
            const int Slot=Order>0?K:2-K;
            const int Mask=Bit(Slot);
            if(!(Want&Mask))continue;
            if(Elapsed>=Rank*.22f&&!(Lit&Mask))New|=Mask;
            ++Rank;
        }
        Lit|=New;
        return New;
    }
    bool Sever(int Socket)
    {
        if(!Charging()||!Marked(Socket))return false;
        Broken|=Bit(Socket);++Severs;Struck=.30f;
        return true;
    }
    int Weave(int School)
    {
        if(!Charging()||SpellUsed||School<0||School>=8||First()<0)return -1;
        Schools|=1<<School;
        if(!(Schools&(Schools-1)))return -1;
        SpellUsed=true;++Assists;
        return First();
    }
    void ResetCast()
    {
        Lit=Broken=Want=Schools=Primed=Spent=0;
        Pattern=ECast::None;
        Charge=Travel=0;
    }
};
inline int Socket(int Type,int Slot)
{
    return Slot==3?(Type==Kraken?2:1):Slot==4?0:Slot==5?(Type==Kraken?1:2):-1;
}
inline int BodyIndex(int Type,int SocketId)
{
    return SocketId==0?4:SocketId==(Type==Kraken?2:1)?3:5;
}
inline float Center(int Type,int Slot)
{
    return Type==Kraken?(Slot==0?-1.f:1.f):float(Slot-1);
}
constexpr float Stroke=.89f,HalfBlade=101.f,Gap=446.f;
inline double Reach(double Time,double Extent)
{
    double T=Time/Stroke;
    T=T<0?0:T>1?1:T;
    return T*Extent;
}
inline bool Cross(double A,double B,double Distance,double Side,double Height)
{
    return Distance>=63.&&Distance>=A-62.&&Distance<=B+62.&&std::abs(Side)<=HalfBlade&&Height<142.;
}
}
