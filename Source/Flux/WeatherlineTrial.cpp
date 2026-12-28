#include "WeatherlinePrivate.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTraceWitness,"Flux.Weatherline.Support",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FTraceWitness::RunTest(const FString&)
{
    using namespace Weatherline;
    struct FSpan
    {
        V Normal=V{.3,0,1}.Unit();
        double End=2100;
        bool Wall=false;
        bool Center(V P,FProbe& H)
        {
            H={P-Up*(P.Dot(Normal)/Normal.Z),Normal,EBed::Wet,true};
            return P.X<=End;
        }
        bool Edge(V P,FProbe& H){return Center(P,H);}
        bool Empty(const FStamp&,double,double,double)const{return !Wall;}
    } Floor;
    FRequest Landing{{0,0,2},Heading(0),EContact::Land,0,1,1};
    FStamp S;
    if(!Contact(Landing,1.,S,Floor)||S.Radius<30)return TestTrue(TEXT("incline support missing"),false);
    FStream Marks;
    Marks.Push(S);
    FView View{{120,-110,160},{0,1,0},1.12,1,false};
    int Height=0,Wake=0;
    bool Fit=true;
    auto Render=[&](const FCard& Card)
    {
        Height+=Card.Kind==EShape::Drop;
        Wake+=Card.Kind==EShape::Ripple;
        Fit&=Card.Alpha<=.70&&Card.Alpha>0;
        if(Card.Kind==EShape::Sole||Card.Kind==EShape::Ripple)
            Fit&=std::abs(Card.U.Dot(S.N))<.001&&std::abs(Card.W.Dot(S.N))<.001;
    };
    Marks.Paint(View,Render);
    if(!Fit||!Height||!Wake)return TestTrue(TEXT("slope splash and coverage"),false);
    View.Quiet=true;Height=Wake=0;
    Marks.Paint(View,Render);
    if(!Fit||Height||!Wake)return TestTrue(TEXT("quiet profile retains ring only"),false);
    View.Time+=5;
    if(Marks.Paint(View,Render))return TestTrue(TEXT("impact expired"),false);
    Floor.End=18.;
    if(!Contact(Landing,2.,S,Floor)||S.Radius!=0)return TestTrue(TEXT("narrow stamp at lip"),false);
    Floor.End=5.;
    if(Contact(Landing,2.,S,Floor))return TestTrue(TEXT("toe overhang admitted"),false);
    Floor.End=2100.;Floor.Wall=true;
    return TestFalse(TEXT("contact behind a wall"),Contact(Landing,2.,S,Floor));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTraceGait,"Flux.Weatherline.Gait",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FTraceGait::RunTest(const FString&)
{
    using namespace Weatherline;
    for(int Rate:{20,24,30,45,60,90,120,144,165,240})
    {
        FStride Walk;
        int N=0,Pair=0,Skids=0,Side=0;
        auto Step=[&](const FRequest& P)
        {
            if(P.Event==EContact::Land)++Pair;
            if(P.Event==EContact::Skate)++Skids;
            if(P.Event==EContact::Walk)
            {
                if(P.Side==Side)AddError(TEXT("double left or double right"));
                Side=P.Side;++N;
            }
        };
        for(int I=0;I<=5*Rate;++I)
        {
            const double T=double(I)/Rate;
            Walk.Advance({{T*640.,0,2},{1,0,0},T,0,true,false},Step);
        }
        if(N!=19)return TestTrue(TEXT("distance cadence"),false);
        for(int I=1;I<=Rate;++I)
        {
            const double T=double(I)/Rate;
            Walk.Advance({{3200,0,2+490.*T*(1.-T)},{1,0,0},5.+T,490.-980.*T,T>=1.,false},Step);
        }
        for(int I=1;I<=Rate/3;++I)
        {
            const double T=double(I)/Rate;
            Walk.Advance({{3200.+2300.*T,0,2},{1,0,0},6.+T,0,true,true},Step);
        }
        if(Pair!=2||Skids<5||Skids>6)return TestTrue(TEXT("one landing and continuous wake"),false);
        const int Before=N;
        Walk.Sleep();
        Walk.Advance({{1400,0,2},{1,0,0},22.,0,true,false},Step);
        Walk.Advance({{3100,0,2},{1,0,0},22.01,0,true,false},Step);
        if(N!=Before)return TestTrue(TEXT("menu displacement"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

// Synthetic profile. Actuate controller events through the field's normal
// action path. Frame evidence with the camera, never emit fake contacts.
void FluxWeatherlineTrial(AField& F,float Previous)
{
    using namespace Weatherline;
    struct FReport
    {
        TWeakObjectPtr<AField> Pawn;
        TWeakObjectPtr<UProceduralMeshComponent> Old;
        bool Done=false,Held=false,Air=false,Walking=false,Skipped=false;
        int Checks=0,Stage=0,Views=0,N=0,Boots=0,Paws=0,Landing=0,Skids=0,MaxQ=0,MaxFace=0;
        int Frames=0,TotalQ=0,Before=0,UpCount=0,DownCount=0;
        double US=0,MaxError=0;
        float Begin=-1,LandAt=-1,Rest=-1,SlideAt=-1;
    };
    static FReport S;
    if(S.Pawn.Get()!=&F||Previous<=0){S={};S.Pawn=&F;}
    if(S.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Images=FParse::Param(Args,TEXT("FluxShots"));
    const float Now=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& R=F.Weatherline.Canvas;
    bool Input=false,A=false,B=false;
    float Travel=0;
    ON_SCOPE_EXIT
    {
        if(Input&&PC)
        {
            const auto Device=FInputDeviceId::CreateFromInternalId(0);
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftY,
                S.Done?0.f:Travel,Now-Previous,1,FPlatformTime::Cycles64()));
            auto Send=[&](FKey Key,bool Press)
            {
                Press=Press&&!S.Done;
                if(PC->IsInputKeyDown(Key)!=Press)PC->InputKey(FInputKeyEventArgs(nullptr,Device,
                    Key,Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
            };
            Send(EKeys::Gamepad_FaceButton_Bottom,A);
            Send(EKeys::Gamepad_FaceButton_Right,B);
        }
    };
    auto Finish=[&](bool Pass,const TCHAR* Reason)
    {
        S.Done=true;
        if(Pass)
        {
            UE_LOG(LogTemp,Display,TEXT("Weatherline PASS checks=%d visits=4 views=%d frames=%d boots=%d pet=%d land=%d skid=%d up=%d down=%d maxHeelCM=%.3f peakQuads=%d peakQueries=%d avgQueries=%.3f us=%.2f t=%.2f"),
                S.Checks,S.Views,S.Frames,S.Boots,S.Paws,S.Landing,S.Skids,S.UpCount,S.DownCount,S.MaxError,S.MaxFace,
                S.MaxQ,double(S.TotalQ)/FMath::Max(S.Frames,1),S.US/FMath::Max(S.Frames,1),Now);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Weatherline FAIL %s visit=%d wave=%d t=%.3f age=%.2f mesh=%d steps=%d reject=%d paw=%d land=%d skid=%d slide=%.3f pos=%s"),
                Reason,S.Stage,F.P?F.P->Wave:0,Now,F.Age,int(R&&R->Mesh.IsValid()),R?R->Stamps:0,R?R->Reject:0,
                R?R->Actions[3]:0,R?R->Actions[1]:0,R?R->Actions[2]:0,F.Slide,*F.GetActorLocation().ToString());
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){++S.Checks;if(!OK)Finish(false,Why);return OK;};
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&PC&&F.Eye&&F.P&&
        !F.Dead&&!F.Clear&&!F.SaveFail&&!F.TrialFail&&Now<52.f&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.P->SaveRevision()&&FParse::Param(Args,TEXT("FluxWeatherline"))&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen")),
        TEXT("isolated profile, flags or timeout")))return;
    Input=true;
    auto View=[&](const TCHAR* Name)
    {
        if(!Images)return;
        const auto File=FString::Printf(TEXT("Trace%02d%s.png"),++S.Views,Name);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    auto Frame=[&](FVector At)
    {
        const auto Look=(At-F.Eye->GetComponentLocation()).Rotation();
        PC->SetControlRotation(FRotator(FMath::Clamp(Look.Pitch,-75.,-14.),Look.Yaw,0));
    };
    auto& P=*F.P;
    if(Now<.37f)return;
    const bool Ramp=S.Stage==3;
    const int Area=S.Stage+1;
    const int Pet=Area==1?1:Area==2?5:Area==3?2:1;
    if(S.Begin<0)
    {
        F.Ready=true;F.Menu=false;P.CampaignSeed=F.Seed=757;
        P.Level=8;P.Hero=0;P.Equipped=0;P.PetSlot=Pet;
        P.PetTrees.Init(0,5);P.PetXP.Init(0,5);
        P.CacheWave=0;
        if(Ramp){P.Wave=30;PolarGallery::Restore44(P);}
        else
        {
            const int First=Area==1?80:Area==2?64:86;
            for(int Plan=First;Plan<First+5;++Plan)
            {
                P.Wave=PolarGallery::Sector(F.Seed,Plan);
                if(P.Wave>0&&FluxRun::NextBoss(F.Seed,P.Wave)!=P.Wave)break;
            }
        }
        F.Sector();
        if(!Check(!R&&!S.Old.IsValid()&&F.Pets.Id==Pet,TEXT("sector release and pet equip")))return;
        F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
        F.Pets.Cooldown=F.Pets.Period=100;
        for(auto& Unit:F.Bots){Unit.Stun=120;Unit.Attack=140;}
        auto* Move=F.GetCharacterMovement();
        Move->GravityScale=1;Move->JumpZVelocity=480;
        Move->StopMovementImmediately();
        if(Ramp)
        {
            if(!Check(!F.Nav.Spans.IsEmpty()&&!F.Nav.Layered(),TEXT("authored ramp")))return;
            const auto& Span=F.Nav.Spans[0];
            F.SetActorLocation(Span.At(-Span.Outer()-205.,0,99.),false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(0,Span.Vertical?90:0,0));
        }
        S.Begin=Now;S.LandAt=S.SlideAt=S.Rest=-1;
        S.Air=S.Walking=S.Held=S.Skipped=false;
        return;
    }


    const float T=Now-S.Begin;
    if(T<.25f)return;
    if(!Check(R&&R->Peak<=19&&R->Maximum<=Batch&&!R->Failed,TEXT("contact buffers and draw budget")))return;
    if(S.Rest>=0)
    {
        if(Now<S.Rest+.18f)return;
        if(!Check(!R->Visible&&R->Stamps==S.Before,TEXT("pause hides frozen marks")))return;
        F.Menu=false;
        S.Old=R->Mesh;
        S.Stage++;S.Begin=-1;
        if(S.Stage==4)
        {
            F.ReturnHome();
            Finish(!R&&!S.Old.IsValid()&&(!Images||S.Views==11),TEXT("home cleanup and photo count"));
        }
        return;
    }
    if(!Ramp)
    {
        Travel=((T>.36f&&T<1.26f)||(T>1.86f&&T<3.18f&&R->Actions[1]==0)||
              (T>3.94f&&T<4.33f))?.74f:0.f;
        A=T>=2.07f&&T<2.16f;
        B=T>=4.12f&&T<4.22f;
        if(T>2.18f&&T<3.06f&&!F.GetCharacterMovement()->IsMovingOnGround())S.Air=true;
        if(T>1.32f&&T<1.78f&&R->Prints[Pet])
        {
            Frame(R->Heel);
            if(!S.Walking&&T>1.56f)
            {
                S.Walking=true;
                View(Area==1?TEXT("WetHooves"):Area==2?TEXT("SnowPaws"):TEXT("GrateTripod"));
            }
        }
        else if(R->Actions[1]>0&&T<3.83f)
        {
            if(S.LandAt<0)S.LandAt=Now;
            Frame(R->Touchdown);
            if(!S.Held&&Now>S.LandAt+.132f)
            {
                S.Held=true;
                View(Area==1?TEXT("WaterCrown"):Area==2?TEXT("SnowHeel"):TEXT("CinderArc"));
            }
        }
        else if(T>=4.33f&&R->Actions[2]>0)
        {
            Frame(R->Trail);
            if(S.SlideAt<0)S.SlideAt=Now;
            if(!S.Skipped&&Now>S.SlideAt+.10f)
            {
                S.Skipped=true;
                View(Area==1?TEXT("WetSkid"):Area==2?TEXT("SnowWake"):TEXT("HotSkid"));
            }
        }
        else PC->SetControlRotation(FRotator(-18,0,0));
        if(T<5.02f)return;
        if(!Check(S.Walking&&S.Held&&S.Skipped&&S.Air&&R->Actions[0]>=2&&R->Actions[1]>=1&&
            R->Actions[2]>0&&R->Beds[Area]>0&&R->Prints[Pet]>0&&R->WorstHeel<=8.,
            TEXT("surface, plant, jump and slide sequence")))return;
        if(!Check(R->Shape[0]&&R->Shape[3]&&R->Shape[Area==1?1:Area==2?2:9],TEXT("species footprint")))return;
        if(Area==1&&!Check(R->Shape[4]>0&&(R->Quiet||R->Shape[5]>0),TEXT("wet surface and droplets")))return;
        if(Area==3&&!Check(R->Quiet||F.OutputCab.Applied.Flash<=25||R->Shape[7]>0,TEXT("grate sparks")))return;
    }
    else
    {
        const auto& Span=F.Nav.Spans[0];
        const auto Along=Span.Local(F.GetActorLocation()).X;
        const double Yaw=(Span.Vertical?90.:0.)+180.;
        PC->SetControlRotation(FRotator(-44,Yaw,0));
        if(Along<Span.Outer()+84.)Travel=-.83f;
        if(!S.Walking&&Along<0&&F.GetActorLocation().Z>285&&R->Climb>=2)
        {
            View(TEXT("Slope"));S.Walking=true;
        }
        if(Along>Span.Outer()*.16&&!S.Held)
        {
            // Quiet comparison affects the private canvas only.
            R->Limited=true;
            S.Held=true;S.N=R->Reduced;
        }
        if(!S.Skipped&&Along>Span.Outer()*.73&&R->Reduced>S.N+1)
        {
            View(TEXT("Quiet"));S.Skipped=true;
        }
        if(Travel!=0)return;
        if(!Check(S.Walking&&S.Held&&S.Skipped&&R->UpHill>0&&R->DownHill>0&&R->Reduced>S.N,
            TEXT("physical ramp in both directions and sparse branch")))return;
    }
    auto* M=R->Mesh.Get();
    if(!Check(M&&M->GetNumSections()==1&&M->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
       !M->GetGenerateOverlapEvents()&&!M->CanEverAffectNavigation()&&!M->CastShadow&&
       M->GetProcMeshSection(0)&&!M->GetProcMeshSection(0)->bEnableCollision&&
       M->GetProcMeshSection(0)->ProcVertexBuffer.Num()==Batch*4,
       TEXT("single transient collision-free draw")))return;
    S.Frames+=R->Frames;S.TotalQ+=R->Samples;S.US+=R->WorkUS;
    S.MaxFace=FMath::Max(S.MaxFace,R->Maximum);S.MaxQ=FMath::Max(S.MaxQ,R->Peak);
    S.Boots+=R->Actions[0];S.Paws+=R->Actions[3];S.Landing+=R->Actions[1];S.Skids+=R->Actions[2];
    S.MaxError=FMath::Max(S.MaxError,R->WorstHeel);
    S.UpCount+=R->UpHill;S.DownCount+=R->DownHill;
    UE_LOG(LogTemp,Display,TEXT("Weatherline visit=%d wave=%d pet=%d plant=%d boots=%d lands=%d skids=%d heel=%.2fcm capsuleGap=%.2fcm maxTiltDeg=%.2f rejected=%d count=%d reduced=%d"),
        S.Stage,P.Wave,Pet,R->Actions[3],R->Actions[0],R->Actions[1],R->Actions[2],R->WorstHeel,R->PlayerGap,
        FMath::RadiansToDegrees(FMath::Acos(1.-R->HighestTilt)),R->Reject,R->Stamps,R->Reduced);
    S.Rest=Now;S.Before=R->Stamps;
    F.Menu=true;
}
#endif
