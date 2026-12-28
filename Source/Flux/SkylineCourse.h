#pragma once
#include "NightglassMotion.h"
#include <cmath>

// World centimetres, actor-relative positions. The rig is stateless and never
// consumes a field seed. Positive local X points toward the centre of the yard.
namespace SkylineCourse
{
using NightglassMotion::Rad;
enum { Flagship,Port,Starboard,Shuttle,Convoy,Count };
constexpr double Scale=10.;
struct FPoint
{
    double X=0,Y=0,Z=0;
    FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
};
struct FPose
{
    FPoint P;
    double Yaw=0,Roll=0,Pitch=0;
    FPoint At(FPoint V)const
    {
        const double U=Rad*Roll,W=Rad*Pitch,A=Rad*Yaw;
        const double C=std::cos(U),S=std::sin(U);
        const double J=V.Y*C+V.Z*S,K=V.Z*C-V.Y*S;
        const double I=V.X*std::cos(W)-K*std::sin(W);
        return P+FPoint{(I*std::cos(A)-J*std::sin(A))*Scale,(J*std::cos(A)+I*std::sin(A))*Scale,
                        (V.X*std::sin(W)+K*std::cos(W))*Scale};
    }
};
struct FFrame { FPose Joint[Count]; };
inline FPose Local(const FPose& Hull,FPoint Centre,double Roll=0,double Twist=0,double Pitch=0)
{
    return {Hull.At(Centre),Hull.Yaw+Twist,Roll,Pitch};
}
inline FFrame Pose(int Climate,int Plan,int Mood,bool Shifted,double Seconds)
{
    FFrame Out{};
    if(Climate<0||Climate>=4)return Out;
    // Frame the eclipse from the opposite side. The rescue ship sits above
    // the lower ridge, rather than behind the high annular range.
    const double Side=Shifted?(NightglassMotion::Bearing(Climate,Plan,Mood,true)<0.?-1.:1.):
                              (Plan*173>6460?-1.:1.);
    constexpr double Radius[]={20100.,19500.,19700.,20700.};
    constexpr double Bearing[]={24.35,25.5,23.55,25.8};
    constexpr double Altitude[]={7490.,6980.,7290.,7950.};
    constexpr double Cant[]={6.,-6.,-10.,7.};
    const double Offset=Plan*.751+Mood*.541;
    const double T=Seconds*.082+Offset;
    // At Frostline's circular entrance the diagonal gate stay clips the hull.
    // Moor higher and nearer the halo, left of the large Guide card.
    const bool Arch=Climate==2&&Plan==16;
    const double A=Side*((Arch?18.7:Bearing[Climate]+.24*(Plan%4))+1.06*std::sin(T*.71));
    const double R=(Arch?20100.:Radius[Climate])+139.*std::sin(T*.61);
    const double Z=(Arch?8150.:Altitude[Climate])+89.*std::sin(T*1.12);
    const double Spin=Seconds*7.7+Offset*16.;
    auto& Body=Out.Joint[Flagship];
    Body={{R*std::cos(A*Rad),R*std::sin(A*Rad),Z},180.+A+Cant[Climate]+2.85*std::sin(.59*T)};
    auto& L=Out.Joint[Port];
    auto& H=Out.Joint[Starboard];
    auto& Runner=Out.Joint[Shuttle];
    if(!Climate)
    {
        // Tidewing. Fabric carriers reef their sail yards individually.
        L=Local(Body,{8,-76,1},-7.5+5.6*std::sin(1.7*T));
        H=Local(Body,{10,102,-4},-4.8+6.4*std::sin(1.7*T+.63));
        Runner=Local(Body,{89,6,-25},-Spin*1.9);
    }
    else if(Climate==1)
    {
        // Rookery. Wheel and swinging ore jib run on separate clocks.
        L=Local(Body,{80,-141,65},-Spin);
        H=Local(Body,{6,137,142},0.,26.*std::sin(.93*T));
        Runner=Local(Body,{84,136*std::sin(T*.94),-72});
    }
    else if(Climate==2)
    {
        // Lifeline. Twin counterrotating lift rotors. The extraction
        // cradle slides along twin vertical wires below the centre hatch.
        L=Local(Body,{76,-174,36},-Spin*2.4);
        H=Local(Body,{76,174,36},Spin*2.4+18.);
        Runner=Local(Body,{20,0,-91+18*std::sin(T*1.42)});
    }
    else
    {
        // Bellgarden. Two orbital islands counterbalance a rotating diadem.
        const double W=T*.85;
        L=Local(Body,{189.*std::sin(W),238.*std::cos(W),-28.+19*std::sin(W*2)},0.,W/Rad);
        H=Local(Body,{-189.*std::sin(W),-238.*std::cos(W),-28.-19*std::sin(W*2)},0.,180.+W/Rad);
        Runner=Local(Body,{0,0,82},0.,Spin*.55);
    }
    // A little packet formation runs in a shallower plane for binocular
    // separation from the parent craft. No wrap, jumps or alpha fades.
    const double Angle=Side*((Climate==3?38.6:36.)+5.1*std::sin(.99*T+.4));
    const double D=16450.+132.*std::sin(.65*T);
    Out.Joint[Convoy]={{D*std::cos(Angle*Rad),D*std::sin(Angle*Rad),Climate==2?
        4930.+91.*std::sin(T*2.23):(Climate==3?4400.:3660.)+187.*std::sin(T*2.23)},180.+Angle+8.*std::sin(T*.91),3.*std::sin(T)};
    return Out;
}
// Preserve all of Nightglass around the arena, including the terraces.
// Relocate only the three floating vessels if their forward berth is taken.
inline NightglassMotion::FFrame Route(int Climate,int Plan,int Mood,bool Shifted,double Time,bool Outboard)
{
    auto Frame=NightglassMotion::Pose(Climate,Plan,Mood,Shifted,Time);
    if(Outboard)
    {
        const double Delta=NightglassMotion::Bearing(Climate,Plan,Mood,Shifted)<0.?-110.:110.;
        const double C=std::cos(Delta*Rad),S=std::sin(Delta*Rad);
        for(int I=0;I<NightglassMotion::Terraces;++I)
        {
            auto& V=Frame.Part[I];
            const double X=V.X,Y=V.Y;
            V.X=X*C-Y*S;V.Y=X*S+Y*C;V.Yaw+=Delta;
            // The saddled front of the glacier gives way to high peaks outboard.
            // Raise only the little packet clear of the taller rear ridge.
            if(Climate==2&&I==NightglassMotion::Packet)V.Z+=2900.;
        }
    }
    return Frame;
}
}
