#include "Field.h"
#include "CausewayRules.h"
#include "SummitPlan.h"
#include "SummitCombat.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace SummitFightReview
{
// Play a real pair from the warden's attack order with the first
// half interrupted. The Weaver's low-threat twin is late in its phrase.
constexpr int BeforeMajor(int Zone,int Tier)
{
    for(int I=0;I<7;++I)
        if(SummitDuel::Crest(Zone,I,2,Tier)==3&&SummitDuel::Crest(Zone,I+1,2,Tier)==4)return I;
    return -1;
}
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "PolarGallery.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummitDuelTest,"Flux.Summit.Duel",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSummitDuelTest::RunTest(const FString&)
{
    using namespace SummitDuel;
    // Exercise the same lookup as the gallery runners against the real
    // campaign selector. A studio fixture must never land in a boss court.
    for(int Seed:{1,19,70,129,208,445,620,757,2041,5011})
    {
        for(int Card=0;Card<Breakshore::Count;++Card)
        {
            const int Wave=PolarGallery::Sector(Seed,Card);
            if(Wave<=0||FluxRun::SummitSlot(Seed,Wave)!=INDEX_NONE||
               Breakshore::Card(uint32(Seed)+uint32(Wave)*7919u,Wave)!=Card)
                return TestTrue(TEXT("Find a playable sector for every gallery view"),false);
        }
    }
    for(int Seed=1;Seed<=100;++Seed)
    {
        int PreviousWarden=0,Seen=0,N=0;
        for(int Wave=1;Wave<=1616;++Wave)
        {
            const int Warden=FluxRun::FieldWarden(Seed,Wave);
            if(Wave<=16&&Warden!=FluxRun::Encounter(Seed,Wave))return TestTrue(TEXT("Opening deck changed"),false);
            if(PreviousWarden==Warden)return TestTrue(TEXT("Immediate repeat"),false);
            PreviousWarden=Warden;
            if(Boss(Warden))
            {
                if(FluxRun::NextBoss(Seed,Wave)!=Wave||Chapter(Wave)!=N++)
                    return TestTrue(TEXT("Arena replaced a district final or repeated a chapter"),false);
                Seen|=1<<(Warden-First);
                if(N%3==0)
                {
                    if(Seen!=7)return TestTrue(TEXT("Incomplete rotation"),false);
                    Seen=0;
                }
            }
            else if(Warden!=FluxRun::Encounter(Seed,Wave))return TestTrue(TEXT("Shifted original seed"),false);
        }
        if(N!=100)return TestTrue(TEXT("Missing rotation"),false);
    }
    for(int Zone=0;Zone<3;++Zone)for(int Tier=0;Tier<3;++Tier)
    {
        const int Pair=SummitFightReview::BeforeMajor(Zone,Tier);
        if(!TestTrue(TEXT("Last phase has twin into special"),Pair>=0))return false;
        FClock Attacks;Attacks.Start(Zone,Tier);Attacks.Stage=2;Attacks.Turn=Pair;
        int Sequence=0;
        for(int Frame=0;Frame<1200&&Sequence<3;++Frame)
        {
            const int Event=Attacks.Step(1.f/60.f,true);
            if(Event==Raise&&Sequence==0)
            {
                if(!TestTrue(TEXT("Twin loses exactly one side"),Attacks.Lit()==3&&Attacks.Cut(1)&&Attacks.Lit()==2))return false;
                ++Sequence;
            }
            else if(Event==Release)
            {
                if(!TestTrue(TEXT("One live port before the major attack"),Attacks.Strikes==Sequence&&
                    ((Sequence==1&&Attacks.Live()==2&&Attacks.Move==3)||(Sequence==2&&Attacks.Danger()&&Attacks.Live()==3))))return false;
                ++Sequence;
            }
        }
        TestEqual(TEXT("Full warden phrase"),Sequence,3);
        FClock Clock;Clock.Start(Zone,Tier);
        for(int Frame=0;Frame<600;++Frame)Clock.Step(1.f/60.f,false);
        TestTrue(TEXT("Cover prevents new charge"),Clock.Play==EPlay::Roam&&!Clock.Lit()&&!Clock.Strikes);
        for(int Frame=0;Frame<120&&!Clock.Lit();++Frame)Clock.Step(1.f/60.f,true);
        const int Slot=Clock.Lit();
        TestTrue(TEXT("Socket is directed and single-use"),Slot>=1&&Slot<=2&&!Clock.Cut(3-Slot)&&Clock.Cut(Slot)&&
            Clock.Open()>2.f&&!Clock.Cut(Slot)&&Clock.Stops==1);
        TestTrue(TEXT("Change cancels the previous window"),Clock.Change(67,100)&&!Clock.Open()&&!Clock.Lit()&&
            Clock.Play==EPlay::Shift&&!Clock.Change(53,100)&&Clock.Change(30,100)&&Clock.Stage==2);
        TestTrue(TEXT("Large hits land on health thresholds"),Damage(100.f,100.f,400.f)==32.f&&Damage(68.f,100.f,400.f)==35.f&&Damage(8.f,100.f,400.f)==8.f);
    }
    return !HasAnyErrors();
}
#endif

#if !UE_BUILD_SHIPPING
namespace SummitFightReview
{
struct FSheet
{
    int Zone=0,State=0,Views=0,Checks=0,Ammo=0,Expected=0;
    float Start=0,Before=0;
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Prior;
    TWeakObjectPtr<UProceduralMeshComponent> Part;
    bool Done=false;
};
}
#endif

void FluxSummitDuel(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace SummitFightReview;
    using SummitDuel::EPlay;
    static FSheet T;
    if(!F.Test||!F.TrialMode||!F.P)return;
    if(Previous<=0||T.Owner.Get()!=&F){T=FSheet{};T.Owner=&F;}
    if(T.Done)return;
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const float Time=F.Clock;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto& P=*F.P;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));};
    auto Test=[&](bool Good,const TCHAR* What)
    {
        ++T.Checks;
        if(Good)return;
        UE_LOG(LogTemp,Error,TEXT("SummitDuel FAILED %s zone %d step %d time %.3f"),What,T.Zone,T.State,Time);
        F.TrialFail=true;
    };
    auto Finish=[&]()
    {
        T.Done=true;
        UE_LOG(LogTemp,Display,TEXT("SummitDuel complete %s zones=%d views=%d checks=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Zone,T.Views,T.Checks);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](const TCHAR* Label)
    {
        if(Gallery)
        {
            const FString Stem=FString::Printf(TEXT("Duel%d%s.png"),T.Zone,Label);
            Test(!FScreenshotRequest::IsScreenshotRequested(),TEXT("prior frame complete"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Stem,false,false);
        }
        ++T.Views;
    };
    if(Time<.15f)return;
    if(F.Dead||F.Practice||P.JourneyId!=0||F.Proof.Active||Time>64||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        Test(false,TEXT("isolated campaign and fixture lifetime"));
    if(F.TrialFail){Finish();return;}
    auto Go=[&](int K){T.Start=Time;T.State=K;};
    const float Since=Time-T.Start;
    F.SavePending=false;
    if(!T.State)
    {
        Axis(EKeys::Gamepad_LeftTriggerAxis,false);
        Axis(EKeys::Gamepad_RightTriggerAxis,false);
        const int Kind=33+T.Zone;
        int Wave=0;
        F.Seed=P.CampaignSeed=757;
        for(int W=24;W<=64;++W)if(FluxRun::SummitSlot(F.Seed,W)==Kind){Wave=W;break;}
        if(!Wave){Test(false,TEXT("seeded selection"));Finish();return;}
        P.Wave=Wave;P.CacheWave=Wave;P.CacheMask=5;P.SummitRosterWave=0;
        P.StormRosterWave=P.DriftWave=P.CarillonRosterWave=P.RootwakeRosterWave=Wave;
        F.Ready=true;
        F.Sector();
        Test(F.BossType==FluxRun::Encounter(F.Seed,Wave)&&!SummitDuel::Boss(F.BossType)&&P.CacheMask==5,
            TEXT("restore pre-expansion checkpoint"));
        P.CacheWave=0;P.CacheMask=0;
        F.Sector();P.CacheMask=5;F.Sector();
        Test(P.SummitRosterWave==Wave&&P.CacheMask==5&&F.HasBoss&&F.BossType==Kind&&
            F.Bots.Num()==1&&F.Bots[0].Type==Kind&&F.Bots[0].CrownFight&&SummitVisual::Bound(F.Bots[0])&&
            SummitPlan::Venue(F.GetWorld())==3+T.Zone,TEXT("new encounter and deterministic retry"));
        if(F.TrialFail){Finish();return;}
        auto& B=F.Bots[0];
        const auto& Rig=*B.CrownRig;
        // Vertex paint batches by lamp channel. The diagnostic fallback
        // instead has one section per authored swatch on each moving piece.
        constexpr int Parts[]={27,25,29},Tris[]={25524,30728,19568};
        constexpr int Painted[]={33,31,35},Plain[]={152,135,156};
        const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
        UE_LOG(LogTemp,Display,TEXT("SummitDuel rig=%d parts=%d sections=%d triangles=%d basic=%d"),
            T.Zone,Rig.Pieces,Rig.Sections,Rig.Triangles,int(Basic));
        Test(B.CrownFight->Arena&&Rig.Pieces==Parts[T.Zone]&&Rig.Sections==(Basic?Plain:Painted)[T.Zone]&&
            Rig.Triangles==Tris[T.Zone],TEXT("complete mesh budget"));
        for(int I=0;I<Rig.Pieces;++I)Test(IsValid(Rig.Part[I])&&Rig.Part[I]->IsRegistered()&&
            Rig.Part[I]->GetNumSections()>0&&!Rig.Part[I]->IsCollisionEnabled(),TEXT("rig attachment without extra collision"));
        T.Prior=B.Actor;T.Part=Rig.Part[0];
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Item:F.Supplies)if(Item.Actor)Item.Actor->Destroy();
        F.Supplies.Reset();
        P.Owned.AddUnique(0);P.GunXP[0]=0;P.Rolls[0]=FFluxRoll{};P.Equip(0);F.Equip();
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(B.Pos-FVector(1270,0,-98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        F.Swap=F.Kick=0;F.Evade=99;F.BlockTrigger=false;F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
        Go(1);
        return;
    }
    if(T.State==14)
    {
        if(Since<.25f)return;
        ++T.Zone;
        if(T.Zone<3){Go(0);return;}
        F.Sector();
        Test(!T.Prior.IsValid()&&!T.Part.IsValid()&&T.Views==24,TEXT("final release and gallery"));
        Finish();return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].CrownFight){Test(false,TEXT("isolated warden"));Finish();return;}
    auto& B=F.Bots[0];
    auto& Fight=*B.CrownFight;
    auto& S=Fight.Beat;
    auto Look=[&](FVector Spot){PC->SetControlRotation((Spot-F.Eye->GetComponentLocation()).Rotation());};
    Look(SummitCombat::Aim(B));
    bool Zoom=false,Fire=false;
    if(T.State==1&&Since>.6f)
    {
        Test(S.Play==EPlay::Entry&&B.CrownPhase==0&&!B.CrownOpen,TEXT("arrival"));
        Snap(TEXT("Arrival"));Go(2);
    }
    else if(T.State==2&&S.Lit()&&S.U()>.19f)
    {
        T.Expected=S.Lit();T.Before=B.HP;T.Ammo=F.Ammo;
        const auto Target=Wildhunt::Sample(B,T.Expected);
        Test(Target.Critical&&!Wildhunt::Sample(B,3-T.Expected).Critical&&!SummitCombat::Cut(F,B,3-T.Expected),
            TEXT("only the indicated socket interrupts"));
        Snap(TEXT("Mark"));Go(3);
    }
    else if(T.State==3)
    {
        Zoom=true;
        Fire=Since>.23f&&Since<.56f&&!S.Stops;
        if(S.Stops&&Since>.37f)
        {
            Test(B.HP<T.Before&&F.Ammo<T.Ammo&&B.CrownOpen>1.4f&&S.Cracks==1&&Wildhunt::Sample(B,0).Critical,
                TEXT("controller shot interrupts the charge"));
            Snap(TEXT("Break"));Go(4);
        }
        else if(Since>1.15f)Test(false,TEXT("controller did not reach live socket"));
    }
    else if(T.State==4&&Since>.48f)
    {
        const float Max=B.Max;
        F.Damage(0,Max*3);
        Test(FMath::IsNearlyEqual(B.HP,Max*.68f,.04f)&&B.CrownPhase==1&&!B.CrownOpen&&!S.Lit(),TEXT("phase one gate"));
        Go(5);
    }
    else if(T.State==5&&S.Play==EPlay::Shift&&S.U()>.32f)
    {
        Snap(TEXT("Shift"));Go(6);
    }
    else if(T.State==6&&S.Play==EPlay::Roam)
    {
        Test(FVector::DistSquared2D(B.Pos,SummitPlan::Center(T.Zone))<=2100.*2100.,TEXT("body in court"));
        const float Max=B.Max;F.Damage(0,Max*2);
        Test(FMath::IsNearlyEqual(B.HP,Max*.33f,.04f)&&S.Stage==2&&S.Changes==2,TEXT("phase two gate"));
        Go(7);
    }
    else if(T.State==7&&S.Play==EPlay::Roam)
    {
        const FVector Heading=(B.Pos-SummitPlan::Center(T.Zone)).GetSafeNormal2D();
        F.SetActorLocation(B.Pos-Heading*1430.+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        const int Index=SummitFightReview::BeforeMajor(S.Zone,S.Level);
        if(Index<0){Test(false,TEXT("no paired attack"));return;}
        S.Turn=Index;F.Nav.Update(F.GetActorLocation());Go(8);
    }
    else if(T.State==8&&S.Lit()==3&&S.Move==3&&S.U()>.49f)
    {
        Test(SummitCombat::Cut(F,B,1)&&!SummitCombat::Cut(F,B,1)&&S.Lit()==2,TEXT("single flank interrupted"));
        Snap(TEXT("Partial"));Go(9);
    }
    else if(T.State==9&&S.Live()==2)
    {
        Test(S.Strikes==1&&!F.Bolts.IsEmpty(),TEXT("unbroken side still fires"));Go(10);
    }
    else if(T.State==10&&S.Move==4&&S.Lit()&&S.U()>.64f)
    {
        Test(S.Lit()==3&&B.CrownTell==4&&!B.CrownBroken,TEXT("major attack warning"));
        Snap(TEXT("Warning"));Go(11);
    }
    else if(T.State==11&&S.Danger()&&S.U()>.25f)
    {
        Test(!Fight.Hit&&S.Strikes==2,TEXT("evade suppresses damage"));
        Snap(TEXT("Surge"));Go(12);
    }
    else if(T.State==12&&S.Open()>0&&S.U()>.16f)
    {
        Test(!S.CutOpen&&S.Stops==1&&S.Strikes==2&&B.CrownTell==5&&S.Open()>0,TEXT("recovery window"));
        Snap(TEXT("Core"));Go(13);
    }
    else if(T.State==13&&Since>.20f)
    {
        F.Damage(0,B.Max*2);
        Test(F.Bots.IsEmpty(),TEXT("defeat and release"));
        Go(14);
    }
    Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom);
    Axis(EKeys::Gamepad_RightTriggerAxis,Fire);
#endif
}
