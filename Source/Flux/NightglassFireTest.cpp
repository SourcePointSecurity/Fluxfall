#include "Nightglass.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxNightglassCircuitTest,"Flux.Weapons.Nightglass",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxNightglassCircuitTest::RunTest(const FString&)
{
    using namespace Nightglass;
    FLever Trigger;
    Trigger.Sample(.4,true);Trigger.Sample(.4,false);
    TestFalse(TEXT("Closing a menu cannot discharge"),Trigger.Ready(Hailstone,5,0,.05f));
    Trigger.Sample(0,false);Trigger.Sample(.36,false);
    TestTrue(TEXT("First deliberate pull launches"),Trigger.Ready(Hailstone,5,0,.05f));
    Trigger.Consume();Trigger.Sample(.19,false);
    TestFalse(TEXT("Hysteresis does not repeat single-fire"),Trigger.Ready(Hailstone,4,0,.05f));
    Trigger.Sample(0,false);Trigger.Sample(.9,false);
    bool Duplicated=false;
    for(int J=0;J<32;++J){Duplicated|=Trigger.Ready(Shiver,3,0,.02f);Trigger.Sample(.6,false);}
    TestFalse(TEXT("Held draw never spends ammunition"),Duplicated);
    Trigger.Sample(0,false);
    TestTrue(TEXT("One release consumes up to three"),Trigger.Ready(Shiver,3,0,.02f)&&Trigger.HeldCount==3);
    TestTrue(TEXT("Fan respects magazine and thresholds"),BladesAt(Full,2)==2&&BladesAt(Second,3)==2&&BladesAt(.23f,5)==1);
    TestTrue(TEXT("Converged fan and distinct hip mode"),Spread(2,3,1)<1.&&Spread(0,3,0)<-6.);
    FPair Hands;
    TestTrue(TEXT("Right then left connects"),Hands.Fire(false)==0&&!Hands.Connect(false)&&Hands.Fire(false)==1&&Hands.Connect(true));
    TestTrue(TEXT("No free link while casting"),!Hands.Connect(false)&&Hands.Fire(true)==0&&Hands.Connect(true)&&Hands.Fire(true)==0&&!Hands.Connect(true));
    Hands.Tick(.65f);
    TestFalse(TEXT("Expired thread"),Hands.Connect(true));
    FSocketRun Circuit;
    bool Ordered=true;
    for(int J=0;J<120;++J)
    {
        bool Crown=false;
        const auto One=Circuit.Send(Crown),Two=Circuit.Send(Crown),Three=Circuit.Send(Crown);
        Circuit.Receive(Three,true);Circuit.Receive(Two,true);
        Ordered&=!Crown&&Circuit.Streak==0;
        Circuit.Receive(One,true);
        Ordered&=Circuit.Charged();
        const auto Four=Circuit.Send(Crown);
        Circuit.Receive(Four,true);
        Ordered&=Crown&&!Circuit.Streak;
        const auto Lost=Circuit.Send(Crown);
        Circuit.Reset();Circuit.Receive(Lost,true);
        Ordered&=!Circuit.Streak;
    }
    TestTrue(TEXT("Incoming order, banked crown and stale ticket rejection"),Ordered);
    TestTrue(TEXT("Only a descending ball can skip on a floor"),Skip(false,false,.86,-230)&&!Skip(true,false,.86,-1200)&&!Skip(false,false,.12,-900)&&!Skip(false,true,1,-460));
    TestTrue(TEXT("Geometric contact and ordered cutoff"),Entry(200,40000,20,195)==180&&Entry(200,40000,20,179)<0);
    return !HasAnyErrors();
}
#endif

