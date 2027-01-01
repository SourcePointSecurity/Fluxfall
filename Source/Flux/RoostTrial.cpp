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
#include "GroundKinetics.h"
#include "GroundPet.h"
#include "PetReplyPose.h"
#include "BondPose.h"
#include "SilverLayer.h"
#include "Engine/Texture2D.h"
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
    static constexpr const TCHAR* NewNames[]={TEXT("Rime"),TEXT("Brim"),TEXT("Fin"),TEXT("Mica"),TEXT("Lux")};
    static_assert(UE_ARRAY_COUNT(NewNames)==FieldPet::Lux-FieldPet::Tock);
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<AActor> Stage;
        TSharedPtr<FRig> Rig;
        TSharedPtr<GroundPet::FRig> Walker;
        int32 Shot=0,AgeTicks=0,Tests=0,Swaps=0;
        double PoseUs=0;
        int32 Samples=0;
        float Age=0;
        bool Done=false;

        bool ReleaseRig()
        {
            if(!Rig&&!Walker)return true;
            bool Still=false;
            if(Walker)
            {
                GroundPet::Release(*Walker);
                GroundPet::Release(*Walker);
                GroundPet::Pose(*Walker,FEscortPose{});
                Still=GroundPet::Muzzle(*Walker).IsNearlyZero();
                Walker.Reset();
            }
            else
            {
                Release(*Rig);
                Release(*Rig);
                Pose(*Rig,FEscortPose{});
                Still=Muzzle(*Rig).IsNearlyZero();
                Rig.Reset();
            }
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
        if(Parts.Num()!=Motion::Count(Id)+GroundKinetics::Count(Id))return false;
        const FColor Metals[]={FColor(199,121,69),FColor(255,202,85),FColor(199,234,255)};
        const FColor Expected=FLinearColor::FromSRGBColor(Metals[Tier]).ToFColor(false);
        int32 Triangles=0,Marked=0,Lit=0,Coated=0;
        const bool NewPet=FieldPet::Newcomer(Id);
        const bool Detail=NewPet&&FluxSilver::Enabled()&&
            !FParse::Param(FCommandLine::Get(),TEXT("ClassicPartners"))&&
            !FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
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
                else
                {
                    bool Printed=false;
                    for(const auto& V:Section->ProcVertexBuffer)
                    {
                        Plated|=MatchesMetal(V.Color,Expected);
                        if(!NewPet||V.UV2.X<.5)continue;
                        if(V.UV1.X<0||V.UV1.X>1||V.UV1.Y<0||V.UV1.Y>1)return false;
                        Printed=true;
                    }
                    if(Printed)
                    {
                        auto* Coat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
                        auto* Tile=Coat?Cast<UTexture2D>(Coat->K2_GetTextureParameterValue(TEXT("PartnerEnamel"))):nullptr;
                        if(Detail)
                        {
                            const auto Key=FString(TEXT("T_Partner_"))+NewNames[Id-6];
                            if(!Tile||!Tile->SRGB||Tile->GetSizeX()!=2048||Tile->GetSizeY()!=2048||Tile->GetName()!=Key)return false;
                        }
                        else if(Tile)return false;
                        ++Coated;
                    }
                }
            }
            if(Plated)++Marked;
        }
        if(NewPet)
        {
            static constexpr int32 NearCount[]={15520,18592,15848,22922,20090};
            static constexpr int32 FarCount[]={3098,3652,3224,3524,4468};
            static constexpr int32 Prints[]={3,5,10,11,7};
            const int32 Index=Id-6;
            return Triangles==(Low?FarCount:NearCount)[Index]&&Marked>=6&&
                Lit==(Motion::Count(Id)?7:6)&&Coated==Prints[Index];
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
    const bool Partners=FParse::Param(FCommandLine::Get(),TEXT("FluxPartnerStudio"));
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
    if(Partners&&!Check(!F.Automation&&!F.SaveFail&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&
        F.P->GetOuter()==GetTransientPackage(),TEXT("isolated companion inspection")))return;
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

    if(R.Shot==(Partners?5:2)*Shots)
    {
        if(!Check(R.Swaps==(Partners?15:6)&&R.ReleaseRig(),TEXT("release all children and preserve the owner")))return;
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
    const int32 Id=Partners?6+R.Shot/Shots:R.Shot<Shots?Motion::Nori:Motion::Cirrus;
    const bool Ground=GroundKinetics::Count(Id)>0;
    if(R.AgeTicks==0&&(Index==0||Views[Index-1].Bond!=Spec.Bond))
    {
        if(!Check(R.ReleaseRig(),TEXT("tier swap releases previous parts")))return;
        TArray<int32> TestXP;
        TestXP.SetNumZeroed(FieldPet::Count);
        TestXP[Id-1]=FieldPet::Threshold(Spec.Bond);
        TGuardValue<TArray<int32>> Restore(F.P->PetXP,TestXP);
        if(Ground)R.Walker=GroundPet::Bind(F,*Actor,Id);
        else R.Rig=Bind(F,*Actor,Id);
        if(!Check(Ground?R.Walker.IsValid():R.Rig.IsValid(),TEXT("pair both detail levels")))return;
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
    if(Partners)
    {
        P.Stride=FMath::Fmod(P.Time*2.92f,1.f);P.Speed=P.Move*192;
        if(Index==3)P.LinkLeft=3.72f;
        if(Index==4)P.ArtLoad=.87f;
        if(Index==5){P.Wind=0;P.Strike=.63f;P.ArtPulse=.62f;P.AnswerLeft=1.61f;}
    }
    const double Half=FMath::DegreesToRadians(FMath::Clamp(double(F.Eye->FieldOfView),55.,118.)*.5);
    const double Size=Partners?(Id==FieldPet::Rime?129.:Id==FieldPet::Mica?113.:Id==FieldPet::Brim?96.:103.):
        Id==Motion::Nori?65.:96.;
    const double Depth=Size/FMath::Tan(Half)+19.;
    const double Height=Ground?(Id==FieldPet::Rime?44.:Id==FieldPet::Brim?21.:33.):0.;
    const FVector At=F.Eye->GetComponentLocation()+View.Vector()*Depth-FVector(0,0,Height);
    const float Slope=Ground?0.f:Sample.Slope-(Partners?12.f:0.f);
    const float Bank=Ground?0.f:Sample.Bank;
    Actor->SetActorLocationAndRotation(At,FRotator(Slope,180.+Spec.Yaw,Bank));
    const double Start=FPlatformTime::Seconds();
    if(Ground)GroundPet::Pose(*R.Walker,P);
    else Pose(*R.Rig,P);
    R.PoseUs+=1000000.*(FPlatformTime::Seconds()-Start);
    ++R.Samples;
    FVector Port;
    if(Ground)
    {
        GroundKinetics::Frame Solved;
        GroundKinetics::Solve(Solved,P);
        const auto Tip=GroundKinetics::PartnerTip(Id);
        const auto Mouth=Solved.Parts[1].Place(Tip.X,Tip.Y,Tip.Z);
        Port=FVector(Mouth.X,Mouth.Y,Mouth.Z);
    }
    else
    {
        const auto Solved=Motion::Solve(Id,P,Slope,Bank);
        const auto Mouth=Solved.Place(Id,1,Motion::Port(Id));
        Port=FVector(Mouth.X,Mouth.Y,Mouth.Z);
    }
    const FVector Want=Actor->GetActorTransform().TransformPosition(Port);
    const FVector Actual=Ground?GroundPet::Muzzle(*R.Walker):Muzzle(*R.Rig);
    if(!Check(Actual.Equals(Want,.03),TEXT("live head socket follows the articulated transform")))return;
    if(R.AgeTicks<3||R.Age<.23f)return;
    if(!Check(Inspect(Actor,Id,P.Tier,P.Low),TEXT("lod, trim, materials, registration and collision")))return;
    const TCHAR* Species=Partners?NewNames[Id-6]:Id==Motion::Nori?TEXT("Nori"):TEXT("Cirrus");
    const FString Name=FString::Printf(TEXT("Roost_%s_%02d_%s"),Species,Index,Spec.Name);
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Roost view %s"),*Name);
    ++R.Shot;
    R.Age=0;R.AgeTicks=0;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPartnerMechanisms,"Flux.Escort.PartnerMechanisms",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPartnerMechanisms::RunTest(const FString&)
{
    for(int32 Id=FieldPet::Rime;Id<=FieldPet::Lux;++Id)
    {
        FEscortPose P;P.Id=Id;P.Move=.31f;P.Speed=133;P.ArtLoad=.91f;
        const auto Reply=FieldPet::FReplyPose::Sample(4.6f,0,1,false);
        const auto Art=FieldPet::FBondPose::Sample(P);
        if(GroundKinetics::Count(Id))
        {
            GroundKinetics::Frame Raw;
            GroundKinetics::Solve(Raw,P);
            auto A=Raw,B=Raw;
            Reply.Ground(Id,A);Art.Ground(Id,B);
            const auto Motion=[&](const GroundKinetics::Frame& Q)
            {
                return FMath::Abs(Q.Parts[4].Roll-Raw.Parts[4].Roll)+FMath::Abs(Q.Parts[4].Pitch-Raw.Parts[4].Pitch);
            };
            if(Motion(A)<1||Motion(B)<1||A.Lamp<=Raw.Lamp||B.Lamp<=Raw.Lamp)return false;
            for(int32 J=0;J<4;++J)
            {
                const int32 I=10+3*J;
                if((A.Parts[I].At-Raw.Parts[I].At).Len()>.001f||(B.Parts[I].At-Raw.Parts[I].At).Len()>.001f)return false;
            }
            if((Raw.Tip-A.Tip).Len()>.001f||(Raw.Tip-B.Tip).Len()>.001f)return false;
        }
        else
        {
            const auto Raw=SkyPetMotion::Solve(Id,P,7,4);
            auto A=Raw,B=Raw;
            Reply.Sky(Id,A);Art.Sky(Id,B);
            const int32 Tail=Id==FieldPet::Fin?16:13;
            if(FMath::Abs(A.J[Tail].Pitch-Raw.J[Tail].Pitch)<1||FMath::Abs(B.J[5].Pitch-Raw.J[5].Pitch)<1||
                A.Signal<=Raw.Signal||B.Signal<=Raw.Signal)return false;
            const auto Port=SkyPetMotion::Port(Id);
            const auto Tip=Raw.Place(Id,1,Port);
            for(const auto* Now:{&A,&B})
            {
                const auto Q=Now->Place(Id,1,Port);
                if(Q.X!=Tip.X||Q.Y!=Tip.Y||Q.Z!=Tip.Z)return false;
            }
        }
    }
    return true;
}
#endif
#endif
