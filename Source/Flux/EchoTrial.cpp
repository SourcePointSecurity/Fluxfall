#include "AfterCombat.h"
#include "AfterimageRig.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoContactPolicy,"Flux.Crew.Afterimage.Combat",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FEchoContactPolicy::RunTest(const FString&)
{
    using namespace EchoRules;
    TestTrue(TEXT("no trimming an existing shield"),Guard(150,71,.13f)==0);
    TestTrue(TEXT("first contact respects quarter cap"),Guard(160,35,.13f)==5);
    TestTrue(TEXT("return requires impact, proximity and sight"),CanCatch(2,true,80)&&!CanCatch(0,true,15)&&!CanCatch(1,false,40)&&!CanCatch(2,true,89));
    TestTrue(TEXT("steering cone is initial only"),Score(-.3,112,1300,true)>1.e8&&Score(-.3,112,1300,false)<2);
    int R[6]={},Choices[3]={};
    for(int I=0;I<3;++I)for(int Rank=0;Rank<3;++Rank)
    {
        R[3]=Rank;Choices[2]=I;
        const auto S=Crew::Snapshot(Crew::Echo,R,Choices,9);
        TestEqual(TEXT("all cue budgets fit"),Limit(S.Shots,S.Duration,S.Interval),S.Shots);
        for(float Burst:{0.f,.5f,1.f})
        {
            float Prior=-1.f;
            for(int J=0;J<S.Shots;++J)
            {
                float At=Cue(Burst,J,S.Shots,Prior,S.Duration,S.Interval);
                TestTrue(TEXT("no catch-up burst"),At-Prior>=S.Interval-.0001f&&At<S.Duration);
                Prior=At;
            }
        }
    }
    return !HasAnyErrors();
}
#endif

void FluxEchoTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Part;
        FVector Start=FVector::ZeroVector;
        int Captures=0,Checks=0,Marks=0,Mag=0,Shots=0;
        bool Done=false;
        double Base=0;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done)return;
    const float T=F.Clock;
    auto& G=F.After;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto During=[&](float A,float B){return T>=A&&T<B;};
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
    auto Tap=[&](float When,FKey Key)
    {
        if(At(When)||At(When+.071f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Aim=[&](FVector P){PC->SetControlRotation((P-F.Eye->GetComponentLocation()).Rotation());};
    auto Block=[&](double X)
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Box->SetBoxExtent(FVector(7,870,380));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocation(FVector(X,0,150));
        Box->RegisterComponent();S.Wall=Box;
    };
    auto Clear=[&](){if(auto* Wall=S.Wall.Get())Wall->DestroyComponent();S.Wall.Reset();};
    auto Check=[&](bool Good,const TCHAR* What)
    {
        ++S.Checks;
        if(Good)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Echoes FAILED %s t=%.3f phase=%d tape=%d events=%d marks=%d shots=%d hits=%d blades=%d catches=%d shield=%.2f"),
            What,T,int(G.State),G.Tape.Num(),G.Events.Num(),G.Marks,G.Fired,G.ReplayHits,G.SawHits,G.Catches,F.Shield);
    };
    auto Finish=[&]()
    {
        Clear();S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Echoes complete %s checks=%d views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Captures);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](const TCHAR* Name)
    {
        ++S.Captures;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    auto Configure=[&](int Hero,int Mode,int Gun=0)
    {
        auto* P=F.P.Get();P->Hero=Hero;P->Equipped=Gun;P->Shards=9;
        P->HeroRanks.Init(0,Crew::RankSlots);
        P->HeroChoices.Init(0,Crew::ChoiceSlots);
        P->HeroChoices[3*Hero+2]=Mode;
        F.Proof.Setup.Lane=3;F.Proof.Setup.Distance=1;
        F.Proof.Restart(F);
        F.HeroCD=0;F.BlockTrigger=false;F.BadgeSwap();F.ToastTime=0;
        F.Tune[5]=F.Tune[6]=0;
        S.Start=F.GetActorLocation();
    };
    auto Parts=[&](int Count)
    {
        if(G.Parts.Num()!=Count)return false;
        for(auto& Ref:G.Parts)
        {
            auto* Part=Ref.Get();
            if(!Part||!Part->IsRegistered()||Part->GetNumSections()<1||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        }
        return true;
    };
    if(T>25||F.Dead||(Pictures&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))))
    {Check(false,TEXT("offscreen picture mode and time limit"));Finish();return;}
    if(At(.12f))
    {
        Check(!F.Practice&&!F.Proof.Active&&!F.Story,TEXT("disposable campaign start"));
        if(F.TrialFail){Finish();return;}
        S.Profile=F.P.Get();
        F.Proof.Enter(F,true);Configure(Crew::Echo,0);
    }
    if(T<.13f)return;
    if(!F.Proof.Active||F.Bots.Num()!=3||F.P.Get()==S.Profile.Get())
    {Check(false,TEXT("isolated loan profile and cluster"));Finish();return;}
    F.SavePending=false;
    float Side=0,Trigger=0;
    if(During(.49f,1.42f))Side=-.69f;
    if(During(4.81f,5.91f))Side=.85f;
    if(T<3.14f||During(4.72f,5.98f))Aim(F.Bots[1].At(112));
    for(float When:{.60f,1.29f,1.99f,2.61f})if(During(When,When+.057f))Trigger=.96f;
    if(At(3.04f))
    {
        Check(FVector::Dist2D(F.GetActorLocation(),S.Start)>190.&&G.Marks>=3&&G.Marks<=F.Proof.Current.Shots,
              TEXT("pad strafe and four true gun contacts"));
        S.Marks=G.Marks;S.Mag=F.Ammo;S.Base=F.Proof.Current.Damage;S.Shots=F.Proof.Current.Shots;
    }
    Tap(3.16f,EKeys::Gamepad_DPad_Down);
    if(During(3.23f,4.71f)||During(6.f,7.06f))Aim(G.At+FVector(118,0,113));
    if(At(3.51f))
    {
        Check(G.Active()&&!G.Parked&&G.Kit.Hero==Crew::Echo&&G.Tape.Num()>48&&
            Parts(Afterimage::JointCount+1)&&G.Glow.IsValid()&&G.Dial.IsValid(),TEXT("articulated cyan echo deployed"));
        int32 Dark=0,Light=0;
        for(const auto& Ref:G.Parts)
        {
            const auto* Part=Ref.Get();
            if(!Part||Part==G.Dial.Get())continue;
            auto* Shape=Ref.Get()->GetProcMeshSection(0);
            if(!Shape)continue;
            for(const auto& V:Shape->ProcVertexBuffer)
            {
                if(V.Color.A>30)continue;
                if(V.Color.G<27)++Dark;
                if(V.Color.G>60)++Light;
            }
        }
        Check(Dark>700&&Light>300,TEXT("projection preserves dark body and pale panels"));
        F.P->HeroChoices[3*Crew::Echo+2]=2;
        if(G.Parts.Num())S.Part=G.Parts[0];
        Snap(TEXT("EchoMemory"));
    }
    if(At(4.54f))Snap(TEXT("EchoRun"));
    if(G.ReplayHits&&S.Captures==2&&During(4.4f,5.89f))Snap(TEXT("EchoFire"));
    if(At(6.54f))Snap(TEXT("EchoCross"));
    if(At(7.37f))
    {
        Check(!G.Active()&&G.ReplayHits==S.Marks&&G.FallbackHits==0&&G.Marks==S.Marks&&G.Shields==1&&
              G.Parts.IsEmpty()&&!S.Part.IsValid()&&F.HeroCD>0,TEXT("tape consumed once with frozen stats and one shield"));
        Check(F.Ammo==S.Mag&&F.Proof.Current.Shots==S.Shots&&F.Proof.Current.Damage>S.Base,TEXT("no second trigger credit or ammo cost"));
        Configure(Crew::Echo,1);
    }
    Tap(7.82f,EKeys::Z);
    if(During(7.93f,10.32f))Aim(G.At+FVector(64,0,126));
    if(At(8.53f))
    {
        Check(G.Active()&&G.Parked&&G.Events.Num()==2&&G.FallbackHits==1,TEXT("stationary shoulder projection, reduced fallback"));
        Snap(TEXT("EchoShoulder"));
    }
    if(At(10.68f))
    {
        Check(!G.Active()&&G.ReplayHits==2&&!G.Marks&&G.Shields==1,TEXT("limited autonomous volley"));
        Configure(Crew::Ferris,1);
    }
    if(During(10.76f,11.19f))PC->SetControlRotation(FRotator(0,180,0));
    Tap(10.97f,EKeys::Gamepad_DPad_Down);
    if(At(11.20f))Check(!G.Active()&&F.HeroCD<=0&&!F.Proof.Current.Started,TEXT("aim miss costs no activation"));
    if(During(11.26f,11.71f))Aim(F.Bots[1].At(104));
    if(At(11.395f))
    {
        Check(G.Guide.IsValid()&&F.Toast!=TEXT("Aim at an exposed enemy within magnetic range"),TEXT("ADS acquires a live target and dismisses previous miss"));
        Snap(TEXT("FerrisLock"));
    }
    Tap(11.42f,EKeys::Gamepad_DPad_Down);
    if(At(11.482f))
    {
        Check(G.Active()&&G.Glow.IsValid()&&F.Toast!=TEXT("Aim at an exposed enemy within magnetic range"),TEXT("new launch clears earlier denial and lights the rim"));
        Snap(TEXT("FerrisClose"));
    }
    if(At(11.56f))
    {
        Check(G.Active()&&Parts(2)&&G.Saw.IsValid()&&G.Dial.IsValid()&&G.SawHits==0,TEXT("physical saw leaves emitter"));
        Snap(TEXT("FerrisLaunch"));
    }
    if(During(11.73f,12.32f)&&G.Active())Aim(G.At+FVector(0,131,35));
    if(G.SawHits==1&&S.Captures==8&&During(11.71f,12.03f))Snap(TEXT("FerrisHop"));
    if(G.State==FAfterCombat::EState::Return&&S.Captures==9&&During(11.95f,12.60f))Snap(TEXT("FerrisReturn"));
    if(G.State==FAfterCombat::EState::Return&&S.Captures==10&&FVector::Dist(G.At,F.Eye->GetComponentLocation())<412.)
        Snap(TEXT("FerrisHome"));
    if(At(12.71f))
    {
        Check(!G.Active()&&G.SawHits==2&&G.Catches==1&&G.Shields==1&&F.Shield>0&&
              F.Proof.Current.Damage>0&&!F.Proof.Current.Shots,TEXT("two different impacts and a legal catch"));
        Snap(TEXT("FerrisCatch"));
    }
    if(At(13.03f)){Configure(Crew::Ferris,2);Aim(F.Bots[1].At(105));}
    Tap(13.43f,EKeys::Z);
    if(At(13.565f)){Check(G.Active()&&!G.SawHits,TEXT("in-flight interception"));Block(945);}
    if(At(14.34f))
    {
        Check(!G.Active()&&G.Broken>=1&&!G.Catches&&!G.SawHits&&F.Proof.Current.Damage==0,
              TEXT("new wall before impact denies damage and catch"));Clear();
        Configure(Crew::Echo,2,304);Aim(F.Bots[1].At(105));
    }
    if(During(14.93f,15.01f))Trigger=.98f;
    if(At(15.15f))Check(F.Lode.InFlight()&&!G.Marks,TEXT("delayed seed has not recorded early"));
    if(At(16.14f))
    {
        Check(!F.Lode.InFlight()&&G.Marks==1,TEXT("seed and bloom share one direct event"));
        S.Base=F.Proof.Current.Damage;
    }
    Tap(16.32f,EKeys::Gamepad_DPad_Down);
    if(At(16.82f)){Check(G.Active()&&G.Events.Num()==1,TEXT("one seed event in the snapshot"));Block(730);}
    if(At(22.13f))
    {
        Check(!G.Active()&&!G.ReplayHits&&G.Misses==1&&F.Proof.Current.Damage==S.Base,TEXT("blocked playback does not penetrate"));
        Clear();Configure(Crew::Ferris,2);Aim(F.Bots[1].At(100));
    }
    Tap(22.48f,EKeys::Gamepad_DPad_Down);
    if(At(22.64f))
    {
        Check(G.Active()&&G.Saw.IsValid(),TEXT("live reset fixture"));
        S.Part=G.Saw;
        F.Proof.Restart(F);
        Check(!S.Part.IsValid()&&!G.Active()&&G.Parts.IsEmpty()&&G.History.IsEmpty(),TEXT("redeploy clears the saw and history"));
    }
    Axis(EKeys::Gamepad_LeftTriggerAxis,During(11.26f,11.41f)?1.f:0.f);
    Axis(EKeys::Gamepad_LeftX,Side);Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    if(At(23.02f))
    {
        F.Proof.Leave(F);
        Check(!F.Proof.Active&&F.P.Get()==S.Profile.Get()&&S.Captures==12,TEXT("twelve views and campaign restored"));
        Finish();return;
    }
    if(F.TrialFail)Finish();
#endif
}