// Disposable offscreen campaign. A scripted controller fires through the same
// frame loop as a player. Fixture staging never invokes Shoot, Direct or Step.
void FluxNightglassTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    struct FChecks
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Old;
        TWeakObjectPtr<UFluxSave> Profile;
        bool Done=false,Seen[4]={},FanSwapped=false;
        int32 Count=0,Shots=0,Start=0,Marks=0,Spent=0,Hits=0,BeforeFlight=0,SignatureStarts=0;
        float PriorHP=0,FanTime=-1;
    };
    static FChecks S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FChecks{};S.Owner=&F;}
    if(S.Done)return;
    auto& G=F.Glass;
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
        if(Good){UE_LOG(LogTemp,Display,TEXT("Nightglass OK %s"),Title);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Nightglass FAILED %s at=%.3f gun=%d mag=%d fired=%d/%d/%d/%d hits=%d/%d/%d/%d flying=%d fire=%.3f reload=%.2f menu=%d"),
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
        UE_LOG(LogTemp,Display,TEXT("Nightglass complete %s shots=%d assertions=%d"),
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
        Target(0,FVector(1110,0,0));
    };
    auto Aim=[&](FVector Point){PC->SetControlRotation((Point-F.Eye->GetComponentLocation()).Rotation());};
    const auto Marks=[&](int Id){return F.P->Roll(Id).TemperHits;};
    if(At(.1f))
    {
        Check(!F.Practice&&!F.Story&&!F.Proof.Active&&F.P->GunCount()>=272,TEXT("isolated full roster"));
        if(F.TrialFail){Finish();return;}
        S.Profile=F.P.Get();
        for(int Id:{224,236,248,260})F.P->Owned.AddUnique(Id);
        F.Ready=true;F.P->Equip(224);F.Sector();ResetLane();
        S.Start=F.Ammo;S.Marks=Marks(224);
    }
    for(const auto& R:G.Live)
    {
        const int Slot=R.Model-Nightglass::Duet;
        if(Slot<1||Slot>3||S.Seen[Slot])continue;
        auto* Part=R.Body.Shape.Get();
        Check(Part&&Part->IsRegistered()&&Part->GetNumSections()>1&&Part->IsVisible()&&R.Body.Signal.IsValid()&&
              Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("rendered projectile has lamp, finish and no gameplay collider"));
        S.Seen[Slot]=true;
    }
    float RT=0,LT=0;
    if(During(.11f,2.41f))Aim(FVector(1110,0,121));
    if(During(.40f,.49f)||During(.74f,.82f)||During(1.04f,1.12f)||During(1.36f,1.44f))RT=1;
    if(During(.57f,.96f))LT=1;
    if(At(.55f))Check(G.RightShots==1&&G.Landed[0]==1&&G.Linked()&&G.NextHand()==1,TEXT("Duet marks first right shot"));
    if(At(.82f))
    {
        Check(G.LeftShots==1&&G.LastHand()==1&&G.Techniques[0]==1&&G.Flash()>0&&Marks(224)==S.Marks+1,
              TEXT("opposite pistol and one mastery event on a pair"));
        Snap(TEXT("GlassDuet"));
    }
    Tap(1.18f,EKeys::Gamepad_LeftShoulder);
    if(At(1.46f))
    {
        Check(F.Cast>0&&G.RightShots==3&&G.LeftShots==1&&S.Start-F.Ammo==4&&G.Fired[0]==4,
              TEXT("casting occupies the left grip and does not spend a second round"));
        Snap(TEXT("GlassLeft"));
    }
    Tap(1.75f,EKeys::Gamepad_Special_Right);
    // Above the weapon edge (.22) but below the RT workshop binding (.45).
    if(During(1.91f,2.26f))RT=.37f;
    if(At(2.01f))Check(F.Menu&&!F.Workshop.Active,TEXT("shallow pressure stays in armory"));
    Tap(2.06f,EKeys::Gamepad_Special_Right);
    if(At(2.39f))
    {
        Check(!F.Menu&&G.Fired[0]==4,TEXT("armory closes on a held shallow trigger without discharge"));
        Select(236);Target(0,FVector(1400,0,0));Target(1,FVector(1460,196,0));
        S.Marks=Marks(236);
    }

    if(During(2.41f,5.34f))PC->SetControlRotation(FRotator(-12,0,0));
    if(During(2.86f,5.15f))LT=1;
    if(During(3.29f,4.44f)||During(4.67f,4.77f))RT=1;
    if(At(3.10f))
    {
        Check(G.Path.ContainsByPredicate([](const FNightglass::FGuide& Dot){return Dot.Kind==1;})&&
              G.Path.Num()<=32&&F.Aim>.8f,TEXT("ADS ballistic guide locates a playable floor skip"));
        Snap(TEXT("GlassSkipGuide"));
    }
    if(At(3.55f))
    {
        Check(G.Skips==1&&G.Live.Num()==1&&G.Live[0].Velocity.Z>0&&G.Live[0].Skipped,TEXT("live shell rebounds upward once"));
        Snap(TEXT("GlassSkip"));
    }
    if(At(4.51f))
    {
        Check(G.Fired[1]==1&&G.Landed[1]==1&&G.Techniques[1]==1&&Marks(236)==S.Marks+1&&
              G.Splashes==1&&S.Start-F.Ammo==1&&F.Bots.Num()==2&&F.Bots[1].HP<F.Bots[1].Max,
              TEXT("held trigger launches one cannonball with one direct and one radial hit"));
        if(F.Bots.Num())S.PriorHP=F.Bots[0].HP;
        Screen(1195);
    }
    if(At(5.22f))
    {
        Check(G.Fired[1]==2&&G.WorldHits>=1&&G.Landed[1]==1&&G.Splashes==1&&F.Bots.Num()&&
              F.Bots[0].HP==S.PriorHP&&!G.InFlight(),TEXT("nearby radial damage cannot leak through solid cover"));
        Unblock();
    }
    if(At(5.34f))
    {
        Select(248);Target(0,FVector(1180,0,0));S.Marks=Marks(248);
        Check(G.Live.IsEmpty()&&G.Path.IsEmpty(),TEXT("switch clears aim guide"));
    }
    if(During(5.40f,11.92f))Aim(FVector(1180,0,121));
    if((S.FanTime<0&&During(5.72f,7.23f))||During(10.39f,11.36f))LT=1;
    if(During(5.92f,6.01f)||During(6.48f,7.13f))RT=1;
    if(At(6.35f))
        Check(G.Fired[2]==1&&G.Shards==1&&G.Shatters==0&&G.Live.Num()==1&&G.Live[0].Embedded,
              TEXT("tap launches one blade with a separate embedded fuse"));
    if(At(6.85f))
        Check(G.Blades()==2&&G.Shatters==1&&S.Start-F.Ammo==1,TEXT("second blade is staged before ammunition is spent"));
    if(At(7.09f))
    {
        Check(G.Charge()==1.f&&G.Blades()==3&&G.Fired[2]==1,TEXT("full three-blade draw awaits release"));
        Snap(TEXT("GlassDraw"));
    }
    if(S.Shots==5&&G.Fired[2]==2&&During(7.12f,7.38f))
    {
        Check(G.Live.Num()==3&&G.Fired[2]==2&&S.Start-F.Ammo==4&&!G.Charging(),TEXT("fan commits on release"));
        Snap(TEXT("GlassBlades"));
        // The fan is committed. Release aim before tapping Y so LT+Y
        // remains reserved for the class signature.
        S.FanTime=F.Clock;S.SignatureStarts=F.Calling.Starts;LT=0;
    }
    if(S.FanTime>=0&&During(7.12f,7.54f))
    {
        if(At(S.FanTime+.020f))Button(EKeys::Gamepad_FaceButton_Top,true);
        if(At(S.FanTime+.055f))Button(EKeys::Gamepad_FaceButton_Top,false);
        if(!S.FanSwapped&&F.P->Equipped==260)
        {
            S.FanSwapped=true;
            Check(G.Live.Num()==3&&G.Shards==1&&G.Landed[2]==1&&G.Techniques[2]==0&&
                  F.Calling.Starts==S.SignatureStarts&&Marks(248)==S.Marks&&F.Mags.FindRef(248)==S.Start-4,
                  TEXT("neutral Y tap swaps before any fan impact and never casts a signature"));
        }
    }
    if(At(7.54f))
    {
        Check(S.FanSwapped&&F.P->Equipped==260&&G.Shards==4&&G.Landed[2]==2&&G.Techniques[2]==1&&Marks(248)==S.Marks+1&&
              Marks(260)==0&&G.Streak()==0&&F.Mags.FindRef(248)==S.Start-4,
              TEXT("old blades stay attached and credit one Shiver technique after a switch"));
    }
    if(S.Shots==6&&G.Shatters==4&&During(7.60f,8.02f))Snap(TEXT("GlassShatter"));
    if(At(7.93f))
    {
        Check(G.Shatters==4&&G.Live.IsEmpty()&&Marks(248)==S.Marks+1,TEXT("timed shatter damage does not repeat technique"));
    }
    if(At(8.04f))Select(248);
    if(During(8.54f,9.23f))RT=1;
    Tap(8.99f,EKeys::Gamepad_FaceButton_Left);
    if(At(9.28f))
    {
        Check(F.Reload>0&&!G.Charging()&&S.Start==F.Ammo&&G.Fired[2]==2,TEXT("reload cancels a draw without a phantom release"));
        Select(248);F.Swap=0;
    }
    if(During(9.49f,10.34f))RT=1;
    Tap(9.87f,EKeys::Gamepad_Special_Right);Tap(10.11f,EKeys::Gamepad_Special_Right);
    if(At(10.45f))
    {
        Check(!F.Menu&&!G.Charging()&&F.Ammo==S.Start&&G.Fired[2]==2,TEXT("menu latches a held draw until deliberate re-engagement"));
        F.Ammo=2;F.Mags.Add(248,2);
    }
    if(During(10.59f,11.24f))RT=1;
    if(At(11.18f))Check(G.Blades()==2&&G.Charge()==1.f&&F.Ammo==2,TEXT("partial magazine limits prepared blades"));
    if(At(11.88f))
        Check(G.Fired[2]==3&&G.Techniques[2]==1&&G.Shards==6&&F.Reload>0&&Marks(248)==S.Marks+1,
              TEXT("last two discharge together, auto-reload, no three-blade reward"));
    if(At(12.02f))
    {
        Select(260);
        S.Marks=Marks(260);
        Target(0,FVector(1180,0,0));Target(1,FVector(1140,225,0));Target(2,FVector(1260,-257,0));
    }
    if(During(12.13f,16.43f))Aim(FVector(1180,0,121));
    if(During(12.16f,16.28f))LT=1;
    if((During(12.59f,13.33f)&&G.Fired[3]<3)||During(13.61f,13.69f))RT=1;
    if(At(13.42f))
    {
        Check(G.Fired[3]==3&&G.Crowned()&&G.Landed[3]==3&&G.Crowns==0,TEXT("three confirmed motes arm the crown"));
        Snap(TEXT("GlassCrown"));
    }
    if(S.Shots==8&&G.Arcs==2&&During(13.65f,14.f))Snap(TEXT("GlassLattice"));
    if(At(13.87f))
    {
        Check(G.Crowns==1&&G.Fired[3]==4&&G.Arcs==2&&G.Streak()==0&&G.Techniques[3]==1&&
              F.Bots.Num()==3&&F.Bots[1].HP<F.Bots[1].Max&&F.Bots[2].HP<F.Bots[2].Max&&Marks(260)==S.Marks+1,
              TEXT("crowned primary chains to two distinct visible victims and spends one mark"));
    }
    if(At(14.12f)&&F.Bots.Num()==3)
    {
        // Keep a live directional panel held by another, un-staggered unit.
        F.Bots[1].Stun=0;F.Bots[1].Attack=25;
        auto& Panel=F.Squad.Panel;
        Panel.Owner=F.Bots[1].Actor;Panel.Ward=F.Bots[0].Actor;
        Panel.Normal=-FVector::ForwardVector;Panel.Right=FVector::RightVector;
        Panel.Life=2.f;Panel.HP=Panel.Max=20000;
        S.PriorHP=F.Bots[0].HP;
    }
    if(During(14.24f,14.34f))RT=1;
    if(At(14.67f))
    {
        Check(G.Deflections==1&&G.Landed[3]==4&&F.Bots.Num()==3&&F.Bots[0].HP==S.PriorHP&&
              G.Streak()==0&&F.Squad.Panel.HP<F.Squad.Panel.Max,TEXT("forward Prism panel intercepts the mote before the ward"));
        F.Squad.Reset();
        Target(1,FVector(1140,225,0));
    }
    if((During(14.94f,15.48f)&&G.Fired[3]<7)||During(15.78f,15.87f))RT=1;
    if(At(15.59f))
    {
        Check(G.Streak()==2&&G.Landed[3]==6,TEXT("two motes rebuilding streak"));Screen(700);
    }
    if(At(16.17f))
    {
        Check(G.Streak()==0&&!G.Crowned()&&G.Arcs==2&&G.Fired[3]==8,TEXT("wall impact breaks streak instead of crowning a miss"));
        Unblock();Check(S.Seen[1]&&S.Seen[2]&&S.Seen[3],TEXT("all three projectile assets visible in flight"));
    }
    if(At(16.40f))
    {
        F.Proof.Enter(F,false);
        F.P->Equip(248);
        F.Proof.Setup.Distance=0;
        F.Proof.Restart(F);
        Check(F.Proof.Active&&F.Practice&&F.P.Get()!=S.Profile.Get()&&F.P->Equipped==248&&
              !G.InFlight()&&G.Fired[2]==0&&G.Pool.IsEmpty(),TEXT("campaign to 6 m Proofroom removes live geometry and held state"));
        S.Marks=Marks(248);
    }
    if(During(16.51f,19.47f))
    {
        if(F.Bots.Num())Aim(F.Bots[0].At(121));
        LT=1;
    }
    if(During(17.03f,17.65f)||During(18.52f,19.11f))RT=1;
    if(At(17.52f))
        Check(F.Proof.Current.Started&&F.Proof.Current.Elapsed>.28&&!F.Proof.Current.Shots&&G.Charging(),
              TEXT("Proofroom timer includes charge without claiming unreleased shots"));
    if(At(18.32f))
    {
        const auto& Score=F.Proof.Current;
        Check(Score.Hits==1&&Score.Shots==1&&Score.Damage>0&&G.Shards==3&&G.Shatters==3&&
              Marks(248)==S.Marks,TEXT("one measured shot, three direct and three delayed contacts, no practice mastery"));
        Snap(TEXT("GlassProof"));
    }
    if(At(19.36f))
    {
        if(G.Live.Num())S.Old=G.Live[0].Body.Shape;
        Check(S.Old.IsValid()&&G.Shatters==3&&G.Shards==6,TEXT("embedded blades present before range reset"));
        F.Proof.Restart(F);
        Check(!S.Old.IsValid()&&G.Live.IsEmpty()&&G.Pool.IsEmpty()&&!G.Charging()&&!F.Proof.Current.Started,
              TEXT("fresh lane drops old shot bodies, fuses and score"));
    }
    if(At(19.61f))
    {
        F.Proof.Leave(F);
        Check(!F.Practice&&F.P.Get()==S.Profile.Get()&&Marks(248)==S.Marks,TEXT("range departure restores original profile"));
        F.EnterGauntlet();
        Check(F.Practice&&F.Story.Get()==S.Profile.Get()&&F.P.Get()!=S.Profile.Get(),TEXT("gauntlet owns an isolated loan profile"));
        for(int K=0;K<UFluxSave::SchoolCount;++K)
            Check(F.P->TomeGrade(K)==3,TEXT("every loaned spell has its Legendary tome"));
        F.Menu=F.Tree=false;F.HasBoss=false;
        for(auto& Enemy:F.Bots)if(Enemy.Actor)Enemy.Actor->Destroy();
        F.Bots.Reset();ResetLane();Select(224);S.Marks=Marks(224);
    }
    if(During(19.71f,21.25f)){Aim(FVector(1110,0,121));LT=1;}
    if(During(20.28f,20.91f))RT=1;
    if(At(21.12f))
    {
        Check(G.Techniques[0]>0&&Marks(224)==S.Marks,TEXT("paired Gauntlet attacks never train a weapon"));
        F.ReturnHome();F.Ready=true;Select(224);
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Enemy:F.Bots)if(Enemy.Actor)Enemy.Actor->Destroy();
        F.Bots.Reset();
        Check(!F.Menu&&!F.Practice&&F.P.Get()==S.Profile.Get(),TEXT("story profile restored after gauntlet"));
    }
    if(F.TrialMode && F.Clock>=22.f && F.Clock<24.40f)
    {
        constexpr int32 PairId=224;
        auto& Profile=*F.P;
        if(At(22.04f))
        {
            Check(!F.Menu&&!F.Practice&&!F.Proof.Active&&Profile.Equipped==PairId&&Profile.Owned.Contains(PairId),
                  TEXT("Glassworks campaign armory ready"));
            Profile.Spec=2;
            Profile.Alloy=485;
            Profile.Rolls[PairId].TemperHits=359;
            Profile.Rolls[PairId].Refract=false;
            Profile.GunXP[PairId]=FMath::Max(180,Profile.GunXP[PairId]);
        }
        auto PulseKey=[&](float When,FKey Key)
        {
            if(At(When))Button(Key,true);
            if(At(When+.07f))Button(Key,false);
        };
        PulseKey(22.14f,EKeys::Gamepad_Special_Right);
        PulseKey(22.33f,EKeys::Gamepad_LeftThumbstick);
        PulseKey(22.53f,EKeys::Gamepad_FaceButton_Top);
        if(At(22.70f))
        {
            Check(F.Menu&&F.ForgeRow==0&&Profile.Owned.IsValidIndex(F.Cursor)&&Profile.Owned[F.Cursor]==PairId&&
                  !Profile.Roll(PairId).Refract&&Profile.Spec==2,TEXT("359 hits cannot toggle or change specialization"));
            Profile.Rolls[PairId].TemperHits=360;
        }
        PulseKey(22.77f,EKeys::Gamepad_FaceButton_Top);
        PulseKey(22.77f,EKeys::Gamepad_DPad_Right);
        if(At(22.93f))Check(F.ForgeRow==0&&!Profile.Roll(PairId).Refract,TEXT("Simultaneous move cancels Temper toggle"));
        PulseKey(23.00f,EKeys::Gamepad_FaceButton_Top);
        if(At(23.20f))
        {
            Check(F.Menu&&F.ForgeRow==0&&Profile.Offense().Refract&&Profile.Spec==2&&Profile.Alloy==485,
                  TEXT("Controller selects spell time without changing build or Alloy"));
            Snap(TEXT("GlassForge"));
        }
        PulseKey(23.39f,EKeys::C);
        if(At(23.57f))Check(!Profile.Offense().Refract&&Profile.Spec==2&&Profile.Alloy==485,
                            TEXT("Keyboard restores mana mode for free"));
        PulseKey(23.75f,EKeys::Gamepad_FaceButton_Right);
        if(At(23.90f))Check(F.Menu&&F.ForgeRow<0,TEXT("Forge returns to armory"));
        PulseKey(24.02f,EKeys::Tab);
        if(At(24.24f))Check(!F.Menu&&F.ForgeRow<0&&Profile.Equipped==PairId,TEXT("Armory returns to same weapon"));
    }
    Axis(EKeys::Gamepad_RightTriggerAxis,RT);
    Axis(EKeys::Gamepad_LeftTriggerAxis,LT);
    F.SavePending=false;
    if(At(24.52f))
    {
        Check(S.Shots==11,TEXT("eleven gameplay and UI captures"));
        Finish();return;
    }
    if(F.TrialFail)Finish();
#endif
}
