#include "Outlands.h"

#if !UE_BUILD_SHIPPING
#include "OutlandsPrivate.h"
#include "OutlandsWaves.h"
#include "OutlandsRadar.h"
#include "BreadcrumbPath.h"
#include "CombatGauges.h"
#include "OutlandsCoast.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AfterimageRig.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "OutlandsPilot.inl"

namespace Outland::Yard
{
bool Vantage(AField& F,const FState& S,FVector& Focus,FVector& Feet);
}
namespace Outland::Replay
{
struct FDockReview
{
    float Entered=-1.f,Offset=0.f,Changed=0.f,NextHit=0.f;
    int32 Warnings=0,Fights=0,Clears=0,Initial=0,Defeated=0,KillsAtStart=0;
    bool WarningShot=false,FightShot=false;
    TArray<TWeakObjectPtr<AActor>> Attackers;
};
struct FRollReview
{
    FVector First=FVector::ZeroVector,Previous=FVector::ZeroVector,Obstruction=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Blocker;
    int32 Frames=0,Poses=0;
    double Inversion=0.,LegError=0.,ArmGap=0.,LargestStep=0.;
    bool Inverted=false,Prop=false;
};
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Barricade,Bulkhead,Traveller;
    int32 Merit=0,OldLevel=1,LeftCasts=0,RightCasts=0;
    float BeforeMana=0.f;
    double Corner=0.,StartedYaw=0.,EndYaw=0.;
    float Optic=0.f;
    FVector StartingCargo=FVector::ZeroVector;
    int32 BeforeCargo=0;
    int32 LineStep=0,LineLeg=0,LineDepart=0,LineAlloy=0,LineRepeat=0;
    float LineAt=0.f,LineMark=0.f;
    bool LineDetour=false,LineRestart=false,LineAimed=false;
    FString HomeArea;
    int32 Passing=0,StartWave=0,StartXP=0;
    FOutputSettings BeforeRadar;
    FDockReview Dock;
    FRollReview Transfer;
    int32 Readings=0;
    float RadarAge=0.f,ExposedHP=0.f;
    FVector RadarTarget=FVector::ZeroVector;
    bool Closed=false,Joined=false,WrongBlock=false;
};
static void Place(AField& F,FVector Floor)
{
    F.StopJumping();
    F.GetCharacterMovement()->StopMovementImmediately();
    F.SetActorLocation(Floor+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.),
        false,nullptr,ETeleportType::TeleportPhysics);
    F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

// Run the live dock director at normal speed. Only the finishing hits are
// accelerated, as in the guardian phase below. A dead actor can still exist
// as a wreck, and another patrol may be alive when the wave ends.
template<typename TCheck,typename TShot>
static void ReviewDock(AField& F,APlayerController& PC,const FState& S,FDockReview& D,
                       const TCheck& Check,const TShot& Shot)
{
    const auto& Wave=S.Swarm;
    const float Elapsed=F.Clock-D.Entered;
    const float Age=F.Clock-D.Changed;
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("FluxOutlands dock elapsed=%.2f wave=%d/%d alive=%d/%d seen=%d/%d/%d guardian=%d"),
            Elapsed,Wave.Wave,Wave.Total,Wave.Alive,Wave.Initial,D.Warnings,D.Fights,D.Clears,int(S.BossUp));
        Check(false,Reason);
    };
    if(Elapsed>30.f||F.Dead||F.Clear||F.Menu||S.Site!=Home||S.Task!=7||F.P->OutlandsJobs[Home]!=7||
       S.Paid(F.P->OutlandsTaken)||F.P->OutlandsLines||S.Dispatch.Active())
        return Fail(TEXT("dock assault must finish before securing the district or collecting freight"));
    if(S.BossUp)
    {
        if(!Check(!Wave.Active()&&D.Clears==2&&Age>=1.9f&&D.Defeated==9&&D.Initial==9&&
                  D.WarningShot&&D.FightShot&&S.Leader.IsValid(),TEXT("guardian follows both dock clear windows")))return;
        // Restore the scripted input timeline after this real-time interval.
        // Leave F.Clock and the game's own timers untouched.
        D.Offset=F.Clock-6.f;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands dock assault PASS waves=%d warnings=%d fights=%d clears=%d initial=%d kills=%d seconds=%.2f"),
            D.Clears,D.Warnings,D.Fights,D.Clears,D.Initial,D.Defeated,Elapsed);
        return;
    }
    if(!Wave.Active())
    {
        if(D.Warnings||Elapsed>1.55f)return Fail(TEXT("dock charge did not open a continuous assault"));
        return;
    }
    if(Wave.Total!=2||Wave.Wave<1||Wave.Wave>2||int(Wave.Warning())+int(Wave.Fighting())+int(Wave.Clear())!=1)
        return Fail(TEXT("two ordered dock waves with distinct phases"));
    if(Wave.Warning())
    {
        if(Wave.Wave>D.Warnings)
        {
            if(!Check(Wave.Wave==D.Clears+1&&D.Clears==D.Warnings&&
                      (D.Clears?Age>=1.9f:Elapsed>=1.28f&&Elapsed<=1.55f)&&
                      Wave.Countdown>0.f&&!Wave.Approach.ContainsNaN(),
                      TEXT("dock warning follows full charge or previous clear")))return;
            ++D.Warnings;
            D.Changed=F.Clock;
        }
        if(Wave.Wave!=D.Warnings||D.Fights>=Wave.Wave)return Fail(TEXT("dock warning cannot repeat"));
        PC.SetControlRotation((Wave.Approach+FVector(0,0,118.)-F.Eye->GetComponentLocation()).Rotation());
        if(!D.WarningShot&&F.Clock-D.Changed>=.65f)
        {
            D.WarningShot=true;
            Shot(TEXT("25DockWarning"));
        }
        return;
    }
    auto Live=[&](const TWeakObjectPtr<AActor>& Actor)
    {
        return Actor.IsValid()?F.Bots.IndexOfByPredicate([&](const FHostile& B)
            {return B.Actor==Actor.Get()&&B.HP>0.f;}):INDEX_NONE;
    };
    if(Wave.Fighting())
    {
        if(Wave.Wave>D.Fights)
        {
            const int32 Expected=Wave.Wave==1?4:5;
            if(!Check(Wave.Wave==D.Warnings&&Wave.Wave==D.Fights+1&&D.Fights==D.Clears&&
                      Age>=2.90f&&Age<3.25f&&Wave.Initial==Expected&&Wave.Alive==Expected&&
                      Wave.Units.Num()==Expected,TEXT("dock warning precedes a full home wave")))return;
            D.Attackers.Reset();
            for(const auto& Unit:Wave.Units)
            {
                const int32 I=Live(Unit);
                if(I==INDEX_NONE||F.Bots[I].Boss()||D.Attackers.Contains(Unit))
                    return Fail(TEXT("dock attackers must be distinct live regulars"));
                D.Attackers.Add(Unit);
            }
            ++D.Fights;
            D.Initial+=Expected;
            D.Changed=F.Clock;
            D.NextHit=F.Clock+.95f;
        }
        if(Wave.Wave!=D.Fights||D.Clears>=Wave.Wave)return Fail(TEXT("dock combat cannot repeat"));
        int32 Target=INDEX_NONE;
        double Best=1.e30;
        const FVector Eye=F.Eye->GetComponentLocation();
        for(const auto& Unit:D.Attackers)
        {
            const int32 I=Live(Unit);
            if(I==INDEX_NONE)continue;
            const FVector Center=Wildhunt::Body(F.Bots[I]);
            const double Score=FVector::DistSquared(Eye,Center)+(F.Calling.Visible(F,Eye,Center,Unit.Get())?0.:1.e15);
            if(Score<Best){Best=Score;Target=I;}
        }
        if(Target==INDEX_NONE)return;
        PC.SetControlRotation((Wildhunt::Body(F.Bots[Target])-Eye).Rotation());
        if(!D.FightShot&&F.Clock-D.Changed>=.5f)
        {
            D.FightShot=true;
            Shot(TEXT("26DockFight"));
        }
        if(F.Clock>=D.NextHit)
        {
            D.NextHit=F.Clock+.14f;
            F.Damage(Target,F.Bots[Target].Max*32.f,true);
        }
        return;
    }
    if(Wave.Wave==D.Clears)return;
    if(!Check(Wave.Wave==D.Clears+1&&D.Fights==Wave.Wave&&Wave.Alive==0&&
              !D.Attackers.ContainsByPredicate([&](const TWeakObjectPtr<AActor>& Unit){return Live(Unit)!=INDEX_NONE;})&&
              F.P->Kills-D.KillsAtStart>=D.Initial,TEXT("all dock attackers defeated before clear")))return;
    ++D.Clears;
    D.Defeated+=D.Attackers.Num();
    D.Changed=F.Clock;
}
static AActor* Rail(AField& F)
{
    auto* A=F.GetWorld()->SpawnActor<AActor>();
    auto* Part=NewObject<UStaticMeshComponent>(A);
    A->SetRootComponent(Part);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    if(F.Paints.IsValidIndex(6))Part->SetMaterial(0,F.Paints[6]);
    Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Part->SetCollisionResponseToAllChannels(ECR_Block);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetWorldScale3D(FVector(.82,4.,1.06));
    Part->RegisterComponent();
    A->SetActorLocation(FVector(740,0,53));
    // Keep the measured collision box. The visual slats use the same blue
    // shell, amber bumpers and small illuminated studs as the harbor props.
    auto Inlay=[&](double X,double Y,double Z,double W,double H,int32 Paint,float Bank=0){
        auto* Panel=NewObject<UStaticMeshComponent>(A);
        Panel->SetupAttachment(Part);
        Panel->SetStaticMesh(Part->GetStaticMesh());
        Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Panel->SetGenerateOverlapEvents(false);
        Panel->SetCanEverAffectNavigation(false);
        Panel->SetCastShadow(false);
        if(F.Paints.IsValidIndex(Paint))Panel->SetMaterial(0,F.Paints[Paint]);
        Panel->SetAbsolute(false,false,true);
        Panel->SetRelativeLocationAndRotation(FVector(X/.82,Y*.25,Z/1.06),FRotator(0,0,Bank));
        Panel->SetWorldScale3D(FVector(.026,W*.01,H*.01));
        Panel->RegisterComponent();
    };
    for(double Sign:{-1.,1.})
    {
        Inlay(Sign*41.,0.,41.,400.,6.,5);
        Inlay(Sign*41.,0.,-42.,400.,7.,5);
        for(int32 Side:{-1,1})
        {
            Inlay(Sign*41.4,Side*99.,0.,175.,61.,7);
            Inlay(Sign*42.6,Side*99.,0.,168.,54.,6);
            Inlay(Sign*44.,Side*155.,17.,32.,3.,4);
            for(int32 I=0;I<3;++I)Inlay(Sign*44.,Side*(52.+I*18.),0.,8.,32.,5,Side*27.f);
        }
    }
    return A;
}
static bool ClearView(AField& F,const FState& S,const FMinimalViewInfo& Camera)
{
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Pivot=Eye+FVector(0,0,4.-23.*S.Duck);
    const auto Shot=(S.AimAt-Eye).GetSafeNormal();
    if(Camera.Location.ContainsNaN()||Camera.Rotation.ContainsNaN()||
        (Shot|F.GetControlRotation().Vector())<.999)return false;
    return !F.GetWorld()->SweepTestByChannel(Pivot,Camera.Location,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(9.f),FCollisionQueryParams(NAME_None,false,&F));
}
static bool Character(const FState& S)
{
    if(!FApp::CanEverRender())return true;
    auto* A=S.Rig.Actor();
    if(!A||A->IsHidden())return false;
    TInlineComponentArray<UProceduralMeshComponent*> Pieces(A);
    // Cloth and gun accessories have separate replays. All articulated
    // joints and the rifle remain mandatory in this count.
    Pieces.RemoveAll([](const UProceduralMeshComponent* Piece)
    {
        return Piece&&(Piece->ComponentHasTag(FName(TEXT("FluxDrape")))||
            Piece->ComponentHasTag(FName(TEXT("FluxFieldKit"))));
    });
    if(Pieces.Num()!=Afterimage::JointCount+1)return false;
    int32 Finishes=0;
    for(auto* Part:Pieces)
    {
        if(!Part||!Part->IsVisible()||!Part->IsRegistered()||Part->GetNumSections()<1||
            Part->GetRelativeTransform().ContainsNaN()||Part->GetRelativeLocation().Size()>268.)return false;
        for(int32 J=0;J<Part->GetNumSections();++J)if(Part->GetMaterial(J))++Finishes;
    }
    return Finishes>=Pieces.Num();
}
static bool Arrived(AField& F,const FState& S,const FRun& Run)
{
    if(!Run.Traveller.IsValid()||S.Rig.Actor()!=Run.Traveller.Get()||!S.Rig.CanTravel(F))return false;
    FMinimalViewInfo View;
    F.CalcCamera(.016f,View);
    const auto Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const bool Clear=ClearView(F,S,View);
    UE_LOG(LogTemp,Display,TEXT("FluxOutlands passenger site=%d hero=%d keel=%d joints=%d clear=%d"),
        S.Site,F.P->Hero,int(Afterimage::Keel(F.P->Hero)),int(Afterimage::JointCount)+1,int(Clear));
    return S.Third&&FVector::Dist(S.Rig.Actor()->GetActorLocation(),Feet)<75.&&
        FVector::Dist(S.Rig.Muzzle(),Feet)<375.&&Clear;
}
static bool SpendOnce(AField& F)
{
    const int32 Full=FluxWaymark::Target(F.P->Level);
    TGuardValue<int32> Original(F.Waymarks.Meter.Progress,Full);
    FJourneyPass SlotPass(F),ProfilePass(F),RegionPass(F),Again(F);
    F.Waymarks.Meter.Progress=0;
    {
        TGuardValue<int32> Slot(F.P->ProfileSlot,F.P->ProfileSlot==1?2:1);
        if(SlotPass.Arrive(F)||F.Waymarks.Meter.Progress)return false;
    }
    {
        TGuardValue<int32> Cycle(F.P->OutlandsCycle,F.P->OutlandsCycle+1);
        if(RegionPass.Arrive(F)||F.Waymarks.Meter.Progress)return false;
    }
    {
        // Even an otherwise identical replacement in the same slot is a
        // different journey. The pass has to retain its object identity.
        auto* Other=NewObject<UFluxSave>();
        Other->JourneyId=F.P->JourneyId;
        Other->ProfileSlot=F.P->ProfileSlot;
        Other->OutlandsCycle=F.P->OutlandsCycle;
        Other->OutlandsSite=F.P->OutlandsSite;
        Other->CampaignSeed=F.P->CampaignSeed;
        Other->Level=F.P->Level;
        Other->Hero=F.P->Hero;
        TGuardValue<TObjectPtr<UFluxSave>> Profile(F.P,TObjectPtr<UFluxSave>(Other));
        if(ProfilePass.Arrive(F)||F.Waymarks.Meter.Progress)return false;
    }
    if(SlotPass.Arrive(F)||RegionPass.Arrive(F)||ProfilePass.Arrive(F))return false;
    if(!Again.Arrive(F)||F.Waymarks.Meter.Progress!=Full||!F.Waymarks.Meter.Spend(F.P->Level))return false;
    return !Again.Arrive(F)&&F.Waymarks.Meter.Progress==0;
}
static bool RejectChanges(AField& F,const FState& S)
{
    if(!S.Rig.CanTravel(F)||!F.P->Skins.IsValidIndex(F.P->Equipped))return false;
    {
        TGuardValue<int32> Job(F.P->Spec,F.P->Spec==0?1:0);
        if(S.Rig.CanTravel(F))return false;
    }
    {
        int32& Finish=F.P->Skins[F.P->Equipped];
        TGuardValue<int32> Paint(Finish,Finish==0?1:0);
        if(S.Rig.CanTravel(F))return false;
    }
    {
        TGuardValue<int32> Dye(F.P->Lining,F.P->Lining==0?1:0);
        if(S.Rig.CanTravel(F))return false;
    }
    {
        TGuardValue<bool> Fallen(F.Dead,true);
        if(S.Rig.CanTravel(F))return false;
    }
    return S.Rig.CanTravel(F);
}
static bool GuardianView(AField& F,APlayerController& PC,const FState& S)
{
    const FHostile* Boss=F.Bots.FindByPredicate([&](const FHostile& Bot){return Bot.Actor==S.Leader.Get();});
    if(!Boss)return false;
    const auto Center=Wildhunt::Body(*Boss);
    for(int32 K=0;K<64;++K)
    {
        const auto Back=FRotator(0,22.5*(K%16),0).Vector();
        const auto Foot=F.Nav.OnFloor(Center+Back*(1240.-(K/16)*195.));
        if(!F.Nav.Walkable(Foot)||!F.Nav.Connected(Foot))continue;
        const auto Eye=Foot+FVector(0,0,148.);
        const auto Shoulder=FVector::CrossProduct(FVector::UpVector,Back)*123.;
        const auto Lens=Eye+Back*267.+FVector(0,0,51.);
        if(!F.Calling.Visible(F,Eye,Center,S.Leader.Get())||
            !F.Calling.Visible(F,Eye,Lens+Shoulder)||!F.Calling.Visible(F,Eye,Lens-Shoulder)||
            !F.Calling.Visible(F,Lens+Shoulder,Center,S.Leader.Get())||
            !F.Calling.Visible(F,Lens-Shoulder,Center,S.Leader.Get()))continue;
        Place(F,Foot);
        PC.SetControlRotation((Center-Eye).Rotation());
        return true;
    }
    return false;
}
static bool Placed(AField& F,const FState& S)
{
    for(int32 I=0;I<Beacons;++I)
    {
        if(I>=Gate&&!Valid(Neighbor(S.Site,I-Gate)))continue;
        const auto& M=S.Marker[I];
        if(I==Cache&&S.Paid(F.P->OutlandsSalvage))continue;
        if(M.Pos.ContainsNaN()||!M.Actor.IsValid()||!F.Nav.Connected(M.Pos))return false;
        for(int32 J=0;J<I;++J)
        {
            if(J>=Gate&&!Valid(Neighbor(S.Site,J-Gate)))continue;
            if(FVector::DistSquared2D(M.Pos,S.Marker[J].Pos)<800.*800.)return false;
        }
        if(I>=Gate&&M.Pos.Size2D()<4200.)return false;
    }
    return true;
}
}

