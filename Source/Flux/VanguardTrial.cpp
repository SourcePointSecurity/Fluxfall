#include "Vanguard.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVanguardRulesTest,"Flux.Vanguard.Appointments",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FVanguardRulesTest::RunTest(const FString&)
{
    using namespace Vanguard;
    bool ValidRoster=true;
    // Both pinned routes and the new, unvisited district selector.
    for(int Era : {0,1,2})
    for(int S=0;S<128;++S)
    {
        int Seen=0;
        for(int W=1;W<=213;++W)
        {
            const int Job=Appointment(S,W,false,false,false,false,false,Era>=1,Era==2);
            if(Job)
            {
                ValidRoster&=W>=6&&Valid(Job)&&Slot(W)>=6&&(Slot(W)-2)%(W<9?9:6)!=0;
                ValidRoster&=W%8==1||W%8==2||W%8==6||W%8==7;
                Seen|=1<<(Job-1);
            }
            if(W>=21&&(W-5)%16==0){ValidRoster&=Seen==15;Seen=0;}
        }
    }
    TestTrue(TEXT("all trades in each safe cycle on all district sets"),ValidRoster);
    TestEqual(TEXT("pinned district 47 sends Loom"),Appointment(757,7),int(Loom));
    TestEqual(TEXT("Rainfront district 281 sends Zenith"),
        Appointment(757,7,false,false,false,false,false,true),int(Zenith));
    TestEqual(TEXT("Breakshore district 429 sends Haven"),
        Appointment(757,7,false,false,false,false,false,true,true),int(Haven));
    double T=0;
    TestTrue(TEXT("moving opposite direction"),Touch(145,42,98,-161,12,98,32,55,158,T));
    TestFalse(TEXT("feet clear before wave"),Touch(185,42,98,-12,12,211,32,55,158,T));
    TestFalse(TEXT("other deck"),Touch(45,42,375,-161,12,375,32,55,158,T));
    return ValidRoster;
}
#endif

void FluxVanguardTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        FVector Base=FVector::ZeroVector;
        int Stage=0,Checks=0,Views=0,Job=0,Ammo=0;
        float Start=0;
        bool Done=false,Jumped=false,Airborne=false;
    };
    static FRun R;
    if(R.Owner.Get()!=&F||Previous<=0){R={};R.Owner=&F;}
    if(R.Done||F.Clock<.30f)return;
    const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicPatrol"));
    const float T=F.Clock-R.Start;
    auto Check=[&](bool Ok,const TCHAR* Item)
    {
        ++R.Checks;
        if(Ok)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Vanguard FAILED %s phase=%d t=%.3f enemies=%d"),Item,R.Stage,T,F.Bots.Num());
    };
    auto Go=[&](int N){R.Start=F.Clock;R.Stage=N;};
    auto Snap=[&](int I,const TCHAR* Name)
    {
        if(R.Views!=I)return;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++R.Views;
    };
    auto Finish=[&]()
    {
        if(R.Wall.IsValid())R.Wall->DestroyComponent();
        R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Vanguard complete %s mode=%s trade=%d checks=%d views=%d"),
           F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Legacy?TEXT("classic"):TEXT("active"),R.Job,R.Checks,R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(F.Clock>56||F.Dead||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        Check(false,TEXT("timeout/profile"));
    if(F.TrialFail){Finish();return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));};
    auto Jump=[&](bool Held)
    {
        const FKey K=EKeys::Gamepad_FaceButton_Bottom;
        if(PC->IsInputKeyDown(K)!=Held)
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Held?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Reset=[&]()
    {
        F.Squad.Reset();
        for(auto& E:F.Bots)if(IsValid(E.Actor))E.Actor->Destroy();
        F.Bots.Reset();
        F.Left=10;F.Spawn=999;F.BossPending=false;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(R.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        F.Evade=0;F.SinceHit=3;F.HP=F.P->MaxHP();
    };
    auto Stage=[&](int K)
    {
        Reset();
        F.AddBot(100+K);
        if(!F.Bots.Num()){Check(false,TEXT("missing actor"));return;}
        auto& Unit=F.Bots[0];
        Check(Unit.Patrol.Kind==K&&Unit.PatrolRig.IsValid(),TEXT("mounted rig"));
        Unit.Pos=Unit.Prev=R.Base+FVector(K==1?846:1070,0,0);
        Unit.HP=Unit.Max=10000;Unit.Turn=180;Unit.Attack=.25f;
        F.Anim(Unit,0,0);
        if(K==3)
        {
            F.AddBot(0);
            auto& Patient=F.Bots.Last();
            Patient.Pos=Patient.Prev=R.Base+FVector(820,-395,0);
            Patient.HP=21;Patient.Max=100;Patient.Stun=70;
            F.Anim(Patient,0,0);
        }
    };
    if(R.Stage==0)
    {
        F.Ready=true;F.Seed=F.P->CampaignSeed=757;
        F.P->Wave=Vanguard::Visit(F.Seed,0);
        // This seed deliberately draws different patrols from the three
        // district sets. Expect literal jobs rather than calling the same
        // selector as the production code to compute the answer.
        Check(F.P->Wave==7,TEXT("patrol visit sector"));
        for(int Era : {2,1,0})
        {
            F.P->CacheWave=Era==2?0:F.P->Wave;
            F.P->BreakshoreWave=0;
            F.P->RainfrontWave=Era==1?F.P->Wave:0;
            F.Sector();
            const int Expected=Era==2?Vanguard::Haven:Era==1?Vanguard::Zenith:Vanguard::Loom;
            if(Era==2)R.Job=Expected;
            Check(!F.HasBoss&&F.BossPending&&!F.Bots.IsEmpty(),TEXT("unmodified warden schedule"));
            Check(F.P->CausewayWave==F.P->Wave&&(F.P->RainfrontWave==F.P->Wave)==(Era>=1)&&
                (F.P->BreakshoreWave==F.P->Wave)==(Era==2),
                TEXT("current or preserved district stamp"));
            F.Left=Vanguard::Slot(F.P->Wave);
            F.AddBot();
            const int Seen=F.Bots.Last().Patrol.Kind;
            Check(Seen==(Legacy?0:Expected),Era==2?TEXT("Breakshore appointment"):Era==1?TEXT("Rainfront appointment"):TEXT("pinned appointment"));
            F.Left=Vanguard::Slot(F.P->Wave);
            F.AddBot();Check(!F.Bots.Last().Patrol.Kind,TEXT("no repeat"));
            UE_LOG(LogTemp,Display,TEXT("Vanguard sector=%d wide=%d trade=%d duplicate=%d"),
                F.P->Wave,Era,Seen,int(F.Bots.Last().Patrol.Kind));
        }
        if(Legacy||F.TrialFail){Finish();return;}
        // Repeat the combat scenes on a neutral sector, without seasonal zones.
        F.P->Wave=1;F.P->CacheWave=0;F.Sector();
        auto Lane=[&](FVector P)
        {
            for(int X:{0,300,600,900,1200})for(int Y:{-480,0,480})
                if(!F.Nav.Walkable(P+FVector(X,Y,0))||FMath::Abs(F.Nav.OnFloor(P+FVector(X,Y,0)).Z)>1.)return false;
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(555,0,188),FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeBox(FVector(904,605,180)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            R.Base=P;return true;
        };
        bool Good=Lane(FVector::ZeroVector);
        for(int J=0;!Good&&J<900;++J)Good=Lane(FVector(512*((J%30)-15),512*((J/30)-15),0));
        if(!Good){Check(false,TEXT("empty runway"));Finish();return;}
        F.P->Owned.AddUnique(1);F.P->Equipped=1;F.Equip();F.FillMag();R.Ammo=F.Ammo;
        F.Swap=F.Fire=F.Kick=0;F.BlockTrigger=false;
        Stage(1);Go(1);return;
    }
    F.SavePending=false;F.ToastTime=0;
    if(F.Bots.IsEmpty()){Check(false,TEXT("lost elite"));Finish();return;}
    auto& B=F.Bots[0];auto& U=B.Patrol;
    const auto Eye=Wildhunt::Sample(B,3);
    const auto Aim=R.Stage==1?Eye.Center:R.Base+FVector(846,0,57);
    PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
    if(T>6){Check(false,TEXT("stage timed out"));Finish();return;}
    switch(R.Stage)
    {
    case 1:
    {
        const bool Fire=U.Telling&&B.Wind<B.WindMax-.2f;
        Axis(EKeys::Gamepad_LeftTriggerAxis,1);
        Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
        if(U.Breaks)
        {
            Check(U.Breaks==1&&F.Ammo<R.Ammo&&B.Stun>0&&U.Casts==0&&Eye.Critical,TEXT("trigger lens interruption"));
            Snap(0,TEXT("PatrolLens"));
            Go(2);
        }
        break;
    }
    case 2:
        Axis(EKeys::Gamepad_LeftTriggerAxis,0);Axis(EKeys::Gamepad_RightTriggerAxis,0);
        if(T>.52f){Stage(1);Go(3);}
        break;
    case 3:
        if(U.Telling&&B.Wind<.72f)Snap(1,TEXT("PatrolLoom"));
        if(U.Life>0){Check(!U.Bolts,TEXT("loom lane"));Go(4);}
        break;
    case 4:
        if(T>.14f)Snap(2,TEXT("PatrolThread"));
        Axis(EKeys::Gamepad_LeftY,T>.29f&&T<.97f?1.f:0.f);
        if(T>1.08f)
        {
            Check(U.Hits==1&&U.Life<=0&&F.HP<F.P->MaxHP(),TEXT("moving through the fence consumes it once"));
            Stage(2);Go(5);
        }
        break;
    case 5:
        if(U.Telling&&B.Wind<.77f)Snap(3,TEXT("PatrolKilnback"));
        if(U.Life>0)
        {
            const double Remaining=FVector::Dist2D(B.Pos,F.GetActorLocation())-56.-
                Vanguard::Speed*(U.MaxLife-U.Life);
            if(Remaining<610)Snap(4,TEXT("PatrolCrest"));
            const bool Tap=!R.Jumped&&Remaining<365;
            Jump(Tap);
            R.Jumped|=Tap;
            R.Airborne|=F.GetActorLocation().Z>R.Base.Z+171.;
        }
        else if(U.Casts)
        {
            Jump(false);
            Check(U.Hits==0&&R.Jumped&&R.Airborne,TEXT("controller vault clears crest"));
            Stage(3);Go(6);
        }
        break;
    case 6:
        if(U.Telling&&B.Wind<1.f)Snap(5,TEXT("PatrolHaven"));
        if(U.Heals)
        {
            Check(F.Bots.Num()==2&&FMath::IsNearlyEqual(F.Bots[1].HP,47.f,.01f),TEXT("one capped rescue"));
            Snap(6,TEXT("PatrolRescue"));Go(7);
        }
        break;
    case 7:
        if(T>.38f){Stage(3);Go(8);}
        break;
    case 8:
        if(U.Mending&&B.Wind<.84f)
        {
            F.Damage(1,10000);
            Go(9);
        }
        break;
    case 9:
        if(T>.24f)
        {
            Check(!U.Telling&&!U.Heals&&U.Fizzles>0&&!U.Casts&&F.Bots.Num()==1,TEXT("invalid patient lost during tell"));
            Stage(4);Go(10);
        }
        break;
    case 10:
        if(U.Telling&&B.Wind<.81f)
        {
            Snap(7,TEXT("PatrolZenith"));
            auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
            Wall->SetBoxExtent(FVector(14,980,440));
            Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
            Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Wall->SetWorldLocation(R.Base+FVector(633,0,147));
            Wall->RegisterComponent();R.Wall=Wall;
            Go(11);
        }
        break;
    case 11:
        if(T>1.14f)
        {
            Check(U.Fizzles&&!U.Casts&&!U.Hits,TEXT("cover cancels the dive"));
            if(R.Wall.IsValid())R.Wall->DestroyComponent();
            Stage(4);Go(12);
        }
        break;
    case 12:
        if(U.Run>0)
        {
            Axis(EKeys::Gamepad_LeftX,1.f);
            if(U.Run<.37f)Snap(8,TEXT("PatrolDive"));
        }
        else if(U.Casts)
        {
            Axis(EKeys::Gamepad_LeftX,0);
            Check(!U.Hits&&FVector::Dist2D(B.Pos,U.To)<8.&&F.Nav.Walkable(B.Pos)&&
                FVector::Dist2D(F.GetActorLocation(),R.Base)>120.,TEXT("physical sidestep and landing"));
            Go(13);
        }
        break;
    case 13:
        Axis(EKeys::Gamepad_LeftX,0);
        if(T>.35f)
        {
            Check(R.Views==9,TEXT("nine compositions"));
            Finish();
        }
        break;
    }
    if(F.TrialFail&&!R.Done)Finish();
#endif
}
