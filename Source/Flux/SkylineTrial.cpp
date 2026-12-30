#include "SkylineStage.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Arena.h"
#include "NightglassPanorama.h"
#include "SkylineFleet.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace SkylineStage
{
namespace Survey
{
struct FCamera
{
    const TCHAR* Title;
    int32 Wave,Climate,Plan;
    double Eye,Y,Pitch,Yaw,Seconds;
    bool Still=false;
};
// Negative plan goes through the current fresh draw, with no clamped roster.
// Climate records the campaign roll. Noon Chapel uses its own Foundry sky.
// Others are the pinned Nightglass historical comparison poses.
static constexpr FCamera Frame[]={
    {TEXT("Expedition"),1,2,-1,166,0,0,0,.5},
    {TEXT("Tidewing"),47,0,22,166,0,7,6,2.},
    {TEXT("Rookery"),189,1,12,166,0,7,-6,3.},
    {TEXT("Lifeline"),1,2,0,166,0,7,6,4.},
    {TEXT("Bellgarden"),139,3,21,166,0,7,6,2.},
    {TEXT("TidewingPort"),112,0,42,260,140,12,-18,7.},
    {TEXT("RookeryPort"),49,1,31,260,140,12,18,10.},
    {TEXT("LifelinePort"),14,2,25,260,-140,12,-18,4.},
    {TEXT("BellgardenPort"),152,3,35,260,-140,12,-18,14.},
    {TEXT("Still"),1,2,-1,166,0,0,0,12.,true},
    {TEXT("Campaign"),1,2,-1,166,0,0,0,.5}
};
struct FTour
{
    TWeakObjectPtr<AField> Host;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    int32 Next=0;
    float At=0.f;
    bool Ready=false,Done=false;
};
static bool Stage(AField& F,const FCamera& V,int32 Index)
{
    const bool Fresh=V.Plan<0;
    const int32 Seed=757+7919*V.Wave;
    const int32 Plan=Fresh?Causeway::Card(uint32(Seed),V.Wave):V.Plan;
    const int32 Sky=Fresh?1:V.Climate;
    auto Problem=[&](const TCHAR* Reason)
    {
        const auto* Actual=Nightglass::Probe(F.GetWorld());
        UE_LOG(LogTemp,Error,TEXT("Skyline %s setup failed %s wave=%d layout=%d biome=%d plan=%d/%d climate=%d/%d causeway=%d wildcoast=%d"),
            V.Title,Reason,V.Wave,F.LayoutSeed,F.Biome,Actual?Actual->District:-1,Plan,
            Actual?Actual->Climate:-1,Sky,F.P->CausewayWave,F.P->WildcoastWave);
        return false;
    };
    // Require the exact opening card as well as the live deck's result.
    if(Fresh&&Plan!=Causeway::First+3)return Problem(TEXT("Noon Chapel opening card"));
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return Problem(TEXT("controller"));
    F.P->JourneyId=Index==0?1:0;
    F.P->Wave=V.Wave;
    if(V.Plan<0)F.P->CacheWave=0;
    else PolarGallery::Restore44(*F.P);
    F.P->BeaconWave=0;
    F.P->Equip(0);
    // An unsigned Expedition pauses the world at the contract board.
    if(Index==0&&!Driftbound::Book(*F.P,Driftbound::Temper,F.P->Equipped))return Problem(TEXT("contract booking"));
    F.Sector();
    if(Index==0&&(!Driftbound::Signed(*F.P)||F.Trek.Pending))return Problem(TEXT("contract activation"));
    if(F.LayoutSeed!=Seed||F.Biome!=1+V.Climate)return Problem(TEXT("fixed layout seed or campaign biome"));
    if(F.P->CausewayWave!=(Fresh?V.Wave:0)||F.P->WildcoastWave!=(Fresh?V.Wave:0))
        return Problem(TEXT("district version stamps"));
    F.Tune[6]=V.Still?0.f:1.f;
    F.Spawn=999;F.Left=26;F.Anomaly=0;F.ToastTime=0;
    F.Menu=F.Chart=F.HasBoss=F.BossPending=F.LineOps.Present=false;
    for(auto& B:F.Bots)
    {
        StormWarden::Silence(B);
        if(IsValid(B.Actor))B.Actor->Destroy();
    }
    F.Bots.Reset();F.Squad.Reset();
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=V.Plan<0;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.SetActorLocation(FVector(0,V.Y,V.Eye-68.),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(FRotator(V.Pitch,V.Yaw,0));
    if(V.Plan<0)
    {
        F.AddBot(0);
        if(F.Bots.Num()!=1||!IsValid(F.Bots[0].Actor))return Problem(TEXT("comparison opponent"));
        auto& B=F.Bots[0];
        B.Pos=B.Prev=FVector(1830,0,0);B.Phase=.82f;B.Turn=180;
        B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;
        F.Anim(B,0,0);
    }
    auto* View=const_cast<Nightglass::FPanorama*>(Nightglass::Probe(F.GetWorld()));
    if(!View||View->Climate!=Sky||View->District!=Plan)return Problem(TEXT("panorama card or sky"));
    if(!F.Nav.Walkable(F.GetActorLocation()))return Problem(TEXT("camera walkability"));
    View->ReviewAt=V.Seconds;
    return true;
}
static bool Inspect(AField& F,const FCamera& V,FTour& Tour)
{
    const auto* P=Nightglass::Probe(F.GetWorld());
    auto Problem=[&](const TCHAR* Reason){
        UE_LOG(LogTemp,Error,TEXT("Skyline %s failed %s, paused=%d, enemies=%d, pose=%.3f"),
            V.Title,Reason,int32(F.Trek.Pending),F.Bots.Num(),P?double(P->PosedAt):-1.);
        return false;
    };
    if(!P||!F.Eye||!F.Weapon||!F.Weapon->IsVisible()||F.Bots.Num()!=int32(V.Plan<0))return Problem(TEXT("active weapon and actor count"));
    if(FVector::Dist(F.Eye->GetComponentLocation(),{0,V.Y,V.Eye})>8.||P->PosedAt!=V.Seconds)return Problem(TEXT("eye point and clock"));
    if(const auto* Old=Tour.Prior.Get())if(Old->IsRegistered())return Problem(TEXT("previous sector released"));
    const auto& Fleet=P->Berth;
    if(Fleet.Present()==Classic())return Problem(TEXT("fleet visibility"));
    auto* Layer=P->Part[0].Get();
    if(!Layer||!Layer->IsRegistered())return Problem(TEXT("panorama layer"));
    auto* Owner=Layer->GetOwner();
    if(!Owner||!Owner->ActorHasTag(TEXT("FluxArena")))return Problem(TEXT("arena ownership"));
    TInlineComponentArray<UProceduralMeshComponent*> Components(Owner);
    int32 Tagged=0,Triangles=0;
    for(auto* C:Components)if(C->ComponentHasTag(TEXT("ParallaxFleet")))++Tagged;
    if(Tagged!=(Classic()?0:int32(SkylineCourse::Count)))return Problem(TEXT("visible part count"));
    const double Time=V.Still?0.:V.Seconds;
    const auto Pose=SkylineCourse::Pose(P->Climate,P->District,P->Mood,P->Skyline,Time);
    for(int32 I=0;I<SkylineCourse::Count;++I)
    {
        auto* C=Fleet.Pieces[I].Get();
        if(Classic()){if(C)return Problem(TEXT("classic render"));continue;}
        if(!C||!C->IsRegistered()||!C->IsVisible()||C->IsCollisionEnabled()||C->GetGenerateOverlapEvents()||
           C->GetOwner()!=Owner||C->GetAttachParent()!=Owner->GetRootComponent()||
           C->GetNumSections()!=1||!C->GetMaterial(0)||FMath::Abs(Fleet.Clock-Time)>.001)return Problem(TEXT("mesh configuration"));
        const auto& J=Pose.Joint[I];
        const FTransform Expected(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.P.X,J.P.Y,J.P.Z),FVector(SkylineCourse::Scale));
        if(!C->GetRelativeTransform().Equals(Expected,.001))return Problem(TEXT("joint pose"));
        const auto* Section=C->GetProcMeshSection(0);
        const int32 N=SkylineFleet::List[P->Climate][I].Triangles;
        if(!Section||Section->bEnableCollision||Section->ProcIndexBuffer.Num()!=N*3)return Problem(TEXT("triangle count"));
        Triangles+=N;
        for(const auto& Vertex:Section->ProcVertexBuffer)
        {
            const auto Point=C->GetComponentTransform().TransformPosition(Vertex.Position);
            if(Point.ContainsNaN()||Point.Z<2250.||Point.SizeSquared2D()<15200.*15200.)return Problem(TEXT("skyline clearance"));
        }
    }
    if(Triangles>6800)return Problem(TEXT("triangle budget"));
    Tour.Prior=Classic()?Layer:Fleet.Pieces[0].Get();
    uint32 Digest=2166136261u;
    const auto Add=[&](double N){Digest=(Digest^uint32(FMath::RoundToInt(N*10)))*16777619u;};
    for(const auto& R:FluxMap(F.GetWorld()))
    {
        Add(R.Kind);
        for(int32 K=0;K<3;++K){Add(R.Center[K]);Add(R.Half[K]);}
    }
    for(const auto& Site:FluxObjectiveSites(F.GetWorld())){Add(Site.X);Add(Site.Y);Add(Site.Z);}
    UE_LOG(LogTemp,Display,TEXT("Skyline view=%s wave=%d climate=%d plan=%d seed=%d map=%08x rng=%d pieces=%d tris=%d time=%.2f"),
        V.Title,V.Wave,V.Climate,P->District,F.LayoutSeed,Digest,F.Dice.GetCurrentSeed(),Tagged,Triangles,Fleet.Clock);
    return true;
}
}
}
void FluxSkylineTrial(AField& F,float Previous)
{
    namespace Review=SkylineStage::Survey;
    static Review::FTour T;
    if(Previous<=0||T.Host.Get()!=&F){T=Review::FTour{};T.Host=&F;}
    if(T.Done)return;
    auto Stop=[&](const TCHAR* Why)
    {
        T.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Skyline FAIL shot=%d reason=%s"),T.Next,Why?Why:TEXT("external check"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Skyline complete PASS classic=%d views=%d"),int32(SkylineStage::Classic()),T.Next);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(TEXT("requires disposable offscreen run"));return;}
    if(F.Clock>45.f){Stop(TEXT("timeout"));return;}
    F.Ready=true;F.SavePending=false;
    if(F.Clock<.18f||FScreenshotRequest::IsScreenshotRequested())return;
    if(T.Next>=int32(UE_ARRAY_COUNT(Review::Frame))){Stop(nullptr);return;}
    const auto& Shot=Review::Frame[T.Next];
    if(!T.Ready)
    {
        if(!Review::Stage(F,Shot,T.Next)){Stop(TEXT("setup, camera or plan"));return;}
        T.Ready=true;T.At=F.Clock;return;
    }
    if(F.Clock-T.At<.94f)return;
    if(!Review::Inspect(F,Shot,T)){Stop(TEXT("motion, release or fit"));return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
    {
        const FString Stem=FString(SkylineStage::Classic()?TEXT("ClassicSkyline"):TEXT("Skyline"))+Shot.Title;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
    }
    ++T.Next;T.Ready=false;
}
#endif
