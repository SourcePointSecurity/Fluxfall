#include "SupportLine.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Tactics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSupportPolicyTest,"Flux.Battalion.SupportLine",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSupportPolicyTest::RunTest(const FString&)
{
    using namespace FlankRules;
    bool Safe=true;
    for(int K=0;K<8;++K)for(int Wave=1;Wave<=120;++Wave)
        Safe&=Allowed(Wave,K&1,K&2,K&4)==(Wave>=6&&!K);
    for(int A:{7,9,10,15,16,18,19})
    {
        Safe&=Family(A)&&Warning(A)>=FluxTactics::Warning(A);
        FGate Gate;Gate.Book(1,A,false);
        for(int B:{7,9,10,15,16,18,19})
        {
            Safe&=!Gate.Accept(1.25f,B,false,false,false);
            if(Heavy(A)&&Heavy(B))
                Safe&=!Gate.Accept(1.01f+Warning(A),B,false,false,false);
            Safe&=Gate.Accept(5,B,false,false,false);
        }
    }
    TestTrue(TEXT("first five, gauntlet, boss, opt-out, reservations and warnings"),Safe);
    TestTrue(TEXT("yield post rejects blind corner"),!Post(40,172,700,708,.14,272,0));
    TestTrue(TEXT("no stacked artillery at rest"),Rings(false,false)==1&&Rings(true,true)==2);
    return !HasAnyErrors();
}
#endif

void FluxFlankTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FState
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Block;
        FVector Origin=FVector::ZeroVector,Start=FVector::ZeroVector;
        int Stage=0,Checks=0,Views=0;
        float Since=0;
        bool Done=false,Overlap=false;
    };
    static FState S;
    if(Previous<=0||S.Owner.Get()!=&F){S={};S.Owner=&F;}
    if(S.Done||F.Clock<.20f)return;
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicFlank"));
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto& Line=F.SupportLine;
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++S.Checks;
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Flank FAIL %s stage=%d t=%.3f links=%d steps=%d aborts=%d denied=%d attacks=%d zones=%d"),
            What,S.Stage,F.Clock-S.Since,Line.Links,Line.Steps,Line.Aborted,Line.Denied,Line.Released,F.Zones.Num());
    };
    auto Finish=[&]()
    {
        if(S.Block.IsValid())S.Block->DestroyComponent();
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Flank complete %s mode=%s checks=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Old?TEXT("classic"):TEXT("cooperative"),S.Checks,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(F.Clock>28||F.Practice||F.Dead||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("disposable offscreen timeout"));Finish();return;}
    auto Snap=[&](int I,const TCHAR* Name)
    {
        if(I!=S.Views)return;
        ++S.Views;
        if(Gallery)
        {
            const FString File=(Old?FString(TEXT("Classic")):FString())+Name;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(File+TEXT(".png")),false,false);
        }
    };
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));};
    auto Button=[&](bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftShoulder,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Begin=[&](int Stage)
    {
        if(S.Block.IsValid())S.Block->DestroyComponent();
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Magic.Reset(F);F.ResetFX();F.Squad.Reset();
        F.Spawn=999;F.Left=14;F.Anomaly=0;F.BossPending=F.HasBoss=false;
        F.Evade=F.Bind=F.Swap=F.Fire=F.Kick=0;
        F.HP=F.P->MaxHP();F.SinceHit=4;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Origin+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        F.Nav.Update(F.GetActorLocation());
        F.Orders.Reset(F);Line.Reset(F);
        S.Stage=Stage;S.Since=F.Clock;
    };
    auto Add=[&](int Type,double X,double Y,float Delay)
    {
        F.AddBot(Type);auto& B=F.Bots.Last();
        B.Attack=Delay;B.Variant=0;B.Max=B.HP=3000;
        B.Pos=B.Prev=S.Origin+FVector(X,Y,0);
        F.Anim(B,.016f,0);
    };
    if(!S.Stage)
    {
        F.Seed=F.P->CampaignSeed=757;F.Ready=true;
        F.P->Wave=6;F.P->CacheWave=0;F.Sector();F.P->EquipSpell(0,0);
        Check(!F.HasBoss&&Line.Enabled==!Old,TEXT("eligible lane"));
        for(auto& Item:F.Supplies)Item.Actor->Destroy();
        F.Supplies.Reset();
        auto Clear=[&](FVector O)
        {
            for(int X:{0,180,580,710,940,1210})for(int Y:{-535,0,535})
            {
                const FVector P=O+FVector(X,Y,0);
                if(!F.Nav.Walkable(P)||FMath::Abs(F.Nav.OnFloor(P).Z)>1.)return false;
            }
            for(const auto& G:F.Doorways.Gates)
                if(FVector::DistSquared2D(G.Center,O+FVector(813,0,0))<735.*735.)return false;
            if(F.GetWorld()->OverlapBlockingTestByChannel(O+FVector(610,0,166),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(905,698,155)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            S.Origin=O;return true;
        };
        bool Found=Clear(FVector::ZeroVector);
        for(int I=0;!Found&&I<900;++I)Found=Clear(FVector(512*((I%30)-15),512*((I/30)-15),0));
        if(!Found||F.TrialFail){Check(Found,TEXT("unobstructed corridor"));Finish();return;}
        Begin(1);Add(15,960,-115,0);Add(9,705,115,.60f);S.Start=F.Bots[1].Pos;
    }
    F.SavePending=false;F.ToastTime=0;
    const float T=F.Clock-S.Since;
    float Zoom=0,Side=0;
    FVector Target=S.Origin+FVector(900,0,107);
    if(S.Stage==1)
    {
        Target=F.Bots[0].At(104);
        if(T>.16f)Snap(0,TEXT("FlankShift"));
        if(T>.09f&&T<.49f)Zoom=1;
        if(T>=.32f&&Previous-S.Since<.32f)
        {
            Check(Old?!Line.Enabled:Line.Links==1&&Line.Pending&&Line.Steps>2&&FVector::Dist2D(S.Start,F.Bots[1].Pos)>24.,
                  TEXT("bounded lateral answer"));
            Button(true);
        }
        if(T>=.41f&&Previous-S.Since<.41f)Button(false);
        if(T>.47f)Snap(1,TEXT("FlankDisrupt"));
        if(T>.70f)
        {
            Check(F.Magic.Casts[0]>0&&F.Magic.Hits[0]>0&&(!Line.Enabled||(!Line.Pending&&Line.Aborted==1)),
                  TEXT("LT LB staggers and severs the handoff"));
            Begin(2);Add(10,870,-177,0);Add(15,792,197,20);F.Bots[1].HP=900;
        }
    }
    else if(S.Stage==2)
    {
        if(T>.24f)Snap(2,TEXT("FlankRepair"));
        if(T>=.32f&&Previous-S.Since<.32f)
        {
            Check(Old||F.Bots[0].Signals.Repair,TEXT("one declared patient"));
            F.Damage(1,100000);
        }
        if(T>.85f)
        {
            Check(Old?F.Bolts.Num()>0:Line.Denied==1&&F.Bolts.IsEmpty(),TEXT("lost patient never turns into a surprise shot"));
            Begin(3);Add(18,1190,0,0);
        }
    }
    else if(S.Stage==3)
    {
        Target=S.Origin+FVector(970,0,48);
        if(T>.38f)Snap(3,TEXT("FlankMortar"));
        if(T>1.0f&&T<1.55f)Side=1;
        if(T>=1.0f&&Previous-S.Since<1.0f)
            Check(F.Zones.Num()==(Old?3:1),TEXT("stationary player has a single print"));
        if(T>2.16f)
        {
            Check(FVector::Dist2D(F.GetActorLocation(),S.Origin)>251.,TEXT("left stick sidestep clears print"));
            Begin(4);Add(18,1200,0,0);
        }
    }
    else if(S.Stage==4)
    {
        if(T>.30f&&!S.Block.IsValid())
        {
            auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
            Box->SetBoxExtent(FVector(14,785,350));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetWorldLocation(S.Origin+FVector(540,0,130));
            Box->RegisterComponent();S.Block=Box;
        }
        if(T>1.06f)
        {
            Check(Old?F.Zones.Num()==3:Line.Denied==1&&F.Zones.IsEmpty(),TEXT("new physical cover beats the release"));
            Begin(5);Add(16,585,-148,0);Add(19,955,149,0);
        }
    }
    else if(S.Stage==5)
    {
        S.Overlap|=F.Bots[0].Wind>0&&F.Bots[1].Wind>0;
        if(T>.28f)Snap(4,TEXT("FlankCharge"));
        if(T>.31f&&T<.98f)Side=1;
        if(T>1.12f)
        {
            Check(S.Overlap==Old,TEXT("no snare during armed scorpion rush"));
            Begin(6);Add(19,905,0,0);
        }
    }
    else if(S.Stage==6)
    {
        if(T>.31f)Snap(5,TEXT("FlankSeal"));
        if(T>.17f&&T<.83f)Side=-1;
        if(T>1.11f)
        {
            Check(Old||(Line.Denied==1&&F.Bind<=0&&F.Bolts.IsEmpty()),TEXT("sideways escape denies snare and fallback bolt"));
            Begin(7);Add(7,184,-35,0);Add(18,1030,125,.28f);
        }
    }
    else if(S.Stage==7)
    {
        if(T>.28f)Snap(6,TEXT("FlankStamp"));
        if(T>.33f&&T<.95f)Side=-1;
        if(T>.93f)
        {
            Check(Old||(!F.Zones.IsEmpty()&&F.Bots[1].Wind<=0),TEXT("artillery waits for sentinel slam"));
            Begin(8);Add(10,860,-215,0);Add(15,831,197,20);F.Bots[1].HP=1200;
        }
    }
    else if(S.Stage==8)
    {
        if(T>.32f)Snap(7,TEXT("FlankAid"));
        if(T>.87f)
        {
            Check(F.Bots[1].HP>1200&&(Old||Line.Heals==1),TEXT("uninterrupted repair preserved"));
            Check(S.Views==8,TEXT("eight comparison shots"));
            Finish();return;
        }
    }
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom);
    Axis(EKeys::Gamepad_LeftX,Side);
    if(F.TrialFail)Finish();
#endif
}
