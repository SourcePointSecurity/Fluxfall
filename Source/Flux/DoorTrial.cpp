#include "DoorPlay.h"
#include "Field.h"
#include "Tactics.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDoorPlayTests,"Flux.AI.Doorways",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FDoorPlayTests::RunTest(const FString&)
{
    using namespace DoorPlay;
    for(int Hz:{24,30,60,120,240})
    {
        const float Dt=1.f/Hz;
        FUnit Unit;
        for(int Trial=0;Trial<2;++Trial)
        {
            for(int Tick=0;Tick<=Hz;++Tick)
            {
                if(!Acquire(Unit,true,Dt,0,Tick*Dt,-1))continue;
                TestTrue(TEXT("stable view before doorway fire"),Unit.Visible>=AimTime-.00001f&&Unit.Visible<=AimTime+Dt);
                break;
            }
            TestTrue(TEXT("lost LOS resets exposure"),Acquire(Unit,false,Dt,0,0,-1)&&Unit.Visible==0);
        }
        TestFalse(TEXT("occupied gate delays even a stable gunner"),Acquire(Unit,true,.31f,2.1f,2.f,-1));
    }
    TestTrue(TEXT("Aperture movement preserves close separation"),PassageWeight(true,32)>PassageWeight(true,90)&&PassageWeight(false,37)==1.f);
    TestFalse(TEXT("A late try never waives visibility"),SafeWindow(0,9000.*9000.,false));
    TestFalse(TEXT("Early backup rejected"),SafeWindow(1.1f,9000.*9000.,false));
    TestFalse(TEXT("Backup cannot enter close range"),SafeWindow(1.3f,2599.*2599.,false));
    TestTrue(TEXT("Long warning admits distant visible backup"),SafeWindow(1.2f,2800.*2800.,false));
    TestTrue(TEXT("Hidden arrival policy"),SafeWindow(0,1900.*1900.,true)&&!SafeWindow(0,1700.*1700.,true));
    for(int T:{3,5,8,10,15,17,20,24,26,27,28,29,30,31,32})TestFalse(TEXT("specialist steering stays intact"),Crosses(T));
    return !HasAnyErrors();
}
#endif

