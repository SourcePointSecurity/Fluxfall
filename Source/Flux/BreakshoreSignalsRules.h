#pragma once
// Plain navigation and contact policy, also compiled by the standalone survey.
// All distances are centimetres. A candidate is optional. Failure retains the
// original enemy tell and attack without moving the player or consuming RNG.
namespace BreakshoreSignals
{
inline constexpr int Specter=17,Sapper=18;
inline constexpr float EchoTime=1.72f,FuseTime=1.32f;
inline constexpr double PadRadius=162.,SideRadius=181.,SalvoRadius=215.;
inline constexpr int Attempts=6;
#if !defined(UE_BUILD_SHIPPING) || !UE_BUILD_SHIPPING
namespace Samples
{
struct FRoute {int Seed,Wave,Plan;};
inline constexpr FRoute Routes[]={{807,4,420},{757,6,198},{1872,6,354}};
inline constexpr int Roll[]={58,37};
inline constexpr int Seat[]={7,105}; // 100 * surge + arrival in the existing deck.
}
#endif
constexpr bool Select(int Host,int Pattern,int Mode,int Wave,bool Natural,bool Rear,bool Busy)
{
    return Natural&&!Rear&&!Busy&&Mode>=0&&Mode<3&&Wave>=4&&
        (Host==Specter||Host==Sapper)&&Pattern>=0&&!(Pattern&1);
}
constexpr float Duration(int Host){return Host==Specter?EchoTime:FuseTime;}
constexpr int RingCount(int Host,bool Cut){return Host==Specter?2:Cut?1:3;}
constexpr float RingDelay(int Host,int Index){return Host==Specter?.98f:.91f+.21f*Index;}
constexpr float RingPower(int Host){return Host==Specter?11.f:16.f;}
constexpr float Recovery(int Host){return Host==Specter?2.3f:2.65f;}

inline FVector Right(FVector V){return FVector(-V.Y,V.X,0.);}
inline double Dot(FVector A,FVector B){return A.X*B.X+A.Y*B.Y;}
inline bool CloseLayer(FVector A,FVector B,double Allowance)
{
    return A.Z>=B.Z-Allowance&&A.Z<=B.Z+Allowance;
}
inline bool Touch(FVector From,FVector To,FVector Pad)
{
    // Catch the fastest dashes at low refresh rates. A respawn or transport
    // cannot trigger a counter by crossing the pad in an unrelated district.
    const auto Delta=To-From;
    const double D=Dot(Delta,Delta);
    const double Along=D>1.e-6&&D<=520.*520.?Dot(Pad-From,Delta)/D:1.;
    const auto Hit=From+Delta*(Along<0.?0.:Along>1.?1.:Along);
    return CloseLayer(Hit,Pad,92.)&&FVector::DistSquared2D(Hit,Pad)<=PadRadius*PadRadius;
}
struct FPlan
{
    FVector Origin{},Axis{},Pad{},Exit{},Ring[3]{};
    int Host=0,Choice=0;
    bool Blink()const{return Host==Specter;}
    int Count(bool Cut=false)const{return RingCount(Host,Cut);}
    double Radius()const{return Blink()?SideRadius:SalvoRadius;}
};

// Test the same floor, reach and side choices for the live world and the
// independent survey. No curved paths, vaults, jumps or skills are required.
// Paths to the pad and the advertised way out stay on one level. In the game
// the selected plan must also pass physical sweeps against the actual scene.
template<class CanStand,class CanWalk>
bool Choose(int Host,int Preferred,FVector Here,FVector Enemy,FVector Velocity,
            CanStand Stand,CanWalk Walk,FPlan& Out)
{
    if((Host!=Specter&&Host!=Sapper)||FVector::DistSquared2D(Enemy,Here)<780.*780.||!Stand(Here))return false;
    const FVector Forward=(Enemy-Here).GetSafeNormal2D();
    const FVector Course=Dot(Velocity,Velocity)>=140.*140.?Velocity.GetSafeNormal2D():Forward;
    const double Sign=Preferred<0?-1.:1.;
    for(int K=0;K<Attempts;++K)
    {
        FPlan P;
        P.Origin=Here;P.Host=Host;P.Choice=K;
        const double Side=(K&1)?-Sign:Sign;
        if(P.Blink()){
            // Keep the contestable pad forward of the two decoys, visible
            // to someone aiming at the flier. The narrowest fallback works
            // even on the near side of a left or right bend.
            const double Depth=K<2?380.:K<4?344.:398.;
            const double Turn=K<2?272.:K<4?207.:165.;
            P.Axis=Forward;
            P.Pad=Here+Forward*Depth+Right(Forward)*(Side*Turn);
            P.Ring[0]=Here+Right(Forward)*450.;
            P.Ring[1]=Here-Right(Forward)*450.;
            P.Exit=Here-Forward*239.+Right(Forward)*(Side*284.);
            if(!Walk(Here,P.Pad)||!Stand(P.Ring[0])||!Stand(P.Ring[1]))continue;
        }else{
            P.Axis=K<2?Course:K<4?Right(Course):(Course+Right(Course)*Sign).GetSafeNormal2D();
            // Even a stationary target gets distinct, non-overlapping rings.
            // Lock their positions now. A sidestep cannot retarget the salvo.
            P.Ring[0]=Here;
            P.Ring[1]=Here+P.Axis*506.;
            P.Ring[2]=Here-P.Axis*506.;
            P.Exit=Here+Right(P.Axis)*(Side*354.);
            if(!Walk(Here,P.Ring[1])||!Walk(Here,P.Ring[2]))continue;
        }
        if(!Walk(Here,P.Exit))continue;
        Out=P;
        return true;
    }
    return false;
}

inline bool Flat(const FFluxNav& Nav,FVector Foot)
{
    return Nav.Connected(Foot)&&CloseLayer(Nav.OnFloor(Foot),Foot,2.);
}
inline bool Passage(const FFluxNav& Nav,FVector From,FVector To)
{
    if(!Flat(Nav,To)||!FBreadcrumbPath::Straight(Nav,From,To))return false;
    // Straight validates the grid including layer seams. A graphic would
    // float on a shallow ramp, so reject that case even when traversable.
    if(Nav.Spans.Num())for(int K=1;K<16;++K)
        if(!CloseLayer(Nav.OnFloor(From+(To-From)*(double(K)/16.)),From,2.))return false;
    return true;
}
inline bool Survey(const FFluxNav& Nav,int Host,int Preferred,FVector Here,
                   FVector Enemy,FVector Velocity,FPlan& Out)
{
    auto Spot=[&](FVector P){return Flat(Nav,P);};
    auto Lane=[&](FVector A,FVector B){return Passage(Nav,A,B);};
    return Choose(Host,Preferred,Here,Enemy,Velocity,Spot,Lane,Out);
}
}
