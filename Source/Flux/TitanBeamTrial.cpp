#include "TitanBeam.h"
#include "Field.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTitanBeamTest,"Flux.Wardens.TitanBeam",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FTitanBeamTest::RunTest(const FString&)
{
    using namespace TitanBeam;
    bool Safe=true;
    for(int Step=0;Step<64;++Step)
    {
        for(int Slot=-1;Slot<=Samples;++Slot)
        {
            Safe&=Live(Step,Slot,0,true)==(!(Step%2)&&Slot==4+((Step/2)%2));
            Safe&=!Live(Step,Slot,.5f,true)&&!Live(Step,Slot,0,false);
        }
        Safe&=Tell(Move(Step),true)>=Tell(Move(Step),false);
    }
    TestTrue(TEXT("distinct alternating targets, district warning and dead guards"),Safe);
    for(int Hz:{20,30,60,75,90,120,240})
    {
        FHeat Steady,Brush,Wall;
        int Total=0;
        for(int J=0;J<Hz;++J)
        {
            const float T=J/float(Hz),X=SweepOffset(T,0);
            Total+=Steady.Step(1.f/Hz,true,X*X);
            Safe&=!Brush.Step(1.f/Hz,FMath::Fmod(T,.2f)<.09f,0);
            Safe&=!Wall.Step(1.f/Hz,false,0);
        }
        Safe&=Total==1;
    }
    TestTrue(TEXT("a full pass tags once, edges and cover never do"),Safe);
    return Safe;
}
#endif

void FluxTitanBeamTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace TitanBeam;
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<AActor> Wreck;
        FVector Base=FVector::ZeroVector;
        int Stage=0,Count=0,Views=0,Clip=0;
        float Begin=0,Shot=-99,HP=0;
        bool Done=false,Positioned=false;
    };
    static FStudy S;
    if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
    if(S.Done||F.Clock<.2f)return;
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan"));
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Go=[&](int Next){S.Stage=Next;S.Begin=F.Clock;};
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++S.Count;
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("TitanBeam FAILED %s phase=%d time=%.3f hp=%.2f shots=%d"),
            What,S.Stage,F.Clock,F.HP,S.Views);
    };
    auto Finish=[&]()
    {
        if(S.Wall.IsValid())S.Wall->DestroyComponent();
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("TitanBeam complete %s mode=%s checks=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Old?TEXT("classic"):TEXT("beacon"),S.Count,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto Capture=[&](int Index,const TCHAR* Name)
    {
        if(Index!=S.Views)return;
        if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++S.Views;
    };
    if(F.Clock>41||F.Proof.Active||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("offscreen timeout or unexpected profile"));Finish();return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));};
    auto Cover=[&]()
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Box->SetBoxExtent(FVector(12,1110,580));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocation(S.Base+FVector(572,0,112));
        Box->RegisterComponent();S.Wall=Box;
    };
    auto Kit=[&](int Id)
    {
        F.P->Owned.AddUnique(Id);F.P->GunXP[Id]=0;F.P->Rolls[Id]=FFluxRoll{};
        F.P->Equipped=Id;F.Equip();F.FillMag();F.Swap=F.Fire=F.Kick=0;F.BlockTrigger=false;
    };
    if(S.Stage==0)
    {
        int Seed=757;
        for(;Seed<5000&&FluxRun::Encounter(Seed,8)!=Type;++Seed){}
        Check(Seed<5000,TEXT("natural witness"));
        F.Ready=true;F.P->Wave=8;F.Seed=F.P->CampaignSeed=Seed;
        F.P->CacheWave=0;F.Sector();F.P->CacheMask=5;F.Sector();
        Check(F.HasBoss&&F.BossType==Type&&F.Bots.Num()==1&&F.P->CacheMask==5,TEXT("same campaign witness and redeploy"));
        if(F.TrialFail){Finish();return;}
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Item:F.Supplies)Item.Actor->Destroy();
        F.Supplies.Reset();
        auto OpenLane=[&](const FVector& P)
        {
            for(int X:{0,600,1200})for(int Y:{-520,0,520})
                if(!F.Nav.Walkable(P+FVector(X,Y,0))||FMath::Abs(F.Nav.OnFloor(P+FVector(X,Y,0)).Z)>1.)return false;
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(687,0,303),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(1097,761,292)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            S.Base=P;return true;
        };
        bool Ok=OpenLane(FVector::ZeroVector);
        for(int I=0;!Ok&&I<900;++I)Ok=OpenLane(FVector(512*((I%30)-15),512*((I/30)-15),0));
        if(!Ok){Check(false,TEXT("open runway"));Finish();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        auto& Boss=F.Bots[0];
        Boss.Prev=Boss.Pos=S.Base+FVector(1130,0,0);
        F.Anim(Boss,1.f/60,0);
        Check(Boss.Beacon.IsValid()!=Old&&Wildhunt::SampleCount(Boss)==(Old?4:Samples),TEXT("selected rig and samples"));
        Check(FMath::IsNearlyEqual(Boss.Max,1060.f*(1.f+.088f*7)*1.44f,.1f),TEXT("wave-eight warden health"));
        if(!Old&&Boss.Beacon)
        {
            const auto& A=*Boss.Beacon;
            Check(A.Pieces==11&&A.Triangles>=15000&&A.Triangles<25000&&A.Sections<=92,TEXT("authored meshes and budgets"));
            Check(A.LEDs[0].IsValid()&&A.LEDs[1].IsValid()&&A.LEDs[2].IsValid(),TEXT("two lanterns and pilot"));
        }
        Kit(1);Go(1);
    }
    if(F.TrialFail){Finish();return;}
    F.SavePending=false;F.ToastTime=0;
    const float T=F.Clock-S.Begin;
    if(S.Stage==11){if(T>.23f)Finish();return;}
    if(S.Stage==9)
    {
        if(T>.17f)Capture(8,TEXT("BeaconFall"));
        if(T>1.08f)
        {
            Check(!S.Wreck.IsValid()&&F.Wrecks.IsEmpty()&&F.Bots.IsEmpty(),TEXT("wreck and pressure released"));
            F.EnterGauntlet();F.Vault.TrialType=Type;F.Vault.TrialWave=F.P->Wave;
            F.Sector();F.Left=1;F.Spawn=99;F.Menu=F.Tree=false;
            Check(F.Practice&&F.Bots.Num()==1&&F.Bots[0].Beacon&&F.Bots[0].Beacon->Lesson&&
                F.Bots[0].Max>8.99f*F.P->DPSFor(0),TEXT("dedicated drill sustains borrowed kit"));
            Go(10);
        }
        return;
    }
    if(S.Stage==10)
    {
        if(T>.51f)Capture(9,TEXT("BeaconDrill"));
        if(T>.80f)
        {
            Check(S.Views==10,TEXT("ten views"));
            F.ReturnHome();Finish();
        }
        return;
    }
    if(F.Bots.Num()!=1){Check(false,TEXT("one live isolated Titan"));Finish();return;}
    auto& B=F.Bots[0];
    if(Old)
    {
        PC->SetControlRotation((B.At(132)-F.Eye->GetComponentLocation()).Rotation());
        if(T>.56f)Capture(0,TEXT("BeaconBefore"));
        if(B.Pattern>=1)
        {
            Check(!B.Beacon&&F.Zones.Num()>=3&&B.WindMax==.8f,TEXT("legacy double circle and local impact"));
            Capture(1,TEXT("BeaconBeforeLock"));Go(11);
        }
        return;
    }
    auto& R=*B.Beacon;
    FVector Target=B.At(114);
    float Trigger=0,Zoom=0,Strafe=0;
    const double Lateral=F.GetActorLocation().Y-S.Base.Y;
    if(S.Stage==1)
    {
        if(T>.53f)Capture(0,TEXT("BeaconRise"));
        if(T>.76f)
        {
            Target=TitanBeam::Lens(B,0);Zoom=1;
            if(!S.Positioned)
            {
                auto Saved=F.PadFeel;
                const float Tune=F.Tune[5],OldAim=F.Aim;
                F.Tune[5]=F.Aim=1.f;
                F.PadFeel.MoveRaw={0,.85};F.PadFeel.LookRaw={};
                F.PadFeel.BlockLeft=F.PadFeel.BlockMove=F.PadFeel.BlockLook=false;
                F.PadFeel.Config.V[FluxPad::AssistGain]=1;F.PadFeel.Config.V[FluxPad::Mode]=1;
                auto Probe=[&]()
                {
                    auto View=(Target-F.Eye->GetComponentLocation()).Rotation();View.Yaw+=.64;
                    F.PadFeel.Assist(F,View,1.f/60,true);return F.PadFeel.Assisted;
                };
                bool Pull=Probe();F.PadFeel.Config.V[FluxPad::AssistGain]=0;Pull&=!Probe();
                F.PadFeel.Config.V[FluxPad::AssistGain]=1;Cover();Pull&=!Probe();S.Wall->DestroyComponent();
                F.PadFeel=Saved;F.Tune[5]=Tune;F.Aim=OldAim;
                Check(Pull,TEXT("assistance respects gain and world cover"));S.Positioned=true;
            }
        }
        if(B.Wind>.1f&&B.Wind<B.WindMax-.24f)Capture(1,TEXT("BeaconAcquire"));
        if(B.Wind>0&&B.Wind<.66f&&S.Shot<0)S.Shot=F.Clock;
        if(F.Clock-S.Shot<.068f)Trigger=.99f;
        if(R.Counters==1)
        {
            Check(B.Exposure>0&&B.Wind<=0&&B.Pattern==1&&!R.Lines&&F.Ammo<F.P->Magazine(),TEXT("pad pistol cancels lamp"));
            Go(2);
        }
    }
    else if(S.Stage==2)
    {
        if(T>.13f)Capture(2,TEXT("BeaconFracture"));
        if(B.Wind>0&&B.Wind<.42f)Capture(3,TEXT("BeaconHammer"));
        if(R.Slams>0)Go(3);
    }
    else if(S.Stage==3)
    {
        if(T<.68f&&Lateral<328.)Strafe=1;
        if(T>.31f)Capture(4,TEXT("BeaconEvade"));
        if(T>.97f)
        {
            Check(Lateral>231.&&F.Zones.IsEmpty(),TEXT("controller clears the hammer print"));
            S.HP=F.HP;Go(4);
        }
    }
    else if(S.Stage==4)
    {
        if(R.Burn>0&&R.Burn<.82f)Capture(5,TEXT("BeaconSweep"));
        if(R.Lines&&R.Burn<=0)
        {
            Check(R.Contacts==1&&F.HP<S.HP,TEXT("continuous sweep applies a single hit"));
            Go(5);
        }
    }
    else if(S.Stage==5)
    {
        if(R.Fans>0)
        {
            if(T>0&&B.Attack<1.39f)Capture(6,TEXT("BeaconFork"));
            if(B.Attack<1.16f){F.Evade=5;Go(6);}
        }
    }
    else if(S.Stage==6)
    {
        if(R.Burn>0&&!S.Wall.IsValid()){Cover();S.Clip=R.Clips;}
        if(R.Lines>=2&&R.Burn<=0)
        {
            Check(R.Clips>S.Clip&&R.Contacts==1&&S.Wall.IsValid(),TEXT("occluder interrupts a live sweep"));
            if(S.Wall.IsValid())S.Wall->DestroyComponent();
            Kit(288);B.Attack=1.9f;B.Pattern=6;
            Go(7);
        }
    }
    else if(S.Stage==7)
    {
        Zoom=1;Target=TitanBeam::Lens(B,1);
        if(T>.33f&&T<.91f)Trigger=1;
        if(T>.67f)Capture(7,TEXT("BeaconChoke"));
        if(T>1.17f)
        {
            Check(R.Counters==2&&F.Ammo==F.P->Magazine()-2,TEXT("charged cluster interrupts exactly once"));
            if(!B.Enraged)F.Damage(0,B.HP-B.Max*.47f);
            Check(B.Enraged&&F.Zones.ContainsByPredicate([](const FZone& Z){return Z.Wave;}),TEXT("overload retains jump wave"));
            S.Wreck=B.Actor;
            F.Damage(0,1.e7f);
            // A boss kill advances the time of the next reinforcement to 0.3 s.
            // Hold that one minion in reserve until the 0.85 s wreck clears.
            Check(F.Bots.IsEmpty()&&F.Left==1&&F.Spawn>0&&F.Spawn<=.31f&&F.Wrecks.Num()==1,
                  TEXT("boss removed and next reinforcement queued"));
            F.Spawn=999.f;Go(9);
        }
    }
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom);
    Axis(EKeys::Gamepad_LeftX,Strafe);
    if(F.TrialFail)Finish();
#endif
}
