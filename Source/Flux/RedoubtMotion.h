#pragma once
#include <algorithm>
#include <cmath>

// UE-independent pose solver. Positive pitch raises the X axis. All lengths
// use centimetres, all rotations use degrees. No persistent time integration.
namespace RedoubtMotion
{
constexpr int Capacity=10;
enum EDesign:int { Engine=0, Cannon=1, Coil=2, Lure=3, Station=4, Coffer=5 };
constexpr int Count(int Family)
{
    constexpr int Counts[6]={8,10,10,9,5,6};
    return Family>=0&&Family<6?Counts[Family]:0;
}
constexpr int Parent(int Family,int Index)
{
    constexpr int Bones[6][Capacity]={
        {-1,0,0,0,1,1,1,0},
        {-1,0,1,2,3,3,3,3,3,3},
        {-1,0,1,0,2,2,1,1,1,1},
        {-1,0,1,2,2,2,2,3,3},
        {-1,0,0,0,0},
        {-1,0,0,0,0,4}
    };
    return Bones[Family][Index];
}
constexpr bool Defense(int Family){return Family>=1&&Family<=3;}
constexpr int Grade(int Family,int Index)
{
    if(!Defense(Family)||Index==0)return 0;
    const int Second=Family==Cannon?5:6;
    if(Index<Second)return 1;
    return Index<7?2:3;
}
constexpr bool Shadow(int Family,int J)
{
    if(Family==Engine)return J==0||J==1||J==3;
    if(Family==Cannon)return J<=4;
    if(Family==Coil)return J<=1||J==4||J==5;
    if(Family==Lure)return J<=3;
    return J<=1;
}
struct FJoint
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
};
struct FTip
{
    int Bone=0;
    float X=0,Y=0,Z=0;
};
constexpr FTip Tip(int Family)
{
    constexpr FTip Tips[]={{3},{4,68},{3},{3,31},{2,0,0,12},{5}};
    return Family>=0&&Family<6?Tips[Family]:FTip{};
}
struct FPose
{
    FJoint Joint[Capacity]{};
    int Rank=0,Tint=0,Power=0;
};
inline float Unit(float V){return std::isfinite(V)?std::clamp(V,0.f,1.f):0;}
inline float Ease(float V){const float T=Unit(V);return T*T*(3-2*T);}
inline float Spin(float T,float Rate){return std::fmod(T*Rate,360.f);}
inline float Turn(float V){return std::isfinite(V)?std::remainder(V,360.f):0;}
inline void Place(FJoint& J,float Angle,float Radius,float H,float Pitch=0)
{
    constexpr float Deg=.01745329252f;
    J={std::cos(Angle*Deg)*Radius,std::sin(Angle*Deg)*Radius,H,Pitch,Angle};
}
inline FPose Pose(int Family,float Time,int GradeIn,float Pitch,float Yaw,float Fire,float Health,float Active)
{
    FPose Out;
    if(!Count(Family))return Out;
    const int Rank=Defense(Family)?std::clamp(GradeIn,0,3):1;
    const float T=std::isfinite(Time)?std::clamp(Time,-1.e7f,1.e7f):0.f;
    const float H=Unit(Health),K=Ease(Fire),A=Ease(Active);
    const float Facing=Turn(Yaw);
    const float Look=std::isfinite(Pitch)?std::clamp(Pitch,-42.f,72.f):0;
    const float Breath=std::sin(T*3.2f);
    const bool Service=Family==Station||Family==Coffer;
    const bool Down=!Service&&H<=0;
    const float Run=Rank&&!Down?A:0;
    const float Flash=Rank&&!Down?K:0;
    const float Hurt=Service?0.f:Ease((.44f-H)*3);
    Out.Rank=Rank;
    // 0 mint, 1 lemon, 2 cyan, 3 orchid, 4 amber, 5 red, 6 pale flash.
    Out.Tint=Rank==0||Down?4:Hurt>.4f?5:Flash>.4f?6:Family==Cannon?1:Family==Coil?2:
             Family==Lure?3:Family==Coffer&&!Run?4:0;
    const float Glow=Down?.29f:!Rank?.68f+.12f*Breath:
        .72f+Run*(.88f+.11f*Breath+.38f*Hurt*std::sin(13*T))+.19f*Rank+1.42f*Flash;
    Out.Power=int(Glow*9+.5f);
    auto* J=Out.Joint;
    switch(Family){
    case Engine:{
        const float Lift=220+18*Run+2.6f*Breath*Run-4*K;
        J[1]={0,0,Lift,0,Spin(T,12)};
        J[2]={0,0,294+12*Run+3.6f*std::sin(T*2.4f),0,Spin(T,-26)};
        J[3]={0,0,257+12*Run+6*Breath*Run-4*K,2*Hurt*Breath,Spin(T,36),4*Hurt*std::sin(T*10)};
        for(int S=0;S<3;++S)Place(J[4+S],float(S*120),102,2,11-4*Run+2*K+2*Breath*Run);
        J[7]={0,0,41,0,138.f-276*H};
        break;
    }
    case Cannon:
        J[2]={0,0,73,0,Facing};
        J[3]={0,0,63.6f,Look};
        J[4]={-8*Flash};
        for(int S=0;S<2;++S){
            const float D=S?1.f:-1.f;
            J[5+S]={-11,D*39,1,D*(Spin(T,23)+24*Flash)};
            J[7+S]={22-2*Flash,D*(24+3*Flash),3};
        }
        J[9]={-14,0,19+6*Run+2*Flash};
        break;
    case Coil:
        J[2]={0,0,72,0,Facing};
        J[3]={0,0,106,0,Spin(T,-31),0};
        for(int S=0;S<2;++S)
            Place(J[4+S],S?90.f:-90.f,43,0,-1-2*Run-4*Flash);
        J[6]={0,0,52+3*Run,0,Spin(T,38)};
        for(int S=0;S<3;++S)
            Place(J[7+S],Spin(T,-53)+S*120.f,18,155+4*Run+2*Breath,3-7*Run-11*Flash);
        break;
    case Lure:
        J[2]={0,0,109+9*Run+3*Breath*Run,0,Facing+4*Run*Breath,3*Run*std::sin(2.6f*T)};
        J[3]={0,0,37,Look*.19f+7*Flash,4*Breath,6*Flash};
        for(int S=0;S<2;++S){
            const float D=S?1.f:-1.f;
            J[4+S]={0,D*30,2,-27+25*Run+20*Flash+9*Run*std::sin(3*T+D),D*90};
            J[7+S]={1,17*D,11,38+22*Flash,D*(94+7*Breath)};
        }
        J[6]={-37,0,19,0,0,Spin(T,29)+43*Flash};
        break;
    case Station:
        J[1]={8,0,103,0,Spin(T,-27)};
        J[2]={6,0,117+12*A+3*Breath,0,Spin(T,33)};
        for(int S=0;S<2;++S)J[3+S]={28,S?33.f:-33.f,96+5*A-4*K,9*A};
        break;
    case Coffer:{
        const float Open=Ease((Unit(Active)-.17f)/.83f);
        const float Unlock=Ease(Unit(Active)*5);
        J[1]={-29,0,51,Open*89};
        for(int S=0;S<2;++S)J[2+S]={32,S?28.f:-28.f,40,-72*Unlock};
        J[4]={1.8f,0,20+31*Ease((Open-.37f)*1.59f)};
        J[5]={0,0,7+Ease((Open-.61f)*2.57f)*(23+2*Breath),0,Spin(T,27)};
        break;
    }
    }
    return Out;
}
}
