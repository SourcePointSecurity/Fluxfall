#include "Brassline.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBrassIndexTest,"Flux.Weapons.Brassline",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBrassIndexTest::RunTest(const FString&)
{
    using namespace Brassline;
    FTrack T;
    T.Sample(1,false);
    TestFalse(TEXT("equip neutral required"),T.Request(Shrike,1,0));
    T.Sample(.11f,false);T.Sample(.24f,false);
    TestTrue(TEXT("first edge"),T.Request(Shrike,1,0));
    T.Sample(.14f,false);
    TestTrue(TEXT("hysteresis"),T.Held&&!T.Request(Shrike,1,0));
    T.Sample(.11f,false);
    TestTrue(TEXT("single release"),T.Up);
    T.Sample(.10f,false);
    TestFalse(TEXT("no repeated release"),T.Up);
    T.Pending=true;
    TestTrue(TEXT("release allows a committed second shot"),T.Request(Bobbin,1,-.02f));
    T.Stop();
    TestFalse(TEXT("menu disarms pair"),T.Request(Bobbin,1,-.02f));
    TestTrue(TEXT("crit or deliberate aim"),Stitch(true,true,true,0,0)&&Stitch(true,true,false,.72f,.72f)&&
        !Stitch(true,true,false,.72f,.71f)&&!Stitch(true,false,true,1,1));
    for(int I=352;I<368;++I)
    {
        TestTrue(TEXT("each drum begins with shot"),!T.Shift(I));
        T.Stop();
        TestTrue(TEXT("retain slug across swap"),T.Slug(I));
    }
    for(int I=352;I<368;++I)TestTrue(TEXT("independent indexing"),T.Shift(I)&&!T.Slug(I));
    for(int I=0;I<3;++I)T.Hit(I!=0,false,false);
    TestTrue(TEXT("ready only on switch"),T.Chord(false,false)&&!T.Chord(true,false));
    T.Hit(false,true,false);
    TestEqual(TEXT("two follow-ups"),T.Salvo,2);
    T.Miss();
    for(int I=0;I<7;++I)T.Hit(I>0,true,false);
    TestTrue(TEXT("eighth contact against boss"),T.Chord(true,true)&&!T.Chord(true,false));
    T.Tick(1.01f,false);
    TestFalse(TEXT("timeout"),T.Chord(false,true));
    TestTrue(TEXT("bounded radial reach"),Falloff(477,BurstRadius)==0&&Falloff(90,ImpactRadius)==1);
    TestTrue(TEXT("continuous boost"),Flight(Burn-.00001)<Flight(Burn)&&Flight(Burn+.00001)-Flight(Burn)<.034);
    return !HasAnyErrors();
}
#endif

