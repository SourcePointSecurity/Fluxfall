#pragma once
#include "VaultMotion.h"

// Presentation only, shared by runtime and the single-worker gallery probe.
// World positions are cm. Local spin around the positive X hinge in UE roll.
namespace VaultPlan::Skywork
{
constexpr int Slots=9;
struct FStudy
{
    double X,Y,AimX,AimY,AimZ;
};
// Grounded galleries, evaluated against the same clearance grid as the doors.
constexpr FStudy Gallery[]={
    {1620,610,4010,260,1540},
    {1880,1100,4140,0,1600},
    {3310,-7090,6730,-3140,1680},
    {1490,-998,4110,-1600,1345},
    {2020,-3950,4200,-3540,1650},
    {2350,-1100,4120,-3330,1420},
    {2800,-70,6900,-1050,1590},
    {4030,155,6900,962,2050},
    {5420,212,6900,1290,2120}
};
struct FPose
{
    double X=0.,Y=0.,Z=0.,Yaw=180.,Roll=0.,Scale=1.;
};
struct FRun
{
    int Theme=0,Chamber=0;
    double X=0.,Y=0.,Clock=0.;
    FPose Parts[Slots]{};
    int Count()const{return Theme?9:7;}
    void Tick(const FMotion& M,double Delta,bool Reduced)
    {
        const double Open=M.Gate(),Charge=M.Phase[0]+M.Phase[1]+M.Phase[2];
        Clock+=Delta*(Reduced?.31:1.);
        const double Start=Chamber*1.39;
        // The skyline is also a wayfinding cue. The gate seal indexes once
        // per link then settles, while the starting arch idles in reverse.
        // In the Countershaft, the return girder occupies the rear of the gatehouse.
        const double Port=Theme==1&&Chamber==2?-493.:-610.;
        Parts[0]={Port,0.,858.,0.};
        Parts[1]={Port+91.,0.,1129.,0.,-4.*Clock+Start*30.};
        Parts[2]={9130.,0.,858.};
        Parts[3]={9039.,0.,1129.,180.,24.*Charge+Open*22.};
        if(Theme==0)
        {
            Parts[4]={X,Y,1014.,180.,0.,2.5};
            Parts[5]={X,Y,2254.,180.,16.+Start*15.+5.8*Clock+Charge*12.+Open*15.};
            Parts[6]={X,Y,2254.,180.,-12.-14.1*Clock-Start*26.-Charge*18.-Open*12.};
        }
        else if(Theme==1)
        {
            Parts[4]={X,Y,1014.,180.,0.,2.};
            const double Drive=Clock*1.49+Start;
            const double Roller=Drive*14.+Charge*12.;
            Parts[5]={X-21.,Y-699.,1856.,180.,Roller};
            Parts[6]={X-21.,Y+699.,1856.,180.,-Roller+9.};
            const double Drop=.5+.5*std::cos(Drive);
            // Forging at the anvil, held open for extraction once complete.
            Parts[7]={X,Y,1014.+551.-(1.-Open)*247.*Drop*Drop};
            Parts[8]={6640.,1830.*std::cos(.235*Clock+Start+.59),2461.};
        }
        else
        {
            Parts[4]={6900.,0.,3490.,0.,0.,5.};
            const double Roll=10.*std::sin(Clock*1.43+Start)+Charge*3.;
            const double Yoke=1780.*std::sin(.176*Clock+Start-.74);
            Parts[5]={6900.,Yoke,2685.,90.,0.,1.25};
            Parts[6]={6575.,Yoke+12.,2709.,90.,-Roll};
            Parts[7]={7225.,Yoke+12.,2709.,90.,Roll};
            Parts[8]={6900.,Yoke-778.,2696.,90.+12.*std::sin(.92*Clock+Start+.74)};
        }
    }
};

// Bounded closed-form particle trajectories. The mote banks are confined to
// the working machinery rather than scrolling in front of the player's eyes.
struct FMote
{
    double X,Y,Z,DX,DY,DZ,Width,Length,Gain,Heat;
};
inline double Cycle(double U){return U-std::floor(U);}
inline FMote Sample(const FRun& R,int I,int N)
{
    const double T=R.Clock;
    const double A=Cycle(I*.75487766625+.103);
    const double B=Cycle(I*.569840291+.305);
    const double Side=(I%2)?1.:-1.;
    const double U=Cycle(double(I)/N+T*(R.Theme==1?.63+.17*A:.17+.066*A));
    const double Fade=U*(1.-U)*4.;
    if(R.Theme==0)
    {
        // Gilded flakes spiral up the far face beyond the orbiting mirrors.
        const double Angle=A*6.2831853+.56*T;
        const double Radius=478.+498.*B;
        const double H=std::sin(Angle),W=std::cos(Angle);
        return {R.X+Radius*W,R.Y+Radius*H,1345.+U*1630.,
            -H,W,.92,12.+B*11.,24.+A*19.,Fade*Fade*.44,A};
    }
    if(R.Theme==1)
    {
        // The spark curtain falls from a counterweight and curls inward.
        const double D=Side*(446.+A*429.-U*86.);
        return {R.X-132.-B*92.+A*33.*U,R.Y+D,1615.-467.*U*U-64.*U,
            .036*A,-.11*Side,-.3-U,6.+B*5.,14.+U*61.,Fade*.69,1.-U};
    }
    const double Angle=6.2831853*(B+U*.3);
    // Pressure bleed from two belly skids forming a short foaming wake.
    const FPose& Skiff=R.Parts[5];
    const double Height=Skiff.Z-341.-U*549.;
    const double W=std::sin(Angle),H=std::cos(Angle);
    return {Skiff.X+Side*(147.+U*(307.+99.*W)),Skiff.Y-115.-A*299.-U*183.,
        Height,.52*Side,-.41+.18*H,-1.,17.+11.*B,37.+33.*A,Fade*Fade*.48,B};
}
}
