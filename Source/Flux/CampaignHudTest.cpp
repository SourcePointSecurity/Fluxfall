#include "OutputCabinet.h"
#include "Field.h"
#include "HudLayout.h"
#include "ScopeMap.h"
#include "ScopeGoals.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCampaignHudTest,"Flux.Launch.CombatHUD",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCampaignHudTest::RunTest(const FString&)
{
    TestEqual(TEXT("Scope geometry, headings and stacked alerts"),ScopeMap::Check(),0);
    TestEqual(TEXT("Live mission and route priority"),ScopeGoals::Check(),0);
    using namespace OutputDesk;
    FBoard Board;
    Board.Applied.Compact=-1;
    Board.Open();
    TestEqual(TEXT("Legacy or invalid preference is Full"),Board.Applied.Compact,0);
    FKeys Switch;
    Switch.Layout=Switch.Accept=true;
    TestTrue(TEXT("Toggle does not apply or move selection"),Board.Step(Switch,0)==EAction::None&&
        Board.Active&&Board.Row==0&&Board.Changed()&&Board.Draft.Compact==1&&!Board.Applied.Compact);
    Switch.Cancel=true;
    TestTrue(TEXT("Cancel wins"),Board.Step(Switch,1)==EAction::Cancel&&!Board.Changed());
    for(int Hold:{0,51,99})for(int Mask=0;Mask<8;++Mask){
        const auto R=CampaignHud::Stack((Mask&1)!=0,Hold,(Mask&2)!=0,(Mask&4)!=0);
        TestTrue(TEXT("Notices clear navigation, foundry and tide alerts"),R.HoldTop>=28+R.Navigation+4&&
            R.TomeTop>=R.HoldTop+Hold&&R.AwardTop>=R.TomeTop+((Mask&2)?52:0)&&R.Bottom<=294);
    }
    for(int Case=0;Case<8;++Case){
        const bool Compact=Case&1,Anomaly=Case&2,Event=Case&4;
        const int Top=CampaignHud::RelayTop(Compact,Anomaly,Event);
        const int Prev=(Event?217+55:(Anomaly?159:125)+52)-(Compact?27:0);
        TestTrue(TEXT("Relay clears optional events, bounty and modifiers"),Top>=Prev+4&&Top+55<=333);
    }
    const auto Tag=CampaignHud::Status(CampaignHud::Stack(false,51,false,false),1280,720,1023,163,false,false);
    TestTrue(TEXT("GUARD clears the movement primer"),Tag.Y==163&&Tag.X+37<1020&&Tag.X>=969);
    return true;
}
#endif

void FluxCombatHudTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxScopeMap"))){ScopeMap::Trial(F,Previous);return;}
    auto& Panel=F.OutputCab;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Time){return Previous<Time && F.Clock>=Time;};
    auto Button=[&](float Time,FKey Key){
        if(At(Time)||At(Time+.075f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Label){
        if(Good){UE_LOG(LogTemp,Display,TEXT("CombatHUD OK %s"),Label);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("CombatHUD FAILED %s t=%.2f row=%d settings=%d panel=%d"),
                   Label,F.Clock,Panel.Row,int(F.Settings),int(Panel.Active));
        }
    };
    auto Shot=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    if(At(.08f))Check(!F.Ready&&!Panel.Applied.Compact,TEXT("isolated Full default"));
    Button(.15f,EKeys::Gamepad_Special_Left);
    Button(.38f,EKeys::Gamepad_FaceButton_Left);
    Button(.61f,EKeys::Gamepad_LeftShoulder);
    if(At(.83f)){
        Check(F.Settings&&F.Menu&&Panel.Active&&!F.PadFeel.Page&&!Panel.Applied.Compact&&Panel.Draft.Compact&&Panel.Row==0,TEXT("draft stays on same row"));
        Shot(TEXT("HudLayout"));
    }
    Button(1.02f,EKeys::Gamepad_FaceButton_Bottom);
    Button(1.25f,EKeys::Gamepad_FaceButton_Right);
    Button(1.49f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(1.88f)){
        Check(F.Ready&&!F.Menu&&!F.Settings&&Panel.Applied.Compact&&!F.Firing,TEXT("campaign starts with selected layout"));
        Shot(TEXT("HudCompact"));
    }
    if(At(2.12f)){
        F.TomeTime=1.15f;F.DropGrade=3;F.TomeMessage=TEXT("Moon Gate   /   Legendary");
        F.Rituals.Until=F.Age+1.1f;
        F.Rituals.Title=TEXT("FOCUS FOUND");F.Rituals.Detail=TEXT("Halo Pearl");
    }
    if(At(2.36f)){
        const auto R=CampaignHud::Measure(F);
        Check(R.AwardTop>=R.TomeTop+52&&R.Bottom<=294&&F.TomeTime>0&&F.Rituals.Until>F.Age,TEXT("separate receipt lanes"));
        Shot(TEXT("HudRouting"));
    }
    Button(2.56f,EKeys::O);
    Button(2.80f,EKeys::R);
    Button(3.04f,EKeys::Q);
    if(At(3.20f))Check(Panel.Active&&Panel.Applied.Compact&&!Panel.Draft.Compact&&F.Settings&&!F.PadFeel.Page,TEXT("Q previews without leaving panel"));
    Button(3.32f,EKeys::Escape);
    if(At(3.46f))Check(F.Settings&&!Panel.Active&&Panel.Applied.Compact,TEXT("discard preserves preference"));
    Button(3.59f,EKeys::R);
    Button(3.82f,EKeys::D);
    Button(4.04f,EKeys::Enter);
    Button(4.26f,EKeys::Escape);
    if(At(5.48f)){
        Check(F.Ready&&!F.Menu&&!F.Settings&&!F.Firing&&!Panel.Applied.Compact,TEXT("restore defaults and exit"));
        Shot(TEXT("HudFull"));
    }
    if(At(5.88f)){
        UE_LOG(LogTemp,Display,TEXT("CombatHUD complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
#endif
}
