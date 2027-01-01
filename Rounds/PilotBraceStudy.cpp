// Run through PilotBraceStudy.py. It reads the production hand table.
#include "PilotBrace.h"
#include <cstdio>
#include <algorithm>
#include <cassert>
using namespace PilotBrace;

struct FGripPoint{V Rest;bool Pair,Upright;};
static constexpr FGripPoint Wrists[]={
#include "BraceWrist.inl"
};
struct FRow
{
    double Exit,Axis,Length,Width,Height,Tube,Shell,Top,Hold,Chin,Stop;
    double Heel,Side,Foot,Feed,Depth,Rear,Cheek,Pad,Rail,Face,Rise,Size;
    double FeedPitch,GripX,GripZ,GripPitch,GripScaleX,GripScaleY,GripScaleZ;
};
static constexpr FRow Table[]={
#include "WorkshopSeats.inl"
};
static_assert(sizeof(Table)/sizeof(FRow)==168 && sizeof(Wrists)/sizeof(FGripPoint)==168);

static double Peak=0.,LeftMin=50,RightMin=50,Off=0.,Move=0.,Finger=0.,PitchMin=500.;
static int Samples=0,Miss=0,OldMiss=0,Clipped=0;
static int Record=-1;
static FHold Pose(int I,FControls C)
{
    const auto& Seat=Table[I];
    const auto& Data=Wrists[I];
    const FContacts Grip{Data.Rest,{I==21?-7.15:-6.,4.,-9.},{Seat.Heel,Seat.Side,Seat.Foot},Data.Pair,Data.Upright};
    const Q Torso=Rot(-4.-9.*C.Tilt-16.*C.Duck+C.Pitch*.18,Turn(C),2.1*C.Sway);
    const FHold B=Hold(C,Grip,Torso);
    const double Left=Length(B.L-Torso.Transform({0,-27,-13}));
    const double Right=Length(B.R-Torso.Transform({0,27,-13}));
    LeftMin=std::min(LeftMin,Left);RightMin=std::min(RightMin,Right);
    Peak=std::max(Peak,std::max(Left,Right));
    if(Left>46.201||Right>46.201||Left<8.||Right<8.)
    {
        if(Miss++<3)std::printf("short %d pitch %g tilt %g duck %g aim %g reload %g tuck %g cast %g arm %.3f %.3f\n",I,C.Pitch,C.Tilt,C.Duck,C.Aim,C.Reload,C.Shield,C.Cast,Left,Right);
    }
    const V Pad{0.,0.,-8.7};
    if(C.Cast==0.)Finger=std::max(Finger,Length(B.L+B.Left.Transform(Pad)-B.Grip-B.Barrel.Transform(B.Front*Scale)));
    Finger=std::max(Finger,Length(B.R+B.Right.Transform(Pad)-B.Grip-B.Barrel.Transform(B.Back*Scale)));
    assert(std::isfinite(Left+Right+B.Draw+Finger));
    if(B.Draw>Move){Move=B.Draw;Record=I;}
    if(C.Shield==1.&&C.Pitch==0.&&C.Aim==0.&&C.Reload==0.)
    {
        const V Tip=B.Grip+B.Barrel.Transform({Seat.Exit*Scale,0.,Seat.Axis*Scale});
        PitchMin=std::min(PitchMin,Tip.Z);
        if(Tip.X>55.)++Clipped;
    }
    if(C.Cast==0.&&C.Reload==0.&&C.Shield==0.)
    {
        const Q Old=Rot(-4.-9.*C.Tilt-16.*C.Duck+C.Pitch*.18,-13.+4.*C.Sway,2.1*C.Sway);
        const double Ready=std::max(C.Aim,C.Kick),Rest=std::max(C.Duck,C.Run*(1.-Ready));
        Q TurnGun=Rot(Clamp(-55.,65.,C.Pitch*.9)-8.*(1.-Ready)-24.*Rest+4.*C.Kick,-6.*(1.-Ready)+1.8*C.Sway,5.*Rest);
        const V Before=Old.Transform({-1.,17.,-12.})+TurnGun.Transform(V{24.-3.7*C.Kick,0,5.5-6.*(1.-Ready)-7.*Rest}+V{std::min(19.,Seat.Exit*.48),-7.,-3.}*Scale);
        const double Beyond=Length(Before-Old.Transform({0,-27,-13}))-46.99;
        Off=std::max(Off,Beyond);OldMiss+=int(Beyond>.01);
    }
    ++Samples;
    return B;
}
int main()
{
    for(int I=0;I<168;++I)
    {
        for(double Pitch:{-75.,-52.,-20.,0.,18.,45.,75.})
        for(double Travel:{-1.,0.,1.})
        for(double Crouch:{0.,.5,1.})
        for(double Aim:{0.,1.})
        for(double Load:{0.,.08,.19,.24,.36,.46,.63,.76,.84,.91,1.})
        for(double Action:{0.,.5,1.})
        {
            FControls C{Pitch,Aim,Crouch,std::abs(Travel),Travel*(1.-.68*Aim),0.,Load,0.,0.,0.,Travel*(1.-Aim)};
            C.Kick=Action;C.Watch=Action;Pose(I,C);
            C.Kick=0.;C.Watch=0.;C.Cast=Action;Pose(I,C);
            C.Cast=0.;C.Shield=Action;Pose(I,C);
        }
    }
    double Speed=0.,Spin=0.;int Model=-1;
    for(int I=0;I<168;++I)
    for(int Hz:{24,30,45,60,120,240})
    {
        FHold Old{};
        for(int Step=0;Step<=Hz*6;++Step)
        {
            const double T=double(Step)/Hz;
            const double Run=Rise(.01,1.2,2.,T)+Rise(3.,4.22,5.99,T);
            const double Aim=Rise(.0,1.82,2.7,T)+Rise(4.4,5.,5.7,T);
            const double Cover=Rise(1.8,2.7,4.1,T);
            const double Kick=Rise(1.6,1.68,1.94,T)+Rise(4.86,4.92,5.1,T);
            const double Pitch=74.*std::sin(1.5*T+double(I%7));
            const double Load=Clamp(0.,1.,(T-2.3)/1.56);
            const double Spell=Rise(4.,4.19,4.49,T);
            FControls C{Pitch,Aim,Cover,Run,Run*std::sin(11.*T)*(1.-.68*Aim),Kick,Load,Spell,Aim,Cover,Run*std::sin(.7*T)};
            FHold Now=Pose(I,C);
            if(Step)
            {
                double Rate=std::max({Length(Now.L-Old.L),Length(Now.R-Old.R),Length(Now.Grip-Old.Grip)})*Hz;
                if(Rate>Speed){Speed=Rate;Model=I;}
                const Q D=Old.Left.Inv()*Now.Left;
                Spin=std::max(Spin,2.*std::acos(Clamp(0.,1.,std::abs(D.W)))*Hz);
            }
            Old=Now;
        }
    }
    std::printf("Sweeps through 24-240 Hz peak %.2f cm/s model %d, roll %.2f rad/s\n",Speed,Model,Spin);
    std::printf("World brace %d poses, %d misses, spans L=%.4f R=%.4f max=%.4f cm, tip Z=%.3f long=%d, pad error %.9f cm, draw %.3f on gun %d, prior gaps=%d up to %.3f cm\n",
        Samples,Miss,LeftMin,RightMin,Peak,PitchMin,Clipped,Finger,Move,Record,OldMiss,Off);
    return (Miss||Finger>1.e-6||OldMiss==0||Clipped||PitchMin<0.||Speed>1200.||Spin>40.)?1:0;
}
