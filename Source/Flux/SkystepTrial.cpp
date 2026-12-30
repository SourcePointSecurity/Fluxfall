#include "Field.h"
#include "StrongholdRules.h"
#include "SkystepCorridors.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "SkystepFilm.h"
#include "UObject/UnrealType.h"

namespace Skystep
{
// Used during the normal 1,296-sector survey as well as the motion replay.
bool Inspect(AField& F)
{
    const auto& T=F.SkySteps;
    if(T.Routes.Num()>Styles)return false;
    int Mask=0;
    const auto* Capsule=F.GetCapsuleComponent();
    const auto Half=Capsule->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SkystepAudit),false,&F);
    for(const auto& R:T.Routes)
    {
        if(R.Steps<2||R.Steps>MaxPads||!R.Owner.IsValid()||
           R.Prize<0||R.Prize>=Styles||(Mask&(1<<R.Prize))||!R.Direction.IsNormalized()||
           !F.Nav.Connected(R.Launch())||!KeepsLanes(F,R)||
           (FApp::CanEverRender()&&!R.Claimed(*F.P)&&(!R.Badge.IsValid()||R.Badge->GetNumSections()<3)))return false;
        FBreadcrumbPath Approach;
        if(!Approach.Build(F.Nav,FVector::ZeroVector,R.Launch(),false)||Approach.Legs.Num()<2||
           !Approach.Legs.Last().Equals(R.Launch(),1.))
        {
            UE_LOG(LogTemp,Error,TEXT("Skystep no grounded route wave=%d code=%d legs=%d launch=%s"),
                F.P->Wave,R.Prize,Approach.Legs.Num(),*R.Launch().ToString());
            return false;
        }
        Mask|=1<<R.Prize;
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()-.3f,Half-.3f);
        for(int N=0;N<R.Steps;++N)
        {
            const auto Point=R.At(N);
            const auto* Body=R.Block[N].Get();
            if(FApp::CanEverRender())
            {
                const auto* M=R.Chevron[N].Get();
                if(!M)return false;
                const auto Dye=R.Chevron[N]->K2_GetVectorParameterValue(TEXT("Color"));
                if(!R.Claimed(*F.P)&&((R.Prize==0&&Dye.R<=Dye.G)||
                    (R.Prize==1&&Dye.G<=Dye.B)||(R.Prize==2&&Dye.B<=Dye.R)))return false;
            }
            FHitResult Hit;
            const bool Clear=Body&&Body->IsRegistered()&&Body->IsCollisionEnabled()&&
                !F.Nav.Walkable(Point)&&Body->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&
                F.GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,120),Point-FVector(0,0,28),ECC_Visibility,Params)&&
                Hit.GetComponent()==Body&&FMath::Abs(Hit.ImpactPoint.Z-Point.Z)<.2&&Hit.ImpactNormal.Z>.99&&
                !F.GetWorld()->SweepTestByChannel(Point+FVector(0,0,Half+3),Point+FVector(0,0,Half+126),
                    FQuat::Identity,ECC_Pawn,Shape,Params);
            if(!Clear)
            {
                UE_LOG(LogTemp,Error,TEXT("Skystep blocked site wave=%d code=%d step=%d top=%.1f contact=%.1f"),
                    F.P->Wave,R.Prize,N,Point.Z,Hit.ImpactPoint.Z);
                return false;
            }
        }
    }
    return true;
}
}

