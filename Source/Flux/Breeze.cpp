#include "Breeze.h"
#include "Fathom.h"
#include "Field.h"
#include "RailArt.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxDriftAir
{
void FBreeze::Begin(AActor* Owner,int32 Climate,int32 Tier)
{
    if(!IsValid(Owner)||Climate<0||Climate>3||Tier<1||Tier>2||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicBreeze")))return;
    Enabled=true;
    const TCHAR* const Series[]={TEXT("cis_draft_iris_"),TEXT("cis_draft_kiln_"),TEXT("cis_draft_snow_"),TEXT("cis_draft_cup_")};
    const FString Asset=Series[Climate];
    // The closest roof on each side of the entry. Sparse selects the stronger
    // of the two. No asset lookup in an empty or obstructed venue.
    const bool Better=Choice.Left.Merit<Choice.Right.Merit;
    auto Mount=[&](const FSeat& Seat)
    {
        if(!Seat.Present()||Sites>=Tier)return;
        FRig& Rig=Rigs[Sites];
        Rig.Base=Seat.Base;
        Rig.Facing=(-Seat.Base).Rotation().Yaw;
        const FRotator Root(0.,Rig.Facing,0.);
        auto Make=[&](const TCHAR* Name,FVector Offset)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Mesh->SetupAttachment(Owner->GetRootComponent());
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetRelativeLocationAndRotation(Seat.Base+Root.RotateVector(Offset),Root);
            RailArt::Load(Mesh,Asset+Name,FLinearColor(.55f,.52f,.38f),10950.f,false);
            return Mesh;
        };
        auto* Body=Make(TEXT("mast"),FVector::ZeroVector);
        auto* A=Make(TEXT("vane"),FVector(0,-65,316));
        auto* B=Make(TEXT("vane"),FVector(0,65,316));
        if(!Body->GetNumSections()||!A->GetNumSections()||!B->GetNumSections())
        {
            for(auto* C:{Body,A,B})C->DestroyComponent();
            return;
        }
        for(auto* C:{Body,A,B})
        {
            C->SetCastShadow(false);C->SetVisibleInRayTracing(false);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
            C->RegisterComponent();
        }
        Rig.Vanes[0]=A;Rig.Vanes[1]=B;
        ++Sites;
    };
    Mount(Better?Choice.Left:Choice.Right);
    Mount(Better?Choice.Right:Choice.Left);
}

void FBreeze::Tick(UWorld* World,double T,const FluxAir::FView& Cam,FluxAir::FField& Air)
{
    Live=0;
    if(!Enabled)return;
    const auto* PC=World->GetFirstPlayerController();
    const auto* F=PC?Cast<AField>(PC->GetPawn()):nullptr;
    if(!F||!F->Ready||F->Dead||F->Menu||F->Clear||F->Chart||F->Practice||F->Proof.Active||
        PC->GetViewTarget()!=F||F->Tune[6]<=.5f||F->Aim>.15f||Cam.Zoom>.18f)
    {
        Tracks.Clear();
        for(int I=0;I<Sites;++I)Rigs[I].Clock.Hold();
        return;
    }
#if !UE_BUILD_SHIPPING
    const double Start=FPlatformTime::Seconds();
#endif
    const auto& Pattern=Air.Pattern;
    const bool Full=Pattern.Tier==2;
    const FVector Foot=F->GetActorLocation()-FVector(0,0,F->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(T>=Next-1.e-6)
    {
        const double Period=Full?1./30.:1./20.;
        Next=(Next<=T&&T-Next<Period?Next:T)+Period;
        for(int I=0;I<Sites;++I)
        {
            auto& Rig=Rigs[I];
            const FVector Delta=Rig.Base+FVector(0,0,306)-Cam.Eye;
            const double Gap=Delta.Size();
            if(Gap>10700.||(Delta|Cam.Forward)<.26*Gap){Rig.Clock.Hold();continue;}
            const double Speed=FMath::Min(1.,F->GetVelocity().Size2D()/719.);
            const double Near=Speed*FluxAir::Ramp(1.-FVector::Dist2D(Foot,Rig.Base)/1950.);
            Rig.Clock.Run(T,Near);
            for(int J=0;J<2;++J)
            {
                const auto Q=Swing(Rig.Clock.Elapsed,Pattern.Climate,2*I+J,Pattern.Wind,Rig.Clock.Nearby);
                if(auto* V=Rig.Vanes[J].Get())
                    V->SetRelativeRotation(FRotator(Q.Pitch,Rig.Facing+Q.Yaw,Q.Roll));
            }
        }
    }
    // Reuse only free surface slots. The renderer never expands any of the
    // three weather batches. Step effects are disabled for limited flash.
    const int Light=F->OutputCab.Applied.Flash;
    if(Full&&!Air.Sheltered&&Light>25)
    {
        Tracks.Update(Pattern,T,Foot,F->GetCharacterMovement()->IsMovingOnGround());
        auto& Group=Air.Parts[FluxAir::Surface];
        const int Before=Group.Live;
        Tracks.Emit(Pattern,T,Cam,Group.Pose.Num()-Before,Light*.01,
            [&](const FluxAir::FCard& Card){Group.Draw(Card,Cam.Eye);});
        Live=Group.Live-Before;
        Air.Last.Sent[FluxAir::Surface]+=Live;
    }
    else Tracks.Clear();
#if !UE_BUILD_SHIPPING
    Work+=(FPlatformTime::Seconds()-Start)*1000.;
    ++Frames;Accepted+=Live;Peak=FMath::Max(Peak,Live);Steps=Tracks.Turn;
#endif
}
}
