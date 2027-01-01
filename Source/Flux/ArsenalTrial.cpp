#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ArsenalMetal.h"
#include "ArsenalBudget.h"
#include "ArsenalDraw.h"
#include "ArsenalArc.h"
#include "SilverLayer.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace AtelierStudy
{
enum class EStep {Mount,Fire,Drain,Reload,Settle};
struct FRun
{
    ArsenalBudget::FRun Timing;
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UFluxSave> Before;
    TArray<uint8> Original;
    EStep Step=EStep::Mount;
    int First=Arsenal::FirstModel,Take=Arsenal::Models,Count=0;
    int Checks=0,Views=0,Shots=0,Tech=0,Reloads=0,StartXP=0,TriggerCount=0;
    bool Began=false,Closed=false,Shaded=true,Gallery=false;
    bool Inspected=false,Trigger=false,Stroke=false,Lift=false,Aligned=false,Jump=false,Press=false;
    float Start=0,Last=0,Touch=0,Hover=0;
    int32 HeldModel=INDEX_NONE;
};
static bool Tile(const UProceduralMeshComponent& Mesh,const UTexture* Want)
{
    if(!Want)return false;
    for(int J=0;J<Mesh.GetNumSections();++J){
        auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(J));
        if(Mat&&Mat->K2_GetTextureParameterValue(TEXT("WorkshopTile"))==Want)return true;
    }
    return false;
}
static bool Sight(Arsenal::EPump K,int Shots)
{
    using Key=Arsenal::EPump;
    return K==Key::Rise?Shots>0:K==Key::Fade?!Shots:true;
}
static bool Pull(AField& F,int Id,float Dt)
{
    using Key=Arsenal::EPump;
    const auto& Fire=F.Afterstorm;
    const auto& C=Fire.Atelier;
    const auto& D=Arsenal::Rule(Id);
    if(Fire.Tech>0)return F.Ammo==F.P->Magazine();
    switch(D.Pump){
    case Key::Beat:
        return !Fire.Shots||C.Primed||(C.Lifted&&C.Gap+Dt>=Arsenal::Time(Id));
    case Key::Rise:case Key::Fade:
        return !Fire.Shots?(D.Pump==Key::Rise?F.Aim<.25f:F.Aim>.84f):C.Primed;
    case Key::Repeat:case Key::Change:
        return !Fire.Shots||C.Primed;
    case Key::Vent:
        return C.Steam>0||C.Count<D.Cost;
    case Key::Low:case Key::Opening:case Key::Land:case Key::Forward:case Key::Back:
    case Key::Run:case Key::Reverse:case Key::Brace:case Key::Rest:case Key::Focus:
    case Key::Hitch:case Key::Tack:case Key::Haul:case Key::Reef:
    case Key::Glide:case Key::Thaw:case Key::Scull:case Key::Crack:
        return C.Primed;
    default:return true;
    }
}
static void Travel(AField& F,Arsenal::EPump K)
{
    using Key=Arsenal::EPump;
    const auto& C=F.Afterstorm.Atelier;
    if(F.Afterstorm.Tech>0)return;
    if(K==Key::Tack||K==Key::Reef||K==Key::Glide){
        F.AddMovementInput(FVector::RightVector,.79f);
        if(K==Key::Tack)F.AddMovementInput(FVector::ForwardVector,.76f);
        return;
    }
    if(C.Primed)return;
    if(K==Key::Hitch&&!C.Stance)F.AddMovementInput(FVector::ForwardVector,.97f);
    if(K==Key::Haul)F.AddMovementInput(FVector::ForwardVector,C.Stance?.83f:-.83f);
    if(K==Key::Crack&&C.Stance)F.AddMovementInput(FVector::ForwardVector,-.85f);
    if(K==Key::Scull)F.AddMovementInput(FVector::RightVector,C.Stance>0?-.88f:.88f);
    if(K==Key::Run||K==Key::Reverse){
        const float Side=K==Key::Reverse&&C.Stance>0?-.86f:.86f;
        F.AddMovementInput(FVector::RightVector,Side);
    }
    if(K==Key::Forward||K==Key::Back)
        F.AddMovementInput(FVector::ForwardVector,K==Key::Forward?.8f:-.8f);
}
}

