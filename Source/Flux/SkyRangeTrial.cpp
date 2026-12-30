#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "ProofroomArena.h"
#include "SkystepFilm.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

// -FluxTrial -FluxSkyRange -RenderOffscreen -UseFixedTimeStep -FPS=60 [-FluxShots | -FluxSkyFilm]
// Read last frame's physical contacts before injecting the next controller frame.
// The only relocation is to the first launch mark. Replay walks there from spawn.
void FluxSkyRangeTrial(AField& F,APlayerController& PC,float Previous)
{
    enum class EPhase { Title,Picker,Desk,Deploy,Walk,Jump,Air,Settle,Aim,Fire,Release,Score,Recall,Restart,Menu,Lane,Strafe,Deep,Bench,Back,Light,Return,Home };
    struct FRun
    {
        EPhase Phase=EPhase::Title;
        bool Finished=false,Replay=false,Airborne=false;
        int32 Pad=0,Jumps=0,Landings=0,Contacts=0,PriorShots=0,PriorAmmo=0,Views=0;
        int32 ReleaseSite=INDEX_NONE;
        int32 Alloy=0,ClaimWave=0;
        float Since=0,ReleaseAt=0;
        double Peak=0,Base=0,PriorDamage=0,Result=0,AttemptAt=0,ClearAt=0;
        FSkyFilm Film;
        FRotator TurnFrom=FRotator::ZeroRotator;
        double BoardAt=-1.;
        FKey Held;
        TArray<uint8> Original;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<AActor> Flight;
        FVector Treads[3]{};
    };
    static FRun Run;
    if(Run.Finished)return;
    auto& Room=F.Proof;
    auto& Trail=F.SkySteps;
    const auto& Score=Room.Current;
    const auto* Args=FCommandLine::Get();
    const float Now=F.Clock,Dt=Now-Run.Since;
    const FVector Here=F.GetActorLocation();
    auto* Move=F.GetCharacterMovement();
    auto Finish=[&](const TCHAR* Error)
    {
        Run.Finished=true;
        if(Error)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("SkyRange complete FAIL %s phase=%d time=%.3f age=%.3f replay=%d pad=%d pos=%s base=%s last=%d targets=%d shots=%d hits=%d elapsed=%.3f aim=%.2f"),
                Error,int(Run.Phase),Now,Dt,int(Run.Replay),Run.Pad,*Here.ToString(),*GetNameSafe(F.GetMovementBaseObject()),
                Trail.Last,Trail.Targets,Score.Shots,Score.Hits,Score.Elapsed,F.Aim);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("SkyRange motion PASS jumps=%d landed=%d targets=3 repeat=1 outOfOrder=1 direct=%d score=4/4 elapsed=10.0 reset=1 cleanup=1 profile=unchanged views=%d"),
                Run.Jumps,Run.Landings,Run.Contacts,Run.Views);
            UE_LOG(LogTemp,Display,TEXT("SkyRange complete PASS"));
        }
        Run.Original.Reset();Run.Profile.Reset();
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||!Move||!F.Eye||!FParse::Param(Args,TEXT("RenderOffscreen")))
    {Finish(TEXT("requires isolated rendered trial"));return;}
    if(F.Dead||F.TrialFail||Now>40.f||Dt>(Run.Phase==EPhase::Score?12.f:5.f)||F.P->SaveRevision()!=0)
    {Finish(TEXT("timeout, prior failure or disk save"));return;}
    auto Bytes=[](UFluxSave* P)
    {
        TArray<uint8> Data;
        if(P)UGameplayStatics::SaveGameToMemory(P,Data);
        return Data;
    };
    auto View=[&](const TCHAR* Name)
    {
        if(!FParse::Param(Args,TEXT("FluxShots"))||!FApp::CanEverRender())return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++Run.Views;
    };
    auto Go=[&](EPhase Next)
    {
        Run.Phase=Next;Run.Since=Now;
        if((Next==EPhase::Jump||Next==EPhase::Aim)&&!Run.Replay&&Run.Film.Enabled())
            Run.TurnFrom=PC.GetControlRotation().GetNormalized();
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Button=[&](FKey K,EInputEvent Event)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Event,FPlatformTime::Cycles64()));
    };
    if(Run.Held.IsValid()&&Now>=Run.ReleaseAt)
    {
        Button(Run.Held,IE_Released);Run.Held=FKey();
    }
    auto Tap=[&](FKey K,EPhase Next)
    {
        Run.Held=K;Run.ReleaseAt=Now+.065f;Button(K,IE_Pressed);Go(Next);
    };
    FVector Wish=FVector::ZeroVector;
    bool Sight=false,Trigger=false;
    float Pull=0.f;
    // Send every axis exactly once, including neutral frames after each edge.
    ON_SCOPE_EXIT
    {
        auto Axis=[&](FKey K,float V)
        {
            PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Now-Previous,1,FPlatformTime::Cycles64()));
        };
        auto Raw=[&](double V)
        {
            return FMath::Abs(V)<.001?0.f:FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));
        };
        const FVector Local=FRotator(0,PC.GetControlRotation().Yaw,0).UnrotateVector(Wish.GetClampedToMaxSize2D(1.));
        Axis(EKeys::Gamepad_LeftX,Raw(Local.Y));Axis(EKeys::Gamepad_LeftY,Raw(Local.X));
        Axis(EKeys::Gamepad_LeftTriggerAxis,Sight?1.f:Pull);
        Axis(EKeys::Gamepad_RightTriggerAxis,Trigger?1.f:0.f);
    };
    const bool Ready=Dt>=.24f&&!Run.Held.IsValid();
    if(Run.Phase==EPhase::Title)
    {
        if(!Ready)return;
        Run.Profile=F.P.Get();Run.Original=Bytes(F.P.Get());
        if(F.Ready||F.Practice||Room.Active||F.Story||F.GateEnabled||Run.Original.IsEmpty())
        {Finish(TEXT("operator screen"));return;}
        Tap(EKeys::Gamepad_FaceButton_Left,EPhase::Picker);return;
    }
    if(Run.Phase==EPhase::Picker)
    {
        if(!Ready)return;
        if(!Room.Picker||!Room.Loan){Finish(TEXT("loan picker"));return;}
        Tap(EKeys::Gamepad_FaceButton_Bottom,EPhase::Desk);return;
    }
    if(Run.Phase==EPhase::Home)
    {
        if(!Ready||FScreenshotRequest::IsScreenshotRequested())return;
        if(Room.Active||F.Practice||F.Ready||F.Story||F.ProofPending||!F.ProofKits.IsEmpty()||
           ProofroomOwner(F.GetWorld())||Trail.Lesson||Trail.Targets||Trail.Contacts||Trail.FinishAt!=0.||F.SavePending||
           F.P.Get()!=Run.Profile.Get()||Bytes(F.P.Get())!=Run.Original)
        {Finish(TEXT("campaign or world changed on return"));return;}
        if(Run.Jumps!=5||Run.Landings!=5||Run.Contacts!=5||Run.Flight.IsValid())
        {Finish(TEXT("missing physical evidence"));return;}
        Finish(nullptr);return;
    }
    // The screen transition consumes the synthetic button in the input pass.
    if(!Ready&&(Run.Phase==EPhase::Desk||Run.Phase==EPhase::Deploy||Run.Phase==EPhase::Restart))return;
    if(!Room.Active||!Room.Loan||!F.Practice||!F.Story||F.Story.Get()!=Run.Profile.Get()||F.P==F.Story||
       F.P->ProfileSlot!=INDEX_NONE||!F.P->Bench.Loan||F.P->Kills||F.P->SkystepMask||F.P->GunXP[0]!=180||
       F.P->Owned.Num()!=UFluxSave::GunCount()||F.SavePending||F.Story->SaveRevision()!=0)
    {Finish(TEXT("loan isolation or progression"));return;}
    if(Run.Phase==EPhase::Desk)
    {
        if(!Ready)return;
        FString Why;
        if(!F.Menu||!Room.Console||Room.Next.Lane||Room.Next.Wing||Room.Next.Meters()!=14||Room.Preview||
           !VerifyProofroom(F.GetWorld(),Why))
        {Finish(Why.IsEmpty()?TEXT("default Single loan"):*Why);return;}
        Run.Alloy=F.P->Alloy;Run.ClaimWave=F.P->SkystepWave;
        Tap(EKeys::Gamepad_FaceButton_Bottom,EPhase::Deploy);return;
    }
    if(F.P->Alloy!=Run.Alloy||F.P->SkystepWave!=Run.ClaimWave||F.P->Equipped!=0||F.P->Roll(0).PrecisionXP)
    {Finish(TEXT("loan reward or weapon drift"));return;}
    if(Run.Phase==EPhase::Recall||Run.Phase==EPhase::Menu||Run.Phase==EPhase::Return)
    {
        if(Run.Phase==EPhase::Return&&Dt<.10f)Pull=.30f;
        if(!Ready)return;
        if(!Room.Console||!F.Menu||!Room.Runs[0].Score.Done||Room.Runs[0].Score.Damage!=Run.Result)
        {Finish(TEXT("desk lost completed score"));return;}
        if(Run.Phase==EPhase::Recall)Tap(EKeys::Gamepad_FaceButton_Top,EPhase::Restart);
        else if(Run.Phase==EPhase::Menu)Tap(EKeys::Gamepad_DPad_Down,EPhase::Lane);
        else
        {
            if(F.BenchDesk.Active||F.Chart||Room.Setup.Lane!=1||Score.Started||Room.Pending)
            {Finish(TEXT("light trigger did not isolate the desk"));return;}
            UE_LOG(LogTemp,Display,TEXT("SkyRange chord PASS light=0.30 desk=1 deep=0.75 bench=1 score=unchanged"));
            Tap(EKeys::Gamepad_Special_Left,EPhase::Home);
        }
        return;
    }
    if(Run.Phase==EPhase::Lane)
    {
        if(!Ready)return;
        if(!Room.Console||Room.Next.Lane!=1||Room.Next.Meters()!=14)
        {Finish(TEXT("select Strafe"));return;}
        Tap(EKeys::Gamepad_FaceButton_Bottom,EPhase::Strafe);return;
    }
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyRangeTrial),false,&F);
    auto Surface=[&](FVector Top,FHitResult& Contact)
    {
        return F.GetWorld()->LineTraceSingleByChannel(Contact,Top+FVector(0,0,115),Top-FVector(0,0,310),
                ECC_Visibility,Params)&&Contact.ImpactNormal.Z>.99;
    };
    if(Run.Phase==EPhase::Strafe)
    {
        if(!Ready)return;
        if(Room.Console||F.Menu||Room.Setup.Lane!=1||Trail.Lesson||Trail.Targets||Trail.Contacts||
           Trail.FinishAt!=0.||Trail.Last>=0||!Trail.Routes.IsEmpty()||
           Run.Flight.IsValid()||Score.Started||Score.Damage||Score.Shots||F.ProofPending)
        {Finish(TEXT("switch did not clear Single"));return;}
        for(const auto& Point:Run.Treads)
        {
            FHitResult Contact;
            if(!Surface(Point,Contact)||FMath::Abs(Contact.ImpactPoint.Z)>.5)
            {Finish(TEXT("old collision remains in Strafe"));return;}
        }
        Go(EPhase::Deep);return;
    }
    // Both pulls are analog only. Keep each sample steady on either side
    // of the D-pad edge and verify the actual route before leaving Strafe.
    if(Run.Phase==EPhase::Deep||Run.Phase==EPhase::Light)
    {
        const bool Deep=Run.Phase==EPhase::Deep;
        Pull=Deep?.75f:.30f;
        if(!Ready)return;
        const float Sample=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
        if(F.Menu||F.Chart||Room.Console||F.BenchDesk.Active||F.PadFeel.BlockLeft||
           PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||(Deep?Sample<.55f:Sample<=.18f||Sample>=.45f))
        {Finish(TEXT("analog chord precondition"));return;}
        Tap(EKeys::Gamepad_DPad_Right,Deep?EPhase::Bench:EPhase::Return);return;
    }
    if(Run.Phase==EPhase::Bench)
    {
        if(Dt<.10f)Pull=.75f;
        if(!Ready)return;
        if(!F.BenchDesk.Active||!F.Menu||Room.Console||F.Chart||F.BenchDesk.Armory||
           F.BenchDesk.Gun!=F.P->Equipped||Room.Pending||Score.Started)
        {Finish(TEXT("deep trigger did not isolate Gunsmith"));return;}
        Tap(EKeys::Gamepad_FaceButton_Right,EPhase::Back);return;
    }
    if(Run.Phase==EPhase::Back)
    {
        if(!Ready)return;
        if(F.Menu||F.BenchDesk.Active||Room.Console||Room.Pending||Score.Started||F.Chart)
        {Finish(TEXT("return from Gunsmith"));return;}
        Go(EPhase::Light);return;
    }
    if(Room.Console||F.Menu||Room.Setup.Lane||Room.Setup.Wing||Room.Setup.Meters()!=14||
       !Trail.Lesson||Trail.Routes.Num()!=1||Trail.Routes[0].Steps!=3||!Trail.Routes[0].Owner.IsValid()||
       F.Bots.Num()!=1||!F.Bots[0].Pos.Equals(FVector(1400,0,0),.1)||Score.Limit!=10.||Score.Interrupted)
    {Finish(TEXT("invalid Single layout"));return;}
    const auto& Route=Trail.Routes[0];
    const double Half=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Feet=Here.Z-Half;
    const bool Ground=Move->IsMovingOnGround();
    const FRotator Along(-5.,Route.Direction.Rotation().Yaw,0.);
    const FVector Target=F.Bots[0].At(100);
    auto Toward=[&](FVector Point,double Brake)
    {
        const FVector Offset=Point-Here;
        Wish=Offset.GetSafeNormal2D()*FMath::Clamp(Offset.Size2D()/Brake,0.,1.);
    };
    if(Run.Phase==EPhase::Deploy||Run.Phase==EPhase::Restart)
    {
        if(!Ready)return;
        if(Run.Flight.IsValid()||Score.Started||Score.Shots||Score.Hits||Score.Damage||F.ProofPending||
           Trail.Last>=0||Trail.Targets||Trail.Contacts||Trail.FinishAt!=0.||
           !Route.Launch().Equals(FVector(-393,-515,0),1.)||
           !Route.Direction.Equals(FVector(0,1,0),.01)||Bytes(F.Story.Get())!=Run.Original)
        {Finish(TEXT("launch, restart or profile isolation"));return;}
        Run.Flight=Route.Owner;
        for(int32 I=0;I<3;++I)
        {
            FHitResult Contact;
            const auto* Block=Route.Block[I].Get();
            Run.Treads[I]=Route.At(I);
            if(!Block||!Block->IsRegistered()||Block->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||
               !Surface(Run.Treads[I],Contact)||Contact.GetComponent()!=Block||
               FMath::Abs(Contact.ImpactPoint.Z-Run.Treads[I].Z)>.5)
            {Finish(TEXT("step collision"));return;}
        }
        Run.Pad=0;
        Run.Replay=Run.Phase==EPhase::Restart;
        if(Run.Replay)
        {
            if(!Room.Runs[0].Score.Done||Room.Runs[0].Score.Damage!=Run.Result||!Ground)
            {Finish(TEXT("replay lost result"));return;}
            Go(EPhase::Walk);return;
        }
        F.SetActorLocation(Route.Launch()+FVector(0,0,Half+3.),false,nullptr,ETeleportType::TeleportPhysics);
        Move->StopMovementImmediately();PC.SetControlRotation(Along);
        Go(EPhase::Jump);return;
    }
    if(Run.Phase==EPhase::Walk)
    {
        // Walk clear of the first riser before turning into the launch lane.
        const FVector Corner(0,Route.Launch().Y,0);
        PC.SetControlRotation((Route.Launch()-Here).GetSafeNormal2D().Rotation());
        if(FVector::Dist2D(Here,Corner)>33.)Toward(Corner,160.);
        else Go(EPhase::Jump);
        return;
    }
    // Record only the first ascent. Let the launch relocation settle, then
    // hold the completed board before the next controller edge opens a menu.
    const bool Filming=!Run.Replay&&Run.Film.Enabled();
    if(Filming&&Run.Phase==EPhase::Score&&Score.Done&&Run.BoardAt<0.)Run.BoardAt=Now;
    const bool BoardShown=Run.BoardAt>=0.&&Now-Run.BoardAt>=.85;
    if(Filming&&!BoardShown&&(Run.Phase!=EPhase::Jump||Run.Pad!=0||Dt+.0001f>=.05f))
        Run.Film.Capture(Now);

    // Ease the shortest yaw and pitch arcs without banking the horizon.
    // The axes stay neutral until the turn reaches the exact requested view.
    auto Face=[&](const FRotator& Goal)
    {
        if(Filming&&(Run.Phase==EPhase::Jump||Run.Phase==EPhase::Aim))
        {
            const FRotator Arc=(Goal-Run.TurnFrom).GetNormalized();
            const double Angle=FMath::Max(FMath::Abs(Arc.Yaw),FMath::Abs(Arc.Pitch));
            const double Duration=FMath::Clamp(Angle*.44/90.,.38,.48);
            if(Angle>1.&&Dt<Duration)
            {
                const double U=FMath::SmoothStep(0.,Duration,double(Dt));
                PC.SetControlRotation(FRotator(Run.TurnFrom.Pitch+Arc.Pitch*U,Run.TurnFrom.Yaw+Arc.Yaw*U,0.));
                return false;
            }
        }
        PC.SetControlRotation(Goal);
        return true;
    };
    const FVector Top=Run.Treads[Run.Pad];
    if(Run.Phase==EPhase::Jump)
    {
        if(!Face(Along))return;
        const FVector From=Run.Pad?Run.Treads[Run.Pad-1]:Route.Launch();
        if(!Run.Pad&&!Run.Replay&&Dt<.64f)
        {
            if(Dt>=.38f&&Previous<Run.Since+.38f)View(TEXT("SkyRangeLaunch"));
            return;
        }
        if(FVector::Dist2D(Here,From)>40.){Toward(From,184.);return;}
        if(!Ground||!F.CanJump()||F.GetVelocity().Size2D()>55.||F.Aim>.12f||Run.Held.IsValid())return;
        if(Trail.Targets!=(Run.Replay?0:Run.Pad)){Finish(TEXT("jump progress"));return;}
        Run.Base=Run.Peak=Feet;Run.Airborne=false;++Run.Jumps;
        Wish=(Top-Here).GetSafeNormal2D();
        Tap(EKeys::Gamepad_FaceButton_Bottom,EPhase::Air);return;
    }
    if(Run.Phase==EPhase::Air)
    {
        Run.Peak=FMath::Max(Run.Peak,Feet);Run.Airborne|=!Ground;
        if(!Ground||Dt<.20f)
        {
            if(FVector::Dist2D(Here,Top)<52.)Wish=-F.GetVelocity().GetSafeNormal2D();
            else Toward(Top,149.);
            return;
        }
        if(!Run.Airborne||Run.Peak-Run.Base<92.||F.GetMovementBaseObject()!=Route.Block[Run.Pad].Get()||
           FMath::Abs(Feet-Top.Z)>6.)
        {Finish(TEXT("jump missed physical step"));return;}
        if(Trail.Last!=Run.Pad)return;
        ++Run.Landings;
        UE_LOG(LogTemp,Display,TEXT("SkyRange jump=%d pad=%d rise=%.1f feet=%.1f gap=%.1f base=%s"),
            Run.Jumps,Run.Pad,Run.Peak-Run.Base,Feet,FVector::Dist2D(Here,Top),*GetNameSafe(F.GetMovementBaseObject()));
        Go(EPhase::Settle);return;
    }
    if(!Ground||Trail.Last!=Run.Pad||F.GetMovementBaseObject()!=Route.Block[Run.Pad].Get())
    {Finish(TEXT("lost support"));return;}
    if(Run.Phase==EPhase::Settle)
    {
        if(Trail.Targets!=(Run.Replay?0:Run.Pad)||((Run.Replay||Run.Pad==0)&&Score.Started))
        {Finish(TEXT("climbing alone advanced the score"));return;}
        if(FVector::Dist2D(Here,Top)>40.){Toward(Top,184.);return;}
        if(Dt<.16f||F.GetVelocity().Size2D()>30.)return;
        if(!Run.Replay&&Run.Pad==0)
        {
            Run.ReleaseSite=Trail.Release(F);
            if(Run.ReleaseSite!=0){Finish(TEXT("launch footing"));return;}
        }
        if(!Run.Replay&&Run.Pad==1)
        {
            // Replay a deferred direct contact against an isolated copy of
            // the drill state. Never alter the live weapon or plate score.
            auto Probe=Trail;
            Probe.Targets=0;Probe.Direct=false;
            if(Probe.Release(F)!=INDEX_NONE){Finish(TEXT("out of turn release"));return;}
            Probe.Contact(F,INDEX_NONE);
            if(Probe.Direct){Finish(TEXT("untagged contact"));return;}
            Probe.Contact(F,Run.ReleaseSite);
            if(!Probe.Direct){Finish(TEXT("delayed contact lost its original tread"));return;}
            Probe.Targets=1;Probe.Direct=false;Probe.Contact(F,Run.ReleaseSite);
            if(Probe.Direct||Probe.Release(F)!=1){Finish(TEXT("old release scored twice"));return;}
            UE_LOG(LogTemp,Display,TEXT("SkyRange stamps PASS from=0 to=1 outOfOrder=0 repeat=0 untagged=0"));
        }
        if(Run.Replay&&Run.Pad==0)
        {
            // Pass the first step without firing. A direct hit from the
            // second step should still score on the normal damage board.
            ++Run.Pad;Go(EPhase::Jump);return;
        }
        Go(EPhase::Aim);return;
    }
    const auto Eye=F.Eye->GetComponentLocation();
    if(!Face((Target-Eye).Rotation()))return;
    if(Run.Phase==EPhase::Aim)
    {
        Sight=true;
        if(Dt<.30f||F.Aim<.96f||F.Fire>0||F.BlockTrigger||F.PadFeel.BlockRight)return;
        if(F.GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Params)||
           F.Ammo<=0||Score.Done||Score.Hits!=Score.Shots)
        {Finish(TEXT("obstructed or late aimed shot"));return;}
        Run.PriorShots=Score.Shots;Run.PriorAmmo=F.Ammo;Run.PriorDamage=Score.Damage;Run.AttemptAt=Score.Elapsed;
        Trigger=true;Go(EPhase::Fire);return;
    }
    if(Run.Phase==EPhase::Fire)
    {
        Sight=true;
        Trigger=Score.Shots==Run.PriorShots&&Dt<.05f;
        if(Dt<.09f)return;
        if(!Score.Live()||!F.ProofPending||Score.Shots!=Run.PriorShots+1||Score.Hits!=Score.Shots||
           Score.Damage<=Run.PriorDamage||Score.Casts||Score.Spells||F.Ammo!=Run.PriorAmmo-1||
           Trail.Contacts!=Score.Hits||Trail.Targets!=(Run.Replay?0:Run.Pad+1))
        {Finish(TEXT("direct shot, duplicate or out-of-order credit"));return;}
        if(Trail.Targets==3)
        {
            // Completion belongs to the scoring hit, not a later HUD frame.
            if(Trail.FinishAt<Run.AttemptAt||Trail.FinishAt>Run.AttemptAt+.08||
               Trail.FinishAt>Score.Elapsed||Trail.FinishAt<=0.||Trail.FinishAt>=Score.Limit)
            {Finish(TEXT("incorrect clearance time"));return;}
            Run.ClearAt=Trail.FinishAt;
        }
        else if(Trail.FinishAt!=0.){Finish(TEXT("premature clearance"));return;}
        ++Run.Contacts;
        UE_LOG(LogTemp,Display,TEXT("SkyRange direct=%d pad=%d replay=%d hits=%d targets=%d elapsed=%.3f damage=%.1f"),
            Run.Contacts,Run.Pad,int(Run.Replay),Score.Hits,Trail.Targets,Score.Elapsed,Score.Damage);
        if(Run.Contacts==1)View(TEXT("SkyRangeFirst"));
        if(Run.Contacts==4)View(TEXT("SkyRangeClear"));
        Go(EPhase::Release);return;
    }
    if(Run.Phase==EPhase::Release)
    {
        if(!Ready||F.Aim>.12f)return;
        if(Run.Replay)
        {
            if(Run.Pad!=1||Trail.Targets||Score.Hits!=1||!Score.Live())
            {Finish(TEXT("second tread bypassed the first"));return;}
            Tap(EKeys::Gamepad_DPad_Right,EPhase::Menu);return;
        }
        if(!Run.Pad&&Run.Contacts==1){Go(EPhase::Aim);return;}
        if(Run.Pad<2){++Run.Pad;Go(EPhase::Jump);return;}
        Go(EPhase::Score);return;
    }
    if(Run.Phase==EPhase::Score)
    {
        // Let the actual ten-second clock expire. An ascent never submits
        // an early score, creates a separate run or changes the held gun.
        if(Trail.Targets!=3||Trail.Contacts!=4||Trail.FinishAt!=Run.ClearAt||
           Score.Shots!=4||Score.Hits!=4||Score.Accuracy()!=100.||
           Score.Burst<=0.||Score.Damage<=Score.Burst)
        {Finish(TEXT("ordinary score changed"));return;}
        if(!Score.Done)return;
        if(Filming&&(!BoardShown||FScreenshotRequest::IsScreenshotRequested()))return;
        const auto& Record=Room.Runs[0];
        if(Score.Elapsed!=10.||F.ProofPending||!F.ProofKits.IsValidIndex(0)||!F.ProofKits[0]||
           F.ProofKits[0]==F.P||Record.Gun!=0||!Record.Setup.Same(Room.Setup)||!Record.Score.Done||
           Record.Score.Damage!=Score.Damage||Record.Score.Hits!=4||Bytes(F.Story.Get())!=Run.Original)
        {Finish(TEXT("ordinary score snapshot"));return;}
        Run.Result=Score.Damage;
        if(Filming)
            UE_LOG(LogTemp,Display,TEXT("SkyRange film frames=%d board=%.3f"),Run.Film.Frames,Now-Run.BoardAt);
        UE_LOG(LogTemp,Display,TEXT("SkyRange clock PASS clear=%.3f elapsed=%.3f hits=%d damage=%.1f"),
            Run.ClearAt,Score.Elapsed,Score.Hits,Run.Result);
        Tap(EKeys::Gamepad_DPad_Right,EPhase::Recall);return;
    }
    Finish(TEXT("unknown stage"));
}
#endif
