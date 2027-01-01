#pragma once

#include "RainfrontRules.h"
#include <cmath>

// Keep the complete 350-card shuffle as an ordered subsequence. A draw's
// compressed index only chooses its plan. Sector RNG, cache order and boss
// scheduling still use the physical wave and its unmodified seed.
namespace Breakshore
{
constexpr int First=Rainfront::Count,Regions=10,Courses=10;
constexpr int Extra=Regions*Courses,Count=First+Extra;
static_assert(First==350&&Count==450);
constexpr bool Present(int District){return District>=First&&District<Count;}
constexpr int Region(int District){return Present(District)?(District-First)%Regions:-1;}
constexpr int Course(int District){return Present(District)?(District-First)/Regions:-1;}
enum ETerrain : int { Inland=0,Strand=1,Offshore=2,Delta=3 };
constexpr int Coast(int District){
    const int R=Region(District);
    return R==0?Strand:R==4?Offshore:R==8?Delta:Inland;
}
constexpr int ShoreCard(int Kind,int Variant){
    return Kind>=Strand&&Kind<=Delta&&Variant>=0&&Variant<Courses?
        First+Regions*Variant+4*(Kind-1):-1;
}
constexpr int Guild(int District){return Present(District)?1+(Region(District)+3*Course(District))%4:0;}

// One channel fits a 20 m street. The drawing and contact tests share the
// banks, the moving breaker and the half-cycle in which buoy beacons are lit.
constexpr double Reach=1000.;
constexpr double TidePeriod(int Water){return Water==Strand?5.6:Water==Offshore?7.8:3.4;}
constexpr double TideRest(int Water){return Water==Strand?7.:Water==Offshore?10.:5.4;}
inline double TideAt(int Water,double Time,int Seat){
    const double T=Time/TidePeriod(Water)+(.167+Seat*.237);
    return T-std::floor(T);
}
inline double Bank(int Water,double X,int Seat){
    const double Width=Water==Strand?594.:Water==Offshore?736.:432.;
    const double Envelope=1.-X*X/(Reach*Reach);
    return Width+Envelope*(67.*std::sin(.0043*X+Seat)+35.*std::cos(.0151*X+Seat*3.));
}
constexpr double Breaker(double T){return 854.-1708.*T;}
constexpr bool BeaconHigh(double T){return T>=0.&&T<.57;}
constexpr bool InShallows(double X,double Y,double Height,double Width){
    return X>=-Reach&&X<=Reach&&Y>=-Width&&Y<=Width&&Height>=-15.&&Height<=145.;
}
inline bool CatchTide(int Water,double T,double X,double Speed,double Along){
    if(!(T>=0.&&T<1.&&Speed>=244.&&Speed<4500.))return false;
    if(Water==Strand)return std::abs(X-Breaker(T))<=175.;
    if(Water==Offshore)return BeaconHigh(T)&&std::abs(X)<=572.;
    return Water==Delta&&Along>=238.&&Along>=.60*Speed;
}
struct FTideRun
{
    int Last=-1,Catches=0;
    double Ready=0.;
    bool Attempt(int Water,int Seat,double Time,double X,double Speed,double Along){
        if(Seat<0){Last=-1;return false;}
        if(!(Time>=0.&&Time<1.e8)||Seat==Last||Time<Ready||
           !CatchTide(Water,TideAt(Water,Time,Seat),X,Speed,Along))return false;
        Last=Seat;Ready=Time+TideRest(Water);++Catches;
        return true;
    }
};

// Two visits per nine draws, spread across the two halves of each group.
// The initial trio retains its teaching order on every campaign seed.
inline int Card(uint32_t Seed,int Wave)
{
    if(Wave<1)return Rainfront::Card(Seed,Wave);
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int Lap=(Wave-1)/Count,At=(Wave-1)%Count,Group=At/9,Lane=At%9;
    const uint32_t Key=Whitecap::Mix(Campaign+0x5a3546d3u*uint32_t(Lap+1));
    const uint32_t Cut=Whitecap::Mix(Key+0x8b39fc6du*uint32_t(Group+1));
    const int A=Lap==0&&Group==0?3:1+int(Cut%3u);
    const int B=5+int((Cut>>6)%3u);
    if(Lane!=A&&Lane!=B){
        const int Old=Lap*First+7*Group+Lane-int(Lane>A)-int(Lane>B)+1;
        return Rainfront::Card(Campaign+7919u*uint32_t(Old),Old);
    }
    constexpr int Stride[]={1,3,7,9};
    const int Rank=2*Group+int(Lane==B);
    const int Zone=(int(Key%10u)+(Rank%10)*Stride[(Key>>8)&3u])%Regions;
    const uint32_t Roll=Whitecap::Mix(Key+0x216b2e0bu*uint32_t(Zone+1));
    const int Path=(int(Roll%10u)+(Rank/10)*Stride[(Roll>>12)&3u])%Courses;
    return First+Zone+Regions*Path;
}

// Windlass relays never operate on a second floor. Motion remains in the
// direction chosen by the player. Each pad must be exited to re-arm.
constexpr int Pads=4;
constexpr double Radius=290.,Rest=8.,Link=14.,MinSpeed=346.;
enum class EWind:uint8_t {Spray,Heat,Frost,Charge};
constexpr EWind Wind(int District)
{
    if(!Present(District))return EWind(uint32_t(District)%4u);
    constexpr EWind System[]={EWind::Spray,EWind::Heat,EWind::Frost,EWind::Charge,EWind::Spray,
        EWind::Heat,EWind::Charge,EWind::Frost,EWind::Spray,EWind::Charge};
    return System[Region(District)];
}
constexpr bool OnPad(double Distance2,double Height)
{
    return Distance2>=0.&&Distance2<=Radius*Radius&&Height>=-15.&&Height<=145.;
}
enum class EPass:uint8_t {None,Ride,Pair};
struct FRun
{
    double Due[Pads]{},Deadline=0.;
    int Last=-1,Here=-1,Rides=0,Pairs=0;
    EPass Enter(int Index,double Time,double Speed)
    {
        if(!(Time>=0.&&Time<1.e8)||Index<-1||Index>=Pads)return EPass::None;
        if(Index<0){Here=-1;return EPass::None;}
        if(Here==Index||!(Speed>=MinSpeed&&Speed<4500.))return EPass::None;
        Here=Index;
        if(Time<Due[Index])return EPass::None;
        Due[Index]=Time+Rest;
        ++Rides;
        if(Last>=0&&Last!=Index&&Time<=Deadline){
            Last=-1;Deadline=0.;++Pairs;
            return EPass::Pair;
        }
        Last=Index;Deadline=Time+Link;
        return EPass::Ride;
    }
};
}
