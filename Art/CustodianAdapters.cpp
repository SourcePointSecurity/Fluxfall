// Narrow native exercise for the actual two integration includes.
// It tests transforms and branch sequencing, not engine collision or rendering.
#include "CustodianMotion.h"
#include "CustodianDrawing.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
template<class T>using TFunctionRef=std::function<T>;
using TCHAR=char;
#define TEXT(x) x
using EPlay=SummitDuel::EPlay;
#define UE_LOG(...)
namespace FMath
{
inline float Clamp(float A,float B,float C){return std::clamp(A,B,C);}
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
    FVector GetSafeNormal()const{return IsNearlyZero()?FVector():(*this)*(1./std::sqrt(*this|*this));}
    FVector GetSafeNormal2D()const{return Size2D()>.01?FVector(X,Y,0)*(1./Size2D()):FVector();}
    FVector GetClampedToMaxSize2D(double M)const{return Size2D()<=M?*this:GetSafeNormal2D()*M+FVector(0,0,Z);}
    FVector GetClampedToMaxSize(double Limit)const{return (*this|*this)>Limit*Limit?GetSafeNormal()*Limit:*this;}
    static double Dist2D(FVector A,FVector B){return (B-A).Size2D();}
    static double DistSquared2D(FVector A,FVector B){return (B-A).SizeSquared2D();}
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
    SummitDuel::FClock Beat;
    FVector Center,Foot,Direction,Anchor,From,Dest;
    bool Passage=false,Atlas=false;
    int Pulse=0,Signals=0;
    bool Hit=false;
    float SignalAt=0;
};
struct FLinearColor{FLinearColor(double,double,double){}};
struct AField
{
    struct Floor{FVector OnFloor(FVector A){return A-LiftAxis*92;}}Nav;
    FVector Here;
    struct Profile { int Wave=17; } Save, *P=&Save;
    float Now=0;
    int Impacts=0,Voices[24]{},Rewards=0;
    struct Travel { bool Hard=false; bool Heroic()const{return Hard;} }Passage;
    bool Missing=false;int Binds=0;
    bool Wall=false,Dodge=false;
    FVector GetActorLocation()const{return Here+LiftAxis*92;}
    void Flare(FVector,FLinearColor,int,float,int,float){}
    AField* GetWorld(){return this;}
    void Particle(FVector,FVector,FVector,float,bool){}
};
struct FHostile
{
    FMock* CrownFight=nullptr;
    FVector Pos,Prev;
    float Max=900,Scale=0,Lift=0,Stride=0;
    float HP=900,Turn=0,Stun=0,Flash=0,Strike=0;
    int Type=33;
    SummitAct::FPose Rig;
    FVector At(double Z)const{return Pos+LiftAxis*Z;}
};
namespace SummitVisual
{
static bool Bind(AField& F,FHostile& B){++F.Binds;return !(B.CrownFight->Atlas&&F.Missing);}
static FVector World(const FHostile& B,SummitAct::V P){return B.Pos+FRotator(0,B.Turn,0).RotateVector({P.X,P.Y,P.Z});}
static FVector Muzzle(const FHostile& B,int Slot){return World(B,B.Rig.Muzzle[Slot]);}
static FVector Target(const FHostile& B,int Slot){return World(B,B.Rig.Target[Slot]);}
static void Pose(AField& F,FHostile& B,float Dt,float Step)
{
    const auto& S=B.CrownFight->Beat;
    SummitAct::FState I;
    I.Kind=B.Type;I.Tell=S.Tell();I.Age=F.Now;I.Strike=B.Strike;
    I.Charge=S.Lit()?S.U():0;I.Open=S.Open();I.Broken=S.Broken;
    I.Phase=S.Stage;I.Lit=S.Lit();I.Step=F.Now*Step*.035f;I.Stride=std::min(1.f,Step/210.f);
    CustodianRig::Move(I,B.Rig,Dt,S);
}
}
static FVector Foot(AField& F){return F.Here;}
static bool Clear(AField& F,FVector,FVector){return !F.Wall;}
static void Harm(AField& F,FHostile& B,float Power,FVector,bool Touch)
{
    if(!Touch||B.CrownFight->Hit||F.Wall||F.Dodge)return;
    EXPECT(Power>0);++F.Impacts;B.CrownFight->Hit=true;
}
static void Mark(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    A.Center=B.Pos;A.Direction=(F.Here-B.Pos).GetSafeNormal2D();A.Foot=F.Here;
}
static void Shards(AField&,FHostile&,FVector,int,float){}
static void FluxWorldSound(AField* F,int Index,FVector,float,float){EXPECT(Index>=664&&Index<=687);++F->Voices[Index-664];}

