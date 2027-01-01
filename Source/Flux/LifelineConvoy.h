#pragma once
#include "LifelineRules.h"

namespace LifelineOps
{
namespace RescueRoute
{
constexpr int MaxStops=6;
constexpr int Tender=5,Depot=6;
enum class EWork : unsigned char { Relay, Winch, Escort };
constexpr int Stops(int Wave)
{
    const int Base=Wave<=1?1:Wave<=4?2:Wave<=9?3:Wave<=19?4:Wave<=39?5:6;
    return Road::Final(Wave)&&Base<MaxStops?Base+1:Base;
}
constexpr int Budget(int Count){return Count?55+96*Count:0;}
constexpr int ExtraTime=23;
constexpr int Distance(int Wave,int Leg,bool Supply)
{
    return (Wave<2?6800:Wave<=5?7700:8650)+435*(Leg%3)+(Supply?2200:0);
}
constexpr EWork Work(unsigned Seed,int Leg,bool Supply)
{
    return EWork((Seed%3u+unsigned(Leg)+unsigned(Supply))%3u);
}
constexpr float Endurance(int Wave,int Level)
{
    // Independent of the weapon in the player's hand. Strong equipment,
    // coordinated bursts, weak points and well-timed lances still matter.
    const int Growth=Level<2?0:Level>71?70:Level-1;
    return (Wave<2?3400.f:Road::Final(Wave)?4900.f:3950.f)*CombatScale(Wave)*(1.f+.012f*Growth);
}
constexpr float Travel(int Wave,bool InReach)
{
    return InReach?(Wave<5?365.f:338.f):425.f;
}
constexpr bool Return(bool Returning,double Gap){return Returning?Gap>1080.:Gap>2250.;}
// The two rails extend to 64 cm either side and the bow reaches 107 cm.
// Test in skiff-local space so walking beside a rail remains possible.
constexpr bool Covers(double X,double Y,double Z,bool Low,bool Lens)
{
    const double Radius=(Lens?18.:48.)+(Low?16.:0.);
    const double Side=Y<0?-Y:Y;
    const double DX=X< -99.?X+99.:X>111.?X-111.:0.;
    const double DY=Side>67.?Side-67.:0.;
    return Z>(Lens?-41.-Radius:-216.)&&Z<42.+Radius&&DX*DX+DY*DY<Radius*Radius;
}
constexpr bool Slide(bool Landed,bool PilotInside,bool Blocked,bool InMotion,double Gap)
{
    return Landed&&PilotInside&&!Blocked&&(InMotion||Gap<190.);
}
constexpr double BerthStep(double Remaining,double Dt)
{
    const double Step=Dt<0.?0.:Dt>.08?28.:Dt*350.;
    return Remaining<Step?Remaining:Step;
}
constexpr bool NearCrew(bool Human,bool TenderNear,bool Embarked,bool Threat)
{
    return !Threat&&TenderNear&&Human&&Embarked;
}
struct FTrip
{
    int Count=0,Done=0,Stores=0;
    bool Started=false,Chosen=false,Supply=false,Embarked=false;
    bool Moving()const{return Started&&Done<Count;}
    bool Delivered()const{return Started&&Done==Count;}
    bool Change()
    {
        if(!Moving()||Chosen)return false;
        Supply=!Supply;return true;
    }
    bool Commit()
    {
        if(!Moving()||Chosen)return false;
        Chosen=true;return true;
    }
    bool Complete(bool Human,bool TenderNear,bool Threat)
    {
        if(!Moving()||!Chosen||!NearCrew(Human,TenderNear,Embarked,Threat))return false;
        ++Done;
        if(Supply)++Stores;
        Chosen=Supply=Embarked=false;
        return true;
    }
};
}
}
