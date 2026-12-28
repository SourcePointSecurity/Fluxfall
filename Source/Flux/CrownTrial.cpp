#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrownContact,"Flux.Arcanum.Crown",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCrownContact::RunTest(const FString&)
{
    using namespace TideRules;
    TestTrue(TEXT("eight schools"),FArcCombat::Schools==8);
    TestTrue(TEXT("opposed fork angles"),Branch(2,0)==-18&&Branch(2,1)==18&&Branch(1,1)==0);
    TestTrue(TEXT("finite swept width and height"),Contact(0,-290,0,290)&&!Contact(0,291,0,290)&&!Contact(0,25,200,290));
    TestTrue(TEXT("bounded interval"),235./Segments(235)<36.&&Advance(.1,.02)==1.);
    TestTrue(TEXT("serial, expiry and mode"),Launch(1,1,0,2,0,2)&&!Launch(2,1,0,2,0,2)&&!Launch(1,1,1,1,0,2)&&!Launch(1,1,0,1,0,0));
    TestTrue(TEXT("preserve a stronger guard"),Reward(89,100)==89&&Reward(24,100)==25&&Reward(0,100)==5);
    return !HasAnyErrors();
}
#endif

void FluxCrownTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> OldBlade;
        FVector Base{};
        int Checks=0,Shots=0,Hits=0,Launched=0;
        uint32 Epoch=0;
        bool Done=false;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done)return;
    const float T=F.Clock;
    auto& M=F.Magic;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto During=[&](float A,float B){return T>=A&&T<B;};
    auto Axis=[&](FKey Key,bool Held){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
    auto Tap=[&](float When,FKey K)
    {
        if(At(When)||At(When+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Text)
    {
        ++S.Checks;if(Good)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Crown FAILED %s t=%.3f casts %d/%d hits %d/%d drags %d breaks %d blades %d returns %d guards %d sweeps %d"),
            Text,T,M.Casts[4],M.Casts[5],M.Hits[4],M.Hits[5],M.Drags,M.Breakers,M.Blades,M.Returns,M.Wards,M.Sweeps);
    };
    auto Unblock=[&](){if(auto* Wall=S.Wall.Get())Wall->DestroyComponent();S.Wall.Reset();};
    auto Block=[&](double X)
    {
        auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Wall->SetBoxExtent(FVector(7,1430,300));Wall->SetWorldLocation(S.Base+FVector(X,0,120));
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->RegisterComponent();S.Wall=Wall;
    };
    auto Finish=[&]()
    {
        Unblock();S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Crown complete %s checks=%d views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Shots);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](const TCHAR* Stem)
    {
        ++S.Shots;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Stem)+TEXT(".png")),false,false);
    };
    auto Set=[&](int I,double X,double Y)
    {
        auto& B=F.Bots[I];B.Pos=B.Prev=S.Base+FVector(X,Y,0);
        B.Attack=B.Stun=100;B.HP=B.Max=300000;B.Variant=0;B.Turn=180;
        F.Anim(B,1.f/60,0);
    };
    auto Build=[&](int Id,int Mode)
    {
        F.P->SpellReset(Id);
        if(Mode)
        {
            for(int I:{0,1,2,3,4,5,4})F.P->SpellLearn(Id,I);
            F.P->SpellLearn(Id,Mode==1?6:7);
        }
        const auto Stats=F.P->Spell(Id);
        Check(Stats.Mode==Mode&&Stats.Damage>0&&Stats.Reach>0,TEXT("cast mode"));
        M.Mana=M.MaxMana;M.Cooldown[Id]=0;F.ToastTime=0;F.SpellNoteTime=0;
    };
    if(T>18||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("isolated offscreen fixture lifetime"));Finish();return;}
    if(At(.11f))
    {
        Check(!F.Practice&&!F.Story&&!F.Proof.Active,TEXT("campaign profile only"));
        if(F.TrialFail){Finish();return;}
        F.P->CampaignSeed=F.Seed=757;F.P->Wave=1;F.P->CacheWave=0;F.P->Equip(0);
        F.Ready=true;F.Sector();F.Left=12;F.Spawn=999;F.BossPending=false;
        F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();
        auto Runway=[&](FVector P)
        {
            for(int X=-100;X<=2400;X+=125)for(int Y=-900;Y<=900;Y+=150)
            {
                const FVector Q=P+FVector(X,Y,0);
                if(!F.Nav.Walkable(Q)||FMath::Abs(F.Nav.OnFloor(Q).Z)>1.)return false;
            }
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(1160,0,156),FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeBox(FVector(1280,910,146)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            S.Base=P;return true;
        };
        bool Ok=Runway(FVector::ZeroVector);
        for(int J=0;!Ok&&J<1600;++J)Ok=Runway(FVector(416*((J%40)-20),416*((J/40)-20),0));
        for(int I=0;I<3;++I)if(!F.Bots.IsValidIndex(I))F.AddBot(0);
        if(!Ok||F.Bots.Num()!=3){Check(false,TEXT("full two-branch lane"));Finish();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        Set(0,970,0);Set(1,645,207);Set(2,1490,-142);
        F.P->AwardSpellXP(4,1540);F.P->AwardSpellXP(5,1540);
        F.P->EquipSpell(0,4);F.P->EquipSpell(1,5);
        Build(4,0);Build(5,0);
        Block(94);
        Check(!M.Cast(F,4)&&M.Mana==M.MaxMana&&!M.Casts[4]&&M.Waves.IsEmpty(),TEXT("wall before release costs nothing"));
        Unblock();F.BlockTrigger=false;
    }
    if(T<.12f)return;
    if(F.Bots.Num()!=3){Check(false,TEXT("target persistence"));Finish();return;}
    F.SavePending=false;
    PC->SetControlRotation((F.Bots[0].At(93)-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_LeftTriggerAxis,During(.33f,.63f)||During(.82f,1.11f));
    Tap(.47f,EKeys::Gamepad_LeftShoulder);Tap(.96f,EKeys::Gamepad_RightShoulder);
    const bool Fire=During(2.59f,2.67f)||During(5.05f,5.13f)||During(5.96f,6.04f)||During(6.78f,6.86f)||During(11.48f,11.56f);
    Axis(EKeys::Gamepad_RightTriggerAxis,Fire);
    if(At(.81f))
    {
        Check(M.Casts[4]==1&&M.Waves.Num()==1&&M.Duration[4]>0,TEXT("controller trough"));
        Snap(TEXT("CrownTrough"));
    }
    if(At(1.32f))
    {
        Check(M.Casts[5]==1&&M.Disc.Num()==2&&M.GateReady()==2&&M.Duration[5]>0&&M.Drags>0&&
            FMath::Abs(F.Bots[1].Pos.Y-S.Base.Y)<160,TEXT("pull and simultaneous blades"));
        Snap(TEXT("CrownGather"));
    }
    if(At(1.91f))
    {
        Check(M.Breakers==1&&M.Hits[4]>=4&&M.DamageDone[4]>0,TEXT("three outward hits and pillar"));
        Snap(TEXT("CrownBreaker"));
    }
    if(At(2.42f))
    {
        Check(!M.Tide&&M.Moon&&M.PendingHits(),TEXT("independent expiry"));
        S.Epoch=M.GateSerial();Snap(TEXT("CrownOrbit"));
    }
    if(At(2.77f))Snap(TEXT("CrownLaunch"));
    if(At(3.04f))Snap(TEXT("CrownReturn"));
    if(At(3.46f))
    {
        Check(M.Blades==1&&M.Hits[5]==1&&M.Returns==1&&M.GateLeft()==7,TEXT("direct trigger launches once"));
        M.EndCrown();Build(4,1);Build(5,2);F.Shield=0;
        S.Hits=M.Hits[4];Set(0,970,0);Set(1,625,189);Set(2,1680,-163);
    }
    Tap(3.75f,EKeys::One);Tap(4.32f,EKeys::Two);
    if(At(4.65f))
    {
        Check(M.Waves.Num()==1&&M.GateReady()==4,TEXT("keyboard and mastery ranks"));
        M.MoonContact(F,F.Bots[0],S.Epoch);
        Check(M.Blades==1,TEXT("stale shot cannot trigger new cast"));
        F.P->SpellReset(4);F.P->SpellReset(5);
        Snap(TEXT("CrownRanked"));
    }
    if(At(5.67f))Snap(TEXT("CrownUndercurrent"));
    if(At(6.56f))Snap(TEXT("CrownWard"));
    if(At(7.63f))
    {
        Check(M.Hits[4]-S.Hits>=6&&M.Breakers==2&&!M.Tide,TEXT("snapshot full return leg"));
        Check(M.Returns>=4&&M.Wards==2&&F.Shield>0,TEXT("only two successful returns grant shield"));
        M.EndCrown();Build(4,2);Build(5,1);
        Set(0,306,0);Set(1,1630,510);Set(2,1630,-510);S.Hits=M.Hits[4];S.Launched=M.Blades;
    }
    Tap(7.91f,EKeys::One);Tap(8.36f,EKeys::Two);
    if(At(8.63f)){Check(M.Waves.Num()==2,TEXT("split fronts"));Snap(TEXT("CrownBifurcate"));}
    if(At(9.37f)){Check(M.Breakers==4&&M.Hits[4]-S.Hits==3,TEXT("shared fork contacts"));Snap(TEXT("CrownTwin"));}
    if(At(9.98f))
    {
        Check(M.Sweeps>=2&&M.Blades==S.Launched,TEXT("autonomous close orbit"));
        Snap(TEXT("CrownEclipse"));
    }
    if(At(10.46f))
    {
        M.EndCrown();Build(4,0);Build(5,0);
        Set(0,1320,0);Set(1,1410,248);Set(2,1530,-156);
        S.Hits=M.Hits[4]+M.Hits[5];Block(690);
    }
    Tap(10.71f,EKeys::One);Tap(10.91f,EKeys::Two);
    if(At(11.39f))
    {
        Check(M.Breakers==5&&M.Moon,TEXT("wall terminates front"));
        M.MoonContact(F,F.Bots[0],M.GateSerial());
        Check(M.Blades==S.Launched,TEXT("wall denies blade"));
        if(M.Disc.Num())S.OldBlade=M.Disc[0].Blade;
    }
    if(At(12.33f))
    {
        Check(M.Hits[4]+M.Hits[5]==S.Hits&&M.Blades==S.Launched,TEXT("no damage across divider"));
        Unblock();F.Sector();
        Check(!M.PendingHits()&&!M.GateSerial()&&!M.Disc.Num()&&!S.OldBlade.IsValid()&&S.Shots==12,TEXT("release and gallery"));
        Finish();
    }
#endif
}