// Move to each launch lane once. Every ensuing ascent is performed entirely
// through the gamepad stick, alternating A and Space, and ACharacter physics.
void FluxSkystepTrial(AField& F,APlayerController& PC,float Previous)
{
    using namespace Skystep;
    enum ETrial { Find,Position,OpenMap,ReadMap,ClearMap,PinMap,CloseMap,RunUp,Air,Planted,Leave,Check,Finish };
    struct FRun
    {
        ETrial Phase=Find;
        int Wave=1,Mode=0,Index=0,Pad=0,Jumps=0,Settled=0,Views=0,Docked=0,Plates=0,Mask=0,Checks=0;
        int Alloy=0,Owned=0,PriorMask=0,Pins=0,ToMap=0;
        int64 Books=0;
        bool Done=false;
        float Since=0,Release=0;
        double Peak=0,BaseZ=0;
        FSkyFilm Film;
        FKey Key;
        TArray<FFlight,TInlineAllocator<Styles>> Saved;
    };
    static FRun RouteState;
    if(RouteState.Done)return;
    const auto* Args=FCommandLine::Get();
    auto& T=F.SkySteps;
    auto* P=F.P.Get();
    auto* Move=F.GetCharacterMovement();
    const auto* SerialField=FindFProperty<FInt64Property>(UFluxSave::StaticClass(),TEXT("TomeSerial"));
    const auto BookCount=[&](){return SerialField->GetPropertyValue_InContainer(P);};
    const FVector Here=F.GetActorLocation();
    const float Now=F.Clock;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Button=[&](FKey K,EInputEvent E){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,E,FPlatformTime::Cycles64()));};
    auto Axis=[&](FKey K,double V)
    {
        float Raw=FMath::Abs(V)<.001?0.f:FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Raw,Now-Previous,1,FPlatformTime::Cycles64()));
    };
    auto End=[&](const TCHAR* Why)
    {
        RouteState.Done=true;
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Skystep complete FAIL %s mode=%d wave=%d state=%d route=%d step=%d time=%.2f pos=%s active=%d next=%d mask=%d"),
                Why,RouteState.Mode,RouteState.Wave,int(RouteState.Phase),RouteState.Index,RouteState.Pad,Now,*Here.ToString(),T.Active,T.Next,P?P->SkystepMask:-1);
        }
        else UE_LOG(LogTemp,Display,TEXT("Skystep complete PASS mode=%d flights=3 pads=%d jumps=%d docks=%d claims=7 persisted=7 cleanup=3 checks=%d views=%d"),
            RouteState.Mode,RouteState.Plates,RouteState.Jumps,RouteState.Docked,RouteState.Checks,RouteState.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!P||!Move||!SerialField||F.Practice||F.Proof.Active||!FParse::Param(Args,TEXT("RenderOffscreen")))
    {End(TEXT("isolated trial required"));return;}
    const double Half=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(Previous<=0)
    {
        FParse::Value(Args,TEXT("SkyRoute="),RouteState.Mode);
        if(RouteState.Mode<0||RouteState.Mode>2){End(TEXT("mode"));return;}
        P->JourneyId=RouteState.Mode;
        F.Seed=P->CampaignSeed=757+RouteState.Mode*17;
    }
    auto Shot=[&](const TCHAR* Label)
    {
        if(!FParse::Param(Args,TEXT("FluxShots"))||!FApp::CanEverRender())return;
        const FString Name=FString::Printf(TEXT("Skystep%d_%s.png"),RouteState.Index,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        ++RouteState.Views;
    };
    auto Set=[&](ETrial Phase){RouteState.Phase=Phase;RouteState.Since=Now;};
    auto Steer=[&](FVector Wish)
    {
        const auto Local=FRotator(0,PC.GetControlRotation().Yaw,0).UnrotateVector(Wish.GetClampedToMaxSize2D(1.));
        Axis(EKeys::Gamepad_LeftX,Local.Y);Axis(EKeys::Gamepad_LeftY,Local.X);
    };
    auto Calm=[&]()
    {
        F.Ready=true;F.Evade=5;
        if(RouteState.Phase<OpenMap||RouteState.Phase>CloseMap)F.Menu=F.Chart=false;
        F.Spawn=999;F.Left=1;F.BossPending=false;F.Wait=0;
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();
    };
    if(RouteState.Key.IsValid()&&Now>=RouteState.Release){Button(RouteState.Key,IE_Released);RouteState.Key=FKey();}
    if(Now<.24f){Calm();return;}
    const float Dt=Now-RouteState.Since;
    if(Now>95||Dt>7.f||F.Dead||P->SaveRevision()!=0){End(TEXT("timeout, death or disk save"));return;}
    ++RouteState.Checks;
    Calm();
    if(RouteState.Phase==Find)
    {
        P->Wave=RouteState.Wave;P->CacheWave=0;P->CacheMask=0;
        F.Sector();Calm();F.Nav.Update(FVector::ZeroVector);
        if(!Inspect(F)){End(TEXT("transit, contact or surface"));return;}
        int Docks=0;
        for(auto& R:T.Routes)Docks+=R.Bridge;
        if(T.Routes.Num()<Styles||(!Docks&&RouteState.Mode==0))
        {
            if(++RouteState.Wave>38)End(TEXT("no complete launch site"));
            return;
        }
        RouteState.Saved=T.Routes;
        RouteState.PriorMask=P->CacheMask;
        // Attempting the last jump first must never grant a parcel.
        T.Land(F,0,T.Routes[0].Steps-1);
        if(P->SkystepMask||T.Active>=0||T.Held<=0){End(TEXT("bypass"));return;}
        T.Held=0;
        UE_LOG(LogTemp,Display,TEXT("Skystep loaded district=%s wave=%d bridges=%d mode=%d"),*F.District,RouteState.Wave,Docks,P->JourneyId);
        Set(Position);return;
    }
    if(RouteState.Phase==Check)
    {
        if(RouteState.Pins!=6||RouteState.ToMap!=3||RouteState.Mask!=7||P->SkystepMask!=7||P->SkystepWave!=RouteState.Wave||P->CacheMask!=RouteState.PriorMask||
           RouteState.Plates!=RouteState.Settled||RouteState.Jumps!=RouteState.Plates+RouteState.Docked){End(TEXT("incomplete ascent"));return;}
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(P,Bytes)){End(TEXT("memory save"));return;}
        auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!Restored||Restored->SkystepWave!=RouteState.Wave||Restored->SkystepMask!=7||
           Restored->JourneyId!=RouteState.Mode||Restored->Alloy!=P->Alloy){End(TEXT("reward persistence"));return;}
        const int Money=P->Alloy;
        const auto Serial=BookCount();
        const auto* LootRoll=FindFProperty<FIntProperty>(UFluxSave::StaticClass(),TEXT("LootSerial"));
        if(!LootRoll){End(TEXT("weapon counter"));return;}
        const int Weapons=LootRoll->GetPropertyValue_InContainer(P);
        auto& Guide=F.Guideway;
        for(int I=0;I<Styles;++I)
        {
            const auto& Start=T.Routes[I];
            const int Spent=(I+1)%Styles;
            // Temporarily reopen just the departure route on the isolated trial
            // profile. Transfer directly to a low, middle or high spent tread.
            {
                TGuardValue<int32> Reopen(P->SkystepMask,P->SkystepMask&~(1<<Start.Prize));
                {
                    TGuardValue<bool> Pause(F.Menu,true),Chart(F.Chart,true);
                    if(!Guide.CycleClimb(F)||Guide.Climb!=I||Guide.Goal!=FBreadcrumbs::EGoal::Ascent||
                       !Guide.Destination.Equals(Start.Launch(),.1)){End(TEXT("transfer pin"));return;}
                }
                T.Land(F,I,0);
                if(T.Active!=I||T.Next!=1){End(TEXT("transfer launch"));return;}
                T.Time=Start.Par()+.5f;
                T.Land(F,Spent,I*(T.Routes[Spent].Steps-1)/(Styles-1));
                if(T.Active>=0||T.Next||T.Time!=0){End(TEXT("spent tread retained progress"));return;}
                T.Land(F,I,1); // The late second landing cannot resume the abandoned climb.
                if(T.Active>=0||T.Next||T.Held<=0||Start.Claimed(*P)){End(TEXT("late return"));return;}
            }
            Guide.Tick(F,.001f); // Claim invalidation must win over the cached route refresh.
            if(Guide.Climb>=0||Guide.Mode!=FBreadcrumbs::EFocus::Auto||Guide.Goal==FBreadcrumbs::EGoal::Ascent)
            {End(TEXT("spent pin"));return;}
            for(int N=0;N<Start.Steps;++N)T.Land(F,I,N);
        }
        if(P->Alloy!=Money||BookCount()!=Serial||LootRoll->GetPropertyValue_InContainer(P)!=Weapons||
           P->SkystepMask!=7||P->CacheMask!=RouteState.PriorMask||T.Active>=0||T.Next||T.Time!=0)
        {End(TEXT("repeat claim"));return;}
        F.Sector();Calm();
        if(T.Routes.Num()!=Styles){End(TEXT("reload count"));return;}
        for(int I=0;I<Styles;++I)
        {
            const auto& Old=RouteState.Saved[I];
            const auto& New=T.Routes[I];
            if(Old.Owner.IsValid()||!New.Owner.IsValid()||New.Badge.IsValid()||New.Prize!=Old.Prize||
               !New.Foot.Equals(Old.Foot,.01)||New.Bend!=Old.Bend||!New.Claimed(*P)||New.Steps!=Old.Steps)
            {End(TEXT("seed or cleanup"));return;}
        }
        if(RouteState.Film.Enabled())UE_LOG(LogTemp,Display,TEXT("Skystep film frames=%d"),RouteState.Film.Frames);
        UE_LOG(LogTemp,Display,TEXT("Skystep pins PASS visited=%d plotted=%d cleared=1 skipped=3"),RouteState.ToMap,RouteState.Pins);
        Set(Finish);return;
    }
    if(RouteState.Phase==Finish)
    {
        if(Dt>.27f&&!FScreenshotRequest::IsScreenshotRequested())End(nullptr);
        return;
    }
    if(!T.Routes.IsValidIndex(RouteState.Index)){End(TEXT("missing flight"));return;}
    const auto& R=T.Routes[RouteState.Index];
    auto Tap=[&](FKey ButtonKey,ETrial Phase)
    {
        RouteState.Key=ButtonKey;Button(ButtonKey,IE_Pressed);RouteState.Release=Now+.065f;
        Set(Phase);
    };
    if(RouteState.Phase>=OpenMap&&RouteState.Phase<=CloseMap)
    {
        if(F.Chart&&Dt>=.16f&&Previous<RouteState.Since+.16f)
        {
            if(RouteState.Phase==OpenMap)Shot(TEXT("Chart"));
            if(RouteState.Phase==PinMap)Shot(TEXT("Pin"));
        }
        if(Dt<.28f||RouteState.Key.IsValid())return;
        auto& G=F.Guideway;
        const auto Ascend=FBreadcrumbs::EFocus::Ascent;
        const auto Auto=FBreadcrumbs::EFocus::Auto;
        if(RouteState.Phase==CloseMap)
        {
            if(F.Chart||F.Menu||G.Mode!=Ascend||G.Climb!=RouteState.Index){End(TEXT("lost map pin"));return;}
            ++RouteState.ToMap;
            Set(Position);return;
        }
        if(!F.Chart||!F.Menu){End(TEXT("open route map"));return;}
        if(RouteState.Phase==OpenMap)
        {
            if(G.Mode!=Auto||G.Climb>=0){End(TEXT("stale map pin"));return;}
            if(RouteState.Index==0)F.Soundings.Track=true;
            Tap(EKeys::Gamepad_RightThumbstick,RouteState.Index==0?ReadMap:PinMap);
            return;
        }
        if(RouteState.Phase==ClearMap)
        {
            if(G.Mode!=Auto||G.Climb>=0){End(TEXT("clear map pin"));return;}
            Tap(EKeys::N,PinMap);return;
        }
        const int Wanted=RouteState.Phase==PinMap?RouteState.Index:RouteState.Pins;
        if(!T.Routes.IsValidIndex(Wanted)||G.Mode!=Ascend||F.Soundings.Track||G.Climb!=Wanted||
           G.Goal!=FBreadcrumbs::EGoal::Ascent||!G.Destination.Equals(T.Routes[Wanted].Launch(),.1)||
           G.Path.Legs.Num()<2||G.Path.Length<=0){End(TEXT("plot each climb"));return;}
        ++RouteState.Pins;
        if(RouteState.Phase==ReadMap)
        {
            if(RouteState.Pins<Styles)Tap(RouteState.Pins==1?EKeys::N:EKeys::Gamepad_RightThumbstick,ReadMap);
            else Tap(EKeys::Gamepad_LeftThumbstick,ClearMap);
            return;
        }
        Tap(EKeys::M,CloseMap);
        return;
    }
    // Ground setup ends at RunUp. Transform changes thereafter come only
    // from ACharacter movement until the next flight starts.
    if(RouteState.Phase==Position)
    {
        if(RouteState.Mode==1&&F.Trek.Pending)
        {
            // The first district starts at the Expedition contract sheet.
            // Allow its neutral frame, then deliberately sign through A.
            if(Dt>=.24f&&Previous<RouteState.Since+.24f)
            {
                RouteState.Key=EKeys::Gamepad_FaceButton_Bottom;
                Button(RouteState.Key,IE_Pressed);RouteState.Release=Now+.067f;
            }
            return;
        }
        if(RouteState.Key.IsValid())return;
        if(RouteState.Mode==1&&!Driftbound::Signed(*P)){End(TEXT("unsigned Expedition"));return;}
        if(RouteState.ToMap==RouteState.Index)
        {
            // Returning to the spawn makes the map test independent of the
            // previous high deck. The trial never snaps the player mid-jump.
            F.SetActorLocation(FVector(0,0,Half+3),false,nullptr,ETeleportType::TeleportPhysics);
            Move->StopMovementImmediately();
            F.Nav.Update(FVector::ZeroVector);
            Tap(EKeys::Gamepad_DPad_Right,OpenMap);return;
        }
        F.Anomaly=0;Move->GravityScale=1;Move->JumpZVelocity=480;
        F.SetActorLocation(R.Foot-R.Direction*523.+FVector(0,0,Half+3),false,nullptr,ETeleportType::TeleportPhysics);
        Move->StopMovementImmediately();
        RouteState.Pad=0;RouteState.Plates+=R.Steps;
        RouteState.Owned=P->Owned.Num();RouteState.Books=BookCount();RouteState.Alloy=P->Alloy;
        PC.SetControlRotation(FRotator(RouteState.Film.Enabled()?-6:-3,R.Direction.Rotation().Yaw,0));
        Set(RunUp);return;
    }
    const bool Film=RouteState.Index==0&&RouteState.Film.Enabled();
    if(Film)
    {
        if(RouteState.Phase==RunUp&&Dt<.11f){Steer(FVector::ZeroVector);return;}
        if(RouteState.Phase!=Leave||Dt<1.08f)RouteState.Film.Capture(Now);
        if(RouteState.Phase==Leave)
        {
            const double Blend=FMath::SmoothStep(0.,1.,double(Dt));
            PC.SetControlRotation(FRotator(-11.-5.*Blend,R.Direction.Rotation().Yaw+38.*Blend,0));
            if(Dt<1.135f){Steer(FVector::ZeroVector);return;}
            PC.SetControlRotation(FRotator(-25,R.Direction.Rotation().Yaw+90,0));
        }
    }
    const bool Rail=RouteState.Pad==R.Steps;
    const auto Target=Rail?R.At(R.Steps-1)+R.Direction*425.+FVector(0,0,24):R.At(RouteState.Pad);
    const auto Source=RouteState.Pad==0?R.Foot-R.Direction*345.:R.At(RouteState.Pad-1);
    const auto Direction=(Target-Here).GetSafeNormal2D();
    const double Height=Here.Z-Half;
    const bool Ground=Move->IsMovingOnGround();
    auto Toward=[&](FVector Pnt,double Slow)
    {
        const FVector Gap=Pnt-Here;
        Steer(Gap.GetSafeNormal2D()*FMath::Clamp(Gap.Size2D()/Slow,0.,1.));
    };
    if(RouteState.Phase==RunUp||RouteState.Phase==Planted)
    {
        if(RouteState.Phase==RunUp&&Dt<(Film?1.06f:.39f))
        {
            if(Dt>=.23&&Previous<RouteState.Since+.23f)Shot(TEXT("Approach"));
            Steer(FVector::ZeroVector);return;
        }
        if(RouteState.Phase==Planted&&Dt<.16f){Steer(FVector::ZeroVector);return;}
        const auto Gap=FVector::Dist2D(Here,Source);
        if(Gap>43){Toward(Source,199);return;}
        Steer(FVector::ZeroVector);
        if(!Ground||!F.CanJump()||F.GetVelocity().Size2D()>60||RouteState.Key.IsValid())return;
        if(RouteState.Pad==1&&RouteState.Index==1&&T.Active>=0&&T.Time<R.Par()+.15f)return;
        PC.SetControlRotation(FRotator(Rail&&!Film?-13:-6,R.Direction.Rotation().Yaw,0));
        RouteState.Peak=RouteState.BaseZ=Height;
        RouteState.Key=RouteState.Jumps%2?EKeys::SpaceBar:EKeys::Gamepad_FaceButton_Bottom;
        Button(RouteState.Key,IE_Pressed);RouteState.Release=Now+.063f;++RouteState.Jumps;
        Steer(Direction);Set(Air);return;
    }
    if(RouteState.Phase==Air)
    {
        if(Film&&Rail)PC.SetControlRotation(FRotator(-6.-5.*FMath::SmoothStep(0.,.52,double(Dt)),R.Direction.Rotation().Yaw,0));
        RouteState.Peak=FMath::Max(RouteState.Peak,Height);
        const double Gap=FVector::Dist2D(Here,Target);
        if(!Ground||Dt<.20f)
        {
            // A stick snap is visible to the same code as a real thumb.
            if(Gap<52)Steer(-F.GetVelocity().GetSafeNormal2D());
            else Toward(Target,149.);
            return;
        }
        if(!Rail||Gap<=59)UE_LOG(LogTemp,Display,TEXT("Skystep jump=%d flight=%d pad=%d peak=%.1f landed=%.1f gap=%.1f base=%s"),RouteState.Jumps,RouteState.Index,RouteState.Pad,RouteState.Peak-RouteState.BaseZ,Height,Gap,*GetNameSafe(F.GetMovementBaseObject()));
        if(RouteState.Peak-RouteState.BaseZ<92.){End(TEXT("no jump arc"));return;}
        if(Rail)
        {
            if(Height<353||Height>445){End(TEXT("deck landing"));return;}
            if(Height>391.||Gap>59){Toward(Target,167);return;}
            ++RouteState.Docked;
        }
        else
        {
            if(F.GetMovementBaseObject()!=R.Block[RouteState.Pad].Get()||FMath::Abs(Height-Target.Z)>6.){End(TEXT("missed tread"));return;}
            if(T.Last!=RouteState.Index*MaxPads+RouteState.Pad)return;
            ++RouteState.Settled;++RouteState.Pad;
            if(RouteState.Pad<R.Steps)
            {
                if(T.Active!=RouteState.Index||T.Next!=RouteState.Pad){End(TEXT("progress"));return;}
                if(RouteState.Pad==1)Shot(TEXT("Jump"));
                Set(Planted);Steer(FVector::ZeroVector);return;
            }
            if(FApp::CanEverRender())for(int N=0;N<R.Steps;++N)
            {
                auto* M=R.Chevron[N].Get();
                if(!M){End(TEXT("spent tread lost its rim"));return;}
                const auto Dye=M->K2_GetVectorParameterValue(TEXT("Color"));
                if(Dye.R>.24f||Dye.G>.4f||Dye.B>.46f){End(TEXT("uncleared signal"));return;}
            }
            if(!R.Claimed(*P)||R.Badge.IsValid()||T.Held<=0||T.Active>=0||
               (R.Prize==1&&(P->Owned.Num()<RouteState.Owned||F.Trails.IsEmpty()))||
               (R.Prize==2&&BookCount()!=RouteState.Books+1)||
               (R.Prize==0&&P->Alloy<RouteState.Alloy+12)||
               (T.Notice.Contains(TEXT("SWIFT"))!=(RouteState.Index!=1)))
            {End(TEXT("prize or bonus"));return;}
            RouteState.Mask|=1<<R.Prize;
            Shot(TEXT("Reward"));
            if(R.Bridge){Set(Planted);Steer(FVector::ZeroVector);return;}
        }
        if(!Film)PC.SetControlRotation(FRotator(-25,R.Direction.Rotation().Yaw+90,0));
        Steer(FVector::ZeroVector);Set(Leave);return;
    }
    if(RouteState.Phase==Leave)
    {
        if(Dt<.33f){Steer(FVector::ZeroVector);return;}
        if(R.Bridge)
        {
            FVector Exit=FVector::ZeroVector;
            for(const auto& Bridge:F.Nav.Spans)
            {
                const auto LastTop=Bridge.Local(R.At(R.Steps-1));
                if(FMath::Abs(FMath::Abs(LastTop.Y)-780.)<1.&&FMath::Abs(LastTop.X)<Bridge.HalfDeck())
                {Exit=Bridge.At(FMath::Sign(LastTop.X)*(Bridge.Outer()+88.),0,0);break;}
            }
            Toward(Exit,172.);
        }
        else Steer(-R.Direction);
        if(Ground&&Height<12&&Dt>.5f)
        {
            Steer(FVector::ZeroVector);++RouteState.Index;
            Set(RouteState.Index==Styles?Check:Position);
        }
    }
}
#endif
