#pragma once
#include "ArsenalBook.h"
#include "AfterstormCycle.h"

// Shot state is local to the current equipment epoch. Physical rounds keep
// their own frozen shot plan, so a late hit cannot prime a different gun.
namespace Arsenal
{
using AfterstormFrame::Unit;
using AfterstormFrame::Ramp;
using AfterstormFrame::Magnitude;
constexpr bool Sight(float Aim){return Aim>=.74f;}
constexpr bool Flying(EFlight Flight)
{
    return Flight==EFlight::Skip||Flight==EFlight::Seed||Flight==EFlight::Meteor;
}
constexpr int Lamp(const FDesign& R)
{
    const unsigned G=(R.Glow>>8)&255u,B=R.Glow&255u;
    return B>211?5:G>179?1:0;
}
constexpr float Window(EPump Kind)
{
    return Kind==EPump::Reverse?1.35f:Kind==EPump::Land?1.28f:Kind==EPump::Burst?1.55f:3.4f;
}
constexpr bool Mark(EPump K){return K==EPump::Repeat||K==EPump::Change;}
constexpr float Time(int Id){return Rule(Id).Cost*.01f;}
constexpr float Width(int Id){return .099f+.027f*float(Tune(Id)==1);}
constexpr int Cells(const FDesign& R)
{
    const EPump K=R.Pump;
    return K==EPump::Burst||K==EPump::Low||K==EPump::Hit||K==EPump::Vent?R.Cost:0;
}
constexpr double Radius(EFlight K)
{
    return K==EFlight::Line?0.:K==EFlight::Bore?7.:K==EFlight::Meteor?9.4:
           K==EFlight::Seed?4.2:K==EFlight::Skip?5.4:K==EFlight::Bank?1.35:1.1;
}
constexpr float Impulse(int Id)
{
    const auto& R=Rule(Id);
    return .148f+R.Period*.000848f+(R.Port==56?.128f:0.f)+(Tune(Id)==2?.061f:0.f);
}
struct FPlan
{
    int Id=-1,Rays=1,Passes=1,Phase=0;
    bool Boost=false,Marked=false;
    float Cone=1.f,Delay=1.f,Damage=1.f,Impulse=0.f,Aim=0.f;
};
struct FInput
{
    float Dt=0.f,Aim=0.f,Side=0.f,Forward=0.f;
    int Ammo=0,Capacity=0;
    bool Held=false,Air=false;
};
struct FCycle
{
    float Meter=0.f,Life=0.f,Gap=0.f,Idle=0.f,Focus=0.f;
    int Count=0,Stance=0,Steam=0,Phase=0;
    bool Primed=false,Lifted=false,Airborne=false,Started=false,Reclaimed=false;

