#include "GlassMarshal.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/AudioComponent.h"
#include "StormWarden.h"
#include "Engine/World.h"

namespace FluxContact {bool Path(AField*,FVector,FVector);bool GroundPath(AField*,FVector,FVector);}
namespace GlassMarshal
{
using ConvoyGiants::FRig;
namespace Surveyor
{
bool Sight(AField& F,const FHostile& B,const FVector& Floor)
{
    return FluxContact::Path(&F,B.At(110),Floor+FVector(0,0,69))&&
           FluxContact::Path(&F,Floor+FVector(0,0,69),Floor+FVector(0,0,16));
}
void Set(AField& F,FHostile& B,int Slot)
{
    auto& R=*B.Giant;
    auto& L=R.Lanes[Slot];
    B.Lock=F.GetActorLocation();
    L.Floor=F.Nav.OnFloor(B.Lock);
    L.Mark.Radius=Radius(R.Survey.Phase,false);
    L.Mark.Delay=Delay(false,Slot);
    L.Present=Sight(F,B,L.Floor)&&FluxContact::Path(&F,B.Lock,L.Floor+FVector(0,0,28));
    if(L.Present&&F.OutputCab.Applied.Flash>25){
        const auto From=Sample(B,10).Center;
        if(FluxContact::Path(&F,From,B.Lock))
            F.TraceLight(From,From+(B.Lock-From)*.56,0,1.37f,.14f);
    }
}
void Credit(AField& F,FRig& R)
{
    R.Drive.Mask|=R.Survey.Credit();
    F.Opening.Giants.Mask=R.Drive.Mask;
}
void Expose(AField& F,FHostile& B)
{
    B.Giant->Drive.Exposed=Exposure;
    B.Attack=Exposure+.42f;
    const auto Heart=Sample(B,3).Center;
    if(F.OutputCab.Applied.Flash>25)F.Burst(Heart,9,true);
    F.Flare(Heart,FLinearColor(.14f,2.3f,.76f),80,.29f,1);
    FluxWorldSound(F.GetWorld(),1221,Heart,.64f,3750);
}
}
void Begin(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& S=R.Survey;
    Reset(R);
    S.Begin(F.Opening.Giants.Lane,R.Drive.WindPhase);
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Warning(S.Program,S.Phase));
    B.Lock=F.GetActorLocation();R.Frame=(B.Lock-B.Pos).GetSafeNormal2D();
    if(R.Frame.IsNearlyZero())R.Frame=FRotator(0,B.Turn,0).Vector();
    if(S.Floor()){Surveyor::Set(F,B,0);Display(R);}
    const auto Lens=Sample(B,3).Center;
    B.WarningVoice=FluxWorldSound(F.GetWorld(),1217,Lens,.69f,3780);
    F.Flare(Lens,FLinearColor(2.37f,1.23f,.08f),55,.26f,0);
}
void Advance(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& S=R.Survey;
    if(!S.Ready(B.WindMax-B.Wind))return;
    Surveyor::Set(F,B,1);
    auto& A=R.Lanes[0];auto& C=R.Lanes[1];
    const bool Close=Aligned(FVector::DistSquared2D(A.Floor,C.Floor),A.Floor.Z-C.Floor.Z);
    const bool Both=A.Present&&C.Present&&Surveyor::Sight(F,B,A.Floor);
    const bool Fold=S.Capture(Both,Close&&FluxContact::GroundPath(&F,A.Floor,C.Floor));
    if(Fold){
        A.Present=C.Present=false;
        auto& L=R.Lanes[2];L.Present=true;L.Floor=C.Floor;
        L.Mark.Radius=Radius(S.Phase,true);L.Mark.Delay=Delay(true,2);
        Surveyor::Credit(F,R);
        FluxWorldSound(F.GetWorld(),1219,L.Floor+FVector(0,0,44),.49f,2510);
    }
    Display(R);
    FluxWorldSound(F.GetWorld(),1218,Sample(B,3).Center,.64f,3510);
}
void Release(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& S=R.Survey;
    if(!R.Drive.End())return;
    StormWarden::Silence(B);
    bool Launched=false;
    for(int I=0;I<Plates;++I){
        const auto& L=R.Lanes[I];
        if(!L.Present||!Surveyor::Sight(F,B,L.Floor))continue;
        const auto At=L.Floor+FVector(0,0,35);
        F.Zone(At,L.Mark.Radius,20+S.Phase*2,L.Mark.Delay);
        F.Zones.Last().Element=Sunforge::EMark::Storm;
        const auto From=Sample(B,10).Center;
        if(F.OutputCab.Applied.Flash>25&&FluxContact::Path(&F,From,At))F.Pyro.Arc(F,From,At,.67f,true);
        ++R.Zones;Launched=true;
    }
    if(S.Lens()&&!S.Cut){
        const int Before=S.Shots;
        for(int I:{2,3,10}){
            if(I==10&&S.Phase==0)continue;
            const auto From=Sample(B,I).Center;
            if(!FluxContact::Path(&F,B.At(108),From)||!FluxContact::Path(&F,From,B.Lock))continue;
            F.Bolt(From,B.Lock,I==10?880:1120,I==10?10:14);
            ++S.Shots;
        }
        if(S.Shots>Before){++S.Volleys;Launched=true;}
    }
    Reset(R);
    B.Wind=B.Readiness=0;B.Lane=-B.Lane;
    B.Attack=Launched?Cool(S.Phase):1.35f;
    if(Launched){
        ++B.Pattern;B.Strike=.68f;
        FluxWorldSound(F.GetWorld(),1220,Sample(B,10).Center,.62f,3540);
    }
    if(S.Folded||S.Cut)Surveyor::Expose(F,B);
}
float Hit(AField& F,FHostile& B,float Damage,bool Critical,bool Primed)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& S=R.Survey;
    if(D.Exposed>0)return Damage*Increased;
    if(!D.Live||Damage>=B.HP||!S.Impact(Damage/B.Max,Critical,Primed))return Damage;
    ++D.Interrupted;
    Surveyor::Credit(F,R);
    const auto At=Sample(B,3).Center;
    FluxWorldSound(F.GetWorld(),1219,At,.67f,3570);
    if(F.OutputCab.Applied.Flash>25)F.Burst(At,8,true);
    // The last program combines both tells. Cracking the lens cuts the
    // crossfire only. The existing floor warning must still be honored.
    if(!S.Floor()){
        D.Live=false;
        B.Wind=B.Readiness=0;B.Door.Aiming=false;
        B.Stun=FMath::Max(B.Stun,.48f);
        StormWarden::Silence(B);Reset(R);
        Surveyor::Expose(F,B);
    }
    return Damage;
}
FString Prompt(const FHostile& B)
{
    const auto& R=*B.Giant;const auto& D=R.Drive;const auto& S=R.Survey;
    if(D.Exposed>0)return TEXT("LENS OPEN  /  +36%");
    if(D.Live){
        if(S.Floor()&&S.Locks==1)return R.Lanes[0].Present?TEXT("HOLD FOR SECOND LOCK"):TEXT("DODGE SECOND MARK");
        if(S.ShutterOpen()){
            if(S.Floor())return S.Folded?TEXT("STACKED  /  MOVE + HIT LENS"):TEXT("SPLIT  /  MOVE + HIT LENS");
            return TEXT("HIT LIT LENS OR DODGE");
        }
        return S.Folded?TEXT("STACKED  /  MOVE NOW"):TEXT("MOVE OFF THE MARKS");
    }
    return D.Mask==3?TEXT("BOTH COUNTERS  /  BONUS"):D.Mask==2?TEXT("STACK MARKS FOR BONUS"):
           D.Mask==1?TEXT("CUT LENS FOR BONUS"):TEXT("STACK MARKS  /  CUT LENS");
}
}
