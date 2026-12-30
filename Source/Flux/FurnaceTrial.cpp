#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Hero.h"
#include "ShotCredit.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Disposable campaign only. Drive the same controller queue as ordinary play.
// No slots, viewport changes, device polling or settings operations.
void FluxFurnaceTrial(AField& F,float Previous)
{
    struct FState
    {
        TWeakObjectPtr<AField> Owner;
        FFluxOffense Before;
        int Checks=0,Views=0;
        float Remaining=0, CooldownShare=0;
        bool Stopped=false;
    };
    static FState S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FState{};S.Owner=&F;}
    if(S.Stopped)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const float T=F.Clock;
    constexpr int Legs=Crew::Count-Crew::Cairn;
    auto& Kit=F.Furnace;
    auto Stop=[&](bool OK)
    {
        F.TrialFail|=!OK;S.Stopped=true;
        if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Furnace complete FAIL t=%.2f checks=%d"),T,S.Checks);}
        else{UE_LOG(LogTemp,Display,TEXT("Furnace complete PASS checks=%d views=%d"),S.Checks,S.Views);}
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||
       F.TrialFail||F.Dead||T>15.f+.64f*float(Legs)||!FParse::Param(FCommandLine::Get(),TEXT("FluxFurnace"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(false);return;}
    auto* P=F.P.Get();
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto Key=[&](float When,FKey K)
    {
        if(At(When)||At(When+.073f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool OK,const TCHAR* Label)
    {
        ++S.Checks;
        if(OK){UE_LOG(LogTemp,Display,TEXT("Furnace OK %s"),Label);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Furnace FAILED %s t=%.3f hero=%d node=%d active=%d mode=%d shots=%d hits=%d charge=%d path=%d cd=%.3f"),
                Label,T,P->Hero,F.HeroNode,Kit.Kit.Hero,Kit.Kit.Mode,Kit.Rack.Fired,Kit.Hits,Kit.Spin.Charge,int(F.Paths.Window.Phase),F.HeroCD);
        }
    };
    auto Snap=[&](const TCHAR* Name)
    {
        ++S.Views;
        if(!Pictures)return;
        if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Outstanding frame"));return;}
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    auto Physical=[&](int Count)
    {
        if(Kit.Parts.Num()!=Count||Kit.Lamps.Num()!=Count)return false;
        for(int I=0;I<Count;++I)
        {
            auto* M=Kit.Parts[I].Get();
            if(!M||!M->IsRegistered()||M->GetNumSections()==0||!Kit.Lamps[I].IsValid()||
               M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||M->GetComponentTransform().ContainsNaN())return false;
        }
        return true;
    };
    const auto Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right,Down=EKeys::Gamepad_DPad_Down;
    const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
    const auto RB=EKeys::Gamepad_RightShoulder;
    if(At(.10f))
    {
        F.Ready=true;P->Hero=Crew::Vale;P->Level=50;P->Shards=P->BossKills=9;P->CampaignSeed=F.Seed=757;
        P->HeroRanks.Init(0,Crew::RankSlots);P->HeroChoices.Init(0,Crew::ChoiceSlots);P->HeroPaths.Init(0,Crew::Count);
        P->Equipped=0;P->Wave=1;P->CacheWave=0;
        F.Sector();F.Spawn=999;F.Evade=90;F.Tune[5]=0;
        if(F.Bots.IsEmpty()){Stop(false);return;}
        if(F.Bots.Num()==1)F.AddBot(0);
        if(F.Bots.Num()<2){Stop(false);return;}
        for(int I=0;I<2;++I)
        {
            auto& Target=F.Bots[I];
            Target.Pos=Target.Prev=F.Nav.OnFloor(FVector(855,I?172:0,0));
            Target.Stun=Target.Attack=90;Target.HP=Target.Max=50000;Target.Variant=0;
            F.Anim(Target,1.f/60.f,0);
        }
    }
    if(T>.20f&&F.Bots.Num()<2){Stop(false);return;}
    Key(.36f,Left);Key(.55f,Y);Key(.75f,A);Key(.95f,Down);Key(1.15f,A);
    if(At(1.31f))
    {
        Check(F.Menu&&F.HeroPage&&P->Hero==Crew::Juno&&Crew::Rank(P,0)==1&&Crew::Rank(P,2)==1&&Crew::Points(P)==7,TEXT("Juno talent tree and budget"));
        Snap(TEXT("FurnaceJuno"));
    }
    Key(1.48f,RB);Key(1.68f,Down);Key(1.88f,Right);Key(2.08f,A);
    if(At(2.24f))Check(F.CrewMenu.Advanced&&Crew::Build(P).Mode==2&&Crew::Build(P).Targets==6,TEXT("Wake"));
    Key(2.39f,EKeys::Gamepad_RightTrigger);Key(2.59f,A);
    if(At(2.75f))
    {
        Check(F.Paths.Active&&P->HeroPaths[Crew::Juno]==1,TEXT("Hot edge"));
        Snap(TEXT("FurnaceCrosscut"));
    }
    Key(2.94f,B);Key(3.14f,B);Key(3.34f,B);
    if(At(3.50f))
    {
        Check(!F.Menu&&!F.Firing&&F.Ammo==P->Magazine(),TEXT("No shot from path trigger"));
        PC->SetControlRotation(FRotator::ZeroRotator);
        S.Before=FFluxShotCredit::Capture(F);
    }
    Key(3.68f,Down);
    if(At(3.84f))
    {
        Check(Physical(1)&&Kit.Spin.Pass==FurnaceLogic::EPass::Out&&Kit.Kit.Mode==2,TEXT("Disc registered and moving"));
        FFluxShotCredit Group;
        const auto Skills=P->Skills();
        auto Pulse=[&](const FFluxOffense* Shot)
        {
            Group.Multiplier(F,F.Bots[0],P->Equipped,false,0,855,F.Ammo,Skills,Shot);
        };
        Pulse(&S.Before);
        Check(!Group.FurnaceUsed&&!Kit.Spin.Charge,TEXT("Shot before cast cannot charge a newer disc"));
        for(int I=0;I<16;++I)Pulse(nullptr);
        Check(Group.FurnaceUsed&&Kit.Spin.Charge==1&&F.Paths.Window.Count==1,TEXT("Sixteen contacts from one trigger get one charge"));
    }
    if(T>=4.f&&T<=4.51f)
        PC->SetControlRotation((F.Bots[0].At(106)-F.Eye->GetComponentLocation()).Rotation());
    const float RT=T>=4.04f&&T<4.46f?1.f:0.f;
    if(T>3.65f&&T<5.f)PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_RightTriggerAxis,RT,T-Previous,1,FPlatformTime::Cycles64()));
    if(At(4.68f))
    {
        Check(Kit.Hits==2&&Kit.Spin.Charge>=2&&F.Paths.Window.Phase==SlipPaths::EPhase::Armed&&F.Ammo<P->Magazine(),TEXT("RT fire powers held blade and arms follow-up"));
        Snap(TEXT("FurnaceSpin"));
    }
    if(At(4.84f))PC->SetControlRotation(FRotator(0,180,0));
    Key(5.03f,Down);
    if(At(5.21f))
    {
        Check(F.Paths.Window.Phase==SlipPaths::EPhase::Armed&&Kit.FollowHits==0,TEXT("No target keeps armed release"));
        PC->SetControlRotation(FRotator::ZeroRotator);
    }
    Key(5.40f,Down);
    if(At(5.55f))Check(Kit.FollowHits==2&&!F.Paths.Window.Alive(P->Hero,F.Age),TEXT("Crosscut confirms two visible targets"));
    if(At(6.58f))Check(!Kit.Active()&&!Kit.Parts.Num()&&Kit.Hits==4&&Kit.Returns==2,TEXT("One hit per foe each way and retired mesh"));


    Key(6.78f,Left);Key(7.f,Y);
    if(At(7.17f))
    {
        Check(F.HeroPage&&P->Hero==Crew::Cairn&&F.HeroCD>17&&!Kit.Active()&&Crew::Points(P)==9,TEXT("Cairn inherits cooldown fraction only"));
        Snap(TEXT("FurnaceCairn"));
    }
    Key(7.36f,RB);Key(7.56f,EKeys::Gamepad_DPad_Up);Key(7.76f,A);
    if(At(7.93f))
    {
        Check(Crew::Build(P).Mode==1&&Crew::Build(P).Capacity==2,TEXT("Punch"));
        Snap(TEXT("FurnacePunch"));
    }
    Key(8.11f,EKeys::P);Key(8.31f,A);
    if(At(8.49f))
    {
        Check(F.Paths.Active&&P->HeroPaths[Crew::Cairn]==1,TEXT("Spotter on controller and keyboard"));
        Snap(TEXT("FurnaceSkyfall"));
    }
    Key(8.69f,B);Key(8.89f,B);Key(9.09f,B);
    if(At(9.27f))
    {
        Check(!F.Menu&&F.HeroCD>0,TEXT("Switching never made a free cast"));
        F.HeroCD=0;
        PC->SetControlRotation(FRotator::ZeroRotator);
    }
    Key(9.46f,EKeys::Z);
    if(At(9.75f))
    {
        Check(Kit.Deployed&&Physical(3)&&Kit.Kit.Mode==1&&Kit.Rack.Fired==0,TEXT("Registered base, turret, articulated barrel"));
        PC->SetControlRotation(FRotator(-10,-7,0));
    }
    if(At(10.24f))
    {
        Check(Kit.Rack.Fired==1&&Kit.Salvos.Num()==1&&!Kit.Hits,TEXT("Incoming salvo has a full warning"));
        Snap(TEXT("FurnaceTremor"));
    }
    if(At(10.5f))PC->SetControlRotation(FRotator::ZeroRotator);
    if(At(10.92f))
    {
        Check(Kit.Landings==1&&Kit.Hits==2&&Kit.Marks.Num()==2&&F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("First landing breaks armor and enables Skyfall"));
        FFluxShotCredit Group;
        const auto Skills=P->Skills();
        auto Contact=[&](){return Group.Multiplier(F,F.Bots[0],P->Equipped,false,0,855,F.Ammo,Skills);};
        const float First=Contact(),Again=Contact();
        Check(Group.FurnaceUsed&&First>Again&&FMath::IsNearlyEqual(First,Again*1.24f,.001f),TEXT("One armor bonus per trigger"));
        Snap(TEXT("FurnaceBreak"));
    }
    Key(11.10f,Down);
    if(At(11.36f))Check(!Kit.FollowHits&&Kit.Salvos.Num()==1&&Kit.Salvos[0].Manual,TEXT("Skyfall has the same fuse"));
    if(At(12.03f))Check(Kit.FollowHits==2&&Kit.Salvos.Num()==1&&!Kit.Salvos[0].Manual,TEXT("Follow-up and normal salvo resolve independently"));
    Key(12.16f,Left);
    if(At(12.33f)){S.Remaining=Kit.Time;Check(F.Menu&&F.HeroPage&&Kit.Salvos.Num()==1,TEXT("Pause with shell in flight"));}
    Key(12.53f,RB);Key(12.73f,EKeys::Gamepad_DPad_Up);Key(12.93f,Right);Key(13.13f,A);
    if(At(13.30f))
    {
        Check(Kit.Kit.Mode==1&&Crew::Build(P).Mode==2&&Crew::Build(P).Stun>0&&Kit.Time==S.Remaining,TEXT("Pending shell keeps original stats while suspended"));
        S.CooldownShare=FMath::Min(1.f,F.HeroCD/Crew::Cooldown(P));
        Snap(TEXT("FurnaceBarrage"));
    }
    // Walk from Cairn through every later operator to Vega and back. Read
    // the actual selection after each key release, including both wraps.
    for(int Step=0;Step<2*Legs;++Step)
    {
        const bool Forward=Step<Legs;
        const float When=13.49f+.32f*Step;
        Key(When,Forward?Y:EKeys::Gamepad_LeftShoulder);
        if(!At(When+.18f))continue;
        const int Expected=Step==Legs-1?0:(Forward?Crew::Cairn+Step+1:Crew::Count-1-(Step-Legs));
        const float Share=F.HeroCD/Crew::Cooldown(P);
        UE_LOG(LogTemp,Display,TEXT("Furnace roster step=%d hero=%d expected=%d share=%.6f start=%.6f"),
            Step+1,P->Hero,Expected,Share,S.CooldownShare);
        const TCHAR* Label=Step==Legs-1?TEXT("Forward roster wrap"):
            Step==Legs?TEXT("Reverse roster wrap"):TEXT("Operator change retains cooldown fraction");
        Check(F.Menu&&F.HeroPage&&P->Hero==Expected&&Share>0&&FMath::IsNearlyEqual(Share,S.CooldownShare,.0001f),Label);
        if(Step==0)Check(P->Hero==Crew::Rill&&!Kit.Active()&&!Kit.Parts.Num()&&F.Paths.Window.Hero==INDEX_NONE,TEXT("Leaving Cairn cancels cart, queued shell and marks"));
        if(Step==2*Legs-1)
        {
            Check(P->Hero==Crew::Cairn&&Crew::Build(P).Mode==2&&P->HeroPaths[Crew::Cairn]==1&&P->Shards==9,TEXT("Reverse wrap restores Cairn"));
            Check(Crew::Valid(Crew::Juno)&&P->HeroChoices[Crew::Juno*3+2]==2,TEXT("Juno build intact"));
            Stop(S.Views==9);
        }
    }
}
#endif
