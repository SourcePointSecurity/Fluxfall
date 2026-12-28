#include "Lodestar.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLodestarCircuitTest,"Flux.Weapons.Lodestar",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLodestarCircuitTest::RunTest(const FString&)
{
    using namespace Lodestar;
    TestTrue(TEXT("Twin exact shell threshold"),Shells(.279f,2)==1&&Shells(.28f,2)==2&&Shells(.57f,1)==1);
    TestTrue(TEXT("Release bounds"),Timing(.5f)&&Timing(.68f)&&!Timing(.69f)&&!Timing(.49f));
    TestTrue(TEXT("No freeze through boss armor"),!Stasis(true,false,true)&&!Stasis(false,false,false));
    TestTrue(TEXT("Aid requires a real target in reach"),Healing(false,true,100)==0&&Healing(true,false,400)==0&&
             Healing(true,true,1861)==0&&Healing(true,true,690)>Healing(true,true,800));
    FAction Lever;
    for(int N=0;N<3;++N)TestFalse(TEXT("No early prism"),Lever.Contact(Sundog,true,false));
    TestTrue(TEXT("Fourth confirmed shot links"),Lever.Contact(Sundog,true,false));
    Lever.Contact(Sundog,false,false);
    TestTrue(TEXT("Miss clears hits"),Lever.Chain==0);
    for(int N=0;N<6;++N)Lever.Contact(Krait,true,N>0);
    TestTrue(TEXT("Charging sixth"),Lever.Armed);
    Lever.Sample(0,false);Lever.RequestShot(Krait,9,0,.19f);
    Lever.Sample(1,false);
    TestTrue(TEXT("Discharge only once"),Lever.RequestShot(Krait,9,0,.01f)&&Lever.Consume(Krait,1)&&!Lever.Consume(Krait,1));
    Lever.Stop();
    Lever.Sample(1,false);
    TestFalse(TEXT("Latched until neutral"),Lever.RequestShot(Chasm,2,0,.1f)||Lever.Charging);
    Lever.Sample(0,false);Lever.Sample(1,false);Lever.RequestShot(Chasm,2,0,.01f);
    Lever.Sample(.15f,false);
    TestTrue(TEXT("Hysteresis"),!Lever.RequestShot(Chasm,2,0,.27f)&&Lever.Charging);
    Lever.Sample(0,false);
    TestTrue(TEXT("One release"),Lever.RequestShot(Chasm,2,0,.28f)&&Lever.Perfect());
    Lever.Consume(Chasm,2);
    TestFalse(TEXT("No repeat"),Lever.RequestShot(Chasm,2,0,.08f));
    return !HasAnyErrors();
}
#endif

