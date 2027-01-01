#include "Lifeline.h"
#include "LifelinePrivate.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "LifelineAudit.h"
#include "Continuity.h"
namespace LifelineOps
{
static UFluxSave* EmptyProfile()
{
    struct FMemoryProfile final:FFluxStorage
    {
        int32 Journey()const override{return FluxJourney::Lifeline;}
        int32 ProfileIndex()const override{return 8;}
        EFluxRead Read(int32,TArray<uint8>& Data)override{Data.Reset();return EFluxRead::Missing;}
        bool Write(int32,const TArray<uint8>&)override{return false;}
    } Backend;
    return FFluxContinuity::Load(Backend);
}
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
#include "HighcourtArt.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLifelineTests,"Flux.Lifeline.Extraction",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLifelineTests::RunTest(const FString&)
{
    LifelineOps::Audit::FChecks C;
    const bool Passed=LifelineOps::Audit::Verify(C);
    if(!TestTrue(ANSI_TO_TCHAR(C.Reason),Passed))return false;
#if !UE_BUILD_SHIPPING
    if(!TestTrue(TEXT("Warden panel cancellation and visual parity"),HighcourtArt::CheckLookahead()))return false;
#endif
    auto* P=LifelineOps::EmptyProfile();
    P->JourneyId=FluxJourney::Lifeline;P->LifelineFreight=32;P->LifelineLosses=7;
    TArray<uint8> Data;
    if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
    auto* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    if(!TestNotNull(TEXT("Extracted profile"),Loaded))return false;
    return TestTrue(TEXT("Freight and loss history round trip"),Loaded->LifelineFreight==32&&Loaded->LifelineLosses==7);
}
#endif

#if !UE_BUILD_SHIPPING
#include "LifelineDeck.h"
#include "LifelineArmor.h"
#include "PetBond.h"
#include "AfterimageRig.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxLifelineTrial(AField& F,APlayerController& PC,float Before)
{
    using namespace LifelineOps;
    const auto* Args=FCommandLine::Get();
    int32 Depth=0;
    if(FParse::Value(Args,TEXT("FluxLifelineDepth="),Depth)||FParse::Param(Args,TEXT("FluxLifelineDepth"))||
       FParse::Param(Args,TEXT("FluxLifelineLean"))||FParse::Param(Args,TEXT("FluxLifelineDrift"))||
       FParse::Param(Args,TEXT("FluxLifelineLearner"))||FParse::Param(Args,TEXT("FluxLifelineRescuePilot"))||
       FParse::Param(Args,TEXT("FluxLifelineDepthShots")))
    {
        extern void FluxLifelineDepth(AField&,APlayerController&,float,int32,UFluxSave*(*)(),const TSharedPtr<LifelineOps::FRun>&);
        FluxLifelineDepth(F,PC,Before,Depth,&EmptyProfile,F.Lifeline.Live);
        return;
    }
    struct FFixture
    {
        TWeakObjectPtr<AField> Owner;
        int32 Phase=0,Checks=0,Photos=0,Freight=0,Losses=0,Hits=0,Shots=0,Mounted=0,Rescues=0;
        float Started=0,Hold=0,BeforeLane=0,TapAge=-1,PriorPulse=0;
        int32 PriorCasts=0,PriorBlade=0,Paid=0;
        uint32 PlanSeed=0;
        int32 Regular=0,Bodies=0,Stop=0,Coasts=0,Fronts=0,Layout=0,StartAmmo=0;
        TArray<int32> Stops;
        TSet<int32> Areas;
        bool Done=false,WheelSeen=false,Warmed=false,PilotAid=false,PartnerSeen=false,LiftPhoto=false,DepotLock=false;
        bool Standby=false,Prepared=false,StickSeen=false;
        bool Overlap=false,Berthed=false,Impact=false;
        FVector PreviousHull=FVector::ZeroVector;
    };
    static FFixture T;
    if(Before<=0||T.Owner.Get()!=&F){T=FFixture{};T.Owner=&F;}
    if(T.Done)return;
    const float Elapsed=F.Clock-T.Started,Dt=FMath::Max(.001f,F.Clock-Before);
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool LanceOrder=FParse::Param(Args,TEXT("FluxLanceShots"));
    const bool Sweep=FParse::Param(FCommandLine::Get(),TEXT("FluxLifelineSweep"));
    const bool Tour=Sweep||FParse::Param(FCommandLine::Get(),TEXT("FluxLifelineTour"));
    auto End=[&](bool Good,const TCHAR* Why)
    {
        T.Done=true;F.TrialFail|=!Good;
        if(!Good)
        {
            UE_LOG(LogTemp,Error,TEXT("LifelineTrial complete FAIL %s phase=%d t=%.2f checks=%d bots=%d HP=%.1f wave=%d"),
                Why,T.Phase,F.Clock,T.Checks,F.Bots.Num(),F.HP,F.P?F.P->Wave:-1);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial complete PASS t=%.2f checks=%d shots=%d squadFire=%d hits=%d freight=%d losses=%d"),
                F.Clock,T.Checks,T.Photos,T.Shots,T.Hits,T.Freight,F.P->LifelineLosses);
        }
        FPlatformMisc::RequestExit(false);
    };
    if(!F.TrialMode||!F.Test||F.Practice||F.Proof.Active||!F.P||F.P->JourneyId!=FluxJourney::Lifeline||
       !F.Lifeline.Live||F.TrialFail||F.Clock>(Sweep?205.f:Tour?125.f:88.f)){End(false,TEXT("fixture or timeout"));return;}
    auto& R=*F.Lifeline.Live;
    R.Budget=FParse::Param(FCommandLine::Get(),TEXT("FluxLifelineBudget"));
    auto Need=[&](bool Value,const TCHAR* Check)
    {
        ++T.Checks;
        if(!Value)End(false,Check);
        else UE_LOG(LogTemp,Display,TEXT("LifelineTrial OK %s"),Check);
        return Value;
    };
    auto Go=[&](int32 Phase){T.Phase=Phase;T.Started=F.Clock;};
    auto Warm=[&]()
    {
        double Setup=0;
        for(auto& A:R.Team)
        {
            Setup+=A.RigMS;
            A.Poses=A.Skipped=0;A.RigMS=0;
        }
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial poses before sample wave=%d totalMS=%.3f"),R.Wave,Setup);
    };
    auto BudgetReceipt=[&]()
    {
        const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineArmor"));
        int32 Parts=0,Batched=0,Sections=0,Faces=0,Lamps=0,Shadows=0,Poses=0,Skipped=0;
        double Duration=0;
        for(auto& A:R.Team)
        {
            if(!IsValid(A.Rig.Actor()))return Need(false,TEXT("budget missing squad body"));
            TInlineComponentArray<UProceduralMeshComponent*> Meshes(A.Rig.Actor());
            for(auto* Piece:Meshes)
            {
                ++Parts;Shadows+=Piece->CastShadow?1:0;
                const bool Coated=LifelineArmor::Batched(*Piece);
                Batched+=Coated?1:0;
                Sections+=Piece->GetNumSections();
                for(int32 J=0;J<Piece->GetNumSections();++J)
                {
                    const auto* Section=Piece->GetProcMeshSection(J);
                    if(!Section||Section->ProcIndexBuffer.IsEmpty()||Section->bEnableCollision)
                        return Need(false,TEXT("invalid squad section"));
                    Faces+=Section->ProcIndexBuffer.Num()/3;
                    if(!Coated)continue;
                    for(const auto& V:Section->ProcVertexBuffer)
                    {
                        if(V.Color.A)++Lamps;
                        if(V.Position.ContainsNaN()||!V.Normal.IsNormalized()||
                           V.UV1.X<0||V.UV1.X>1||V.UV2.Y<=0||V.UV2.Y>1||
                           (V.Color.A!=0&&V.Color.A!=255))
                            return Need(false,TEXT("invalid wardrobe stream"));
                    }
                }
            }
            Poses+=A.Poses;Skipped+=A.Skipped;Duration+=A.RigMS;
        }
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial budget wave=%d baseline=%d parts=%d shadows=%d batched=%d sections=%d faces=%d lamps=%d poses=%d skipped=%d poseMS=%.5f fire=%d"),
            R.Wave,int(Original),Parts,Shadows,Batched,Sections,Faces,Lamps/3,Poses,Skipped,
            Duration/FMath::Max(1,Poses),R.AlliedFire);
        return Need(Parts==Wing*(Afterimage::JointCount+1)&&Shadows==Parts&&Faces>70000&&
           (Original?Batched==0&&Sections>410:
            Batched==Wing*(Afterimage::JointCount-1)&&Sections<=145&&Lamps>0)&&
            Poses>0&&R.AlliedFire>0,TEXT("squad articulation and active combat budget"));
    };
    auto Photo=[&](const TCHAR* Name)
    {
        if(LanceOrder&&T.Phase!=117&&T.Phase!=119)return;
        if(!Photos||FScreenshotRequest::IsScreenshotRequested())return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            (FString(TEXT("Lifeline-"))+Name+TEXT(".png")),false,false);
        ++T.Photos;
    };
    auto Tracks=[&](int32 Slot,bool Visible,bool Fallen=false,bool Assigned=false)
    {
        FVector At(1.,2.,3.);
        bool DownNow=!Fallen,Personal=!Assigned;
        if(F.Lifeline.Track(Slot,At,DownNow,Personal)!=Visible||DownNow!=Fallen||Personal!=Assigned)return false;
        return Visible?Slot>=0&&Slot<Wing&&At.Equals(R.Team[Slot].Feet):At.IsZero();
    };
    auto Guest=[](const FHostile& B)
    {
        if(B.Patrol.Kind)return 100+int32(B.Patrol.Kind);
        if(B.Caravan.Kind)return 110+int32(B.Caravan.Kind);
        if(B.Court.Kind)return 120+int32(B.Court.Kind);
        return B.Maneuver.Enabled?130+int32(B.Maneuver.Kind):0;
    };
    auto Position=[&](FVector At)
    {
        F.SetActorLocation(At+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.Nav.Update(F.GetActorLocation());
    };
    auto Button=[&](FKey Key,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            Value,Dt,1,FPlatformTime::Cycles64()));
    };
    auto MoveEnemy=[&](FHostile& B,FVector Spot)
    {
        B.Pos=B.Prev=Spot;B.Actor->SetActorLocation(B.At(85));B.Wind=0;B.Attack=0;
        B.HP=B.Max=9000;
    };
    auto Defeat=[&](int32 I){if(F.Bots.IsValidIndex(I))F.Damage(I,F.Bots[I].Max*4.f,true);};
    auto Visit=[&]()
    {
        const int32 K=R.Carrying?Link:R.Manifest.JobIndex();
        const auto Site=R.Site[K];
        if(R.Job()==EJob::Listen)
        {
            for(int32 J=0;J<16;++J)
            {
                const auto Point=F.Nav.OnFloor(Site+FRotator(0,J*22.5,0).Vector()*410.);
                if(!F.Nav.Connected(Point)||!LifelineOps::Clear(F,Point+FVector(0,0,152),Site+FVector(0,0,116)))continue;
                Position(Point);break;
            }
            PC.SetControlRotation((Site+FVector(0,0,116)-F.Eye->GetComponentLocation()).Rotation());F.Aim=1.f;
            PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftTriggerAxis,
                1.f,Dt,1,FPlatformTime::Cycles64()));
        }
        else Position(Site);
        if(R.Hunting)Defeat(Find(F,R.Quarry));
    };
    if(T.Phase==0)
    {
        F.P=EmptyProfile();
        FieldPet::Enroll(*F.P);
        if(!Need(F.P->PetSlot==FieldPet::Gasket,TEXT("fresh Lifeline partner enrolled")))return;
        F.P->CampaignSeed=F.Seed;
        F.Ready=true;F.Menu=F.GateEnabled=false;F.Equip();F.Swap=0;
        Audit::FChecks C;
        if(!Need(Audit::Verify(C),TEXT("portable rules"))||!Need(R.Wave==1,TEXT("isolated fresh journey")))return;
        for(int32 I=0;I<Stations;++I)
        {
            if(I==Link&&!R.Route.UsesLink())continue;
            if(!Need(F.Nav.Connected(R.Site[I])&&R.Gear[I].Actor.IsValid(),TEXT("reachable physical objective")))return;
        }
        T.Losses=F.P->LifelineLosses;
        R.NextPair=500.f;R.Arrival(F,1);
        if(!Need(F.Bots.Num()==1,TEXT("ranged opponent")))return;
        MoveEnemy(F.Bots[0],FVector(1270,0,0));
        for(auto& A:R.Team)A.Grace=0;
        Go(1);return;
    }
    if(F.Dead&&T.Phase<13){End(false,TEXT("unexpected failure"));return;}
    if(T.Phase==1&&!T.PartnerSeen&&F.Pets.Id==FieldPet::Gasket&&F.Pets.Playing(F))
        T.PartnerSeen=!F.PetEscort.Source(F).IsNearlyZero();
    if(T.Phase<11||(LanceOrder&&T.Phase>=117&&T.Phase<=119))R.NextPair=500.f;
    if(R.Budget&&T.Phase==1&&!T.Warmed&&Elapsed>.28f){Warm();T.Warmed=true;}
    if(T.Phase==6&&R.Recovery>0&&R.Guard>=0&&R.Guard<Wing&&R.Rescue.To[R.Guard]==Wing&&
       R.Team[R.Guard].Supporting)T.PilotAid=true;
    if(T.Phase==1&&Elapsed>1.85f)
    {
        if(R.Budget&&!BudgetReceipt())return;
        float Moved=0;
        for(const auto& A:R.Team)
        {
            if(!Need(IsValid(A.Rig.Actor())&&A.Shots>0,TEXT("visible armed squadmate fired")))return;
            Moved+=A.Distance;
        }
        if(!Need(T.PartnerSeen,TEXT("visible permanent partner beside three allies"))||
           !Need(Moved>80&&R.AlliedFire>=3,TEXT("independent movement and fire"))||
           !Need(R.Hits>0,TEXT("enemy targeted teammate")))return;
        T.Hits=R.Hits;T.Shots=R.AlliedFire;
        Photo(TEXT("01-Squad"));Button(EKeys::Y,true);Go(2);
    }
    else if(T.Phase==2)
    {
        if(F.Lifeline.Wheel()&&!T.WheelSeen){T.WheelSeen=true;Photo(TEXT("02-Orders"));}
        if(Elapsed>.62f)
        {
            Button(EKeys::Y,false);
            if(!Need(T.WheelSeen,TEXT("hold opens wheel")))return;
            Go(3);
        }
    }
    else if(T.Phase==3&&Elapsed>.28f)
    {
        if(!Need(!F.Lifeline.Wheel()&&R.Order!=EOrder::Rally,TEXT("release issues order")))return;
        R.Command(F,ECall::Rally);
        R.Command(F,ECall::Barrage);
        if(!Need(R.Pulse==3&&R.Manifest.OrderCharge==0,TEXT("strike paid once")))return;
        R.Command(F,ECall::Shelters);
        if(!Need(R.Support==1,TEXT("overdraw blocked")))return;
        Go(4);
    }
    else if(T.Phase==4&&Elapsed>2.5f)
    {
        if(!Need(R.Pulse==0&&R.StrikeCD>0,TEXT("three pulses fired")))return;
        Defeat(0);
        R.Manifest.Power();R.Command(F,ECall::Shelters);
        if(!Need(F.Shield>0&&R.Support==2,TEXT("resupply applied")))return;
        R.Team[1].Grace=0;R.Stagger(F,1,900.f,F.GetActorLocation());
        if(!Need(R.Team[1].Down(),TEXT("breacher down")))return;
        if(!Need(Tracks(1,true,true)&&Tracks(-1,false)&&Tracks(Wing,false),TEXT("fallen squad bearing and safe slots")))return;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxTenderShots")))Photo(TEXT("15-Aid"));
        Go(5);
    }
    else if(T.Phase==5&&Elapsed>3.5f)
    {
        if(!Need(R.Team[1].Up()&&R.Saves>0,TEXT("ally revival")))return;
        if(!Need(Tracks(1,true),TEXT("revival clears map warning")))return;
        F.HP=-1000;R.Step(F,Dt);
        if(!Need(R.Recovery>0&&R.Life==0,TEXT("player rescue started")))return;
        Go(6);
    }
    else if(T.Phase==6&&Elapsed>3.25f)
    {
        if(!Need(T.PilotAid&&F.HP>0&&R.Recovery<=0&&R.Saves>=2,TEXT("operator recovered")))return;
        // Stage the breacher in the middle of the newly recovered player's
        // sightline. The next movement and cover decisions are the live AI.
        T.BeforeLane=F.HP;F.HP=.22f*F.P->MaxHP();F.Reload=.87f;
        PC.SetControlRotation(FRotator::ZeroRotator);
        auto& Breach=R.Team[1];
        Breach.Feet=Breach.Anchor=F.Nav.OnFloor(Floor(F)+FVector(194,0,0));
        Breach.Velocity=FVector::ZeroVector;Breach.Regroup=.27f;
        Go(61);
    }
    else if(T.Phase==61)
    {
        Axis(EKeys::Gamepad_LeftTriggerAxis,Elapsed<.83f?1.f:0.f);
        if(Elapsed<.92f)return;
        const auto Gap=R.Team[1].Feet-Floor(F);
        if(!Need(R.Team[1].Posture==EPosture::Screen&&R.Team[2].Posture==EPosture::Watch&&
           !ClearLane(1,Gap.X,Gap.Y,Gap.Z,false),TEXT("roaming cover clears recovered sightline")))return;
        R.Command(F,ECall::Post);Go(62);
    }
    else if(T.Phase==62&&Elapsed>.21f)
    {
        if(!Need(R.Team[1].Posture==EPosture::Guard&&R.Team[2].Posture==EPosture::Guard,
           TEXT("explicit hold overrides roaming cover")))return;
        R.Command(F,ECall::Rally);F.HP=T.BeforeLane;
        Go(7);
    }
    else if(T.Phase==7)
    {
        if(R.Manifest.Stage==EStage::First){Visit();return;}
        if(!Need(R.Manifest.Stage==EStage::Second&&R.Manifest.Load==1,TEXT("first job complete")))return;
        F.Chart=F.Menu=true;R.Optional=true;Photo(TEXT("03-Route"));Go(8);
    }
    else if(T.Phase==8&&Elapsed>.45f)
    {
        F.Chart=F.Menu=false;Position(R.Site[Detour]);Go(9);
    }
    else if(T.Phase==9&&Elapsed>2.7f)
    {
        if(!Need(R.Manifest.Side&&R.Manifest.Load==4,TEXT("optional cargo")))return;
        Go(10);
    }
    else if(T.Phase==10)
    {
        if(R.Manifest.Working()){Visit();return;}
        auto& Boat=R.Tender;
        if(Boat.Leg.Moving())
        {
            if(!Boat.Leg.Supply)
            {
                if(!Need(!Boat.Leg.Chosen&&Boat.Skiff.Actor.IsValid()&&
                         FVector::DistSquared2D(Boat.Spot(1),Boat.Goal())>900.*900.,TEXT("distinct depot selection")))return;
                R.NextPair=500.f;
                PC.SetControlRotation((Boat.Feet+FVector(0,0,90)-F.GetPawnViewLocation()).Rotation());
                Go(71);
                return;
            }
            if(!T.DepotLock)
            {
                if(!Need(Boat.Leg.Chosen&&!R.Ward.IsValid(),TEXT("tender holds the intercept")))return;
                Boat.Order(F,R);
                if(!Need(Boat.Leg.Supply,TEXT("committed rescue cannot switch")))return;
                T.DepotLock=true;
            }
            Defeat(Find(F,Boat.Patrol));Position(Boat.Goal());
            return;
        }
        if(Boat.Leg.Count&&!Need(Boat.Leg.Delivered()&&Boat.Leg.Stores==1,TEXT("rescue and resupply")))return;
        const auto Id=Find(F,R.Ward);
        if(!Need(R.Manifest.Stage==EStage::Warden&&Id>=0&&F.Bots[Id].Principal()&&
            FString(F.Lifeline.GuideTag(F))==TEXT("WARDEN"),TEXT("intercept deployed")))return;
        PC.SetControlRotation((Wildhunt::Aim(F.Bots[Id])-F.GetPawnViewLocation()).Rotation());
        Photo(TEXT("04-Intercept"));Go(11);
    }
    else if(T.Phase==71)
    {
        Axis(EKeys::Gamepad_LeftTriggerAxis,0.f);
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto Tap=[&](FKey Key,float When)
        {
            if(Cross(When))Button(Key,true);
            if(Cross(When+.1f))Button(Key,false);
        };
        const bool SkiffPhotos=FParse::Param(FCommandLine::Get(),TEXT("FluxTenderShots"));
        if(SkiffPhotos&&Cross(.32f))Photo(TEXT("13-Skiff"));
        Tap(EKeys::Gamepad_DPad_Right,.62f);
        Tap(EKeys::Gamepad_FaceButton_Left,.95f);
        Tap(EKeys::Gamepad_FaceButton_Right,1.54f);
        if(Cross(.86f)&&!Need(F.Chart&&!R.Preview&&!R.Tender.Leg.Supply,TEXT("Xbox map opens on direct route")))return;
        if(Cross(1.22f))
        {
            if(!Need(F.Chart&&R.Tender.Leg.Supply&&!R.InDetour(),TEXT("Xbox X selects guarded depot")))return;
            if(SkiffPhotos)Photo(TEXT("14-Depot"));
        }
        if(Elapsed>1.86f)
        {
            if(!Need(!F.Chart&&!F.Menu&&R.Tender.Leg.Supply,TEXT("Xbox B keeps depot selection")))return;
            Position(R.Tender.Goal());R.Tender.Feet=R.Tender.Reference=R.Tender.Goal();
            Go(10);
        }
    }
    else if(T.Phase==11&&Elapsed>1.15f)
    {
        Defeat(Find(F,R.Ward));
        if(!Need(R.Manifest.Stage==EStage::Lift&&R.Manifest.Load==7+R.Tender.Leg.Stores,TEXT("warden unlocks lift")))return;
        R.Tender.Feet=R.Tender.Reference=R.Site[Pad];
        if(LanceOrder)for(int32 K=F.Bots.Num()-1;K>=0;--K)Defeat(K);
        Position(R.Site[Pad]);R.Arrival(F,1);
        if(!Need(F.Bots.Num()>0,TEXT("landing opponent")))return;
        auto& Enemy=F.Bots.Last();
        MoveEnemy(Enemy,R.Site[Pad]+FVector(130,0,0));Enemy.Stun=3.f;
        if(LanceOrder)
        {
            // Hold one ordinary opponent on the plate for a deterministic
            // test. The actual radio clock, support cooldown, wheel and
            // damage code run in real time with no forced call.
            int32 Seen=INDEX_NONE;
            const int32 Wanted=F.Bots.Num()-1;
            for(int32 Turn=0;Turn<24;++Turn)
            {
                const auto At=F.Nav.OnFloor(R.Site[Pad]+FRotator(0,15.*Turn,0).Vector()*283.);
                if(!F.Nav.Connected(At)||!Close(F,At,R.Site[Pad],Block))continue;
                MoveEnemy(Enemy,At);
                PC.SetControlRotation((Wildhunt::Aim(Enemy)-F.Eye->GetComponentLocation()).Rotation());
                RadioPoint(F,Seen);
                if(Seen==Wanted&&LifelineOps::Clear(F,F.GetPawnViewLocation(),Wildhunt::Aim(Enemy)))break;
                Seen=INDEX_NONE;
            }
            if(!Need(Seen==Wanted,TEXT("visible strike lane inside lift ring")))return;
            Enemy.Stun=18.f;Enemy.HP=Enemy.Max=100000.f;Enemy.Cloaked=false;
            R.LanceWitness=Enemy.Actor;R.WitnessPulses=0;T.Paid=R.Support;
            R.Manifest.OrderCharge=1;R.Radio=Road::RadioPeriod(R.Wave)-7.f;
            R.StrikeCD=7.6f;R.NextPair=500.f;F.Evade=15.f;
            T.PreviousHull=R.Tender.Feet;
            if(!Need(FVector::DistSquared2D(T.PreviousHull,Floor(F))<1.&&R.Tender.Leg.Delivered(),
                TEXT("lift tender starts under the operator")))return;
            for(auto& Peer:R.Team)Peer.Grace=15.f;
            Go(117);return;
        }
        Go(12);
    }