static void Mirror(FHostile&){}
static void Reveal(AField& F,FHostile&){++F.Rewards;}
static bool StepSafe(AField& F,FHostile& B,FVector Spot)
{
    if(F.Wall)return false;
    if(FVector::DistSquared2D(Spot,F.Here)<380.*380.&&FVector::Dist2D(Spot,F.Here)<FVector::Dist2D(B.Pos,F.Here))return false;
    B.Pos=Spot;
    return true;
}
static FLinearColor Hue(int){return {1.,1.,1.};}
namespace Detail
{
static const FVector Up=FVector::UpVector;
#include "CustodianCombat.inl"
}
#include "CustodianTell.inl"
static int MaxLines=0,Count=0,Hits=0;
static void Render(const FHostile& B)
{
    int Lines=0;
    PassageInk::Draw(B,[&](FVector P,FVector Q,int Tone,double Gauge){
        EXPECT(std::isfinite(P.X+P.Y+P.Z+Q.X+Q.Y+Q.Z));
        EXPECT(Tone>=0&&Tone<5&&Gauge>0);
        ++Lines;
    });
    EXPECT(Lines<=96);
    EXPECT(PassageInk::Guidance(B)[0]);
    MaxLines=std::max(MaxLines,Lines);
}
static void Room(int Zone,bool Hard,int Rate,int Approach,double Offset)
{
    AField F;FMock M;FHostile B;
    B.Type=33+Zone;B.CrownFight=&M;
    F.Passage.Hard=Hard;F.Missing=Approach==4;
    const FVector Floor={2520,-9980,Offset};B.Pos=Floor;
    F.Here=Floor+FVector(2210,-1700,0);
    Detail::PassageBegin(F,B);
    EXPECT(M.Passage&&M.Atlas!=F.Missing);
    EXPECT(F.Binds==(F.Missing?2:1));
    EXPECT(B.HP==B.Max&&B.Scale==1&&B.Max==900*Custodian::Health(17,Hard,Zone));
    EXPECT(F.Voices[8*Zone]==1&&M.Beat.Zone==Zone);
    auto& S=M.Beat;
    const float Dt=1.f/Rate;
    for(int Frame=0;Frame<Rate*66;++Frame){
        F.Now=Frame*Dt;
        if(Frame==22*Rate||Frame==44*Rate)EXPECT(S.Change(Frame==22*Rate?66.f:31.f,100.f));
        if(Approach==1&&S.Lit()){
            for(int P:{1,2})if(P&S.Lit())EXPECT(S.Cut(P));
        }
        F.Dodge=Approach==3;
        F.Wall=Approach==2&&S.Play!=EPlay::Roam;
        const int Before=F.Impacts;
        const bool Hold=S.Play==EPlay::Tell&&S.U()>=Custodian::Lock;
        const auto Marked=M.Foot;
        Detail::PassageStep(F,B,Dt);
        if(Hold)EXPECT(FVector::Dist2D(Marked,M.Foot)<.001);
        EXPECT(F.Impacts-Before<=1);
        EXPECT(FVector::Dist2D(B.Pos,Floor)<=862.1&&std::abs(B.Pos.Z-Offset)<.001);
        if(Approach==1||Approach==2||Approach==3)EXPECT(F.Impacts==0);
        if(Frame%(Rate/10)==0)Render(B);
    }
    EXPECT(S.Stage==2&&S.Changes==2&&M.Signals>=8);
    if(Approach==1)EXPECT(!S.Strikes&&S.Stops>=8);
    else {
        EXPECT(S.Strikes>=8);
        EXPECT(F.Impacts<=S.Strikes);
        if(Approach==0||Approach==4)EXPECT(F.Impacts>=S.Strikes-4);
    }
    for(int J=0;J<24;++J)if(J/8!=Zone)EXPECT(!F.Voices[J]);
    Hits+=F.Impacts;++Count;
}
int main()
{
    for(int Zone=0;Zone<3;++Zone)for(bool Hard:{false,true})
    for(int Rate:{20,30,60,144})for(int Approach=0;Approach<=4;++Approach)
    for(double Offset:{0.,512.,1024.})Room(Zone,Hard,Rate,Approach,Offset);
    std::printf("%d adapter rooms / %d accepted impacts / %d max strips / %d assertions\n",Count,Hits,MaxLines,Tests);
}
