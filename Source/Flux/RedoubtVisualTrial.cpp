#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "RedoubtRig.h"
#include "RedoubtArt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace WatchShowcase
{
struct FView
{
    const TCHAR* Label;
    int32 Unit,Rank;
    float Distance,Target,Yaw,Pitch,Fire,Health,Power,Time;
};
// Absolute poses keep captures identical even if screenshots take several frames.
constexpr FView Views[]={
    {TEXT("Engine"),0,1,604,189,207,0,0,1,1,3.65f},
    {TEXT("Critical"),0,1,556,180,180,0,0,.19f,.43f,7},
    {TEXT("Pad"),1,0,211,24,201,0,0,1,0,0},
    {TEXT("Sentry1"),1,1,285,87,217,1,0,1,1,2.5f},
    {TEXT("Sentry2"),1,2,285,87,217,1,0,1,1,2.5f},
    {TEXT("Sentry3"),1,3,285,87,217,1,0,1,1,2.5f},
    {TEXT("Kick"),1,3,304,90,249,22,1,1,1,2.69f},
    {TEXT("Coil1"),2,1,317,98,203,0,0,1,1,4.7f},
    {TEXT("Coil2"),2,2,317,98,203,0,0,1,1,4.7f},
    {TEXT("Coil3"),2,3,317,98,203,0,0,1,1,4.7f},
    {TEXT("Lure1"),3,1,310,99,203,3,0,1,1,3.2f},
    {TEXT("Lure2"),3,2,310,99,203,3,0,1,1,3.2f},
    {TEXT("Lure3"),3,3,310,99,203,3,0,1,1,3.2f},
    {TEXT("Console"),4,1,240,78,201,0,0,1,1,1.61f},
    {TEXT("Locked"),5,1,195,54,205,0,0,1,0,4},
    {TEXT("Unlocked"),5,1,195,54,205,0,0,1,1,4}
};
struct FState
{
    TWeakObjectPtr<AField> Owner;
    RedoubtRig::FMachine Machine;
    int32 Stage=0,Checks=0,Kind=-1;
    float Start=0;
    bool Done=false;
    TWeakObjectPtr<UProceduralMeshComponent> Root;
};

static bool Verify(FState& State,const FView& View,FVector Center,float Home)
{
    auto& Rig=State.Machine;
    if(!Rig.Alive()||Rig.Count()!=RedoubtMotion::Count(View.Unit)||Rig.Part(0)!=State.Root.Get())return false;
    const auto P=RedoubtMotion::Pose(View.Unit,View.Time,View.Rank,View.Pitch,View.Yaw-Home,View.Fire,View.Health,View.Power);
    int32 Faces=0,Sections=0;
    for(int32 J=0;J<Rig.Count();++J)
    {
        auto* M=Rig.Part(J);
        if(!IsValid(M)||!M->IsRegistered()||M->GetComponentTransform().ContainsNaN()||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||M->GetGenerateOverlapEvents()||
           M->GetNumSections()<1||M->GetNumSections()>10||
           M->IsVisible()!=(RedoubtMotion::Grade(View.Unit,J)<=P.Rank))return false;
        if(J&&M->GetAttachParent()!=Rig.Part(RedoubtMotion::Parent(View.Unit,J)))return false;
        if(J&&M->IsVisible())
        {
            const auto& D=P.Joint[J];
            if(!M->GetRelativeLocation().Equals(FVector(D.X,D.Y,D.Z),.01)||
               !M->GetRelativeRotation().Quaternion().Equals(FRotator(D.Pitch,D.Yaw,D.Roll).Quaternion(),1.e-4))return false;
        }
        for(int32 K=0;K<M->GetNumSections();++K)
        {
            const auto* Data=M->GetProcMeshSection(K);
            if(!Data||Data->bEnableCollision||!Data->bSectionVisible||
               !Data->ProcIndexBuffer.Num()||!M->GetMaterial(K))return false;
            Faces+=Data->ProcIndexBuffer.Num()/3;
            ++Sections;
        }
    }
    if(Faces>24000||Sections>90||Rig.Muzzle().ContainsNaN())return false;
    if(View.Unit==RedoubtMotion::Cannon)
    {
        const auto Start=Center+FVector(0,0,P.Joint[2].Z+P.Joint[3].Z);
        const auto End=Start+FRotator(View.Pitch,View.Yaw,0).Vector()*(P.Joint[4].X+68.f);
        if(!Rig.Muzzle().Equals(View.Rank?End:Center,.01))return false;
    }
    // A rank-zero post has only the socket pad. Its hidden emitter resolves to the base.
    if(RedoubtMotion::Defense(View.Unit)&&View.Rank==0&&!Rig.Muzzle().Equals(Center,.01))return false;
    if(View.Unit==RedoubtMotion::Coil&&View.Rank>0&&!Rig.Muzzle().Equals(Center+FVector(0,0,106),.01))return false;
    ++State.Checks;
    return true;
}
}