#include "LifelineLanceTrial.inl"
    else if(T.Phase==12&&Elapsed>.7f)
    {
        if(!Need(R.Contested&&R.Manifest.Hold==0,TEXT("contested lift paused")))return;
        if(!Need(Find(F,R.Intruder)>=0,TEXT("contested ring indicates a visible threat")))return;
        for(int32 K=F.Bots.Num()-1;K>=0;--K)Defeat(K);
        R.NextPair=500.f;
        if(!Need(R.AtLift()&&R.Upright()==Wing,TEXT("three allies reach evacuation drill")))return;
        const FVector BeforeTurn=R.Perimeter(F,2);
        PC.SetControlRotation(FRotator(0,PC.GetControlRotation().Yaw+145.,0));
        if(!Need(R.Perimeter(F,2).Equals(BeforeTurn,.1),TEXT("turn keeps overwatch station")))return;
        // Two operators fall on opposite sides of the pad. The operator
        // takes the shorter bleed. The medic must stay with the scout.
        T.Rescues=R.Saves;
        for(int32 K=0;K<Wing;++K)
        {
            auto& Peer=R.Team[K];
            Peer.Feet=Peer.Anchor=F.Nav.OnFloor(R.Site[Pad]+FVector(K==1?-92.:92.,K==0?69.:0.,0));
            Peer.Velocity=FVector::ZeroVector;Peer.Grace=0;
            if(K>0)R.Stagger(F,K,1000.f,F.GetActorLocation());
        }
        R.Team[1].Bleed=12.f;
        Go(120);
    }
    else if(T.Phase==120&&Elapsed>.31f)
    {
        if(!Need(R.Rescue.To[Wing]==1&&R.Rescue.To[0]==2&&R.Team[0].Supporting&&
            R.Team[1].Help>0&&R.Team[2].Help>0,TEXT("simultaneous lift triage")))return;
        Go(121);
    }
    else if(T.Phase==121&&Elapsed>1.76f)
    {
        if(!Need(R.Saves==T.Rescues+2&&R.Upright()==Wing&&R.Together(F)==Wing&&
           R.Rescue.To[Wing]<0&&R.Rescue.To[0]<0,TEXT("both evacuees recovered once")))return;
        Axis(EKeys::Gamepad_LeftTriggerAxis,0.f);
        PC.SetControlRotation(FRotator(-16,R.Approach.Rotation().Yaw,0));
        Go(13);
    }
    else if(T.Phase==13)
    {
        if(Elapsed<.25f)Axis(EKeys::Gamepad_LeftTriggerAxis,0.f);
        if(Elapsed>.82f&&R.Manifest.Hold>0&&!T.LiftPhoto)
        {
            T.LiftPhoto=true;Photo(TEXT("05-Extraction"));return;
        }
        if(Elapsed>1.12f&&T.LiftPhoto&&T.Hold==0)
        {
            T.Hold=R.Manifest.Hold;Position(FVector::ZeroVector);return;
        }
        if(T.Hold>0&&Elapsed>1.75f)
        {
            if(!Need(R.Manifest.Hold==T.Hold&&!R.Aboard,TEXT("stepping out pauses lift")))return;
            Position(R.Site[Pad]);Go(14);
        }
    }
    else if(T.Phase==14&&F.Clear)
    {
        if(!Need(R.Manifest.Reason==EEnd::Lift&&F.P->Wave==2&&F.P->LifelineFreight>=7,TEXT("bank and progress")))return;
        const int32 Course=R.ClassDelta;
        if(!Need(Course>0&&Course==F.P->Vocation.XP(F.P->Calling())-R.StartingClassXP&&
            R.SkillBalance==F.P->ClassPoints()-FluxClasses::Spent(F.P->CallingBuild())&&
            R.EchoBalance==FluxClasses::EchoPoints(F.P->ClassRank())-FluxClasses::Used(F.P->CallingBuild()),
            TEXT("class progress and unspent points")))return;
        UE_LOG(LogTemp,Display,TEXT("FluxLifeline training xp=%d rank=%d skill=%d echo=%d"),
            R.ClassDelta,F.P->ClassRank(),R.SkillBalance,R.EchoBalance);
        T.Freight=F.P->LifelineFreight;R.Settle(F);
        if(!Need(F.P->Wave==2&&R.ClassDelta==Course&&T.Freight==F.P->LifelineFreight,TEXT("no duplicate settlement")))return;
        if(!Need(Tracks(0,false)&&Tracks(1,false)&&Tracks(2,false),TEXT("settlement closes all squad markers")))return;
        Photo(TEXT("06-Receipt"));F.Wait=.6f;Go(15);
    }
    else if(T.Phase==15&&!F.Clear)
    {
        if(!Need(R.Wave==2&&R.Manifest.Load==0&&R.Rank>=1,TEXT("next sortie and rank")))return;
        if(!Need(!R.ClassDelta&&R.StartingClassXP==F.P->Vocation.XP(F.P->Calling()),TEXT("class credit resets per sortie")))return;
        T.PlanSeed=R.Route.Seed;R.Manifest.Load=4;R.Manifest.Time=.0001f;Go(16);
    }
    else if(T.Phase==16&&F.Dead)
    {
        if(!Need(R.Manifest.Reason==EEnd::Clock&&F.P->LifelineLosses==T.Losses+1&&
            F.P->Wave==2&&F.P->LifelineFreight==T.Freight,TEXT("loss forfeits only cargo")))return;
        if(!Need(R.ClassDelta==F.P->Vocation.XP(F.P->Calling())-R.StartingClassXP,TEXT("timeout keeps earned class XP")))return;
        F.Wait=.28f;Go(17);
    }
    else if(T.Phase==17&&!F.Dead)
    {
        if(!Need(R.Wave==2&&R.Route.Seed!=T.PlanSeed&&R.Manifest.Load==0,TEXT("retry remixes objectives")))return;
        R.NextPair=500;R.Manifest.OrderCharge=3;Go(170);
    }
    else if(T.Phase==170)
    {
        // No modifier. Settings must still own View, even after redeploy.
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto View=EKeys::Gamepad_Special_Left;
        Axis(EKeys::Gamepad_LeftTriggerAxis,0.f);
        if(Cross(.15f)||Cross(.49f))Button(View,true);
        if(Cross(.25f)||Cross(.59f))Button(View,false);
        if(Cross(.38f)&&!Need(F.Settings&&F.Menu&&!R.Armed&&!F.Lifeline.HoldsView(),
                              TEXT("plain View opens settings")))return;
        if(Elapsed>.82f)
        {
            if(!Need(!F.Settings&&!F.Menu&&!R.Armed&&!F.Lifeline.HoldsView(),TEXT("plain View closes settings")))return;
            T.Paid=R.Support;
            F.Rejoin.Sim={};F.Rejoin.Sim.Enabled=true;
            F.Rejoin.Synthetic().Claim(41);
            Go(172);
        }
    }
    else if(T.Phase==172)
    {
        // A simulated pad vanishes with a paid command highlighted. The
        // next controller sample releases both View and the fire trigger.
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto View=EKeys::Gamepad_Special_Left;
        const bool Hold=Elapsed>.09f&&Elapsed<.79f;
        const bool Tilt=Elapsed>.52f&&Elapsed<.79f;
        Axis(EKeys::Gamepad_LeftTriggerAxis,Hold||(Elapsed>1.14f&&Elapsed<1.94f)?1.f:0.f);
        Axis(EKeys::Gamepad_RightX,Tilt?-.86f:0.f);
        Axis(EKeys::Gamepad_RightY,Tilt?-.5f:0.f);
        if(Cross(.22f)||Cross(1.28f))Button(View,true);
        F.Rejoin.Sim.Pressure=Tilt?1.f:0.f;
        if(Cross(.79f))
        {
            if(!Need(R.Armed&&R.Choosing&&R.OnPad&&R.Selection==ECall::Barrage&&R.Manifest.OrderCharge==3,
                     TEXT("sky lances selected before synthetic disconnect")))return;
            F.Rejoin.Synthetic().Link(41,false);
            Button(View,false);
        }
        if(Cross(.99f))
        {
            if(!Need(F.Rejoin.Sim.Interruptions==1&&!R.Armed&&!R.Choosing&&!F.Menu&&!F.Settings&&
                R.Support==T.Paid&&R.Manifest.OrderCharge==3&&!R.Pulse,
                TEXT("disconnected View cancels without payment")))return;
            F.Rejoin.Synthetic().Link(41,true);
        }
        if(Cross(1.69f))
        {
            if(!Need(!F.Rejoin.LensBlocked&&R.Armed&&R.Choosing&&R.OnPad,
                     TEXT("neutral controller can immediately reopen radio")))return;
            F.Lifeline.InterruptRadio(F);
            if(!Need(!R.Armed&&!R.Choosing,TEXT("suspended handoff discards the armed radio")))return;
        }
        if(Cross(1.87f))Button(View,false);
        if(Elapsed>2.12f)
        {
            if(!Need(!R.Armed&&!R.Choosing&&!F.Menu&&!F.Settings&&R.Support==T.Paid&&
                R.Manifest.OrderCharge==3&&!R.Pulse,TEXT("fresh radio after neutral cancels without payment")))return;
            F.Rejoin.Sim={};F.Rejoin.Synthetic()={};
            Go(IndividualOrders()?171:18);
        }
    }
    else if(T.Phase==171)
    {
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        int32 CastCount=0;
        for(int32 N:F.Magic.Casts)CastCount+=N;
        if(Cross(.12f))
        {
            T.PriorCasts=CastCount;T.PriorPulse=F.Pulse;
            Button(EKeys::Y,true);
        }
        if(Cross(.19f))Button(EKeys::Two,true);
        if(Cross(.29f))Button(EKeys::Two,false);
        if(Cross(.36f)&&!Need(R.Choosing&&R.Selection==ECall::Post&&!R.OnPad,
                             TEXT("early number selects radio before spell")))return;
        if(Cross(.45f))Button(EKeys::Y,false);
        if(Cross(.64f))
        {
            if(!Need(!R.Choosing&&R.Order==EOrder::Post&&CastCount==T.PriorCasts,
                     TEXT("keyboard hold posts without casting")))return;
            R.Command(F,ECall::Rally);
        }
        Axis(EKeys::Gamepad_LeftTriggerAxis,Elapsed>=.72f&&Elapsed<1.28f?1.f:0.f);
        if(Cross(.89f))Button(EKeys::Gamepad_Special_Left,true);
        if(Cross(.97f))
        {
            Button(EKeys::Gamepad_Special_Left,false);
            Button(EKeys::Gamepad_RightShoulder,true);
        }
        if(Cross(1.08f))Button(EKeys::Gamepad_RightShoulder,false);
        if(Elapsed>1.50f)
        {
            if(!Need(!F.Settings&&!F.Menu&&!R.Choosing&&!R.Armed&&R.Team[0].Personal.Active()&&
                R.Order==EOrder::Rally&&CastCount==T.PriorCasts&&F.Pulse<=FMath::Max(T.PriorPulse,0.f)+.01f,
                TEXT("Xbox RB on View release stays with radio")))return;
            R.Command(F,ECall::Rally);Go(18);
        }
    }
    else if(T.Phase==18)
    {
        // Synthetic input is sent through the player controller, one tick
        // before it is polled. No physical controller state is modified.
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto Tap=[&](FKey Key,float When,float Duration=.09f)
        {
            if(Cross(When))Button(Key,true);
            if(Cross(When+Duration))Button(Key,false);
        };
        const auto Between=[&](float A,float B){return Elapsed>=A&&Elapsed<B;};
        const auto Trigger=EKeys::Gamepad_LeftTriggerAxis;
        const auto View=EKeys::Gamepad_Special_Left;
        Axis(Trigger,Between(.18f,.63f)||Between(.92f,1.9f)||Between(2.26f,3.31f)||Between(3.71f,4.6f)?1.f:0.f);
        Axis(EKeys::Gamepad_RightX,Between(2.85f,3.15f)?-.86f:Between(4.27f,4.57f)?.86f:0.f);
        Axis(EKeys::Gamepad_RightY,Between(2.85f,3.15f)||Between(4.27f,4.57f)?-.5f:0.f);
        if(Elapsed<.62f&&T.TapAge>=0)
        {
            if(!Need(F.Age>T.TapAge&&!F.Settings&&F.Lifeline.HoldsView(),
                     TEXT("Xbox tap first frame advances combat")))return;
            T.TapAge=-2;
        }
        if(Elapsed<.62f&&T.TapAge==-1&&PC.WasInputKeyJustPressed(View))T.TapAge=F.Age;
        Tap(View,.30f);
        Tap(View,1.05f,.79f);Tap(EKeys::Gamepad_DPad_Left,1.43f);
        Tap(EKeys::Gamepad_FaceButton_Right,1.67f);
        Tap(View,2.42f,.81f);Tap(EKeys::Gamepad_FaceButton_Bottom,3.04f);
        Tap(View,3.84f,.69f);
        if(IndividualOrders())Tap(EKeys::Gamepad_DPad_Down,4.12f);
        if(Cross(.74f)&&!Need(T.TapAge==-2&&R.Order==EOrder::Post&&!R.Choosing&&!F.Settings&&!F.Lifeline.HoldsView(),
                               TEXT("Xbox LT + View tap pings")))return;
        if(Cross(1.59f))
        {
            if(!Need(R.OnPad&&R.Choosing&&R.Selection==ECall::Cover,TEXT("Xbox D-pad rotates wheel")))return;
            Photo(TEXT("07-Pad"));
        }
        if(Cross(2.08f)&&!Need(!R.Choosing&&R.Order==EOrder::Post&&!R.Support,TEXT("Xbox B cancels without spending")))return;
        if(Cross(3.48f)&&!Need(!R.Choosing&&R.Support==1&&R.StrikeCD>0&&R.Manifest.OrderCharge==1,
            TEXT("Xbox right stick and A commit lances once")))return;
        if(Elapsed>=4.89f)
        {
            if(!Need(R.Support==2&&R.SupportCD>0&&R.Manifest.OrderCharge==0&&F.Shield>0,
                TEXT("Xbox release commits field kit once")))return;
            if(IndividualOrders()){R.Command(F,ECall::Rally);T.StartAmmo=F.Ammo;Go(181);}
            else{R.Manifest.Complete(EStage::First);Go(19);}
        }
    }
    else if(T.Phase==181)
    {
        // A fresh wheel addresses the entire team. Directional presses
        // during the opening hold take priority over movement and the map.
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto Tap=[&](FKey Key,float When,float Duration=.08f)
        {
            if(Cross(When))Button(Key,true);
            if(Cross(When+Duration))Button(Key,false);
        };
        const auto Between=[&](float A,float B){return Elapsed>=A&&Elapsed<B;};
        const auto View=EKeys::Gamepad_Special_Left;
        Axis(EKeys::Gamepad_LeftTriggerAxis,Elapsed>.09f&&Elapsed<4.39f?1.f:0.f);
        Axis(EKeys::Gamepad_RightTriggerAxis,Between(.54f,.80f)?1.f:0.f);
        Axis(EKeys::Gamepad_RightX,Between(2.08f,2.89f)?.86f:0.f);
        Axis(EKeys::Gamepad_RightY,Between(2.08f,2.89f)?.50f:0.f);
        Tap(View,.23f,.88f);Tap(EKeys::Gamepad_DPad_Down,.30f);
        Tap(EKeys::Gamepad_DPad_Right,.46f);Tap(EKeys::Gamepad_FaceButton_Bottom,.99f);
        // Cycle without letting go of View or moving the left thumb.
        // Keep RB down across resume to exercise a held shoulder button.
        int32 CastCount=0;
        for(int32 N:F.Magic.Casts)CastCount+=N;
        Tap(View,1.43f,1.35f);
        Tap(EKeys::Gamepad_RightShoulder,1.51f);Tap(EKeys::Gamepad_RightShoulder,1.92f,1.03f);
        Tap(EKeys::Gamepad_DPad_Left,2.30f);Tap(EKeys::Gamepad_DPad_Left,2.53f);
        Tap(View,3.40f,.82f);Tap(EKeys::Gamepad_DPad_Up,3.74f);
        if(Cross(.69f))
        {
            if(!Need(R.Choosing&&R.Recipient==0&&R.Selection==ECall::Post&&!F.Menu&&!F.Chart&&
                !F.PadFeel.TriggerHeld&&F.Ammo==T.StartAmmo,TEXT("Xbox early role input owns D-pad and trigger")))return;
            Photo(TEXT("07b-Medic"));
        }
        if(Cross(1.29f)&&!Need(!R.Choosing&&R.Order==EOrder::Rally&&R.OrderAt(0)==EOrder::Post&&
            R.Team[0].Personal.Left>23.f&&R.OrderAt(1)==R.OrderAt(2)&&R.OrderAt(1)==EOrder::Rally,
            TEXT("Xbox A posts only the medic")))return;
        if(Cross(1.34f)&&!Need(Tracks(0,true,false,true)&&Tracks(1,true)&&Tracks(2,true),
            TEXT("only the addressed role has a marker")))return;
        if(Cross(1.38f)){T.PriorPulse=F.Pulse;T.PriorCasts=CastCount;T.PriorBlade=F.Blades.Serial;}
        if(Cross(1.77f)&&!Need(R.Choosing&&R.Recipient==0&&!F.Menu&&!F.Chart,
            TEXT("Xbox RB opens medic while holding View")))return;
        if(Cross(2.21f)&&!Need(R.Choosing&&R.Selection==ECall::Post&&R.Recipient==1,
            TEXT("Xbox second recipient and stick")))return;
        if(Cross(2.70f)&&!Need(R.Choosing&&R.Recipient==1&&R.Selection==ECall::Cover,
            TEXT("Xbox D-pad overrides held stick until neutral")))return;
        if(Cross(3.10f))
        {
            if(!Need(T.PriorCasts==CastCount&&F.Pulse<=FMath::Max(0.f,T.PriorPulse)+.01f&&F.Blades.Serial==T.PriorBlade&&F.Ammo==T.StartAmmo,
                TEXT("Xbox held RB resumes without a cast nova swing or shot")))return;
            if(!Need(!R.Choosing&&R.OrderAt(0)==EOrder::Post&&R.OrderAt(1)==EOrder::Cover&&R.OrderAt(2)==EOrder::Rally&&
                F.Ammo==T.StartAmmo&&!F.Menu&&!F.Chart&&F.Bots.IsEmpty(),TEXT("Xbox release guards with breacher alone")))return;
            R.Arrival(F,1);
            if(!Need(F.Bots.Num()==1,TEXT("isolated focus target")))return;
            auto& B=F.Bots[0];
            MoveEnemy(B,F.Nav.OnFloor(Floor(F)+FVector(410,0,0)));B.Stun=30.f;
            PC.SetControlRotation((Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation());
        }
        if(Cross(3.99f))
        {
            if(!Need(R.Choosing&&R.Recipient==2&&R.Selection==ECall::Mark,TEXT("Xbox Up wraps to scout")))return;
            Photo(TEXT("07c-Scout"));
        }
        if(Cross(4.59f))
        {
            if(!Need(F.Bots.Num()==1&&R.Priority(2).Get()==F.Bots[0].Actor&&R.OrderAt(2)==EOrder::Focus&&
                !R.Priority(0).IsValid()&&!R.Priority(1).IsValid()&&R.OrderAt(1)==EOrder::Cover&&
                R.OrderAt(0)==EOrder::Post&&R.Support==2&&F.Ammo==T.StartAmmo,
                TEXT("Xbox scout focus preserves separate personal orders")))return;
            Defeat(0);
            if(!Need(!R.Team[2].Personal.Active()&&R.OrderAt(2)==EOrder::Rally&&R.OrderAt(0)==EOrder::Post&&
                R.OrderAt(1)==EOrder::Cover,TEXT("only the defeated focus is released")))return;
            R.Team[0].Personal.Left=.05f;
        }
        if(Elapsed>4.87f)
        {
            if(!Need(!R.Team[0].Personal.Active()&&R.OrderAt(0)==EOrder::Rally&&R.OrderAt(1)==EOrder::Cover,
                TEXT("individual expiry returns to squad order")))return;
            R.Command(F,ECall::Post);
            for(int I=0;I<Wing;++I)
                if(!Need(!R.Team[I].Personal.Active()&&R.OrderAt(I)==EOrder::Post,TEXT("new team order reunites squad")))return;
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial roles PASS recipients=3 post=1 guard=1 focus=1 trigger=0 support=2"));
            R.Manifest.Complete(EStage::First);Go(19);
        }
    }
    else if(T.Phase==19)
    {
        const auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const auto Tap=[&](FKey Key,float When)
        {
            if(Cross(When))Button(Key,true);
            if(Cross(When+.09f))Button(Key,false);
        };
        Tap(EKeys::Gamepad_DPad_Right,.21f);
        Tap(EKeys::Gamepad_RightShoulder,.55f);
        Tap(EKeys::Gamepad_DPad_Down,.88f);Tap(EKeys::Gamepad_DPad_Right,1.12f);
        Tap(EKeys::Gamepad_FaceButton_Bottom,1.58f);Tap(EKeys::Gamepad_FaceButton_Right,1.92f);
        Tap(EKeys::Gamepad_FaceButton_Top,2.23f);Tap(EKeys::Gamepad_FaceButton_Right,2.61f);
        if(Cross(.43f)&&!Need(F.Chart&&!R.Preview,TEXT("Xbox D-pad opens map")))return;
        if(Cross(.78f)&&!Need(F.Chart&&R.Preview==2,TEXT("Xbox RB opens campaign")))return;
        if(Cross(1.37f))
        {
            if(!Need(R.Preview==13,TEXT("Xbox browses chapter and stage")))return;
            Photo(TEXT("08-Campaign"));
        }
        if(Cross(1.78f)&&!Need(R.Preview==2,TEXT("Xbox A returns to current stage")))return;
        if(Cross(2.46f)&&!Need(F.Chart&&!R.Preview&&R.InDetour()&&
            FString(F.Lifeline.GuideTag(F))==TEXT("PRISM"),TEXT("Xbox Y tracks optional prism")))return;
        if(Elapsed>2.92f)
        {
            if(!Need(!F.Chart&&!F.Menu&&R.InDetour(),TEXT("Xbox B returns to mission")))return;
            Go(20);
        }
    }
    else if(T.Phase==20)
    {
        // Verify production dispatches, including art and host mapping.
        // One guest per frame keeps rig allocations out of the HUD capture.
        if(T.Mounted<Road::Guests)
        {
            const int32 Ticket=Road::GuestsById[T.Mounted];
            const int32 Old=F.Bots.Num();
            R.Arrival(F,Ticket);
            if(!Need(F.Bots.Num()==Old+1,TEXT("guest dispatched")))return;
            auto& B=F.Bots.Last();
            const bool Bound=Guest(B)==Ticket;
            if(!Bound)
            {
                UE_LOG(LogTemp,Warning,TEXT("Lifeline guest %d kept regular %d"),Ticket,B.Type);
                if(Ticket<141||FParse::Param(FCommandLine::Get(),TEXT("FluxAllGuests")))
                {End(false,TEXT("guest rig missing"));return;}
            }
            if(!Need(IsValid(B.Actor)&&!B.Boss()&&B.Type==Road::Base(Ticket)&&B.HP>0,TEXT("living regular body")))return;
            ++T.Mounted;
            B.Actor->Destroy();F.Bots.Pop(EAllowShrinking::No);
            return;
        }
        Go(21);
    }
    else if(T.Phase==21)
    {
        // Walk every common enemy through real spawning and pose resolution.
        while(T.Regular<=29&&!Road::Ordinary(T.Regular))++T.Regular;
        if(T.Regular<=29)
        {
            const int32 Old=F.Bots.Num();
            R.Arrival(F,T.Regular);
            if(!Need(F.Bots.Num()==Old+1,TEXT("ordinary body dispatched")))return;
            auto& B=F.Bots.Last();
            F.Anim(B,.016f,0.f);
            if(!Need(B.Type==T.Regular&&IsValid(B.Actor)&&!B.Boss()&&B.Max>0&&B.HP==B.Max&&
                     !B.Actor->GetActorLocation().ContainsNaN(),TEXT("ordinary body and pose")))return;
            ++T.Bodies;++T.Regular;
            B.Actor->Destroy();F.Bots.Pop(EAllowShrinking::No);
            return;
        }
        if(!Need(T.Bodies==18&&T.Mounted==20,TEXT("all 38 non-boss dispatches")))return;
        if(!Tour){End(true,TEXT("ok"));return;}
        // A short tour includes each chapter's last stage and the first
        // occurrence of all three coast types in this save's actual draw.
        int32 Seen=0;
        for(int32 Wave=1;Wave<=Road::Stages;++Wave)
        {
            const auto Zone=Road::Draw(uint32(F.Seed),Wave);
            const int32 K=Road::Coast(Zone.Area);
            const bool NewShore=K&&!(Seen&(1<<K));
            if(Sweep||NewShore||Road::Final(Wave))T.Stops.Add(Wave);
            if(K)Seen|=1<<K;
        }
        if(!Need(Seen==14&&T.Stops.Num()==(Sweep?120:15),TEXT("three guaranteed shore types")))return;
        T.Stops.Add(120); // Reopen the last checkpoint before attempting extraction.
        Go(22);
    }
    else if(T.Phase==22)
    {
        const int32 Wave=T.Stops[T.Stop];
        F.P->Wave=Wave;
        F.P->Level=2*Wave;F.P->LifelineFreight=100;
        if(T.Stop==T.Stops.Num()-1)F.P->CacheWave=Wave;
        F.Menu=F.Chart=false;
        Go(23);
        F.Sector(); // Retires R. Never use the previous run on this frame.
        return;
    }
    else if(T.Phase==23&&Elapsed>.14f)
    {
        const int32 Wave=T.Stops[T.Stop];
        const bool Revisit=T.Stop==T.Stops.Num()-1;
        const auto Zone=Road::Draw(uint32(F.Seed),Wave);
        const int32 K=Road::Coast(Zone.Area);
        if(!Need(R.Wave==Wave&&R.Rank==5&&R.Life==2&&uint32(F.LayoutSeed)==Zone.Layout&&
                 F.Lifeline.Card(F,0)==Zone.Selector&&Road::Seaward(Wave)==(K>0),TEXT("deployed chart and rank")))return;
        if(!Need((Revisit==T.Areas.Contains(Zone.Area))&&R.Route.Jobs[0]!=R.Route.Jobs[1]&&
                 R.Manifest.Time>0&&R.Manifest.Load==0&&R.Upright()==Wing,TEXT("fresh jobs and team")))return;
        T.Areas.Add(Zone.Area);
        const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineRoute"));
        if(!Need(R.Tender.Leg.Count==(Classic?0:RescueRoute::Stops(Wave)),TEXT("chapter escort length")))return;
        for(int32 Leg=0;Leg<R.Tender.Leg.Count;++Leg)
        {
            const auto& Sites=R.Tender.Camps[Leg];
            if(!Need(F.Nav.Connected(Sites[0])&&F.Nav.Connected(Sites[1])&&
                     FVector::DistSquared2D(Sites[0],Sites[1])>900.*900.,TEXT("reachable direct and depot routes")))return;
        }
        if(Road::Final(Wave))
        {
            if(!Need(R.Route.Boss==Road::Group(Wave).Warden,TEXT("chapter commander")))return;
            T.Fronts|=1<<Road::Front(Wave);
        }
        for(int32 I=0;I<Stations;++I)
        {
            if(I==Link&&!R.Route.UsesLink())continue;
            if(!Need(F.Nav.Connected(R.Site[I])&&R.Gear[I].Actor.IsValid(),TEXT("deployed contract reachable")))return;
        }
        if(K&&!(T.Coasts&(1<<K)))
        {
            Photo(K==1?TEXT("09-Shore"):K==2?TEXT("10-Ocean"):TEXT("11-Channels"));
            T.Coasts|=1<<K;
        }
        R.NextPair=0;
        R.Reinforce(F,.016f);
        const int32 Local=Road::Seat(Wave,0,0),Ticket=Road::Lead(Wave,0);
        const bool Opening=R.Issued==4&&F.Bots.Num()==4&&F.Bots[0].Type==Local&&
            F.Bots[2].Type==Road::Base(Ticket)&&Guest(F.Bots[2])==Ticket;
        if(!Opening)
        {
            UE_LOG(LogTemp,Error,TEXT("LifelineTrial opening stage=%d district=%d seed=%u issued=%d expectedLocal=%d expectedGuest=%d expectedHost=%d"),
                Wave,Zone.Area,R.Route.Seed,R.Issued,Local,Ticket,Road::Base(Ticket));
            for(int32 I=0;I<F.Bots.Num();++I)
                UE_LOG(LogTemp,Error,TEXT("LifelineTrial opening slot=%d host=%d guest=%d"),I,F.Bots[I].Type,Guest(F.Bots[I]));
        }
        if(!Need(Opening,TEXT("real mixed opening patrol")))return;
        for(const auto& Bot:F.Bots)if(!Need(!Bot.Boss()&&IsValid(Bot.Actor)&&Bot.HP>0,TEXT("patrol alive")))return;
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial stage=%d district=%d coast=%d local=%d guest=%d risk=%d"),
            Wave,Zone.Area,K,F.Bots[0].Type,Road::Lead(Wave,0),Road::Risk(Wave));
        if(!Revisit)
        {
            ++T.Stop;T.Layout=F.LayoutSeed;T.PlanSeed=R.Route.Seed;Go(22);
            return;
        }
        if(!Need(T.Areas.Num()==(Sweep?120:15)&&T.Coasts==14&&T.Fronts==4095&&
                 T.Layout==F.LayoutSeed&&T.PlanSeed==R.Route.Seed,TEXT("stable checkpoint and complete route")))return;
        if(!Need(R.Manifest.Complete(EStage::First)&&R.Manifest.Bonus()&&R.Manifest.Complete(EStage::Second),
                 TEXT("late optional freight")))return;
        if(!Classic)
        {
            auto& Boat=R.Tender;
            for(int32 Slot=F.Bots.Num()-1;Slot>=0;--Slot)Defeat(Slot);
            Boat.Begin(F,R);
            if(!Need(Boat.Leg.Count==6&&Boat.Skiff.Actor.IsValid(),TEXT("final six rescue stops")))return;
            // Hold the skiff with a real crew threat. Simulate a previously
            // stalled path, then exercise the same recovery used in play.
            Position(R.Site[Pad]);
            Boat.Feet=Boat.Reference=Boat.Goal();
            R.Arrival(F,1);
            if(!Need(!F.Bots.IsEmpty(),TEXT("rescue blocker deployed")))return;
            auto& Guard=F.Bots.Last();
            MoveEnemy(Guard,Boat.Feet);
            Guard.Cloaked=false;Guard.Stun=0;
            Boat.Check=0;Boat.Slow=2.8f;Boat.Trail(F,R,.016f);
            if(!Need(Boat.Paused&&Boat.Recoveries==0&&Boat.Travelled==0,TEXT("threat cannot trigger winch")))return;
            auto& Breacher=R.Team[1];
            const auto Back=Breacher.Feet;
            Breacher.Feet=Boat.Feet;Breacher.Supporting=false;Breacher.Skill=0;
            R.Skill(F,1,Find(F,Boat.Blocker));
            Breacher.Feet=Back;
            if(!Need(Guard.Stun>=1.f&&Boat.Check==0&&Breacher.Skill>0,TEXT("breacher opens a pinned tether")))return;
            Boat.Trail(F,R,.016f);
            if(!Need(!Boat.Paused&&Boat.Travelled>0,TEXT("stun frees tender before kill")))return;
            for(int32 Slot=F.Bots.Num()-1;Slot>=0;--Slot)Defeat(Slot);
            Boat.Check=0;Boat.Slow=2.8f;Boat.Trail(F,R,.016f);
            if(!Need(!Boat.Paused&&Boat.Recoveries==1&&Boat.Leg.Done==0&&
                     FVector::DistSquared2D(Boat.Feet,Floor(F))<300.*300.,TEXT("blocked path winch preserves rescue")))return;
            Position(Boat.Goal());
            Boat.Trail(F,R,.08f);
            if(!Need(Boat.Travelled>1.f&&!Boat.Leg.Chosen,TEXT("tender follows a live path")))return;
            int32 Variants=0;
            for(int32 Leg=0;Leg<Boat.Leg.Count;++Leg)
            {
                if(Leg&1)Boat.Order(F,R);
                Variants|=1<<int32(Boat.Kind(R.Route.Seed));
                Position(Boat.Goal());
                Boat.Feet=Boat.Reference=Boat.Goal();
                Boat.Advance(F,R,.016f);
                if(!Need(Boat.Leg.Chosen&&Find(F,Boat.Patrol)>=0&&!R.Ward.IsValid(),TEXT("crew guard and gate")))return;
                for(int32 Slot=F.Bots.Num()-1;Slot>=0;--Slot)Defeat(Slot);
                for(int32 Frame=0;Frame<92&&Boat.Leg.Done==Leg;++Frame)Boat.Advance(F,R,.1f);
                if(!Need(Boat.Leg.Done==Leg+1,TEXT("final relay, winch or escort")))return;
            }
            if(!Need(Variants==7&&Boat.Leg.Delivered()&&Boat.Leg.Stores==3&&R.Manifest.Load==8,
                     TEXT("six rescues and three depot rewards")))return;
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial convoy stops=%d rescued=%d depots=%d variants=%d"),
                Boat.Leg.Count,Boat.Leg.Done,Boat.Leg.Stores,Variants);
        }
        R.Reinforce(F,.016f);
        const int32 I=Find(F,R.Ward);
        if(!Need(I>=0&&F.Bots[I].Principal()&&F.Bots[I].Type==32&&F.Bots[I].Max>0,TEXT("final intercept")))return;
        if(R.Patrol.Grade)
        {
            const int32 Linked=R.Patrol.Active();
            auto& Chief=F.Bots[I];
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial screen links=%d placed=%d pos=%.0f,%.0f,%.0f hp=%.0f"),
                Linked,R.Patrol.Spawned,Chief.Pos.X,Chief.Pos.Y,Chief.Pos.Z,Chief.HP);
            if(!Need(Linked>0&&Linked<=2,TEXT("live Warden links")))return;
            const float Plain=F.Lifeline.Screen(F,Chief,1000.f,false);
            const float Critical=F.Lifeline.Screen(F,Chief,1000.f,true);
            if(!Need(FMath::IsNearlyEqual(Plain,1000.f*PatrolRules::Net(Linked,false,false),.01f)&&
                Plain>250.f&&Critical>Plain&&Critical<1000.f,TEXT("critical penetration through active guards")))return;
            const float PriorHP=Chief.HP;
            F.Damage(I,1000.f,false);
            if(!Need(Find(F,R.Ward)==I&&F.Bots[I].HP<PriorHP&&PriorHP-F.Bots[I].HP<1000.f,
                TEXT("live shielded impact")))return;
            for(const auto& Unit:R.Patrol.Linkers)
            {
                const int32 Seat=Find(F,Unit.Source);
                if(Seat<0)continue;
                F.Bots[Seat].Marked=1.f;
                if(!Need(F.Lifeline.Screen(F,F.Bots[Seat],1000.f,false)==1000.f,
                    TEXT("guards do not shield themselves")))return;
            }
            if(!Need(R.PoweredLinks(F,F.Bots[I])==0&&F.Lifeline.Screen(F,F.Bots[I],1000.f,false)==1000.f,
                TEXT("same-frame mark opens shield")))return;
            for(const auto& Unit:R.Patrol.Linkers)
            {
                const int32 Seat=Find(F,Unit.Source);
                if(Seat>=0)F.Bots[Seat].Marked=0.f;
            }
        }
        if(R.Budget)
        {
            R.Arrival(F,1);
            MoveEnemy(F.Bots.Last(),FVector(1270,0,0));
            F.Evade=3.f;Warm();
        }
        PC.SetControlRotation((Wildhunt::Aim(F.Bots[I])-F.GetPawnViewLocation()).Rotation());
        Go(24);
    }
    else if(T.Phase==24&&Elapsed>(R.Budget?2.2f:.31f))
    {
        if(R.Budget&&!BudgetReceipt())return;
        Photo(TEXT("12-LastIntercept"));Go(241);
    }
