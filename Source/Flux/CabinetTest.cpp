#include "OutputCabinet.h"
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOutputTest,"Flux.Launch.Cabinet",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOutputTest::RunTest(const FString&)
{
    using namespace OutputDesk;
    FBoard Board;
    Board.Applied={-1,105,22,300,-2,102,5,-2,4};
    Board.Open();
    TestFalse(TEXT("Defaults recover all invalid fields"),Different(Board.Applied,FOutputSettings{}));
    for(int I=0;I<Count;++I)
    {
        Board.Row=I;
        for(int J=0;J<Steps(I);++J)
        {
            Board.Draft.*Keys[I]=At(I,J);
            FKeys RightKey;
            RightKey.Right=true;
            Board.Step(RightKey,0);
            TestEqual(TEXT("Next supported option"),Get(Board.Draft,I),At(I,J+1==Steps(I)?J:J+1));
        }
    }
    FKeys Back;
    Back.Accept=Back.Cancel=true;
    TestTrue(TEXT("Back wins over apply"),Board.Step(Back,1)==EAction::Cancel && !Board.Changed() && !Board.Active);
    Board.Open();
    FKeys LeftKey;
    LeftKey.Left=true;
    Board.Step(LeftKey,2);
    TestTrue(TEXT("Moves draft only"),Board.Applied.Master==100 && Board.Draft.Master==95);
    FKeys AcceptKey;
    AcceptKey.Accept=true;
    TestTrue(TEXT("Apply once"),Board.Step(AcceptKey,3)==EAction::Apply && Board.Applied.Master==95 &&
        Board.Step(AcceptKey,4)==EAction::None);
    return true;
}
#endif

void FluxCabinetTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    auto& Panel=F.OutputCab;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Time){return Previous<Time && F.Clock>=Time;};
    auto Button=[&](float Time,FKey Key){
        if(At(Time)||At(Time+.075f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Label){
        if(Good){UE_LOG(LogTemp,Display,TEXT("Cabinet OK %s"),Label);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Cabinet FAILED %s t=%.2f row=%d settings=%d panel=%d"),
                   Label,F.Clock,Panel.Row,int(F.Settings),int(Panel.Active));
        }
    };
    auto Shot=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    const bool Held=F.Clock>=7.70f&&F.Clock<8.55f;
    auto Axis=[&](FKey Key,float Amount){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?Amount:0.f,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_RightTriggerAxis,1.f);
    Axis(EKeys::Gamepad_LeftTriggerAxis,1.f);
    Axis(EKeys::Gamepad_RightX,.72f);
    Axis(EKeys::Gamepad_LeftY,.62f);
    if(At(.08f))Check(!F.Ready&&!F.Settings&&!Panel.Active&&!OutputDesk::Different(Panel.Applied,FOutputSettings{}),TEXT("isolated defaults"));
    Button(.15f,EKeys::Gamepad_Special_Left);
    if(At(.36f)){Check(F.Settings&&F.Menu&&!F.PadFeel.Page,TEXT("parent from title"));Shot(TEXT("CabinetRoom"));}
    Button(.52f,EKeys::Gamepad_FaceButton_Left);
    Button(.74f,EKeys::Gamepad_DPad_Left);
    Button(.94f,EKeys::Gamepad_DPad_Down);
    Button(1.14f,EKeys::Gamepad_DPad_Left);
    Button(1.34f,EKeys::Gamepad_FaceButton_Left);
    if(At(1.52f))
    {
        Check(Panel.Active&&Panel.Draft.Master==95&&Panel.Draft.Effects==95&&Panel.Applied.Master==100&&Panel.PreviewUntil>F.Clock,TEXT("test draft in isolation"));
    }
    Button(1.61f,EKeys::Gamepad_DPad_Down);
    Button(1.81f,EKeys::Gamepad_DPad_Left);
    Button(2.01f,EKeys::Gamepad_DPad_Left);
    if(At(2.22f))
    {
        Check(Panel.Active&&Panel.Draft.Flash==50&&F.Tune[0]==1&&F.SettingsRow==0,TEXT("no tune leakage"));
        Shot(TEXT("CabinetComfort"));
    }
    Button(2.41f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(2.58f))Check(!Panel.Active&&Panel.Applied.Flash==50&&F.Settings&&F.Menu&&!F.Ready,TEXT("commit stays in room"));
    Button(2.69f,EKeys::R);
    Button(2.90f,EKeys::Up);
    Button(3.10f,EKeys::Right);
    Button(3.30f,EKeys::Right);
    Button(3.50f,EKeys::Up);
    Button(3.70f,EKeys::Right);
    Button(3.90f,EKeys::Up);
    Button(4.10f,EKeys::Right);
    Button(4.30f,EKeys::Right);
    Button(4.50f,EKeys::Right);
    if(At(4.68f))
    {
        Check(Panel.Active&&Panel.Draft.Scale==67&&Panel.Draft.Sync==1&&Panel.Draft.Cap==60,TEXT("keyboard wrapped display controls"));
        Shot(TEXT("CabinetDisplay"));
    }
    Button(4.83f,EKeys::Enter);
    Button(5.03f,EKeys::R);
    Button(5.23f,EKeys::Gamepad_FaceButton_Top);
    if(At(5.39f))Check(Panel.Active&&Panel.Draft.Cap==0&&!F.Lighthouse.Book.Active(),TEXT("defaults stay local without guide"));
    Button(5.46f,EKeys::Escape);
    Button(5.46f,EKeys::Enter);
    if(At(5.60f))Check(!Panel.Active&&F.Settings&&Panel.Applied.Scale==67&&Panel.Applied.Cap==60,TEXT("escape beats apply"));
    Button(5.68f,EKeys::Gamepad_RightShoulder);
    Button(5.88f,EKeys::R);
    if(At(6.03f))Check(!Panel.Active&&F.PadFeel.Page&&F.PadFeel.ConfirmReset,TEXT("controller reset shortcut unchanged"));
    Button(6.12f,EKeys::Escape);
    Button(6.32f,EKeys::Gamepad_FaceButton_Left);
    Button(6.52f,EKeys::Gamepad_FaceButton_Bottom);
    Button(6.72f,EKeys::Gamepad_FaceButton_Right);
    if(At(6.90f))Check(F.Proof.Active&&F.Ready&&!F.Menu,TEXT("proofroom title shortcut unchanged"));
    Button(7.02f,EKeys::O);
    Button(7.22f,EKeys::R);
    Button(7.42f,EKeys::D);
    if(At(7.60f))Shot(TEXT("CabinetRange"));
    Button(7.66f,EKeys::Enter);
    Button(7.96f,EKeys::Escape);
    if(At(8.26f))
    {
        Check(F.Proof.Active&&!F.Menu&&!F.Settings&&!Panel.Active&&Panel.Applied.Cap==0,TEXT("range-only changes"));
        Check(F.PadFeel.BlockLeft&&F.PadFeel.BlockRight&&F.PadFeel.BlockMove&&F.PadFeel.BlockLook&&
              !F.Firing&&!F.Proof.Current.Started,TEXT("trigger and stick fence"));
    }
    Button(8.82f,EKeys::Gamepad_DPad_Right);
    Button(9.02f,EKeys::Gamepad_Special_Left);
    if(At(9.28f))Check(!F.Ready&&!F.Proof.Active&&Panel.Applied.Flash==50&&Panel.Applied.Cap==60,TEXT("restore range settings"));
    Button(9.43f,EKeys::Gamepad_FaceButton_Bottom);
    Button(9.74f,EKeys::O);
    Button(9.95f,EKeys::R);
    if(At(10.14f))Check(F.Ready&&F.Settings&&F.Menu&&Panel.Active,TEXT("campaign route"));
    Button(10.25f,EKeys::Gamepad_DPad_Down);
    Button(10.45f,EKeys::Gamepad_DPad_Down);
    Button(10.65f,EKeys::Gamepad_DPad_Down);
    Button(10.85f,EKeys::Gamepad_DPad_Right);
    Button(11.05f,EKeys::Gamepad_DPad_Right);
    Button(11.25f,EKeys::Gamepad_DPad_Right);
    if(At(11.39f))
    {
        Check(Panel.Active&&Panel.Draft.Edges==3&&Panel.Applied.Edges==0,TEXT("TSR draft"));
        Shot(TEXT("CabinetEdges"));
    }
    Button(11.45f,EKeys::Gamepad_DPad_Down);
    Button(11.65f,EKeys::Gamepad_DPad_Right);
    Button(11.85f,EKeys::Gamepad_DPad_Right);
    Button(12.05f,EKeys::Gamepad_DPad_Right);
    if(At(12.21f))
    {
        Check(Panel.Draft.Lighting==3&&Panel.Applied.Lighting==0,TEXT("shafts draft"));
        Shot(TEXT("CabinetLight"));
    }
    Button(12.32f,EKeys::Gamepad_FaceButton_Right);
    if(At(12.48f))Check(!Panel.Active&&!Panel.Changed()&&!Panel.Applied.Edges&&!Panel.Applied.Lighting,TEXT("cancel both optical edits"));
    Button(12.62f,EKeys::Escape);
    if(At(12.86f))
    {
        Check(F.Ready&&!F.Settings&&!F.Menu&&!Panel.Active&&!F.Firing&&Panel.Applied.Scale==67,TEXT("back to combat"));
        UE_LOG(LogTemp,Display,TEXT("Cabinet complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
#endif
}
