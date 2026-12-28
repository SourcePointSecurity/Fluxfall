#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTrainingTest,"Flux.Launch.Training",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxTrainingTest::RunTest(const FString&)
{
    auto* S=NewObject<UFluxSave>();
    // Native order cases begin
    using namespace ForgeOrder;
    S->Alloy=1200;
    TestTrue(TEXT("Cannot train unowned gun or unrelated row or locked masterclass"),
        !Quote(*S,399,17).Limit&&!Quote(*S,0,18).Limit&&!Quote(*S,0,26).Limit);
    S->GunXP[0]=1980;
    const auto Training=Quote(*S,0,17);
    TestTrue(TEXT("Next mark requires two packs"),Training.PacksToMark()==2 && Training.Limit==20 && Training.Rate==60);
    FOrder Order;
    FInput Ok,MaxBuy,Back,NextMark;
    Ok.Accept=Ok.Held=true;MaxBuy.Max=true;Back.Cancel=Back.Accept=true;NextMark.Next=true;
    Order.Open(Training);
    Order.Step(Ok);Order.Step(Ok);
    TestFalse(TEXT("Opening chord cannot confirm"),Order.Review);
    Order.Step({});Order.Step(NextMark);Order.Step({});Order.Step(Ok);
    for(int N=0;N<120;++N)Order.Step(Ok);
    TestTrue(TEXT("Review locks quantity and waits for release"),Order.Active && Order.Review && Order.Quantity==2);
    Order.Step({});Order.Step(Back);
    TestTrue(TEXT("Cancel before commit"),!Order.Active&&!Order.Buy(*S,0,17)&&S->Alloy==1200);
    auto Prepare=[&](){
        Order.Open(Quote(*S,0,26));
        Order.Step(MaxBuy);Order.Step({});Order.Step(Ok);Order.Step({});
        return Order.Step(Ok)==EAction::Purchase;
    };
    TestTrue(TEXT("Lock to gun"),Prepare()&&!Order.Buy(*S,1,26));
    TestTrue(TEXT("Lock to price"),Prepare()&&!Order.Buy(*S,0,17));
    Prepare();++S->Alloy;
    TestTrue(TEXT("Stale wallet"),!Order.Buy(*S,0,26)&&S->Alloy==1201);--S->Alloy;
    Prepare();++S->Wave;
    TestTrue(TEXT("Stale sector"),!Order.Buy(*S,0,26));--S->Wave;
    Prepare();++S->GunXP[0];
    TestTrue(TEXT("Stale weapon"),!Order.Buy(*S,0,26));--S->GunXP[0];
    TestTrue(TEXT("Five masterclasses"),Prepare()&&Order.Quantity==5 && Order.Buy(*S,0,26) &&
        S->Alloy==0 && S->GunXP[0]==7980 && !Order.Buy(*S,0,26));
    S->Alloy=MAX_int32;S->GunXP[0]=MAX_int32-2399;
    TestTrue(TEXT("Saturating total packs"),Prepare()&&Order.Quantity==1&&Order.Buy(*S,0,26) &&
        S->GunXP[0]==MAX_int32-1199 && S->Alloy==MAX_int32-240 && !Quote(*S,0,26).Limit);
    S->GunXP[0]=MAX_int32-200;
    TestTrue(TEXT("Last complete pack has no phantom MK"),Quote(*S,0,17).Limit==1&&Quote(*S,0,17).PacksToMark()==0);
    // Native order cases end
    return true;
}
#endif

void FluxTrainingTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto& P=*F.P;
    auto& Desk=F.TrainingDesk;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Time){return Previous<Time&&F.Clock>=Time;};
    auto Key=[&](float Time,FKey K,float Duration=.075f){
        if(At(Time)||At(Time+Duration))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Pass,const TCHAR* What){
        if(Pass){UE_LOG(LogTemp,Display,TEXT("Training OK %s"),What);}
        else{
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Training FAILED %s t=%.2f row=%d XP=%d Alloy=%d"),What,F.Clock,F.ForgeRow,P.GunXP[0],P.Alloy);
        }
    };
    auto Capture=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
    const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
    if(At(.11f)){
        P.CampaignSeed=F.Seed=757;P.Wave=23;P.Level=60;P.GunXP[0]=1980;P.Alloy=2050;P.Equipped=0;
        F.Sector();F.Ready=true;F.Menu=false;F.Spawn=999;F.Left=10;F.BossPending=false;
        F.Ammo=4;F.Evade=30;
        for(auto& Bot:F.Bots)Bot.Stun=99;
    }
    Key(.3f,EKeys::Gamepad_Special_Right);
    Key(.5f,EKeys::Gamepad_LeftThumbstick);
    Key(.7f,EKeys::Gamepad_LeftShoulder);
    Key(.9f,EKeys::Gamepad_DPad_Left);
    Key(1.1f,EKeys::Gamepad_DPad_Up);
    if(At(1.27f)){
        Check(F.ForgeRow==17&&F.Menu&&!Desk.Active,TEXT("Calibration training"));
        Capture(TEXT("TrainingForge"));
    }
    Key(1.45f,X);Key(1.65f,X);
    if(At(1.82f)){
        Check(Desk.Active&&Desk.Quantity==2&&!Desk.Review&&P.Alloy==2050,TEXT("Preview next MK"));
        Capture(TEXT("TrainingQuote"));
    }
    Key(2.f,A,.52f);
    if(At(2.4f))Check(Desk.Active&&Desk.Review&&P.GunXP[0]==1980,TEXT("Holding confirm cannot buy"));
    Key(2.69f,B);Key(2.69f,A);
    if(At(2.87f))Check(!Desk.Active&&F.ForgeRow==17&&P.Alloy==2050,TEXT("Cancel wins over purchase"));
    Key(3.f,A);
    if(At(3.15f))Check(P.GunXP[0]==2180&&P.Alloy==1990,TEXT("Original single press still works"));
    Key(3.23f,EKeys::V);Key(3.44f,EKeys::F);Key(3.66f,Y);
    if(At(3.82f))Check(F.ForgeRow==26&&Desk.Active&&Desk.Quantity==8,TEXT("Affordable masterclasses"));
    Key(3.92f,EKeys::Left);Key(4.14f,EKeys::Enter);
    if(At(4.32f)){
        Check(Desk.Review&&Desk.Quantity==7&&P.Alloy==1990,TEXT("Review keyboard selection"));
        Capture(TEXT("TrainingReview"));
    }
    Key(4.54f,EKeys::Enter,.45f);
    if(At(4.88f))Check(!Desk.Active&&P.GunXP[0]==10580&&P.Alloy==310&&F.Ammo==4,TEXT("One commit, no free reload"));
    Key(5.16f,EKeys::F);Key(5.36f,EKeys::Enter);
    if(At(5.51f))P.Alloy+=1;
    Key(5.63f,EKeys::Enter);
    if(At(5.8f))Check(Desk.Stale&&P.GunXP[0]==10580&&P.Alloy==311,TEXT("Requote changed funds"));
    Key(5.96f,EKeys::Escape);Key(6.16f,B);Key(6.36f,B);
    if(At(6.6f)){
        Check(!F.Menu&&!Desk.Active&&!F.Firing&&F.Ammo==4,TEXT("Back to field"));
        UE_LOG(LogTemp,Display,TEXT("Training complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
#endif
}
