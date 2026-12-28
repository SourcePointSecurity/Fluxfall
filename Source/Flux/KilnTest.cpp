#include "Field.h"
#include "KilnMechanics.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKilnMechanics,"Flux.Kiln.Mechanics",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKilnMechanics::RunTest(const FString& Parameters)
{
    using namespace KilnFire;
    for(int32 Hz:{20,30,60,90,120,240})
    {
        const float Dt=1.f/Hz;
        FStroke S;
        S.Fire(Cadence,.405f);
        bool Tapped=false;
        for(int32 I=0;I<Hz;++I)
        {
            const bool Tap=!Tapped&&S.Window();
            if(S.Advance(Cadence,Tap,0.f,.405f-S.Since,Dt)&&S.Since>=.405f)
            {
                S.Fire(Cadence,.405f);
                TestTrue(TEXT("Releasing the buffered tap preserves one beat"),S.Boost(Cadence)==1.45f);
                break;
            }
            Tapped|=Tap;
        }
        TestTrue(TEXT("Lead window available"),Tapped&&S.Technique&&!S.Queue);
        S.Stop();
        for(int32 I=0;I<Hz;++I)S.Advance(Bellows,true,0.f,0.f,Dt);
        TestTrue(TEXT("Hip fire alone cannot lock"),S.Spin<=.62f);
        for(int32 I=0;I<Hz;++I)S.Advance(Bellows,false,1.f,0.f,Dt);
        S.Advance(Bellows,true,0.f,0.f,Dt);
        TestTrue(TEXT("ADS primes the belt, hip fire sustains it"),FMath::IsNearlyEqual(S.Fire(Bellows,.1f),.079f)&&S.Technique);
        S.Stop();
        for(float Interval:{.048f,.108f,.125f,.149f})
        {
            float Elapsed=0;
            for(int I=0;I<3;++I)
            {
                TestTrue(TEXT("Single tap commits three projectiles"),S.Advance(Trident,I==0,0.f,0.f,Dt));
                Elapsed+=S.Fire(Trident,Interval);
            }
            TestTrue(TEXT("Burst cadence equal to catalog RPM"),FMath::Abs(Elapsed-3*Interval)<1.e-5f&&!S.Remaining);
        }
    }
    for(int N:{8,10,12})
    {
        FStroke S;
        for(int I=0;I<N;I+=2)
        {
            S.Choke=0;
            float A,B,C,D;
            S.Fan(I,N,A,B);S.Fan(I+1,N,C,D);
            TestTrue(TEXT("Mirrored barrels"),A<0&&C>0&&A==-C&&B==-D);
            S.Choke=1;
            S.Fan(I,N,C,D);
            TestTrue(TEXT("Full choke gathers each pair"),FMath::Abs(C)<.19f*FMath::Abs(A)&&FMath::Abs(D)<.2f*FMath::Abs(B));
        }
    }
    TestEqual(TEXT("Pitch hits at the leading edge"),Contact({0,0,0},{1,0,0},{80,0,0},30,60),50.);
    TestTrue(TEXT("Occluder wins ties"),Contact({0,0,0},{1,0,0},{80,0,0},30,50)<0.);
    TestTrue(TEXT("No back hits"),Contact({0,0,0},{1,0,0},{-80,0,0},30,150)<0.);
    TestTrue(TEXT("Splash fades and stops"),SplashScale(0)==.65f&&SplashScale(215)==.325f&&SplashScale(430)==0.f);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace KilnLab
{
struct FVisit
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UBoxComponent> Wall;
    int32 Scene=0,Frames=0;
    float Started=0;
    bool Finished=false,Retap=false,SwapSent=false,Up=false;
    bool SawTag=false,SawTracking=false,SawFreeze=false,SawReload=false,SawAssist=false,Leak=false;
    float Frozen=0,RegenTime=0,RegenValue=0;
    int32 InitialMarks=0;
    double FirstY=0;
    TSet<FString> Captured;
};

static bool Prepare(AField& F,FVisit& Run)
{
    if(auto* Old=Run.Wall.Get())Old->GetOwner()->Destroy();
    Run.Wall.Reset();
    if(Run.Scene==11)
    {
        // The range deliberately interrupts score runs on kit edits. Check
        // hot-swapping only after leaving it, in an unsaved TEST sector.
        F.Proof.Leave(F);
        F.P=NewObject<UFluxSave>();
        F.P->CampaignSeed=F.Seed=757;
        F.P->Wave=1;F.P->Level=30;
        F.P->Owned.AddUnique(216);
        F.P->Owned.AddUnique(0);
        F.P->RollLoot(false); // Initialize a fresh trial profile via its first normal drop.
        F.P->Equip(216);
        if(F.P->Equipped!=216||!F.P->Rolls.IsValidIndex(216)||F.Story||F.Practice||F.Proof.Active)return false;
        F.P->Rolls[216].TemperHits=Run.InitialMarks=20;
        F.Ready=true;F.Sector();F.Spawn=999;F.Left=28;F.BossPending=false;
        F.Swap=0;
        if(F.Bots.IsEmpty())F.AddBot(0);
        if(F.Bots.Num()!=1||!F.Bots[0].Actor)return false;
        auto& B=F.Bots[0];
        B.Pos=B.Prev={970,0,0};B.Scale=1;B.Lift=0;B.Turn=180;B.HP=B.Max=50000;
        B.Attack=90;B.Stun=20;B.Variant=0;
        B.Actor->SetActorLocation(B.At(85));
        CastChecked<APlayerController>(F.Controller)->SetControlRotation(FVector(970,0,-46).Rotation());
        F.Magic.Mana=25;
        Run.RegenTime=F.Age;Run.RegenValue=F.Magic.Mana;
        Run.Started=F.Clock;Run.Frames=1;return true;
    }
    if(!F.Proof.Active)
    {
        if(F.P->GunCount()<224)return false;
        F.Proof.Enter(F,true);
        if(!F.Proof.Active||!F.Proof.Loan||!F.Story||F.P==F.Story)return false;
        for(int32 I=184;I<224;++I)
        {
            F.P->Equip(I);
            const auto& G=F.P->Gun();
            if(F.P->Equipped!=I||G.Model!=30+(I-184)/8||F.P->Damage()<=0||F.P->IntervalFor(I)<=0||
               (G.Model==32?(G.Pellets<4||G.Pellets%2!=0):G.Pellets!=1))return false;
        }
    }
    const int32 Id=Run.Scene==10?208:184+8*FMath::Min(Run.Scene,4);
    F.P->Equip(Id);
    F.Proof.Setup.Lane=Run.Scene==5?3:Run.Scene==7?1:0;
    F.Proof.Setup.Distance=0;
    F.Proof.Restart(F);
    F.Menu=F.Proof.Console=false;
    F.PadFeel.Config.V[FluxPad::Mode]=0;
    F.PadFeel.Config.V[FluxPad::AssistGain]=1;
    F.Tune[5]=1;
    if(Run.Scene==10){F.Ammo=2;F.Mags.Add(Id,2);}
    if(F.P->Equipped!=Id||F.Kiln.InFlight()||F.Bots.Num()!=F.Proof.Setup.Count())return false;
    // Actual Visibility collision. The divider screens only the right plate.
    if(Run.Scene==5||Run.Scene==6)
    {
        const bool Divider=Run.Scene==5;
        // Player-owned components are excluded by every live weapon query.
        auto* Stand=F.GetWorld()->SpawnActor<AActor>();
        if(!Stand)return false;
        auto* Box=NewObject<UBoxComponent>(Stand);
        Stand->SetRootComponent(Box);
        Box->SetBoxExtent(Divider?FVector(205,13,152):FVector(14,358,153));
        Box->SetWorldLocation(Divider?FVector(635,146,150):FVector(448,0,150));
        Box->SetCanEverAffectNavigation(false);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->RegisterComponent();
        Run.Wall=Box;
    }
    if(Run.Scene==8)
    {
        auto& Panel=F.Squad.Panel;
        Panel.Owner=&F;Panel.Ward=F.Bots[0].Actor;
        Panel.Center={385,0,122};Panel.Normal={-1,0,0};Panel.Right={0,1,0};
        Panel.Life=8;Panel.Max=Panel.HP=999999;
    }
    Run.Started=F.Clock;
    Run.Frames=1;
    return true;
}
}
#endif

