#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// -game -RenderOffscreen -FluxTrial -FluxArcShow -FluxShots -UseFixedTimeStep -FPS=60
// Visual fixtures are independent of damage rolls. An actual successful and
// a mana-rejected cast exercise the production hook after the pool stress test.
void FluxArcShowTrial(AField& F,float Previous)
{
    if(!F.Test||!F.TrialMode||!F.P)return;
    auto& Show=F.Magic.ArcShow;
    auto Tap=[&](float T){return Previous<T&&F.Clock>=T;};
    auto Check=[&](bool Good,const TCHAR* Message)
    {
        if(!Good)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxArcShow FAILED %s t=%.3f visible=%d made=%d"),Message,F.Clock,Show.Visible(),Show.Builds());
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxArcShow OK %s"),Message);
    };
    const auto* Cmd=FCommandLine::Get();
    auto Shot=[&](int32 School,const TCHAR* View)
    {
        if(!FParse::Param(Cmd,TEXT("FluxShots")))return;
        static const TCHAR* Names[]={TEXT("Volt"),TEXT("Pyre"),TEXT("Rime"),TEXT("Pack"),TEXT("Undertide"),TEXT("MoonGate"),TEXT("Thornwake"),TEXT("SunLens")};
        static_assert(UE_ARRAY_COUNT(Names)==FArcCombat::Schools);
        const FString File=FString::Printf(TEXT("Fathom%s%s.png"),Names[School],View);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    F.Ready=true;
    F.Spawn=500;F.Left=24;F.BossPending=false;
    const auto Origin=F.GetActorLocation();
    const FVector Floor=F.Nav.OnFloor(Origin+FVector(597,0,0));
    const FVector Target=Floor+FVector(0,0,110);
    const FVector Normal=FVector(-1,0,0);
    if(Tap(.08f))
    {
        for(auto& B:F.Bots)
        {
            B.Pos=Floor;
            B.Prev=Floor;
            B.Attack=99;
            B.HP=B.Max=100000;
            B.Stun=30;
        }
        CastChecked<APlayerController>(F.GetController())->SetControlRotation(FRotator(-8,0,0));
        Check(!Show.Allocated()&&!Show.Visible(),TEXT("lazy empty pool"));
    }
    for(int32 S=0;S<FArcCombat::Schools;++S)
    {
        const float At=.35f+S*1.12f;
        if(Tap(At))
        {
            F.Cast=.4f;F.Reload=F.Swap=0;
            F.Hands.Cue((S==0||S==5||S==7)?FFluxHandRig::Cup:(S==3||S==4||S==6)?FFluxHandRig::CastOpen:FFluxHandRig::Point);
            Show.Begin(S,S==1||S==3||S==5);
        }
        if(Tap(At+.149f))
        {
            Check(Show.Showing(S,0)&&Show.Showing(S,1)&&Show.PalmSchool()==S,TEXT("palm pair visible"));
            Shot(S,TEXT("Palm"));
        }
        if(Tap(At+.46f))
        {
            Check(Show.PalmSchool()==INDEX_NONE,TEXT("palm restored"));
            if(S==0)Show.Contact(0,Target,Normal,false);
            if(S==1)Show.Contact(1,Floor+FVector(0,0,12),FVector::UpVector,true);
            if(S==3)Show.Summon(Floor+FVector(0,0,4),true);
        }
        if(S==2&&F.Clock>=At+.46f&&F.Clock<At+.93f)
            Show.Storm(Floor+FVector(0,0,7),760,At+.93f-F.Clock,false);
        if(S==3&&Tap(At+.52f))Show.Claw(Target,Normal,true);
        if(S>=4&&Tap(At+.609f))
            Check(!Show.Showing(S,2)&&!Show.Showing(S,3),TEXT("Crown palm-only slots"));
        if(S<4&&Tap(At+.609f))
        {
            Check(Show.Showing(S,2)&&Show.Showing(S,3),TEXT("world pair visible"));
            Shot(S,TEXT("World"));
        }
    }
    if(Tap(9.60f))
    {
        Check(Show.Allocated()==FArcShow::Capacity&&Show.Builds()==FArcShow::Capacity,TEXT("all mesh slots ready"));
        F.Cast=.4f;F.Swap=F.Reload=0;
        for(int32 K=0;K<32;++K)
        {
            Show.Begin(K%FArcCombat::Schools,true);
            Show.Contact(0,Target,Normal,true);
            Show.Contact(1,Target,Normal,true);
            Show.Snare(Target,Normal,1.7f);
            Show.Storm(Floor,680,.79f,true);
            Show.Summon(Floor,true);Show.Claw(Target,Normal,true);
            Show.Tick(F,.105f);
        }
        Check(Show.Visible()==10&&Show.Builds()==FArcShow::Capacity,TEXT("ten visible cap and stable reuse"));
        Show.Suspend(true);
        Check(Show.Visible()==0&&Show.Allocated()==FArcShow::Capacity,TEXT("paused overlays hide"));
        Show.Suspend(false);
        Show.Reset();
        Check(Show.Visible()==0&&Show.Allocated()==0,TEXT("release every registered part"));
        F.Magic.Mana=1;
        Check(!F.Magic.Cast(F,1)&&Show.PalmSchool()==INDEX_NONE,TEXT("denied cast creates no art"));
        F.Magic.Mana=100;
        Check(F.Magic.Cast(F,1)&&Show.PalmSchool()==1,TEXT("real spell starts art"));
        F.Hands.Cue(FFluxHandRig::Point);
    }
    if(Tap(9.74f))
    {
        Check(Show.Showing(1,0)&&Show.Showing(1,1),TEXT("real spell drives both art layers"));
        F.Magic.Reset(F);
        Check(Show.Allocated()==0&&Show.PalmSchool()==INDEX_NONE,TEXT("sector reset releases effects"));
    }
    if(Tap(10.03f))
    {
        UE_LOG(LogTemp,Display,TEXT("FluxArcShow complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