#if !UE_BUILD_SHIPPING
namespace FluxContact
{
bool Path(AField* Field,FVector From,FVector To);
bool GroundPath(AField* Field,FVector From,FVector To);
bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta);
}
namespace DoorFixture
{
struct FSite
{
    FVector Open,Edge,Shutter,Hide,Near,Aisle;
    DoorPlay::FGate Gate;
};
static bool Locate(AField& F,const TArray<DoorPlay::FGate>& Gates,FSite& Site)
{
    const FVector Body(0,0,109),Player(0,0,98);
    auto Flat=[&](FVector P){return F.Nav.Walkable(P)&&F.Nav.OnFloor(P).Z<1.;};
    auto Strip=[&](FVector P,FVector Q)
    {
        if(!Flat(P)||!Flat(Q)||!FluxContact::ClearStep(F.Nav,P,Q-P))return false;
        return FluxContact::GroundPath(&F,P,Q);
    };
    for(int J=0;J<Gates.Num();++J)
    {
        const auto& G=Gates[J];
        if(G.Half<123.||G.Half>330.)continue;
        for(int Flip:{1,-1})
        {
            const FVector P=G.Center+G.Out*(Flip*468.);
            const FVector A=G.Center-G.Out*(Flip*210.);
            if(!Strip(P,A))continue;
            bool Pair=true;
            for(double Side:{-65.,65.})
            {
                const FVector Gun=A+G.Tangent*Side;
                if(!Flat(Gun)||DoorPlay::Nearest(Gates,Gun)!=J||
                   !FluxContact::Path(&F,Gun+Body,P+Player))Pair=false;
            }
            if(!Pair)continue;
            for(double Side:{-1.,1.})
            {
                const FVector T=G.Tangent*Side;
                // Find a real cover edge and an equally real retreat on the
                // opposite side. Both participants stay on connected ground.
                for(double Depth:{222.,192.,242.})
                {
                    const FVector R=G.Center-G.Out*(Flip*Depth);
                    const FVector PlayerRow=G.Center+G.Out*(Flip*292.);
                    const FVector End=R+T*(G.Half+202.);
                    if(!Strip(R,End)||FluxContact::Path(&F,End+Body,P+Player))continue;
                    for(double K=36.;K<G.Half+140.;K+=18.)
                    {
                        const FVector Gun=R+T*K;
                        if(DoorPlay::Nearest(Gates,Gun)!=J||!DoorPlay::Narrow(Gates,J,Gun))continue;
                        if(!FluxContact::Path(&F,Gun+Body,P+Player)||
                           !FluxContact::Path(&F,P+FVector(0,0,166),Gun+FVector(0,0,80)))continue;
                        bool CanDuck=false;
                        for(double Step:{89.,150.,211.})
                            if(Strip(Gun,Gun+T*Step)&&!FluxContact::Path(&F,Gun+T*Step+Body,P+Player))CanDuck=true;
                        if(!CanDuck)continue;
                        for(double W=0.;W<G.Half+224.;W+=18.)
                        {
                            const FVector Edge=PlayerRow+T*W;
                            if(!Strip(Edge,Edge+T*220.))continue;
                            if(!FluxContact::Path(&F,Gun+Body,Edge+Player)||
                               !FluxContact::Path(&F,Gun+FVector(0,0,122),Edge+Player)||
                               FluxContact::Path(&F,Gun+FVector(0,0,122),Edge+T*85.+Player))continue;
                            Site={P,Edge,T,Gun,A,End,G};
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}
}
#endif

void FluxTacticsTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace DoorFixture;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        FSite Site;
        int Stage=0,Count=0,Captures=0;
        bool Done=false,Classic=false,First=false,Second=false;
        float Since=0,Start=0,Gap=0,Step=0;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done||F.Clock<.16f)return;
    auto& Doors=F.Doorways;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Finish=[&](const TCHAR* Error)
    {
        S.Done=true;
        if(Error)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Tactics FAIL %s stage=%d clock=%.3f gates=%d tells=%d denied=%d withdrawals=%d"),
                Error,S.Stage,F.Clock,Doors.Gates.Num(),Doors.Telegraphs,Doors.Denied,Doors.Withdrawals);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("Tactics UpdateEnemies samples=%d mean_us=%.3f peak_us=%.3f classic=%d"),Doors.Samples,
                Doors.TotalUs/FMath::Max(1,Doors.Samples),Doors.PeakUs,int(S.Classic));
            UE_LOG(LogTemp,Display,TEXT("Tactics complete PASS classic=%d views=%d tell1=%.3f gap=%.3f tells=%d shots=%d cover=%d withdrawals=%d rescues=%d checks=%d"),
                int(S.Classic),S.Captures,S.Start,S.Gap,Doors.Telegraphs,Doors.Shots,Doors.Denied,Doors.Withdrawals,Doors.Rescues,S.Count);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Verify=[&](bool Good,const TCHAR* Label)
    {
        ++S.Count;
        if(!Good)Finish(Label);
        return Good;
    };
    if(!F.Test||!F.TrialMode||!F.P||F.Practice||F.Proof.Active||F.Dead||F.TrialFail||F.Clock>19||
       (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))))
    {Finish(TEXT("requires test campaign, timeout or missing offscreen flag"));return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto Axis=[&](FKey Key,float V)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Aim=[&](FVector P)
    {
        PC->SetControlRotation((P-F.Eye->GetComponentLocation()).Rotation());
    };
    auto Snap=[&](const TCHAR* File)
    {
        if(Shots)
        {
            const FString Name=(S.Classic?FString(TEXT("Classic")):FString())+File;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        }
        ++S.Captures;
    };
    auto Next=[&]()
    {
        ++S.Stage;S.Since=F.Clock;
    };
    auto Set=[&](FVector P)
    {
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();F.Spawn=999;F.Left=15;F.HasBoss=F.BossPending=false;F.Anomaly=0;
        F.Evade=30;F.ToastTime=0;F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(P+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        F.Flow=.18f;
        for(auto& G:Doors.Gates)G.FreeAt=0;
    };
    auto Add=[&](FVector P,int Type,float Cooldown)
    {
        F.AddBot(Type);
        auto& B=F.Bots.Last();
        B.Pos=B.Prev=F.Nav.OnFloor(P);B.Attack=Cooldown;
        B.HP=B.Max=30000;B.Stun=B.Flash=0;
        F.Anim(B,.016f,0);
    };
    auto& X=S.Site;
    const float T=F.Clock-S.Since;
    float Side=0,Forward=0,RT=0;
    F.SavePending=false;
    if(S.Stage==0)
    {
        F.Ready=true;F.P->Wave=1;F.P->CacheWave=0;F.P->Equip(0);
        F.Sector();
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();
        S.Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicTactics"));
        if(!Verify(S.Classic!=Doors.Active,TEXT("policy toggle")))return;
        TArray<DoorPlay::FGate> Gates;
        DoorPlay::Discover(FluxMap(F.GetWorld()),F.Nav,Gates);
        if(!Verify(Locate(F,Gates,X),TEXT("no clear movement and cover fixture")))return;
        UE_LOG(LogTemp,Display,TEXT("Tactics fixture portals=%d gate=(%.0f %.0f) open=(%.0f %.0f) edge=(%.0f %.0f) gun=(%.0f %.0f)"),
               Gates.Num(),X.Gate.Center.X,X.Gate.Center.Y,X.Open.X,X.Open.Y,X.Edge.X,X.Edge.Y,X.Hide.X,X.Hide.Y);
        Set(X.Open);
        for(double Sign:{-1.,1.})Add(X.Near+X.Gate.Tangent*(Sign*65.),1,-1);
        Aim(X.Near+FVector(0,0,123));
        Next();
    }
    else if(S.Stage==1)
    {
        if(!Verify(F.Bots.Num()==2,TEXT("scheduled spawn disturbed fixture")))return;
        Aim(X.Near+FVector(0,0,123));
        if(!S.First&&F.Bots[0].Wind>0){S.First=true;S.Start=T;}
        if(!S.Second&&F.Bots[1].Wind>0){S.Second=true;S.Gap=T-S.Start;}
        if(!S.Captures&&T>.10f)Snap(TEXT("TacticsSight"));
        if(S.Captures==1&&T>.42f)Snap(TEXT("TacticsTell"));
        if(S.Captures==2&&T>1.25f)Snap(TEXT("TacticsRelief"));
        if(T>1.93f)
        {
            if(!Verify(S.First&&S.Second&&F.Bots[0].Pattern>0&&F.Bots[1].Pattern>0,TEXT("both gunners take real turns")))return;
            if(!Verify(S.Classic?(S.Start<.18f&&S.Gap<.54f):
                       (S.Start>=.215f&&S.Gap>=.78f&&Doors.Shots==2),TEXT("stable sight and gate reservation")))return;
            Set(X.Edge);Add(X.Hide,1,-1);Aim(X.Hide+FVector(0,0,120));
            Next();
        }
    }
    else if(S.Stage==2)
    {
        Aim(X.Hide+FVector(0,0,121));
        if(F.Bots[0].Wind>0||S.Step>0)
        {
            if(S.Step<=0)S.Step=T;
            if(T-S.Step<.39f)
            {
                const FVector Heading=PC->GetControlRotation().Vector().GetSafeNormal2D();
                Side=float(X.Shutter|FVector::CrossProduct(FVector::UpVector,Heading));
                Forward=float(X.Shutter|Heading);
            }
            if(S.Captures==3&&T-S.Step>.41f)Snap(TEXT("TacticsCover"));
            if(T-S.Step>.59f)
            {
                const bool Moved=FVector::Dist2D(F.GetActorLocation(),X.Edge)>80.;
                if(!Verify(Moved&&(!S.Classic?Doors.Denied==1&&F.Bots[0].Pattern==0:F.Bots[0].Pattern==1),
                          TEXT("pad strafe breaks live windup behind the wall")))return;
                Set(X.Open);Add(X.Hide,1,1.24f);Aim(Wildhunt::Body(F.Bots[0]));
                Next();
            }
        }
        else if(T>.91f){Finish(TEXT("missing tell near cover"));return;}
    }
    else if(S.Stage==3)
    {
        auto& B=F.Bots[0];
        Aim(Wildhunt::Body(B));
        if(B.HP==B.Max&&T>.072f&&T<.31f)RT=1;
        if(S.Captures==4&&T>.29f)Snap(TEXT("TacticsBreak"));
        if(T>.81f)
        {
            if(!Verify(B.HP<B.Max&&(S.Classic?Doors.Withdrawals==0:Doors.Withdrawals==1),
                       TEXT("actual gun hit elicits one bounded withdrawal")))return;
            Set(X.Open);Add(X.Aisle,0,20);
            Aim(X.Near+FVector(0,0,113));Next();
        }
    }
    else if(S.Stage==4)
    {
        auto& B=F.Bots[0];
        Aim(B.At(112));
        if(!Verify(F.Nav.Walkable(B.Pos)&&!Doors.Rescues,TEXT("natural chase must remain on the nav field")))return;
        if(S.Captures==5&&FVector::Dist2D(B.Pos,X.Gate.Center)<X.Gate.Half+55.)Snap(TEXT("TacticsCross"));
        if(FVector::Dist2D(F.GetActorLocation(),B.Pos)<186.)
        {
            if(!Verify(S.Captures==6,TEXT("six transition views")))return;
            if(!S.Classic)
            {
                // Only the exceptional recovery branch is fault-injected.
                // Normal crossings above must never have depended on this.
                B.Blocked=2.8f;Doors.Recover(F,B,.016f);
                if(!Verify(Doors.Rescues==1&&F.Nav.Connected(B.Pos)&&FVector::Dist2D(B.Pos,F.GetActorLocation())>=1800.&&
                    !FluxContact::Path(&F,B.At(106),F.Eye->GetComponentLocation()),TEXT("hidden reachable recovery")))return;
            }
            Next();
        }
        else if(T>6.f){Finish(TEXT("failed to traverse the wall opening"));return;}
    }
    else if(T>.27f&&(!Shots||!FScreenshotRequest::IsScreenshotRequested())){Finish(nullptr);return;}
    Axis(EKeys::Gamepad_LeftX,Side);
    Axis(EKeys::Gamepad_LeftY,Forward);
    Axis(EKeys::Gamepad_RightTriggerAxis,RT);
#endif
}
