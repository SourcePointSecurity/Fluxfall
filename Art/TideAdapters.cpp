// Narrow native exercise for the actual two integration includes.
// It tests transforms and branch sequencing, not engine collision or rendering.
#include "TideMotion.h"
#include "TideDrawing.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
template<class T>using TFunctionRef=std::function<T>;
using TCHAR=char;
#define TEXT(x) x
using EPlay=SummitDuel::EPlay;
namespace FMath
{
inline float Max(float A,float B){return std::max(A,B);}
inline float Min(float A,float B){return std::min(A,B);}
inline float Abs(float A){return std::fabs(A);}
inline float FindDeltaAngleDegrees(float A,float B){return SummitDuel::Delta(B,A);}
inline float FixedTurn(float A,float B,float Step)
{
    return A+SummitDuel::Limit(FindDeltaAngleDegrees(A,B),-Step,Step);
}
}
static int Tests=0;
static void Test(bool Cond,int Line)
{
    ++Tests;
    if(Cond)return;
    std::fprintf(stderr,"Adapter invariant %d\n",Line);std::abort();
}
#define EXPECT(C) Test(bool(C),__LINE__)
constexpr double Degrees=.0174532925199433;
struct FRotator;
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector(double A=0,double B=0,double C=0):X(A),Y(B),Z(C){}
    FVector operator+(FVector V)const{return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V)const{return {X-V.X,Y-V.Y,Z-V.Z};}
    FVector operator*(double K)const{return {X*K,Y*K,Z*K};}
    double operator|(FVector A)const{return X*A.X+Y*A.Y+Z*A.Z;}
    FVector operator^(FVector A)const{return {Y*A.Z-Z*A.Y,Z*A.X-X*A.Z,X*A.Y-Y*A.X};}
    double SizeSquared2D()const{return X*X+Y*Y;}
    double Size2D()const{return std::sqrt(SizeSquared2D());}
    bool IsNearlyZero()const{return (*this|*this)<1.e-8;}
    FVector GetSafeNormal2D()const{return Size2D()>.01?FVector(X,Y,0)*(1./Size2D()):FVector();}
    FVector GetClampedToMaxSize2D(double M)const{return Size2D()<=M?*this:GetSafeNormal2D()*M+FVector(0,0,Z);}
    FRotator Rotation()const;
    static const FVector UpVector;
};
const FVector FVector::UpVector(0,0,1);
const FVector LiftAxis=FVector::UpVector;
struct FRotator
{
    double Yaw;
    FRotator(double,double A,double):Yaw(A){}
    FVector Vector()const{return {std::cos(Yaw*Degrees),std::sin(Yaw*Degrees),0};}
    FVector RotateVector(FVector P)const{return Vector()*P.X+(LiftAxis^Vector())*P.Y+LiftAxis*P.Z;}
};
FRotator FVector::Rotation()const{return {0,std::atan2(Y,X)/Degrees,0};}
struct FMock
{
    TideGarden::FClock Beat;
    FVector Center,Foot,Direction;
    int Pulse=0,Signals=0;
    bool Hit=false;
    float SignalAt=0;
};
struct AField
{
    FVector P;
    float Now=0;
    int Impacts=0,Voices[6]{},Rewards=0;
    bool Wall=false,Dodge=false;
    FVector GetActorLocation()const{return P+LiftAxis*92;}
    void Flare(FVector,int,int,float,int,float){}
    void Particle(FVector,FVector,FVector,float,bool){}
};
struct FHostile
{
    FMock* CrownFight=nullptr;
    FVector Pos;
    float HP=900,Turn=0,Stun=0,Flash=0,Strike=0;
    int Type=33;
    SummitAct::FPose Rig;
    FVector At(double Z)const{return Pos+LiftAxis*Z;}
};
namespace SummitVisual
{
static FVector World(const FHostile& B,SummitAct::V P){return B.Pos+FRotator(0,B.Turn,0).RotateVector({P.X,P.Y,P.Z});}
static FVector Muzzle(const FHostile& B,int Slot){return World(B,B.Rig.Muzzle[Slot]);}
static FVector Target(const FHostile& B,int Slot){return World(B,B.Rig.Target[Slot]);}
static void Pose(AField& F,FHostile& B,float Dt,float Step)
{
    const auto& S=B.CrownFight->Beat;
    SummitAct::FState I;
    I.Kind=B.Type;I.Tell=S.Tell();I.Age=F.Now;I.Strike=B.Strike;
    I.Charge=S.Lit()?S.U():0;I.Open=S.Open();I.Broken=S.Broken;
    I.Step=F.Now*Step*.035f;I.Stride=std::min(1.f,Step/210.f);
    TideGarden::Animate(I,B.Rig,Dt);
}
}
static FVector Foot(AField& F){return F.P;}
static bool Clear(AField& F,FVector,FVector){return !F.Wall;}
static void Harm(AField& F,FHostile& B,float Power,FVector,bool Touch)
{
    if(!Touch||B.CrownFight->Hit||F.Wall||F.Dodge)return;
    EXPECT(Power>0);++F.Impacts;B.CrownFight->Hit=true;
}
static void Mark(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    A.Center=B.Pos;A.Direction=(F.P-B.Pos).GetSafeNormal2D();A.Foot=F.P;
}
static void Shards(AField&,FHostile&,FVector,int,float){}
static void Echo(AField& F,FHostile&,int Index,float){++F.Voices[Index];}
static int Hue(int Id){return Id;}
static void Mirror(FHostile&){}
static void Reveal(AField& F,FHostile&){++F.Rewards;}
namespace Detail
{
static const FVector Up=FVector::UpVector;
#include "TideCombat.inl"
}
#include "TideTell.inl"
static const FVector Wards[]={{0,-5500,0},{4920,4890,512},{-5210,4610,1024}};
static void Encounter(int Zone,int Hard,int Turn,int Yaw,int Mode,int Rate)
{
    AField F;FHostile B;FMock A;
    B.CrownFight=&A;B.Type+=Zone;B.Pos=Wards[Zone];
    auto& S=A.Beat;
    S.Start(Zone,Hard);S.Turn=Turn;
    const auto Facing=FRotator(0,Yaw,0).Vector();
    F.P=B.Pos+Facing*1900;
    Mark(F,B);
    const float Dt=1.f/Rate;
    bool Cut=false,Marked=false,Shot=false,Warning=false;
    int Kind=0;
    FVector Fixed;
    for(int N=0;N<=Rate*13;++N)
    {
        F.Now=N*Dt;
        Detail::TideStep(F,B,Dt);
        EXPECT((B.Pos-Wards[Zone]).IsNearlyZero());
        EXPECT(*GardenInk::Guidance(B));
        int Lines=0;
        GardenInk::Draw(B,[&](FVector Start,FVector End,int Ink,double Thickness)
        {
            EXPECT(std::isfinite((Start|End))&&Thickness>0&&Ink>=0&&Ink<5);
            ++Lines;
        });
        EXPECT(Lines<=80);
        if(S.Lit()&&S.U()>.31f&&!Marked)
        {
            Marked=true;Kind=S.Move;
            EXPECT(Lines>0);
            Fixed=A.Foot;
            if(Mode==1)F.Wall=true;
            if(Mode==2)F.Dodge=true;
            if(Mode==3)F.P=F.P+LiftAxis*510;
            if(Mode==4)F.P=F.P+(LiftAxis^Facing)*860.;
            if(Mode==5)
            {
                if(S.Lit()&1)EXPECT(S.Cut(1));
                if(S.Lit()&2)EXPECT(S.Cut(2));
                Cut=true;
            }
        }
        if(Marked)
        {
            EXPECT((A.Foot-Fixed).IsNearlyZero());
            Warning|=Lines>0;
            Shot|=bool(S.Live());
            if(S.Play==EPlay::Open||S.Play==EPlay::Roam)break;
        }
    }
    EXPECT(Marked&&A.Signals==1&&F.Voices[Kind==4?3:1]==1);
    EXPECT(Warning&&Shot!=Cut);
    EXPECT(F.Impacts==(Mode==0?1:0));
    EXPECT(F.Voices[2]==(Cut?0:1));
    EXPECT(F.Rewards==(!Cut&&Kind==4?1:0));
    EXPECT(A.Beat.Stops==(Cut?1:0));
}
int main()
{
    int N=0;
    for(int Zone=0;Zone<3;++Zone)for(int Hard:{0,2})
    for(int Turn=0;Turn<8;++Turn)for(int Yaw:{-179,-111,0,63,179})
    for(int Mode=0;Mode<6;++Mode)for(int Rate:{20,47,120})
    {
        Encounter(Zone,Hard,Turn,Yaw,Mode,Rate);++N;
    }
    std::fprintf(stderr,"Native adapter PASS / %d ward sequences / %d assertions\n",N,Tests);
    for(int Zone=0;Zone<3;++Zone)for(int Move=1;Move<=4;++Move)for(int Broken:{0,1})
    {
        TideGarden::FClock D;
        D.Start(Zone,2);D.Turn=4;D.Move=Move;
        D.Set(EPlay::Tell,TideGarden::ChargeTime(D));D.Left*=.2f;
        if(Broken&&!D.Cut(1))continue;
        TideGarden::Draw(D,1360,0,{105,-151,188},{105,151,188},
            [&](TideGarden::V A,TideGarden::V B,int Ink,float Width)
            {
                std::printf("%d %d %d %g %g %g %g %g %g %d %g\n",Zone,Move,Broken,A.X,A.Y,A.Z,B.X,B.Y,B.Z,Ink,Width);
            });
    }
}