    void Reset(){*this={};}
    bool Step(int Id,const FInput& In)
    {
        if(!Gun(Id)||In.Capacity<=0||In.Ammo<=0){Reset();return false;}
        const bool Was=Primed;
        const auto& R=Rule(Id);
        const EPump K=R.Pump;
        const float Dt=.1f*Unit(In.Dt*10.f);
        if(Life>0.f){
            Life=Life>Dt?Life-Dt:0.f;
            if(Life<=0){Count=Stance=Steam=0;Meter=0.f;}
        }
        if(!In.Held)Lifted=true;
        Gap=Gap>8.f?8.f:Gap+Dt;
        const bool Aim=Sight(In.Aim);
        const int Side=In.Side>94.f?1:In.Side<-94.f?-1:0;
        const float Cost=float(R.Cost);
        Primed=false;Focus=0;
        switch(K)
        {
        case EPump::Beat:
            Primed=Started&&Lifted&&Magnitude(Gap-Time(Id))<=Width(Id);
            Focus=Started?Unit(Gap/Time(Id)):0.f;
            if(Gap>Time(Id)+Width(Id))Focus=0.f;
            break;
        case EPump::Run:case EPump::Forward:case EPump::Back:
        {
            const float Speed=K==EPump::Run?Magnitude(In.Side):K==EPump::Forward?In.Forward:-In.Forward;
            if(Speed>52.f){
                Meter=Unit(Meter+Dt*(Speed>950.f?950.f:Speed)/Cost);
                Life=1.55f;
            }
            Focus=Meter;Primed=Meter>=.99999f;
            break;
        }
        case EPump::Brace:case EPump::Rest:case EPump::Focus:
        {
            const bool Build=K==EPump::Brace?In.Side*In.Side+In.Forward*In.Forward<2500.f&&!In.Air:
                K==EPump::Focus?Aim:!In.Held;
            if(Build)Meter=Unit(Meter+Dt/Time(Id));
            else if(K!=EPump::Rest||Meter<.99999f)Meter=0;
            Focus=Meter;Primed=Meter>=.99999f;
            break;
        }
        case EPump::Repeat:case EPump::Change:
            Primed=Life>0;Focus=Unit(Life/Window(K));break;
        case EPump::Rise:case EPump::Fade:
            Primed=Life>0&&Aim==(K==EPump::Rise);Focus=Unit(Life/Window(K));break;
        case EPump::Burst:case EPump::Hit:
            Focus=Unit(Count/(K==EPump::Burst?Cost-1.f:Cost));Primed=Focus>=1.f;break;
        case EPump::Low:
            Primed=In.Ammo<=R.Cost;
            Focus=Primed?1.f:Unit(1.f-float(In.Ammo)/float(In.Capacity));break;
        case EPump::Opening:
            Primed=In.Ammo==In.Capacity&&!Started;Focus=Primed?1.f:0.f;break;
        case EPump::Crit:case EPump::Volley:
            Primed=Life>0;Focus=Unit(Life/Window(K));break;
        case EPump::Vent:
            Idle=In.Held?0.f:Idle+Dt;
            if(Count>=R.Cost&&Idle>=.12f&&Steam==0){Steam=4;Count=0;Life=3.1f;Idle=0;}
            Primed=Steam>0;Focus=Primed?Steam*.25f:Unit(Count/Cost);break;
        case EPump::Land:
            if(Airborne&&!In.Air)Life=Window(K);
            Airborne=In.Air;
            Primed=!In.Air&&Life>0;Focus=In.Air?.5f:Unit(Life/Window(K));break;
        case EPump::Reverse:
            if(Side&&Meter<1.f){
                if(Stance!=0&&Side!=Stance)Meter=1.f;
                Stance=Side;Life=Window(K);
            }
            Primed=Meter>=1.f;Focus=Primed?1.f:Life>0?.5f:0.f;break;
        case EPump::Hitch:case EPump::Haul:
        {
            // Build tension by covering ground, then catch the ratchet.
            const bool Brake=K==EPump::Hitch;
            const float Speed=Brake?In.Forward:-In.Forward;
            if(!In.Air&&Speed>76.f&&Stance<2){
                Meter=Unit(Meter+Dt*(Speed>950.f?950.f:Speed)/Cost);
                Life=1.27f;
                if(Meter>=.99999f)Stance=1;
            }
            const bool Stop=!Side&&Magnitude(In.Forward)<55.f;
            if(Stance==1&&!In.Air&&(Brake?Stop:In.Forward>106.f)){Stance=2;Life=1.19f;}
            Primed=Stance==2;Focus=Primed?1.f:.8f*Meter;break;
        }
        case EPump::Tack:case EPump::Reef:case EPump::Glide:
        {
            const bool Build=Side&&(K==EPump::Glide?In.Air:K==EPump::Reef?Aim:
                (!In.Air&&Magnitude(In.Forward)>94.f));
            if(Build)Meter=Unit(Meter+Dt/Time(Id));
            else Meter=0;
            Primed=Meter>=.99999f;Focus=Meter;break;
        }
        case EPump::Thaw:case EPump::Crack:
        {
            const bool Scope=K==EPump::Thaw;
            const float Speed2=In.Side*In.Side+In.Forward*In.Forward;
            const bool Build=Scope?Aim:!In.Air&&Speed2<2500.f;
            if(Build&&Stance<2){
                Meter=Unit(Meter+Dt/Time(Id));Life=1.15f;
                if(Meter>=.99999f)Stance=1;
            }
            else if(!Stance)Meter=0;
            if(Stance==1&&(Scope?In.Aim<.3f:Speed2>10201.f)){Stance=2;Life=1.35f;}
            Primed=Stance==2&&(!Scope||In.Aim<.3f);
            Focus=Primed?1.f:.8f*Meter;break;
        }
        case EPump::Scull:
            if(Side&&Meter<.99999f){
                if(Stance&&Side!=Stance)Meter=Unit(Meter+1.f/Cost);
                Stance=Side;Life=1.41f;
            }
            Primed=Meter>=.99999f;Focus=Meter;break;
        }
        return !Was&&Primed;
    }
    FPlan Plan(int Id,float Aim)const
    {
        FPlan V;
        if(!Gun(Id))return V;
        const auto& R=Rule(Id);
        const int K=Tune(Id);
        V.Id=Id;V.Rays=R.Rays;V.Aim=Unit(Aim);V.Phase=Phase;
        V.Marked=Mark(R.Pump)&&Primed;
        V.Boost=Primed&&!V.Marked;
        V.Cone=1.f-V.Aim*(R.Rays>1?.535f:R.Port==55?.94f:.825f);
        V.Impulse=Arsenal::Impulse(Id);
        if(R.Pump==EPump::Burst){
            V.Delay=V.Boost?1.f+.22f*(R.Cost-1):.78f;
            if(!V.Boost)V.Impulse*=.86f;
        }
        if(R.Pump==EPump::Vent&&Steam)V.Delay=.87f;
        if(V.Boost){
            V.Cone*=R.Gift==EGift::Needle?.063f:.71f;
            V.Impulse*=1.136f;
            if(R.Gift==EGift::Quick)V.Delay*=.60f;
            if(K==7)V.Delay*=.82f;
        }
        V.Passes=R.Gift==EGift::Pierce&&(V.Boost||V.Marked)?3:1;
        return V;
    }
    void Spend(const FPlan& V)
    {
        if(!Gun(V.Id))return;
        const auto& R=Rule(V.Id);
        Gap=Idle=0;Lifted=false;Started=true;
        Phase=(Phase+1)%24;
        switch(R.Pump)
        {
        case EPump::Burst:
            Count=(Count+1)%R.Cost;Life=Count?Window(R.Pump):0.f;break;
        case EPump::Vent:
            if(Steam>0){--Steam;if(!Steam)Life=0;}
            else {if(Count<R.Cost)++Count;Life=2.31f;}
            break;
        case EPump::Hit:case EPump::Crit:case EPump::Volley:case EPump::Rise:case EPump::Fade:
            if(V.Boost){Life=0;Count=0;}
            break;
        case EPump::Change:case EPump::Repeat:break;
        default:Meter=Life=0;Stance=0;break;
        }
        Primed=V.Boost&&R.Pump==EPump::Low;
        // Clear the consumed charge synchronously. Multiple rounds can fire
        // inside one frame, each paying its own count and delay.
        if(R.Pump==EPump::Burst)Primed=Count>=R.Cost-1;
        if(R.Pump==EPump::Vent)Primed=Steam>0;
        if(Mark(R.Pump))Primed=Life>0;
    }
    bool Confirm(const FPlan& V,int Hits,bool Critical,bool Special)
    {
        if(!Gun(V.Id)||Hits<1)return false;
        const bool Was=Primed;
        const auto& R=Rule(V.Id);
        const EPump K=R.Pump;
        if(!V.Boost){
            if(K==EPump::Hit){
                if(Count<R.Cost)++Count;
                Life=Window(K);
            }
            if((K==EPump::Crit&&Critical)||(K==EPump::Volley&&Hits>=R.Cost)||
               (K==EPump::Rise&&!Sight(V.Aim))||(K==EPump::Fade&&Sight(V.Aim))||Mark(K)){
                Life=Mark(K)&&Special?0.f:Window(K);
            }
        }
        if(K==EPump::Hit)Primed=Count>=R.Cost;
        else if(K==EPump::Crit||K==EPump::Volley||Mark(K))Primed=Life>0;
        return Primed&&!Was;
    }
#if defined(TEXT)
    const TCHAR* Readout(int Id)const
    {
        const auto& R=Rule(Id);
        const auto& W=Label(ModelFor(Id));
        if(R.Pump==EPump::Vent&&Count>=R.Cost&&!Steam)return TEXT("LIFT TO VENT");
        if(R.Pump==EPump::Repeat&&Life>0)return TEXT("HIT SAME FOE");
        if(R.Pump==EPump::Change&&Life>0)return TEXT("CHANGE FOE");
        if(R.Pump==EPump::Rise&&Life>0&&!Primed)return TEXT("AIM NEXT");
        if(R.Pump==EPump::Fade&&Life>0&&!Primed)return TEXT("HIP NEXT");
        if(R.Pump==EPump::Land&&Airborne)return TEXT("LAND TO PRIME");
        if(R.Pump==EPump::Hitch&&Stance==1)return TEXT("BRAKE");
        if(R.Pump==EPump::Haul&&Stance==1)return TEXT("ADVANCE");
        if(R.Pump==EPump::Crack&&Stance==1)return TEXT("MOVE NOW");
        if(R.Pump==EPump::Thaw&&Stance&&!Primed)return TEXT("LOWER SIGHTS");
        if(R.Pump==EPump::Scull&&Meter>0&&!Primed)return TEXT("SWAP AGAIN");
        return Primed?W.Ready:W.Idle;
    }
#endif
};

inline AfterstormFrame::FPattern Pattern(const FPlan& V,int J)
{
    if(V.Rays<=1)return {0,0,V.Cone};
    if(J==0)return {0,0,.024f*V.Cone};
    const float Side=(J&1)?-1.f:1.f;
    const int Pair=(J-1)/2;
    const float T=float(Pair+1)*2.f/float(V.Rays-1);
    const auto& R=Rule(V.Id);
    float Angle=0.f,Y=Side*T,Z=0.f;
    switch(R.House)
    {
    case 0: Z=.19f*std::cos(7.15f*T);Angle=V.Aim*1.57f;break;
    case 1: Angle=.39f*(V.Phase%8)+1.94f*Pair;Y=Side*(.45f+.55f*T);break;
    case 2: Z=Side*((Pair&1)?.298f:-.298f);Angle=(V.Phase&1)?.5f:-.5f;break;
    case 3: Angle=3.14159f*float(Pair)*2.f/float(V.Rays-1);Y=Side*(.89f-.08f*(Pair&1));break;
    case 5: Angle=.13f*((V.Phase%7)-3);Z=.34f*Side*std::sin(T*5.7f);break;
    case 6: Angle=.7854f*Pair+V.Aim*.3927f;Y=Side*(.61f+.39f*T);break;
    default:Angle=.7854f*(Pair+(V.Phase&1));Z=.15f*Side;break;
    }
    const float C=std::cos(Angle),S=std::sin(Angle);
    return {(Y*C-Z*S)*V.Cone,(Y*S+Z*C)*V.Cone,.035f*V.Cone};
}
constexpr bool Technique(const FPlan& V,bool Same)
{
    return V.Boost||(V.Marked&&(Rule(V.Id).Pump==EPump::Repeat?Same:!Same));
}
constexpr float Contact(const FPlan& V,int Depth,bool Special,bool Critical,bool Low)
{
    const int K=Tune(V.Id);
    const EGift Gift=Rule(V.Id).Gift;
    const float Fall=Depth==0?1.f:Depth==1?.752f:.568f;
    if(!Special)return Fall;
    float Power=1.25f;
    if(Gift==EGift::Surge)Power=1.61f;
    if(Gift==EGift::Needle&&Critical)Power=1.73f;
    if(Gift==EGift::Execute&&Low)Power=1.91f;
    if(K==2)Power+=.19f;
    if(K==3&&Critical)Power+=.34f;
    return Fall*Power;
}
constexpr float Stun(const FPlan& V)
{
    const auto Gift=Rule(V.Id).Gift;
    return (Gift==EGift::Freeze?.53f:Gift==EGift::Stagger?.29f:0.f)+(Tune(V.Id)==6?.17f:0.f);
}
}
