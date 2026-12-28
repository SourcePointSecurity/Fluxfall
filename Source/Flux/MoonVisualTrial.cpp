#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "MoonVisual.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

namespace MoonProof
{
struct FSession
{
    MoonVisual::FRig Rig[3];
    TWeakObjectPtr<UProceduralMeshComponent> Old[7];
    int32 View=0,Seen=0;
    bool Start=false,Retire=false;
    float Since=0;
    void Reset()
    {
        for(auto& R:Rig)MoonVisual::Release(R);
        for(auto& W:Old){if(W.IsValid())W->DestroyComponent();W.Reset();}
    }
};
static bool Check(const MoonVisual::FRig& R,int32 Tier)
{
    if(R.Tier!=Tier||!R.Cue.IsValid()||R.Form<0||R.Form>2||R.Light<0)return false;
    int32 Sections=0,Count=0,Triangles=0,Glow=0;
    for(auto& Ptr:R.Part)
    {
        auto* M=Ptr.Get();
        if(!M||!M->IsRegistered()||M->GetComponentTransform().ContainsNaN()||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!M->ComponentHasTag(TEXT("MoonSpirit")))return false;
        if(!M->IsVisible())continue;
        ++Count;
        for(int32 J=0;J<M->GetNumSections();++J)
        {
            if(!M->IsMeshSectionVisible(J))continue;
            auto* Material=M->GetMaterial(J);
            auto* Data=M->GetProcMeshSection(J);
            if(!Data||!Material||Data->ProcIndexBuffer.IsEmpty()||Data->bEnableCollision)return false;
            if(Material==R.Cue.Get())++Glow;
            Triangles+=Data->ProcIndexBuffer.Num()/3;
            ++Sections;
        }
    }
    return Sections==R.Sections[Tier]&&Glow==1&&Triangles==R.Triangles[Tier]&&
           Count==(Tier?12:21)&&Sections==Count+1&&Triangles<(Tier?2200:10500);
}
static int32 Census(AField& F)
{
    TInlineComponentArray<UProceduralMeshComponent*> List(&F);
    int32 N=0;
    for(auto* M:List)if(IsValid(M)&&M->IsRegistered()&&M->ComponentHasTag(TEXT("MoonSpirit")))++N;
    return N;
}
static bool Legacy(AField& F,FSession& S,FVector Base,float Yaw)
{
    const FVector At[]={{0,0,66},{41,0,78},{33,-14,66},{33,14,66},{-34,-14,66},{-34,14,66},{-46,0,73}};
    const TCHAR* Keys[]={TEXT("wolf_body"),TEXT("wolf_head"),TEXT("wolf_fore"),TEXT("wolf_fore"),TEXT("wolf_hind"),TEXT("wolf_hind"),TEXT("wolf_tail")};
    for(int32 J=0;J<7;++J)
    {
        auto* M=NewObject<UProceduralMeshComponent>(&F);
        S.Old[J]=M;
        M->SetCanEverAffectNavigation(false);M->SetCastShadow(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FluxLoadMesh(M,FString(Keys[J]));
        const FRotator Rot(0,Yaw,0);
        M->SetWorldTransform(FTransform(Rot,Base+Rot.RotateVector(At[J])));M->RegisterComponent();
        if(M->GetNumSections()<=0)return false;
    }
    return true;
}
}
void FluxMoonVisualTrial(AField& F,float Previous)
{
    using namespace MoonProof;
    static FSession S;
    if(Previous<=0){S.Reset();S=FSession{};}
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicWolves"));
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Problem)
    {
        S.Reset();
        if(Problem)
        {
            UE_LOG(LogTemp,Error,TEXT("FluxMoonVisual FAIL %s view=%d"),Problem,S.View);
            F.TrialFail=true;
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxMoonVisual complete PASS views=%d checked=%d classic=%d"),S.View,S.Seen,int(Classic));
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!F.Eye||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires disposable offscreen trial"));return;}
    if(F.Clock>50){End(TEXT("timeout"));return;}
    F.Ready=true;F.Spawn=999;F.Left=60;
    if(F.Clock<.21f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto* PC=Cast<APlayerController>(F.GetController());if(!PC){End(TEXT("no camera"));return;}
    if(!S.Start)
    {
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Swap=F.Reload=F.Fire=F.Kick=0;F.ToastTime=0;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        S.Start=true;S.Since=F.Clock;
        return;
    }
    if(F.Clock-S.Since<.07f)return;
    if(S.Retire){S.Reset();S.Retire=false;if(Census(F)){End(TEXT("lingering joints"));return;}}
    // Compare a seven-mesh reference with the new geometry from identical floor positions.
    const int32 Last=Classic?1:14;
    if(S.View>=Last)
    {
        S.Reset();
        if(Census(F)!=0){End(TEXT("fixture teardown"));return;}
        for(int32 Pass=0;Pass<2;++Pass)
        {
            F.Magic.Mana=100;F.Magic.Cooldown[3]=0;
            if(!F.Magic.Cast(F,3)||F.Magic.ActiveWolves()<1||
               Census(F)!=(Classic?0:F.Magic.ActiveWolves()*MoonStride::Count))
            {End(TEXT("summon/recast"));return;}
        }
        F.Magic.Reset(F);F.SavePending=false;
        End((Census(F)||F.Magic.ActiveWolves())?TEXT("pack release"):nullptr);
        return;
    }
    const int32 Variant=S.View==0?0:(S.View-1)/4;
    const int32 Stage=S.View==0?0:(S.View-1)%4;
    const bool Trio=S.View==13;
    const float Dist=Trio?455.f:Stage==3?1880.f:272.f;
    const FVector Base(Dist,-37,0);
    PC->SetControlRotation((Base+FVector(0,0,71)-F.Eye->GetComponentLocation()).Rotation());
    if(S.View==0)
    {
        if(!S.Old[0].IsValid())
        {
            if(Classic&&MoonVisual::Bind(F,S.Rig[0],0)){End(TEXT("classic override"));return;}
            if(!Legacy(F,S,Base,129)){End(TEXT("old rig"));return;}
        }
    }
    else for(int32 N=0;N<(Trio?3:1);++N)
    {
        const int32 T=Trio?N:Variant;
        auto& R=S.Rig[N];
        const FVector At=Base+(Trio?FVector(N==1?30:0,(N-1)*158.,0):FVector::ZeroVector);
        const float Yaw=Stage==2?161.f:129.f;
        const bool Fresh=R.Form==INDEX_NONE;
        if(Fresh&&!MoonVisual::Bind(F,R,T)){End(TEXT("bind"));return;}
        R.Guard=T==1?1.f:0.f;
        auto Pose=[&](FVector P)
        {
            FVector Tail;
            return MoonVisual::Pose(F,R,F.Nav,P,Yaw,Stage==1?1.f:0.f,2.67f,0.,P+FVector(-119,53,75),Stage==2,
                    Stage==2?.94f:0.f,0,2.46f,N,Tail)&&!Tail.ContainsNaN();
        };
        if(Fresh&&Stage==3)
        {
            if(!Pose(At)||!Check(R,1)||!Pose({1570,0,0})||!Check(R,1)||!Pose({990,0,0})||!Check(R,0)||!Pose({1570,0,0})||!Check(R,0))
            {End(TEXT("retier hysteresis"));return;}
        }
        if(!Pose(At)||!Check(R,Stage==3?1:0)){End(TEXT("joint visibility/material"));return;}
        ++S.Seen;
    }
    if(F.Clock-S.Since<.43f)return;
    if(Shots)
    {
        static const TCHAR* Form[]={TEXT("Wolf"),TEXT("Shield"),TEXT("Hart")};
        static const TCHAR* Frame[]={TEXT("Idle"),TEXT("Stride"),TEXT("Wind"),TEXT("Distance")};
        const FString Name=S.View==0?FString(TEXT("Legacy")):Trio?FString(TEXT("Trio")):FString(Form[Variant])+Frame[Stage];
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Moon")+Name+TEXT(".png")),false,false);
    }
    // Wait until the frame has been submitted before retiring the fixture.
    ++S.View;S.Retire=true;S.Since=F.Clock;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMoonMatrices,"Flux.Moonwell.Matrices",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxMoonMatrices::RunTest(const FString&)
{
    for(int32 T=0;T<3;++T)
    {
        MoonStride::FInputs I;I.Form=T;
        MoonStride::FDrive D;
        MoonStride::FPose O;
        for(int32 N=0;N<270;++N)
        {
            I.Age=N/60.f;I.Stride=N*.218f;I.Motion=N<151?.99f:0.f;I.Guard=T==1?1.f:0.f;
            I.Wind=N>=150&&N<180?(N-150)/30.f:0.f;I.Lunge=N>=180?FMath::Max(0.f,.24f-(N-180)/60.f):0.f;
            D.Follow(I,1.f/60);MoonStride::Shape(O,I,D);const float Steps[]={-8,0,7,13};MoonStride::SetLegs(O,Steps);
            for(const auto& J:O.J)
            {
                const auto V=J.At({1,2,3});
                const FTransform Pose(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.P.X,J.P.Y,J.P.Z),FVector(1,1,J.SZ));
                if(Pose.ContainsNaN()||!Pose.TransformPosition({1,2,3}).Equals(FVector(V.X,V.Y,V.Z),.0001))
                {AddError(TEXT("Mirrored or detached joint"));return false;}
            }
        }
    }
    return true;
}
#endif
#endif
