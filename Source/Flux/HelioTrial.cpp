#include "Helio.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHelioPolicies,"Flux.Crew.Helio",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FHelioPolicies::RunTest(const FString&)
{
    using namespace SunRules;
    TestTrue(TEXT("side, rear, late and full bypass"),Guard(0,3,.05f,1.f,.48)&&!Guard(0,3,.05f,1.f,.46)&&
        !Guard(0,3,.05f,1.f,-1.)&&!Guard(0,3,1.f,1.f,1.)&&!Guard(3,3,.1f,1.f,1.));
    TestTrue(TEXT("duel execute strict threshold"),Damage(100,true,34,100)==125&&Damage(100,true,35,100)==100);
    TestTrue(TEXT("finite segment, height and physical step"),Cross(-40,25,220,260,0,5,320,100)&&
        !Cross(-40,25,320,390,0,0,320,85)&&!Cross(-40,25,20,0,90,90,320,80)&&!Cross(-500,40,0,0,0,0,320,540));
    TestTrue(TEXT("protect overshields"),Shield(51,100,.1f)==51&&Shield(23,100,.1f)==25);
    for(int Mode=0;Mode<3;++Mode)
    {
        int R[6]={},C[3]={0,0,Mode};
        const auto V=Crew::Snapshot(Crew::Vale,R,C,9);
        TestTrue(TEXT("last pulse resolves before expiry"),V.Shots>0&&Due(V.Shots-1,V.Interval)<V.Duration);
        const auto K=Crew::Snapshot(Crew::Kora,R,C,9);
        TestTrue(TEXT("reliable fallback and extra precision damage"),K.SunDamage(7,0,false)>0&&K.SunDamage(7,1,true)>K.SunDamage(7,1,false));
    }
    return !HasAnyErrors();
}
#endif

void FluxHelioTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Retired;
        float Original=0,BaseHP=0;
        int Checks=0,Shots=0;
        bool Done=false;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done)return;
    const float T=F.Clock;
    auto& G=F.Sol;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto Tap=[&](float When,FKey K)
    {
        if(At(When)||At(When+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Text)
    {
        ++S.Checks;if(Good)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Helio FAILED %s time %.3f cast %.3f hero %d mode %d charges %d hits %d pulses %d crossing %d pos %.1f anchor %.1f"),
            Text,T,G.Elapsed,G.Kit.Hero,G.Kit.Mode,G.Charges,G.Hits,G.Pulses,int(G.Crossed),F.GetActorLocation().X,G.Anchor.X);
    };
    auto Unblock=[&](){if(auto* Wall=S.Wall.Get())Wall->DestroyComponent();S.Wall.Reset();};
    auto Block=[&](double X)
    {
        auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Wall->SetBoxExtent(FVector(6,950,300));Wall->SetWorldLocation(FVector(X,0,120));
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->RegisterComponent();S.Wall=Wall;
    };
    auto Finish=[&]()
    {
        Unblock();S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Helio complete %s checks=%d views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Shots);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](const TCHAR* Stem)
    {
        ++S.Shots;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Stem)+TEXT(".png")),false,false);
    };
    auto Configure=[&](int Id,int Mode)
    {
        F.Mobility.Reset(F);F.Paths.Cancel();F.ActiveCrew=Crew::FCast{};
        F.P->Hero=Id;F.P->HeroChoices.Init(0,Crew::ChoiceSlots);
        F.P->HeroChoices[3*Id+2]=Mode;F.HeroCD=0;F.PowerTime=0;
        F.BadgeSwap();F.ToastTime=0;
    };
    auto Physical=[&](int N)
    {
        if(G.Parts.Num()!=N||G.Lamps.Num()!=N)return false;
        for(int I=0;I<N;++I)
        {
            const auto* M=G.Parts[I].Get();
            if(!M||!M->IsRegistered()||!G.Lamps[I].IsValid()||M->GetNumSections()==0||
               M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        }
        return true;
    };
    if(T>20||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("offscreen fixture lifetime"));Finish();return;}
    if(At(.11f))
    {
        Check(!F.Practice&&!F.Story&&!F.Proof.Active,TEXT("test campaign"));
        if(F.TrialFail){Finish();return;}
        F.P->Hero=Crew::Kora;F.P->HeroRanks.Init(0,Crew::RankSlots);F.P->HeroChoices.Init(0,Crew::ChoiceSlots);
        F.P->HeroPaths.Init(0,Crew::Count);F.P->Shards=9;F.P->CampaignSeed=F.Seed=757;F.P->Wave=1;
        F.Ready=true;F.Sector();F.Left=7;F.Spawn=999;F.BossPending=false;
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
        for(int I=0;I<2;++I)
        {
            if(!F.Bots.IsValidIndex(I))F.AddBot(0);
            if(!F.Bots.IsValidIndex(I)){Check(false,TEXT("targets"));Finish();return;}
            auto& B=F.Bots[I];
            B.Max=B.HP=75000;B.Stun=75;B.Attack=80;
            B.Pos=B.Prev=FVector(815,I?207:0,0);F.Anim(B,1.f/60.f,0);
        }
        Configure(Crew::Kora,0);F.Shield=0;F.Evade=0;F.SinceHit=10;S.Original=F.HP;
    }
    if(T<.12f)return;
    if(F.Bots.Num()<2){Check(false,TEXT("target persistence"));Finish();return;}
    auto Fire=[&](FVector Offset)
    {
        const FVector Here=F.GetActorLocation();
        F.Bolt(Here+Offset,Here,1800,2.f);
    };
    F.SavePending=false;
    PC->SetControlRotation(FRotator(-4,0,0));
    Tap(.51f,EKeys::Gamepad_DPad_Down);
    if(At(.62f)){Check(G.Active()&&Physical(5),TEXT("base guard and lit mesh"));Fire(FVector(230,0,0));}
    if(At(.87f))
    {
        Check(G.Perfect&&G.Charges==1&&F.Bolts.IsEmpty()&&F.HP==S.Original,TEXT("perfect consumes without damage"));
        Snap(TEXT("HelioPerfect"));Fire(FVector(-190,0,0));
    }
    if(At(1.09f)){Check(G.Charges==1&&F.HP<S.Original,TEXT("rear bypass"));Fire(FVector(309,75,0));}
    if(At(1.41f)){Fire(FVector(310,-75,0));Snap(TEXT("HelioIncoming"));}
    if(At(1.78f))
    {
        Check(G.Charges==3,TEXT("capacity met"));S.Original=F.HP;
        Fire(FVector(199,0,0));Snap(TEXT("HelioFull"));
    }
    if(At(2.09f))Check(F.HP<S.Original&&G.Charges==3,TEXT("capped guard bypass"));
    if(At(2.59f))Snap(TEXT("HelioArc"));
    if(At(2.86f))
    {
        Check(!G.Active()&&G.Hits==2&&G.Parts.IsEmpty()&&F.Bots[0].HP<75000,TEXT("dual target and released"));
        Configure(Crew::Kora,1);S.BaseHP=F.Bots[0].HP;
    }
    Tap(3.01f,EKeys::Z);
    if(At(3.36f)){Check(G.Active()&&G.Kit.Capacity==1,TEXT("keyboard duel"));Snap(TEXT("HelioDuel"));}
    if(At(4.23f))
    {
        Check(!G.Active()&&G.Charges==0&&G.Hits==1&&F.Bots[0].HP<S.BaseHP,TEXT("unpowered cut prefers center"));
        Configure(Crew::Kora,1);Block(195);S.BaseHP=F.Bots[0].HP;
    }
    Tap(4.39f,EKeys::Gamepad_DPad_Down);
    if(At(4.60f))Fire(FVector(410,0,0));
    if(At(5.62f))
    {
        Check(G.Kit.Hero==Crew::Kora&&!G.Active()&&!G.Hits&&!G.Charges&&F.Bots[0].HP==S.BaseHP,TEXT("cover stops incoming and outgoing"));
        Configure(Crew::Vale,0);
    }
    Tap(5.80f,EKeys::Gamepad_DPad_Down);
    if(At(6.04f))
    {
        Check(!G.Active()&&F.HeroCD<=0&&F.PowerTime<=0,TEXT("blocked lane free refusal"));Unblock();
    }
    Tap(6.27f,EKeys::Gamepad_DPad_Down);
    if(At(6.65f))
    {
        Check(G.Active()&&Physical(10)&&G.Pulses==1&&G.Hits==2&&!G.Crossed,TEXT("posts and initial pulse"));
        if(G.Parts.Num())S.Retired=G.Parts[0];
        Snap(TEXT("HelioLane"));
    }
    if(At(7.28f))Snap(TEXT("HelioPulse"));
    const float X=F.GetActorLocation().X;
    const bool Forward=(T>7.40f&&T<9.58f&&X<1040)||(T>13.04f&&T<15.68f&&X<G.Anchor.X+190.);
    const bool Back=T>9.68f&&T<12.19f&&X>50;
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftY,Forward?1.f:Back?-1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    if(At(8.1f))Snap(TEXT("HelioThrough"));
    if(At(9.57f))
    {
        Check(G.Crossed&&F.Shield>0,TEXT("stick traversal earns shield"));F.Shield=0;
    }
    if(At(12.06f))
    {
        Check(!G.Active()&&G.Pulses==7&&G.Hits>=7&&G.Crossed&&F.Shield==0,TEXT("all pulses, reverse trip cannot repeat"));
        Check(!S.Retired.IsValid()&&G.Parts.IsEmpty()&&X<350,TEXT("reverse traversal and components retire"));
        Configure(Crew::Vale,2);F.Magic.Mana=0;
    }
    Tap(12.49f,EKeys::Z);
    if(At(12.77f)){Check(G.Active()&&G.Kit.Mana==20,TEXT("mana mode"));Snap(TEXT("HelioCurrents"));}
    if(At(15.82f))Check(G.Crossed&&F.Magic.Mana>44&&F.Shield==0,TEXT("mana on second traversal"));
    if(At(16.33f))
    {
        Check(!G.Active()&&G.Pulses==8,TEXT("rapid cadence"));
        Configure(Crew::Kora,2);
    }
    Tap(16.52f,EKeys::Gamepad_DPad_Down);
    if(At(16.87f))
    {
        Check(G.Active()&&Physical(7),TEXT("wide stance"));
        if(G.Parts.Num())S.Retired=G.Parts[0];
        Snap(TEXT("HelioWide"));
    }
    if(At(17.14f))
    {
        F.Sector();
        Check(!G.Active()&&G.Parts.IsEmpty()&&!S.Retired.IsValid()&&S.Shots==10,TEXT("redeploy cleanup and ten captures"));
        Finish();
    }
#endif
}
