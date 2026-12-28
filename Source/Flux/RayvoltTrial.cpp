#include "RayvoltVisual.h"
#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "RayvoltChecks.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRayvoltTest,"Flux.Thunder.Rayvolt",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRayvoltTest::RunTest(const FString&)
{
    int Checks=0;
    const int Line=RayvoltMotion::Check(Checks);
    if(Line)AddError(FString::Printf(TEXT("RayvoltChecks.h failed at line %d, after %d checks"),Line,Checks));
    return TestTrue(TEXT("Lighting, lightning, motion, aim selection and articulated sockets"),!Line&&Checks>2500000);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace RayvoltGallery
{
    namespace Rig=RayvoltVisual;
    namespace M=RayvoltMotion;
    struct FView
    {
        const TCHAR* Label;
        int32 Frame;
        float Yaw,Distance,Height;
        bool Quiet=false;
        int32 Flash=100;
    };
    static constexpr FView Views[]={
        {TEXT("Arrival"),4,-18,531,210},
        {TEXT("Glide"),39,-24,510,175},
        {TEXT("Target"),63,24,449,136},
        {TEXT("Fork"),96,0,514,144},
        {TEXT("Fire"),101,-16,527,162},
        {TEXT("DiveAim"),183,-22,483,165},
        {TEXT("Rush"),201,17,504,250},
        {TEXT("Profile"),206,-80,574,144},
        {TEXT("Portrait"),277,35,484,404},
        {TEXT("Storm"),279,26,494,177},
        {TEXT("Release"),287,7,525,189},
        {TEXT("Enrage"),341,-25,486,179},
        {TEXT("Interrupt"),362,-16,456,145},
        {TEXT("Recovery"),397,16,469,180},
        {TEXT("Range"),488,0,2940,158},
        {TEXT("Quiet"),488,-19,521,220,true},
        {TEXT("NoFlash"),488,-19,521,220,false,0},
        {TEXT("Tail"),525,139,514,307}
    };
    static constexpr int32 Count=UE_ARRAY_COUNT(Views);
    struct FRun
    {
        FHostile Stand{};
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<AActor> Actor;
        M::FDrive Reference;
        int32 View=0,Frame=0,Checks=0,Calls=0;
        float Hold=0;
        double PoseUs=0;
        bool Done=false;
        void Close()
        {
            Rig::Release(Stand);
            if(auto* A=Actor.Get())A->Destroy();
            Stand.Actor=nullptr;
            Actor.Reset();
        }
    };
    static FVector Point(M::V P){return FVector(P.X,P.Y,P.Z);}
    static int Inspect(const FHostile& B,const M::FPose& P,bool Far,float Time)
    {
        if(!Rig::IsBound(B)||B.Actor->GetActorEnableCollision())return __LINE__;
        const FTransform World=B.Actor->GetActorTransform();
        if(!World.GetTranslation().Equals(B.At(0),.01)||!World.GetScale3D().Equals(FVector(B.Scale),.001))return __LINE__;
        TInlineComponentArray<UProceduralMeshComponent*> List(B.Actor);
        if(List.Num()!=M::Count+1)return __LINE__;
        UProceduralMeshComponent* Found[M::Count+1]={};
        for(auto* C:List)
        {
            if(!IsValid(C)||!C->IsRegistered()||C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation()||
               C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!C->GetAttachParent()||
               C->GetComponentTransform().ContainsNaN())return __LINE__;
            for(int32 J=0;J<=M::Count;++J)
                if(C->ComponentHasTag(FName(*FString::Printf(TEXT("Rayvolt_%02d"),J))))Found[J]=C;
        }
        if(B.Core!=Found[M::Eye]||B.Limb[0]!=Found[M::CoilL]||B.Limb[1]!=Found[M::CoilR]||
           B.Limb[2]!=Found[M::FoilL]||B.Limb[3]!=Found[M::FoilR])return __LINE__;
        int32 Shown=0,Tris=0;
        for(int32 J=0;J<M::Count;++J)
        {
            auto* C=Found[J];
            if(!C||!C->IsVisible())return __LINE__;
            const auto& Recipe=M::Parts[J];
            const int32 Width=1+int32(Recipe.Lamp>=0)+int32(Recipe.Aux>=0);
            if(C->GetNumSections()!=2*Width)return __LINE__;
            for(int32 I=0;I<2*Width;++I)
            {
                const auto* S=C->GetProcMeshSection(I);
                if(!S||S->bEnableCollision||S->ProcIndexBuffer.IsEmpty()||!C->GetMaterial(I)||
                   S->bSectionVisible!=(Far==(I>=Width)))return __LINE__;
                if(!S->bSectionVisible)continue;
                ++Shown;
                Tris+=S->ProcIndexBuffer.Num()/3;
                const int32 Rank=I%Width;
                if(!Rank)continue;
                const int32 Index=Rank==1?Recipe.Lamp:Recipe.Aux;
                if(Index<0)return __LINE__;
                auto* MID=Cast<UMaterialInstanceDynamic>(C->GetMaterial(I));
                const auto Want=P.Glow[Index];
                if(!MID||!MID->K2_GetVectorParameterValue(TEXT("Color")).Equals(
                    FLinearColor(Want.X,Want.Y,Want.Z,1),.015f))return __LINE__;
            }
            // Compare an off-axis point to verify the orientation as well as the pivot.
            const M::V Probe{9,-4,7};
            const auto At=C->GetComponentTransform().TransformPosition(Point(Probe));
            if(!At.Equals(World.TransformPosition(Point(P.Place(J,Probe))),.085))return __LINE__;
        }
        if(Shown>58||Shown<41||Tris<(Far?6000:24000)||Tris>(Far?12000:40000))return __LINE__;
        FVector At;
        float Radius=0;
        if(Rig::Body(B,-1,At,Radius)||Rig::Body(B,6,At,Radius))return __LINE__;
        for(int32 J=0;J<6;++J)
        {
            if(!Rig::Body(B,J,At,Radius)||!At.Equals(World.TransformPosition(Point(P.Body(J))),.085)||
               !FMath::IsNearlyEqual(Radius,M::Targets[J].Radius*B.Scale))return __LINE__;
            if(J<3&&!Rig::Tip(B,J).Equals(World.TransformPosition(Point(P.Tip(J))),.085))return __LINE__;
        }
        auto* Arc=Found[M::Count];
        if(!Arc||Arc->GetNumSections()!=1||Arc->IsVisible()!=(!Far&&P.Arcs>.02f))return __LINE__;
        const auto* Beam=Arc->GetProcMeshSection(0);
        if(!Beam||Beam->bEnableCollision||Beam->ProcVertexBuffer.Num()!=M::Vertices||
           Beam->ProcIndexBuffer.Num()!=3*M::Faces)return __LINE__;
        if(Arc->IsVisible())
        {
            M::FWire Current;
            Current.Form(P,Time);
            for(int I=0;I<M::Vertices;++I)
                if(!FVector(Beam->ProcVertexBuffer[I].Position).Equals(Point(Current.Points[I]),.085))return __LINE__;
        }
        return 0;
    }
}

void FluxRayvoltTrial(AField& F,float Previous)
{
    using namespace RayvoltGallery;
    static FRun Run;
    if(Run.Owner.Get()!=&F||Previous<=0)
    {
        Run.Close();Run=FRun{};Run.Owner=&F;Run.Profile=F.P.Get();
    }
    if(Run.Done)return;
    auto& B=Run.Stand;
    const auto Check=[&](bool Good,const TCHAR* Reason,int Line=0)
    {
        ++Run.Checks;
        if(Good)return true;
        Run.Done=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Rayvolt FAIL %s line=%d shot=%d frame=%d"),Reason,Line,Run.View,Run.Frame);
        Run.Close();FPlatformMisc::RequestExit(false);
        return false;
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Walk=F.GetCharacterMovement();
    auto* World=F.GetWorld();
    const TCHAR* Args=FCommandLine::Get();
    if(!Check(F.Test&&F.TrialMode&&!F.Practice&&!F.Automation&&!F.Proof.Active&&!F.Story&&
        F.P&&Run.Profile.Get()==F.P.Get()&&F.Eye&&PC&&Walk&&World&&!F.TrialFail&&!F.Dead&&F.Clock<90.f&&
        FParse::Param(Args,TEXT("FluxRayvolt"))&&FParse::Param(Args,TEXT("FluxTrial"))&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen")),
        TEXT("isolated offscreen trial required")))return;
    F.Ready=true;F.Wait=.35f;
    if(F.Clock<.28f||FScreenshotRequest::IsScreenshotRequested())return;
    F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Spawn=600;F.Left=14;F.ToastTime=0;
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    if(F.Weapon)F.Weapon->SetHiddenInGame(true,true);
    Walk->StopMovementImmediately();
    Walk->SetMovementMode(MOVE_Flying);
    const auto Confirm=[&](const M::FInput& I,bool Low)
    {
        const int Line=Inspect(B,M::Solve(Run.Reference,I),Low,Run.Reference.Age);
        return Check(!Line,TEXT("geometry, sockets, currents or shader channels"),Line);
    };
    if(!Run.Frame)
    {
        F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags|=RF_Transient;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        B.Actor=World->SpawnActor<AActor>(Spawn);Run.Actor=B.Actor;
        if(!Check(Run.Actor.IsValid(),TEXT("preview actor")))return;
        auto* Root=NewObject<USceneComponent>(B.Actor,NAME_None,RF_Transient);
        Root->SetCanEverAffectNavigation(false);
        B.Actor->SetRootComponent(Root);Root->RegisterComponent();
        B.Actor->SetActorEnableCollision(false);
        Run.Frame=1;
        auto I=M::Sample(1,0);I.Turn+=180;
        Run.Reference.Step(I);
        B.Pos=B.Prev=FVector(471,0,0);B.Scale=1.f;B.Lift=17.f;
        B.Turn=I.Turn;B.Pursuit=I.State;B.HP=B.Max=580;
        if(!Check(!Rig::Bind(F,B),TEXT("ignore non-Rayvolt host")))return;
        B.Type=14;
        TGuardValue<float> Motion(F.Tune[6],1.f);
        TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,100);
        if(!Check(Rig::Bind(F,B)&&!Rig::Bind(F,B),TEXT("one valid rig per owner"))||!Confirm(I,false))return;
        for(int Depth:{2980,2440,2030,2560})
        {
            B.Pos.X=Depth;
            Rig::Pose(F,B,0,0);
            if(!Confirm(I,Depth==2980||Depth==2440))return;
        }
        return;
    }
    if(!Check(Run.Actor.IsValid()&&Rig::IsBound(B),TEXT("owner lifetime")))return;
    if(Run.View==Count)
    {
        Rig::Release(B);Rig::Release(B);Rig::Pose(F,B,0,0);
        TInlineComponentArray<UProceduralMeshComponent*> Parts(B.Actor);
        FVector At;float Radius=0;
        if(!Check(!Rig::IsBound(B)&&!B.RayRig&&!B.Core&&!B.Limb[0]&&!B.Limb[1]&&!B.Limb[2]&&!B.Limb[3]&&
            !Rig::Body(B,0,At,Radius)&&!Parts.Num(),TEXT("idempotent release")))return;
        auto I=M::Sample(1,0);I.Turn=207;
        B.Pursuit=I.State;B.Turn=I.Turn;B.Scale=.85f;B.Lift=28.f;
        Run.Reference={};Run.Reference.Step(I);
        TGuardValue<float> Motion(F.Tune[6],1.f);
        TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,100);
        if(!Check(Rig::Bind(F,B),TEXT("new transformed spawn"))||!Confirm(I,false))return;
        Run.Done=true;Run.Close();
        UE_LOG(LogTemp,Display,TEXT("Rayvolt PASS views=%d checks=%d poses=%d meanPoseUs=%.3f"),
            Run.View,Run.Checks,Run.Calls,Run.PoseUs/FMath::Max(1,Run.Calls));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& View=Views[Run.View];
    TGuardValue<float> Motion(F.Tune[6],View.Quiet?0.f:1.f);
    TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,View.Flash);
    F.SetActorLocation(FVector(0,0,View.Height-68.f),false,nullptr,ETeleportType::TeleportPhysics);
    B.Pos=FVector(View.Distance,0,0);
    const auto Apply=[&](M::FInput I)
    {
        I.Flash=View.Flash*.01f;I.Reduced=View.Quiet;
        B.Turn=I.Turn;B.Pursuit=I.State;
        B.Lift=18.f*(1.f-I.State.Rush)*(1.f-I.State.Broken);
        Run.Reference.Step(I);
        const double Start=FPlatformTime::Seconds();
        Rig::Pose(F,B,I.Dt,I.Speed);
        Run.PoseUs+=1000000.*(FPlatformTime::Seconds()-Start);
        ++Run.Calls;
        return I;
    };
    // Advance at the same fixed sample times as the authoring file. A
    // zero-step orbit changes camera framing without introducing a bank.
    if(Run.Frame<View.Frame)
    {
        auto Prior=M::Sample(float(Run.Frame),0);Prior.Turn+=180;
        Apply(Prior);
    }
    for(int Step=0;Step<5&&Run.Frame<View.Frame;++Step)
    {
        auto Next=M::Sample(float(++Run.Frame),1.f/30.f);Next.Turn+=180;
        Apply(Next);
    }
    PC->SetControlRotation((B.At(156)-F.Eye->GetComponentLocation()).Rotation());
    if(Run.Frame<View.Frame)return;
    auto Still=M::Sample(float(View.Frame),0);
    Still.Turn=180.f+View.Yaw;
    const auto Read=Apply(Still);
    Run.Hold+=FMath::Clamp(F.Clock-Previous,0.f,.05f);
    if(Run.Hold<.25f)return;
    if(!Confirm(Read,View.Distance>=2760))return;
    const FString Name=FString(TEXT("Rayvolt"))+View.Label;
    if(FParse::Param(Args,TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Rayvolt view %s"),*Name);
    Run.Hold=0;
    ++Run.View;
}
#endif
