#pragma once

#include <cmath>
#include <algorithm>

// Standalone combat rules. Times use simulation seconds. The first two crest
// sockets have bit values 1 and 2, the core is slot 0. No auto-awarded cuts.
namespace SummitDuel
{
constexpr int First=33,Last=35;
constexpr bool Boss(int Kind){return Kind>=First&&Kind<=Last;}
constexpr int ClampStage(int Value){return Value<0?0:Value>2?2:Value;}
constexpr float Limit(float X,float L,float H){return X<L?L:X>H?H:X;}
constexpr float Lerp(float A,float B,float V){return A+(B-A)*V;}
constexpr float Ease(float V){return V*V*(3.f-2.f*V);}
constexpr float Radius(int Zone,int Slot){return Slot==0?(Zone==1?42.f:38.f):Zone==1?32.f:34.f;}
constexpr int BodyCount(int Zone){return Zone==0?3:2;}
constexpr int Samples(int Zone){return 3+BodyCount(Zone);}
constexpr float Press(int Zone){return Zone==0?215.f:Zone==1?182.f:275.f;}
constexpr float ThreatScale(int Level){return 1.f+.12f*ClampStage(Level);}
constexpr int Phase(float HP,float Max)
{
    return Max<=0||HP<=0?0:HP<=Max*.33f?2:HP<=Max*.68f?1:0;
}
constexpr float Damage(float HP,float Max,float Incoming)
{
    // One impact can take the boss to a threshold, never across both. A
    // partial save which is already below it cannot gain health from damage.
    const float Floor=Phase(HP,Max)==0?.68f*Max:Phase(HP,Max)==1?.33f*Max:0.f;
    return HP<=0||Max<=0||Incoming<=0?0.f:Incoming>HP-Floor?HP-Floor:Incoming;
}
constexpr int Crest(int Zone,int Index,int Stage,int Level)
{
    // Every phrase starts with an interruptible solo and ends in a special.
    constexpr int Order[3][8]={{1,2,3,4,2,3,1,4},{2,1,3,4,1,3,2,4},{1,3,2,4,2,1,3,4}};
    const int I=Index%8;
    const int Base=Order[ClampStage(Zone)][I];
    if(I%4==2&&Stage+Level>=3)return 3;
    return Stage==1&&Base<3?3-Base:Base;
}
constexpr int Mask(int Attack){return Attack>2&&Attack<=4?3:Attack==1?1:Attack==2?2:0;}
constexpr float TellTime(int Zone,int Move,int Stage,int Level)
{
    const float Base=Move==4?2.12f:Move==3?1.82f:1.40f;
    return (Base+(Zone==1?.14f:0.f))*(1.f-.055f*Stage-.047f*Level);
}
constexpr float Cooldown(int Zone,int Stage,int Level)
{
    return (1.14f+(Zone==1?.23f:0.f))*(1.f-.095f*Stage-.055f*Level);
}
constexpr float Hold(int Zone,int Move)
{
    if(Move==4)return Zone==0?3.32f:Zone==1?1.45f:2.46f;
    return Move==3?.76f:.42f;
}
constexpr float Expose(int Level,bool Cut){return Cut?2.85f-.2f*Level:1.42f-.13f*Level;}
constexpr int Other(int Mask,int Broken){return Mask&~Broken;}
constexpr float MaxStep=.05f;

// An endgame arena replaces one full warden in every 16-sector block after
// sector 16. The old deck continues to advance to avoid perturbing other rolls.
// Pick between its second and third wardens. Avoid the first/last to keep a gap.
constexpr unsigned Mix(unsigned N)
{
    N^=N>>16;N*=0x7feb352du;N^=N>>15;N*=0x846ca68bu;N^=N>>16;
    return N;
}
constexpr int Chapter(int Wave){return Wave>=17?(Wave-17)/16:-1;}
constexpr int Late(int Seed,int Group)
{
    return int(Mix(unsigned(Seed)^0x53554d4du^unsigned(Group)*0x9e3779b9u)&1u);
}
constexpr int Roster(int Seed,int Group)
{
    // A full three-warden cycle, seed-dependent direction and starting name.
    const unsigned Key=Mix(unsigned(Seed)^0x414c544fu);
    return First+(int(Key%3u)+(Group%3)*(1+int((Key>>11)&1u)))%3;
}

enum class EPlay:unsigned char { Entry,Roam,Tell,Cast,Open,Shift };
enum EEvent:int { Still=0,Ready=1,Raise=2,Release=4,Recover=8,Reveal=16,Relocate=32 };
struct FClock
{
    int Zone=0,Level=0,Stage=0,Turn=0,Move=0,Broken=0;
    float Left=0,Length=1;
    bool CutOpen=false;
    EPlay Play=EPlay::Entry;
    int Strikes=0,Stops=0,Cracks=0,Changes=0;
    void Set(EPlay Next,float Seconds,float Carry=0)
    {
        Play=Next;Length=Seconds;Left=Seconds-Limit(Carry,0.f,MaxStep);
    }
    void Start(int Z,int Threat)
    {
        *this=FClock{};
        Zone=ClampStage(Z);Level=ClampStage(Threat);
        Set(EPlay::Entry,1.18f);
    }
    int Lit() const{return Play==EPlay::Tell?Other(Mask(Move),Broken):0;}
    int Live() const{return Play==EPlay::Cast?Other(Mask(Move),Broken):0;}
    int Tell() const{return Play==EPlay::Open?5:Play==EPlay::Tell?Move:0;}
    float U() const{return Limit(1.f-Left/Length,0.f,1.f);}
    float Open() const{return Play==EPlay::Open?Left:0.f;}
    bool Danger() const{return Play==EPlay::Cast&&Move==4;}
    bool CanCut(int Slot) const{return (Slot==1||Slot==2)&&(Lit()&Slot)!=0;}
    void Exposed(bool Stopped,float Carry=0)
    {
        CutOpen=Stopped;
        if(Stopped)++Stops;
        Set(EPlay::Open,Expose(Level,Stopped),Carry);
    }
    bool Cut(int Slot)
    {
        if(!CanCut(Slot))return false;
        Broken|=Slot;++Cracks;
        if(!Lit())Exposed(true);
        return true;
    }
    bool Change(float HP,float Max)
    {
        const int Target=Phase(HP,Max);
        if(Target<=Stage)return false;
        Stage=Target;++Changes;
        Move=Broken=0;Turn=0;CutOpen=false;
        Set(EPlay::Shift,1.22f-.06f*Level);
        return true;
    }
    int Step(float Dt,bool Sight)
    {
        if(!(Dt>0.f)||!std::isfinite(Dt))return Still;
        const float Time=Limit(Dt,0.f,MaxStep);
        if(Play==EPlay::Roam&&!Sight){Left=Limit(Left-Time,.34f,Length);return Still;}
        Left-=Time;
        if(Left>0)return Still;
        const float Carry=-Left;
        switch(Play)
        {
        case EPlay::Entry:
        case EPlay::Shift:
            Set(EPlay::Roam,.62f,Carry);return Ready;
        case EPlay::Roam:
            Move=Crest(Zone,Turn,Stage,Level);
            Turn=(Turn+1)%8;
            Broken=0;CutOpen=false;
            Set(EPlay::Tell,TellTime(Zone,Move,Stage,Level),Carry);
            return Raise;
        case EPlay::Tell:
            ++Strikes;
            Set(EPlay::Cast,Hold(Zone,Move),Carry);
            return Release;
        case EPlay::Cast:
            if(Move==4){Exposed(false,Carry);return Reveal;}
            break;
        case EPlay::Open:break;
        }
        Move=Broken=0;CutOpen=false;
        Set(EPlay::Roam,Cooldown(Zone,Stage,Level),Carry);
        return Recover;
    }
};

// Telegraph and damage share one geometric description. Positions are in the
// fixed strike frame in centimeters. A broken side widens the safe opening.
constexpr float Ring(float U){return 230.f+5080.f*U;}
constexpr float Gap(int Broken){return Broken?40.f:18.f;}
constexpr float Gate(int Broken,int Turn){return Broken==1?-33.f:Broken==2?33.f:Turn==4?25.f:-25.f;}
constexpr float Width(int Stage){return 142.f+Stage*10.f;}
constexpr float SlamAge(int Hit){return .13f+.47f*Hit;}
constexpr float SlamX(int Hit){return (Hit-1)*410.f;}
constexpr int Hammer(int Hit){return Hit==0?1:Hit==2?2:3;}
constexpr float SlamRadius(int Hit){return Hit==1?335.f:310.f;}
constexpr float Weave(float U,int Side)
{
    // Twin curtains move away from one another. The gap stays centered.
    return (Side==1?-1.f:1.f)*(-18.f+69.f*Ease(Limit(U,0.f,1.f)));
}
inline float Angle(float X,float Y){return float(std::atan2(Y,X)*57.29577951308232);}
inline float Delta(float A,float B)
{
    const float T=std::fmod(A-B,360.f);
    return T>180.f?T-360.f:T< -180.f?T+360.f:T;
}
inline bool Salt(float X,float Y,float Feet,float Before,float After,int Broken,int Turn)
{
    if(Feet>78.f||Feet< -86.f||Broken==3)return false;
    const float R=std::sqrt(X*X+Y*Y);
    return R>=Ring(Before)-75.f&&R<=Ring(After)+75.f&&std::abs(Delta(Angle(X,Y),Gate(Broken,Turn)))>Gap(Broken);
}
inline bool HammerHit(float X,float Y,float Feet,int Hit,int Live)
{
    if(Feet>96.f||Feet< -86.f||!(Live&Hammer(Hit)))return false;
    const float V=X-SlamX(Hit),R=SlamRadius(Hit);
    return V*V+Y*Y<=R*R;
}
inline bool Shuttle(float X,float Y,float Feet,float Before,float After,int Side,int Live)
{
    if(Feet>228.f||Feet< -96.f||!(Live&Side))return false;
    const float R=std::sqrt(X*X+Y*Y);
    if(R<185.f||R>5020.f||X<=0)return false;
    const float A=Angle(X,Y),L=Weave(Before,Side),H=Weave(After,Side);
    const float Slop=Limit(3400.f/R+.36f,.65f,18.f);
    return A>=std::min(L,H)-Slop&&A<=std::max(L,H)+Slop;
}
}
