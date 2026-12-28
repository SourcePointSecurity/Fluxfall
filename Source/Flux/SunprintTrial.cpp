#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Temporary two-lane test range. Only controller input opens either ability,
// casts a spell, fires a shot, moves the pilot or spends a follow-up.
void FluxSunprintTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<UBoxComponent> Screen;
        TWeakObjectPtr<UProceduralMeshComponent> Lens;
        int Checks=0,Views=0;
        float Before=0,Other=0;
        bool Done=false;
    };
    static FRun S;
    if(S.Done)return;
    const float T=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& R=F.PilotRites;
    auto& G=R.Gauge;
    auto Unblock=[&](){
        if(auto* Wall=S.Screen.Get())Wall->DestroyComponent();
        S.Screen.Reset();
    };
    auto End=[&](bool Good){
        S.Done=true;Unblock();F.TrialFail|=!Good;
        if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Sunprint complete FAIL t=%.3f checks=%d"),T,S.Checks);}
        else {UE_LOG(LogTemp,Display,TEXT("Sunprint complete PASS checks=%d views=%d"),S.Checks,S.Views);}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.TrialFail||F.Automation||F.Story||F.Proof.Active||F.Practice||!PC||!F.P||
        F.Dead||T>13.f||!FParse::Param(FCommandLine::Get(),TEXT("FluxSunprint"))||
        !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(false);return;}
    auto At=[&](float Time){return Previous<Time&&T>=Time;};
    auto Check=[&](bool Good,const TCHAR* Label){
        ++S.Checks;
        if(Good)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Sunprint FAIL %s t=%.3f hero=%d active=%d elapsed=%.2f hits=%d pulses=%d bright=%d pressure=%.2f spells=%d path=%d position=%s"),
            Label,T,F.P->Hero,int(R.Active()),G.Elapsed,G.Hits,G.Launched,G.Bright,G.Pressure,G.Spells,int(F.Paths.Window.Phase),*F.GetActorLocation().ToString());
    };
    auto Snap=[&](const TCHAR* Label){
        ++S.Views;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Sunprint"))+Label+TEXT(".png")),false,false);
    };
    const auto Input=FInputDeviceId::CreateFromInternalId(0);
    auto Press=[&](float Time,FKey Key){
        if(At(Time)||At(Time+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Input,Key,
            At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float V){
        PC->InputKey(FInputKeyEventArgs(nullptr,Input,Key,V,T-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Lane=[&](int H){
        auto& P=*F.P;
        P.Hero=H;P.Level=7;P.Shards=P.BossKills=9;P.CampaignSeed=F.Seed=757;
        P.HeroRanks.Init(0,Crew::RankSlots);P.HeroChoices.Init(0,Crew::ChoiceSlots);P.HeroPaths.Init(0,Crew::Count);
        P.HeroPaths[H]=1;
        P.HeroChoices[H*Crew::Rows+2]=H==Crew::Kest?2:0;
        P.Equipped=0;P.Wave=1;
        F.Ready=true;
        F.Sector();F.Spawn=999;
        F.AddBot(1);
        if(F.Bots.Num()!=2){End(false);return;}
        for(int I=0;I<F.Bots.Num();++I)
        {
            auto& B=F.Bots[I];
            B.Stun=B.Attack=88;
            const auto AtSite=H==Crew::Suri?(I?FVector(910,365,0):FVector(990,0,0)):(I?FVector(840,270,0):FVector(620,0,0));
            B.Pos=B.Prev=F.Nav.OnFloor(AtSite);
            B.HP=B.Max=25000;
            F.Anim(B,.016f,0);
        }
        PC->SetControlRotation(FRotator(-3.7,0,0));
        Check(P.SpellSlot(0)==0&&P.SpellSlot(1)==1,TEXT("Starting spell pair"));
    };
    auto Cosmetic=[&](){
        const auto* D=R.Device.Get();
        return D&&D->IsRegistered()&&D->GetNumSections()>0&&D->IsVisible()&&!D->IsCollisionEnabled()&&
            !D->CanEverAffectNavigation()&&!D->GetGenerateOverlapEvents()&&!D->GetComponentTransform().ContainsNaN();
    };

    if(At(.10f))Lane(Crew::Suri);
    if(S.Done)return;
    if(T>.17f&&F.Bots.Num()!=2){End(false);return;}
    const FKey Down=EKeys::Gamepad_DPad_Down,LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
    Axis(EKeys::Gamepad_LeftTriggerAxis,(T>.75f&&T<1.6f)||(T>4.39f&&T<5.06f)||(T>8.23f&&T<8.83f)?1.f:0.f);
    Axis(EKeys::Gamepad_RightTriggerAxis,(T>1.20f&&T<1.50f)||(T>2.31f&&T<2.61f)?1.f:0.f);
    Axis(EKeys::Gamepad_LeftX,T>5.92f&&T<6.61f?1.f:T>=6.61f&&T<7.86f?-1.f:T>=7.86f&&T<8.31f?1.f:0.f);

    Press(.42f,Down);
    if(At(.70f))
    {
        Check(R.Active()&&R.Kit.Hero==Crew::Suri&&Cosmetic()&&F.HeroCD>20,TEXT("Open Sunprint with Down"));
        S.Lens=R.Device;Snap(TEXT("Lens"));
    }
    Press(.95f,LB);
    if(At(1.14f))
    {
        Check(G.Spells==1&&G.Bright==2&&F.Magic.Casts[0]==1&&F.Aim>.6f,TEXT("LT plus LB charges lens"));
        S.Before=F.Bots[0].HP;S.Other=F.Bots[1].HP;
        Snap(TEXT("Charge"));
    }
    if(At(1.31f))Snap(TEXT("Split"));
    if(At(1.75f))
    {
        Check(G.Launched==1&&G.Hits==2&&G.Bright==1&&F.Ammo<F.P->Magazine(),TEXT("One refraction in automatic volley"));
        Check(F.Bots[0].HP<S.Before&&F.Bots[1].HP<S.Other,TEXT("Ray reaches second visible target"));
    }
    if(At(2.74f))
    {
        Check(G.Launched==2&&G.Spent==2&&G.Bright==0&&F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("Two rays arm Daymark"));
        S.Before=F.Bots[0].HP;
        Snap(TEXT("Daymark"));
    }
    Press(2.85f,Down);
    if(At(3.13f))
        Check(F.Paths.Window.Phase==SlipPaths::EPhase::Off&&R.Active()&&F.Bots[0].HP<S.Before,TEXT("Daymark preserves lens"));
    if(At(3.30f))
    {
        Lane(Crew::Kest);
        if(S.Done)return;
        Check(!R.Active()&&!R.Device.IsValid()&&!S.Lens.IsValid()&&!G.Hits&&!G.Bright,TEXT("Same pawn releases old lens"));
        auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings(),NAME_None,RF_Transient);
        Wall->SetBoxExtent(FVector(25,800,300));
        Wall->SetCanEverAffectNavigation(false);
        Wall->SetGenerateOverlapEvents(false);
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->SetWorldLocation(FVector(320,0,165));
        Wall->RegisterComponent();
        S.Screen=Wall;S.Before=F.Bots[0].HP;
    }
    Press(3.65f,Down);
    if(At(4.02f))
    {
        Check(R.Active()&&R.Kit.Hero==Crew::Kest&&R.Kit.Mode==2&&Cosmetic(),TEXT("Ramjet in Rescue style"));
        Check(!G.Hits&&G.Pressure==1&&F.Bots[0].HP==S.Before,TEXT("Cover holds full pressure"));
        Snap(TEXT("Turbine"));
        Unblock();
    }
    if(At(4.17f))Snap(TEXT("Wave"));
    if(At(4.41f))
    {
        Check(G.Launched==1&&G.Hits==2&&F.Bots[0].HP<S.Before,TEXT("Uncovered targets receive a single wave"));
        Check(R.Granted>0&&F.Shield>0,TEXT("Once per wave Rescue shield"));
    }
    Press(4.64f,RB);
    if(At(5.28f))
    {
        Check(G.Spells==1&&G.Launched==2&&F.Magic.Casts[1]==1,TEXT("Fireball supplies a second stationary wave"));
        Check(F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("Two waves arm Breakout"));
        Snap(TEXT("Breakout"));
    }
    Press(5.46f,Down);
    if(At(5.76f))Check(R.Active()&&F.Turbo>0&&F.Paths.Window.Phase==SlipPaths::EPhase::Off,TEXT("Breakout grants speed"));
    if(At(7.96f))
    {
        Check(G.Launched>=3&&G.Spells==1,TEXT("Left stick strafing builds a wave"));
        Snap(TEXT("Stride"));
    }
    if(At(8.17f))
    {
        F.Tune[6]=0;F.OutputCab.Applied.Flash=0;
        PC->SetControlRotation((F.Bots[0].At(110)-F.GetActorLocation()).Rotation());
    }
    Press(8.52f,LB);
    if(At(8.98f))
    {
        Check(G.Spells==2&&G.Launched>=4&&R.Active(),TEXT("Quiet mode keeps gameplay"));
        Snap(TEXT("Quiet"));
    }
    if(At(10.24f))
    {
        Check(!R.Active()&&!R.Device.IsValid()&&F.PowerTime==0&&F.HeroCD>0,TEXT("Expiration clears prop and preserves cooldown"));
        Snap(TEXT("Finish"));
    }
    if(At(10.57f))End(S.Checks>=17&&S.Views==10);
}
#endif
