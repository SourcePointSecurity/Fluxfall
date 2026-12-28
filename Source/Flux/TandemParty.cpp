#include "TandemParty.h"
#include "Field.h"
#include "TandemPartner.h"
#include "TandemFlight.h"
#include "Court.h"
#include "SummitPlan.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"

namespace Tandem
{
struct FHardware
{
    Court::FScene CourtArt;
    FPartner Units[2];
    TWeakObjectPtr<AActor> Host;
};

#if !UE_BUILD_SHIPPING
bool FParty::ReadyCourts()const
{
    return Ready&&Hardware&&Hardware->Host.IsValid()&&Hardware->CourtArt.Confirm(Run);
}
#endif

static FVector Convert(const TandemFlight::FPosition& V){return FVector(V.X,V.Y,V.Z);}

void FParty::Bind(AField& F)
{
    const auto& P=*F.P;
    if(!TandemRun::Enlisted(P))return;
    Prior=P.Tandem.Clears;
    Run.Begin(P.PeakZone,P.PeakRisk,P.CampaignSeed,Prior);
}

void FParty::Close()
{
    if(Hardware){
        for(auto& Ally:Hardware->Units)Ally.Clear();
        if(auto* Owner=Hardware->Host.Get())Owner->Destroy();
        Hardware.Reset();
    }
    Ready=false;
}

void FParty::Start(AField& F)
{
    Close();
    AActor* Actor=F.GetWorld()->SpawnActor<AActor>();
    if(Actor){
        auto* Root=NewObject<USceneComponent>(Actor);
        Root->SetMobility(EComponentMobility::Movable);
        Actor->SetRootComponent(Root);Root->RegisterComponent();
        Actor->SetActorEnableCollision(false);
        Actor->Tags.Add(TEXT("FluxTandem"));
        Hardware=MakeShared<FHardware>();
        Hardware->Host=Actor;
        Ready=Hardware->Units[0].Bind(Actor,0)&&Hardware->Units[1].Bind(Actor,1);
        if(!Ready)Close();
        else Hardware->CourtArt.Build(Actor,Run);
    }
    // Missing cosmetic parts cannot maroon a character. Keep the world
    // markers and instrument panel operational even without the mesh.
    Move(F);
}
FVector FParty::Goal()const{return SummitPlan::Seal(Run.Z,Run.Target());}

void FParty::Move(AField& F)
{
    for(int Role=0;Role<2;++Role){
        const FVector New=Convert(TandemFlight::Point(Run,Role,Time));
        const FVector Floor=SummitPlan::Seal(Run.Z,Run.Partner(Role,Run.Assigned()))+FVector(0,0,50);
        const float Flight=Run.FlightRatio(),Cruise=4*Flight*(1-Flight);
        const bool Engaged=Role==0&&Peel>Time;
        const FVector Target=Engaged?Suppress:Floor;
        const FVector Next=Convert(TandemFlight::Over(Run.Partner(Role,Run.Assigned()),Role));
        FVector Toward=(Target-New).GetSafeNormal();
        if(Flight<1){
            const FVector Origin=Run.Phase<=0?Convert(TandemFlight::Approach(Role)):
                Convert(TandemFlight::Over(Run.Partner(Role,Run.Phase-1),Role));
            const FVector Path=(Next-Origin).GetSafeNormal();
            FVector Bearing=Run.Phase<=0?FVector::ForwardVector:
                (SummitPlan::Seal(Run.Z,Run.Partner(Role,Run.Phase-1))-Origin).GetSafeNormal();
            Toward=Flight<.5f?FMath::Lerp(Bearing,Path,double(TandemRun::Unit(Flight*4))):
                FMath::Lerp(Path,Toward,double(TandemRun::Unit((Flight-.68f)*3.125f)));
        }
        FRotator Facing=Toward.Rotation();
        Facing.Roll=16.*Cruise*(Role?-1.:1.)+2.1*FMath::Sin(Time*2.2f+Role);
        const float Work=Engaged?1.f:Run.Won()?0.f:TandemRun::Unit((Flight-.7f)/.3f);
        Positions[Role]=New;
        if(Ready)Hardware->Units[Role].Pose(New,Facing,Time,Cruise,Work,0.f,TandemRun::Unit(Flash-Time));
        if(Time>=BeamAt){
            const FVector Tip=Ready?Hardware->Units[Role].Tool():New;
            if(Engaged||Work>.95f)F.TraceLight(Tip,Target,Role?1:0,Engaged?3.1f:1.38f,.085f);
            else if(Cruise>.24f)F.TraceLight(New,New-Toward*110.,Role?1:0,1.4f,.12f);
            if(!Ready)F.Particle(New,FVector(0,0,38),FVector(36),.14f,Role!=0);
        }
    }
    if(Time>=BeamAt)BeamAt=Time+.068f;
}

int FParty::Focus(const AField& F)const
{
    if(!F.Eye)return -1;
    const FVector Eye=F.Eye->GetComponentLocation(),Axis=F.GetControlRotation().Vector();
    const double A=Axis|(Positions[0]-Eye).GetSafeNormal();
    const double B=Axis|(Positions[1]-Eye).GetSafeNormal();
    if(FMath::Max(A,B)<TandemRun::AimDot)return -1;
    return A>B?0:1;
}

float FParty::Hit(AField& F,FHostile& Host,float Amount)
{
    if(!Active()||Host.Type!=33+Run.Z||!Host.Boss())return Amount;
    const float Applied=Run.Allow(Host.HP,Host.Max,Amount);
    if(Applied<Amount&&Time>=BlockAt){
        BlockAt=Time+1.9f;
        F.TraceLight(Host.At(134),Host.At(252),1,6.f,.12f);
        FluxWorldSound(F.GetWorld(),520,Host.At(173),.47f,6500.f);
    }
    return Applied;
}

void FParty::Support(AField& F)
{
    // Defensive tools never kill the last hostile or earn loot in a player's name.
    if(Run.Phase<0||Run.Age<TandemRun::Flight)return;
    const FVector P=F.GetActorLocation();
    if(PeelAt<=Time){
        FHostile* Enemy=nullptr;
        double Best=1850.*1850.;
        for(auto& Bot:F.Bots){
            if(Bot.Boss()||Bot.Stun>0||Bot.HP<=0)continue;
            const double Distance=FVector::DistSquared2D(Bot.Pos,P);
            if(Distance>=Best)continue;
            if(F.GetWorld()->LineTraceTestByChannel(Positions[0],Bot.At(108),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            Enemy=&Bot;Best=Distance;
        }
        PeelAt=Time+.35f;
        if(Enemy){
            PeelAt=Time+7.2f;Peel=Time+.34f;
            Enemy->Stun=1.1f;Enemy->Wind=Enemy->Dash=0;
            Suppress=Enemy->At(112);
            F.Flare(Suppress,FLinearColor(2,.53f,.08f),108,.28f,1,2);
            FluxWorldSound(F.GetWorld(),515,Suppress,.42f,3100);
        }
    }
    if(AidAt<=Time&&FVector::DistSquared2D(P,Positions[1])<470.*470.){
        const float HP=F.P->MaxHP();
        if(F.Shield<HP*.20f){
            F.Shield=FMath::Min(F.Shield+HP*.105f,HP*.20f);AidAt=Time+10.f;
            F.TraceLight(Positions[1],P,1,4,.16f);
            F.Flare(P-FVector(0,0,78),FLinearColor(.06f,.73f,1.7f),170,.31f,0,2,true);
            FluxWorldSound(F.GetWorld(),511,P,.51f,1800.f);
        }
    }
}
void FParty::Cue(AField& F,TandemRun::EEvent Event)
{
    using namespace TandemRun;
    if(Event==EEvent::Quiet)return;
    auto Signal=[&](int Id){FluxSoundAtGain(F.GetWorld(),Id,.76f);};
    if(Event==EEvent::Move){if(Run.Phase>0)Signal(521);return;}
    if(Event==EEvent::Ready){
        Signal(Run.Z==1?511:Run.Z==0?514:510);
        F.Flare(Goal()+FVector(0,0,17),FLinearColor(.12f,1.2f,.94f),135,.44f,1,2.7f,true);
        return;
    }
    if(Event==EEvent::Pickup){Signal(512);F.TraceLight(Positions[1],F.GetActorLocation(),1,4,.18f);return;}
    if(Event==EEvent::Answer){Signal(523);return;}
    Flash=Time+1.14f;
    const FVector Station=SummitPlan::Seal(Run.Z,Run.Goal())+FVector(0,0,40);
    F.Flare(Station,FLinearColor(.18f,1.26f,.61f),128,.5f,1,3.1f,true);
    F.Burst(Station,18,true);
    for(int Role=0;Role<2;++Role)
        F.TraceLight(Positions[Role],Station,Role?1:0,3.4f,.23f);
    F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*.18f);
    F.Magic.Mana=FMath::Min(F.Magic.Mana+16.f,F.Magic.MaxMana);
    F.Message(Event==EEvent::Gold?TEXT("GOLD LINK    /    +25% boss damage for 5s"):
        TEXT("LINK LIVE    /    +25% boss damage for 5s"),Run.Won()?517:516);
}
void FParty::Advance(AField& F,float Dt)
{
    if(!Active()||!(Dt>0)||!F.P||!TandemRun::Enlisted(*F.P))return;
    Time+=Dt;
    const FHostile* Boss=F.Bots.FindByPredicate([&](const FHostile& B){return B.Boss()&&B.Type==33+Run.Z&&B.HP>0;});
    const FVector Location=F.GetActorLocation();
    int On=-1;
    if(!F.GetCharacterMovement()->IsFalling()){
        for(int I=0;I<3;++I){
            const FVector Base=SummitPlan::Seal(Run.Z,I);
            if(FVector::DistSquared2D(Location,Base)<=240.*240.&&FMath::Abs(Location.Z-Base.Z)<160.){On=I;break;}
        }
    }
    const bool Earlier=Run.Ring();
    auto Event=Run.Step(Boss?SummitDuel::Phase(Boss->HP,Boss->Max):Run.Phase,{On,Focus(F),Sight},Dt);
    Move(F);
    if(Run.Z==0&&Run.Task()==TandemRun::ETask::Chime&&Run.Ring()&&!Earlier)
        FluxWorldSound(F.GetWorld(),513,Goal()+FVector(0,0,210),.69f,3700);
    if(Event!=TandemRun::EEvent::Quiet)Cue(F,Event);
    if(Ready)Hardware->CourtArt.Update(F,Run,Event,Positions,Boss,Dt);
    if(Run.Z==1&&Run.Charged&&Run.Links==Run.Phase&&FMath::Fmod(Time,.14f)<Dt){
        const FVector Dir=(Goal()-Location).GetSafeNormal2D();
        if(!Dir.IsNearlyZero()){
            const FVector At=Location+Dir*190.-FVector(0,0,47);
            F.TraceLight(At,At+Dir*175.,1,3,.19f);
        }
    }
    Support(F);
    auto& Seals=F.Summit.Seals;
    Seals.Mask=Run.Mask();
    for(int I=0;I<3;++I){
        const bool Target=I==Run.Target()&&Run.Links==Run.Phase;
        SummitPlan::Signal(F.GetWorld(),I,Target?1:Seals.Lit(I)?2:0,
            Target?FMath::Min(1.f,Run.Hold*1.6f):Seals.Lit(I)?1.f:0.f);
    }
}
}
