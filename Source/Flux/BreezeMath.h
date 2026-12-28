#pragma once
#include "FathomField.h"

// The high forecast vane and the street-level disturbance share a wind
// clock. Camera cuts, shots and particle count do not change that clock.
namespace FluxDriftAir
{
struct FSeat
{
    FVector Base=FVector::ZeroVector;
    double Merit=1.e20;
    bool Present() const{return Merit<1.e19;}
};
struct FChoice
{
    FSeat Left,Right;
    template<class Hazard>
    void Inspect(const FluxAir::FCanopy& Sky,FVector Position,FVector Extent,Hazard Risk)
    {
        if(Extent.X<207.||Extent.Y<207.||Extent.Z>600.)return;
        const double Top=Position.Z+Extent.Z;
        if(Top<369.||Top>1330.)return;
        // Only points on the inward face of a broad solid. The reserved
        // footprint encloses both articulated swept bounds at any yaw.
        // Up to 116 cm of roof fascia can sleeve the fixed mounting foot.
        // The swept assembly begins above this entire envelope.
        for(int I=0;I<9;++I)
        {
            const FVector P(Position.X+(I%3-1.)*(Extent.X-204.),
                Position.Y+(I/3-1.)*(Extent.Y-204.),Top);
            const double R2=P.X*P.X+P.Y*P.Y;
            if(R2<1270.*1270.||R2>9280.*9280.||FMath::Abs(P.Y)<985.)continue;
            auto& Place=P.Y<0.?Left:Right;
            const double Merit=R2+(P.X<0.?28600000.:0.)+Top*810.;
            if(Place.Merit<=Merit||Sky.Ceiling(P,181.)>Top+117.||Risk(P))continue;
            Place.Base=P;Place.Merit=Merit;
        }
    }
};
struct FGesture
{
    double Pitch=0.,Yaw=0.,Roll=0.;
};
inline FGesture Swing(double T,int Climate,int N,double Air,double Near)
{
    const double Phase=T-.126*N;
    const double Gust=(.68*FMath::Sin(.96*Phase)+.32*FMath::Sin(2.31*Phase+.4*N))*FMath::Min(1.,Air);
    const double Flutter=FMath::Sin(4.7*Phase+.93*N);
    const double Side=(N&1)?1.:-1.;
    switch(Climate)
    {
        // Silver windsocks, coupled kiln vanes, alpine suspension flags,
        // articulated rain cups. The support pivots are never translated.
        case FluxAir::Pollen:return {7.+10.*Gust+2.*Flutter+12.*Near,10.*Gust,0.};
        case FluxAir::Copper:return {13.+11.*FMath::Sin(1.8*Phase)+18.*Near,0.,0.};
        case FluxAir::Rime:return {5.*Gust,0.,-Side*(9.+7.*Gust+8.*Near)+1.5*Flutter};
        default:return {0.,0.,-Side*(4.+3.8*Gust+7.*Near)};
    }
}
struct FClock
{
    double Elapsed=0.,Nearby=0.,Last=-1.;
    void Hold(){Last=-1.;}
    void Run(double T,double Strength)
    {
        // Stop the pose while aiming. Resume the held phase rather than
        // jumping the actuator to a different point in the wind cycle.
        if(Last>=0.&&T>=Last)
        {
            const double Dt=FMath::Min(.074,T-Last);
            Elapsed+=Dt;
            Nearby+=(Strength-Nearby)*(Dt/(.218+Dt));
        }
        Last=T;
    }
};
struct FWake
{
    struct FPrint
    {
        double Time=-10.;
        FVector Foot=FVector::ZeroVector,Axis=FVector::ZeroVector;
        double Strength=0.;
        uint32 Salt=0;
    };
    FPrint Bank[3];
    FVector Prior=FVector::ZeroVector;
    double Last=-10.,Run=0.;
    int Turn=0;
    void Clear()
    {
        for(auto& Stamp:Bank)Stamp.Time=-10.;
        Last=-10.;Run=0.;
    }
    void Update(const FluxAir::FPattern& Air,double T,FVector Feet,bool Ground)
    {
        const FVector Shift=Feet-Prior;
        Prior=Feet;
        const double Dt=T-Last;
        Last=T;
        const double Distance=FMath::Sqrt(Shift.X*Shift.X+Shift.Y*Shift.Y);
        if(Dt<=0.||Dt>.18||Distance>224.||T<0.){Clear();Last=T;return;}
        if(!Ground||FMath::Abs(Feet.Z)>6.||Distance<164.*Dt||
            Air.Sky.Ceiling(Feet,34.)>0){Run=0.;return;}
        Run+=Distance;
        const double Pace=100.+.13*FMath::Min(810.,Distance/Dt);
        if(Run<Pace)return;
        Run-=Pace;
        auto& Mark=Bank[Turn%3];
        const FVector Axis(Shift.X/Distance,Shift.Y/Distance,0.);
        const double Side=Turn%2?-17.:17.;
        Mark={T,FVector(Feet.X-Side*Axis.Y,Feet.Y+Side*Axis.X,0.),Axis,
            FluxAir::Unit(Distance/Dt/644.),FluxAir::Mix(Air.Salt^uint32(Turn))};
        Turn=(Turn+1)%1200000;
    }
    template<class Sink>
    int Emit(const FluxAir::FPattern& Air,double T,const FluxAir::FView& Cam,int Spare,double Level,Sink Output) const
    {
        using namespace FluxAir;
        if(Spare<=0||Level<=0.||Cam.Zoom>.18f)return 0;
        int Count=0;
        const int Zone=Air.Climate;
        const bool Wet=Zone==Downpour,Cold=Zone==Rime;
        for(const auto& Foot:Bank)
        {
            const double Age=T-Foot.Time;
            if(Age<0.||Age>.72)continue;
            const double Life=Age/.72;
            const double Fade=Level*Ramp((1.-Life)*1.59)*Ramp(Life*9.)*(.32+.68*Foot.Strength);
            for(int J=0;J<(Wet?4:8)&&Count<Spare;++J)
            {
                const uint32 Key=Mix(Foot.Salt+uint32(J*727));
                const double A=Draw(Key),B=Draw(Mix(Key)),Sign=J%2?-1.:1.;
                const double Adv=Age*(1.-.67*Age);
                const double Across=Sign*(13.+(202.+173.*A)*Adv);
                const double Along=(J<2?0.:J<4?215.:J<6?486.:1090.)*Adv;
                const FVector L(-Foot.Axis.Y,Foot.Axis.X,0.);
                const FVector Loc=Foot.Foot+Foot.Axis*Along+L*Across;
                const double W=Wet?13.+54.*Life:Cold?7.+10.*B:4.+9.*A;
                const double H=Cold?W*1.49:W;
                const double Ext=.5*FMath::Sqrt(W*W+H*H);
                const double Rise=Wet?2.63:Ext+4.+Age*(1.-Life)*(Zone==Copper?142.:300.)*(1.+B);
                const FVector P=Loc+FVector(0.,0.,Rise);
                const FVector D=P-Cam.Eye;
                const double R=FMath::Sqrt(D.X*D.X+D.Y*D.Y+D.Z*D.Z);
                if(R<134.||R>1010.)continue;
                const double Dir=(Cam.Forward.X*D.X+Cam.Forward.Y*D.Y+Cam.Forward.Z*D.Z)/R;
                if(Dir<.425)continue;
                const double Sight=FMath::Sqrt(FMath::Max(0.,1.-Dir*Dir))-Ext/R;
                const double Gain=.63*Fade*Ramp((Sight-.089)*5.)*Ramp((Dir-.425)*6.);
                if(Gain<=.014||Air.Sky.Ceiling(P,Ext)>0)continue;
                // Suppress the full swept rectangle, including contact, so
                // entering cover cannot leave a particle on the far side.
                const FVector Path=P-Foot.Foot;
                const double Margin=Ext+.5*FMath::Max(FMath::Abs(Path.X),FMath::Abs(Path.Y));
                if(Air.Sky.Ceiling(Foot.Foot+Path*.5,Margin)>0)continue;
                const FVector Vector=Foot.Axis*.4+L*Sign+FVector(0.,0.,.38-Life*.66);
                Output(FCard{P,Vector,W,H,Gain,(Zone==Copper?1.-Life:.16+.4*A),Wet});
                ++Count;
            }
        }
        return Count;
    }
};
}
