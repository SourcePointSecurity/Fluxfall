#include "Prizewind.h"
#include "WardenCrest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrizewindGates,"Flux.Prizewind.Sequence",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPrizewindGates::RunTest(const FString&)
{
    using namespace Prizewind;
    FPress P;P.Active=true;
    P.Start(ETool::Shuttle);P.Travel(-209.99);
    TestFalse(TEXT("No short drift"),P.Done);
    P.Travel(-210.);TestTrue(TEXT("Either direction"),P.Close(true,false));
    TestFalse(TEXT("Repeated settlement"),P.Close(true,true));
    P.Start(ETool::Turnkey);P.Hit(1,false);P.Hit(1,false);P.Hit(1.15f,false);
    TestFalse(TEXT("No pellets"),P.Done);
    P.Hit(1.17f,false);TestTrue(TEXT("Spaced"),P.Done);
    TestFalse(TEXT("No late tagging bonus"),P.Close(false,true));
    TestEqual(TEXT("Only one seal"),P.Stamps,1);
    TestEqual(TEXT("Aspirational grade not granted"),Floor(999,2),10);
    return true;
}
#endif
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Campaign.h"
#include "Continuity.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace PrizewindTest
{
struct FEmpty final:FFluxStorage
{
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Data)override{Data.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{return false;}
};
enum class EStage{Start,Intro,Trigger,Hold,After,Receipt};
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    int32 Index=0,Round=0,Hits=0,Photos=0,Checked=0,Prize=0;
    bool Done=false,Photo=false;
    float Since=0;
    EStage Stage=EStage::Start;
};
static int32 Seed(int32 Wave,int32 Variant)
{
    for(int32 S=33;S<4000;S++)
    {
        Driftbound::FPlan Route;
        Route.Deal(S,Wave);
        if(FluxRun::BossOrder[Route.Warden(Driftbound::Temper)]==6&&int32(Prizewind::Deal(S,Wave,0))==Variant)return S;
    }
    return -1;
}
}
void FluxPrizewindTrial(AField& F,float Previous)
{
    using namespace PrizewindTest;
    static FRun R;
    if(Previous<=0||R.Owner.Get()!=&F){R=FRun{};R.Owner=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Flags=FCommandLine::Get();
    auto& Pact=F.BossPact;
    auto& Machine=Pact.Prize;
    auto& Press=Machine.Press;
    auto& Sc=Pact.Score;
    auto Test=[&](bool Yes,const TCHAR* Why)
    {
        ++R.Checked;
        if(!Yes)
        {
            R.Done=F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Prizewind FAIL %s scene=%d round=%d step=%d t=%.3f pos=%s stamps=%d active=%d"),
                Why,R.Index,R.Round,int(R.Stage),F.Clock,*F.GetActorLocation().ToString(),Press.Stamps,int(Press.Active));
            FPlatformMisc::RequestExit(false);
        }
        return Yes;
    };
    if(!Test(PC&&F.P&&F.Test&&F.TrialMode&&!F.Story&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.TrialFail&&
        F.Clock<95.f&&!F.SaveFail&&F.P->GetOuter()==GetTransientPackage()&&FParse::Param(Flags,TEXT("RenderOffscreen"))&&
        FParse::Param(Flags,TEXT("NoGamepad")),TEXT("requires disposable offscreen trial")))return;
    const int32 Wave=24+R.Index*12;
    const int32 Level=R.Index==0?180:R.Index==1?500:900;
    const float Age=F.Clock-R.Since;
    auto Stage=[&](EStage Value){R.Since=F.Clock;R.Stage=Value;R.Photo=false;};
    auto Photo=[&](const TCHAR* What)
    {
        if(R.Photo)return;
        R.Photo=true;++R.Photos;
        if(FParse::Param(Flags,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Prizewind%d_%d%s.png"),R.Index,R.Round,What),true,false);
    };
    if(R.Stage==EStage::Start)
    {
        if(Age<.3f||FScreenshotRequest::IsScreenshotRequested())return;
        FEmpty Bank;
        F.P=FFluxContinuity::Load(Bank);
        const int32 Seed=PrizewindTest::Seed(Wave,R.Index);
        if(!Test(F.P&&F.P->JourneyId==1&&Seed>=0,TEXT("transient expedition")))return;
        auto& P=*F.P;
        P.CampaignSeed=F.Seed=Seed;P.Wave=Wave;P.Level=Level;P.Equipped=0;P.Spec=0;P.MoonsailWave=Wave;
        P.TrekPaid=Driftbound::Hall(Wave)-1;P.PetSlot=0;
        if(!Test(Driftbound::Book(P,Driftbound::Temper,0),TEXT("sign")))return;
        P.TrekSeals=7;F.Ready=true;F.Sector();
        // Isolate the Warden. No reserve fighters may keep the room open after the knockout.
        F.Spawn=999;F.Left=0;F.Anomaly=0;F.Aim=0;F.ToastTime=0;
        if(!Test(F.HasBoss&&F.Bots.Num()==1&&F.Bots[0].Type==6&&Pact.Main&&Press.Active&&Pact.Warden&&Sc.Goal==2,TEXT("regular Warden")))return;
        R.Round=0;Stage(EStage::Intro);return;
    }
    if(R.Stage==EStage::Receipt)
    {
        if(Age<.34f)return;
        if(!Test(F.Clear&&F.P->Wave==Wave+1&&F.P->EliteRewardWave==Wave&&Pact.Paid&&Pact.Defeated&&
                 F.P->TrekPaid==Driftbound::Hall(Wave),TEXT("chapter receipt")))return;
        const int Crests=WardenCrest::Read(*F.P,FluxRelic::Core(6));
        if(!Test((Crests&54)==54&&!F.Trek.CrestReceipt.IsEmpty()&&
                 F.P->CrestThrough==F.P->TrekPaid,TEXT("contract, clean and mixed marks")))return;
        int32 Count=0;
        for(int32 I=0;I<F.P->Findings.Count;I++)
        {
            const auto* Item=F.P->Findings.At(I);
            if(Item&&Item->Source==VaultTrail::ESource::Warden)++Count;
        }
        if(!Test(Count==1,TEXT("one Warden reward after chapter")))return;
        Photo(TEXT("Receipt"));
        ++R.Index;
        if(R.Index<3){Stage(EStage::Start);return;}
        if(!Test(R.Prize==3&&R.Photos==12,TEXT("coverage")))return;
        R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Prizewind complete PASS keep=3 views=%d checks=%d"),R.Photos,R.Checked);
        FPlatformMisc::RequestExit(false);return;
    }
    if(!Test(!F.Dead&&!F.Clear&&!F.Menu&&F.Bots.Num()==1&&Age<9.f,TEXT("active")))return;
    auto& B=F.Bots[0];
    B.Pos=B.Prev=F.Nav.OnFloor(FVector(1160,0,0));B.Attack=99;B.Turn=180;
    auto Axis=[&](float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            Pact.Electric?EKeys::Gamepad_LeftY:EKeys::Gamepad_LeftX,Value,FMath::Clamp(F.Clock-Previous,.001f,.05f),1,FPlatformTime::Cycles64()));
    };
    if(R.Stage==EStage::Intro||R.Stage==EStage::Trigger)
    {
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-5,0,0));
        if(R.Stage==EStage::Intro)
        {
            if(Age>.65f&&!R.Photo){
                TArray<UProceduralMeshComponent*> Parts;
                B.Actor->GetComponents<UProceduralMeshComponent>(Parts);
                int32 Count=0;
                for(auto* Part:Parts)if(Part&&Part->ComponentHasTag(TEXT("StormPennant"))){
                    if(!Test(Part->IsRegistered()&&Part->GetNumSections()==1&&
                            !Part->IsCollisionEnabled()&&!Part->CanEverAffectNavigation(),TEXT("cosmetic pennant")))return;
                    ++Count;
                }
                if(!Test(Count==4&&Pact.Guard.Remaining(F.Age)==2,TEXT("paired pennants")))return;
                Photo(TEXT("Intro"));
            }
            if(Age<.91f||FScreenshotRequest::IsScreenshotRequested())return;
        }
        B.HP=(R.Round?.31f:.71f)*B.Max;B.Enraged=R.Round!=0;
        R.Hits=0;
        if(!Sc.Live)return;
        if(!Test(Press.InPlay&&Press.Offered==1+R.Round&&Machine.Frame.IsValid()&&Machine.Lever.IsValid()&&
            Machine.Frame->GetNumSections()==1&&Machine.Lever->GetNumSections()==1&&
            !Machine.Lever->IsCollisionEnabled()&&!Machine.Frame->CanEverAffectNavigation(),TEXT("armed")))return;
        Stage(EStage::Hold);return;
    }
    if(R.Stage==EStage::Hold)
    {
        if(!Sc.Live)
        {
            Axis(0);
            if(!Test(Press.Stamps==R.Round+1&&!Press.InPlay&&!Machine.Frame.IsValid()&&!Machine.Lever.IsValid()&&
                     Sc.Resolved==R.Round+1&&!Sc.Tagged,TEXT("stamp settled")))return;
            Stage(EStage::After);return;
        }
        if(Age>.25f)Photo(TEXT("Live"));
        if(R.Round)
        {
            if(R.Hits<3&&Age>.37f+.21f*R.Hits)
            {
                F.Damage(0,1,true);++R.Hits;
                if(R.Hits==1)F.Damage(0,1,true);
            }
        }
        else
        {
            Axis(Age>.36f&&Age<1.13f?.96f:0.f);
            if(!R.Hits&&Age>.26f&&Press.Tool==Prizewind::ETool::Turnkey)
            {
                F.Damage(0,1,false);F.Damage(0,1,false);++R.Hits;
                if(!Test(!Press.Done&&Press.Hits==1,TEXT("same burst")))return;
            }
            if(R.Hits<2&&Age>.97f){F.Damage(0,1,false);R.Hits=2;}
        }
        return;
    }
    if(Age<.45f)return;
    if(!R.Round){++R.Round;Stage(EStage::Trigger);return;}
    if(!Test(Sc.Clean()&&Sc.Cancelled==1&&Press.Stamps==2&&!Pact.Guard.Remaining(F.Age)&&Pact.Guard.Cracks>0,TEXT("two ways to earn")))return;
    F.Damage(0,B.Max*4,false,0);
    const auto* Item=F.P->Findings.At(0);
    if(!Test(F.Bots.IsEmpty()&&Pact.Paid&&!Pact.DropLine.IsEmpty()&&Pact.Grade==Prizewind::Floor(Level,2)&&Item&&
        Item->Source==VaultTrail::ESource::Warden&&Item->NewGrade>=Pact.Grade&&F.P->EliteRewardWave==Wave,TEXT("paid floor")))return;
    const auto Head=F.P->Findings.Head;const auto Wallet=F.P->Alloy;
    if(!Test(Pact.Reward(F,0)==0&&Head==F.P->Findings.Head&&Wallet==F.P->Alloy,TEXT("repeat")))return;
    ++R.Prize;Stage(EStage::Receipt);
}
#endif