// Real input path. The disposable fixture places durable targets and temporary
// visibility geometry. The only way a player round enters play is the trigger.
void FluxBrasslineTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FSession
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Missile;
        int Phase=0,Checks=0,Shots=0,Ammo=0,Mark=0;
        float Start=0,Before=0;
        bool Done=false,Spawned=false,Seen=false;
    };
    static FSession S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FSession{};S.Owner=&F;}
    if(S.Done)return;
    auto& G=F.Brass;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const float T=F.Clock-S.Start;
    auto Move=[&](int Next){S.Start=F.Clock;S.Phase=Next;};
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Label)
    {
        ++S.Checks;
        if(Good){UE_LOG(LogTemp,Display,TEXT("Brassline OK %s"),Label);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Brassline FAILED %s t=%.3f phase=%d gun=%d ammo=%d swap=%.3f fire=%.3f reload=%.3f aim=%.2f fired=%d/%d/%d/%d hits=%d/%d/%d/%d"),
                Label,F.Clock,S.Phase,F.P->Equipped,F.Ammo,F.Swap,F.Fire,F.Reload,F.Aim,G.Fired[0],G.Fired[1],G.Fired[2],G.Fired[3],
                G.Landed[0],G.Landed[1],G.Landed[2],G.Landed[3]);
        }
    };
    auto Snap=[&](const TCHAR* Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++S.Shots;
    };
    auto Finish=[&]()
    {
        if(S.Wall.IsValid())S.Wall->DestroyComponent();
        Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftTriggerAxis,0);
        UE_LOG(LogTemp,Display,TEXT("Brassline complete %s shots=%d assertions=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Shots,S.Checks);
        S.Done=true;
        FPlatformMisc::RequestExit(false);
    };
    if(F.Clock>27||F.Dead||F.TrialFail||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("offscreen trial completion budget"));Finish();return;
    }
    auto Equip=[&](int Id)
    {
        Check(F.P->Equip(Id),TEXT("equipped owned weapon"));
        F.Equip();S.Ammo=F.Ammo;S.Mark=F.P->Roll(Id).TemperHits;
    };
    auto Set=[&](int I,double X,double Y)
    {
        auto& B=F.Bots[I];
        B.Stun=90;B.Max=B.HP=50000;B.Attack=80;B.Prev=B.Pos=FVector(X,Y,0);
        F.Anim(B,1.f/60.f,0);
    };
    auto Aim=[&](int I)
    {
        PC->SetControlRotation((F.Bots[I].At(108)-F.Eye->GetComponentLocation()).Rotation());
    };
    if(S.Phase==0)
    {
        if(F.Clock<.10f)return;
        Check(!F.Practice&&!F.Story&&!F.Proof.Active&&F.P->GunCount()>=400,TEXT("full campaign fixture"));
        if(F.TrialFail){Finish();return;}
        for(int Id:{336,352,368,384})F.P->Owned.AddUnique(Id);
        F.Ready=true;F.P->Equip(336);F.Sector();F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();
        for(int I=0;I<2;++I)if(!F.Bots.IsValidIndex(I))F.AddBot(0);
        if(F.Bots.Num()<2){Check(false,TEXT("target placement"));Finish();return;}
        Set(0,850,0);Set(1,990,280);
        S.Ammo=F.Ammo;S.Mark=F.P->Roll(336).TemperHits;
        Move(1);return;
    }
    if(F.Bots.Num()<2){Check(false,TEXT("target lifetime"));Finish();return;}
    float RT=0,LT=1;
    switch(S.Phase)
    {
    case 1:
        Aim(0);
        if(T>.55f&&!G.Fired[0])RT=1;
        if(G.Fired[0])
        {
            Check(G.BobbinFollow()&&G.Linked&&F.Ammo==S.Ammo-1,TEXT("tap primes one committed follow-up"));
            Aim(1);Move(2);
        }
        break;
    case 2:
        Aim(1);
        if(G.Fired[0]==2)
        {
            Check(!G.InFlight()&&G.Stitches==1&&G.Tech[0]==1&&F.Ammo==S.Ammo-2,TEXT("released trigger stitches two targets"));
            Check(F.P->Roll(336).TemperHits==S.Mark+1,TEXT("thread has one technique credit"));
            Snap(TEXT("BrassThread"));Move(3);
        }
        break;
    case 3:
        Aim(0);
        if(T>.46f&&G.Fired[0]==2)RT=1;
        if(G.Fired[0]==3)
        {
            const int Saved=F.Ammo;
            Equip(352);Set(0,595,0);Set(1,1080,0);
            Check(!G.BobbinFollow()&&F.Mags[336]==Saved,TEXT("swap aborts only the unpaid round"));
            Move(4);
        }
        break;
    case 4:
        Aim(0);
        if(T>.65f&&!G.Fired[1])RT=1;
        if(G.Fired[1])
        {
            Check(G.Prime>0&&G.Slug(352)&&G.Fired[0]==3,TEXT("four or more pellets in one victim"));
            S.Before=F.Bots[1].HP;
            Snap(TEXT("BrassDrum"));Move(5);
        }
        break;
    case 5:
        Aim(0);
        if(T>.55f&&G.Fired[1]==1)RT=1;
        if(G.Fired[1]==2)
        {
            Check(G.Slugs==1&&G.Cuts==1&&!G.Slug(352)&&F.Bots[1].HP<S.Before,TEXT("visible second body pierced"));
            Check(F.Ammo==S.Ammo-2&&F.P->Roll(352).TemperHits==S.Mark+1,TEXT("slug contact pays once"));
            Snap(TEXT("BrassPierce"));Move(6);
        }
        break;
    case 6:
        Aim(0);
        if(T>.20f&&!S.Wall.IsValid())
        {
            auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
            Box->SetBoxExtent(FVector(8,380,230));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetWorldLocation(FVector(810,0,145));Box->RegisterComponent();
            S.Wall=Box;S.Before=F.Bots[1].HP;
        }
        if(T>.61f&&G.Fired[1]<4)RT=1;
        if(G.Fired[1]==4)
        {
            Check(G.Slugs==2&&G.Cuts==1&&F.Bots[1].HP==S.Before,TEXT("wall stops slug and denies second contact"));
            if(S.Wall.IsValid())S.Wall->DestroyComponent();
            Set(0,780,0);Set(1,915,236);Equip(368);Move(7);
        }
        break;
    case 7:
        Aim(G.Fired[2]<3?0:1);
        if(T>.64f&&G.Fired[2]<4)RT=1;
        if(G.Fired[2]==3&&!S.Spawned)
        {
            const FVector Start=(F.Eye->GetComponentLocation()+F.Bots[1].At(108))*.5;
            F.Bolt(Start,F.GetActorLocation(),560,2);
            S.Spawned=true;
            Check(G.Action.Notes==3&&G.Chords==0,TEXT("three clean notes"));
            Snap(TEXT("BrassGroup"));
        }
        if(G.Fired[2]==4)
        {
            Check(G.Catches==1&&G.Chords==1&&G.Action.Block>0&&F.Bolts.IsEmpty(),TEXT("target transition catches incoming bolt"));
            Check(G.Action.Salvo==2&&F.P->Roll(368).TemperHits==S.Mark+1,TEXT("two follow-ups without bonus credit"));
            Snap(TEXT("BrassHarmony"));Move(8);
        }
        break;
    case 8:
        Aim(1);
        if(T>.33f)
        {
            Set(0,1410,0);Set(1,1410,208);Equip(384);Move(9);
        }
        break;
    case 9:
        Aim(0);
        if(T>.64f&&!G.Fired[3])RT=1;
        if(G.Fired[3]==1)
        {
            Check(G.Rockets.Num()==1&&F.Ammo==S.Ammo-1,TEXT("single gyrojet from first edge"));
            if(!G.Rockets.IsEmpty())
            {
                auto* Mesh=G.Rockets[0].Body.Get();
                Check(Mesh&&Mesh->IsRegistered()&&Mesh->GetNumSections()>0&&Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,
                    TEXT("visible physical round without collision proxy"));
                S.Missile=Mesh;
            }
            Move(10);
        }
        break;
    case 10:
        Aim(0);
        if(T>.12f&&!S.Seen){S.Seen=true;Snap(TEXT("BrassGyro"));}
        if(T>.26f)
        {
            Check(!G.AirReady()&&G.InFlight(),TEXT("early release stays on impact fuse"));
            Equip(336);Move(11);
        }
        break;
    case 11:
        Aim(0);
        if(!G.InFlight())
        {
            Check(G.Directs==1&&!G.Bursts&&F.Bots[1].HP<50000&&F.Ammo==S.Ammo,TEXT("impact after switching keeps weapon ledger"));
            Check(S.Missile.IsValid()&&!S.Missile->IsVisible(),TEXT("gyrojet returned to pool"));
            Set(0,1490,0);Set(1,1530,125);Equip(384);
            F.Ammo=1;F.Mags.Add(384,1);Move(12);
        }
        break;
    case 12:
        Aim(0);
        if(T>.64f)RT=1;
        if(G.AirReady()&&G.Near&&!G.Rockets.IsEmpty()&&G.Rockets[0].At.X>1150)
        {
            Check(G.Rockets.Num()==1&&G.Rockets[0].Body==S.Missile&&F.Ammo==0,TEXT("last-round live fuse and mesh reuse"));
            Snap(TEXT("BrassFuse"));Move(13);
        }
        break;
    case 13:
        Aim(0);
        if(G.Bursts==1)
        {
            Check(F.Reload>0&&G.Tech[3]==1&&G.Directs==1&&!G.InFlight()&&F.Bots[0].HP<50000&&F.Bots[1].HP<50000,
                 TEXT("manual release inside last-round reload hits two without direct"));
            Check(F.P->Roll(384).TemperHits==S.Mark+1&&F.Mags[384]==0,TEXT("one manual award and final round debited"));
            Snap(TEXT("BrassAirburst"));Move(14);
        }
        break;
    case 14:
        if(T>.36f)
        {
            Check(G.Fired[3]==2&&S.Shots==8,TEXT("no extra activation and complete gallery"));
            F.Sector();
            Check(!S.Missile.IsValid()&&G.Pool.IsEmpty()&&!G.InFlight(),TEXT("redeploy disposes pooled body"));
            Finish();return;
        }
        break;
    }
    Axis(EKeys::Gamepad_LeftTriggerAxis,LT);
    Axis(EKeys::Gamepad_RightTriggerAxis,RT);
#endif
}
