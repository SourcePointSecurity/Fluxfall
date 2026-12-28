#include "FieldOps.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFoundryHoldTest,"Flux.Operations.Foundry",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFoundryHoldTest::RunTest(const FString& Parameters)
{
    using namespace Ironwork;
    bool Fair=true,Banked=true,Loss=true;
    for(int Rate:{20,30,60,120})for(int Mode:{0,1})for(int End=1;End<=3;++End)
    {
        const float Dt=1.f/Rate;
        FHeat H;
        Fair&=H.Start(Mode>0)&&!H.Start(true);
        FCheck C{true,false,true,true,false,0,9};
        for(int N=1;N<=End;++N)
        {
            C.Pad=1;
            bool Told=false,Hot=false;
            for(int I=0;I<Rate*15;++I)
            {
                H.Step(Dt,C);
                if(!H.Work())break;
                if(H.Warn())Told=true;
                if(H.Vent()){Fair&=Told;Hot=true;}
                if(H.Age>2.f&&H.Proof<Required(N))H.Interrupt(true);
            }
            Fair&=Hot&&H.Stake==N&&H.Incoming()==1.f&&H.Reload()==1.f;
            if(N==3)break;
            for(int I=0;I<Rate;++I)H.Step(Dt,C);
            Fair&=!H.Released&&H.Phase==EPhase::Offer;
            C.Pad=0;H.Step(Dt,C);
            C.Pad=N==End?-1:1;
            C.Ground=false;
            for(int I=0;I<Rate;++I)H.Step(Dt,C);
            Fair&=H.Hold==0&&H.Phase==EPhase::Offer;
            C.Ground=true;
            for(int I=0;I<Rate&&H.Phase==EPhase::Offer;++I)H.Step(Dt,C);
        }
        auto Wrong=H;auto Again=H;
        Banked&=!Wrong.Claim(1,2,false,true)&&!Again.Claim(1,1,true,true);
        Banked&=H.Claim(1,1,false,true)&&!H.Claim(1,1,false,true)&&H.Stake==End;
        FHeat Dry;Dry.Start(false);Dry.Step(Dt,{true,true,true,true,false,0,9});
        for(int J=0;J<3;++J)Dry.Drain(EJob::Ram);
        Dry.Step(Dt,C);
        Loss&=Dry.Reason==EReason::Overheat&&Dry.Phase==EPhase::Miss&&!Dry.Claim(3,3,false,true);
        FHeat Late;Late.Start(false);Late.Step(25.f,{false,false,true,true,false,0,9});
        Loss&=Late.Reason==EReason::Late&&Late.Phase==EPhase::Miss;
    }
    TestTrue(TEXT("Both doctrines expose a warning and a fresh grounded choice"),Fair);
    TestTrue(TEXT("Only one settlement in the originating district"),Banked);
    TestTrue(TEXT("Timeout and pressure remove the stake"),Loss);
    bool Separate=true;
    auto* Profile=NewObject<UFluxSave>();
    Profile->CampaignSeed=757;Profile->Wave=9;
    for(int32 Trail:{-2,2,9})for(int32 Hold:{-1,0,1,2,3,4})for(int32 Past:{0,1,2,3})
    {
        Profile->TrailWave=9-(Past&1);Profile->TrailTier=Trail;
        Profile->FoundryWave=9-((Past>>1)&1);Profile->FoundryTier=Hold;
        Profile->Normalize();
        const bool Valid=!(Past&2)&&Hold>=1&&Hold<=3;
        Separate&=Profile->TrailTier==((Past&1)?0:FMath::Clamp(Trail,0,3))&&
            Profile->FoundryTier==(Valid?Hold:0)&&Profile->FoundryWave==(Valid?9:0);
    }
    TestTrue(TEXT("Trail and Foundry rewards migrate independently"),Separate);
    return Fair&&Banked&&Loss&&Separate;
}
#endif

void FluxFieldOpsTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    using namespace Ironwork;
    struct FPlot
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Enemy;
        FFluxNav Guide;
        FVector Last=FVector::ZeroVector;
        FKey Held;
        float Release=0,Begin=0,Control=0,Sent=0,Loss=0,Anchor=0;
        double Travel=0;
        int Step=0,Run=0,Shots=0,Start=0,Round=0,Ammo=0,Links=0,Proofs=0;
        bool Done=false,Powered=false,Charged=false,Active=false,Over=false,Triggered=false;
    };
    static FPlot T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FPlot{};T.Owner=&F;}
    if(T.Done||F.Clock<.22f)return;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto& O=F.Foundry;
    auto& H=O.Heat;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Here=F.GetActorLocation();
    auto KeyEvent=[&](FKey Key,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Event,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    if(T.Held.IsValid()&&T.Release<=F.Clock){KeyEvent(T.Held,IE_Released);T.Held=FKey();}
    auto Exit=[&]()
    {
        if(T.Held.IsValid())KeyEvent(T.Held,IE_Released);
        T.Done=true;
        UE_LOG(LogTemp,Display,TEXT("FieldOps complete %s shots=%d walked=%.2fm links=%d stops=%d t=%.3f"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Shots,T.Travel*.01,T.Links,T.Proofs,F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* What)
    {
        if(OK){UE_LOG(LogTemp,Display,TEXT("FieldOps OK %s"),What);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FieldOps FAILED %s run=%d step=%d time=%.3f pos=%s press=%s phase=%d heat=%d progress=%.2f temp=%.2f told=%d broken=%d paid=%d"),
              What,T.Run,T.Step,F.Clock,*Here.ToString(),*O.Center.ToString(),int(H.Phase),H.Round,H.Progress,H.Temp,O.Links,O.Disarms,O.Banks);
        }
        return OK;
    };
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Shot=[&](const TCHAR* Name)
    {
        if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++T.Shots;
        UE_LOG(LogTemp,Display,TEXT("FieldOps shot %s"),Name);
    };
    if(F.Clock>88||F.Dead||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("requires disposable offscreen campaign and completion before timeout"));
        Exit();return;
    }
    auto Go=[&](int N){T.Step=N;T.Begin=F.Clock;};
    auto Tap=[&](FKey Key,int Next)
    {
        if(!Check(!T.Held.IsValid(),TEXT("separate button edges")))return;
        T.Held=Key;T.Release=F.Clock+.064f;KeyEvent(Key,IE_Pressed);
        Go(Next);
    };
    FVector Motion=FVector::ZeroVector;
    float Trigger=0;
    auto Look=[&](FVector Point){PC->SetControlRotation((Point-F.Eye->GetComponentLocation()).Rotation());};
    auto Drive=[&](FVector Point)
    {
        const double D=FVector::Dist2D(Here,Point);
        if(D<62.)return;
        auto Dir=(Point-Here).GetSafeNormal2D();
        if(D>487.)
        {
            T.Guide.Update(Point);
            const auto Route=T.Guide.Direction(Here);
            if(!Route.IsNearlyZero())Dir=Route;
        }
        Motion=Dir*(D>331.?.9:D>136.?.61:.35);
    };
    auto Measure=[&]()
    {
        const float Before=F.Shield;
        F.Shield=160;F.SinceHit=2;F.Evade=0;F.TakeHit(4.f);
        const float Change=160.f-F.Shield;
        F.Shield=Before;
        return Change;
    };
    const bool Key=T.Run==0;
    const float Age=F.Clock-T.Begin;
    auto Tick=[&]()
    {
        if(Age<.24f&&T.Step!=0&&T.Step!=10)return;
        switch(T.Step)
        {
        case 0:
        {
            F.Seed=P->CampaignSeed=757;F.Ready=true;F.Menu=false;
            P->Wave=T.Run==2?2:1;P->CacheWave=0;
            P->Owned.AddUnique(0);P->Equip(0);
            F.Sector();
            // Keep real nav, gear, shield, trigger, pressure and controller paths.
            // Feed the remaining ordinary spawns manually for stable timing.
            F.Spawn=999;
            if(!Check(O.Eligible(F)&&F.BossPending&&!F.HasBoss&&!F.Bots.IsEmpty(),
                TEXT("regular district and scheduled boss are untouched")))return;
            F.Bots[0].Stun=80;F.Bots[0].Attack=90;
            F.TrailHunt.Target=F.Bots[0].Actor;
            const int Left=F.Left;
            F.Left=1;
            Check(!O.Eligible(F),TEXT("two remaining opponents cannot open a hold"));
            F.Left=Left;
            T.Guide=F.Nav;T.Start=P->Alloy;T.Last=F.GetActorLocation();
            T.Round=0;T.Enemy.Reset();T.Powered=false;T.Triggered=false;
            T.Loss=Measure();
            Go(1);return;
        }
        case 1:Tap(Key?EKeys::M:EKeys::Gamepad_DPad_Right,2);return;
        case 2:
            Check(F.Menu&&F.Chart&&!O.Panel,TEXT("map opened"));
            Tap(Key?EKeys::C:EKeys::Gamepad_FaceButton_Top,3);return;
        case 3:
            Check(O.Panel&&O.Ready&&!O.Stoke&&O.Eligible(F),TEXT("safe site and guard default on map"));
            if(Key)Shot(TEXT("FoundryGuard"));
            Tap(T.Run==2?EKeys::Gamepad_DPad_Right:Key?EKeys::Left:EKeys::Gamepad_DPad_Left,4);return;
        case 4:
            Check(O.Panel&&O.Stoke==(T.Run==2),TEXT("doctrine selection stays on the sheet"));
            if(T.Run==2)Shot(TEXT("FoundryStoke"));
            Tap(Key?EKeys::SpaceBar:EKeys::Gamepad_FaceButton_Bottom,5);return;
        case 5:
            Check(!F.Menu&&!O.Panel&&O.Starts==1&&O.Rig.IsValid()&&H.Busy(),TEXT("deliberate start"));
            for(auto& Light:O.Lamps)if(!Check(Light.IsValid(),TEXT("authored signal surface loaded")))return;
            Check(O.Press->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&O.Lines.Num()>8&&O.Lines.Num()<=80,
                TEXT("nonblocking machine with bounded geometry"));
            if(Key){Tap(EKeys::M,6);return;}
            Look(O.Center+FVector(0,0,200));
            Go(10);return;
        case 6:T.Control=H.Time;Tap(EKeys::C,7);return;
        case 7:Check(O.Panel&&H.Time==T.Control,TEXT("clock paused during review"));
            Tap(EKeys::Right,8);return;
        case 8:Check(O.Panel&&O.Confirm,TEXT("explicit abandon selected"));
            Shot(TEXT("FoundryAbandon"));Tap(EKeys::SpaceBar,9);return;
        case 9:Check(!F.Menu&&H.Reason==EReason::Cancel&&!O.Banks&&!O.Rig.IsValid()&&
                !O.Eligible(F)&&P->Alloy==T.Start,TEXT("abandon closes rig without charge"));
            ++T.Run;Go(0);return;
        case 10:break;
        case 11:
        {
            const int Rank=T.Run==1?1:3;
            Check(O.Banks==1&&O.Paid(F)&&P->FoundryTier==Rank&&O.XP==Mastery(Rank)&&
                O.Spoils==Alloy(Rank,T.Run==2)&&P->Alloy>=T.Start+O.Spoils,TEXT("tier rewards separate from normal kills"));
            Check(O.Spins==Rank-1&&O.Moves>0&&O.Links>0&&O.Disarms>0&&T.Triggered&&O.Vents>0&&
                !O.Rig.IsValid()&&!O.Lines.Num()&&F.BossPending,TEXT("real siphon shot, movement, vent and cleanup"));
            Check(Rank==3?O.WinId>=0&&P->Owned.Contains(O.WinId):O.WinId<0,TEXT("normal permanent gear on final heat only"));
            T.Links+=O.Links;T.Proofs+=O.Proofs;
            Shot(Rank==3?TEXT("FoundryJackpot"):TEXT("FoundryBank"));
            Go(12);return;
        }
        case 12:
        {
            const int Total=P->Alloy;
            F.Sector();
            Check(!O.Eligible(F)&&O.Paid(F)&&P->Alloy==Total&&!O.Rig.IsValid(),TEXT("same-wave redeploy keeps payment stamp"));
            if(T.Run==1){++T.Run;Go(0);return;}
            Check(T.Shots>=9&&T.Travel>3000.&&T.Links>=5&&T.Over,TEXT("full gallery, controller distance and hot lane"));
            Exit();return;
        }
        default:Check(false,TEXT("invalid step"));return;
        }
        T.Travel+=FVector::Dist2D(T.Last,Here);T.Last=Here;
        if(H.Phase==EPhase::Claimed){Go(11);return;}
        if(!H.Busy()){Check(false,TEXT("hold ended before award"));return;}
        if(O.Lines.Num()>80){Check(false,TEXT("effect pool budget"));return;}
        const double Gap=FVector::Dist2D(Here,O.Center);
        const FVector High=O.Center+FVector(0,0,196);
        if(H.Phase==EPhase::Travel)
        {
            Look(High);
            if(!T.Active&&Gap<1710.){Shot(TEXT("FoundryApproach"));T.Active=true;}
            Drive(O.Center);
            return;
        }
        if(H.Phase==EPhase::Offer)
        {
            const int Sign=T.Run==1?-1:1;
            const auto Goal=O.Socket(Sign);
            if(!T.Charged&&H.Age>.24f)
            {
                Shot(TEXT("FoundryOffer"));T.Charged=true;
            }
            Look(Goal+FVector(0,0,90));
            if(!H.Released)Drive(O.Center);
            else if(H.Age>.55f)Drive(Goal);
            return;
        }
        if(!T.Powered&&H.Power)
        {
            const auto Actual=Measure();
            Check(T.Loss>0&&FMath::Abs(Actual-T.Loss*(H.Stoke?1.15f:.8f))<.01f&&
                H.Reload()==(H.Stoke?1.45f:1.f),TEXT("real shield absorption and doctrine reload factor"));
            T.Powered=true;
        }
        if(T.Round!=H.Round)
        {
            T.Round=H.Round;T.Anchor=F.Clock;
            UE_LOG(LogTemp,Display,TEXT("FieldOps run=%d heat=%d position=%s"),T.Run,T.Round,*Here.ToString());
        }
        if(Gap>94.)Drive(O.Center);
        // The first tagged enemy stays in reserve. Sappers use standard
        // AddBot(), targeting, steering, attacks and hit resolution.
        auto* Shooter=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==T.Enemy.Get();});
        if(!Shooter&&H.Proof<Required(H.Round)&&Gap<125.&&F.Left>0)
        {
            F.AddBot(1);
            auto& B=F.Bots.Last();
            T.Enemy=B.Actor;Shooter=&B;
            B.Pos=O.Center+O.Axis*527.;
            B.Attack=3.3f;
            F.Anim(B,.016f,0);
            T.Sent=F.Clock;
        }
        if(Shooter)
        {
            Look(Wildhunt::Body(*Shooter));
            if(O.Carrier.Get()==Shooter->Actor&&O.Tell>0)
            {
                if(!T.Triggered&&O.Tell<1.51f)
                {
                    Shot(T.Run==1?TEXT("FoundrySiphon"):TEXT("FoundryRupture"));
                    T.Triggered=true;
                }
                if(O.Tell<1.26f)Trigger=1.f;
            }
            // If the flank is behind hard cover let this target re-enter
            // ordinary combat. A local takedown is also a legal stop.
            else if(F.Clock-T.Sent>4.f&&H.Proof<Required(H.Round))Trigger=1.f;
        }
        else Look(High+O.Axis*308.);
        if(H.Vent()&&!T.Over&&H.Beat()>2.94f)
        {
            Look(O.Socket(H.Side())+FVector(0,0,78));
            if(H.Beat()>3.13f){Shot(TEXT("FoundryVent"));T.Over=true;}
        }
        if(T.Run==2&&H.Round==3&&H.Age>1.14f&&T.Anchor>0)
        {
            Shot(TEXT("FoundryFinal"));T.Anchor=-1;
        }
    };
    Tick();
    if(F.TrialFail&&!T.Done){Exit();return;}
    const auto Local=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
    auto Raw=[&](double V)
    {
        if(FMath::Abs(V)<.002)return 0.f;
        return FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));
    };
    Axis(EKeys::Gamepad_LeftY,Raw(Local.X));Axis(EKeys::Gamepad_LeftX,Raw(Local.Y));
    Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
#endif
}
