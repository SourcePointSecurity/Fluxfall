#pragma once
#include <cmath>
#include <cstdint>

// Permanent district identities are independent of draw order, retries and
// combat RNG. All distances are centimetres in the yard's coordinate frame.
namespace BreakshoreVista
{
enum EFlight : int { Terns,Gliders,Balloons,Kites,Flights };
enum ECarving : int { Star,Anchor,Weir,Leaf,Bridge,Coal,Bell,Reed,Compass,Arch,Moon,Prism,Carvings };
struct FDesign
{
    int Id=-1,Carving=0,Paint=0,Flight=0,Teeth=0,Coast=0,Climate=0;
    constexpr int Fliers(bool Sparse)const{
        return Flight==Terns?(Sparse?6:13):Flight==Balloons?(Sparse?1:3):
            Flight==Gliders?(Sparse?2:5):(Sparse?3:6);
    }
};
constexpr int Carve(int D)
{
    // The earliest city blocks share roofs and gates, so each has a
    // hand-assigned trade emblem. Later plans inherit their region's mark.
    constexpr int Town[]={
        Compass,Anchor,Bell,Prism,Arch,Reed,Moon,Leaf,Bridge,Star,Leaf,Weir,
        Star,Arch,Coal,Prism,Leaf,Bridge,Weir,Bell,Reed,Anchor,Prism,Moon,
        Bell,Weir,Anchor,Prism,Arch,Coal,Leaf,Star,Weir,Moon,Bridge,Leaf,
        Anchor,Coal,Arch,Compass,Bridge,Prism,Anchor,Reed};
    constexpr int Water[]={Weir,Reed,Star,Arch,Leaf,Moon,Weir,Prism};
    constexpr int Long[]={Anchor,Coal,Bell,Prism};
    constexpr int Ice[]={Anchor,Compass,Coal,Reed};
    constexpr int Rail[]={Leaf,Bridge,Coal,Anchor,Moon,Star};
    constexpr int Sky[]={Reed,Arch,Leaf,Moon};
    constexpr int Canal[]={Anchor,Star,Leaf,Coal,Prism,Bell,Weir,Bridge};
    constexpr int Rain[]={Weir,Coal,Reed,Star,Bridge,Compass,Bell,Moon,Arch,Prism};
    constexpr int Shore[]={Reed,Coal,Weir,Bell,Anchor,Prism,Moon,Leaf,Bridge,Compass};
    if(D<0||D>=450)return 0;
    return D<44?Town[D]:D<52?Water[D-44]:D<64?Long[(D-52)/3]:
        D<80?Ice[(D-64)/4]:D<104?Rail[(D-80)/4]:D<128?Sky[(D-104)/6]:
        D<192?Canal[((D-128)/5)%8]:D<350?Rain[(D-192)%10]:Shore[(D-350)%10];
}
constexpr FDesign Design(int District,int Climate,int Coast)
{
    if(District<0||District>=450||Climate<0||Climate>3||Coast<0||Coast>3)return {};
    constexpr int Wings[]={Gliders,Terns,Terns,Kites,Balloons,Gliders,Balloons,Kites,Gliders,Balloons,Terns,Kites};
    const int Mark=Carve(District);
    const int Grade=District<192?District:District<350?(District-192)/10:(District-350)/10;
    const int Paint=(Grade*5+Mark*3+Climate)%8;
    return {District,Mark,Paint,Coast?Terns:Wings[Mark],5+(Grade/2+Mark+Climate)%6,Coast,Climate};
}
constexpr double Tau=6.283185307179586;
struct FBearing
{
    double Heading=0.,Radius=0.,Height=0.,Bank=0.,Flap=0.,Nod=0.,Size=1.;
};
inline FBearing Passage(const FDesign& Plan,int Index,double Time)
{
    const bool Sea=Plan.Coast!=0,Gull=Plan.Flight==Terns;
    const int First=Gull?7:Plan.Flight==Balloons?2:3;
    const int Local=Index%First,Group=Index/First;
    const double Phase=(Plan.Id%37)*.46+Index*1.71;
    const double Pace=Gull?.065:Plan.Flight==Balloons?.009:Plan.Flight==Kites?.017:.047;
    const double Drift=Sea?.12:.19;
    const double Heading=-Drift+Group*3.17+Time*Pace+(.017+.001*Index)*std::sin(Time*.53+Phase);
    const double Trail=Local?((Local+1)/2)*(Gull?.034:.092):0.;
    const double Spread=Local?((Local+1)/2)*(Local%2?1.:-1.):0.;
    const double Lateral=(Gull?547.:1157.)*Spread+222.*std::cos(.26*Time+Phase);
    const double R=(Sea?19450.:21500.)+Lateral+643.*std::sin(.27*Time+.21*Plan.Id);
    const double Cycle=Time*.47+Group*2.34+Local*.14+.19*Plan.Id;
    const double Wave=std::sin(Cycle);
    // Gliding banks alternate with short strokes. A bird's inner and outer
    // wing joints use this same phase, so the tips lag the shoulders.
    const double Flight=Time*(Gull?15.3:1.17)+Phase;
    const double Flutter=.28+.72*std::pow(.5+.5*std::sin(Cycle*1.47+Phase),2.);
    const double Above=Sea?2480.+1130.*Wave:(5320.+275.*Plan.Climate)+537.*Wave;
    const double V=Above+266.*std::sin(Phase)+137.*Spread+67.*std::sin(Flight*.43);
    return {Heading-Trail,R,V,.17*std::sin(Cycle)+.071*std::cos(.43*Time+Phase),
        std::sin(Flight)*Flutter,.077*std::cos(Cycle),.92+.12*std::sin(Phase)};
}
inline double Sail(const FDesign& Spec,double Time,double Wind,double Approach)
{
    return .13*std::sin(.45*Spec.Id+1.57*Time)+.071*Wind*std::cos(Time*2.17)+.23*Approach;
}
}
