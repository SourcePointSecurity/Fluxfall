#include "ThunderRun.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConvergenceTickets,"Flux.Thunder.Convergence.Schedule",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FConvergenceTickets::RunTest(const FString&)
{
    using namespace Thunder;
    for(unsigned Seed=0;Seed<256;++Seed)
    {
        int Last=None;
        for(int Base=17;Base<1000;Base+=20)
        {
            int Seen=0;
            for(int W=Base;W<Base+20;++W)
            {
                for(int M:{0,2,3})if(Converges(Seed,W,4,M))
                    return TestTrue(TEXT("unexpected journey"),false);
                if(!Converges(Seed,W,4,1))continue;
                const int K=Scheduled(Seed,W,4);
                if(!K||Last==K||W>Base+2||!StormTicket(Seed,W,4,1)||Converges(Seed,W,3,1))
                    return TestTrue(TEXT("changed table"),false);
                ++Seen;Last=K;
            }
            if(Seen!=1)return TestTrue(TEXT("missing or duplicate feature"),false);
        }
        for(int W=1;W<=16;++W)if(Converges(Seed,W,4,1))
            return TestTrue(TEXT("early arrival"),false);
    }
    return TestTrue(TEXT("two stable trial openings"),Converges(757,18,4,1)&&Converges(759,19,4,1));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConvergenceGeometry,"Flux.Thunder.Convergence.Escape",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FConvergenceGeometry::RunTest(const FString&)
{
    using namespace Thunder;
    FPursuitState S;
    S.Convergence=true;S.Relay=Handoff;
    if(CanEarth(S))return TestTrue(TEXT("shot accepted before transfer"),false);
    S.Relay=EyeTime;
    if(!CanEarth(S))return TestTrue(TEXT("late opening"),false);
    S.Grounded=true;
    if(CanEarth(S))return TestTrue(TEXT("repeat shot accepted"),false);
    for(int K:{1,2})for(int Angle=0;Angle<360;Angle+=10)
    {
        FFront G;
        G.Axis=FRotator(0,Angle,0).Vector();
        G.Origin=FVector(1140,-2200,330);
        G.Mask=(1<<Panes(K))-1;
        G.Echo=(1<<G.Cells(K,true))-1;
        G.Fused=true;
        if(G.Inside(K,G.Origin)<0)return TestTrue(TEXT("missed hazard center"),false);
        for(double X:{-1.,1.})for(double Y:{-1.,1.})
        {
            const auto Escape=K==Furnaceback?G.Local({X*104,Y*104}):G.Local({X*290,Y*290});
            const auto Hot=K==Furnaceback?G.Local({X*144,Y*26}):G.Local({X*180,Y*180});
            if(G.Inside(K,Escape)>=0||G.Inside(K,Hot)<Panes(K)||
               G.Inside(K,G.Local({X*530.,0.}))>=0)
                return TestTrue(TEXT("footprint or escape error"),false);
        }
        for(int I=0;I<G.Cells(K,true);++I)
        {
            const auto Cell=G.Shape(K,I,true);
            auto Mid=FVector::ZeroVector;
            for(const auto& V:Cell.P)Mid+=G.Local(V)*.25;
            G.Echo^=1<<I;
            if(G.Inside(K,Mid)>=0)return TestTrue(TEXT("invisible pane"),false);
            G.Echo^=1<<I;
        }
    }
    return true;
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

namespace RelayTrial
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
    TWeakObjectPtr<AActor> Keeper;
    bool Done=false,First=false,Relay=false,Dual=false,Cut=false,Earth=false,Single=false;
    int Round=0,Checks=0,Photos=0,Queue=0,Main=0,Rank=0,Finds=0;
    float Heading=0,Life=0,Start=-1,Hold=0,PriorHealth=0;
    FVector Origin{};
    int Kind()const{return Round==3?2:1;}
    int Seed()const{return Kind()==1?757:759;}
    int Wave()const{return Kind()==1?18:19;}
    bool Replay()const{return Round==2;}
    bool Gallery()const{return Round==1||Round==3;}
};
}

