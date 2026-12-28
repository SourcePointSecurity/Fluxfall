// Narrow native exercise for the actual two integration includes.
// It tests transforms and branch sequencing, not engine collision or rendering.
#include "OpalMotion.h"
#include "OpalScore.h"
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
    FVector GetSafeNormal()const{return IsNearlyZero()?FVector():(*this)*(1./std::sqrt(*this|*this));}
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
    OpalScore::FClock Beat;
    FVector Center,Foot,Direction;
    int Pulse=0,Signals=0;
    bool Hit=false;
    float SignalAt=0;
};
struct FLinearColor{FLinearColor(double,double,double){}};
struct AField
{
    struct Floor{FVector OnFloor(FVector A){return A-LiftAxis*92;}}Nav;
    FVector P;
    float Now=0;
    int Impacts=0,Voices[12]{},Rewards=0;
    bool Wall=false,Dodge=false;
    FVector GetActorLocation()const{return P+LiftAxis*92;}
    void Flare(FVector,FLinearColor,int,float,int,float){}
    AField* GetWorld(){return this;}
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
    I.Phase=S.Stage;I.Lit=S.Lit()|(B.Strike>0?S.Live():0);I.Step=F.Now*Step*.035f;I.Stride=std::min(1.f,Step/210.f);
    OpalAct::Conduct(I,B.Rig,Dt);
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
static void FluxWorldSound(AField* F,int Index,FVector,float,float){EXPECT(Index>=616&&Index<=627);++F->Voices[Index-616];}

static void Mirror(FHostile&){}
static void Reveal(AField& F,FHostile&){++F.Rewards;}
namespace Detail
{
static const FVector Up=FVector::UpVector;
#include "OpalCombat.inl"
}
#include "OpalTell.inl"
static int MaxLines=0;
static void Encounter(int Stage,int Hard,int Turn,int Yaw,int Mode,int Rate)
{
    AField F;FHostile B;FMock A;
    const FVector Center(-5120,5120,1024);
    B.CrownFight=&A;B.Type=35;B.Pos=Center;
    auto& S=A.Beat;
    S.Start(2,Hard);S.Stage=Stage;S.Turn=Turn;
    const auto Facing=FRotator(0,Yaw,0).Vector();
    F.P=B.Pos+Facing*1360;
    Mark(F,B);
    const float Dt=1.f/Rate;
    bool Cut=false,Marked=false,Shot=false,Warning=false;
    int Kind=0;
    FVector Fixed;
    for(int N=0;N<=Rate*13;++N)
    {
        F.Now=N*Dt;
        Detail::ChoirStep(F,B,Dt);
        EXPECT((B.Pos-Center).IsNearlyZero());
        EXPECT(*OpalInk::Guidance(B));
        int Lines=0;
        OpalInk::Draw(B,[&](FVector Start,FVector End,int Ink,double Thickness)
        {
            EXPECT(std::isfinite((Start|End))&&Thickness>0&&Ink>=0&&Ink<5);
            ++Lines;
        });
        MaxLines=std::max(MaxLines,Lines);
        EXPECT(Lines<=84);
        if(S.Lit()&&S.U()>.31f&&!Marked)
        {
            Marked=true;Kind=S.Move;
            EXPECT(Lines>0);
            Fixed=A.Foot;
            if(Mode==1)F.Wall=true;
            if(Mode==2)F.Dodge=true;
            if(Mode==3)F.P=F.P+LiftAxis*510;
            if(Mode==4)F.P=F.P+(LiftAxis^Facing)*1070.;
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
            Warning|=Lines>0; Shot|=bool(S.Live());
            if(S.Play==EPlay::Open||S.Play==EPlay::Roam)break;
        }
    }
    EXPECT(Marked&&A.Signals==1&&F.Voices[Kind==4?3:Kind==3?2:1]==1);
    EXPECT(Warning&&Shot!=Cut);
    EXPECT(F.Impacts==(Mode==0?1+Stage-int(Kind==4&&Stage>0):0));
    EXPECT(F.Voices[Kind==4?6:Kind==3?5:4]==(Cut?0:Stage+1));
    EXPECT(F.Voices[11]==(Cut?0:Stage));
    EXPECT(F.Rewards==(!Cut&&Kind==4?1:0));
    EXPECT(A.Beat.Stops==(Cut?1:0));
}
static void Controller(int Phase,int Level,int Turn,int Rate,int Cut,int Sign)
{
    OpalScore::FClock C;
    C.Start(2,Level);C.Stage=Phase;C.Turn=Turn;
    const float Dt=1.f/Rate;
    float X=0,Y=0,Time=0;
    bool Begun=false;
    for(int N=0;N<Rate*14;++N)
    {
        const int Event=OpalScore::Advance(C,Dt,true);
        if(Event==SummitDuel::Raise)Begun=true;
        if(!Begun)continue;
        if(!C.Live()&&!C.Lit())return;
        if(C.Lit()&&C.U()>.46f&&C.CanCut(Cut)){EXPECT(C.Cut(Cut));if(C.Open()>0)return;}
        const int K=OpalScore::Showing(C);
        // From standstill after lock, steer at 305cm/s. For the diamond
        // walk diagonally out of BOTH orientations. For the shell respond
        // to the new blue hollow by steering back to the locked position.
        if((C.Lit()&&C.U()>=OpalScore::Track)||C.Live())Time+=Dt;
        const bool Return=C.Move==4&&K==1;
        if(Time>.3f&&(!K||C.Length-C.Left>OpalScore::Release(C,K-1)+OpalScore::Active+.30f))
        {
            const float Reach=Return?63.f:C.Move==3?214.f:221.f;
            const float Pace=305*Dt*(C.Move==3?.7071f:1.f);
            Y+=SummitDuel::Limit(Reach-Y,-Pace,Pace);X=C.Move==3?Y:0;
        }
        if(C.Live()&&C.Length-C.Left>=OpalScore::Release(C,K)&&C.Length-C.Left<=OpalScore::Release(C,K)+OpalScore::Active)
            EXPECT(OpalScore::Contact(C,K,{X,Y*Sign},0)==0);
    }
    EXPECT(false);
}
int main()
{
    int N=0,M=0;
    for(int Stage=0;Stage<3;++Stage)for(int Hard:{0,2})
    for(int Turn=0;Turn<6;++Turn)for(int Rate:{20,47,60,120,144})
    {
        for(int Yaw:{-179,-111,0,63,179})
        for(int Mode=0;Mode<6;++Mode)
        {
            Encounter(Stage,Hard,Turn,Yaw,Mode,Rate);++N;
        }
        for(int Cut=0;Cut<3;++Cut)for(int Sign:{-1,1}){Controller(Stage,Hard,Turn,Rate,Cut,Sign);++M;}
    }
    std::fprintf(stderr,"Native PASS / %d opera sequences / %d controller routes / %d assertions / peak %d strips\n",N,M,Tests,MaxLines);
    for(int K=0;K<3;++K)for(int Move:{1,3,4})for(int Broken:{0,1})
    {
        OpalScore::FClock C;
        C.Start(2,2);C.Stage=2;C.Move=Move;C.Broken=Broken;
        C.Set(EPlay::Cast,OpalScore::Release(C,2)+.48f);C.Left-=OpalScore::Release(C,K);
        OpalScore::Draw(C,[&](OpalScore::XY A,float H,OpalScore::XY B,float Z,int Ink,float Width)
        {
            std::printf("%d %d %d %g %g %g %g %g %g %d %g\n",Move==1?0:Move-2,K,Broken,A.X,A.Y,H,B.X,B.Y,Z,Ink,Width);
        });
    }
}
