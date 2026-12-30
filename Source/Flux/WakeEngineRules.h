#pragma once

// Last watch at the dry dock. The seed changes only which one arrives first.
// This appointment leaves both the older convoy slots and the Keep empty.
namespace WakeEngines
{
constexpr int Parts=35,Samples=13,MaxShells=3;
constexpr float OpenTime=2.86f,Extra=1.37f;
constexpr int SlotNo(int Mode,int Sector)
{
    if(Sector<18||(Mode!=1&&Mode!=2))return -1;
    const int Step=Mode==1?4:3;
    return (Sector-18)%Step==0?(Sector-18)/Step:-1;
}
constexpr bool FirstCrane(unsigned Seed,int Mode,int Sector)
{
    return ((Seed^(Seed>>16)^unsigned(Mode)^unsigned(SlotNo(Mode,Sector)))&1u)==0;
}
constexpr bool Seat(int Mode,int Round,int Issued,int Total)
{
    return ((Mode==1&&Round==6)||(Mode==2&&Round==0))&&Issued>=5&&Issued<Total-4;
}
constexpr int Note(bool Crane){return Crane?1407:1412;}
constexpr float Wait(bool Crane,int Stage){return (Crane?1.68f:1.54f)-Stage*.09f;}
constexpr float Rest(bool Crane,int Stage){return (Crane?3.17f:2.98f)-Stage*.32f;}
constexpr float Weight(bool Crane,float Multiplier,float Output,bool Swarm)
{
    const float Base=(Crane?3540.f:3270.f)*Multiplier;
    const float Desired=(Swarm?44.f:52.f)*Output*(Crane?1.f:.938f);
    const float Cap=109000.f+Base*.42f;
    const float Floor=Desired<Cap?Desired:Cap;
    return Floor>Base?Floor:Base;
}
constexpr float ArcTime(int Stage){return 1.79f-.125f*Stage;}
constexpr float Gap(int Stage){return Stage==2?.585f:.715f;}
constexpr float TravelTime(float Distance,int Stage)
{
    const float T=Distance/(1170.f+125.f*Stage);
    return T<.88f?.88f:T>2.18f?2.18f:T;
}
constexpr float Linger=.29f;
constexpr float ReturnRatio=.91f;
constexpr float Reach(int Stage){return 159.f+Stage*13.f;}
constexpr float Shift(int Stage,int I)
{
    return I==1?321.f:I==2?-321.f:Stage==0?0.f:48.f;
}
constexpr float ImpactDelay(int Stage,int I){return 1.09f-.074f*Stage+.068f*I;}
constexpr int Count(bool Crane,int Stage){return Crane?1:1+Stage;}
constexpr float Amplitude(int Stage){return Stage>=2?393.f:Stage==1?289.f:0.f;}
constexpr float Force(bool Crane){return Crane?.035f:.025f;}
constexpr int Credit(int Old){return (Old&1)?3:1;}
constexpr bool WithinParry(double Distance,double Facing,double ReachCM)
{
    return Distance>=0.&&Distance<=ReachCM+66.&&Facing>=.45;
}
struct FTravel
{
    bool Crane=false,Live=false;
    int Stage=0,Lost=0,Stopped=0,Mask=0,Target=-1;
    float Time=0,Length=0,Pressure=0;
    constexpr int Total()const{return Count(Crane,Stage);}
    constexpr float Delay(int N)const{return Crane?0.f:Gap(Stage)*N;}
    constexpr float Progress(int N)const{return Length>0?(Time-Delay(N))/Length:0.f;}
    constexpr float Deadline()const
    {
        return Crane?Length*(1.f+ReturnRatio)+Linger:Length+Delay(Total()-1);
    }
    constexpr float Out()const{return Length<=0.f?0.f:Time<=Length?Time/Length:1.f;}
    constexpr float Back()const{return Length<=0.f||Time<=Length+Linger?0.f:(Time-Length-Linger)/(Length*ReturnRatio);}
    constexpr bool Available(int N)const
    {
        return Live&&N>=0&&N<Total()&&!(Mask&(1<<N))&&Time>=Delay(N);
    }
    constexpr int Find()const
    {
        for(int I=0;I<Total();++I)if(Available(I))return I;
        return -1;
    }
    constexpr void Choose()
    {
        const int Next=Find();
        if(Target!=Next)Pressure=0.f;
        Target=Next;
    }
    constexpr void Fire(bool Chain,int Band,float Distance)
    {
        Crane=Chain;Stage=Band;Lost=Stopped=Mask=0;
        Live=true;Time=Pressure=0.f;Target=-1;
        Length=Crane?TravelTime(Distance,Stage):ArcTime(Stage);
        Choose();
    }
    constexpr void Advance(float Dt)
    {
        if(Live&&Dt>0.f){Time+=Dt;Choose();}
    }
    constexpr bool Close(int N,bool Counter)
    {
        if(!Available(N))return false;
        Mask|=1<<N;
        if(Counter)++Stopped;else ++Lost;
        if(Stopped+Lost==Total())Live=false;
        Choose();return true;
    }
    constexpr bool Tap(float Fraction,bool Critical,bool Primed)
    {
        if(!Available(Target)||!(Fraction>0.f))return false;
        Pressure+=Fraction*(Primed?1.65f:1.f);
        if(!Critical&&Pressure<Force(Crane))return false;
        return Close(Target,true);
    }
};
static_assert(SlotNo(1,18)==0&&SlotNo(2,24)==2&&SlotNo(1,21)<0&&SlotNo(2,22)<0);
static_assert(FirstCrane(1,1,18)!=FirstCrane(1,1,22));
static_assert(ArcTime(2)>2*Gap(2)&&TravelTime(120,2)>.7f);
}