void FluxRedoubtArt(AField& F,float Previous)
{
    using namespace WatchShowcase;
    static WatchShowcase::FState S;
    if(Previous<=0||S.Owner.Get()!=&F)
    {
        S.Machine.Clear();
        S=WatchShowcase::FState{};
        S.Owner=&F;
    }
    if(S.Done)return;
    auto End=[&](const TCHAR* Why)
    {
        S.Done=true;
        S.Machine.Clear();
        S.Machine.Clear();
        if(!Why&&(S.Machine.Alive()||S.Machine.Count()||S.Machine.Part(0)))Why=TEXT("teardown");
        if(Why){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RedoubtArt FAIL %s view=%d checks=%d"),Why,S.Stage,S.Checks);
        }
        else UE_LOG(LogTemp,Display,TEXT("RedoubtArt complete PASS views=%d checks=%d"),S.Stage,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires offscreen disposable trial"));return;}
    if(F.Clock>85.f){End(TEXT("timeout"));return;}
    if(F.Clock<.21f)return;
    F.Ready=true;F.SavePending=false;F.Wait=.35f;
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Stage>=int32(UE_ARRAY_COUNT(WatchShowcase::Views))){End(nullptr);return;}
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("missing camera"));return;}
    const auto& V=WatchShowcase::Views[S.Stage];
    const FVector Site(0,0,1);
    const float Home=V.Unit==RedoubtMotion::Cannon?184.f:V.Yaw;
    if(S.Kind<0)
    {
        F.Menu=F.Chart=false;F.Spawn=999;F.Left=60;F.HasBoss=F.BossPending=false;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        F.SetActorHiddenInGame(true);
        if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
        if(S.Machine.Bind(F,static_cast<RedoubtRig::EUnit>(255),Site,0)||S.Machine.Alive())
        {End(TEXT("invalid machine accepted"));return;}
    }
    if(V.Unit!=S.Kind)
    {
        if(!S.Machine.Bind(F,static_cast<RedoubtRig::EUnit>(V.Unit),Site,Home))
        {End(TEXT("bind"));return;}
        S.Root=S.Machine.Part(0);S.Kind=V.Unit;
        if(RedoubtMotion::Defense(S.Kind))
        {
            // Exercise downgrades and dormant empty pads on the same actor.
            for(const int32 Rank:{1,2,3,0,3,2,1,0})
            {
                auto Pose=V;Pose.Rank=Rank;
                S.Machine.Update(Pose.Time,Rank,FRotator(Pose.Pitch,Pose.Yaw,0),Pose.Fire,Pose.Health,Pose.Power);
                if(!WatchShowcase::Verify(S,Pose,Site,Home)){End(TEXT("rank transition"));return;}
            }
        }
    }
    if(S.Start==0)
    {
        F.SetActorLocation(FVector(-V.Distance,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        S.Start=F.Clock;
    }
    const FVector Target=Site+FVector(0,0,V.Target);
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    S.Machine.Update(V.Time,V.Rank,FRotator(V.Pitch,V.Yaw,0),V.Fire,V.Health,V.Power);
    if(!WatchShowcase::Verify(S,V,Site,Home)){End(TEXT("pose, mesh, socket or attachment"));return;}
    if(F.Clock-S.Start<.52f)return;
    if(FVector::DotProduct(F.Eye->GetForwardVector(),(Target-F.Eye->GetComponentLocation()).GetSafeNormal())<.99)
    {End(TEXT("framing"));return;}
    const FString Name=FString::Printf(TEXT("Redoubt%s.png"),V.Label);
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    UE_LOG(LogTemp,Display,TEXT("RedoubtArt view %s"),*Name);
    S.Start=0;++S.Stage;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRedoubtMachines,"Flux.Redoubt.Machines",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRedoubtMachines::RunTest(const FString&)
{
    for(int32 K=0;K<6;++K)
    {
        const int32 N=RedoubtMotion::Count(K);
        for(int32 J=0;J<N;++J)
        {
            const auto Parent=RedoubtMotion::Parent(K,J);
            if(Parent>=J||(J&&Parent<0)||(!J&&Parent!=-1)||!RedoubtArt::Supported(RedoubtArt::Key(K,J)))
            {AddError(TEXT("Broken asset or parent mapping"));return false;}
        }
        for(int32 Frame=0;Frame<240;++Frame)
        {
            auto P=RedoubtMotion::Pose(K,Frame/30.f,Frame%4,Frame*2.f-85,Frame*6.f,float(Frame%8)/7,1,float(Frame%31)/30);
            for(int32 J=0;J<N;++J)
            {
                const auto& D=P.Joint[J];
                if(FVector(D.X,D.Y,D.Z).ContainsNaN()||FRotator(D.Pitch,D.Yaw,D.Roll).ContainsNaN())
                {AddError(TEXT("Non-finite asset transform"));return false;}
            }
        }
    }
    TestFalse(TEXT("Reject unknown variants"),RedoubtArt::Supported(TEXT("watchrig_pad_lo")));
    return true;
}
#endif
#endif