// Disposable offscreen campaign. A scripted controller fires through the same
// frame loop as a player. Fixture staging never invokes Shoot, Direct or Step.
void FluxLodestarTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    struct FChecks
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Old;
        TWeakObjectPtr<UFluxSave> Profile;
        bool Done=false,Seen[4]={};
        int32 Count=0,Shots=0,Start=0,Marks=0,Spent=0,Hits=0,BeforeFlight=0;
        float PriorHP=0;
    };
    static FChecks S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FChecks{};S.Owner=&F;}
    if(S.Done)return;
    auto& G=F.Lode;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Mark){return Previous<Mark&&F.Clock>=Mark;};
    auto During=[&](float A,float B){return F.Clock>=A&&F.Clock<B;};
    auto Button=[&](FKey Key,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](float When,FKey Key)
    {
        if(At(When))Button(Key,true);
        if(At(When+.071f))Button(Key,false);
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Title)
    {
        ++S.Count;
        if(Good){UE_LOG(LogTemp,Display,TEXT("Lodestar OK %s"),Title);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Lodestar FAILED %s at=%.3f gun=%d mag=%d fired=%d/%d/%d/%d hits=%d/%d/%d/%d flying=%d fire=%.3f reload=%.2f menu=%d"),
                Title,F.Clock,F.P->Equipped,F.Ammo,G.Fired[0],G.Fired[1],G.Fired[2],G.Fired[3],
                G.Landed[0],G.Landed[1],G.Landed[2],G.Landed[3],G.Live.Num(),F.Fire,F.Reload,int(F.Menu));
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
        UE_LOG(LogTemp,Display,TEXT("Lodestar complete %s shots=%d assertions=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Shots,S.Count);
        S.Done=true;
        FPlatformMisc::RequestExit(false);
    };
    if(F.Clock>28||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("requires synthetic offscreen trial within time budget"));Finish();return;
    }
    auto Screen=[&](double X)
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Box->SetBoxExtent(FVector(8,460,248));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocation(FVector(X,0,145));
        Box->RegisterComponent();
        S.Wall=Box;
    };
    auto Unblock=[&]()
    {
        if(S.Wall.IsValid())S.Wall->DestroyComponent();
        S.Wall.Reset();
    };
    auto Select=[&](int32 Id)
    {
        Check(F.P->Equip(Id),TEXT("owned family equips"));
        F.Equip();S.Start=F.Ammo;
    };
    auto Target=[&](int Index,FVector Where)
    {
        if(!F.Bots.IsValidIndex(Index))F.AddBot(0);
        if(!F.Bots.IsValidIndex(Index)){Check(false,TEXT("target missing"));return;}
        auto& Enemy=F.Bots[Index];
        Enemy.Stun=99;Enemy.Max=Enemy.HP=50000;
        Enemy.Prev=Enemy.Pos=Where;Enemy.Attack=90;
        F.Anim(Enemy,1.f/60.f,0);
    };
    auto ResetLane=[&]()
    {
        F.Spawn=999;F.Left=1;F.BossPending=false;
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();
        Target(0,FVector(1100,0,0));Target(1,FVector(1160,205,0));Target(2,FVector(1150,-218,0));
        Target(3,FVector(1490,211,0));
    };
    auto Aim=[&](FVector Point){PC->SetControlRotation((Point-F.Eye->GetComponentLocation()).Rotation());};
    const auto Marks=[&](int Id){return F.P->Roll(Id).TemperHits;};
    if(At(.1f))
    {
        Check(!F.Practice&&!F.Story&&!F.Proof.Active&&F.P->GunCount()>=336,TEXT("isolated full roster"));
        if(F.TrialFail){Finish();return;}
        S.Profile=F.P.Get();
        for(int Id:{272,288,304,320})F.P->Owned.AddUnique(Id);
        F.Ready=true;F.P->Equip(272);F.Sector();ResetLane();
        S.Start=F.Ammo;S.Marks=Marks(272);
    }
    for(const auto& R:G.Live)
    {
        const int I=R.Body.Model-39;
        if(I<1||I>2||S.Seen[I])continue;
        auto* Mesh=R.Body.Mesh.Get();
        Check(Mesh&&Mesh->IsRegistered()&&Mesh->GetNumSections()>=2&&R.Body.Signal.IsValid()&&
             Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("pooled nonblocking projectile with lamp and surfaces"));
        S.Seen[I]=true;
    }
    float RT=0,LT=0;
    if(During(.17f,17.f)&&!F.Menu)
    {
        Aim(FVector(1100,0,120));
        if(!During(2.f,3.8f))LT=1;
    }
    auto Shot=[&](float T){if(During(T,T+.060f))RT=1;};
    for(int J=0;J<4;++J)Shot(.52f+.26f*J);
    if(At(1.18f))
    {
        Check(G.Fired[0]==3&&G.Chain==3&&!G.Prisms,TEXT("three Sundog hits prime a split"));
        Snap(TEXT("LodeSundog"));
    }
    if(At(1.37f))
    {
        Check(G.Fired[0]==4&&G.Landed[0]==4&&G.Prisms==2&&G.Techniques[0]==1&&Marks(272)==S.Marks+1&&
            S.Start-F.Ammo==4&&F.Bots.Num()==4&&F.Bots[1].HP<F.Bots[1].Max&&F.Bots[2].HP<F.Bots[2].Max,
            TEXT("two-sided link and one temper mark"));
        Snap(TEXT("LodePrism"));
    }
    if(At(1.51f)){Select(288);S.Marks=Marks(288);}
    if(During(2.02f,2.91f))RT=1;
    Tap(2.35f,EKeys::Gamepad_Special_Right);
    Tap(2.66f,EKeys::Gamepad_Special_Right);
    if(At(3.11f))
    {
        Check(!F.Menu&&!G.Charging&&!G.Fired[1]&&F.Ammo==S.Start,TEXT("inventory invalidates held twin without spending"));
    }
    if(During(3.42f,4.01f))RT=1;
    if(At(3.985f))
    {
        Check(G.Charging&&G.InFlight()&&G.Perfect()&&F.Ammo==S.Start,TEXT("pair timed counter on both barrels"));
        Snap(TEXT("LodeChasm"));
        if(F.Bots.Num()){F.Bots[0].Stun=0;F.Bots[0].Attack=60;}
    }
    if(At(4.065f))
    {
        Check(G.Fired[1]==1&&G.Landed[1]==1&&G.Frosts==1&&G.Pairs==1&&Marks(288)==S.Marks+1&&
            G.Techniques[1]==1&&S.Start-F.Ammo==2&&F.Bots.Num()&&F.Bots[0].Stun>.45f,
            TEXT("one twin discharge freezes and awards once across eight pellets"));
        Snap(TEXT("LodeFrost"));
    }
    if(At(4.33f)){ResetLane();Check(!G.InFlight()&&S.Seen[1],TEXT("visual shard expired independently of physical damage"));}
    if(At(5.19f))Check(F.Reload<=0&&F.Ammo>=2,TEXT("cryo magazine replenished"));
    Shot(5.29f);
    if(At(5.56f))
    {
        Check(G.Fired[1]==2&&G.Pairs==1&&G.Side!=0&&S.Start-F.Ammo==1&&G.Techniques[1]==1,TEXT("tap spends single barrel"));
        Select(304);S.Marks=Marks(304);
        F.HP=.45f*F.P->MaxHP();F.SinceHit=.1f;S.PriorHP=F.HP;
    }
    Shot(6.18f);
    if(At(6.26f))Snap(TEXT("LodeSeed"));
    if(At(6.31f))
    {
        Check(G.InFlight()&&G.Live.Num()==1&&G.Fired[2]==1&&!G.Landed[2],TEXT("physical seed in flight"));
        Select(320);
    }
    if(At(6.62f))
    {
        Check(G.Landed[2]==1&&G.Live.Num()==1&&G.Live[0].Stuck&&G.Live[0].Attach.IsValid()&&
              Marks(304)==S.Marks+1&&F.P->Equipped==320,TEXT("sticky direct credit survives switch"));
        Snap(TEXT("LodeBud"));
    }
    if(At(7.08f))
    {
        Check(G.Blooms==1&&G.Restores==1&&G.Techniques[2]==1&&F.HP>S.PriorHP&&
            !G.InFlight()&&S.Seen[2]&&Marks(304)==S.Marks+1&&F.Bots.Num()>1&&F.Bots[1].HP<F.Bots[1].Max,
            TEXT("bloom awards one heal and secondary damage without another mark"));
        Snap(TEXT("LodeBloom"));
    }
    if(At(7.20f))
    {
        ResetLane();S.Start=F.Ammo;S.Marks=Marks(320);
    }
    for(int J=0;J<6;++J)Shot(7.37f+.21f*J);
    if(At(8.62f))
    {
        Check(G.Fired[3]==6&&G.Landed[3]==6&&G.Armed&&G.WindowOpen()&&G.Techniques[3]==1&&G.Arcs==0,
           TEXT("Krait sixth contact, trigger lifted, induction live"));
        Snap(TEXT("LodeKrait"));
    }
    Shot(8.71f);
    if(At(8.78f))
    {
        Check(G.Fired[3]==7&&G.Resets==1&&G.Arcs==3&&G.Techniques[3]==2&&
              Marks(320)==S.Marks+2&&S.Start-F.Ammo==7,TEXT("skill re-press arcs through three unique neighbors"));
        Snap(TEXT("LodeArc"));
    }
    if(At(9.02f))
    {
        ResetLane();Screen(967.);
        Select(304);S.Marks=Marks(304);
        F.HP=.4f*F.P->MaxHP();
    }
    Shot(9.64f);
    if(At(10.01f))
        Check(G.Live.Num()==1&&G.Live[0].Stuck&&!G.Live[0].Direct,TEXT("seed latches on world surface"));
    if(At(10.67f))
    {
        Check(G.Blooms==2&&G.Restores==1&&!G.InFlight()&&Marks(304)==S.Marks&&F.Bots.Num()&&F.Bots[0].HP==F.Bots[0].Max,
              TEXT("surface bloom cannot heal or strike through cover"));
        Unblock();
    }
    Shot(10.86f);
    if(At(11.22f))
    {
        Check(G.InFlight()&&G.Live.Num()==1,TEXT("seed exists before sector cleanup"));
        if(G.Live.Num())S.Old=G.Live[0].Body.Mesh;
        F.Sector();
        Check(!G.InFlight()&&G.Live.IsEmpty()&&G.Pool.IsEmpty()&&!S.Old.IsValid()&&F.P.Get()==S.Profile.Get(),
              TEXT("sector teardown retires active and idle components"));
    }
    Axis(EKeys::Gamepad_RightTriggerAxis,RT);
    Axis(EKeys::Gamepad_LeftTriggerAxis,LT);
    F.SavePending=false;
    if(At(11.49f))
    {
        Check(S.Shots==9,TEXT("nine optional Lodestar shots"));
        Finish();return;
    }
    if(F.TrialFail)Finish();
#endif
}
