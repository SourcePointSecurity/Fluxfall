#include "Carillon.h"
#include "Field.h"
#include "Campaign.h"
#include "HighcourtRules.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCarillonTest,"Flux.Wardens.Carillon",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCarillonTest::RunTest(const FString&)
{
    using namespace Carillon;
    bool Decks=true,Notes=true,Clear=true,Ground=true;
    for(int Seed=1;Seed<=100;++Seed)
    {
        int Previous=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            uint32 Seen=0;
            for(int I=0;I<14;++I)
            {
                const int W=Deck*14+I+1;
                const int Card=FluxRun::CarillonEncounter(Seed,W);
                Decks&=Card>=0&&Card<32&&!(Seen&(1u<<Card))&&Card!=Previous&&FluxRun::DriftEncounter(Seed,W)!=Carillon::Type;
                if(Card>=0&&Card<32)Seen|=1u<<Card;
                Previous=Card;
            }
            Decks&=(Seen&(1u<<Carillon::Type))!=0;
        }
    }
    for(int Attempts=0;Attempts<512;++Attempts)
    {
        FPhrase Phrase;
        int Hits=0;
        for(int Beat=0;Beat<12&&Hits<3;++Beat)
        {
            const int I=Phrase.Begin();
            Notes&=I>=0&&I<3&&!Phrase.Play((I+1)%3)&&!Phrase.Play(-1);
            if(Beat>=9||(Attempts&(1<<Beat)))
            {
                Notes&=Phrase.Play(I)&&!Phrase.Play(I);
                ++Hits;
            }
            Notes&=Phrase.Count()==Hits;
        }
        Notes&=Hits==3&&Phrase.Mask==7;
    }
    for(int Phase=0;Phase<3;++Phase)
    {
        const float Span=Warning(Phase);
        Clear&=!Window(Span,Span)&&!Window(0,Span)&&Window(LockTime,Span)&&Span-OpenAfter>=1.f;
        for(int Hand:{1,-1})for(int Mode=0;Mode<3;++Mode)
        {
            const FScore Score{ECall(Mode),Phase,Hand};
            Clear&=Score.Count()<=6;
            for(int I=0;I<Score.Count();++I)
            {
                if(Score.Call==ECall::Pendulum)Clear&=FMath::Abs(Score.Offset(I))>210.;
                if(Score.Call==ECall::Toll)Clear&=Score.Delay(I)>1.f&&Score.RadiusAt(I)<=210;
            }
        }
    }
    for(int Hip=118;Hip<=185;++Hip)for(int Lift=0;Lift<=20;++Lift)
    {
        const auto Knee=FRotator(LegPitch(Hip,Lift),45.,0).RotateVector({94,0,-58});
        Ground&=FMath::Abs(Hip+Knee.Z-112.-Lift)<.001;
    }
    TestTrue(TEXT("New and legacy decks remain complete"),Decks);
    TestTrue(TEXT("Each bell can be counted only once, misses keep progress"),Notes);
    TestTrue(TEXT("All tempos preserve a reaction window and escape lanes"),Clear);
    TestTrue(TEXT("Four-link stance keeps commanded floor clearance"),Ground);
    return Decks&&Notes&&Clear&&Ground;
}
#endif

void FluxCarillonTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FConcert
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Screen;
        TWeakObjectPtr<AActor> Clockwork;
        FVector Base=FVector::ZeroVector;
        float HP=0,WallHP=0,ShotAt=-100,DeadAt=0;
        int Step=0,Shots=0,Ammo=0,Walled=0,Before=0;
        bool Side=false,Return=false,Done=false;
    };
    static FConcert T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FConcert{};T.Owner=&F;}
    if(T.Done)return;
    auto Check=[&](bool OK,const TCHAR* What)
    {
        if(OK){UE_LOG(LogTemp,Display,TEXT("Carillon OK %s"),What);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Carillon FAILED %s, step=%d clock=%.3f foes=%d hp=%.2f ammo=%d"),What,T.Step,F.Clock,F.Bots.Num(),float(F.HP),F.Ammo);
        }
    };
    auto Exit=[&]()
    {
        T.Done=true;
        if(T.Screen.IsValid())T.Screen->DestroyComponent();
        UE_LOG(LogTemp,Display,TEXT("Carillon complete %s shots=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Shots);
        FPlatformMisc::RequestExit(false);
    };
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Shot=[&](int Number,const TCHAR* Name)
    {
        if(T.Shots!=Number)return;
        if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++T.Shots;
    };
    if(F.Clock<.22f)return;
    if(F.Clock>46||F.Dead||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("offscreen campaign trial must reach collapse before timeout"));
        Exit();return;
    }
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Box=[&](FVector Pos,FVector Extent,ECollisionChannel Channel)
    {
        auto* Shape=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Shape->SetBoxExtent(Extent);
        Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
        Shape->SetCollisionResponseToChannel(Channel,ECR_Block);
        Shape->SetWorldLocation(Pos);
        Shape->RegisterComponent();
        return Shape;
    };
    auto* P=F.P.Get();
    if(T.Step==0)
    {
        constexpr int W=7;
        int Witness=0;
        for(int Seed=757;Seed<5000;++Seed)
        {
            // This trial measures the bell rhythm in isolation. The Highcourt
            // duels have their own forecasts, break windows and damage probes.
            if(FluxRun::Encounter(Seed,8)==Carillon::Type&&FluxRun::Encounter(Seed,W)!=FluxRun::DriftEncounter(Seed,W)&&
               !Highcourt::Valid(Highcourt::Identity(Carillon::Type,Seed,8)))
            {Witness=Seed;break;}
        }
        Check(Witness!=0,TEXT("distinct migration witness"));
        F.Seed=P->CampaignSeed=Witness;
        P->Wave=P->CacheWave=P->StormRosterWave=P->DistrictWave=P->HighlineWave=P->DriftWave=P->RelayfallWave=W;
        P->CarillonRosterWave=0;
        P->CacheMask=5;
        F.Sector();
        Check(F.BossType==FluxRun::DriftEncounter(Witness,W)&&P->CarillonRosterWave!=W&&P->CacheMask==5,TEXT("pinned thirteen-card deployment and loot survive"));
        P->Advance();F.Ready=true;F.Sector();
        Check(P->Wave==8&&F.HasBoss&&P->CarillonRosterWave==8&&F.BossType==Carillon::Type,TEXT("new deck dealt on advancement"));
        P->CacheMask=5;
        F.Sector();
        Check(F.BossType==Carillon::Type&&P->CacheMask==5&&F.Bots.Num()==1&&F.Bots[0].Chimes.IsValid()&&!F.Bots[0].Diadem,TEXT("replay keeps clock and cache"));
        if(F.TrialFail){Exit();return;}
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Item:F.Supplies)Item.Actor->Destroy();
        F.Supplies.Reset();
        P->Owned.AddUnique(0);P->GunXP[0]=0;P->Rolls[0]=FFluxRoll{};P->Equip(0);F.Equip();
        T.HP=F.HP;T.Ammo=F.Ammo;
        UE_LOG(LogTemp,Display,TEXT("Carillon test district=%s seed=%d"),*F.District,F.LayoutSeed);
        F.Swap=F.Kick=0;
        // Reserve an empty, flat runway in the generated map. No transform
        // overrides after staging. All three evasion probes use the pawn.
        FCollisionQueryParams Query(NAME_None,false,&F);
        auto Runway=[&](FVector Start)
        {
            for(int X:{0,600,1200})for(int Y:{-520,0,520})
            {
                const FVector At=Start+FVector(X,Y,0);
                if(!F.Nav.Walkable(At)||FMath::Abs(F.Nav.OnFloor(At).Z)>1.)return false;
            }
            if(F.GetWorld()->OverlapBlockingTestByChannel(Start+FVector(640,0,269),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(983,708,261)),Query))return false;
            UE_LOG(LogTemp,Display,TEXT("Carillon runway at %s"),*Start.ToString());
            T.Base=Start;return true;
        };
        bool Found=Runway(FVector::ZeroVector);
        for(int I=0;!Found&&I<900;++I)Found=Runway(FVector(512*((I%30)-15),512*((I/30)-15),0));
        Check(Found,TEXT("unobstructed runway in authored district"));
        if(!Found){Exit();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(T.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        auto& B=F.Bots[0];
        B.Turn=180;B.Prev=B.Pos=T.Base+FVector(1240,0,0);
        F.Anim(B,1.f/60,0);
        const auto& R=*B.Chimes;
        Check(R.Pieces==18&&R.Triangles>=8000&&R.Triangles<=36000&&R.Sections<=128,TEXT("eighteen loaded parts under budget"));
        Check(R.Lamps[0].IsValid()&&R.Lamps[1].IsValid()&&R.Lamps[2].IsValid()&&R.Lamps[3].IsValid(),TEXT("lamp masks bound on all critical targets"));
        T.Clockwork=B.Actor;
        T.Step=1;
    }
    F.SavePending=false;F.ToastTime=0;
    if(T.Step==9)
    {
        if(F.Clock>T.DeadAt+.35f)Shot(9,TEXT("CarillonCollapse"));
        if(F.Clock>T.DeadAt+Carillon::Collapse+.24f)
        {
            Check(!T.Clockwork.IsValid()&&F.Wrecks.IsEmpty()&&T.Shots==10,TEXT("collapse releases the rig, ten distinct frames"));
            Exit();
        }
        return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Chimes.IsValid())
    {
        Check(false,TEXT("single live rig throughout isolation"));Exit();return;
    }
    auto& B=F.Bots[0];
    auto& R=*B.Chimes;
    const FVector Here=F.GetActorLocation();
    float Trigger=0,Slide=0;
    FVector Target=B.At(211);
    const float Elapsed=B.WindMax-B.Wind;
    const bool Gold=Carillon::Active(B);
    const double Side=Here.Y-T.Base.Y;
    if(T.Step==1)
    {
        if(R.Age>.72f)Shot(0,TEXT("CarillonArrival"));
        if(Gold&&R.Tells==1&&Elapsed>.67f)Shot(1,TEXT("CarillonDownbeat"));
        if(R.Tells==1&&R.Locked)
        {
            if(Side>290)T.Side=true;
            if(!T.Side)Slide=1;
        }
        if(R.Launches==1)
        {
            Check(R.Bolts==2&&F.Bolts.Num()==2&&Side>155&&FMath::Abs(R.AimPoint.Y-T.Base.Y)<20,
                TEXT("pad strafe escapes the locked pair, both shots in flight"));
            T.Step=2;
        }
    }
    if(T.Step==2&&R.Zones>0)
    {
        Check(R.Zones==1&&F.Zones.Num()==1&&F.HP==T.HP&&Side>205,TEXT("hammer dodge unharmed, floor strike marked"));
        Shot(2,TEXT("CarillonToll"));
        T.Step=3;
    }
    if(T.Step==3)
    {
        if(Side<50)T.Return=true;
        if(!T.Return)Slide=-1;
        if(R.Tells==3&&R.Locked)Shot(3,TEXT("CarillonPendulum"));
        if(R.Launches==3)
        {
            Check(T.Return&&F.Zones.IsEmpty()&&F.HP==T.HP&&R.Bolts==6&&R.Obstructed==0,TEXT("pad clears timed ring and sees split fan"));
            T.Step=4;
        }
    }
    if(T.Step==4)
    {
        if(R.Tells>=4&&Gold)
        {
            const int Pick=R.Phrase.Selected;
            Target=Carillon::Socket(B,Pick);
            if(Elapsed>.54f&&R.Rung<3)
            {
                const TCHAR* Names[]={TEXT("CarillonBell1"),TEXT("CarillonBell2"),TEXT("CarillonBell3")};
                Shot(4+R.Rung,Names[R.Rung]);
                if(Elapsed>.69f&&F.Clock-T.ShotAt>.35f)
                {
                    Check(Carillon::Sample(B,4+Pick).Critical&&!Carillon::Sample(B,3).Critical&&
                        FVector::Dist(Wildhunt::Aim(B),Target)<.01&&F.HuntLines.Num()>=12,TEXT("lit bell, aim and tell agree"));
                    T.ShotAt=F.Clock;
                }
                if(F.Clock-T.ShotAt<.062f)Trigger=1;
            }
        }
        if(R.Breaks==1)
        {
            Check(F.HP==T.HP&&R.Rung==3&&R.Launches==3&&R.Tells==6&&F.Ammo<=T.Ammo-3,TEXT("centre safe, three pad shots cancel three consecutive calls"));
            Check(B.Stun>1&&B.Exposure>3&&Carillon::Sample(B,3).Critical&&!Gold,TEXT("pendulum is vulnerable and stunned"));
            T.Step=5;
        }
    }
    if(T.Step==5)
    {
        if(B.Exposure<3.10f)Shot(7,TEXT("CarillonBroken"));
        if(B.Exposure<2.75f)
        {
            F.Damage(0,B.HP-B.Max*.45f);
            Check(B.Enraged&&R.Stage==1&&B.Exposure>2,TEXT("half-health acceleration preserves earned opening"));
            T.Step=6;
        }
    }
    if(T.Step==6)
    {
        if(R.Tells==7&&R.Locked&&Gold)
        {
            Target=Carillon::Aim(B);
            if(!T.Screen.IsValid())
            {
                Check(FMath::Abs(B.WindMax-Carillon::Warning(1))<.01f&&B.Exposure<=0,TEXT("second tempo starts after all exposure"));
                T.WallHP=B.HP;T.Walled=F.Ammo;T.Before=R.Obstructed;
                T.Screen=Box((Here+B.Pos)*.5+FVector(0,0,200),FVector(32,1260,500),ECC_Visibility);
                T.ShotAt=F.Clock;
            }
            if(F.Clock-T.ShotAt<.072f)Trigger=1;
        }
        if(R.Launches==4)
        {
            Check(R.Obstructed==T.Before+4&&R.Bolts==6&&R.Rung==3&&F.Ammo<T.Walled&&B.HP==T.WallHP,TEXT("solid divider stops trigger hit and all four hammer lanes"));
            if(T.Screen.IsValid())T.Screen->DestroyComponent();
            B.Attack=1.32f;
            auto* Roof=Box(B.Pos+FVector(0,0,330),FVector(480,480,38),ECC_Pawn);
            R.Examined=FVector(1.e8);
            F.Anim(B,0,0);
            Check(B.Scale<.7f&&Carillon::Sample(B,4).Radius==46.f*B.Scale&&Carillon::Socket(B,0).Z<B.Pos.Z+280,TEXT("low ceiling compacts visual and hit radius"));
            Roof->DestroyComponent();
            R.Examined=FVector(1.e8);
            F.Damage(0,B.HP-B.Max*.22f);
            T.Step=7;
        }
    }
    if(T.Step==7&&R.Tells>=8&&Gold)
    {
        if(Elapsed>.63f)Shot(8,TEXT("CarillonMidnight"));
        if(Elapsed>1.04f)
        {
            Check(B.Scale>.95f&&R.Stage==2&&FMath::Abs(B.WindMax-Carillon::Warning(2))<.01f,TEXT("full clearance restores rig before last tempo"));
            const int Kills=P->BossKills;
            F.Damage(0,1.e8f);
            F.Left=1;F.Spawn=999;
            Check(F.Bots.IsEmpty()&&P->BossKills==Kills+1&&P->LastRewardedBossWave==P->Wave&&
                F.Wrecks.Num()==1&&F.Wrecks[0].Chimes.IsValid()&&!F.Wrecks[0].Chimes->Alive,TEXT("one reward and one articulated wreck"));
            T.Step=9;T.DeadAt=F.Clock;
        }
    }
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_LeftX,Slide);
    Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    if(F.TrialFail)Exit();
#endif
}
