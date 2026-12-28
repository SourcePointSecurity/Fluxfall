#include "ThunderRun.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Campaign.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChargedTickets,"Flux.Thunder.Stormfront.Tickets",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FChargedTickets::RunTest(const FString&)
{
    using namespace Thunder;
    for(int Seed=0;Seed<128;++Seed)for(int Id=0;Id<3;++Id)
    {
        int Prior=0;
        for(int W=1;W<=512;W+=8)
        {
            const int First=Id==1?4:FluxRun::NextBoss(Seed,W)-W+1;
            int Storms=0,Regular=0;
            for(int N=W;N<W+8;++N)
            {
                const int Species=Scheduled(Seed,N,First);
                if(StormTicket(Seed,N,First,Id))
                {
                    if(!Species||Species==Prior||N<(Id==1?10:17))
                        return TestTrue(TEXT("opening, species or unrelated ticket"),false);
                    if(Id==1&&!Prior&&N!=(Ticket(Seed,10)?10:11))
                        return TestTrue(TEXT("first available signed ticket"),false);
                    Prior=Species;++Storms;
                }
                else if(Species)++Regular;
            }
            if(Storms!=(W>=(Id==1?9:17)?2:0)||Storms+Regular!=4)
                return TestTrue(TEXT("unchanged quota"),false);
        }
    }
    return TestTrue(TEXT("mode and signed safety"),!StormTicket(757,11,4,3)&&
        Scheduled(757,11,4)==Furnaceback&&Scheduled(759,10,4)==Rayvolt);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChargedFootprint,"Flux.Thunder.Stormfront.Footprint",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FChargedFootprint::RunTest(const FString&)
{
    using namespace Thunder;
    for(int Yaw=0;Yaw<360;Yaw+=3)
    {
        FFront Site;
        Site.Origin=FVector(-5784.,6331.,512.);
        Site.Axis=FRotator(0,Yaw,0).Vector();
        Site.Mask=(1<<12)-1;
        auto Safe=[&](int K,double U,double V){return Site.Inside(K,Site.Local({U,V}))<0;};
        if(!Safe(1,0,0)||Safe(1,260,0)||Safe(1,-228,-60)||!Safe(1,500,0)||
           Safe(2,0,0)||Safe(2,240,0)||Safe(2,0,-240)||!Safe(2,215,215)||!Safe(2,-215,215))
            return TestTrue(TEXT("wrong safe gap"),false);
        Site.Mask=1;
        if(!Safe(2,305,0)||!Safe(1,-240,0))return TestTrue(TEXT("inactive pane"),false);
    }
    for(int K:{1,2})for(int W:{10,11,17,31,65,144,400,900})for(int Health:{100,220,520,900,2048})
    {
        const float Damage=StormPower(W,float(Health))*(1.032f+.05f*(W-1)+.078f*FMath::Max(W-15,0));
        if(Damage>Health*.1851f||Damage<=0||StormScale(W)<1.36f||StormScale(W)>1.6601f)
            return TestTrue(TEXT("storm caps"),false);
        for(int Hz:{20,24,30,45,60,90,120,144,165,240})
        {
            FPursuitState S;
            S.Kind=K;S.Stormfront=true;
            FCycle Clock;
            Clock.Start(S,K==1?2:3,W);
            S.Charging=true;
            Clock.Winding=StormTime(K);
            const float Dt=1.f/Hz;
            while(Clock.Winding>0&&S.Tell<StormLatch)Clock.TickTell(S,Dt,StormTime(K));
            S.Mapped=true;
            if(Clock.Winding<1.47f||Clock.Cut(S,0)||Clock.Cut(S,3-S.Side)||
               !Clock.Cut(S,S.Side)||S.Mapped||S.Charging||Clock.Cut(S,S.Side)||
               !S.Stormfront||S.Breaks!=1||S.Broken!=1.f)
                return TestTrue(TEXT("mapped vent or coil interruption"),false);
        }
    }
    return TestTrue(TEXT("stable attack cadence"),Due(true,0)&&Due(true,3)&&!Due(true,2)&&!Due(false,3));
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Continuity.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

namespace ChargedProof
{
struct FTrialStorage final:FFluxStorage
{
    int32 Attempts=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Bytes)override{Bytes.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{++Attempts;return false;}
};
struct FScene
{
    TWeakObjectPtr<AField> Field;
    FTrialStorage Disk;
    TWeakObjectPtr<UProceduralMeshComponent> Strip;
    bool Done=false,Locked=false,Moved=false,Dodged=false,Armed=false,Cut=false;
    int Kind=1,Photos=0,Checks=0,Prior=0,Queue=0,Main=0,Completed=0;
    float Start=-1.f,Life=0;
    float Heading=0;
    double Travel=0;
    int Seed()const{return Kind==1?757:759;}
    int Wave()const{return Kind==1?11:10;}
};
}


// Two in-memory signed sectors. Stage the first half of each queue as in
// FluxThunderRun. All subsequent moves, interrupts and kills go through
// input; the camera follows the current socket with a bounded slew.
void FluxStormfrontTrial(AField& F,float Previous)
{
    static ChargedProof::FScene S;
    if(S.Field.Get()!=&F||Previous<=0){S={};S.Field=&F;}
    if(S.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const TCHAR* Args=FCommandLine::Get();
    const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
    const float Time=F.Clock,Dt=Time-Previous;
    bool Send=false,Aim=false,Fire=false;
    float Stick=0;
    ON_SCOPE_EXIT
    {
        if(PC&&Send)
        {
            auto Axis=[&](FKey Key,float Value)
            {
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                    S.Done?0.f:Value,Dt,1,FPlatformTime::Cycles64()));
            };
            Axis(EKeys::Gamepad_LeftX,Stick);
            Axis(EKeys::Gamepad_LeftY,Stick);
            Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
            Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
        }
    };
    auto& R=F.Pursuers;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        S.Done=true;
        if(Pass)
        {
            UE_LOG(LogTemp,Display,TEXT("Stormfront PASS fights=%d checks=%d views=%d writes=%d t=%.2f"),
                S.Completed,S.Checks,S.Photos,S.Disk.Attempts,Time);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Stormfront FAIL %s kind=%d room=%d t=%.2f stage=%d attacks=%d releases=%d mask=%x player=%.1f target=%.1f ammo=%d bind=%.2f travel=%.1f"),
                Why,S.Kind,F.P?F.P->Wave:0,Time,R.State,R.Cycle.Index,R.Bursts,uint32(R.Front.Mask),
                F.HP,F.Bots.Num()?F.Bots.Last().HP:-1.f,F.Ammo,F.Bind,S.Travel);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){++S.Checks;if(!OK)Finish(false,Why);return OK;};
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.Eye&&F.P&&
       !F.Practice&&!F.Story&&!F.Proof.Active&&!F.SaveFail&&!F.TrialFail&&Time<100.f&&
       F.P->GetOuter()==GetTransientPackage()&&FParse::Param(Args,TEXT("FluxStormfront"))&&
       FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen")),
       TEXT("isolated test profile or timeout")))return;
    Send=true;
    if(Time<.32f)return;
    auto Shot=[&](const TCHAR* Subject)
    {
        if(!Photos)return;
        const auto Filename=FString::Printf(TEXT("Stormfront%02d%s.png"),++S.Photos,Subject);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Filename,false,false);
    };
    if(S.Start<0)
    {
        if(S.Completed==2)
        {
            F.ReturnHome();
            Finish(!R.Stormfront&&!R.Active()&&!R.Front.Mask&&!S.Strip.IsValid()&&
                !S.Disk.Attempts&&(!Photos||S.Photos==8),TEXT("reset and evidence"));
            return;
        }
        F.P=FFluxContinuity::Load(S.Disk);
        if(!Check(F.P&&F.P->GetOuter()==GetTransientPackage()&&F.P->JourneyId==1&&
            !F.P->ReadOnly()&&!F.P->PursuitWave,TEXT("clean transient journey")))return;
        auto& P=*F.P;
        P.CampaignSeed=F.Seed=S.Seed();P.Wave=S.Wave();
        P.Level=16;P.Equipped=0;P.PetSlot=0;
        if(!Check(Driftbound::Book(P,Driftbound::Temper,0),TEXT("signed route")))return;
        F.Ready=true;F.Menu=false;
        F.Sector();F.Nav.Update(F.GetActorLocation());
        if(!Check(Thunder::Eligible(F)&&!R.Stormfront&&!R.Active()&&!F.HasBoss&&!S.Strip.IsValid()&&
            Thunder::Scheduled(F.Seed,P.Wave,4)==S.Kind&&Thunder::StormTicket(F.Seed,P.Wave,4,1),
            TEXT("pending hunt ticket")))return;
        const int Count=FOpeningRanks::Regulars(P.Wave);
        while(Count-F.Left<Thunder::Window(P.Wave,Count))
        {
            const int Was=F.Left;
            F.Opening.Add(F);
            if(!Check(Was==F.Left+1,TEXT("opening arrival")))return;
        }
        for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
        F.Bots.Reset();
        F.Spawn=1.5f;
        S.Locked=S.Moved=S.Dodged=S.Armed=S.Cut=false;
        S.Queue=F.Left;S.Main=F.BossType;S.Start=Time;S.Travel=0;S.Life=F.HP;
        return;
    }
    if(!Check(!F.Dead&&!F.Clear&&Time-S.Start<48&&F.BossPending&&!F.HasBoss&&F.Left==S.Queue&&
        F.BossType==S.Main&&F.P->Wave==S.Wave()&&!S.Disk.Attempts,TEXT("unchanged boss, queue and life")))return;
    if(R.Victory)
    {
        if(!Check(S.Locked&&S.Dodged&&S.Cut&&R.Stormfront&&R.FinalBreaks>=1&&F.P->PursuitWave==S.Wave()&&
            !R.Front.Mask&&!S.Strip.IsValid()&&F.Bots.IsEmpty(),TEXT("paid once, clean retirement")))return;
        const auto* Paid=F.P->Findings.At(0);
        const auto Grade=HuntBrand::Reward(S.Wave(),R.FinalBreaks,false,true);
        if(!Check(Paid&&F.P->Owned.Contains(Paid->Id)&&Paid->NewGrade>=Grade.Minimum&&
            F.P->HuntRanks[S.Kind-1]==1&&F.P->PetSlot==0&&F.Brands.Notice.Contains(TEXT("Stormfront")),
            TEXT("elite minimum grade and first trophy")))return;
        UE_LOG(LogTemp,Display,TEXT("Stormfront receipt tier=%d floor=%d grantedXP=%d"),Paid->NewGrade,Grade.Minimum,Grade.XP);
        UE_LOG(LogTemp,Display,TEXT("Stormfront victory kind=%d seed=%d wave=%d elapsed=%.2f bursts=%d cuts=%d travel=%.1f loss=%.1f"),
            S.Kind,S.Seed(),S.Wave(),Time-S.Start,R.Bursts,R.FinalBreaks,S.Travel,S.Life-F.HP);
        Shot(TEXT("Claim"));
        ++S.Completed;++S.Kind;
        S.Start=-1;
        return;
    }
    if(!R.Active())return;
    if(!Check(R.Stormfront&&R.Kind==S.Kind&&F.Bots.Num()==1&&F.Bots[0].Pursuit.Stormfront&&
       F.Bots[0].Pursuit.Kind==S.Kind,TEXT("overcharged combatant")))return;
    auto& B=F.Bots[0];
    const auto& M=B.Pursuit;
    const auto Look=(Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation();
    auto Face=[&](FRotator To){PC->SetControlRotation(FMath::RInterpConstantTo(F.GetControlRotation(),To,Dt,235.f));};
    if(!S.Dodged)
    {
        if(!M.Mapped&&!R.Bursts){Face(FRotator(-25,Look.Yaw,0));return;}
        if(!S.Locked)
        {
            if(!Check(M.Mapped&&M.InDanger==(S.Kind==2)&&R.Front.Mask,TEXT("opening position and footprint")))return;
            TInlineComponentArray<UProceduralMeshComponent*> Parts(B.Actor);
            for(auto* X:Parts)if(X->ComponentHasTag(TEXT("FluxStormfront")))S.Strip=X;
            auto* Pen=S.Strip.Get();
            if(!Check(Pen&&Pen->IsVisible()&&Pen->GetNumSections()==2&&!Pen->CastShadow&&
                !Pen->CanEverAffectNavigation()&&!Pen->GetGenerateOverlapEvents()&&
                Pen->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("legible independent warning")))return;
            S.Locked=true;S.Heading=float((-R.Front.Axis).Rotation().Yaw);
            Shot(S.Kind==1?TEXT("Cauldron"):TEXT("Crosswire"));
        }
        Face(FRotator(-25,S.Heading,0));
        if(!R.Bursts)
        {
            S.Travel=FVector::Dist2D(F.GetActorLocation(),R.Front.Origin);
            if(S.Kind==2&&S.Travel<322.&&M.Tell>.38f)Stick=.73f;
            if(!M.InDanger&&(S.Kind==1||S.Travel>235.))S.Moved=true;
            return;
        }
        if(!Check(R.Bursts==1&&S.Moved&&R.BeatCount==1&&S.Strip.IsValid()&&!S.Strip->IsVisible()&&
            !R.Front.Mask&&F.HP==S.Life&&F.Zones.IsEmpty()&&F.Bolts.IsEmpty()&&
            (S.Kind==1?S.Travel<50:S.Travel>235),TEXT("hold or diagonal, no lingering threat")))return;
        S.Dodged=true;
        Shot(S.Kind==1?TEXT("Hold"):TEXT("Escape"));
        return;
    }
    Face(Look);
    Aim=true;
    if(!S.Cut)
    {
        // The two normal charges can also be interrupted. Stop firing as
        // soon as each slot closes, leaving the next special easy to see.
        if(!S.Armed&&M.Charging&&M.Mapped&&M.Tell>.42f)
        {
            S.Armed=true;S.Prior=M.Breaks;
        }
        if(S.Armed&&M.Breaks>S.Prior)
        {
            if(!Check(M.Broken>0&&!M.Charging&&!M.Tell&&!R.Front.Mask&&R.Bursts==1&&
                S.Strip.IsValid()&&!S.Strip->IsVisible(),TEXT("direct lit target dispels footprint")))return;
            S.Cut=true;
            Shot(S.Kind==1?TEXT("Vent"):TEXT("Coil"));
        }
        else
        {
            Fire=M.Charging?S.Armed:M.Tell>.25f;
            return;
        }
    }
    Fire=true;
}
#endif
