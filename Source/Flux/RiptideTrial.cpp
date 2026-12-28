#include "Riptide.h"
#include "MaelVisual.h"
#include "Field.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaelstromTest,"Flux.Wardens.Maelstrom",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMaelstromTest::RunTest(const FString&)
{
    using namespace Maelstrom;
    bool Valid=true;
    for(int Type:{Kraken,Hydra})for(int Sector:{4,8,12,16,100})
    for(int Phase:{0,1})for(int Seq=0;Seq<6;++Seq)
    {
        FMonster Monster;Monster.Rage=Phase!=0;
        const auto WindTime=Monster.Begin(Type,Seq,Sector,Sector>=8);
        Valid&=WindTime>1.34f&&Monster.First()==-1;
        const auto First=Monster.Reveal(0);
        Valid&=CountBits(First)==1&&Monster.Reveal(0)==0;
        Monster.Reveal(.46f);
        Valid&=Monster.Want==Monster.Lit&&Monster.Weave(1)==-1&&Monster.Weave(1)==-1;
        Valid&=Monster.Weave(3)==Monster.First()&&Monster.Weave(2)==-1;
        while(Monster.First()!=-1)
        {
            const int I=Monster.First();
            Valid&=Socket(Type,BodyIndex(Type,I))==I;
            if(!Monster.Sever(I))return false;
            Valid&=!Monster.Sever(I);
        }
        Valid&=Monster.Complete()&&Monster.Severs==CountBits(Monster.Want);
        Monster.ResetCast();Valid&=!Monster.Charging()&&!Monster.Complete()&&!Monster.Sever(0);
    }
    TestTrue(TEXT("each stroke lights once, counters transfer and stale lamps expire"),Valid);
    for(int Hz:{20,30,60,120,240})
    {
        bool Hit=false;
        for(int I=1;I<=Hz;++I)
        {
            auto Start=Reach(double(I-1)/Hz,1711.),End=Reach(double(I)/Hz,1711.);
            Hit|=Cross(Start,End,997.,0.,97.);
            Valid&=!Cross(Start,End,997.,0.,148.)&&!Cross(Start,End,997.,132.,97.);
        }
        Valid&=Hit;
    }
    TestTrue(TEXT("jump and center gap clear a frame swept lash"),Valid);
    return Valid;
}
#endif

void FluxMaelstromTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace Maelstrom;
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<AActor> Wreck;
        FVector Base=FVector::ZeroVector;
        int Fight=0,Stage=0,Count=0,Views=0,Clip=0,NextSeed=757,Attempts=0;
        float Begin=0,Shot=-99,HP=0;
        bool Done=false,Positioned=false;
    };
    static FStudy S;
    if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
    if(S.Done||F.Clock<.2f)return;
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("LegacyMael"));
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Go=[&](int Next){S.Stage=Next;S.Begin=F.Clock;};
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++S.Count;
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Maelstrom FAILED %s phase=%d time=%.3f hp=%.2f shots=%d"),
            What,S.Stage,F.Clock,S.HP,S.Views);
    };
    auto Finish=[&]()
    {
        if(S.Wall.IsValid())S.Wall->DestroyComponent();
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Maelstrom complete %s mode=%s checks=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Old?TEXT("classic"):TEXT("riptide"),S.Count,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto Capture=[&](int Index,const TCHAR* Name)
    {
        if(Index!=S.Views)return;
        if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++S.Views;
    };
    if(F.Clock>48||F.Proof.Active||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("offscreen timeout or unexpected profile"));Finish();return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));};
    auto Cover=[&]()
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Box->SetBoxExtent(FVector(12,1110,580));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocation(S.Base+FVector(572,0,112));
        Box->RegisterComponent();S.Wall=Box;
    };
    auto Kit=[&](int Id)
    {
        F.P->Owned.AddUnique(Id);F.P->GunXP[Id]=0;F.P->Rolls[Id]=FFluxRoll{};
        F.P->Equipped=Id;F.Equip();F.FillMag();F.Swap=F.Fire=F.Kick=0;F.BlockTrigger=false;
    };
    auto EndFight=[&]()
    {
        S.Wreck=F.Bots[0].Actor;
        F.Damage(0,1.e7f);
        Check(F.Bots.IsEmpty()&&F.Left==1&&F.Spawn>0&&F.Spawn<=.31f&&F.Wrecks.Num()==1,
              TEXT("warden removed and reinforcements queued"));
        // Keep the isolated combat fixture clear while the wreck animation runs.
        F.Spawn=999.f;
        Go(9);
    };
    const int Type=S.Fight==0?Kraken:Hydra;
    if(S.Stage==0)
    {
        int Seed=S.NextSeed;
        for(;Seed<5000&&FluxRun::Encounter(Seed,8)!=Type;++Seed){}
        Check(Seed<5000,TEXT("natural witness"));
        F.Ready=true;F.P->Wave=8;F.Seed=F.P->CampaignSeed=Seed;
        F.P->CacheWave=0;F.Sector();F.P->CacheMask=5;F.Sector();
        Check(F.HasBoss&&F.BossType==Type&&F.Bots.Num()==1&&F.P->CacheMask==5,TEXT("same campaign witness and redeploy"));
        if(F.TrialFail){Finish();return;}
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& Item:F.Supplies)Item.Actor->Destroy();
        F.Supplies.Reset();
        auto OpenLane=[&](const FVector& P)
        {
            // The uncut side can land 7.44 m behind the pawn. Make sure
            // both floor traces and the full fan fit, including the half
            // behind the viewpoint. Terrain denial has its own cover test.
            for(int X:{-890,-744,-372,0,372,744,1200})for(int Y:{-650,-446,0,446,650})
                if(!F.Nav.Walkable(P+FVector(X,Y,0))||FMath::Abs(F.Nav.OnFloor(P+FVector(X,Y,0)).Z)>1.)return false;
            const auto Query=FCollisionQueryParams(NAME_None,false,&F);
            const auto Room=FCollisionShape::MakeBox(FVector(1410,785,292));
            for(auto Channel:{ECC_Pawn,ECC_Visibility})
                if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(392,0,303),FQuat::Identity,Channel,Room,Query))return false;
            S.Base=P;return true;
        };
        bool Ok=OpenLane(FVector::ZeroVector);
        for(int I=0;!Ok&&I<900;++I)Ok=OpenLane(FVector(512*((I%30)-15),512*((I/30)-15),0));
        if(!Ok)
        {
            // Some layouts lack a flat, 28 m x 16 m rectangle. Keep their collision
            // intact and use the next natural campaign draw of this same warden.
            if(++S.Attempts>=16){Check(false,TEXT("open runway"));Finish();return;}
            UE_LOG(LogTemp,Display,TEXT("Maelstrom confined district %s seed %d"),*F.District,Seed);
            S.NextSeed=Seed+1;return;
        }
        S.NextSeed=757;S.Attempts=0;
        UE_LOG(LogTemp,Display,TEXT("Maelstrom runway %s seed %d"),*F.District,Seed);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        auto& Boss=F.Bots[0];
        Boss.Turn=180;Boss.Attack=.72f;S.Shot=-99;S.Positioned=false;
        Boss.Prev=Boss.Pos=S.Base+FVector(1130,0,0);
        F.Anim(Boss,1.f/60,0);
        Check(Boss.Mael.IsValid()!=Old&&Wildhunt::SampleCount(Boss)==(Old?4:Samples),TEXT("selected rig and samples"));
        S.HP=Boss.Max;
        // Both bodies receive the same single wave-eight Warden uplift as
        // Titan. Check the numerical value independently of the pact helper.
        const float CampaignMax=(Type==Kraken?1100.f:1240.f)*(1.f+.088f*7)*1.44f;
        Check(FMath::IsNearlyEqual(S.HP,CampaignMax,.1f)&&Boss.HP==Boss.Max,
              TEXT("wave-eight Warden health after redeploy"));
        if(!Old)
        {
            Fit(F,Boss,2.f);
            Check(Boss.Scale==Boss.Surge.Full,TEXT("full rig in open space"));
            Check(CanStrafe(F,Boss,FVector(0,6,0)),TEXT("open strafe lane"));
        }
        Kit(1);Go(1);
    }
    if(F.TrialFail){Finish();return;}
    F.SavePending=false;F.ToastTime=0;
    const float T=F.Clock-S.Begin;
    if(S.Stage==9)
    {
        if(T<1.08f)return;
        Check(F.Bots.IsEmpty()&&!S.Wreck.IsValid()&&F.Wrecks.IsEmpty(),TEXT("dead rig released"));
        if(++S.Fight==2)
        {
            Check(S.Views==(Old?2:10),TEXT("gallery complete"));Finish();
        }
        else Go(0);
        return;
    }
    if(F.Bots.Num()!=1){Check(false,TEXT("isolated warden"));Finish();return;}
    auto& B=F.Bots[0];
    const bool K=Type==Kraken;
    if(Old)
    {
        PC->SetControlRotation((B.At(132)-F.Eye->GetComponentLocation()).Rotation());
        if(T>.45f)Capture(S.Fight,K?TEXT("MaelOldKraken"):TEXT("MaelOldHydra"));
        if(B.Pattern>=1)
        {
            Check(!B.Mael&&!B.Surge.Initiated&&F.Zones.Num()>=3&&(K||F.Bolts.Num()>=6),TEXT("classic opening volley"));
            EndFight();
        }
        return;
    }
    auto& R=B.Surge;
    const int View=S.Fight*5;
    FVector Target=B.At(128);
    float Trigger=0,Zoom=0;
    if(S.Stage==1)
    {
        const int I=K?0:1;
        Target=MaelVisual::Target(B,I);Zoom=1;
        if(B.Wind>0&&R.Charge>.34f&&!S.Positioned)
        {
            Check(R.Lit==(K?3:7)&&R.Marked(I),TEXT("successive active joints"));
            const auto Body=Wildhunt::Sample(B,BodyIndex(Type,I));
            Check(Body.Center.Equals(Target,.05)&&Body.Critical&&Body.Radius>17,TEXT("controller socket and damage sample agree"));
            Capture(View,K?TEXT("MaelUndertow"):TEXT("MaelTrident"));
            auto Saved=F.PadFeel;
            const float Tune=F.Tune[5],OldAim=F.Aim;
            F.Tune[5]=F.Aim=1.f;
            F.PadFeel.MoveRaw={0,.85};F.PadFeel.LookRaw={};
            F.PadFeel.BlockLeft=F.PadFeel.BlockMove=F.PadFeel.BlockLook=false;
            F.PadFeel.Config.V[FluxPad::AssistGain]=1;F.PadFeel.Config.V[FluxPad::Mode]=1;
            auto Probe=[&]()
            {
                auto View=(Target-F.Eye->GetComponentLocation()).Rotation();View.Yaw+=.64;
                F.PadFeel.Assist(F,View,1.f/60,true);return F.PadFeel.Assisted;
            };
            bool Pull=Probe();F.PadFeel.Config.V[FluxPad::AssistGain]=0;Pull&=!Probe();
            F.PadFeel.Config.V[FluxPad::AssistGain]=1;Cover();Pull&=!Probe();S.Wall->DestroyComponent();
            F.PadFeel=Saved;F.Tune[5]=Tune;F.Aim=OldAim;
            Check(Pull,TEXT("assist respects gain and cover"));S.Positioned=true;
        }
        if(B.Wind>0&&R.Charge>.55f&&S.Shot<0)S.Shot=F.Clock;
        if(F.Clock-S.Shot<.062f)Trigger=1;
        if(R.Severs==1)
        {
            Check(!R.Interrupts&&R.Broken==Bit(I)&&F.Ammo<F.P->Magazine()&&B.HP<S.HP,TEXT("pad gun cuts one live lane"));
            Go(2);
        }
        else if(B.Pattern>0)Check(false,TEXT("missed first socket"));
    }
    else if(S.Stage==2)
    {
        if(T>.15f)Capture(View+1,K?TEXT("MaelHalfRow"):TEXT("MaelSafeLane"));
        if(B.Pattern==1)
        {
            UE_LOG(LogTemp,Display,TEXT("Maelstrom opening type=%d salvos=%d denied=%d zones=%d bolts=%d"),
                B.Type,R.Salvos,R.Denied,F.Zones.Num(),F.Bolts.Num());
            Check(R.Salvos==(K?2:6)&&F.Zones.Num()==2&&F.Bolts.Num()==(K?0:4),TEXT("only surviving lanes fire"));
            Check(F.GetVelocity().Size2D()<45,TEXT("cut coil prevents involuntary launch"));
            S.Shot=-99;Go(3);
        }
    }
    else if(S.Stage==3)
    {
        if(T>.14f)Capture(View+2,K?TEXT("MaelPool"):TEXT("MaelFan"));
        Zoom=1;Target=MaelVisual::Target(B,0);
        if(B.Wind>0&&R.Charge>.50f&&S.Shot<0)S.Shot=F.Clock;
        if(F.Clock-S.Shot<.062f)Trigger=1;
        if(R.Interrupts>0)
        {
            Check(R.Severs==2&&B.Wind<=0&&B.Exposure>0&&R.Open>0&&B.Pattern==2,TEXT("second pad shot interrupts"));
            Check(!Cut(F,B,4)&&!Active(B),TEXT("stale socket refused"));Go(4);
        }
        else if(B.Pattern>1)Check(false,TEXT("missed second socket"));
    }
    else if(S.Stage==4)
    {
        if(T>.14f)Capture(View+3,K?TEXT("MaelKrakenExposed"):TEXT("MaelHydraExposed"));
        Target=B.At(112);
        if(B.Wind>0&&R.Charge>.22f)
        {
            Check(F.Magic.Cast(F,0),TEXT("first school cast"));
            Check(F.Magic.Cast(F,1),TEXT("second school cast"));Go(5);
        }
    }
    else if(S.Stage==5)
    {
        if(R.Assists==1)
        {
            Check(R.Severs==3&&R.Interrupts==2,TEXT("two schools interrupt a single light"));
            // Isolate a late enraged pattern without skipping the controller sequence.
            if(!B.Enraged)F.Damage(0,B.HP-B.Max*.44f);
            Check(B.Enraged&&B.HP>0,TEXT("responsive half health transition"));
            B.Stun=0;B.Attack=.32f;B.Pattern=1;F.P->Wave=24;
            R.Open=0;B.Exposure=0;S.Clip=R.Salvos;Go(6);
        }
        else if(T>1.45f)Check(false,TEXT("paired spell contacts"));
    }
    else if(S.Stage==6)
    {
        if(R.Charge>.61f&&!K&&!S.Wall.IsValid())Cover();
        if(B.Pattern==2)
        {
            if(K)
            {
                Check(R.Travel>0&&R.Primed==3,TEXT("two running waves"));
                Go(7);
            }
            else
            {
                Check(R.Denied>=6&&R.Salvos==S.Clip,TEXT("physical cover eats late crossfire"));
                if(S.Wall.IsValid())S.Wall->DestroyComponent();
                B.Attack=.24f;Go(7);
            }
        }
    }
    else if(S.Stage==7)
    {
        if(K&&T>.36f)Capture(View+4,TEXT("MaelCrest"));
        if(!K&&R.Charge>.54f)Capture(View+4,TEXT("MaelChorus"));
        if((K&&T>1.03f)||(!K&&B.Pattern==3))
        {
            if(K)Check(R.Travel<=0&&R.Contacts==0,TEXT("standing in the crest gap is safe"));
            else Check(R.Salvos>=S.Clip+6,TEXT("enraged double chorus"));
            F.P->Wave=8;EndFight();return;
        }
    }
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom);
    if(F.TrialFail)Finish();
#endif
}
