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

void FluxRecastTrial(AField& F,float Previous)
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
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Args=FCommandLine::Get();
    auto Finish=[&](bool Success){
        if(Run.Wall.IsValid())Run.Wall->Destroy();
        Run.Done=true;
        F.TrialFail|=!Success;
        UE_LOG(LogTemp,Display,TEXT("Recasts complete %s checks=%d schools=%d views=%d contacts=%d t=%.2f"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Checks,Run.Passes,Run.Views,Run.Total,F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!PC||!F.Eye||
        F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||F.Dead||
        F.TrialFail||F.Clock>26||!FParse::Param(Args,TEXT("FluxRecasts"))||
        !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen")))
    {Finish(false);return;}
    auto& P=*F.P;
    auto& M=F.Magic;
    auto& Left=M.Recasts[0];
    auto& Right=M.Recasts[1];
    auto At=[&](float T){return Previous<T&&F.Clock>=T;};
    auto Check=[&](bool OK,const TCHAR* What){
        ++Run.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("Recasts FAIL %s t=%.2f slots=%d,%d paid=%d/%d hits=%d/%d beats=%d/%d remaining=%.3f/%.3f"),
                What,F.Clock,P.SpellSlot(0),P.SpellSlot(1),Left.Releases,Right.Releases,Left.Hits,Right.Hits,
                Left.Beats,Right.Beats,Left.Offer.Remaining,Right.Offer.Remaining);
            Finish(false);
        }
        return OK;
    };
    auto Snap=[&](const FString& Name){
        ++Run.Views;
        if(FParse::Param(Args,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Recast"))+Name+TEXT(".png")),false,false);
    };
    auto Begin=[&](int Id,bool FreshSector=false){
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=8;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;
        P.EquipSpell(0,Id%2?0:Id);P.EquipSpell(1,Id%2?Id:1);
        // Keep one arena for the eight school probes. Rebuilding a city every
        // 109 frames queues unrelated scene uploads during the FX stress test.
        // Exercise the real sector teardown again before the controller run.
        if(FreshSector)F.Sector();
        else{
            M.Reset(F);
            F.Cast=F.SpellNoteTime=F.HeroCD=F.LastCast=0;
        }
        F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
        PC->SetControlRotation(FRotator::ZeroRotator);
        if(!Check(F.Bots.Num()>0&&!Left.Move.Live()&&!Right.Move.Live()&&!Left.Pieces()&&!Right.Pieces()&&
            !Left.Releases&&!Right.Releases&&!Left.Offer.Open()&&!Right.Offer.Open(),TEXT("clean sector")))return false;
        for(int I=0;I<F.Bots.Num();++I)
        {
            auto& V=F.Bots[I];
            V.Stun=88.f;V.Attack=99;V.Pos=V.Prev=F.Nav.OnFloor(FVector(Id==5?303:920,I?640+I*65:0,0));
            V.HP=V.Max=25000;V.Turn=180;F.Anim(V,.016f,0);
        }
        F.Shield=0;M.Mana=M.MaxMana;
        return true;
    };
    auto Aim=[&](){PC->SetControlRotation((F.Bots[0].At(104)-F.Eye->GetComponentLocation()).Rotation());};
    if(At(.14f)){
        if(!Begin(0,true))return;
        Aim();F.UseSpell(0);
        if(!Check(M.Casts[0]==1&&P.SpellMK(0)==1&&!Left.Offer.Open(),TEXT("fresh MK 1 locked")))return;
        for(int I=1;I<8;++I)P.AwardSpellXP(I,410);
    }
    for(int I=0;I<8;++I)
    {
        const int Slot=I%2;
        auto& R=M.Recasts[Slot];
        const float Start=.39f+I*1.82f;
        if(At(Start)&&!Begin(I))return;
        if(At(Start+.20f))
        {
            Aim();F.UseSpell(Slot);
            if(!Check(M.Casts[I]==1&&P.SpellMK(I)>1&&R.Offer.Open()&&!R.Offer.Ready()&&
                R.Offer.Move.Master==(I>0)&&M.Canticle.Clock.Open(),TEXT("paid cast starts windup")))return;
            const float Paid=M.Mana;
            F.UseSpell(Slot);
            if(!Check(!R.Releases&&Paid==M.Mana,TEXT("absorb double tap")))return;
            const double Remains=R.Offer.Remaining;
            F.Menu=true;M.Tick(F,14);F.UseSpell(Slot);F.Menu=false;
            if(!Check(!R.Releases&&Paid==M.Mana&&Remains==R.Offer.Remaining,TEXT("pause freezes action")))return;
        }
        if(At(Start+.77f))
        {
            if(!Check(R.Offer.Ready(),TEXT("slot is ready")))return;
            if(I==0)Snap(TEXT("Ready"));
            const auto Paid=M.Mana;
            M.Mana=0;F.UseSpell(Slot);
            if(!Check(!R.Releases&&R.Offer.Ready()&&!M.Mana,TEXT("dry press retains opportunity")))return;
            M.Mana=Paid;
        }
        if(At(Start+.98f))
        {
            const auto XP=P.SpellProgress(I);
            const auto Rank=P.SpellMK(I);
            const auto Paid=M.Mana;
            const auto Cool=M.Cooldown[I];
            Aim();F.UseSpell(Slot);
            if(!Check(R.Releases==1&&R.Move.Live()&&R.Pieces()>0&&!R.Offer.Open()&&R.Move.School==I&&
                M.Mana==Paid-R.Move.Mana()&&P.SpellProgress(I)==XP&&P.SpellMK(I)==Rank&&M.Cooldown[I]==Cool&&
                M.Casts[I]==1&&M.Canticle.Clock.Open()&&!M.Canticle.Releases,TEXT("one payment with no mastery or proc cascade")))return;
            F.UseSpell(Slot);F.SpellNoteTime=0;
            if(!Check(R.Releases==1&&M.Mana==Paid-R.Move.Mana(),TEXT("no repeat during cooldown")))return;
        }
        if(At(Start+1.24f))
        {
            if(!Check(R.Move.Live()&&R.Pieces()>0,TEXT("active models")))return;
            Snap(FString::Printf(TEXT("School%d"),I));
        }
        if(At(Start+1.55f))
        {
            const auto Before=R.Beats;
            F.Menu=true;R.Tick(F,Slot,12);F.Menu=false;
            if(!Check(R.Beats==Before,TEXT("freeze live recast")))return;
            R.Tick(F,Slot,3.f);
            const auto& Card=SpellRecast::Cards[I];
            if(!Check(R.Hits>0&&R.Beats==Card.Count+(I?Card.Extra:0)&&!R.Pieces()&&!R.Move.Live()&&
                M.Casts[I]==1&&R.Releases==1,TEXT("catch up every beat once then release models")))return;
            if(I==5&&!Check(F.Shield>0&&R.Drains>0&&R.Drains<=4,TEXT("shield harvested from unique enemies")))return;
            Run.Total+=R.Hits;++Run.Passes;
        }
    }
    if(At(15.06f)){
        if(!Begin(3))return;
        F.UseSpell(1);
        if(!Check(Right.Offer.Open(),TEXT("armed before blocked aim")))return;
        AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
        if(!Check(IsValid(Wall),TEXT("cover actor")))return;
        Run.Wall=Wall;
        auto* Box=NewObject<UBoxComponent>(Wall);
        Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(20,1100,600));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
        Wall->SetActorLocation(FVector(471,0,160));
    }
    if(At(15.8f))
    {
        Aim();const float Before=M.Mana;
        F.UseSpell(1);
        if(!Check(Right.Offer.Ready()&&!Right.Releases&&Before==M.Mana,TEXT("cover blocks pounce before payment")))return;
        if(Run.Wall.IsValid())Run.Wall->Destroy();Run.Wall.Reset();
        Right.Tick(F,1,4);
        if(!Check(!Right.Offer.Open(),TEXT("window expiry")))return;
        F.Menu=F.Tree=true;F.Node=60;F.School=7;Snap(TEXT("Book"));
    }
    if(At(16.19f))
    {
        F.Menu=F.Tree=false;
        if(!Begin(1))return;
        F.Practice=true;F.UseSpell(1);F.Practice=false;
        if(!Check(!Right.Offer.Open()&&!M.Canticle.Clock.Open(),TEXT("practice isolation")))return;
        Aim();F.UseSpell(0);P.EquipSpell(0,4);
        Left.Tick(F,0,.5f);
        if(!Check(!Left.Offer.Open(),TEXT("rebinding cancels offer")))return;
    }
    if(At(16.47f)){
        P.Edges.Layout=2;
        if(!Begin(1,true))return;
    }
    if(F.Clock>=16.56f)
    {
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        auto Tap=[&](FKey Key,float T,float Duration=.08f){
            if(At(T)||At(T+Duration))
                PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        const float LT=F.Clock>=16.65f&&F.Clock<19.22f?1.f:0.f;
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,LT,F.Clock-Previous,1,FPlatformTime::Cycles64()));
        Tap(EKeys::Gamepad_LeftShoulder,16.9f,.75f);
        Tap(EKeys::Gamepad_DPad_Down,17.3f);
        Tap(EKeys::Gamepad_RightShoulder,17.74f);
        Tap(EKeys::Gamepad_LeftShoulder,18.07f);
        Tap(EKeys::Gamepad_RightShoulder,18.44f);
    }
    if(At(17.59f)&&!Check(Left.Offer.Ready()&&!Left.Releases&&M.Canticle.Clock.Ready,TEXT("held bumper never repeats")))return;
    if(At(17.97f))
    {
        if(!Check(Left.Offer.Ready()&&Right.Offer.Open()&&M.Canticle.Releases==1,TEXT("two simultaneous offers")))return;
        Snap(TEXT("Pair"));
    }
    if(At(18.75f))
    {
        if(!Check(Left.Releases==1&&Right.Releases==1&&M.Canticle.Releases==1&&M.Casts[0]==1&&M.Casts[1]==1&&
            F.Pulse<=0&&F.Heal<=0&&!F.Blades.Hits,TEXT("both controller casts coexist with Canticle")))return;
        Snap(TEXT("Duet"));
    }
    if(At(19.38f))
    {
        F.ReturnHome();
        if(!Check(!F.Ready&&!Left.Move.Live()&&!Right.Move.Live()&&!Left.Pieces()&&!Right.Pieces()&&
                !Left.Offer.Open()&&!Right.Offer.Open(),TEXT("return to title releases live effects")))return;
        Finish(Run.Passes==8&&Run.Views==12);
    }
}
#endif
