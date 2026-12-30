#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// Uses the transient trial profile. Do not touch the player's save or controls.
void FluxCanticleTrial(AField& F,APlayerController& PC,float Previous)
{
    struct FCase
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Wall;
        int Checks=0,Views=0,Passes=0,Total=0;
        bool Done=false;
    };
    static FCase Run;
    if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
    if(Run.Done)return;
    const auto* Args=FCommandLine::Get();
    auto Finish=[&](bool Success){
        if(Run.Wall.IsValid())Run.Wall->Destroy();
        Run.Done=true;
        F.TrialFail|=!Success;
        if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Canticles complete FAIL checks=%d t=%.2f"),Run.Checks,F.Clock);}
        else{UE_LOG(LogTemp,Display,TEXT("Canticles complete PASS checks=%d schools=%d views=%d contacts=%d"),Run.Checks,Run.Passes,Run.Views,Run.Total);}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!F.Eye||
        F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||F.Dead||
        F.TrialFail||F.Clock>27||!FParse::Param(Args,TEXT("FluxCanticles"))||
        !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen")))
    {Finish(false);return;}
    auto& P=*F.P;
    auto& M=F.Magic;
    auto& Song=M.Canticle;
    auto At=[&](float T){return Previous<T&&F.Clock>=T;};
    auto Check=[&](bool Ok,const TCHAR* What){
        ++Run.Checks;
        if(!Ok){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Canticles FAIL %s t=%.2f left=%d right=%d hero=%.2f primed=%d procs=%d hits=%d meshes=%d"),
                What,F.Clock,P.SpellSlot(0),P.SpellSlot(1),F.HeroCD,Song.Clock.Ready,Song.Releases,Song.Hits,Song.Pieces());
        }
        return Ok;
    };
    auto Snap=[&](const FString& Name){
        ++Run.Views;
        if(FParse::Param(Args,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Canticle"))+Name+TEXT(".png")),false,false);
    };
    // Match the combat fixture used by the partner trials.
    auto Begin=[&](int Last){
        const int First=Last==0?1:0;
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=8;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;
        P.EquipSpell(0,First);P.EquipSpell(1,Last);
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
        PC.SetControlRotation(FRotator::ZeroRotator);
        if(!Check(F.Bots.Num()>0&&!Song.Active()&&!Song.Clock.Open()&&!Song.Pieces(),TEXT("clean sector")))return false;
        auto& V=F.Bots[0];
        V.Stun=88.f;V.Attack=99;V.Pos=V.Prev=F.Nav.OnFloor(FVector(920,0,0));
        V.HP=V.Max=25000;V.Turn=180;F.Anim(V,.016f,0);
        M.Mana=M.MaxMana;
        return true;
    };
    if(At(.24f))for(int I=0;I<8;++I)P.AwardSpellXP(I,410);
    for(int I=0;I<8;++I)
    {
        const float T=.32f+I*2.34f;
        if(At(T)&&!Begin(I))return;
        if(At(T+.22f))
        {
            const auto First=P.SpellSlot(0);
            F.UseSpell(0);
            Check(M.Casts[First]==1&&Song.Clock.Open()&&!Song.Clock.Ready&&Song.Releases==0,TEXT("paid opener"));
            Check(!M.Cast(F,First)&&!Song.Clock.Ready,TEXT("opener cooldown"));
            F.HeroCD=.1f;F.HeroCast();
            Check(!Song.Clock.Ready,TEXT("power on cooldown ignored"));
            F.HeroCD=0;
            if(!I)Snap(TEXT("Lead"));
        }
        if(At(T+.52f))
        {
            F.HeroCast();
            Check(F.HeroCD>0&&Song.Clock.Ready&&Song.Clock.Bonus,TEXT("actual operator activation"));
            const double Remaining=Song.Clock.Left;
            F.Menu=true;M.Tick(F,11.f);F.Menu=false;
            Check(Song.Clock.Left==Remaining,TEXT("pause freezes chain"));
            const float MP=M.Mana;
            M.Mana=0.f;Check(!M.Cast(F,I)&&Song.Clock.Ready,TEXT("invalid cast does not consume chain"));M.Mana=MP;
            if(!I)Snap(TEXT("Power"));
        }
        if(At(T+.89f))
        {
            F.UseSpell(1);
            if(!Check(M.Casts[I]==1&&Song.Active()&&Song.Verse.Master&&Song.Verse.Finish==I&&
                !Song.Clock.Open()&&Song.Releases==1&&Song.Pieces()>0,TEXT("master release")))return;
            Check(!M.Cast(F,I)&&Song.Releases==1,TEXT("cannot double spend"));
            if(I==5)
            {
                auto Bolt=[&](float Speed,bool Protected)
                {
                    const FVector Start=F.GetActorLocation()+FVector(360,0,0);
                    F.Bolt(Start,Start+FVector(Speed,0,0),FMath::Abs(Speed),0.f);
                    F.Bolts.Last().StitchProtected=Protected;
                };
                Bolt(-210,false);Bolt(210,false);Bolt(-210,true);
                Song.Tick(F,.02f);
                Check(Song.Stops==1&&F.Bolts.Num()==2&&Song.Hits==1,TEXT("only exposed incoming bolts reflected"));
                for(auto& Remaining:F.Bolts)F.Recycle(Remaining.Orb);
                F.Bolts.Reset();
            }
        }
        if(At(T+1.11f))Snap(FString::Printf(TEXT("School%d"),I));
        if(At(T+2.12f))
        {
            Check(Song.Hits>0&&Song.Releases==1&&Song.Pulses>0&&M.Casts[I]==1&&
                M.Casts[P.SpellSlot(0)]==1&&!Song.Clock.Open(),TEXT("combat hit without recursive cast"));
            Run.Total+=Song.Hits;++Run.Passes;
        }
    }
    // Trap a paid fireball on our side of an opaque wall. The falling
    // meteor is close enough to hit the dummy, but cannot see through it.
    if(At(19.11f)&&!Begin(1))return;
    if(At(19.36f))
    {
        F.UseSpell(0);F.HeroCast();
        AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
        if(!Check(IsValid(Wall),TEXT("cover actor")))return;
        Run.Wall=Wall;
        auto* B=NewObject<UBoxComponent>(Wall);
        Wall->SetRootComponent(B);B->SetBoxExtent(FVector(20,1100,600));
        B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        B->SetCollisionResponseToAllChannels(ECR_Ignore);
        B->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        B->SetGenerateOverlapEvents(false);B->RegisterComponent();
        Wall->SetActorLocation(FVector(694,0,160));
        F.UseSpell(1);
        Check(Song.Active()&&Song.Releases==1,TEXT("cast toward wall"));
    }
    if(At(20.55f))
    {
        Check(Song.Pulses==3&&!Song.Hits,TEXT("wall blocks every meteor"));
        if(Run.Wall.IsValid())Run.Wall->Destroy();
        Run.Wall.Reset();
        F.Menu=true;F.Tree=true;F.Node=60;F.School=3;
        Snap(TEXT("Book"));
    }
    if(At(20.98f))
    {
        F.Menu=F.Tree=false;
        if(!Begin(3))return;
        F.Practice=true;F.UseSpell(0);F.Practice=false;
        Check(!Song.Clock.Open()&&!Song.Active(),TEXT("practice isolation"));
        M.Cooldown[0]=0;M.Mana=M.MaxMana;
    }
    if(At(21.22f))
    {
        F.UseSpell(0);F.HeroCast();F.UseSpell(1);
        Check(Song.Active()&&Song.Pieces()==3,TEXT("active hawk"));
        F.ReturnHome();
        Check(!F.Ready&&!Song.Active()&&!Song.Clock.Open()&&!Song.Pieces()&&!Song.Score,TEXT("return to title cleanup"));
    }
    // Play the actual controller chord with the right bumper also bound
    // to melee. The spell modifier must still win over strike and nova.
    if(At(21.46f))
    {
        P.Edges.Layout=2;
        if(!Begin(1))return;
    }
    if(F.Clock>21.55f)
    {
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        auto Tap=[&](FKey Key,float T)
        {
            if(At(T)||At(T+.08f))
                PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        const float LT=F.Clock>=21.75f&&F.Clock<23.33f?1.f:0.f;
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,LT,F.Clock-Previous,1,FPlatformTime::Cycles64()));
        Tap(EKeys::Gamepad_LeftShoulder,22.02f);
        Tap(EKeys::Gamepad_DPad_Down,22.47f);
        Tap(EKeys::Gamepad_RightShoulder,22.98f);
        if(At(22.24f))
        {
            Check(M.Casts[0]==1&&Song.Clock.Open()&&F.Heal<=0,TEXT("LT + LB opens"));
            const auto View=Counterpoint::Stats(F);
            Check(View.Live&&View.Marks>0&&View.Marks<=4,TEXT("visible prime timer"));
            Snap(TEXT("Prime"));
        }
        if(At(22.78f))Check(F.HeroCD>0&&Song.Clock.Ready,TEXT("D-pad down primes"));
        if(At(23.19f))Check(M.Casts[1]==1&&Song.Active()&&Song.Releases==1&&F.Pulse<=0,TEXT("LT + RB closes"));
        if(At(23.44f))
        {
            const auto View=Counterpoint::Stats(F);
            Check(View.Live&&View.Pairs>0&&View.Quads>=2&&View.Peak<=16,TEXT("two-colour reaction"));
            Snap(TEXT("Plasma"));
        }
        if(At(24.58f))
        {
            Check(Song.Hits>0&&!Song.Active()&&!Song.Pieces()&&!Song.Clock.Open(),TEXT("gamepad release and cleanup"));
            Finish(Run.Passes==8&&Run.Views==13);
        }
    }
}
#endif
