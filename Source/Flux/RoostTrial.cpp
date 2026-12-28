#include "SkyPet.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "RoostChecks.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSanctuaryRoost,"Flux.Sanctuary.Roost",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSanctuaryRoost::RunTest(const FString&)
{
    int Checks=0;
    const bool Safe=SkyPetMotion::CheckRig(Checks);
    if(!Safe)AddError(FString::Printf(TEXT("Roost rig failed after %d checks"),Checks));
    return TestTrue(TEXT("Flight, head tracking, light and motion settings, detail and socket stability"),Safe&&Checks>470000);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "PetLaw.h"
#include "EscortRig.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace SkyPet::Show
{
    namespace Motion=SkyPetMotion;
    struct FView
    {
        const TCHAR* Name;
        int32 Frame,Bond;
        float Yaw;
        bool Low=false,Quiet=false;
    };
    static constexpr FView Views[]={
        {TEXT("Call"),12,1,18},
        {TEXT("Rest"),39,1,19},
        {TEXT("Travel"),68,6,39},
        {TEXT("Bank"),93,6,151},
        {TEXT("Focus"),111,12,14},
        {TEXT("Strike"),112,12,32},
        {TEXT("Joy"),140,12,26},
        {TEXT("Distant"),184,12,23,true},
        {TEXT("Quiet"),210,12,23,false,true}
    };
    static constexpr int32 Shots=sizeof(Views)/sizeof(Views[0]);
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<AActor> Stage;
        TSharedPtr<FRig> Rig;
        int32 Shot=0,AgeTicks=0,Tests=0,Swaps=0;
        double PoseUs=0;
        int32 Samples=0;
        float Age=0;
        bool Done=false;

        bool ReleaseRig()
        {
            if(!Rig)return true;
            Release(*Rig);
            Release(*Rig);
            Pose(*Rig,FEscortPose{});
            const bool Still=Muzzle(*Rig).IsNearlyZero();
            Rig.Reset();
            if(!Stage.IsValid())return false;
            TInlineComponentArray<UProceduralMeshComponent*> Old(Stage.Get());
            return Still&&Old.Num()==0&&IsValid(Stage->GetRootComponent());
        }
        void Close()
        {
            ReleaseRig();
            if(auto* A=Stage.Get())A->Destroy();
            Stage.Reset();
        }
    };

    // RailArt adds a local grain multiplier and up to 2.35 units of bias.
    // Green stays unsaturated for all three metals. Estimate the multiplier
    // there, then check both other channels including bright clipped edges.
    static bool MatchesMetal(const FColor& C,const FColor& Metal)
    {
        const float Scale=float(C.G)/float(Metal.G);
        return C.A==0&&Scale>=.64f&&Scale<=1.2f&&
            FMath::Abs(float(C.R)-FMath::Min(255.f,Metal.R*Scale))<=8.f&&
            FMath::Abs(float(C.B)-FMath::Min(255.f,Metal.B*Scale))<=7.f;
    }

    static bool Inspect(const AActor* Owner,int32 Id,int32 Tier,bool Low)
    {
        TInlineComponentArray<UProceduralMeshComponent*> Parts(Owner);
        if(Parts.Num()!=Motion::Count(Id))return false;
        const FColor Metals[]={FColor(199,121,69),FColor(255,202,85),FColor(199,234,255)};
        const FColor Expected=FLinearColor::FromSRGBColor(Metals[Tier]).ToFColor(false);
        int32 Triangles=0,Marked=0,Lit=0;
        for(auto* Part:Parts)
        {
            if(!IsValid(Part)||!Part->IsRegistered()||Part->GetGenerateOverlapEvents()||
               Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->CanEverAffectNavigation()||
               !Part->GetAttachParent()||Part->GetComponentTransform().ContainsNaN())return false;
            const int32 Count=Part->GetNumSections();
            if(Count!=2&&Count!=4)return false;
            bool Plated=false;
            for(int32 I=0;I<Count;++I)
            {
                const auto* Section=Part->GetProcMeshSection(I);
                if(!Section||Section->bEnableCollision||!Part->GetMaterial(I)||Section->ProcIndexBuffer.IsEmpty()||
                   Section->bSectionVisible!=((I>=Count/2)==Low))return false;
                if(!Section->bSectionVisible)continue;
                Triangles+=Section->ProcIndexBuffer.Num()/3;
                if(Count==4&&(I&1))
                {
                    auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
                    if(!M||M->K2_GetVectorParameterValue(TEXT("Color")).GetMax()<=0)return false;
                    ++Lit;
                }
                else for(const auto& V:Section->ProcVertexBuffer)if(MatchesMetal(V.Color,Expected)){Plated=true;break;}
            }
            if(Plated)++Marked;
        }
        const bool Pink=Id==Motion::Nori;
        return Triangles>6000&&Triangles<=(Low?10000:34000)&&(Low||Triangles>20000)&&
               Marked>=(Pink?5:12)&&Lit==(Pink?10:6);
    }
}

