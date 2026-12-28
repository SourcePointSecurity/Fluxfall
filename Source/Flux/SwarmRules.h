#pragma once
#include <cstdint>

// No engine state or randomness shared with world generation or loot rolls.
namespace Endless
{
using Word=std::uint32_t;
constexpr int Limit(int N,int Max){return N<0?0:N<Max?N:Max;}
constexpr Word Shuffle(Word X)
{
    X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;
    return X^(X>>16);
}
enum EFront {Rush, Cross, Siege, Wing, Relay, Kinds};
constexpr int Depth(int Wave){return Wave>1?Limit(Wave-1,120):0;}
constexpr int Horde(int Wave)
{
    const int D=Depth(Wave);
    return 17+Limit(D+(D<16?8:D/2),48)+D/10;
}
constexpr int Quota(int Wave,int Surge)
{
    const int H=Horde(Wave),A=(H*29+50)/100,B=(H*34+50)/100;
    return Surge==0?A:Surge==1?B:H-A-B;
}
constexpr int Escort(int Wave,bool Warden)
{
    return Warden?2+Limit(Depth(Wave)/7,4):1+Limit(Depth(Wave)/9,3);
}
constexpr int Cap(int Wave,int Surge,bool Boss)
{
    if(Boss)return 3+Limit(Depth(Wave)/10,3);
    return 8+Limit(Surge,1)+Limit(Depth(Wave)/3,7);
}
constexpr int Pay(int Wave,bool Warden)
{
    return 12+Limit(Depth(Wave),28)+(Warden?20:0);
}
constexpr bool Eligible(int Wave,int Paid){return Wave>0&&Paid<Wave;}
constexpr int Front(Word Seed,int Wave,int Surge)
{
    // Three distinct fronts per district. Start with an approachable rush.
    if(Wave==1)return Surge==0?Rush:Surge==1?Cross:Siege;
    const Word Roll=Shuffle(Seed^Word(Wave)*257u);
    return int((Roll%Kinds+Word(Surge)*(1+((Roll>>8)%4u)))%Kinds);
}
constexpr int Radius(int Kind){return Kind==Rush?2030:Kind==Wing?2490:Kind==Relay?2810:Kind==Cross?2570:2160;}
constexpr float Cadence(int Wave,int Kind,int Sequence,bool Escorting)
{
    if(Escorting)return 2.25f-.0125f*Limit(Depth(Wave),44);
    // Preserve the full .42 s portal warning, even during the first rush.
    if(Wave<=10&&Sequence<=4)return .53f;
    const float Base=Wave<10?.78f+.005f*Wave:1.04f-.021f*Limit(Depth(Wave),31);
    const int Step=Sequence%4;
    if(Kind==Rush)return Base*(Step==0?1.55f:Step==2?.68f:.72f);
    if(Kind==Cross)return Base*(Step%2?.67f:1.40f);
    if(Kind==Wing)return Base*(Step==0?1.34f:.88f);
    if(Kind==Siege)return Base*1.12f;
    return Base;
}
struct FCensus
{
    int Flight=0,Heavy=0,Medic=0,Special=0,Fire=0,Size=0;
    static constexpr bool Flyer(int T){return T==3||T==8||T==17||T==20||T==29;}
    static constexpr bool Slow(int T){return T==2||T==7||T==15;}
    static constexpr bool Shooter(int T){return T==1||T==3||T==8||T==9||T==15||T==17||T==18||T==19||T>=20;}
    constexpr void Add(int T)
    {
        ++Size;Flight+=Flyer(T);Heavy+=Slow(T);Medic+=T==10;Special+=T>=27;Fire+=Shooter(T);
    }
};
// Physical opponents remain stock actors. A pressure budget in UpdateEnemies
// independently arbitrates attack turns for the entire assembled group.
inline int Role(Word Seed,int Wave,int Surge,int Sequence,bool Escorting,FCensus C)
{
    const int Kind=Front(Seed,Wave,Surge);
    const Word R=Shuffle(Seed^Word(Wave)*719u^Word(Surge)*0x327fa537u^Word(Sequence)*131u);
    if(Escorting)
    {
        // No stacked medics or backline artillery during a boss tell.
        if(C.Fire==0&&(R&3)==0)return 1;
        return Wave>4&&(R&1)?4:0;
    }
    if(Wave>=5&&Surge>0&&Sequence==3&&!C.Special&&C.Flight<2&&C.Fire<3)
        return 27+int(((R>>7)+Word(Wave))%3u);
    constexpr int Table[Kinds][8]={
        {0,4,0,1,7,16,4,0},
        {1,0,9,2,1,17,0,19},
        {2,0,1,7,15,0,1,16},
        {3,0,1,8,4,20,3,0},
        {0,2,10,1,18,0,16,17}
    };
    const int Roll=Sequence<2?Sequence:2+int(R%6u);
    int Type=Table[Kind][Roll];
    if(Sequence>1&&Wave>=3&&R%7u==0)Type=Table[R%Kinds][(R>>11)&7u];
    if(Wave==1&&Type>=7)Type=Type%2?1:0;
    if(Wave<4&&Type>=15)Type=0;
    if(Type==10&&(C.Medic||!C.Size||Surge==2))Type=1;
    if(FCensus::Flyer(Type)&&C.Flight>=(Wave<5?1:2))Type=4;
    if(FCensus::Slow(Type)&&C.Heavy>=(Wave<6?1:3))Type=0;
    if(FCensus::Shooter(Type)&&C.Fire>=2+Limit(Depth(Wave)/5,3))Type=(R&1)?4:0;
    return Type;
}
struct FClock
{
    int Surge=0,Issued=0;
    bool Rest=false,Finale=false,Done=false;
    float Left=0;
    constexpr bool AtBreak(int Count)const{return Surge<2&&Issued>=Count;}
    constexpr bool CallBoss(int Remaining,int Guards)const{return Surge==2&&!Finale&&Remaining<=Guards;}
    constexpr void BeginRest(){Rest=true;Left=6.5f;}
    constexpr bool Advance(float Dt)
    {
        if(!Rest)return false;
        Left-=Dt;
        if(Left>0)return false;
        Rest=false;Left=0;++Surge;Issued=0;
        return true;
    }
};
}