void FOutlands::Trial(AField& F,APlayerController& PC,float Before)
{
    using namespace Outland;
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun")))
    {
        Pilot::Tick(F,PC,Before,State.Get());
        return;
    }
    static Replay::FRun Run;
    if(Run.Owner.Get()!=&F){Run={};Run.Owner=&F;}
    if(Run.Closed)return;
    const float Now=F.Clock-Run.Dock.Offset;
    Before-=Run.Dock.Offset;
    auto Tap=[&](float Time){return Before<Time&&Now>=Time;};
    auto Check=[&](bool Success,const TCHAR* Label)
    {
        if(Success)
        {
            ++Run.Passing;
            UE_LOG(LogTemp,Display,TEXT("FluxOutlands PASS %s t=%.2f"),Label,F.Clock);
            return true;
        }
        UE_LOG(LogTemp,Error,TEXT("FluxOutlands FAIL %s t=%.2f site=%d mask=%d ready=%d chart=%d gate=%d confirmed=%d extract=%d"),
            Label,F.Clock,State?State->Site:-1,State?State->Task:-1,F.Ready,F.Chart,State?GateHere(F,*State):-1,
            State?State->Confirmed:-1,State?State->Extract:0);
        F.TrialFail=Run.Closed=true;
        FPlatformMisc::RequestExit(false);
        return false;
    };
    auto Shot=[&](const TCHAR* Label)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                (FString(TEXT("Outlands"))+Label+TEXT(".png")),false,false);
    };
    auto Press=[&](float Time,FKey Key)
    {
        if(!Tap(Time)&&!Tap(Time+.08f))return;
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    const auto Axis=[&](FKey Key,float Value)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Value,
            FMath::Max(.001f,Now-Before),1,FPlatformTime::Cycles64()));
    };
    const bool LineTrial=FParse::Param(FCommandLine::Get(),TEXT("FluxOutlandsLine"));
    const bool YardSweep=FParse::Param(FCommandLine::Get(),TEXT("FluxYardSweep"));
    const bool DockTrial=FParse::Param(FCommandLine::Get(),TEXT("FluxDockTrial"));
    const float TrialLimit=YardSweep?190.f:DockTrial?130.f:LineTrial?100.f:50.f;
    if(!F.Test||!F.TrialMode||!State||!State->Active||!Journey(F)||F.Practice||F.Automation||Now>TrialLimit)
    {
        Check(false,TEXT("isolated developer profile"));return;
    }
    auto& S=*State;
    if(Run.Dock.Entered>=0.f&&Run.Dock.Offset==0.f)
    {
        Replay::ReviewDock(F,PC,S,Run.Dock,Check,Shot);
        return;
    }
    if(Tap(.1f))
    {
        if(!Check(S.Site==Home&&S.Kind==EJob::Light&&F.P->OutlandsJobs.Num()==Sites&&
            !F.Ready&&Replay::Placed(F,S),TEXT("connected launch district")))return;
        Run.HomeArea=S.Area;
        Run.StartWave=F.P->Wave;
        Run.StartXP=F.P->XP;
        F.P->Hero=48;
        // This isolated trial enters the field directly, bypassing the
        // normal slot enrollment used by the full controller journeys.
        F.P->PetSlot=FieldPet::Starter(FluxJourney::Outlands);
        F.Pets.Sync(F);
        F.Deck.Selected=48;
        F.BadgeSwap();
    }
    Press(.22f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(.54f))
    {
        FMinimalViewInfo View;
        F.CalcCamera(.016f,View);
        if(!Check(F.Ready&&S.Third&&S.Rig.Actor()&&S.Rig.Muzzle().Size()>30.&&
            FVector::Dist(View.Location,F.Eye->GetComponentLocation())>50.,TEXT("operator and shoulder")))return;
        if(!Check(F.Pets.Id==FieldPet::Faro&&F.Pets.Playing(F),
            TEXT("Faro assists on first deployment")))return;
        Shot(TEXT("01Field"));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxCoverRoll")))
    {
#include "OutlandsRollTrial.inl"
        return;
    }
    if(DockTrial||YardSweep)
    {
#include "OutlandsDockTrial.inl"
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxDocklight")))
    {
        auto& Lamp=S.Marker[0];
        if(Tap(.61f))
        {
            int32 Parts=0,Faces=0;
            for(int32 I=0;I<3;++I)
            {
                const auto& Mark=S.Marker[I];
                if(!Check(Mark.Drum.IsValid()&&Mark.Crown.IsValid()&&Mark.Dial.IsValid()&&Mark.LocalLight.IsValid()&&
                    Mark.Finial.IsValid()&&Mark.Halo.IsValid()&&Mark.Halo->GetAttachParent()==Mark.Finial.Get(),
                    TEXT("all three light assemblies installed")))return;
                TInlineComponentArray<UProceduralMeshComponent*> Bodies(Mark.Actor.Get());
                for(auto* Mesh:Bodies)
                {
                    if(!Check(Mesh&&Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                        !Mesh->CanEverAffectNavigation()&&Mesh->GetNumSections()>=3,
                        TEXT("completely rendered nonblocking light part")))return;
                    ++Parts;
                    for(int32 J=0;J<Mesh->GetNumSections();++J)
                    {
                        if(!Check(Mesh->GetMaterial(J)&&Mesh->GetProcMeshSection(J),TEXT("lantern material")))return;
                        Faces+=Mesh->GetProcMeshSection(J)->ProcIndexBuffer.Num()/3;
                    }
                }
            }
            if(!Check(Parts==15&&Faces==17424,TEXT("all authored docklight triangles staged")))return;
            S.Breath=9.f;
            Replay::Place(F,Lamp.Pos-FVector(458,0,0));
            PC.SetControlRotation(FRotator(-4,0,0));
        }
        if(Tap(.94f))
        {
            if(!Check(S.Link==ELink::Off&&ReadContact(S).IsEmpty()&&!Lamp.CutAway&&!Lamp.Lit&&Lamp.Crown->GetRelativeLocation().Z==181.,
                TEXT("inactive assembly visible at range")))return;
            Shot(TEXT("Docklight"));
        }
        if(Tap(1.18f))
        {
            Replay::Place(F,Lamp.Pos-FVector(205,0,0));
            PC.SetControlRotation(FRotator(-3,0,0));
        }
        if(Tap(2.28f))
        {
            const auto Raised=Lamp.Crown->GetRelativeLocation().Z;
            if(!Check(S.Point==0&&S.Task==0&&S.Hold>.9f&&S.Hold<1.25f&&Raised>185.&&Raised<192.&&
                Lamp.Finial->GetRelativeLocation().Z==Raised+39.&&!Lamp.CutAway&&Lamp.Watts>0.f,TEXT("mid-channel rise and local light")))return;
            Shot(TEXT("Charging"));
        }
        if(Tap(2.4f))Replay::Place(F,Lamp.Pos-FVector(353,0,0));
        if(Tap(2.64f))
        {
            if(!Check(S.Link==ELink::Fading&&S.Hold>.65f&&S.Hold<1.f&&ReadContact(S).Contains(TEXT("Step back in")),
                TEXT("stepping out loses charge and gives a recovery cue")))return;
            Shot(TEXT("Losing"));
        }
        if(Tap(2.76f))Replay::Place(F,Lamp.Pos-FVector(205,0,0));
        if(Tap(3.05f))
        {
            if(!Check(S.Link==ELink::Steady&&S.Hold>.72f&&S.Hold<1.22f&&ReadContact(S).Contains(TEXT("Stay close")),
                TEXT("charge resumes without losing all progress")))return;
        }
        if(Tap(4.77f))
        {
            if(!Check(S.Task==1&&S.Link==ELink::Off&&ReadContact(S).IsEmpty()&&Lamp.Lit&&Lamp.Crown->GetRelativeLocation().Z==195.,
                TEXT("lamp rests in its secured position")))return;
            Shot(TEXT("Locked"));
        }
        if(Tap(5.04f))
        {
            Replay::Place(F,Lamp.Pos);
            FMinimalViewInfo Camera;
            F.CalcCamera(.016f,Camera);
            if(!Check(Lamp.CutAway&&Lamp.Drum->bHiddenInGame&&Lamp.Dial->bHiddenInGame&&
                Lamp.Crown->bHiddenInGame&&Lamp.Finial->bHiddenInGame&&Lamp.Halo->bHiddenInGame,TEXT("operator on the lamp keeps a clear view")))return;
            Shot(TEXT("ClearLamp"));
        }
        if(Tap(5.33f))
        {
            Replay::Place(F,Lamp.Pos-FVector(458,0,0));
            FMinimalViewInfo Camera;
            Camera.Location=Lamp.Pos+FVector(45,0,153);
            ScreenLights(F,S,Camera);
            if(!Check(Lamp.CutAway,TEXT("near plane is protected")))return;
            Camera.Location=Lamp.Pos+FVector(160,0,153);
            ScreenLights(F,S,Camera);
            if(!Check(Lamp.CutAway,TEXT("lamp between camera and operator is hidden")))return;
            Camera.Location=Lamp.Pos+FVector(-158,0,153);
            ScreenLights(F,S,Camera);
            if(!Check(!Lamp.CutAway&&!Lamp.Dial->bHiddenInGame&&!Lamp.Finial->bHiddenInGame&&!Lamp.Halo->bHiddenInGame,
                TEXT("lamp returns after clearance")))return;
            F.Tune[6]=0.f;
            DriveLights(F,S);
            if(!Check(Lamp.Dial->GetRelativeRotation().IsNearlyZero()&&Lamp.Finial->GetRelativeRotation().IsNearlyZero()&&
                Lamp.Finial->GetRelativeLocation().Z==234.&&Lamp.Crown->GetRelativeLocation().Z==195.,
                TEXT("quiet mode still communicates the lock")))return;
            if(!Check(F.P->SaveRevision()==0,TEXT("temporary lamp practice")))return;
            Run.Closed=true;
            UE_LOG(LogTemp,Display,TEXT("Docklight complete PASS posts=3 parts=15 faces=17424 channel=1 loss=1 resumed=1 raised=1 clearance=4 quiet=1 writes=0"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxPicket")))
    {
        // Force the order schedule in this disposable harbor only. Let the
        // normal combat loop run between the three close-range drills.
        const auto Group=[&](int32 Index)
        {
            for(auto& Bot:F.Bots)if(Bot.Actor)Bot.Actor->Destroy();
            F.Bots.Reset();
            F.HP=F.P->MaxHP();
            F.Shield=0.f;
            S.Task=3;
            S.Ticket=0;
            S.TriedRail=true;
            S.RailDuty=0.f;
            S.Notice=S.Breath=0.f;
            S.Call.Cool=0.f;
            S.Call.Number=Index;
            UpdateDistrict(F,S,.017f);
            if(!Check(S.Call.Live()&&F.Bots.Num()==4&&S.Sentries[0].IsValid()&&S.Call.Limit==6.6f,
                TEXT("street patrol has a six-second counter window")))return false;
            for(int32 I=0;I<F.Bots.Num();++I)
            {
                auto& B=F.Bots[I];
                const double Spread[4]={230.,-410.,-680.,635.};
                B.Pos=B.Prev=F.Nav.OnFloor(FVector(2090+155*I,Spread[I],0));
                B.Actor->SetActorLocation(B.At(85));
                B.Attack=12.f;
                B.HP=B.Max*=20.f;
            }
            return true;
        };
        if(Tap(.62f))
        {
            Run.Barricade=Replay::Rail(F);
            Replay::Place(F,FVector(625,0,0));
            PC.SetControlRotation(FRotator::ZeroRotator);
            if(!Check(Traverse(F,PC,true)&&S.InCover&&S.Wall.Low(),TEXT("picket low cover")))return;
            if(!Group(0))return;
        }
        if(Tap(1.03f))
        {
            if(!Check(S.Call.Live()&&!S.Call.Blocked,TEXT("no interrupt before cover block")))return;
            Shot(TEXT("Signal"));
        }
        if(Tap(1.3f))
        {
            if(!Check(!Protected(F,{ImpactCue::EKind::Blast,FVector(1,0,0)})&&
                      !Protected(F,{ImpactCue::EKind::Bolt,FVector(-1,0,0)})&&!S.Call.Blocked&&
                      Protected(F,{ImpactCue::EKind::Beam,FVector(1,0,0)})&&S.Call.Blocked,
                      TEXT("front beam invokes deflection, rear hits and blasts skip")))return;
            UpdateDistrict(F,S,.017f);
            if(!Check(!S.Call.Live()&&!S.Call.Available()&&F.Bots.Num()==4&&F.Shield>=.109f*F.P->MaxHP()&&
                !F.Bots.ContainsByPredicate([](const FHostile& B){return B.Stun<2.f;}),TEXT("four defenders stunned by a block")))return;
            Shot(TEXT("Turn"));
        }
        if(Tap(1.97f))
        {
            if(!Group(1))return;
            F.Shield=.67f*F.P->MaxHP();
            F.Bots.Swap(0,3);
            if(!Check(F.Bots[3].Actor==S.Sentries[0].Get(),TEXT("captain tracked through reordering")))return;
            F.Damage(3,F.Bots[3].Max*32.f,true);
            UpdateDistrict(F,S,.017f);
            if(!Check(!S.Call.Live()&&!S.Call.Available()&&F.Shield>=.669f*F.P->MaxHP()&&
                 F.Bots.ContainsByPredicate([](const FHostile& B){return B.Stun>=1.3f&&B.HP>0.f;}),
                 TEXT("captain defeated, escorts stunned, stronger shield intact")))return;
        }
        if(Tap(2.54f))
        {
            if(!Group(2))return;
            S.Call.Time=.012f;
            UpdateDistrict(F,S,.017f);
            UpdateDistrict(F,S,.017f);
            if(!Check(!S.Call.Live()&&F.Bots.Num()==6&&F.Shield==0.f&&S.Call.Cool>17.f,
                 TEXT("one missed call adds exactly two reinforcements")))return;
            Shot(TEXT("Relief"));
        }
        if(Tap(3.1f))
        {
            if(!Group(3))return;
            S.Task=7;
            S.Call.Time=.001f;
            UpdateDistrict(F,S,.017f);
            if(!Check(!S.Call.Live()&&F.Bots.Num()==4&&F.Shield==0.f&&F.P->OutlandsTaken==0,
                 TEXT("last job cancels live orders at the boundary")))return;
            Run.Closed=true;
            UE_LOG(LogTemp,Display,TEXT("PicketTrial complete PASS crews=4 counters=2 relief=2 silent=1 stronger=1 writes=0"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Now>.55f&&Now<1.12f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<.82f?.85f:0.f);
    Press(.66f,EKeys::Gamepad_FaceButton_Left);
    Press(.87f,EKeys::F6);
    if(Tap(1.f)&&!Check(LeftShoulder&&FirstPerson&&!S.Third,TEXT("shoulder and FPS switch")))return;
    Press(1.12f,EKeys::F6);
    Press(1.28f,EKeys::Gamepad_DPad_Right);
    if(Tap(1.50f))
    {
        if(!Check(F.Chart&&F.Menu&&S.Cursor==Home,TEXT("atlas")))return;
        Shot(TEXT("02Atlas"));
    }
    Press(1.6f,EKeys::Gamepad_DPad_Right);
    Press(1.75f,EKeys::Gamepad_RightShoulder);
    if(Tap(1.91f))
    {
        if(!Check(S.Panel==1&&S.Cursor==Home+1,TEXT("local map")))return;
        const int32 LastGoal=S.LastGoal;
        const FVector LastRoute=S.RouteGoal;
        Survey(F,S);
        if(!Check(S.Preview.Ready()&&S.Preview.Pin==S.MapPin&&S.LastGoal==LastGoal&&S.RouteGoal.Equals(LastRoute)&&
            S.Preview.Metres>=FVector::Dist(S.Preview.Start,S.Preview.End)*.01-.1,TEXT("walking route preview preserves field guidance")))return;
        Shot(TEXT("03District"));
    }
    Press(2.02f,EKeys::Gamepad_FaceButton_Right);
    if(Tap(2.27f))
    {
        if(!Check(!F.Chart&&!F.Menu&&S.Third,TEXT("return to field")))return;
        const FVector South(-3030.,600.,0.);
        const auto Approach=FiringLane(F,South);
        if(!Check(Approach.Found()&&F.Nav.Connected(Approach.Seat)&&F.Nav.Connected(Approach.Threat),
            TEXT("low wall approach on the landing street")))return;
        const auto ReturnFire=FiringLane(F,South,&Approach.Threat);
        if(!Check(ReturnFire.Found()&&FBreadcrumbPath::Straight(F.Nav,F.Nav.OnFloor(F.GetActorLocation()),ReturnFire.Approach)&&
            FBreadcrumbPath::Straight(F.Nav,ReturnFire.Approach,ReturnFire.Seat),
            TEXT("visible target offers a clear route to cover")))return;
        F.Evade=50.f;
        Run.Barricade=Replay::Rail(F);
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
        if(!Check(Traverse(F,PC,true)&&S.InCover&&S.Wall.Low(),TEXT("cover latch")))return;
    }
    if(Tap(2.86f))
    {
        const bool Front=Protected(F,{ImpactCue::EKind::Bolt,FVector(1,0,0)});
        const bool Rear=Protected(F,{ImpactCue::EKind::Bolt,FVector(-1,0,0)});
        const bool Radius=Protected(F,{ImpactCue::EKind::Blast,FVector(1,0,0)});
        if(!Check(Front&&!Rear&&!Radius,TEXT("frontal protection only")))return;
        const auto Escape=Dodge(F,FVector::ForwardVector);
        if(!Check(Escape.IsNormalized()&&(Escape|S.Wall.Normal)>.99,TEXT("neutral dodge retreats from cover")))return;
        Shot(TEXT("04Cover"));
    }
    if(Tap(3.14f))
    {
        F.PadFeel.Move.Y=1.;
        if(!Check(Traverse(F,PC,true)&&S.Vault.Active(),TEXT("vault start")))return;
    }
    if(Tap(4.04f))
    {
        if(!Check(!S.InCover&&!S.Vault.Active()&&F.GetActorLocation().X>790.,TEXT("vault landing")))return;
        if(auto* A=Run.Barricade.Get())A->Destroy();
        Replay::Place(F,S.Marker[Cache].Pos);
    }
    if(Tap(4.25f)&&!Check(Has(F.P->OutlandsSalvage,Home)&&F.P->XP!=Run.StartXP,TEXT("one-shot cache")))return;
    for(int32 I=0;I<3;++I)
    {
        const float T=4.42f+I*.47f;
        if(Tap(T))
        {
            Replay::Place(F,S.Marker[I].Pos);
            S.Point=I;S.Hold=Channel(S.Kind)-.055f;
        }
        if(Tap(T+.26f)&&!Check((F.P->OutlandsJobs[Home]&Bit(I))!=0,TEXT("objective saved")))return;
    }
    if(Tap(5.88f))
    {
        if(!Check(S.Task==7&&!S.BossUp&&!S.Swarm.Active()&&!S.Paid(F.P->OutlandsTaken),
                  TEXT("three lamps alone do not start the dock assault")))return;
        Replay::Place(F,S.Marker[Depot].Pos);
        Run.Dock.Entered=F.Clock;
        Run.Dock.KillsAtStart=F.P->Kills;
        return;
    }
    if(Tap(6.13f))
    {
        if(!Check(S.Task==7&&S.BossUp&&S.Leader.IsValid(),TEXT("guardian called")))return;
        if(!Check(Replay::GuardianView(F,PC,S),TEXT("guardian clear of scenery")))return;
    }
    if(Tap(6.44f))
    {
        if(!Check(Replay::Character(S),TEXT("field body, weapon and materials")))return;
        Shot(TEXT("05Guardian"));
    }
    if(Tap(6.55f))
    {
        for(int32 I=0;I<F.Bots.Num();++I)if(F.Bots[I].Actor==S.Leader.Get())
        {
            F.Damage(I,F.Bots[I].Max*.58f,true);break;
        }
    }
    if(Tap(6.88f))
    {
        if(!Check(S.Phase>0,TEXT("guardian phases")))return;
        if(!LineTrial)
        {
            // Start one class XP shy of a point milestone. Only the real
            // guardian takedown may issue the in-game promotion.
            const int32 Job=F.P->Calling();
            const int32 Missing=FluxMastery::Target(3)-1-F.P->Vocation.XP(Job);
            if(Missing>0)F.P->Vocation.Gain(Job,Missing);
            if(!Check(ReadClass(F).Rank==2&&ReadClass(F).Fill>.96f,
                TEXT("class mastery near third rank")))return;
        }
        for(int32 I=0;I<F.Bots.Num();++I)if(F.Bots[I].Actor==S.Leader.Get())
        {
            F.Damage(I,F.Bots[I].Max*32.f,true);break;
        }
    }
    if(LineTrial&&Now>=7.28f)
    {
#include "OutlandsLineTrial.inl"
        return;
    }
    if(Tap(7.29f))
    {
        if(!Check(!S.BossUp&&!F.Clear&&Has(F.P->OutlandsTaken,Home)&&F.P->Wave==Run.StartWave+1,
            TEXT("district remains explorable")))return;
        const auto Grade=ReadClass(F);
        Run.Merit=F.P->Vocation.XP(F.P->Calling());
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands rank=%d classxp=%d progress=%.4f skill=%d echo=%d"),
            Grade.Rank,Run.Merit,Grade.Fill,int(Grade.Skill),int(Grade.Echo));
        if(!Check(Grade.Rank==3&&Grade.Fill>0.f&&Grade.Fill<1.f&&Grade.Promoted&&Grade.Skill&&Grade.Echo,
            TEXT("guardian awards class promotion and two point types")))return;
        if(!Check(Replay::RejectChanges(F,S),TEXT("reject changed class finish dye and fallen rig")))return;
        // The replay skips the grind to level five. Use the live Waymark
        // rules for the first full charge, then take the standard crossing.
        Run.OldLevel=F.P->Level;
        F.P->Level=5;
        F.Waymarks={};
        F.Waymarks.Earn(F,4,false);
        if(!Check(F.Waymarks.Meter.Full(5)&&Replay::SpendOnce(F),
            TEXT("travel pass cannot replay or cross profiles slots and regions")))return;
        Run.Traveller=S.Rig.Actor();
        Replay::Place(F,S.Marker[Gate+1].Pos);
        if(!Check(GateHere(F,S)==1,TEXT("distinct east approach")))return;
    }
    Press(7.49f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(7.75f))
    {
        if(!Check(F.Chart&&S.Extract&&S.Confirmed==Home+1,TEXT("crossing requires consent")))return;
        Shot(TEXT("06Crossing"));
    }
    Press(7.9f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(8.25f))
    {
        if(!Check(S.Site==Home+1&&S.EnteredFrom==3&&Has(F.P->OutlandsTaken,Home)&&
            F.P->OutlandsJobs[Home]==7&&Replay::Placed(F,S)&&
            FVector::DistSquared2D(F.GetActorLocation(),S.Marker[Gate+3].Pos)>300.*300.,TEXT("arrival and retained jobs")))return;
        if(!Check(Replay::Arrived(F,S,Run),TEXT("gate retains operator rig and sightline")))return;
        if(!Check(ReadClass(F).Promoted&&F.P->Vocation.XP(F.P->Calling())==Run.Merit,
            TEXT("class promotion survives crossing once")))return;
        if(!Check(F.Waymarks.Meter.Progress==FluxWaymark::Target(5)&&!F.Waymarks.Used,
            TEXT("waymark keeps one full charge through east gate")))return;
        Shot(TEXT("07Arrival"));
    }
    Press(8.32f,EKeys::Gamepad_LeftShoulder);
    if(Tap(8.43f)&&!Check(F.Waymarks.Used==1&&!F.Waymarks.Meter.Progress&&F.Heal>0.f&&F.Shield>0.f,
        TEXT("Xbox heal spends charge on shelter")))return;
    Press(8.48f,EKeys::Gamepad_DPad_Right);
    Press(8.72f,EKeys::Gamepad_DPad_Left);
    Press(8.93f,EKeys::Gamepad_FaceButton_Left);
    if(Tap(9.13f)&&!Check(F.Chart&&S.Confirmed==Home&&!S.Extract,TEXT("unlocked fast travel")))return;
    Press(9.27f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(9.48f))
    {
        const auto Dock=S.Marker[Depot].Pos;
        for(int32 Arc=0;Arc<12;++Arc)
        {
            const auto Floor=F.Nav.OnFloor(Dock+FRotator(0,158.+Arc*30.,0).Vector()*829.);
            if(!F.Nav.Connected(Floor)||F.GetWorld()->LineTraceTestByChannel(Floor+FVector(0,0,156),
               Dock+FVector(0,0,180),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            Replay::Place(F,Floor);
            PC.SetControlRotation((Dock+FVector(0,0,23.)-Floor).Rotation());
            break;
        }
    }
    if(Tap(9.68f))
    {
        if(!Check(S.Site==Home&&S.Area==Run.HomeArea&&S.Task==7&&!S.Marker[Cache].Actor.IsValid()&&
            F.P->Wave==Run.StartWave+1&&F.P->OutlandsSeen==(Bit(Home)|Bit(Home+1)),TEXT("safe backtracking")))return;
        if(!Check(Replay::Arrived(F,S,Run),TEXT("fast travel reuses healthy rig")))return;
        if(!Check(!F.Waymarks.Meter.Progress&&!F.Waymarks.Used,
            TEXT("fast travel never restores spent waymark")))return;
        if(!Check(S.SignalWheel.IsValid()&&S.SupplySkiff.IsValid()&&
            S.SignalWheel->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
            S.SupplySkiff->GetRelativeLocation().Z>390.,TEXT("restored service without new blockers")))return;
        Shot(TEXT("08Restored"));
    }
    Press(9.94f,EKeys::Gamepad_DPad_Right);
    if(Now>10.07f&&Now<10.70f)Axis(EKeys::Gamepad_RightTriggerAxis,Now>10.21f&&Now<10.49f?.86f:0.f);
    if(Tap(10.58f))
    {
        if(!Check(F.Chart&&S.Cursor==Home+Shore,TEXT("Xbox trigger to Stormreach")))return;
        Shot(TEXT("09Stormreach"));
    }
    Press(10.75f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(11.06f))
    {
        if(!Check(!F.Chart&&S.Focus==Home+Shore&&S.Current==Gate+2,TEXT("cross-shore route")))return;
        // Put the test operator at the ferry. The actual crossing below is
        // entered and confirmed through Xbox controls and retains this pin.
        F.P->Hero=0;
        F.Deck.Selected=0;
        F.BadgeSwap();
        if(!Check(!S.Rig.CanTravel(F),TEXT("operator change invalidates travel rig")))return;
        F.P->OutlandsSite=22;
        F.Sector();
        return;
    }
    if(Tap(12.21f))
    {
        if(!Check(S.Site==22&&Ferry(S.Site,2)&&S.Focus==Home+Shore,TEXT("ferry marker")))return;
        if(!Check(!Run.Traveller.IsValid()&&F.P->Hero==0&&S.Rig.CanTravel(F)&&Replay::Character(S),
            TEXT("reset releases prior actor and equips Vega")))return;
        if(!Check(!ReadClass(F).Promoted&&F.P->Vocation.XP(F.P->Calling())==Run.Merit,
            TEXT("class promotion expires without duplicate XP")))return;
        F.Waymarks.Earn(F,5,true);
        if(!Check(F.Waymarks.Meter.Progress==6,TEXT("boss credits six waymark marks")))return;
        Run.Traveller=S.Rig.Actor();
        Replay::Place(F,S.Marker[Gate+2].Pos);
    }
    Press(12.43f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(12.64f)&&!Check(F.Chart&&S.Extract&&S.Confirmed==27,TEXT("Xbox board ferry")))return;
    Press(12.81f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(13.17f))
    {
        if(!Check(S.Site==27&&S.Focus==Home+Shore&&S.EnteredFrom==0&&
            S.Current==Gate+2&&Replay::Placed(F,S),TEXT("opposite ferry and retained waypoint")))return;
        if(!Check(Replay::Arrived(F,S,Run),TEXT("ferry retains Vega rig and sightline")))return;
        if(!Check(F.Waymarks.Meter.Progress==6&&!F.Waymarks.Meter.Full(5),
            TEXT("ferry transfers partial charge unchanged")))return;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands waymark full=%d spent=1 restored=0 ferry=%d isolated=1"),
            FluxWaymark::Target(5),F.Waymarks.Meter.Progress);
        Shot(TEXT("10Landing"));
    }
    if(Now>13.35f&&Now<14.39f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<14.24f?.86f:0.f);
    for(float Time:{13.48f,14.16f})if(Tap(Time))
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_FaceButton_Left,Time<14.f?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(Tap(14.49f))
    {
        if(!Check(FirstPerson&&!S.Third,TEXT("Xbox hold changes perspective")))return;
        // Return to the restored launch sector and choose the rival signal
        // through the normal district map. The profile stays isolated.
        FirstPerson=false;
        F.P->Level=Run.OldLevel;
        F.P->Hero=48;
        F.Deck.Selected=48;
        F.BadgeSwap();
        Track=INDEX_NONE;
        F.P->OutlandsSite=Home;
        F.Sector();
        return;
    }
    Press(14.93f,EKeys::Gamepad_DPad_Right);
    if(Tap(14.86f)&&!Check(!Run.Traveller.IsValid()&&S.Rig.Actor()&&F.P->Hero==48,
        TEXT("reset releases hidden ferry actor")))return;
    if(Tap(14.86f)&&!Check(!F.Waymarks.Meter.Progress&&!F.Waymarks.Used,
        TEXT("fresh deployment clears waymark charge")))return;
    Press(15.17f,EKeys::Gamepad_RightShoulder);
    if(Tap(15.36f))
    {
        if(!Check(F.Chart&&S.Panel==1&&S.ClaimAt(S.MapPin)&&!S.Rival.Running&&F.P->OutlandsRivals==0,
            TEXT("Xbox optional rival marker")))return;
        Survey(F,S);
        if(!Check(S.Preview.Ready()&&S.Preview.Pin==S.Claim&&S.Preview.End.Equals(F.Nav.OnFloor(S.Marker[S.Claim].Pos),5.),
            TEXT("Xbox rival route preview")))return;
        Shot(TEXT("11Rivals"));
    }
    Press(15.57f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(15.81f))
    {
        if(!Check(!F.Chart&&S.ClaimAt(S.Marked)&&S.Current==S.Claim,TEXT("rival tracking")))return;
        F.Evade=40.f;
        Replay::Place(F,S.Marker[S.Claim].Pos);
    }
    if(Tap(17.38f))
    {
        if(!Check(S.Rival.Running&&S.Hunted==S.Claim&&S.Leader.IsValid()&&F.Bots.Num()>=2&&
            S.Rival.Remaining>20.f&&!JumpReady(F,S,Home+1),TEXT("captain and escort at restored site")))return;
        Run.Barricade=Replay::Rail(F);
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
    }
    Press(17.53f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(18.07f))
    {
        if(!Check(S.InCover&&!Protected(F,{ImpactCue::EKind::Bolt,FVector(-1,0,0)})&&
            Protected(F,{ImpactCue::EKind::Beam,FVector(1,0,0)}),TEXT("Xbox cover blocks rival signal")))return;
    }
    if(Tap(18.36f))
    {
        const FHostile* Lead=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==S.Leader.Get();});
        if(!Check(S.Rival.Blocks==1&&S.Rival.Jammed>2.f&&Lead&&Lead->Stun>0.f&&
            Lead->HP<=Lead->Max*.751f,TEXT("jam holds timer and cracks shield")))return;
        Shot(TEXT("12Jam"));
    }
    if(Tap(18.63f))
    {
        ReleaseCover(F,S);
        if(auto* A=Run.Barricade.Get())A->Destroy();
        for(int32 I=0;I<F.Bots.Num();++I)if(F.Bots[I].Actor==S.Leader.Get())
        {
            F.Damage(I,F.Bots[I].Max*32.f,true);break;
        }
    }
    if(Tap(19.11f))
    {
        if(!Check(F.P->OutlandsRivals==Bit(Home)&&F.P->OutlandsTaken==Bit(Home)&&S.Claim<0&&
            !S.Rival.Running&&S.Hunted<0&&F.P->Wave==Run.StartWave+1,TEXT("secured cargo keeps dock and wave")))return;
        TArray<uint8> Stream;
        if(!Check(UGameplayStatics::SaveGameToMemory(F.P,Stream),TEXT("rival save in memory")))return;
        const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Stream));
        if(!Check(Copy&&Copy->OutlandsRivals==Bit(Home)&&Copy->OutlandsJobs[Home]==7&&
            Watch(Home+1,Copy->OutlandsTaken,Copy->OutlandsRivals)==1,TEXT("rival claim restored and shared with neighbors")))return;
        F.Sector();
        return;
    }
    if(Tap(19.63f))
    {
        if(!Check(S.Site==Home&&S.Claim<0&&!S.Rival.Running&&S.Current>=Gate&&
            F.P->OutlandsRivals==Bit(Home),TEXT("no duplicate rival payout")))return;
        Run.Barricade=Replay::Rail(F);
        Run.Bulkhead=Replay::Rail(F);
        auto* Back=Run.Bulkhead.Get();
        if(!Check(Back!=nullptr,TEXT("camera fixture")))return;
        Back->SetActorLocation(FVector(500,0,131.));
        Back->SetActorScale3D(FVector(.55,5.,3.18));
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
    }
    Press(19.85f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(20.16f))
    {
        FMinimalViewInfo V,Again;
        F.CalcCamera(.016f,V);
        F.CalcCamera(.016f,Again);
        Run.Corner=FVector::Dist2D(V.Location,F.GetActorLocation());
        if(!Check(S.InCover&&S.Third&&S.Arm<.55&&Replay::ClearView(F,S,V)&&V.Location.X>527.5&&
            FVector::DistSquared(V.Location,Again.Location)<.01,TEXT("swept shoulder in tight space")))return;
        const auto Escape=Dodge(F,FVector::ForwardVector);
        if(!Check(Escape.IsNormalized()&&FMath::Abs(Escape.Y)>.85&&(Escape|S.Wall.Normal)>-.01,
            TEXT("boxed dodge chooses open side")))return;
        auto* Roof=Replay::Rail(F);
        Roof->SetActorLocation(FVector(785,0,238.));
        Roof->SetActorScale3D(FVector(4.,4.,.37));
        F.PadFeel.Move.Y=1.;
        const bool Blocked=Traverse(F,PC,true);
        Roof->Destroy();
        F.PadFeel.Move.Y=0.;
        if(!Check(Blocked&&S.InCover&&!S.Vault.Active()&&S.BlockedVault>0.f,
            TEXT("blocked vault retains cover")))return;
    }
    if(Tap(20.38f))
    {
        const bool Previous=F.PadLink.PreviewGuard;
        const bool Side=LeftShoulder;
        const bool FirstBeforeCut=FirstPerson;
        const bool PreviousLens=F.Rejoin.LensBlocked,PreviousFire=F.Rejoin.BlockPad;
        for(int32 Lost=0;Lost<2;++Lost)
        {
            S.Tempt=Lost?.52f:.15f;
            F.Rejoin.LensBlocked=Lost==0;
            F.Rejoin.BlockPad=Lost==1;
            const bool Notified=PadInterrupted(F);
            MapInput(F,PC,.016f);
            F.Rejoin.LensBlocked=PreviousLens;
            F.Rejoin.BlockPad=PreviousFire;
            if(!Check(Notified&&S.Tempt==0.f&&Side==LeftShoulder&&FirstBeforeCut==FirstPerson&&S.InCover&&!F.Menu,
                Lost?TEXT("fire device loss cancels shoulder hold"):TEXT("aim device loss cancels shoulder tap")))return;
        }
        F.PadLink.PreviewGuard=true;
        S.Tempt=.15f;
        const bool Consumed=Traverse(F,PC,true)&&Move(F,PC,FVector(-1,0,0),.016f);
        Frame(F,PC,.016f);
        F.PadLink.PreviewGuard=Previous;
        if(!Check(Consumed&&S.InCover&&!S.Vault.Active()&&S.Release.Fenced&&S.Tempt==0.f&&
           Side==LeftShoulder,TEXT("disconnect ignores release and turn")))return;
    }
    if(Now>20.55f&&Now<21.87f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<21.73f?.88f:0.f);
    if(Tap(20.91f))
    {
        FMinimalViewInfo V;
        F.CalcCamera(.016f,V);
        Run.Optic=V.FOV;
        if(!Check(S.InCover&&F.Aim>.8f&&S.Duck<.15f&&!S.Release.Fenced&&
            V.FOV<80.f&&Replay::ClearView(F,S,V),TEXT("Xbox shoulder aim in tight space")))return;
    }
    if(Now>21.29f&&Now<21.75f)Axis(EKeys::Gamepad_LeftY,Now<21.47f?-1.f:0.f);
    if(Tap(21.68f))
    {
        if(!Check(!S.InCover&&!S.Vault.Active()&&F.Aim>.8f,TEXT("deliberate stick pull exits cover")))return;
        if(!Check(Dodge(F,FVector::ForwardVector).Equals(FVector::ForwardVector)&&
            Dodge(F,FVector::ZeroVector).Equals(FVector::ForwardVector)&&
            Dodge(F,FVector(0,-7,80)).Equals(-FVector::RightVector),
            TEXT("aimed retreat restores ordinary dodge")))return;
        if(auto* A=Run.Barricade.Get())A->Destroy();
        if(auto* A=Run.Bulkhead.Get())A->Destroy();
        Run.StartedYaw=F.GetControlRotation().Yaw;
    }
    if(Now>21.97f&&Now<22.73f)Axis(EKeys::Gamepad_RightX,Now<22.36f?.70f:0.f);
    if(Tap(22.51f))
    {
        Run.EndYaw=F.GetControlRotation().Yaw;
        const double Sweep=FMath::Abs(FRotator::NormalizeAxis(Run.EndYaw-Run.StartedYaw));
        FMinimalViewInfo V;
        F.CalcCamera(.016f,V);
        if(!Check(Sweep>8.&&Sweep<158.&&Replay::ClearView(F,S,V),
            TEXT("Xbox quick turn keeps true shot path")))return;
    }
    if(Tap(22.81f))
    {
        const double Drift=FMath::Abs(FRotator::NormalizeAxis(F.GetControlRotation().Yaw-Run.EndYaw));
        if(!Check(Drift<.2,TEXT("Xbox stops on neutral")))return;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands camera corner=%.2fcm ads=%.2fdeg turn=%.2fdeg drift=%.4fdeg"),
            Run.Corner,Run.Optic,FMath::Abs(FRotator::NormalizeAxis(Run.EndYaw-Run.StartedYaw)),Drift);
        Run.Barricade=Replay::Rail(F);
        Run.Bulkhead=Replay::Rail(F);
        Run.Barricade->SetActorLocation(FVector(740,-208,53));
        Run.Bulkhead->SetActorLocation(FVector(740,208,53));
        Replay::Place(F,FVector(625,-84,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
    }
    Press(23.04f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(23.26f)&&!Check(S.InCover&&S.Wall.Low(),TEXT("Xbox side entry")))return;
    if(Now>23.29f&&Now<24.04f)
    {
        Axis(EKeys::Gamepad_LeftX,Now<23.93f?1.f:0.f);
        if(S.Seam>0.f)
        {
            Run.Joined=true;
            Run.WrongBlock|=Protected(F,{ImpactCue::EKind::Bolt,FVector(1,0,0)});
        }
    }
    if(Tap(24.09f))
    {
        if(!Check(S.InCover&&S.Wall.Good()&&F.GetActorLocation().Y>35.&&Run.Joined&&
            !Run.WrongBlock&&S.Seam<=0.f,TEXT("Xbox adjoining rails without gap protection")))return;
        if(auto* A=Run.Bulkhead.Get())A->Destroy();
    }
    if(Tap(24.36f))
    {
        if(!Check(!S.InCover&&!S.Vault.Active()&&!S.Candidate.Good()&&
            !Protected(F,{ImpactCue::EKind::Bolt,FVector(1,0,0)}),TEXT("open lane releases cover")))return;
        if(auto* A=Run.Barricade.Get())A->Destroy();
        // Revisit the Glasswake ferry district with its untouched cache.
        if(!Check(!S.Freight.Offered()&&!S.SideMove.Runner.IsValid(),TEXT("home patrol exemption")))return;
        F.P->OutlandsSite=22;
        F.Sector();
        return;
    }
    if(Tap(24.68f))
    {
        if(!Check(S.Site==22&&S.Freight.Offered()&&!S.Freight.Active()&&!S.Paid(F.P->OutlandsSalvage)&&
            Valid(Neighbor(22,S.Freight.Exit)),TEXT("optional freight on a connected street")))return;
        F.Evade=50.f;
        S.Marked=Depot;
    }
    Press(24.86f,EKeys::Gamepad_DPad_Right);
    Press(25.08f,EKeys::Gamepad_RightShoulder);
    Press(25.28f,EKeys::Gamepad_DPad_Right);
    if(Tap(25.46f))
    {
        if(!Check(F.Chart&&S.Panel==1&&S.MapPin==Cache&&!S.Freight.Active(),TEXT("Xbox selects guarded cache")))return;
        Shot(TEXT("13Cargo"));
    }
    Press(25.63f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(25.93f))
    {
        if(!Check(!F.Chart&&S.Marked==Cache&&S.Freight.Active()&&!S.Freight.Chasing()&&
            S.Freight.Carrier.IsValid()&&S.Freight.Escort.IsValid(),TEXT("Xbox commissions cargo patrol")))return;
        Run.StartingCargo=S.Freight.Street[0];
    }
    if(Tap(26.4f)||Tap(28.33f))
    {
        auto& Load=S.Freight;
        if(!Check(Load.Active()&&Load.Carrier.IsValid(),TEXT("live freight carrier")))return;
        if(Now<27.f&&!Check(FVector::DistSquared2D(Load.Signal,Run.StartingCargo)>12.*12.,
            TEXT("moving guard follows street")))return;
        // Shorten only the waiting phase and move this trial player into
        // range on a connected pad. The patrol still uses the real AI.
        Load.Delay=.025f;
        bool Approach=false;
        for(double Radius:{1975.,1470.,910.,516.})for(int32 I=0;I<24&&!Approach;++I)
        {
            const auto Spot=F.Nav.OnFloor(Load.Signal+FRotator(0,15.*I,0).Vector()*Radius);
            if(!F.Nav.Connected(Spot)||!FBreadcrumbPath::Straight(F.Nav,Spot,Load.Signal)||
                FVector::DistSquared2D(Spot,S.Marker[Cache].Pos)<465.*465.)continue;
            Replay::Place(F,Spot);
            PC.SetControlRotation((Load.Signal-Spot).Rotation());
            Approach=true;
        }
        if(!Check(Approach,TEXT("freight approach clear")))return;
    }
    if(Tap(26.83f))
    {
        if(!Check(S.Freight.Chasing()&&S.Freight.Clock>0&&S.Current==Cache&&
            Destination(F,S,Cache).Equals(S.Freight.Signal),TEXT("moving cargo and trackable escape")))return;
        Shot(TEXT("14Chase"));
    }
    if(Tap(26.99f))
    {
        if(!Check(S.Freight.Chasing()&&S.Freight.Tenths()>0&&S.Freight.MetresToExit()>0&&
            S.Freight.Clock<S.Freight.Total,TEXT("cargo shows time and route left")))return;
        // The screenshot is queued for the previous frame. Only compress
        // the remaining clock after recording the live, unmodified chase.
        S.Freight.Clock=.05f;
    }
    if(Tap(27.18f))
    {
        if(!Check(S.Freight.Phase==FFreight::EPhase::Missed&&!S.Freight.Active()&&
            !S.Paid(F.P->OutlandsSalvage)&&S.Marker[Cache].Actor.IsValid(),TEXT("escaped cargo leaves regular cache")))return;
        F.Sector();
        return;
    }
    if(Tap(27.7f))
    {
        if(!Check(S.Freight.Offered()&&!S.Paid(F.P->OutlandsSalvage),TEXT("unclaimed freight can be replayed")))return;
        F.Evade=50.f;
        S.Marked=Cache;
    }
    if(Tap(28.61f))
    {
        if(!Check(S.Freight.Chasing()&&S.Freight.Carrier.IsValid(),TEXT("second cargo intercept")))return;
        for(int32 I=0;I<F.Bots.Num();++I)if(F.Bots[I].Actor==S.Freight.Carrier.Get())
        {
            F.Damage(I,F.Bots[I].Max*32.f,true);break;
        }
    }
    if(Tap(28.91f))
    {
        if(!Check(S.Freight.Sealed()&&!S.Paid(F.P->OutlandsSalvage)&&
            Destination(F,S,Cache).Equals(S.Marker[Cache].Pos),TEXT("cargo returns to original cache")))return;
        Run.BeforeCargo=F.P->Alloy;
        Replay::Place(F,S.Marker[Cache].Pos);
    }
    if(Tap(29.27f))
    {
        if(!Check(F.P->Alloy>=Run.BeforeCargo+70&&S.Paid(F.P->OutlandsSalvage)&&
            !S.Marker[Cache].Actor.IsValid()&&F.P->OutlandsRivals==Bit(Home),TEXT("bonus cargo paid once")))return;
        TArray<uint8> Stream;
        if(!Check(UGameplayStatics::SaveGameToMemory(F.P,Stream),TEXT("cache save in memory")))return;
        const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Stream));
        if(!Check(Copy&&Has(Copy->OutlandsSalvage,22)&&Has(Copy->OutlandsSalvage,Home),
            TEXT("normal and bonus cache claims restored")))return;
        F.Sector();
        return;
    }
    if(Tap(29.73f))
    {
        if(!Check(S.Paid(F.P->OutlandsSalvage)&&!S.Freight.Offered()&&!S.Marker[Cache].Actor.IsValid(),
            TEXT("cache cannot be farmed")))return;
        // Set up two ground contacts on a clear lane. Approach only after
        // the cover warning. The test uses the same scheduler and steering.
        for(int I=0;I<2;++I)F.AddBot(1);
        if(!Check(F.Bots.Num()>=2,TEXT("flank pair")))return;
        S.InCover=true;
        bool Found=false;
        const auto Here=F.Nav.OnFloor(F.GetActorLocation());
        for(int32 Angle=0;Angle<360&&!Found;Angle+=15)
        {
            S.Wall.Normal=FRotator(0,Angle,0).Vector();
            const auto EnemyStart=F.Nav.OnFloor(Here-S.Wall.Normal*905.);
            if(!F.Nav.Connected(EnemyStart))continue;
            for(auto& Enemy:F.Bots)Enemy.Pos=EnemyStart;
            S.SideMove.Held=3.3f;
            Flank(F,S,.02f);
            Found=S.SideMove.Runner.IsValid();
        }
        if(!Check(Found&&!S.SideMove.Ready()&&S.SideMove.Alert>1.5f,TEXT("cover flank gives warning")))return;
        auto* Runner=F.Bots.FindByPredicate([&](const auto& Bot){return Bot.Actor==S.SideMove.Runner.Get();});
        if(!Check(Runner!=nullptr,TEXT("one flank runner")))return;
        float Rate=1.f;
        bool Pursuing=true;
        FVector Way=FVector::ZeroVector;
        Steer(F,*Runner,Pursuing,Way,Rate);
        if(!Check(Pursuing&&Way.IsNearlyZero(),TEXT("flank respects warning interval")))return;
        Flank(F,S,1.72f);
        Steer(F,*Runner,Pursuing,Way,Rate);
        if(!Check(!Pursuing&&S.SideMove.Ready()&&!Way.IsNearlyZero()&&
            FBreadcrumbPath::Straight(F.Nav,Runner->Pos,S.SideMove.Target),TEXT("flank uses walkable side lane")))return;
        S.InCover=false;
        Flank(F,S,.02f);
        if(!Check(!S.SideMove.Ready()&&!S.SideMove.Runner.IsValid(),TEXT("leaving cover cancels flank")))return;
        F.P->OutlandsSite=Home;
        F.Sector();
        return;
    }
    if(Tap(30.12f))
    {
        // Cross the critical and last-fifth thresholds with a real hit,
        // then press X through normal field input. No displayed values
        // are overridden. The remaining shot history must fully expire.
        if(!Check(S.Site==Home&&F.P->Magazine()>=5&&F.Ready&&S.Third,TEXT("restored harbor for resource check")))return;
        F.Evade=0.f;
        F.SinceHit=8.f;
        F.HP=.49f*F.P->MaxHP();
        F.Shield=.16f*F.P->MaxHP();
        F.Ammo=F.P->Magazine()/5;
        F.TakeHit(.40f*F.P->MaxHP(),false,{ImpactCue::EKind::Bolt,FVector(1,-1,0)});
    }
    if(Tap(30.27f))
    {
        const auto V=CombatGauges::Vitals(F.HP,F.P->MaxHP(),F.Shield,F.LastImpact.PriorHP,F.LastImpact.PriorShield,
            F.SinceHit);
        const auto Clip=CombatGauges::Weapon(F.Ammo,F.P->Magazine(),F.Reload,F.P->ReloadTime());
        if(!Check(V.Critical&&V.Damage>0.f&&V.Absorbed>0.f&&V.Opacity>0.f&&F.LastImpact.Lost>0.f&&F.LastImpact.Blocked>0.f,
            TEXT("visible health and shield loss")))return;
        if(!Check(Clip.State==CombatGauges::EReserve::Low&&Clip.Notch==Clip.Fill,TEXT("last fifth warning")))return;
        Shot(TEXT("15Critical"));
    }
    Press(30.53f,EKeys::Gamepad_FaceButton_Left);
    if(Tap(30.94f))
    {
        const auto Clip=CombatGauges::Weapon(F.Ammo,F.P->Magazine(),F.Reload,F.P->ReloadTime());
        if(!Check(Clip.State==CombatGauges::EReserve::Cycling&&Clip.Tenths>0&&Clip.Fill>0.f&&Clip.Fill<1.f,
            TEXT("Xbox reload progress")))return;
        Shot(TEXT("16Reload"));
    }
    if(Tap(33.55f))
    {
        const auto V=CombatGauges::Vitals(F.HP,F.P->MaxHP(),F.Shield,F.LastImpact.PriorHP,F.LastImpact.PriorShield,
            F.SinceHit);
        if(!Check(V.Damage==0.f&&V.Absorbed==0.f&&F.Reload<=0.f&&F.Ammo==F.P->Magazine(),
            TEXT("loss history expires and magazine fills")))return;
        // Use the real Xbox path as well as the swept direction checks.
        // Keep LT held and the movement stick centered during each dodge.
        Run.Barricade=Replay::Rail(F);
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
        F.DashCD=0.f;
    }
    Press(33.78f,EKeys::Gamepad_FaceButton_Bottom);
    if(Now>33.99f&&Now<34.78f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<34.57f?.94f:0.f);
    if(Tap(34.30f)&&!Check(S.InCover&&F.Aim>.8f,TEXT("Xbox aimed cover before dodge")))return;
    Press(34.34f,EKeys::Gamepad_FaceButton_Right);
    if(Tap(34.84f))
    {
        if(!Check(!S.InCover&&!S.Vault.Active()&&F.DashCD>0.f&&F.GetActorLocation().X<510.,
            TEXT("Xbox neutral B retreats while aimed")))return;
        Run.Bulkhead=Replay::Rail(F);
        Run.Bulkhead->SetActorLocation(FVector(500,0,131.));
        Run.Bulkhead->SetActorScale3D(FVector(.55,5.,3.18));
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
        F.DashCD=0.f;
    }
    Press(35.14f,EKeys::Gamepad_FaceButton_Bottom);
    if(Now>35.36f&&Now<36.11f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<35.97f?.94f:0.f);
    if(Tap(35.67f)&&!Check(S.InCover&&F.Aim>.8f,TEXT("Xbox aimed cover against bulkhead")))return;
    Press(35.71f,EKeys::Gamepad_FaceButton_Right);
    if(Tap(36.21f))
    {
        const auto End=F.GetActorLocation();
        if(!Check(!S.InCover&&!S.Vault.Active()&&F.DashCD>0.f&&FMath::Abs(End.Y)>115.,
            TEXT("Xbox neutral B sidesteps blocked retreat")))return;
        if(auto* A=Run.Barricade.Get())A->Destroy();
        if(auto* A=Run.Bulkhead.Get())A->Destroy();
        Run.BeforeRadar=F.OutputCab.Applied;
        F.OutputCab.Applied.NorthUp=0;
        F.OutputCab.Applied.BoldMap=0;
        F.OutputCab.Applied.Compact=0;
        F.HP=F.P->MaxHP();
        F.Evade=8.f;
        Replay::Place(F,FVector::ZeroVector);
        S.Focus=Home+1;
        S.Marked=Gate+1;
        PC.SetControlRotation(FRotator(0,65,0));
        F.Zone(FVector(920.,870.,0.),395.f,12.f,6.f);
    }
    auto RadarReading=[&](bool North,bool Bold,bool Compact,const TCHAR* Label)
    {
        const auto View=MapStreets(F,S,nullptr,1166.f,117.f,1.f);
        const bool OK=RadarChecks(F,S)&&View.Fixed==North&&View.Bold==Bold&&View.Compact==Compact&&
            View.Heading>=60&&View.Heading<=70&&View.Hazards>=1&&View.Legs>=1&&
            S.Street.Ready()&&S.Street.Pin==Gate+1&&S.Current==Gate+1&&
            (S.Street.Bearing(S.Current,F.GetActorLocation())|
                (S.Street.Steps[1]-F.GetActorLocation()).GetSafeNormal2D())>.999;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands radar north=%d bold=%d compact=%d heading=%d hazards=%d legs=%d tris=%d clip=%d"),
            int(View.Fixed),int(View.Bold),int(View.Compact),View.Heading,View.Hazards,View.Legs,View.Triangles,int(View.Contained));
        ++Run.Readings;
        return Check(OK,Label);
    };
    if(Tap(36.95f))
    {
        if(!RadarReading(false,false,false,TEXT("follow radar routes to marked crossing")))return;
        Shot(TEXT("17Follow"));
    }
    if(Tap(37.09f))F.OutputCab.Applied.NorthUp=1;
    if(Tap(37.42f))
    {
        if(!RadarReading(true,false,false,TEXT("north radar rotates player and cone")))return;
        Shot(TEXT("18North"));
    }
    if(Tap(37.52f))
    {
        F.OutputCab.Applied.BoldMap=1;
        F.OutputCab.Applied.Compact=1;
    }
    if(Tap(37.81f))
    {
        if(!RadarReading(true,true,true,TEXT("compact bold radar keeps hazards")))return;
        Shot(TEXT("19Compact"));
    }
    Press(37.97f,EKeys::Gamepad_DPad_Right);
    if(Tap(38.20f))
    {
        if(!Check(F.Chart&&F.Menu&&S.Street.Ready(),TEXT("radar pauses under region chart")))return;
        Run.RadarAge=S.StreetAge;
        Run.RadarTarget=S.Street.End;
    }
    Press(38.32f,EKeys::Gamepad_RightShoulder);
    if(Tap(38.62f))
    {
        S.MapPin=Depot;
        Survey(F,S);
        TrackStreet(F,S,1.f);
        if(!Check(F.Chart&&F.Menu&&S.Panel==1&&S.Preview.Pin==Depot&&S.Street.Pin==Gate+1&&
            S.Street.End.Equals(Run.RadarTarget,.001)&&S.StreetAge==Run.RadarAge,
            TEXT("paused preview leaves street route untouched")))return;
    }
    Press(38.76f,EKeys::Gamepad_FaceButton_Right);
    // An isolated, stationary enemy fires the ordinary bolt. Use a fixed
    // distance of roughly one second's flight on each side of the drill.
    // Do not grant invulnerability, call TakeHit or simulate a block here.
    auto RailShot=[&](int32 Type,bool Peek,bool Launch)
    {
        const FVector Body=F.GetActorLocation();
        auto Unit=MakeUnique<FHostile>();
        Unit->Type=Type;
        Unit->Scale=1.f;
        Unit->HP=Unit->Max=90.f;
        Unit->Pos=Body+FVector(Type==3?1080.:1480.,0.,-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        Unit->Lock=RangedTarget(F,*Unit,Body);
        const auto Query=FCollisionQueryParams(NAME_None,false,&F);
        const auto ClearRay=[&](const FVector& From,const FVector& At)
        {
            return !F.GetWorld()->LineTraceTestByChannel(From,At,ECC_Visibility,Query);
        };
        const auto Sensor=Unit->At(115);
        const auto Port=Unit->At(128);
        const bool Lifted=Unit->Lock.Z>Body.Z+20.&&Unit->Lock.Z<Body.Z+60.;
        const bool Visible=ClearRay(Sensor,Unit->Lock)&&ClearRay(Port,Unit->Lock);
        if(ClearRay(Sensor,Body)||Lifted!=Peek||Visible!=Peek||(!Peek&&!Unit->Lock.Equals(Body)))return false;
        if(!Launch)return true;
        if(!F.Bolts.IsEmpty())return false;
        F.EnemyAttack(*Unit);
        const bool Tracks=F.Bolts.Num()==1&&F.Bolts[0].Pos.Equals(Port,.01)&&
            (F.Bolts[0].Velocity.GetSafeNormal()|(Unit->Lock-Port).GetSafeNormal())>.9999;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands rail type=%d body=%.1f aim=%.1f clear=%d track=%d"),
            Type,Body.Z,Unit->Lock.Z,int(Visible),int(Tracks));
        return Tracks;
    };
    if(Tap(39.15f))
    {
        if(!Check(!F.Chart&&!F.Menu&&S.Current==Gate+1&&S.Street.Pin==Gate+1&&Run.Readings==3,
            TEXT("radar returns to marked crossing")))return;
        F.OutputCab.Applied=Run.BeforeRadar;
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
        Run.Barricade=Replay::Rail(F);
        F.Evade=F.Shield=0.f;
        F.HP=F.P->MaxHP();
        F.SinceHit=8.f;
        F.LastImpact={};
    }
    Press(39.39f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(39.73f))
    {
        if(!Check(S.InCover&&S.Wall.Low()&&S.Duck>.7f&&RailShot(1,false,false)&&RailShot(3,false,false),
            TEXT("low cover hides a tucked chest")))return;
    }
    if(Now>39.84f&&Now<40.48f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<40.34f?.94f:0.f);
    if(Tap(40.16f))
    {
        const auto Tray=ReadSpells(F);
        if(!Check(Tray.Visible&&Tray.Slot[0].School==0&&Tray.Slot[1].School==1&&
            Tray.Slot[0].Affordable&&Tray.Slot[1].Affordable&&Tray.Mana==F.Magic.Mana,
            TEXT("Xbox LT shows both spells in cover")))return;
        if(!Check(S.InCover&&S.Wall.Low()&&F.Aim>.8f&&S.Duck<.2f&&RailShot(0,false,false),
            TEXT("peek leaves melee targeting unchanged")))return;
        if(!Check(RailShot(1,true,true),TEXT("gunner fires at exposed chest above rail")))return;
    }
    if(Tap(40.28f))Shot(TEXT("20Incoming"));
    if(Tap(41.39f))
    {
        if(!Check(!ReadSpells(F).Visible,TEXT("release LT restores support controls in cover")))return;
        if(!Check(F.Bolts.IsEmpty()&&F.Evade<=0.f&&S.InCover&&S.Duck>.7f&&S.Guard>0.f&&
            F.HP==F.P->MaxHP()&&F.LastImpact.Lost==0.f,TEXT("Xbox release ducks under live shot")))return;
        Shot(TEXT("21Tuck"));
    }
    if(Now>41.59f&&Now<43.74f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<43.54f?.94f:0.f);
    if(Tap(41.96f))
    {
        if(!Check(F.Aim>.8f&&S.Guard<=0.f&&RailShot(3,true,true),
            TEXT("skirmisher fires at the same opening")))return;
    }
    if(Tap(43.17f))
    {
        if(!Check(S.InCover&&F.Aim>.8f&&S.Guard<=0.f&&F.Bolts.IsEmpty()&&
            F.LastImpact.Lost+F.LastImpact.Blocked>0.f&&F.SinceHit<.6f,
            TEXT("holding aim leaves the chest exposed")))return;
        if(!Check(Run.Barricade.IsValid(),TEXT("rail available for tall cover drill")))return;
        Run.Barricade->SetActorLocation(FVector(740.,0.,155.));
        Run.Barricade->SetActorScale3D(FVector(.82,4.,3.1));
        Run.ExposedHP=F.HP;
        F.LastImpact={};
    }
    if(Tap(43.42f))
    {
        if(!Check(S.InCover&&S.Wall.Good()&&!S.Wall.Low()&&F.Aim>.8f&&RailShot(1,false,true),
            TEXT("tall cover occludes the standing chest")))return;
    }
    Press(44.70f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(44.95f))
    {
        if(!Check(F.Bolts.IsEmpty()&&S.Guard<=0.f&&F.HP>=Run.ExposedHP&&F.LastImpact.Lost+F.LastImpact.Blocked==0.f&&
            !S.InCover&&!S.Vault.Active(),TEXT("tall wall stops bolt and Xbox A releases")))return;
        if(auto* A=Run.Barricade.Get())A->Destroy();
        // Grant one Sun guard cape to the disposable test bag. Its cast,
        // shield and recovery must come from an actual held dash.
        namespace Gear=FluxAttire;
        const int32 Piece=Gear::Item(Gear::Cloak,Gear::Page+4);
        auto& Bag=F.P->Attire;
        if(!Check(ReadCape(F).Art==INDEX_NONE&&Bag.Stock.IsValidIndex(Piece),
            TEXT("no cape action on a plain outfit")))return;
        Bag.Stock[Piece]=1;
        if(!Check(Bag.Set(Gear::Cloak,Piece,2,0)&&!S.Rig.CanTravel(F),
            TEXT("equip sun guard and invalidate the previous outfit")))return;
        F.Ward.Kit.Weave.Bind(F);
        F.DashCD=F.Shield=0.f;
        Replay::Place(F,FVector(0,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
    }
    if(Tap(45.28f))
    {
        const auto Cue=ReadCape(F);
        if(!Check(Cue.Art==4&&Cue.Ready&&!Cue.Holding&&Cue.Cooldown==0.f,
            TEXT("equipped cape shows its hold gesture")))return;
        Shot(TEXT("22CapeReady"));
    }
    Press(45.49f,EKeys::Gamepad_FaceButton_Right);
    if(Tap(46.06f))
    {
        const auto Cue=ReadCape(F);
        if(!Check(!Cue.Ready&&!Cue.Holding&&Cue.Cooldown==0.f&&F.DashCD>0.f&&!F.Ward.Kit.Weave.Casts,
            TEXT("Xbox tap evades without consuming the cape")))return;
        // Shorten only the ordinary evade recovery between the two trials.
        F.DashCD=0.f;
        Replay::Place(F,FVector(0,0,0));
    }
    for(float Time:{46.34f,46.75f})if(Tap(Time))
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_FaceButton_Right,Time<46.5f?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(Tap(46.47f))
    {
        const auto Cue=ReadCape(F);
        if(!Check(Cue.Art==4&&Cue.Holding&&!Cue.Ready&&!F.Ward.Kit.Weave.Casts,
            TEXT("Xbox hold begins a cape gesture")))return;
    }
    if(Tap(46.89f))
    {
        const auto Cue=ReadCape(F);
        const auto& Weave=F.Ward.Kit.Weave;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands cape art=%d casts=%d seconds=%.3f shield=%.3f"),
            Cue.Art,Weave.Casts,Cue.Cooldown,F.Shield/F.P->MaxHP());
        if(!Check(Cue.Art==4&&!Cue.Holding&&!Cue.Ready&&Weave.Casts==1&&F.Shield>=.15f*F.P->MaxHP()&&
            Cue.Cooldown>11.f&&Cue.Cooldown<=12.f&&FMath::IsNearlyEqual(Cue.Cooldown,Weave.Rest-F.Age),
            TEXT("Xbox hold casts sun guard and shows live recovery")))return;
        Shot(TEXT("23CapeCast"));
    }
    if(Tap(47.48f))
    {
        const int32 Piece=FluxAttire::Item(FluxAttire::Cloak,FluxAttire::Page+1);
        auto& Bag=F.P->Attire;
        Bag.Stock[Piece]=1;
        const float End=F.Ward.Kit.Weave.Rest;
        if(!Check(Bag.Set(FluxAttire::Cloak,Piece,1,0),TEXT("change recovering cape")))return;
        F.Ward.Kit.Weave.Bind(F);
        const auto Cue=ReadCape(F);
        if(!Check(Cue.Art==1&&!Cue.Ready&&Cue.Cooldown>0.f&&F.Ward.Kit.Weave.Rest==End,
            TEXT("changed cape retains the cooldown")))return;
        if(!Check(Bag.Set(FluxAttire::Cloak,INDEX_NONE,0,0)&&ReadCape(F).Art==INDEX_NONE,
            TEXT("unequip removes the cape cue")))return;
        // Give Chain Lightning a live target in the same open sightline
        // as the cover trial. Both schools must use real mana and timers.
        Replay::Place(F,FVector(625,0,0));
        PC.SetControlRotation(FRotator::ZeroRotator);
        const int32 Previous=F.Bots.Num();
        F.AddBot(1);
        if(!Check(F.Bots.Num()==Previous+1&&F.P->SpellSlot(0)==0&&F.P->SpellSlot(1)==1&&
            !ReadSpells(F).Visible,TEXT("starter pair and visible spell target")))return;
        auto& Enemy=F.Bots.Last();
        Enemy.Pos=F.Nav.OnFloor(FVector(1790,0,0));
        Enemy.HP=Enemy.Max=2500.f;
        Enemy.Attack=8.f;
        Enemy.Stun=4.f;
        Run.LeftCasts=F.Magic.Casts[0];
        Run.RightCasts=F.Magic.Casts[1];
        Run.BeforeMana=F.Magic.Mana;
    }
    if(Now>47.56f&&Now<49.17f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<48.9f?.95f:0.f);
    if(Tap(47.76f))
    {
        const auto Tray=ReadSpells(F);
        if(!Check(Tray.Visible&&Tray.Slot[0].Cost==F.P->Spell(0).Cost&&Tray.Slot[1].Cost==F.P->Spell(1).Cost&&
            Tray.Slot[0].Seconds==0.f&&Tray.Slot[1].Seconds==0.f,TEXT("displayed costs match the spellbook")))return;
        TGuardValue<float> Empty(F.Magic.Mana,0.f);
        const auto Dry=ReadSpells(F);
        if(!Check(Dry.Visible&&!Dry.Slot[0].Affordable&&!Dry.Slot[1].Affordable,
            TEXT("empty mana dims both spells")))return;
    }
    Press(47.92f,EKeys::Gamepad_LeftShoulder);
    if(Tap(48.12f))
    {
        const auto Tray=ReadSpells(F);
        if(!Check(Tray.Visible&&F.Magic.Casts[0]==Run.LeftCasts+1&&F.Magic.Casts[1]==Run.RightCasts&&
            Tray.Slot[0].Seconds>0.f&&Tray.Slot[1].Seconds==0.f&&Tray.Mana<Run.BeforeMana&&F.Heal<=0.f,
            TEXT("Xbox LT LB spends mana on lightning only")))return;
    }
    Press(48.29f,EKeys::Gamepad_RightShoulder);
    if(Tap(48.63f))
    {
        const auto Tray=ReadSpells(F);
        const auto& Left=Tray.Slot[0];
        const auto& Right=Tray.Slot[1];
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands spells left=%d right=%d mana=%.2f after=%.2f timers=%.2f/%.2f"),
            F.Magic.Casts[0]-Run.LeftCasts,F.Magic.Casts[1]-Run.RightCasts,Run.BeforeMana,Tray.Mana,Left.Seconds,Right.Seconds);
        if(!Check(Tray.Visible&&F.Magic.Casts[0]==Run.LeftCasts+1&&F.Magic.Casts[1]==Run.RightCasts+1&&
            Left.Seconds>0.f&&Left.Seconds==F.Magic.Cooldown[0]&&Right.Seconds>0.f&&Right.Seconds==F.Magic.Cooldown[1]&&
            Tray.Mana==F.Magic.Mana&&Tray.Mana<Run.BeforeMana&&F.Pulse<=0.f,
            TEXT("Xbox LT RB adds fireball and keeps separate timers")))return;
        Shot(TEXT("24Spells"));
    }
    if(Tap(49.24f))
    {
        if(!Check(!F.SpellAim&&!ReadSpells(F).Visible&&F.Heal<=0.f&&F.Pulse<=0.f,
            TEXT("release LT restores heal and nova after both casts")))return;
        Run.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("FluxOutlands complete PASS checks=%d sites=4 cleared=1 shores=2 Xbox=1 crews=1 camera=1 freight=1 flank=1 gauges=1"),Run.Passing);
        FPlatformMisc::RequestExit(false);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOutlandsRules,"Flux.Outlands.Atlas",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOutlandsRules::RunTest(const FString&)
{
    using namespace Outland;
    int32 Bad=0;
    for(int32 Cycle=0;Cycle<9;++Cycle)
    {
        int64 Mask=0;
        for(int32 Start=0;Start<Sites;++Start)
        {
            Mask|=Bit((Card(Start,Cycle)-1)%Sites);
            for(int32 To=0;To<Sites;++To)
            {
                const FTrip Trip=Itinerary(Start,To);
                Bad+=int32(Trip.Legs!=Distance(Start,To)||Pop(Trip.Trail)!=Trip.Legs+1||!Has(Trip.Trail,To)||
                    (Trip.Transfer>=0)!=(Start/Shore!=To/Shore));
                int32 At=Start;
                for(int32 I=0;I<Distance(Start,To);++I)
                {
                    const int32 Way=Toward(At,To);
                    const int32 Next=Neighbor(At,Way);
                    Bad+=int32(!Valid(Next)||Neighbor(Next,Opposite(Way))!=At||
                        !Has(Trip.Trail,At)||(Ferry(At,Way)&&Trip.Transfer!=At));
                    At=Next;
                }
                Bad+=int32(At!=To);
            }
        }
        Bad+=int32(Mask!=All);
    }
    TestEqual(TEXT("9 regions, unique cards and reversible shortest paths"),Bad,0);
    int32 Failures=0,Legs=0,Ferries=0;
    int64 Settled=0;
    for(int32 Id=0;Id<Lines::Count;++Id)
    {
        const int32 Start=Lines::Site(Id,0);
        const auto Owned=Bit(Start);
        const int64 Finished=Lines::Prefix(Id,Lines::Stops);
        for(int32 M=0;M<32;++M)
        {
            int64 Raw=0,Expected=0;
            bool Open=true;
            for(int32 Slot=0;Slot<Lines::Stops;++Slot)
            {
                const int32 Place=Lines::Site(Id,Slot);
                if(M&(1<<Slot))Raw|=Bit(Place);
                else Open=false;
                if(Open)Expected|=Bit(Place);
            }
            Failures+=int32(Lines::Normalize(Raw,Owned)!=Expected||Lines::Normalize(Raw,0)!=0);
        }
        int64 Pass=Owned;
        for(int32 Slot=1;Slot<Lines::Stops;++Slot)
        {
            const int32 Here=Lines::Site(Id,Slot-1),There=Lines::Advance(Here);
            const int32 Way=Toward(Here,There);
            ++Legs;Ferries+=int32(Ferry(Here,Way));
            Failures+=int32(!Lines::CanArrive(Here,There,Opposite(Way),Pass,Owned)||
                Lines::CanArrive(Here,There,INDEX_NONE,Pass,Owned)||Lines::CanArrive(Here,There,Way,Pass,Owned));
            Pass|=Bit(There);
            Failures+=int32(Lines::Normalize(Pass,Owned)!=Pass||
                Lines::CanArrive(Here,There,Opposite(Way),Pass,Owned)||Lines::CanCollect(Here,Pass,Owned));
        }
        Failures+=int32(Pass!=Finished||Lines::Resume(Id,Pass,Owned)>=0||Lines::Shield(Start,Pass)<.119f);
        Settled|=Finished;
    }
    TestEqual(TEXT("Lantern Lines repair gaps, secure origins, replay and direction guards"),Failures,0);
    TestTrue(TEXT("Forty physical handoffs include all ferries and ten complete lines"),
        Legs==40&&Ferries==5&&Settled==All&&Lines::Finished(Settled)==10);
    TestTrue(TEXT("Negative, stale, late and revisited line profiles"),
        !Lines::Normalize(-1,All)&&!Lines::Normalize(All,0)&&Lines::Normalize(All,All)==All&&
        Lines::Normalize(All^Bit(27),All)==(All^Bit(27)^Bit(32))&&
        Lines::CanCollect(22,Bit(12)|Bit(17)|Bit(22),Bit(12))&&
        !Lines::CanCollect(22,All,All));
    for(uint32 Seed:{0u,757u,14239u,0xdeadbeefu})
    {
        for(int32 Cycle:{0,9,9990})
        {
            const FShoreMap Map(Seed,Cycle);
            bool Used[Breakshore::Count]{};
            for(int32 Row=Cycle;Row<Cycle+Zones;++Row)
            {
                for(int32 Site=0;Site<Sites;++Site)
                {
                    const int32 Wave=Map.Draw(Site,Row);
                    const int32 Id=Breakshore::Card(Layout(Seed,Wave),Wave);
                    Bad+=int32(Id<0||Id>=Breakshore::Count||Used[Id]||
                        Breakshore::Coast(Id)!=Water(Site,Row));
                    if(Id>=0&&Id<Breakshore::Count)Used[Id]=true;
                }
            }
        }
    }
    TestEqual(TEXT("Coastal routes retain 450 different districts per sweep"),Bad,0);
    for(int32 Seed=1;Seed<=160;++Seed)
    {
        int32 Counts[8]{};
        for(int32 Site=0;Site<Sites;++Site)
        {
            auto Kind=Job(Seed,Site,7);
            ++Counts[int32(Kind)];
            int32 State=0;
            for(int32 I=0;I<3;++I)
            {
                const int32 Next=Complete(Kind,State,I);
                Bad+=int32(Next==State||Complete(Kind,Next,I)!=Next);
                State=Next;
            }
            Bad+=int32(State!=7||Complete(Kind,State,3)!=7);
        }
        for(int32 I=0;I<8;++I)Bad+=int32(Counts[I]!=((I==0||I==7)?7:6));
    }
    TestEqual(TEXT("all orders present and progress idempotent"),Bad,0);
    for(uint32 Seed:{0u,19u,4157u,0xffffffffu})
    {
        for(int32 RegionId=0;RegionId<9;++RegionId)
        {
            int32 Groups[Fleets]{},Work[3]{};
            for(int32 Site=0;Site<Sites;++Site)
            {
                ++Groups[Fleet(Seed,Site,RegionId)];
                ++Work[PrizeSite(Seed,Site,RegionId)];
                Bad+=int32(Intercept(Site,0,0,false)||!Intercept(Site,All,0,false)||Intercept(Site,All,Bit(Site),false));
                Bad+=int32(Intercept(Site,All,0,true)!=(Site!=Home));
            }
            for(int32 N:Groups)Bad+=int32(N<8||N>9);
            for(int32 N:Work)Bad+=int32(N<16||N>18);
        }
    }
    TestEqual(TEXT("all crews and all claim sites are represented"),Bad,0);
    FRaceClock Clock;
    Clock.Start(5,0);
    const float Full=Clock.Remaining;
    for(int32 I=0;I<3;++I)
    {
        Clock.Block();Clock.Block();
        Bad+=int32(!Clock.Interrupt()||Clock.Interrupt()||Clock.Tick(3.5f)||Clock.Remaining!=Full);
    }
    Clock.Block();
    Bad+=int32(Clock.Interrupt()||!Clock.Tick(Full));
    Clock.Stop(false);
    Clock.Tick(7.f);
    Bad+=int32(Clock.Running||Clock.Cool!=7.f);
    Clock.Tick(7.1f);
    Bad+=int32(Clock.Cool!=0.f);
    Clock.Start(0,4);
    Bad+=int32(!Clock.Running||Clock.Blocks!=0||Clock.Remaining<=Full);
    TestEqual(TEXT("jam is bounded, missed cargo can be retried"),Bad,0);
    TestTrue(TEXT("only the dock or captured locations accept fast travel"),
        CanJump(0,Home,0)&&CanJump(Home,7,Bit(7))&&!CanJump(Home,7,0)&&!CanJump(3,3,All));
    TestTrue(TEXT("cover has a front and a flank"),
        FrontCover(1.,true,true)&&!FrontCover(-1.,true,true)&&!FrontCover(.9,false,true)&&!FrontCover(.9,true,false));
    TestTrue(TEXT("upper save bits and cross-shore travel"),
        Has(Bit(49),49)&&!Has(Bit(49),17)&&CanJump(29,49,Bit(49))&&
        OtherSide(OtherSide(48))==48&&Neighbor(24,2)==29&&Neighbor(29,0)==24&&Ferry(24,2));
    return true;
}
#endif
#endif