// This showroom uses the real renderer under an independent actor. The
// escort trial covers following, locomotion, selection and combat events.
void FluxRoostTrial(AField& F,float Previous)
{
    using namespace SkyPet;
    using namespace SkyPet::Show;
    static FRun R;
    if(R.Owner.Get()!=&F||Previous<=0)
    {
        R.Close();R={};R.Owner=&F;R.Profile=F.P.Get();
    }
    if(R.Done)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Walk=F.GetCharacterMovement();
    const auto Check=[&](bool OK,const TCHAR* Detail)
    {
        ++R.Tests;
        if(OK)return true;
        R.Done=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Roost FAIL %s shot=%d tests=%d"),Detail,R.Shot,R.Tests);
        R.Close();FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Practice&&!F.Story&&!F.Proof.Active&&!F.TrialFail&&PC&&Walk&&World&&
        F.Eye&&F.P&&R.Profile.Get()==F.P.Get()&&F.Clock<35.f&&!F.Dead&&
        FParse::Param(FCommandLine::Get(),TEXT("FluxRoost"))&&FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("requires a disposable offscreen journey")))return;
    if(F.Clock<.4f)return;
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;F.Wait=0;F.Spawn=600;F.Left=14;
    F.Trek.Pending=false;F.HasBoss=F.BossPending=false;F.LineOps.Present=false;F.ToastTime=0;
    if(F.Weapon)F.Weapon->SetHiddenInGame(true,true);
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    if(FScreenshotRequest::IsScreenshotRequested())return;

    Walk->StopMovementImmediately();
    F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
    const FRotator View(-7.,0.,0.);
    PC->SetControlRotation(View);
    if(!R.Stage.IsValid())
    {
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=World->SpawnActor<AActor>(Params);
        if(!Check(IsValid(A),TEXT("preview actor")))return;
        R.Stage=A;
        auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorEnableCollision(false);
        if(!Check(!Bind(F,*A,FieldPet::Alone)&&!Bind(F,*A,FieldPet::Tock),TEXT("ignore non-flying pets")))return;
        return;
    }

    if(R.Shot==2*Shots)
    {
        if(!Check(R.Swaps==6&&R.ReleaseRig(),TEXT("release all children and preserve the owner")))return;
        R.Done=true;
        R.Close();
        UE_LOG(LogTemp,Display,TEXT("Roost complete PASS views=%d rigs=%d checks=%d poseUs=%.3f"),
            R.Shot,R.Swaps,R.Tests,R.PoseUs/FMath::Max(1,R.Samples));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto* Actor=R.Stage.Get();
    const int32 Index=R.Shot%Shots;
    const FView& Spec=Views[Index];
    const int32 Id=R.Shot<Shots?Motion::Nori:Motion::Cirrus;
    if(R.AgeTicks==0&&(Index==0||Views[Index-1].Bond!=Spec.Bond))
    {
        if(!Check(R.ReleaseRig(),TEXT("tier swap releases previous parts")))return;
        TArray<int32> TestXP;
        TestXP.SetNumZeroed(FieldPet::Count);
        TestXP[Id-1]=FieldPet::Threshold(Spec.Bond);
        TGuardValue<TArray<int32>> Restore(F.P->PetXP,TestXP);
        R.Rig=Bind(F,*Actor,Id);
        if(!Check(R.Rig.IsValid(),TEXT("pair both detail levels")))return;
        ++R.Swaps;
    }
    R.Age+=FMath::Clamp(F.Clock-Previous,0.f,.05f);
    ++R.AgeTicks;
    const float Frame=float(Spec.Frame);
    const auto Sample=Motion::Sample(Id,Frame);
    FEscortPose P;
    P.Id=Id;P.Bond=Spec.Bond;P.Tier=Motion::Finish(P.Bond);
    P.Time=Sample.Time;P.Move=Sample.Move;P.Settle=Sample.Settle;
    P.Yaw=Sample.Yaw;P.Pitch=Sample.Pitch;P.Wind=Sample.Wind;P.Strike=Sample.Strike;
    P.Joy=Sample.Joy;P.Call=Sample.Call;P.Low=Spec.Low;
    P.Flash=Spec.Quiet?0.f:1.f;P.Reduced=Spec.Quiet;
    const double Half=FMath::DegreesToRadians(FMath::Clamp(double(F.Eye->FieldOfView),55.,118.)*.5);
    const double Depth=(Id==Motion::Nori?65.:96.)/FMath::Tan(Half)+19.;
    const FVector At=F.Eye->GetComponentLocation()+View.Vector()*Depth;
    Actor->SetActorLocationAndRotation(At,FRotator(Sample.Slope,180.+Spec.Yaw,Sample.Bank));
    const double Start=FPlatformTime::Seconds();
    Pose(*R.Rig,P);
    R.PoseUs+=1000000.*(FPlatformTime::Seconds()-Start);
    ++R.Samples;
    const auto Solved=Motion::Solve(Id,P,Sample.Slope,Sample.Bank);
    const auto Mouth=Solved.Place(Id,1,Motion::Port(Id));
    const FVector Want=Actor->GetActorTransform().TransformPosition(FVector(Mouth.X,Mouth.Y,Mouth.Z));
    if(!Check(Muzzle(*R.Rig).Equals(Want,.03),TEXT("live head socket follows the articulated transform")))return;
    if(R.AgeTicks<3||R.Age<.23f)return;
    if(!Check(Inspect(Actor,Id,P.Tier,P.Low),TEXT("lod, trim, materials, registration and collision")))return;
    const FString Name=FString::Printf(TEXT("Roost_%s_%02d_%s"),Id==Motion::Nori?TEXT("Nori"):TEXT("Cirrus"),Index,Spec.Name);
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Roost view %s"),*Name);
    ++R.Shot;
    R.Age=0;R.AgeTicks=0;
}
#endif