// -FluxTrial -RenderOffscreen -FluxAtelier
// -AtelierStart=134 -AtelierTake=34 isolates the Ropewalk and Icehouse.
// -AtelierGallery keeps fittings and visuals but skips range shots.
// The parked save must be transient, unopened and byte-identical at exit.
void FluxAtelierTrial(AField& F,float Previous)
{
    using namespace AtelierStudy;
    static FRun R;
    if(R.Owner.Get()!=&F||Previous<=0){R=FRun{};R.Owner=&F;}
    if(R.Closed)return;
    const TCHAR* Args=FCommandLine::Get();
    const float Now=F.Clock,Dt=Now-Previous;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& A=F.Afterstorm;
    auto& Rig=F.AfterstormView;
    auto& Queue=F.Atelier;
    auto Stop=[&](const TCHAR* Why){
        R.Closed=true;
        R.Timing.Finish(TEXT("gun"),!R.Shaded,false);
        if(Why){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Atelier FAIL %s model=%d step=%d age=%.3f shots=%d contacts=%d tech=%d ammo=%d ready=%d count=%d meter=%.2f aim=%.2f life=%.3f pending=%d"),
                   Why,R.First+R.Count,int(R.Step),Now-R.Start,A.Shots,A.Contacts,A.Tech,F.Ammo,int(A.Atelier.Primed),
                   A.Atelier.Count,A.Atelier.Meter,F.Aim,A.Atelier.Life,Queue.Live.Num());
        }
        UE_LOG(LogTemp,Display,TEXT("Atelier complete %s first=%d models=%d shots=%d special=%d reloads=%d issued=%d settled=%d sweeps=%d bounces=%d surfaces=%d checks=%d views=%d shaded=%d"),
               F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.First,R.Count,R.Shots,R.Tech,R.Reloads,Queue.Launched,Queue.Arrived,
               Queue.Sweeps,Queue.Reflected,Queue.Stopped,R.Checks,R.Views,int(R.Shaded));
        FPlatformMisc::RequestExit(false);
    };
    auto Require=[&](bool OK,const TCHAR* Why){++R.Checks;if(!OK)Stop(Why);return OK;};
    if(!Require(F.Test&&F.TrialMode&&PC&&F.P&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
                FParse::Param(Args,TEXT("FluxAtelier"))&&!F.TrialFail,TEXT("offscreen rehearsal only")))return;
    if(F.LineOps.LowMotor||F.LineOps.HighMotor||F.LineOps.MotorOwner.IsValid()){
        Stop(TEXT("automated firing must never drive the motors"));return;
    }
    if(Now<.24f)return;
    if(ArsenalBudget::Measure()&&R.Began)
    {
        R.Timing.Tick();
        if(R.Timing.Pressed>0)
        {
            const double Elapsed=(FPlatformTime::Seconds()-R.Timing.Pressed)*1000.;
            const double EquipMS=R.Timing.First.Values.Last();
            R.Timing.Response.Record(Elapsed);
            UE_LOG(LogTemp,Display,TEXT("GearEquip gun model=%d baseline=%d bindMS=%.4f responseMS=%.4f nextTickMS=%.4f"),
                R.HeldModel,int32(ArsenalDraw::Original()),EquipMS,Elapsed,Elapsed-EquipMS);
            R.Timing.Pressed=0;
        }
    }
    if(!R.Began){
        if(!Require(!F.Proof.Active&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&
            UGameplayStatics::SaveGameToMemory(F.P.Get(),R.Original),TEXT("disposable save in memory")))return;
        R.Before=F.P.Get();
        FParse::Value(Args,TEXT("AtelierStart="),R.First);
        R.Take=Arsenal::ModelCount-R.First;
        FParse::Value(Args,TEXT("AtelierTake="),R.Take);
        R.Gallery=FParse::Param(Args,TEXT("AtelierGallery"));
        R.Shaded=!FParse::Param(Args,TEXT("ClassicAtelier"))&&!FParse::Param(Args,TEXT("NoSurfaceFinish"))&&FApp::CanEverRender();
        if(!Require(Arsenal::Handles(R.First)&&R.Take>0&&R.Take<=Arsenal::ModelCount-R.First,TEXT("valid model range")))return;
        F.Proof.Enter(F,true);
        F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Setup.Distance=0;
        F.Proof.Restart(F);
        if(!Require(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.P->Bench.Loan&&F.P->GunCount()==Arsenal::End&&
           F.P->Owned.Num()==Arsenal::End&&F.Bots.Num()==3,TEXT("all ammunition, fittings and proof plates available")))return;
        F.P->PrismMask=255;F.P->PrismRepair();
        ArsenalBudget::Trigger={};
        R.Began=true;
    }
    if(!Require(F.Proof.Active&&!F.Proof.Console&&!F.Menu&&F.P!=F.Story&&F.Bots.Num()==3&&
        !F.Dead&&!F.Clear&&F.HP>0&&F.Ready&&Now<1200.f,TEXT("range ownership")))return;
    auto& P=*F.P;
    if(R.Count==R.Take){
        if(FScreenshotRequest::IsScreenshotRequested())return;
        P.Equip(0);F.Equip();
        TArray<uint8> Buffer;
        if(!Require(!Rig.Active()&&!A.Anchor.IsValid()&&!A.Atelier.Primed&&!Queue.InFlight()&&
           Queue.Launched==Queue.Arrived&&!P.SaveRevision()&&P.Findings.Count==0&&P.Owned.Num()==Arsenal::End&&
           R.Before.Get()==F.Story.Get()&&F.Story&&!F.Story->SaveRevision()&&
           UGameplayStatics::SaveGameToMemory(F.Story.Get(),Buffer)&&Buffer==R.Original,
           TEXT("epochs released and original profile unchanged")))return;
        if(!Require(R.Gallery||(R.Reloads==R.Take&&R.Tech>=R.Take&&Queue.Sweeps>=R.Shots),TEXT("one live technique per family")))return;
        if(ArsenalBudget::Measure()&&!R.Gallery&&
           !Require(ArsenalBudget::Trigger.Count==R.Take,TEXT("one first-launch sample per receiver")))return;
        Stop(nullptr);return;
    }
    const int M=R.First+R.Count,I=M-Arsenal::FirstModel,Id=Arsenal::FirstIn(I);
    const auto& D=Arsenal::Design(M);
    const bool Hero=FParse::Param(Args,TEXT("AtelierAllViews"))||I==Arsenal::HouseStart[D.House]||R.Count==0||R.Count==R.Take-1;
    auto Capture=[&](const TCHAR* What){
        if(!Hero||!FParse::Param(Args,TEXT("FluxShots"))||FScreenshotRequest::IsScreenshotRequested())return;
        const FString File=FString::Printf(TEXT("Atelier%03d%s.png"),M,What);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        ++R.Views;
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool Held){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,Dt,1,FPlatformTime::Cycles64()));
    };
    auto Button=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(R.Step==EStep::Mount){
        if(FScreenshotRequest::IsScreenshotRequested())return;
        const int Slot=I%6+1;
        int64 Fit=0;
        Fit=BenchRules::Set(Fit,BenchRules::ThrowLever,Slot);
        Fit=BenchRules::Set(Fit,BenchRules::Reticle,Slot);
        Fit=BenchRules::Set(Fit,BenchRules::Tint,7-Slot);
        Fit=BenchRules::Set(Fit,BenchRules::Charm,Slot);
        const int32 Sockets=I%2?Prism::Pair(1+I%4,5+I%4):0;
        if(ArsenalBudget::Measure())
        {
            // Identical selection dwell and fittings in both halves of the A/B.
            if(R.HeldModel!=M){R.HeldModel=M;R.Hover=Now;}
            if(Now-R.Hover>=.066f)ArsenalDraw::Preview(F,M,Fit,Sockets);
            if(Now-R.Hover<.24f)return;
        }
        if(!Require(P.Gun(Id).Model==M&&P.Owned.Contains(Id)&&P.GunLevel(Id)==3&&
            P.ArtFamily(Id)==D.Art&&P.CanTemper(Id),TEXT("registered receiver and training")))return;
        P.Skins[Id]=I%12;
        if(!Require(P.Bench.Fit(P,Id,Fit)&&P.Bench.Record(P,Id,2,Fit)&&P.Bench.Get(Id)==Fit&&
            P.Bench.Pattern(Id,2)==Fit,TEXT("gunsmith fit and saved build")))return;
        if(I%2&&!Require(P.PrismFit(Id,Sockets),TEXT("prism compatibility")))return;
        if(!Require(P.Equip(Id),TEXT("equip selected item")))return;
        F.Proof.Current=FProofScore{};F.Proof.Pending=false;F.ProofPending=nullptr;
        F.Proof.Spread.Initialize(16759+I);
        F.Proof.Preview=Id;
        F.SetActorLocationAndRotation(FVector(0,0,98),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->ClearAccumulatedForces();F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        F.StopJumping();
        for(auto& B:F.Bots)B.HP=B.Max=100000.f;
        if(ArsenalBudget::Measure())R.Timing.Pressed=FPlatformTime::Seconds();
        F.Equip();
        if(R.Timing.Pressed>0)
        {
            R.Timing.First.Record((FPlatformTime::Seconds()-R.Timing.Pressed)*1000.);
            ArsenalBudget::Trigger.Mount(M,F.Swap);
        }
        F.FillMag();
        if(D.Pump==Arsenal::EPump::Low){F.Ammo=D.Cost;F.Mags.Add(Id,F.Ammo);}
        F.Swap=F.Aim=F.Reload=F.Fire=F.Cast=F.Kick=F.Rebound=F.ToastTime=0;
        F.BlockTrigger=false;F.Cursor=P.Owned.IndexOfByKey(Id);
        Axis(EKeys::Gamepad_LeftTriggerAxis,false);
        Axis(EKeys::Gamepad_RightTriggerAxis,false);
        R.Step=EStep::Fire;R.Start=Now;R.StartXP=P.GunXP[Id];
        R.Inspected=R.Trigger=R.Stroke=R.Lift=R.Aligned=R.Press=R.Jump=false;
        if(!Require(A.Gun==Id&&!A.Anchor.IsValid()&&!A.Atelier.Primed&&Rig.Active()&&Rig.Model==M&&
           Rig.Drive.IsValid()&&F.VectorParts.Num()>=6&&F.ReloadMag&&F.ReloadMag->GetNumSections()>0,
           TEXT("nine-piece live receiver")))return;
        for(int J=0;J<6;++J){
            auto* Part=F.VectorParts[J].Get();
            if(!Require(Part&&Part->GetNumSections()>0&&Part->GetAttachParent()==F.Weapon.Get(),TEXT("separate motion joint")))return;
        }
        if(R.Shaded&&!Require(Tile(*F.Weapon,ArsenalMetal::Family(M)),TEXT("native 2K die on weapon")))return;
        return;
    }
    const float T=Now-R.Start;
    if(!Require(T<14.f&&P.Equipped==Id&&Rig.Active()&&A.Gun==Id,TEXT("receiver timeout or unexpected swap")))return;
    const auto Key=D.Pump;
    const int Target=Key==Arsenal::EPump::Change&&A.Anchor.IsValid()?2:1;
    const auto& B=F.Bots[Target];
    const double Height=Key==Arsenal::EPump::Crit?164.:D.Flight==Arsenal::EFlight::Vault?80.:107.;
    PC->SetControlRotation((B.At(Height)-F.Eye->GetComponentLocation()).Rotation());
    if(!R.Inspected&&T>.23f){
        const auto Hand=F.Hands.DebugState(F);
        if(!Require(Hand.Valid&&Hand.Model==M&&Rig.Lamps[0].IsValid()&&!Rig.Tip(F).ContainsNaN(),
             TEXT("hand bind, light and muzzle")))return;
        R.Inspected=true;
        Capture(TEXT("Hip"));
        if(R.Gallery){++R.Count;R.Step=EStep::Mount;return;}
    }
    if(R.Step==EStep::Fire&&T>.26f){
        if(Key==Arsenal::EPump::Land||Key==Arsenal::EPump::Glide){
            const bool Down=T>.29f&&T<.43f;
            if(Down!=R.Jump){Button(EKeys::Gamepad_FaceButton_Bottom,Down);R.Jump=Down;}
        }
        Travel(F,Key);
        Axis(EKeys::Gamepad_LeftTriggerAxis,Key==Arsenal::EPump::Thaw?!A.Atelier.Stance:Sight(Key,A.Shots));
        const bool Held=T>.57f&&Pull(F,Id,Dt);
        if(ArsenalBudget::Measure())ArsenalBudget::Trigger.Signal(Now,Held);
        Axis(EKeys::Gamepad_RightTriggerAxis,Held);
        const auto Hand=F.Hands.DebugState(F);
        R.Trigger|=Hand.TriggerYaw<-1.f&&FMath::Abs(F.VectorParts[3]->GetRelativeRotation().Pitch-1.2*Hand.TriggerYaw)<.085;
        R.Stroke|=Rig.Drive.IsValid()&&Rig.Drive->GetRelativeLocation().X<-.07;
        if(A.Tech>0&&F.Ammo<P.Magazine()){
            Capture(TEXT("Technique"));R.Step=EStep::Drain;R.Last=Now;
        }
        return;
    }
    if(R.Step==EStep::Drain){
        Axis(EKeys::Gamepad_RightTriggerAxis,false);
        Axis(EKeys::Gamepad_LeftTriggerAxis,false);
        if(Queue.InFlight()||Now-R.Last<.22f)return;
        if(!Require(A.Shots>0&&A.Tech>0&&A.Contacts>0&&F.Proof.Current.Shots==A.Shots&&
            F.Proof.Current.Hits>0&&F.Proof.Current.Hits<=A.Shots&&F.Proof.Current.Damage>0&&
            R.Trigger&&R.Stroke,TEXT("registered technique, one proof entry, slide and trigger")))return;
        R.TriggerCount=A.Shots;R.Step=EStep::Reload;R.Touch=Now;
        if(F.Reload<=0){Button(EKeys::Gamepad_FaceButton_Left,true);R.Press=true;}
        return;
    }
    if(R.Step==EStep::Reload){
        if(R.Press&&Now-R.Touch>.089f){Button(EKeys::Gamepad_FaceButton_Left,false);R.Press=false;}
        if(F.Reload>0){
            const float U=1-F.Reload/P.ReloadTime();
            if(U>=.36f&&U<=.68f){
                if(!R.Lift)Capture(TEXT("Reload"));
                R.Lift|=F.ReloadMag->GetRelativeLocation().Z<-4.f;
                R.Aligned|=F.Hands.DebugState(F).ContactError<.011;
                if(!Require(!A.Atelier.Primed&&!A.Anchor.IsValid()&&!A.Atelier.Steam,TEXT("reload clears prepared trigger")))return;
            }
            return;
        }
        if(Now-R.Touch<.38f)return;
        if(!Require(R.Lift&&R.Aligned&&F.Ammo==P.Magazine()&&R.TriggerCount==A.Shots&&P.GunXP[Id]==R.StartXP&&
            !P.Findings.Count&&!P.SaveRevision(),TEXT("hand follows magazine, reload without progression")))return;
        R.Step=EStep::Settle;R.Last=Now;
        return;
    }
    if(R.Step==EStep::Settle&&Now-R.Last>.08f){
        UE_LOG(LogTemp,Display,TEXT("Atelier range model=%d id=%d shots=%d contacts=%d technique=%d sweeps=%d"),
               M,Id,A.Shots,A.Contacts,A.Tech,Queue.Sweeps);
        R.Shots+=A.Shots;R.Tech+=A.Tech;++R.Reloads;
        ++R.Count;R.Step=EStep::Mount;
    }
}
#endif
