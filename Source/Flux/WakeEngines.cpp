#include "WakeEngines.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "StormWarden.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"

namespace FluxContact {bool Path(AField*,FVector,FVector);bool GroundPath(AField*,FVector,FVector);}
namespace WakeEngines
{
using ConvoyGiants::FRig;
using ConvoyGiants::EKind;
namespace Rigging
{
FVector Up(double N){return FVector(0,0,N);}
bool Sight(AField& F,FVector A,FVector B){return FluxContact::Path(&F,A,B);}
bool Sweep(AField& F,FVector Start,FVector End,float Radius,FHitResult& H)
{
    return F.GetWorld()->SweepSingleByChannel(H,Start,End,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(Radius),FCollisionQueryParams(NAME_None,false,&F));
}
void Route(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& W=*R.Davit;
    const auto& D=R.Drive;
    const auto Side=FVector::CrossProduct(FVector::UpVector,R.Frame);
    const FVector Floor=F.Nav.OnFloor(B.Lock);
    for(auto& Lane:W.Routes)Lane={};
    if(W.Travel.Crane){
        // Centreline extends beyond the recorded position. A narrow
        // opening can shorten it, but can never push the endpoint through
        // the wall. The return arc will also be swept every frame.
        auto& L=W.Routes[0];
        const auto Start=B.Pos+R.Frame*(149.*R.Size.X)+Up(158.*R.Size.Z);
        const auto End=Floor+Up(91.)+R.Frame*283.;
        L.Origin=L.Point=Start;L.Destination=End;
        if(!Sight(F,B.At(98),Start))return;
        if(FVector::Dist2D(B.Pos,Floor)>156.&&!FluxContact::GroundPath(&F,B.Pos,Floor))return;
        FHitResult Hit;
        if(Sweep(F,Start,End,27.f,Hit)){
            if(Hit.bStartPenetrating||Hit.Time<.055f)return;
            L.Destination=Hit.Location+Hit.Normal*4.;
        }
        if(FVector::DistSquared2D(Start,L.Destination)<72.*72.)return;
        L.Bow=Side*D.Hands*Amplitude(D.WindPhase);
        L.Good=true;
        return;
    }
    for(int I=0;I<Count(false,D.WindPhase);++I){
        auto& L=W.Routes[I];
        const double Offset=D.Hands*Shift(D.WindPhase,I);
        const auto Aim=F.Nav.OnFloor(Floor+Side*Offset);
        L.Origin=L.Point=B.Pos+R.Frame*(98.*R.Size.X)+Side*(I==0?0.:I==1?53.:-53.)*R.Size.Y+Up(208.*R.Size.Z);
        L.Destination=Aim+Up(42.);
        const double Rise=FMath::Abs(Aim.Z-Floor.Z);
        if(Rise>67.||(!F.Nav.Walkable(Aim)&&I>0)||!Sight(F,B.At(119),L.Origin)||
           !FluxContact::GroundPath(&F,Floor,Aim)||!Sight(F,B.Lock,Aim+Up(55.)))continue;
        const auto Mid=.5*(L.Origin+L.Destination);
        const double Request=174.+39.*I;
        L.Rise=float(Request);
        FHitResult Hit;
        if(Sweep(F,Mid,Mid+Up(Request+18.),21.f,Hit)){
            if(Hit.bStartPenetrating)continue;
            L.Rise=FMath::Max(0.f,Hit.Distance-18.f);
        }
        L.Bow=Side*((I==1?-1.:1.)*D.Hands*(82.+D.WindPhase*47.));
        L.Good=true;
    }
}
void Finish(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    auto& T=W.Travel;
    if(!D.End())return;
    Reset(R);
    B.Wind=B.Readiness=0;B.Door.Aiming=false;B.Lane=-B.Lane;
    B.Strike=.48f;++B.Pattern;
    StormWarden::Silence(B);
    // A counter on any one shell earns one opening after all the seeds
    // from this clutch resolve. Additional counters still earn salvage.
    if(T.Stopped>0){
        D.Exposed=OpenTime;
        B.Attack=OpenTime+.39f;
        B.Stun=FMath::Max(B.Stun,.45f);
        const auto At=B.At(134);
        F.Flare(At,FLinearColor(.16f,2.48f,1.23f),89,.26f,2);
    }else B.Attack=Rest(T.Crane,D.WindPhase);
}
void Cut(AField& F,FHostile& B,FVector Point,bool Parried)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    ++W.Salvaged;++D.Interrupted;
    if(Parried)++W.Deflected;
    D.Mask=Credit(D.Mask);
    F.Opening.Giants.Mask=D.Mask;
    FluxWorldSound(F.GetWorld(),Note(W.Travel.Crane)+3,Point,.68f,3570);
    if(F.OutputCab.Applied.Flash>25){
        if(F.Tune[6]>.5f)F.Burst(Point,Parried?11:7,true);
        F.Flare(Point,FLinearColor(.19f,1.84f,1.43f),65,.19f,2);
    }
    if(!W.Travel.Live)Finish(F,B);
}
void Block(AField& F,FDavit& W,FRoute& L,int I,const FHitResult* Hit=nullptr)
{
    if(Hit&&!Hit->bStartPenetrating){
        L.Point=Hit->Location;
        if(F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f)
            FluxWorldImpact(F.GetWorld(),Hit->ImpactPoint,Hit->ImpactNormal,.8f);
    }
    W.Travel.Close(I,false);++W.Collisions;
}
void Touch(AField& F,FDavit& W,FRoute& Lane,bool Returning,FVector A,FVector B)
{
    bool& Spent=Returning?Lane.Returned:Lane.Spent;
    if(Spent||F.Dead||F.Clear||F.HP<=0)return;
    const auto View=F.GetActorLocation();
    const auto Now=FMath::ClosestPointOnSegment(View,A,B);
    if(FVector::DistSquared2D(View,Now)>83.*83.||FMath::Abs(View.Z-Now.Z)>118.||!Sight(F,Now,View))return;
    Spent=true;++W.Hits;
    F.TakeHit((Returning?18.f:22.f)+W.Travel.Stage*2.f,false,{ImpactCue::EKind::Pattern,A-B});
}
void Anchor(AField& F,FDavit& W,float Before)
{
    auto& T=W.Travel;auto& Route=W.Routes[0];
    if(!Route.Good){Block(F,W,Route,0);return;}
    if(!T.Available(0))return;
    // Divide long frames both at the turn and along the arc. The thin
    // cable is a warning. Only the swept weight can make contact.
    const float Until=FMath::Min(T.Time,T.Deadline());
    const int Steps=FMath::Clamp(FMath::CeilToInt((Until-Before)*45.f),1,110);
    const float Crank=T.Length+Linger;
    for(int K=1;K<=Steps;++K){
        const float At=FMath::Lerp(Before,Until,float(K)/Steps);
        const bool Returning=At>Crank;
        const double V=Returning?FMath::Clamp(double((At-Crank)/(T.Length*ReturnRatio)),0.,1.):
                                 FMath::Clamp(double(At/T.Length),0.,1.);
        const auto Aim=Returning?FMath::Lerp(Route.Destination,Route.Origin,V)+Route.Bow*(4.*V*(1.-V)):
                                 FMath::Lerp(Route.Origin,Route.Destination,V);
        const auto Past=Route.Point;
        FHitResult Hit;
        if(Sweep(F,Past,Aim,27.f,Hit)){
            if(!Hit.bStartPenetrating)Touch(F,W,Route,Returning,Past,Hit.Location);
            Block(F,W,Route,0,&Hit);return;
        }
        Route.Point=Aim;
        Touch(F,W,Route,Returning,Past,Aim);
    }
    if(T.Time>=T.Deadline()){
        ++W.Missed;
        T.Close(0,false);
    }
}
void Clutch(AField& F,FHostile& B,float Before)
{
    auto& R=*B.Giant;auto& W=*R.Davit;auto& T=W.Travel;
    for(int I=0;I<T.Total();++I){
        if(!T.Available(I))continue;
        auto& L=W.Routes[I];
        if(!L.Good){Block(F,W,L,I);continue;}
        if(I>0&&Before<T.Delay(I))FluxWorldSound(F.GetWorld(),1414,L.Origin,.43f,3210);
        const float Start=FMath::Max(T.Delay(I),Before);
        const float End=FMath::Min(T.Time,T.Delay(I)+T.Length);
        const int Steps=FMath::Clamp(FMath::CeilToInt((End-Start)*39.f),1,80);
        for(int K=1;K<=Steps;++K){
            const auto At=FMath::Lerp(Start,End,float(K)/Steps);
            const double V=FMath::Clamp(double((At-T.Delay(I))/T.Length),0.,1.);
            const auto Aim=FMath::Lerp(L.Origin,L.Destination,V)+(L.Bow+Up(L.Rise))*(4.*V*(1.-V));
            FHitResult Hit;
            if(Sweep(F,L.Point,Aim,20.f,Hit)){Block(F,W,L,I,&Hit);break;}
            L.Point=Aim;
        }
        if(!T.Available(I)||T.Progress(I)<1.f)continue;
        if(Sight(F,L.Destination,L.Destination-Up(30.))){
            F.Zone(L.Destination,Reach(T.Stage),18.f+T.Stage*2,ImpactDelay(T.Stage,I));
            F.Zones.Last().Element=Sunforge::EMark::Fire;
            ++R.Zones;
            if(F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f)
                F.Pyro.Fire(F,L.Destination,42.f,FVector::UpVector,false);
        }
        T.Close(I,false);++W.Missed;
    }
}
}
void Begin(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    Reset(R);
    W.Armed=true;W.Travel.Time=0;W.Travel.Target=-1;W.Travel.Pressure=0;
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Wait(W.Travel.Crane,D.WindPhase));
    B.Lock=F.GetActorLocation();
    R.Frame=(B.Lock-B.Pos).GetSafeNormal2D();
    if(R.Frame.IsNearlyZero())R.Frame=FRotator(0,B.Turn,0).Vector();
    Rigging::Route(F,B);
    const auto At=Sample(B,3).Center;
    B.WarningVoice=FluxWorldSound(F.GetWorld(),Note(W.Travel.Crane)+1,At,.66f,4020);
    if(F.OutputCab.Applied.Flash>25)F.Flare(At,FLinearColor(2.1f,1.4f,.15f),59,.22f,0);
}
void Release(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    if(!D.Live||!W.Armed||W.Travel.Live)return;
    StormWarden::Silence(B);
    B.Wind=B.Readiness=0;
    const float Distance=float(FVector::Dist(W.Routes[0].Origin,W.Routes[0].Destination));
    W.Travel.Fire(D.Kind==EKind::Chainwright,D.WindPhase,Distance);
    ++W.Launched;
    B.Strike=.61f;B.Attack=W.Travel.Deadline()+2.f;
    for(int I=0;I<W.Travel.Total();++I)if(W.Routes[I].Good)++W.Fired;
    FluxWorldSound(F.GetWorld(),Note(W.Travel.Crane)+2,B.At(160),.63f,4130);
}
void Advance(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    auto& T=W.Travel;
    if(!D.Live)return;
    if(!T.Live){
        if(B.Wind<=0||B.Stun>0||B.Disrupt>0){
            D.Live=false;Reset(R);StormWarden::Silence(B);
            B.Wind=B.Readiness=0;B.Door.Aiming=false;B.Attack=FMath::Max(1.13f,B.Attack);
        }
        return;
    }
    // A stun can cancel a windup. An anchor or seed that is already
    // airborne retains the same trajectory and counter opportunity.
    B.Attack=FMath::Max(B.Attack,2.04f);B.Readiness=0;
    const float Previous=T.Time;
    T.Advance(Dt);
    if(T.Crane)Rigging::Anchor(F,W,Previous);
    else Rigging::Clutch(F,B,Previous);
    if(!T.Live){Rigging::Finish(F,B);return;}
    W.Echo-=Dt;
    if(T.Target>=0&&W.Echo<=0&&F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f){
        const auto& Ray=W.Routes[T.Target];
        const auto Tint=T.Crane?FLinearColor(.27f,1.75f,2.f):FLinearColor(1.86f,.47f,.06f);
        F.Flare(Ray.Point,Tint,28,.13f,2);
        W.Echo=.128f;
    }
}
float Contact(AField& F,FHostile& B,float Amount,bool Critical,bool Primed)
{
    auto& R=*B.Giant;auto& T=R.Davit->Travel;
    if(R.Drive.Exposed>0)return Amount*Extra;
    if(!R.Drive.Live||!T.Available(T.Target)||Amount>=B.HP)return Amount;
    const auto& Lane=R.Davit->Routes[T.Target];
    if(!Lane.Good||!T.Tap(Amount/B.Max,Critical,Primed))return Amount;
    Rigging::Cut(F,B,Lane.Point,false);
    return Amount;
}
bool Deflect(AField& F,FVector Origin,FVector Aim,float ReachCM)
{
    const auto& V=F.Opening.Giants;
    if(V.Kind!=EKind::Chainwright||V.Down||F.Menu||F.Clear||F.Dead||F.HP<=0)return false;
    for(auto& B:F.Bots){
        if(!B.Giant||!B.Giant->Davit||!B.Giant->Drive.Live||B.HP<=0)continue;
        auto& W=*B.Giant->Davit;auto& T=W.Travel;
        if(!T.Crane||!T.Available(0)||!W.Routes[0].Good)continue;
        const auto Point=W.Routes[0].Point;
        const auto Vector=Point-Origin;
        const auto Direction=Vector.GetSafeNormal();
        if(!WithinParry(Vector.Size(),Direction|Aim,ReachCM)||!Rigging::Sight(F,Origin,Point)||
           F.Squad.PanelHit(Origin,Direction,float(Vector.Size()))>=0||!T.Close(0,true))continue;
        Rigging::Cut(F,B,Point,true);
        if(F.Tune[6]>.5f)F.Shock=FMath::Max(F.Shock,.24f);
        return true;
    }
    return false;
}
float Indicator(const FHostile& B)
{
    const auto& T=B.Giant->Davit->Travel;
    if(T.Live)return FMath::Clamp(1.f-T.Time/FMath::Max(.01f,T.Deadline()),0.f,1.f);
    return FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f);
}
FString Prompt(const FHostile& B)
{
    const auto& R=*B.Giant;const auto& S=*R.Davit;const auto& T=S.Travel;
    if(R.Drive.Exposed>0)return T.Crane?TEXT("CHAIN BROKEN  /  +37%"):TEXT("EMBER OUT  /  +37%");
    if(!R.Drive.Live)return S.Salvaged>=2?TEXT("BOTH COUNTERS  /  BONUS"):
            FString::Printf(TEXT("COUNTERS   %d/2"),S.Salvaged);
    if(T.Crane){
        if(!T.Live)return TEXT("STEP OFF THE CHAIN LINE");
        if(T.Time>T.Length)return TEXT("RETURNING  /  SHOOT OR PARRY");
        return TEXT("SHOOT THE ANCHOR OR PARRY");
    }
    if(!T.Live)return TEXT("WATCH THE FALLING SEEDS");
    if(T.Target<0)return TEXT("NEXT SEED INBOUND");
    return FString::Printf(TEXT("SHOOT LIT SEED   %d/%d"),T.Target+1,T.Total());
}
}
