#include "Keeper.h"
#include "KeeperClock.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

namespace BellKeeper
{
namespace Music
{
static void Play(AField& F,const FHostile& B,int Id,float Gain)
{
    FluxWorldSound(F.GetWorld(),Id,B.At(197),Gain,3900.f);
}
static void Mirror(FHostile& B)
{
    const auto& C=B.CrownFight->Beat;
    B.CrownPhase=C.Stage;
    B.CrownOpen=C.Open();B.CrownTimer=C.Left;
    B.CrownLit=C.Lit();B.CrownBroken=C.Broken;B.CrownTell=C.Tell();
    B.CrownTellTime=B.CrownLit?C.U():0.f;
    B.WindMax=B.CrownLit?C.Length:1.f;B.Wind=B.CrownLit?C.Left:0.f;
    B.Exposure=B.CrownOpen;B.Attack=C.Left;
}
static FVector Facing(const AField& F,const FHostile& B)
{
    const FVector V=(F.GetActorLocation()-B.Pos).GetSafeNormal2D();
    return V.IsNearlyZero()?FVector(-1,0,0):V;
}
static bool Clear(AField& F,FVector From,FVector To)
{
    return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static FVector Feet(AField& F)
{
    return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
static void Spray(AField& F,FVector At,int Count,float Speed)
{
    for(int J=0;J<Count;++J){
        const float A=6.28318531f*float(J)/Count;
        const FVector D(FMath::Cos(A),FMath::Sin(A),.16+.15*(J%4));
        F.Particle(At+D*26.,D*Speed,FVector(14+2*(J%5),2.9,3),.32f,true);
    }
}
static void Impact(AField& F,FHostile& B,double From,double To)
{
    auto& A=*B.CrownFight;
    const auto& C=A.Beat;
    if(!C.Live())return;
    const FVector D=A.Direction,R=FVector::UpVector^D;
    const FVector Relative=Feet(F)-A.Center;
    if(To>=A.SignalAt){
        A.SignalAt=float(To)+.07f;
        for(int I=0;I<12;++I){
            const double Angle=I*UE_DOUBLE_TWO_PI/12.;
            const FVector Out=D*FMath::Cos(Angle)+R*FMath::Sin(Angle);
            FVector Spot;
            if(C.Stage==0){
                const double Y=Gap(C.Turn)+(I<6?-1.:1.)*(Channel+65.*(1+I%6));
                if(!(C.Live()&(I<6?1:2)))continue;
                Spot=D*Sweep(To)+R*Y;
            }else if(C.Stage==1){
                if(!(C.Live()&((Out|R)<0.?1:2)))continue;
                Spot=Out*Crest(To);
            }else{
                if(To<.42||To>.68||!(C.Live()&(I<6?1:2)))continue;
                Spot=(I<6?D:R)*(275.*(I%6-2.5));
            }
            if(Spot.SizeSquared2D()>=Shore*Shore)continue;
            const FVector Exit=A.Center+Spot+FVector(0,0,16);
            F.Particle(Exit,Out*34.+FVector(0,0,132+15*(I%4)),FVector(6,5,18),.20f,true);
        }
    }
    if(A.Hit||F.HP<=0||F.Dead||F.Clear||F.Evade>0)return;
    if(!Touch(C.Stage,C.Turn,C.Live(),Relative|D,Relative|R,Relative.Z,From,To))return;
    // A lower floor, a stairwell or a real blocker is always shelter. Never
    // queue a latent bolt or a world zone while the player is descending.
    if(FMath::Abs(F.Nav.OnFloor(F.GetActorLocation()).Z-A.Center.Z)>24.||
       !Clear(F,B.At(186),F.GetActorLocation()))return;
    A.Hit=true;
    ++A.Contacts;
    F.TakeHit(Power(C.Stage,C.Level>0),true,{ImpactCue::EKind::Pattern,B.Pos-F.GetActorLocation()});
}
static void StepPart(AField& F,FHostile& B,float Dt)
{
    auto& A=*B.CrownFight;
    auto& C=A.Beat;
    B.Flash=FMath::Max(0.f,B.Flash-Dt);B.Strike=FMath::Max(0.f,B.Strike-Dt);B.Stun=FMath::Max(0.f,B.Stun-Dt);
    if(C.Play!=EPlay::Tell&&C.Play!=EPlay::Cast){
        const FVector D=Facing(F,B);
        B.Turn=FMath::FixedTurn(B.Turn,float(D.Rotation().Yaw),Dt*188.f);
        if(C.Play==EPlay::Roam){
            const FVector V=Feet(F)-A.Center;
            A.Foyer=!OnDeck(V.SizeSquared2D(),V.Z)||!Clear(F,B.At(186),F.GetActorLocation());
        }
    }
    const bool Casting=C.Play==EPlay::Cast;
    const double Prior=Casting?C.U():0.;
    if(Casting&&C.Left<=Dt)Impact(F,B,Prior,1.);
    if(F.HP<=0)return;
    const auto Event=Step(C,A.Verses,Dt,!A.Foyer);
    if(Event==EBeat::Raise){
        ++A.Signals;
        A.Direction=Facing(F,B);
        B.Lock=F.GetActorLocation();
        A.Hit=false;A.SignalAt=0;
        Play(F,B,562+2*C.Stage,.68f);
    }
    if(C.Play==EPlay::Tell)
        B.Turn=FMath::FixedTurn(B.Turn,float(A.Direction.Rotation().Yaw),Dt*215.f);
    if(Event==EBeat::Strike){
        B.Strike=.42f;
        if(C.Live())Play(F,B,563+2*C.Stage,.71f);
        Spray(F,B.At(146),17,C.Live()?194.f:118.f);
    }
    Mirror(B);
    SummitVisual::Pose(F,B,Dt,0.f);
    if(C.Play==EPlay::Cast)Impact(F,B,Prior,C.U());
    if(Event==EBeat::Open){
        const FVector Spot=SummitVisual::Target(B,0);
        F.Flare(Spot,FLinearColor(.2f,2.1f,2.4f),134,.25f,1,1.48f);
        Spray(F,Spot,9,96);
    }
}
}

void Start(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    A.Keeper=true;
    A.Beat.Start(0,F.Lantern.Hard()?1:0);
    A.Beat.Set(EPlay::Entry,.72f);
    A.From=A.Dest=A.Center=B.Pos;
    B.Prev=B.Pos;B.Lift=0;B.Lane=-1;B.Stride=0;
    A.Direction=Music::Facing(F,B);
    B.Turn=float(A.Direction.Rotation().Yaw);
    Music::Mirror(B);
    if(!SummitVisual::Bind(F,B)){
        UE_LOG(LogTemp,Error,TEXT("Missing Palinor parts, using emergency shell"));
        A.Keeper=false;
        SummitVisual::Bind(F,B);
        A.Keeper=true;
    }
    Music::Play(F,B,561,.76f);
}
void StepFight(AField& F,FHostile& B,float Dt)
{
    if(!FMath::IsFinite(Dt)||Dt<=0.f||F.HP<=0||F.Menu||F.Dead||F.Clear)return;
    Change(F,B);
    float Remaining=FMath::Min(Dt,.25f);
    while(Remaining>1.e-6f&&F.HP>0){
        const float Part=FMath::Min(Remaining,SummitDuel::MaxStep);
        Music::StepPart(F,B,Part);Remaining-=Part;
    }
}
void Change(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    if(A.Verses<=A.Beat.Stage||!A.Beat.Change(B.HP,B.Max))return;
    A.Beat.Set(EPlay::Shift,.72f);
    A.Foyer=false;
    B.Stun=B.Strike=0;
    Music::Mirror(B);
    Music::Play(F,B,568,.74f);
    Music::Spray(F,B.At(254),19,224);
    F.Flare(B.At(77),FLinearColor(.21f,1.05f,1.35f),229,.34f,2,1.45f,true);
}
bool BreakBell(AField& F,FHostile& B,int Slot)
{
    if(!Cut(B.CrownFight->Beat,Slot))return false;
    Music::Mirror(B);
    const FVector Point=SummitVisual::Target(B,Slot);
    Music::Spray(F,Point,9,152.f);
    F.Flare(Point,FLinearColor(.21f,1.5f,1.7f),95,.24f,1,1.2f);
    Music::Play(F,B,568,B.CrownBroken==3?.54f:.36f);
    return true;
}
void Death(AField& F,FHostile& B)
{
    Music::Play(F,B,569,.89f);
    for(int Slot=0;Slot<3;++Slot)Music::Spray(F,SummitVisual::Target(B,Slot),13,250);
    F.Flare(B.At(220),FLinearColor(.24f,2.1f,2.45f),295,.47f,1,1.65f);
}
}