#include "LifelineAssistTrial.inl"
    else if((T.Phase==241||T.Phase==244)&&Elapsed>.14f)
    {
        // The ordinary replay above tested the contested hold. At the last
        // district test an interrupted windup and a complete boarding lane.
        if(!Need(R.Manifest.Intercept(),TEXT("final lift opened")))return;
        if(R.Patrol.Grade)
        {
            const auto Dock=R.Site[Pad];
            Position(Dock);
            R.Approach=FVector::ForwardVector;
            const int32 Prior=F.Bots.Num();
            R.Arrival(F,7);
            if(!Need(F.Bots.Num()==Prior+1,TEXT("real boarding body")))return;
            auto& Runner=F.Bots.Last();
            auto& Assault=R.Patrol.Raiders[0];
            R.StagePair(F,Runner,PatrolRules::EPattern::Boarding,0);
            const int32 Repelled=R.Patrol.Repelled,Reached=R.Patrol.Reached;
            if(!Need(Assault.Source.Get()==Runner.Actor&&Assault.Windup>=1.5f&&
                FVector::DistSquared2D(Dock,Runner.Pos)>Block*Block,TEXT("boarding gives an approach warning")))return;
            const auto BeforeRush=Runner.Pos;
            if(!Need(R.BoardRush(F,Runner,.2f)&&Runner.Pos.Equals(BeforeRush),
                TEXT("warning does not advance the attacker")))return;
            Runner.Marked=1.f;
            if(!Need(!R.BoardRush(F,Runner,.05f)&&!Assault.Source.IsValid()&&R.Patrol.Repelled==Repelled+1&&
                Runner.HP>0,TEXT("mark stops charge without an automatic kill")))return;
            Runner.Marked=0.f;
            R.StagePair(F,Runner,PatrolRules::EPattern::Boarding,0);
            for(int Tick=0;Tick<85&&Assault.Source.IsValid();++Tick)
                R.BoardRush(F,Runner,1.f/30.f);
            if(!Need(R.Patrol.Reached==Reached+1&&!Assault.Source.IsValid()&&
                Close(F,Runner.Pos,Dock,Block),TEXT("unopposed charge crosses the lift")))return;
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial pressure PASS guards=%d critical=1 cut=1 repelled=1 crossed=1"),
                R.Patrol.Spawned);
        }
        if(!Need(R.Manifest.Finish(EEnd::Lift),TEXT("final receipt eligible")))return;
        R.Settle(F);
        if(!Need(F.Clear&&F.P->Wave==121&&F.P->LifelineFreight>100&&R.Reward.Freight>=10,
                 TEXT("final chapter pays freight and advances once")))return;
        F.Wait=.24f;Go(25);
    }
    else if(T.Phase==25&&!F.Clear)
    {
        if(!Need(R.Wave==121&&Road::Stage(R.Wave)==1&&Road::Cycle(R.Wave)==1&&R.Life==3&&
            uint32(F.LayoutSeed)==Road::Draw(uint32(F.Seed),121).Layout,TEXT("second circuit grants extra reserve")))return;
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial tour PASS stages=%d fronts=12 shores=3 regular=%d guests=%d life=%d"),
            T.Areas.Num(),T.Bodies,T.Mounted,R.Life);
        End(true,TEXT("ok"));
    }
}
#endif