void AField::KilnTest(float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace KilnLab;
    static FVisit Run;
    if(Run.Pawn.Get()!=this||Previous<=0){Run=FVisit{};Run.Pawn=this;}
    if(Run.Finished)return;
    auto StopTest=[&](const TCHAR* Why)
    {
        Run.Finished=true;
        if(Run.Wall.IsValid())Run.Wall->GetOwner()->Destroy();
        if(Why||TrialFail)
        {
            TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Kiln complete FAIL scene=%d why=%s time=%.3f shots=%d hits=%d dmg=%.2f tags=%d walls=%d bursts=%d splash=%d panel=%d"),
                Run.Scene,Why?Why:TEXT("external error"),Clock-Run.Started,Proof.Current.Shots,Proof.Current.Hits,Proof.Current.Damage,
                Kiln.Tags,Kiln.Planted,Kiln.Fuses,Kiln.Splash,Kiln.Deflected);
        }
        else UE_LOG(LogTemp,Display,TEXT("Kiln complete PASS scenes=%d frames=%d"),Run.Scene,Run.Captured.Num());
        FPlatformMisc::RequestExit(false);
    };
    if(!Test||!TrialMode||!P||!Controller||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        StopTest(TEXT("offscreen disposable trial required"));return;
    }
    if(Clock>40.f){StopTest(TEXT("watchdog"));return;}
    if(Clock<.15f)return;
    if(Run.Scene==12)
    {
        StopTest(Run.Captured.Num()==10?nullptr:TEXT("incomplete gallery"));
        return;
    }
    if(!Run.Frames&&!Prepare(*this,Run)){StopTest(TEXT("loan inventory or lane setup"));return;}
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Photo=[&](const TCHAR* Name)
    {
        if(Run.Captured.Contains(FString(Name)))return;
        if(Gallery)
        {
            if(FScreenshotRequest::IsScreenshotRequested())return;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        }
        Run.Captured.Add(FString(Name));
        UE_LOG(LogTemp,Display,TEXT("Kiln shot %s"),Name);
    };
    auto* PC=CastChecked<APlayerController>(Controller);
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto SetTrigger=[&](FKey Key,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Cycle=[&](bool On)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Top,
            On?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    const float T=Clock-Run.Started;
    auto Button=[&](float At,FKey Key)
    {
        auto Cross=[&](float When){return Previous<Run.Started+When&&Clock>=Run.Started+When;};
        if(Cross(At)||Cross(At+.074f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Cross(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Between=[&](float A,float B){return T>=A&&T<B;};
    bool AimDown=false,Pull=false,Next=false,Passed=false;
    const auto& Score=Proof.Current;
    switch(Run.Scene)
    {
    case 0:
        Pull=Between(.25f,.338f)||(Run.Retap&&Kiln.Fired[0]<3);
        if(Kiln.Fired[0]==1&&Kiln.Beat>0&&Kiln.Released)
        {
            Run.Retap=true;Photo(TEXT("KilnBeat"));
        }
        if(Kiln.Fired[0]==2&&Kiln.Tricks[0]==1)Photo(TEXT("KilnMeter"));
        Next=T>=1.62f;
        Passed=Run.Retap&&Kiln.Tricks[0]==1&&Score.Hits==3&&Score.Shots==3&&!Kiln.Technique;
        break;
    case 1:
        AimDown=Between(.08f,.93f);Pull=Between(.78f,1.56f);
        if(T>.35f&&T<.72f&&PadFeel.Assisted)Run.SawAssist=true;
        if(Kiln.Spin>.98f&&!Score.Shots)Photo(TEXT("KilnLock"));
        if(T>=1.29f&&T<1.53f&&Kiln.Spin>.98f)Photo(TEXT("KilnBelt"));
        Next=T>=2.41f;
        Passed=Run.SawAssist&&Score.Shots>=6&&Kiln.Tricks[1]>=5&&Kiln.Spin<.02f;
        break;
    case 2:
        AimDown=Between(.57f,1.4f);Pull=Between(.3f,.38f)||Between(1.03f,1.11f);
        if(Score.Shots==1&&T<.48f)Photo(TEXT("KilnFans"));
        if(Score.Shots==2&&Kiln.Choke>=.96f)Photo(TEXT("KilnChoke"));
        Next=T>1.56f;
        Passed=Score.Shots==2&&Score.Hits==2&&Score.Damage>P->Damage()*2&&Kiln.Tricks[2]==1&&Kiln.Hits[2]==2;
        break;
    case 3:
        AimDown=true;Pull=Between(.37f,1.f)||Between(1.21f,1.30f);
        if(Kiln.Fired[3]==3&&Kiln.Links==3)Photo(TEXT("KilnTriple"));
        // Force a miss on the last round, after the first clean burst.
        if(Kiln.Fired[3]>=4)PC->SetControlRotation(FRotator(-15,64,0));
        Next=T>=1.78f;
        Passed=Score.Shots==6&&Score.Hits>=3&&Score.Hits<6&&Kiln.Tricks[3]==1&&!Kiln.Remaining;
        break;
    case 4:
        Pull=Between(.34f,.43f);
        if(Kiln.Tags==1&&!Kiln.Fuses&&Score.Damage==0)
        {
            Run.SawTag=true;Photo(TEXT("KilnPitch"));
        }
        if(Kiln.Fuses==1)Photo(TEXT("KilnFuse"));
        Next=T>1.41f;
        Passed=Run.SawTag&&Score.Shots==1&&Score.Hits==1&&Score.Damage>0&&Kiln.Tricks[4]==1&&Kiln.Fuses==1&&!Kiln.InFlight();
        break;
    case 5:
        Pull=Between(.33f,.42f);
        Next=T>1.36f;
        Passed=Kiln.Tags==1&&Kiln.Fuses==1&&Kiln.Splash==1&&Score.Hits==1&&Score.Shots==1;
        break;
    case 6:
        AimDown=Between(.09f,.77f);Pull=Between(.33f,.42f);
        if(T>.25f&&T<.70f&&PadFeel.Assisted)Run.Leak=true;
        Next=T>1.36f;
        Passed=!Run.Leak&&Kiln.Planted==1&&!Kiln.Tags&&Kiln.Fuses==1&&!Kiln.Splash&&Score.Hits==0&&Score.Damage==0;
        break;
    case 7:
        if(!Score.Shots)PC->SetControlRotation(FVector(600,32,-45).Rotation());
        Pull=Between(.31f,.40f);
        if(Kiln.Tags&&Kiln.InFlight())
        {
            const auto& C=Kiln.Charges[0];
            if(!Run.SawTracking&&Run.FirstY==0.)Run.FirstY=C.At.Y;
            if(FMath::Abs(C.At.Y-Run.FirstY)>85.)
            {
                Run.SawTracking=true;Photo(TEXT("KilnCarry"));
            }
        }
        Next=T>1.53f;
        Passed=Run.SawTracking&&Kiln.Tags==1&&Kiln.Tricks[4]==1&&Score.Hits==1&&Score.Damage>0&&!Kiln.InFlight();
        break;
    case 8:
        AimDown=Between(.09f,.76f);Pull=Between(.25f,.33f);
        if(T>.23f&&T<.69f&&PadFeel.Assisted)Run.Leak=true;
        Next=T>.9f;
        Passed=!Run.Leak&&Kiln.Deflected==1&&!Kiln.Tags&&!Kiln.InFlight()&&Score.Shots==1&&Score.Hits==0&&Squad.Panel.HP<Squad.Panel.Max;
        break;
    case 9:
        Pull=Between(.23f,.31f)||Between(.73f,1.46f);
        Button(.54f,EKeys::Gamepad_Special_Right);
        // Full RT here opens the Workshop inside Armory. Back out of each layer.
        Button(1.f,EKeys::Gamepad_Special_Right);
        Button(1.19f,EKeys::Gamepad_Special_Right);
        if(Menu&&Kiln.InFlight())
        {
            const float LeftOnFuse=Kiln.Charges[0].Remaining;
            if(!Run.Frozen)Run.Frozen=LeftOnFuse;
            if(LeftOnFuse!=Run.Frozen)Run.Leak=true;
            if(T>.85f&&Workshop.Active)Run.SawFreeze=true;
        }
        Next=T>1.95f;
        Passed=Run.SawFreeze&&!Run.Leak&&!Workshop.Active&&!Menu&&!BlockTrigger&&Kiln.Fuses==1&&Score.Shots==1&&Score.Hits==1&&
            P->Rolls[216].TemperHits==0;
        break;
    case 10:
        Pull=Between(.29f,.37f)||Between(4.12f,4.21f);
        if(Reload>0&&!Ammo&&Score.Shots==2&&!Kiln.Remaining)Run.SawReload=true;
        Next=T>4.74f;
        Passed=Run.SawReload&&Score.Shots==5&&Ammo==P->Magazine()-3&&!Kiln.Remaining;
        break;
    case 11:
        Pull=Between(.24f,.32f);
        if(!Run.SwapSent&&Kiln.Tags&&Kiln.InFlight())
        {
            Run.SwapSent=true;Cycle(true);
        }
        else if(Run.SwapSent&&!Run.Up){Run.Up=true;Cycle(false);}
        Next=T>1.59f;
        Passed=Run.Up&&P->Equipped!=216&&!Kiln.InFlight()&&Kiln.Tags==1&&Kiln.Tricks[4]==1&&
            P->Rolls[216].TemperHits==Run.InitialMarks+1&&
            FMath::Abs(Magic.Mana-Run.RegenValue-10.f*(Age-Run.RegenTime))<.72f;
        break;
    }
    SetTrigger(EKeys::Gamepad_LeftTriggerAxis,AimDown);
    SetTrigger(EKeys::Gamepad_RightTriggerAxis,Pull);
    ++Run.Frames;
    if(!Next)return;
    const bool Isolated=Run.Scene==11?(!Proof.Active&&!Story&&!Practice):(Proof.Active&&Story&&P!=Story);
    if(!Passed||!Isolated||!Weapon||Weapon->GetNumSections()<1||
       (Run.Scene!=11&&(!KilnView.IsAssembled()||KilnView.ActiveModel()!=P->Gun().Model)))
    {
        StopTest(TEXT("controller, scoring, mesh, anchor or occlusion"));return;
    }
    if(Gallery&&FScreenshotRequest::IsScreenshotRequested())return;
    UE_LOG(LogTemp,Display,TEXT("Kiln OK scene=%d weapon=%d fired=%d hits=%d damage=%.2f tags=%d detonations=%d splash=%d"),
        Run.Scene,P->Equipped,Score.Shots,Score.Hits,Score.Damage,Kiln.Tags,Kiln.Fuses,Kiln.Splash);
    ++Run.Scene;Run.Frames=0;
#endif
}
