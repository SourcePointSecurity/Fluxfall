#include "Field.h"
#include "PolarGallery.h"
#if !UE_BUILD_SHIPPING
#include "NightglassPanorama.h"
#include "ProofLight.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Nightglass
{
struct FView
{
    int32 Wave, Climate, Plan, Mood;
    double Y, Eye, Pitch, Yaw;
    const TCHAR* Label;
};
constexpr FView Shots[]={
    {47,0,22,0,0,166,7,6,TEXT("Halcyon")},
    {189,1,12,0,0,166,7,-6,TEXT("Bellows")},
    {1,2,0,0,0,166,7,6,TEXT("Cirrus")},
    {139,3,21,2,0,166,7,6,TEXT("Garland")},
    {112,0,42,1,140,260,12,-18,TEXT("HalcyonAlt")},
    {49,1,31,2,140,260,12,18,TEXT("BellowsAlt")},
    {14,2,25,2,-140,260,12,-18,TEXT("CirrusAlt")},
    {152,3,35,1,-140,260,12,-18,TEXT("GarlandAlt")}
};
struct FSurvey
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UProceduralMeshComponent> Previous;
    int32 Index=0, Views=0;
    bool Active=false,Finished=false;
    float At=0;
};
static bool Setup(AField& F,const FView& V)
{
    F.P->Wave=V.Wave;
    // Compare the same eight 44-plan districts even after the campaign selector grows.
    PolarGallery::Restore44(*F.P);
    F.P->BeaconWave=0;
    F.P->Equip(0);F.Sector();
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Spawn=999;F.Left=26;F.Anomaly=0;F.BossPending=false;F.HasBoss=false;F.ToastTime=0;
    for(auto& B:F.Bots)
    {
        StormWarden::Silence(B);
        if(IsValid(B.Actor))B.Actor->Destroy();
    }
    F.Bots.Reset();
    F.SetActorLocation(FVector(0,V.Y,V.Eye-68.),false,nullptr,ETeleportType::TeleportPhysics);
    CastChecked<APlayerController>(F.GetController())->SetControlRotation(FRotator(V.Pitch,V.Yaw,0));
    return F.LayoutSeed==757+7919*V.Wave&&F.Biome==V.Climate+1&&F.Nav.Walkable(F.GetActorLocation());
}
static bool Census(AField& F,const FView& V,FSurvey& Tour,bool Old)
{
    auto* World=F.GetWorld();
    const auto* P=Probe(World);
    if(P)UE_LOG(LogTemp,Display,TEXT("Panorama state %d plan=%d climate=%d mood=%d time=%.3f"),Tour.Index,P->District,P->Climate,P->Mood,double(P->PosedAt));
    if(!P||!F.Eye||!F.Weapon||!F.Weapon->IsVisible()||!F.Bots.IsEmpty())return false;
    if(FVector::Dist(F.Eye->GetComponentLocation(),{0,V.Y,V.Eye})>8.)return false;
    if(auto* Released=Tour.Previous.Get())if(Released->IsRegistered())return false;
    AActor* Owner=nullptr;
    for(TActorIterator<AActor> I(World);I;++I)
    {
        if(!I->ActorHasTag(TEXT("FluxArena"))||I->IsActorBeingDestroyed())continue;
        if(Owner)return false;
        Owner=*I;
    }
    if(!Owner)return false;
    TInlineComponentArray<UStaticMeshComponent*> Skies(Owner);
    int32 Layers=0;
    for(auto* S:Skies)
        if(S->ComponentHasTag(TEXT("NightglassStrata")))
        {
            auto* Mid=Cast<UMaterialInstanceDynamic>(S->GetMaterial(0));
            if(!S->IsRegistered()||S->IsCollisionEnabled()||!S->IsVisible()||
               !Mid||!Mid->GetBaseMaterial()||Mid->GetBaseMaterial()->GetName()!=TEXT("M_Nightglass"))return false;
            FLinearColor State;
            if(!Mid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("AirState")),State)||
                State.R<=0.f||State.G<.2f||State.G>.8f||State.B<0.f||State.B>1.f)return false;
            ++Layers;
        }
    if(Layers!=(Old||FParse::Param(FCommandLine::Get(),TEXT("ClearSky"))?0:1))return false;
    int32 Tagged=0,Sections=0,Triangles=0;
    TInlineComponentArray<UProceduralMeshComponent*> Meshes(Owner);
    for(auto* C:Meshes)Tagged+=int32(C->ComponentHasTag(TEXT("NightglassPanorama")));
    if(Tagged!=(Old?0:4))return false;
    if(Old)
    {
        if(P->Climate!=INDEX_NONE)return false;
        for(const auto& Part:P->Part)if(Part.IsValid())return false;
    }
    else
    {
        if(P->Climate!=V.Climate||P->Mood!=V.Mood||P->District!=V.Plan||P->PosedAt<.12)return false;
        const auto Frame=SkylineCourse::Route(P->Climate,P->District,P->Mood,P->Skyline,P->PosedAt,P->Berth.Present());
        const auto Start=SkylineCourse::Route(P->Climate,P->District,P->Mood,P->Skyline,0.,P->Berth.Present());
        bool Moved=false;
        for(int32 K=0;K<NightglassMotion::Count;++K)
        {
            auto* Mesh=P->Part[K].Get();
            if(!Mesh||Mesh->GetOwner()!=Owner||Mesh->GetAttachParent()!=Owner->GetRootComponent()||
                !Mesh->IsRegistered()||!Mesh->IsVisible()||Mesh->CastShadow||Mesh->GetGenerateOverlapEvents()||
                Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Mesh->GetNumSections()<1||
                Mesh->GetComponentTransform().ContainsNaN())return false;
            const auto& J=Frame.Part[K];
            const auto& A=Start.Part[K];
            const FTransform X(FRotator(0,J.Yaw,J.Roll),FVector(J.X,J.Y,J.Z));
            if(!Mesh->GetRelativeTransform().Equals(X,.001))return false;
            Moved|=FMath::Abs(J.X-A.X)+FMath::Abs(J.Y-A.Y)+FMath::Abs(J.Roll-A.Roll)+FMath::Abs(J.Yaw-A.Yaw)>.01;
            for(int32 S=0;S<Mesh->GetNumSections();++S)
            {
                ++Sections;
                const auto* Part=Mesh->GetProcMeshSection(S);
                auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(S));
                if(!Part||Part->ProcIndexBuffer.IsEmpty()||!Mat)return false;
                const auto Color=Mat->K2_GetVectorParameterValue(TEXT("Color"));
                if(FMath::Max3(Color.R,Color.G,Color.B)>1.61f)return false;
                Triangles+=Part->ProcIndexBuffer.Num()/3;
                for(const auto& Vertex:Part->ProcVertexBuffer)
                {
                    const FVector Q=Mesh->GetComponentTransform().TransformPosition(Vertex.Position);
                    if(Q.ContainsNaN()||Q.SizeSquared2D()<15200.*15200.||
                        (K!=NightglassMotion::Terraces&&Q.Z<2250.))return false;
                }
            }
        }
        if(!Moved||Sections>24||Triangles>13000)return false;
        Tour.Previous=P->Part[NightglassMotion::Hull];
    }
    // Stable report for comparing fresh and -ClassicHorizon runs.
    uint32 Fingerprint=2166136261u;
    auto Hash=[&](double D){Fingerprint=(Fingerprint^uint32(FMath::RoundToInt(D*10)))*16777619u;};
    for(const auto& R:FluxMap(World))
    {
        Hash(R.Kind);
        for(int32 K=0;K<3;++K){Hash(R.Center[K]);Hash(R.Half[K]);}
    }
    for(const auto& Site:FluxObjectiveSites(World)){Hash(Site.X);Hash(Site.Y);Hash(Site.Z);}
    UE_LOG(LogTemp,Display,TEXT("Panorama shot %s wave=%d seed=%d plan=%d climate=%d mask=%d layout=%08x rng=%d sections=%d triangles=%d"),
        V.Label,V.Wave,F.LayoutSeed,V.Plan,V.Climate,FluxLight::Mask(),Fingerprint,F.Dice.GetCurrentSeed(),Sections,Triangles);
    return true;
}
}
void FluxPanoramaTrial(AField& F,float Previous)
{
    static Nightglass::FSurvey Tour;
    if(Previous<=0||Tour.Pawn.Get()!=&F){Tour=Nightglass::FSurvey{};Tour.Pawn=&F;}
    if(Tour.Finished)return;
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"));
    const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Stop=[&](const TCHAR* Why)
    {
        Tour.Finished=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Panorama FAIL stage=%d district=%s reason=%s"),Tour.Index,*F.District,Why?Why:TEXT("external failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Panorama complete PASS classic=%d views=%d"),int32(Old),Tour.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||!F.GetController()||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(TEXT("requires disposable offscreen profile"));return;}
    if(F.Clock>40){Stop(TEXT("timeout"));return;}
    if(F.Clock<.17f||(Capture&&FScreenshotRequest::IsScreenshotRequested()))return;
    F.Ready=true;
    F.SavePending=false;
    if(Tour.Index>=int32(UE_ARRAY_COUNT(Nightglass::Shots))){Stop(nullptr);return;}
    const auto& View=Nightglass::Shots[Tour.Index];
    if(!Tour.Active)
    {
        if(!Nightglass::Setup(F,View)){Stop(TEXT("camera or layout setup"));return;}
        Tour.Active=true;Tour.At=F.Clock;return;
    }
    if(F.Clock-Tour.At<.88f)return;
    if(!Nightglass::Census(F,View,Tour,Old)){Stop(TEXT("pose, registration, camera or geometry"));return;}
    if(Capture)
    {
        const FString Stem=FString(Old?TEXT("Classic"):FParse::Param(FCommandLine::Get(),TEXT("ClearSky"))?TEXT("Clear"):TEXT("Nightglass"))+View.Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
    }
    ++Tour.Views;++Tour.Index;Tour.Active=false;
}
#endif
