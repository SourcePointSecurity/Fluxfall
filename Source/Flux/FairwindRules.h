#pragma once
#include <cmath>
#include <cstdint>

// Deterministic, visual-only routes in centimetres. No call to the loot,
// weather or navigation random streams. Joint progress comes from world
// time so pausing, reduced motion and large steps are well defined.
namespace Fairwind
{
enum EModel : int { Karst,Caldera,Citadel,Spire,Arch,Beacon,Zeppelin,Glider,Caravel,Cutter,Tug,End };
constexpr int Faces[End]={1500,2060,1916,1500,1232,966,1276,972,2274,1664,1224};
// Compact, noninterpolated vertex tags sampled by Art/FairwindMaterial.py.
// The same RGB paint appears on the keel, rocks and canvas. Keep tags
// independent of albedo so moonlight can pick out warm windows and brass.
constexpr uint8_t Finish(int Model,uint32_t RGB,double Height)
{
    if(RGB==0x7DEBEF)return 160; // gas lamps
    if(Model==Caldera&&(RGB==0xFFBA59||RGB==0xEF7535||RGB==0xF28A45))return 128;
    if(RGB==0xECA843)return 96;
    if(Model<Zeppelin)return 0;
    if((Model==Glider||Model==Zeppelin||((Model==Cutter||Model==Caravel)&&Height>420.))&&
        RGB!=0x153448&&RGB!=0x11202C)return 64;
    return 32;
}
constexpr double Pi=3.14159265358979323846,Rad=Pi/180.;
constexpr int SeaLanes=3,AirLanes=2;
constexpr uint32_t Paint(uint32_t D,int Slot){
    uint32_t S=(D+197u)*371089u+uint32_t(Slot+5)*1277u;
    S^=S>>11;S*=0x9823eb19u;S^=S>>14;
    return S;
}
struct FPlan
{
    int District,Water,Mood;
    bool Sparse;
    constexpr int RockCount()const{return Water?(Sparse?4:12):0;}
    constexpr int Sails()const{return Water?(Sparse?1:SeaLanes):0;}
    constexpr int Wings()const{return Sparse?0:Water?AirLanes:1;}
};
struct FPosition
{
    int Model;
    double X,Y,Z,Pitch,Yaw,Roll,Size;
};
inline FPosition Reef(FPlan R,int I)
{
    // Keep the first reach open for the ships. The outer ranks overlap
    // slightly in view, at staggered ranges to give a sense of depth.
    const int Side=I%4,Band=I/4;
    const uint32_t H=Paint(R.District,80+I);
    const int Special=(R.District/10+R.Water-1)%6;
    const int Kind=!I?Special:Band==2?int(H%4):int((Side+2*Band+Special+H%3)%6);
    const double Degrees=90.*Side+(!Band?7.:Band==1?-19.:33.)+double(H%7)-3.;
    const double Radius=(Band==0?43400.:Band==1?51100.:63300.)+(H/7)%2750;
    const double Heading=Degrees+(Kind==Arch?.08*int((H>>11)%145):int((H>>10)%137)-65);
    const double Scale=(Kind==Beacon?1.03:Band==2?2.03:1.37)+((H>>19)%38)*.01;
    return {Kind,Radius*std::cos(Degrees*Rad),Radius*std::sin(Degrees*Rad),-75.,0.,Heading,0.,Scale};
}
inline FPosition Sailing(FPlan R,int Lane,double T,double SeaState)
{
    // The three tracks are ellipses, not repeated linear motion. At the
    // turn the keel tracks its tangent instead of flipping by 180 degrees.
    const uint32_t H=Paint(R.District,10+Lane);
    const int Kind=Caravel+((R.District/10+Lane+R.Water-1)%3);
    const double Direction=((H>>9)&1u)?1.:-1.;
    const double Phase=((H>>3)%610)*.01;
    const double W=T*(Kind==Tug?.053:.036)*Direction+Phase;
    const double G=T*1.552+Phase,A=T*2.008-Phase;
    const double X=29100.+2210.*std::cos(W),Y=(Kind==Tug?6440.:7260.)*std::sin(W);
    const double Rot=Lane*Pi/2;
    const double Bow=std::atan2(Direction*(Kind==Tug?6440.:7260.)*std::cos(W),-Direction*2210.*std::sin(W));
    const double Swell=SeaState*(18.*std::sin(G)+9.*std::sin(A));
    return {Kind,X*std::cos(Rot)-Y*std::sin(Rot),X*std::sin(Rot)+Y*std::cos(Rot),-60.+Swell,
        SeaState*(1.46*std::sin(G)+.32*std::cos(A)),(Rot+Bow)/Rad,
        SeaState*(2.37*std::cos(G)+1.21*std::sin(A)),Kind==Tug?1.53:1.16};
}
inline FPosition FromAbove(FPlan R,int Lane,double T,double SeaState)
{
    const int Family=int(Paint(R.District,4)%2);
    const int Kind=Zeppelin+(Family+Lane)%2;
    const uint32_t H=Paint(R.District,30+Lane);
    const double Sign=((H>>2)&1u)?1.:-1.;
    const double Phase=double(H%629)*.01;
    const double W=Phase+Sign*T*(Kind==Glider?.024:.009);
    const double Radius=Kind==Glider?22800.:30200.;
    const double Up=Kind==Glider?7060.:9140.;
    const double Drift=2*W+.37*std::cos(T*.138);
    return {Kind,Radius*std::cos(W),Radius*std::sin(W),
        Up+SeaState*(114.*std::sin(T*.91+Phase)+610.*std::cos(Drift)),
        -SeaState*2.27*std::sin(Drift),(W+Sign*Pi*.5)/Rad,
        SeaState*Sign*(Kind==Glider?11.*std::cos(Drift)+4.:1.69*std::sin(T*.913)),Kind==Glider?.76:1.29};
}
}