// 0 abort during the coupled fight, 1 recover from that sector, 2 replay
// the paid sector, 3 start the opposite form on a fresh signed profile.
// As in Stormfront the ordinary queue is advanced to the encounter slot.
// After that point all movement and damage come from controller events.
// A bounded feedback controller follows the current socket via stick events.
void FluxConvergenceTrial(AField& F,float Previous)
{
    static RelayTrial::FScene S;
    if(S.Field.Get()!=&F||Previous<=0){S={};S.Field=&F;}
    if(S.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const TCHAR* Args=FCommandLine::Get();
    const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
    const float Time=F.Clock,Dt=Time-Previous;
    bool Send=false,Aim=false,Fire=false;
    float Stick=0,Yaw=0,Pitch=0;
    ON_SCOPE_EXIT
    {
        if(PC&&Send)
        {
            auto Axis=[&](FKey Key,float Value)
            {
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                    S.Done?0.f:Value,Dt,1,FPlatformTime::Cycles64()));
            };
            Axis(EKeys::Gamepad_RightX,Yaw);
            Axis(EKeys::Gamepad_RightY,Pitch);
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
            UE_LOG(LogTemp,Display,TEXT("Convergence PASS fights=3 paid=2 replay=1 abort=1 checks=%d views=%d writes=%d elapsed=%.2f"),
                   S.Checks,S.Photos,S.Disk.Attempts,Time);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Convergence FAIL %s round=%d wave=%d kind=%d t=%.2f state=%d changes=%d grounds=%d releases=%d primary=%x second=%x hp=%.1f enemy=%.1f ammo=%d"),
               Why,S.Round,F.P?F.P->Wave:0,R.Kind,Time,R.State,R.Changes,R.Grounds,R.Bursts,uint32(R.Front.Mask),
               uint32(R.Front.Echo),F.HP,F.Bots.Num()?F.Bots.Last().HP:-1.f,F.Ammo);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){++S.Checks;if(!OK)Finish(false,Why);return OK;};
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.Eye&&F.P&&F.P->GetOuter()==GetTransientPackage()&&
       !F.Practice&&!F.Proof.Active&&!F.Story&&!F.SaveFail&&!F.TrialFail&&Time<184.f&&
       FParse::Param(Args,TEXT("FluxConvergence"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
       FParse::Param(Args,TEXT("NoGamepad")),TEXT("test isolation or timeout")))return;
    Send=true;
    if(Time<.32f||Time<S.Hold)return;
    auto Shot=[&](const TCHAR* Subject)
    {
        if(!Photos||!S.Gallery())return;
        const auto File=FString::Printf(TEXT("Convergence%02d%s.png"),++S.Photos,Subject);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    if(S.Start<0)
    {
        if(S.Round==4)
        {
            F.ReturnHome();
            Finish(!R.Convergence&&!R.Active()&&!R.Standby&&!R.Front.Mask&&!R.Front.Echo&&
               !S.Strip.IsValid()&&!S.Keeper.IsValid()&&!S.Disk.Attempts&&(!Photos||S.Photos==12),
               TEXT("return or capture count"));
            return;
        }
        if(!S.Round||S.Round==3)
        {
            F.P=FFluxContinuity::Load(S.Disk);
            if(!Check(F.P&&F.P->GetOuter()==GetTransientPackage()&&F.P->JourneyId==1&&
               !F.P->ReadOnly()&&!F.P->PursuitWave,TEXT("clean disposable profile")))return;
            auto& P=*F.P;
            P.CampaignSeed=F.Seed=S.Seed();P.Wave=S.Wave();
            P.Level=29;P.Equipped=0;P.PetSlot=0;
            if(!Check(Driftbound::Book(P,Driftbound::Temper,0),TEXT("signature")))return;
        }
        F.Ready=true;F.Menu=false;
        F.Sector();F.Nav.Update(F.GetActorLocation());
        auto& Profile=*F.P;
        if(!Check(Thunder::Eligible(F)&&!R.Active()&&!R.Convergence&&!R.Standby&&!R.Grounds&&!F.HasBoss&&
            !S.Strip.IsValid()&&!S.Keeper.IsValid()&&Profile.HuntRanks.Num()==2&&
            Profile.PursuitWave==(S.Replay()?S.Wave():0)&&Thunder::Scheduled(F.Seed,Profile.Wave,4)==S.Kind()&&
            Thunder::Converges(F.Seed,Profile.Wave,4,1),TEXT("pending ticket or restart cleanup")))return;
        const int Count=FOpeningRanks::Regulars(Profile.Wave);
        while(Count-F.Left<Thunder::Window(Profile.Wave,Count))
        {
            const int Before=F.Left;
            F.Opening.Add(F);
            if(!Check(Before==F.Left+1,TEXT("queue did not advance")))return;
        }
        for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
        F.Bots.Reset();
        F.Spawn=1.5f;
        S.First=S.Relay=S.Dual=S.Cut=S.Earth=S.Single=false;
        S.Queue=F.Left;S.Main=F.BossType;S.Start=Time;S.Life=F.HP;
        S.Rank=Profile.HuntRanks[S.Kind()-1];S.Finds=Profile.Findings.Count;
        S.Origin=F.GetActorLocation();S.PriorHealth=0;
        return;
    }
    if(!Check(!F.Dead&&!F.Clear&&Time-S.Start<58.f&&F.BossPending&&!F.HasBoss&&F.Left==S.Queue&&
       F.BossType==S.Main&&F.P->Wave==S.Wave()&&!S.Disk.Attempts,TEXT("unchanged district or timeout")))return;
    if(R.Victory)
    {
        const auto& P=*F.P;
        if(!Check(S.Round&&R.Convergence&&R.Stormfront&&R.Kind==S.Kind()&&R.Original==S.Kind()&&
           R.Changes>0&&R.FinalBreaks>0&&R.Grounds>0&&!R.Active()&&!R.Standby&&!R.Front.Mask&&!R.Front.Echo&&
           !S.Strip.IsValid()&&!S.Keeper.IsValid()&&F.Bots.IsEmpty()&&P.PursuitWave==P.Wave&&
           P.HuntRanks[2-S.Kind()]==0,TEXT("signed outcome, model release or attribution")))return;
        const auto* Prize=P.Findings.At(0);
        const int Rank=P.HuntRanks[S.Kind()-1];
        if(S.Replay())
        {
            if(!Check(S.Rank>0&&S.Rank==Rank&&S.Finds==P.Findings.Count,TEXT("duplicate payout")))return;
        }
        else if(!Check(S.First&&S.Relay&&S.Dual&&S.Cut&&S.Earth&&S.Single&&
            Rank>S.Rank&&Prize&&P.Owned.Contains(Prize->Id)&&Prize->NewGrade>=6&&F.Brands.Notice.Contains(TEXT("Precision")),
            TEXT("encounter proof or receipt")))return;
        UE_LOG(LogTemp,Display,TEXT("Convergence clear seed=%d wave=%d kind=%d time=%.2f changes=%d releases=%d breaks=%d grounds=%d hpLost=%.1f rank=%d replay=%d"),
               S.Seed(),S.Wave(),R.Kind,Time-S.Start,R.Changes,R.Bursts,R.FinalBreaks,R.Grounds,S.Life-F.HP,Rank,int(S.Replay()));
        Shot(TEXT("Receipt"));
        ++S.Round;S.Start=-1;S.Hold=Time+.10f;
        return;
    }
    if(!R.Active())return;
    if(!Check(R.Stormfront&&R.Convergence&&R.Standby&&R.Original==S.Kind()&&F.Bots.Num()==1&&
       F.Bots[0].Pursuit.Kind==R.Kind&&F.Bots[0].Type==R.Kind+12&&F.Bots[0].Boss()&&!F.Bots[0].Principal(),
       TEXT("shared holder")))return;
    auto& B=F.Bots[0];const auto& H=B.Pursuit;
    if(!S.Keeper.IsValid()&&!S.PriorHealth)S.Keeper=B.Actor;
    if(!Check(B.Actor&&S.Keeper.Get()==B.Actor&&B.HP>0&&B.ForgeRig&&B.RayRig&&B.Core&&!B.Core->bHiddenInGame&&
       (!S.PriorHealth||B.HP<=S.PriorHealth+.01f),TEXT("actor, visible socket or HP reset")))return;
    S.PriorHealth=B.HP;
    const auto Look=(Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation();
    const auto Current=F.GetControlRotation();
    auto Face=[&](FRotator To)
    {
        auto Steer=[&](double Error,double Rate)
        {
            const double Delta=FRotator::NormalizeAxis(Error);
            if(FMath::Abs(Delta)<.12)return 0.f;
            const double Width=FMath::Max(3.,Rate*FMath::Max(.036,double(Dt)*2.0))*(1.-.4*F.Aim);
            return float(FMath::Sign(Delta)*(.35+.65*FMath::Min(1.,FMath::Abs(Delta)/Width)));
        };
        Yaw=Steer(To.Yaw-Current.Yaw,225.);
        Pitch=Steer(To.Pitch-Current.Pitch,165.);
    };
    const bool LinedUp=(Current.Vector()|Look.Vector())>.9997;
    if(!S.Round)
    {
        Face(Look);
        if(Thunder::CanEarth(H))
        {
            if(!Check(R.Changes==1&&!R.Grounds&&R.Kind!=S.Kind()&&!F.P->PursuitWave,
               TEXT("abort in active transfer")))return;
            ++S.Round;S.Start=-1;Yaw=Pitch=0;
        }
        return;
    }
    if(!S.Replay())
    {
        if(R.Bursts==0)
        {
            Face(FRotator(-24,S.First?S.Heading:Look.Yaw,0));
            if(H.Mapped)
            {
                if(!S.First)
                {
                    TInlineComponentArray<UProceduralMeshComponent*> Parts(B.Actor);
                    for(auto* Mesh:Parts)if(Mesh->ComponentHasTag(TEXT("FluxStormfront")))S.Strip=Mesh;
                    auto* Pen=S.Strip.Get();
                    if(!Check(H.InDanger==(S.Kind()==2)&&!H.Fused&&R.Front.Mask&&!R.Front.Echo&&Pen&&
                        Pen->IsVisible()&&Pen->GetNumSections()==2&&!Pen->CanEverAffectNavigation()&&
                        Pen->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("first forecast")))return;
                    S.First=true;S.Heading=float((-R.Front.Axis).Rotation().Yaw);
                    Shot(S.Kind()==1?TEXT("Cauldron"):TEXT("Crosswire"));
                }
                if(S.Kind()==2&&FVector::Dist2D(F.GetActorLocation(),R.Front.Origin)<312.&&H.Tell>.37f)Stick=.73f;
            }
            return;
        }
        if(!S.Relay)
        {
            Face(Look);
            if(!Thunder::CanEarth(H))return;
            const double D=FVector::Dist2D(F.GetActorLocation(),S.Origin);
            if(!Check(S.First&&R.Bursts==1&&R.Changes==1&&!R.Grounds&&R.Kind!=S.Kind()&&F.HP==S.Life&&
                (S.Kind()==1?D<50:D>230)&&S.Strip.IsValid()&&!S.Strip->IsVisible()&&!R.Front.Mask,
                TEXT("clean opener and incoming eye")))return;
            if(H.Relay<Thunder::EyeTime-.21f){S.Relay=true;Shot(TEXT("Eye"));}
            return;
        }
        if(!S.Dual)
        {
            // Intentionally miss the first eye to exercise both overlapping
            // floor layers. The following visible interrupt removes them.
            if(!H.Mapped||H.Tell<.39f){Face(FRotator(-24,Look.Yaw,0));return;}
            auto* Pen=S.Strip.Get();
            if(!Check(H.Fused&&H.InDanger&&R.Front.Mask&&R.Front.Echo&&R.Bursts==1&&Pen&&
                Pen->IsVisible()&&Pen->GetNumSections()==3&&Pen->GetProcMeshSection(2)&&
                Pen->GetProcMeshSection(2)->ProcIndexBuffer.Num()>0,TEXT("second element or marker")))return;
            S.Dual=true;
            Shot(S.Kind()==1?TEXT("FirePetals"):TEXT("ElectricCore"));
            return;
        }
        Face(Look);
        Aim=true;
        if(!S.Cut)
        {
            if(!H.Breaks)
            {
                if(!Check(R.Bursts==1,TEXT("failed wing interrupt")))return;
                Fire=LinedUp&&H.Tell>.54f;
                return;
            }
            if(!Check(H.Relay>0&&H.Broken>0&&!R.Front.Mask&&!R.Front.Echo&&
               S.Strip.IsValid()&&!S.Strip->IsVisible(),TEXT("both footprints disarmed")))return;
            S.Cut=true;
        }
        if(!S.Earth)
        {
            if(!R.Grounds)
            {
                Fire=LinedUp&&Thunder::CanEarth(H);
                if(!Check(R.Bursts==1,TEXT("missed return eye")))return;
                return;
            }
            if(!Check(R.Changes==2&&H.Grounded&&H.Broken>0&&R.Kind==S.Kind(),
               TEXT("credited grounding")))return;
            S.Earth=true;
            UE_LOG(LogTemp,Display,TEXT("Convergence direct eye remaining=%.3f chain=%d"),H.Relay,int(H.Quick));
            Shot(TEXT("Ground"));
            return;
        }
        if(!S.Single)
        {
            if(!H.Mapped)return;
            auto* Pen=S.Strip.Get();
            auto* Extra=Pen?Pen->GetProcMeshSection(2):nullptr;
            if(!Check(H.Grounded&&!H.Fused&&R.Front.Mask&&!R.Front.Echo&&Pen&&Pen->IsVisible()&&
               (!Extra||Extra->ProcIndexBuffer.IsEmpty()),TEXT("secondary layer stayed visible")))return;
            S.Single=true;
            Shot(TEXT("Split"));
            return;
        }
    }
    Face(Look);
    Aim=true;
    Fire=LinedUp;
}
#endif
