#include "Prizewind.h"
#include "Field.h"
#include "RailArt.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact {bool Path(AField*,FVector,FVector);}

namespace Prizewind
{
void FMachine::Arm(AField& F)
{
    const auto& P=*F.P;
    if(!Milestone(P)||P.EliteRewardWave==P.Wave||P.ReadOnly()||P.TrekPaid>=P.TrekHall)return;
    Seed=P.CampaignSeed;Wave=P.Wave;
    Press.Active=true;
    ShowTo=F.Age+4.25f;
}

static const TCHAR* Name(ETool Item)
{
    return Item==ETool::Bellows?TEXT("Bellows"):Item==ETool::Shuttle?TEXT("Shuttle"):TEXT("Turnkey");
}
FString FMachine::Intro()const
{
    return FString::Printf(TEXT("PRIZEWIND    /    %s + %s    /    Better loot"),Name(Deal(Seed,Wave,0)),Name(Deal(Seed,Wave,1)));
}
FString FMachine::Cue(bool Electric)const
{
    if(Press.Done)return TEXT("Ready! Dodge to bank");
    if(Press.Tool==ETool::Bellows)return TEXT("Bellows   /   Get clear, then hit");
    if(Press.Tool==ETool::Shuttle)return Electric?TEXT("Shuttle   /   Forward or back 2.1m"):TEXT("Shuttle   /   Sidestep 2.1m");
    return Press.Hits?TEXT("Turnkey   /   Land a second hit"):TEXT("Turnkey   /   Two spaced hits");
}
void FMachine::Release()
{
    for(auto* Handle:{&Frame,&Lever})
    {
        if(auto* C=Handle->Get())C->DestroyComponent();
        Handle->Reset();
    }
}
void FMachine::Begin(AField& F,AActor* Owner,FVector Player,FVector Target,FVector Axis)
{
    if(!Press.Active||Press.InPlay||Press.Offered>=2)return;
    Release();
    Press.Start(Deal(Seed,Wave,Press.Offered));
    Start=Player;
    Across=FVector::CrossProduct(Axis,FVector::UpVector);
    if(!IsValid(Owner)||!Owner->GetRootComponent()||!F.Eye)return;
    const auto Forward=(Target-Player).GetSafeNormal2D();
    if(Forward.IsNearlyZero())return;
    const auto Right=FVector::CrossProduct(FVector::UpVector,Forward);
    const auto Eye=F.Eye->GetComponentLocation();
    // Hold position in space beyond the warning edge. Skip solid walls and corners.
    bool Found=false;
    for(double S:{-1.,1.})
    {
        const auto At=Player+Forward*418.+Right*(279.*S)+FVector(0,0,31);
        if(FluxContact::Path(&F,Eye,At)&&FluxContact::Path(&F,Eye,At+FVector(0,0,45))&&
           FluxContact::Path(&F,Eye,At-FVector(0,0,45)))
        {
            Station=At;Found=true;break;
        }
    }
    if(!Found)return;
    const int32 K=int32(Press.Tool);
    static const TCHAR* const Tools[]={TEXT("bellows"),TEXT("shuttle"),TEXT("turnkey")};
    const FString Base=FString(TEXT("cis_prizewind_"))+Tools[K];
    const FLinearColor Paint[]={FLinearColor(1,.57f,.14f),FLinearColor(.16f,.95f,.81f),FLinearColor(.78f,.45f,1)};
    for(int32 I=0;I<2;++I)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetAbsolute(true,true,true);
        C->SetWorldLocation(Station);
        RailArt::Load(C,I?Base+TEXT("_arm"):Base,Paint[K],0.f,false);
        if(C->GetNumSections()!=1){C->DestroyComponent();Release();return;}
        C->SetVisibility(false);
        C->ComponentTags.Add(TEXT("Prizewind"));
        C->RegisterComponent();
        if(I)Lever=C;else Frame=C;
    }
    Update(F,1.f,false);
}

void FMachine::Update(AField& F,float Left,bool Sampling)
{
    if(!Press.InPlay)return;
    if(Sampling)Press.Travel((F.GetActorLocation()-Start)|Across);
    auto* Base=Frame.Get();
    auto* Arm=Lever.Get();
    if(!Base||!Arm||!F.Eye)return;
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Ray=Station-Eye;
    const double Dist=Ray.Size();
    const auto View=F.Eye->GetForwardVector();
    const double Ahead=Ray|View;
    // Do not occupy the sight channel or grow into a near-camera occluder.
    const auto Owner=Base->GetOwner();
    const auto Boss=Owner?Owner->GetActorLocation()-Eye:FVector::ZeroVector;
    const double Cone=Dist>0.?Ahead/Dist:1.;
    const bool Visible=Dist>310.&&Cone>.3&&Cone<.967&&
        (Ray.GetSafeNormal2D()|Boss.GetSafeNormal2D())<.955;
    if(Base->IsVisible()!=Visible){Base->SetVisibility(Visible);Arm->SetVisibility(Visible);}
    if(!Visible)return;
    const bool Still=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<100;
    const float Progress=1-FMath::Clamp(Left,0.f,1.f);
    const float Beat=Still?0.f:FMath::Sin(6.2831853f*Progress);
    auto Facing=(-Ray).Rotation().Quaternion();
    // Thunder lanes span the player left/right. Point the loom front/back
    // by reading its two-way shuttle as an up/down stick cue.
    if(Press.Tool==ETool::Shuttle&&F.BossPact.Electric)
        Facing=Facing*FRotator(0,0,90).Quaternion();
    const auto Mid=Station+FVector(0,0,3.8f*Beat);
    const float Pose=Press.Done?1.f:Still?0.f:.5f+.45f*Beat;
    FQuat Local=FQuat::Identity;
    FVector Slide=FVector::ZeroVector;
    if(Press.Tool==ETool::Bellows)Slide.Z=-14.*Pose;
    if(Press.Tool==ETool::Shuttle)Slide.Y=-19.+38.*Pose;
    if(Press.Tool==ETool::Turnkey)Local=FRotator(0,0,Press.Done?120.f:Still?0.f:Progress*108.f).Quaternion();
    Base->SetWorldLocationAndRotation(Mid,Facing);
    Arm->SetWorldLocationAndRotation(Mid+Facing.RotateVector(Slide),Facing*Local);
}
}
