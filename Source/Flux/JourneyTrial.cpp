#include "JourneyHub.h"
#include "Field.h"
#include "Continuity.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
namespace JourneyCases
{
    struct FMemorySlot final : FFluxStorage
    {
        int32 Id=0,Reads=0,Writes=0;
        TArray<uint8> Copies[2];
        int32 Journey() const override {return Id;}
        EFluxRead Read(int32 Index,TArray<uint8>& Out) override
        {
            ++Reads;Out=Copies[Index];
            return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        bool Write(int32 Index,const TArray<uint8>& In) override
        {
            ++Writes;Copies[Index]=In;return true;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxJourneyTest,"Flux.Journey.SeparateProfiles",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxJourneyTest::RunTest(const FString&)
{
    using namespace FluxJourney;
    using namespace JourneyCases;
    FPicker Selector;
    Selector.Begin(-7);
    TestTrue(TEXT("Default to campaign"),Selector.Selected==Campaign);
    TestTrue(TEXT("Left wrap"),Selector.Shift(true,false)&&Selector.Selected==Outlands);
    TestTrue(TEXT("Opposing controls"),!Selector.Shift(true,true)&&Selector.Selected==Outlands);
    TestTrue(TEXT("Right wrap"),Selector.Shift(false,true)&&Selector.Selected==Campaign);
    TestTrue(TEXT("Failure guard"),!CanChange(false,true,false,false));
    TestTrue(TEXT("Leave protected campaign"),CanChange(false,true,true,false));
    TestFalse(TEXT("No foreign overwrite"),CanChange(false,false,false,true));
    FMemorySlot Sessions[Count];
    UFluxSave* Drafts[Count]{};
    for(int Index=0;Index<Count;++Index)
    {
        auto& Storage=Sessions[Index];
        Storage.Id=Index;
        auto* P=FFluxContinuity::Load(Storage);
        if(!P||P->ReadOnly()||P->JourneyId!=Index||P->SaveRevision()!=0||Storage.Writes)
            return TestTrue(TEXT("Clean preview"),false);
        Drafts[Index]=P;
        P->CampaignSeed=901+Index;P->Hero=Index;P->Alloy=800+Index;
        P->Wave=Index+1;
        if(!FFluxContinuity::Store(*P,Storage))return TestTrue(TEXT("First checkpoint"),false);
        P->Alloy+=20;
        if(!FFluxContinuity::Store(*P,Storage))return TestTrue(TEXT("Second checkpoint"),false);
    }
    for(int Index=0;Index<Count;++Index)
    {
        auto& Storage=Sessions[Index];
        auto* Restore=FFluxContinuity::Load(Storage);
        if(Restore->JourneyId!=Index||Restore->CampaignSeed!=901+Index||Restore->Alloy!=820+Index||
           Restore->Wave!=Index+1||Restore->Hero!=Index||Restore->SaveRevision()!=2||Restore->ReadOnly())
            return TestTrue(TEXT("Correct mode after switching"),false);
        FMemorySlot Torn;
        Torn.Id=Index;Torn.Copies[1]=Storage.Copies[1];Torn.Copies[0]=Storage.Copies[0];
        Torn.Copies[0].SetNum(17);
        auto* Backup=FFluxContinuity::Load(Torn);
        if(Backup->JourneyId!=Index||Backup->Alloy!=800+Index||Backup->SaveRevision()!=1||
           !Backup->Recovered()||!FFluxContinuity::Store(*Backup,Torn))
            return TestTrue(TEXT("Independent repair from the previous checkpoint"),false);
        for(int Other=0;Other<Count;++Other)if(Other!=Index)
        {
            TestFalse(TEXT("No cross-store"),FFluxContinuity::Store(*Drafts[Other],Storage));
            FMemorySlot Foreign;
            Foreign.Id=Index;
            Foreign.Copies[0]=Sessions[Other].Copies[0];
            Foreign.Copies[1]=Sessions[Index].Copies[1];
            auto* Copied=FFluxContinuity::Load(Foreign);
            if(!Copied->ReadOnly()||FFluxContinuity::Store(*Copied,Foreign)||Foreign.Writes||
               Copied->JourneyId!=Index||Copied->CampaignSeed!=901+Index)
                return TestTrue(TEXT("Protect a valid foreign file"),false);
        }
        Restore->JourneyId=(Index+1)%Count;
        if(FFluxContinuity::Store(*Restore,Storage)||Storage.Writes!=2)
            return TestTrue(TEXT("Mode identity bound to storage"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxJourneyTrial(AField& F,float Before)
{
    using namespace FluxJourney;
    auto* PC=Cast<APlayerController>(F.GetController());
    const float Now=F.Clock;
    auto Error=[&](const TCHAR* Reason)
    {
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Journey FAIL %s t=%.3f"),Reason,Now);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!F.Test||!F.TrialMode||F.Automation||F.Practice||!F.P||Now>=12.f||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))){Error(TEXT("offscreen test profile required"));return;}
    struct FStory
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> CampaignFile,SwarmFile;
        int32 Views=0,StartingSeed=0,StartingHero=0,StartingAlloy=0;
        bool Returned=false;
    };
    static FStory S;
    if(S.Owner.Get()!=&F)
    {
        S=FStory{};S.Owner=&F;
        S.CampaignFile=F.P.Get();S.StartingHero=F.P->Hero;
        S.StartingSeed=F.P->CampaignSeed;S.StartingAlloy=F.P->Alloy;
    }
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Tap=[&](float At){return Before<At&&Now>=At;};
    auto Key=[&](float At,FKey K)
    {
        if(Tap(At)||Tap(At+.078f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,
            Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Label)
    {
        if(!Good){Error(Label);return;}
        ++S.Views;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                (FString(TEXT("Journey"))+Label+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Journey %s PASS mode=%d selector=%d deck=%d"),
            Label,F.P->JourneyId,F.Journey.Screen.Selected,F.Deck.Selected);
    };
    const auto& Hub=F.Journey.Screen;
    if(Tap(.23f))Check(F.Deck.Visible&&!F.Ready&&F.P->JourneyId==Campaign,TEXT("Title"));
    Key(.34f,EKeys::Gamepad_DPad_Up);
    if(Tap(.68f))Check(Hub.Open&&Hub.Selected==Campaign&&F.JourneyFiles.Num()==Count&&
        F.JourneyFiles[1]&&!F.JourneyFiles[1]->CampaignSeed,TEXT("Campaign"));
    Key(.78f,EKeys::Gamepad_DPad_Right);
    if(Tap(.99f))Check(Hub.Open&&Hub.Selected==Expedition&&F.P.Get()==S.CampaignFile.Get(),TEXT("Expedition"));
    // A squeeze across dismissal must not deploy a character.
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Now>1.03f&&Now<1.49f?.83f:0.f,
        Now-Before,1,FPlatformTime::Cycles64()));
    Key(1.14f,EKeys::Gamepad_FaceButton_Right);
    if(Tap(1.40f))Check(!Hub.Open&&!F.Ready&&!F.ConfirmQuit&&F.P.Get()==S.CampaignFile.Get(),TEXT("Fence"));
    Key(1.55f,EKeys::M);Key(1.68f,EKeys::Left);
    if(Tap(1.79f))Check(Hub.Open&&Hub.Selected==Outlands&&!F.JourneyFiles[4]->CampaignSeed,TEXT("Outlands"));
    Key(1.83f,EKeys::Left);
    if(Tap(1.94f))Check(Hub.Open&&Hub.Selected==Lifeline&&!F.JourneyFiles[3]->CampaignSeed,TEXT("Lifeline"));
    Key(1.98f,EKeys::Left);
    if(Tap(2.13f))Check(Hub.Open&&Hub.Selected==Swarm&&!F.JourneyFiles[2]->CampaignSeed,TEXT("Swarm"));
    Key(2.22f,EKeys::SpaceBar);
    if(Tap(2.55f))
    {
        S.SwarmFile=F.P.Get();
        Check(!Hub.Open&&!F.Ready&&F.P->JourneyId==Swarm&&F.Deck.Visible&&
            F.P->CampaignSeed!=S.StartingSeed&&F.P->Owned.Num()==2,TEXT("SwarmCrew"));
    }
    Key(2.70f,EKeys::Gamepad_RightShoulder);
    Key(2.96f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(3.51f))Check(F.Ready&&!F.Menu&&!F.Practice&&F.P->Hero==1&&F.P->JourneyId==Swarm,
                        TEXT("Drop"));
    if(Tap(3.8f))
    {
        F.P->Alloy=417;
        F.ReturnHome();
        S.Returned=true;
    }
    Key(4.28f,EKeys::M);Key(4.54f,EKeys::Left);
    if(Tap(4.83f))Check(Hub.Open&&Hub.Selected==Expedition&&F.JourneyFiles[Swarm]->Alloy==417&&
        F.JourneyFiles[Swarm]->Hero==1,TEXT("Recall"));
    Key(4.94f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(5.33f))Check(!Hub.Open&&!F.Ready&&F.P->JourneyId==Expedition&&F.Deck.Visible&&
        F.P->Alloy!=417&&F.P->Wave==1,TEXT("TrekCrew"));
    Key(5.50f,EKeys::Gamepad_DPad_Up);
    Key(5.77f,EKeys::Gamepad_DPad_Right);
    Key(6.01f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(6.36f))Check(!Hub.Open&&!F.Ready&&F.P.Get()==S.SwarmFile.Get()&&F.P->Alloy==417&&
        F.Deck.Selected==1,TEXT("Restored"));
    Key(6.60f,EKeys::M);Key(6.82f,EKeys::Right);Key(7.06f,EKeys::SpaceBar);
    if(Tap(7.47f))Check(!Hub.Open&&!F.Ready&&F.P->JourneyId==Lifeline&&F.Deck.Visible&&
        F.P->Wave==1&&F.P->LifelineFreight==0,TEXT("LifelineCrew"));
    Key(7.69f,EKeys::M);Key(7.93f,EKeys::Right);Key(8.17f,EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(8.57f))Check(!Hub.Open&&!F.Ready&&F.P->JourneyId==Outlands&&F.Deck.Visible&&
        F.P->Wave==1&&F.P->OutlandsSite==12,TEXT("OutlandsCrew"));
    Key(8.84f,EKeys::M);Key(9.08f,EKeys::Right);Key(9.31f,EKeys::SpaceBar);
    if(Tap(9.72f))
    {
        Check(!Hub.Open&&!F.Ready&&F.P.Get()==S.CampaignFile.Get()&&F.Deck.Selected==S.StartingHero&&
            F.P->CampaignSeed==S.StartingSeed&&F.P->Alloy==S.StartingAlloy,TEXT("Home"));
        if(F.TrialFail||!S.Returned||S.Views!=15){Error(TEXT("incomplete mode coverage"));return;}
        UE_LOG(LogTemp,Display,TEXT("Journey complete PASS modes=5 views=%d"),S.Views);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
