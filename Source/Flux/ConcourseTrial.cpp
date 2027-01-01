#include "CisternCards.h"
#include "CausewayRules.h"
#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Galleria.h"
#include "PolarGallery.h"
#include "Wildcoast.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#include "Railhead.h"
#include "StormWarden.h"

namespace ConcourseCapture
{
using Galleria::EShell;
enum EView {Studio,Shop,Transom,Serial,Station,Counter,Outside,Axial};
struct FConcourseShot { const TCHAR* Name; int32 Card; EView View; int32 Kit; };
static constexpr FConcourseShot ConcourseFrames[]={
    {TEXT("Optics"),0,Studio,0},
    {TEXT("Clinic"),0,Studio,2},
    {TEXT("Grow"),0,Studio,3},
    {TEXT("Repair"),0,Shop,1},
    {TEXT("Window"),0,Transom,2},
    {TEXT("Storefront"),0,Serial,1},
    {TEXT("GardenHall"),84,Station,0},
    {TEXT("GardenStreet"),84,Outside,0},
    {TEXT("ScrapHall"),90,Counter,0},
    {TEXT("ScrapStreet"),88,Outside,0},
    {TEXT("Archive"),94,Station,0},
    {TEXT("ArchiveStreet"),94,Outside,0},
    {TEXT("Index"),100,Axial,0},
    {TEXT("LensHall"),102,Station,0},
    {TEXT("LensStreet"),102,Outside,0},
    {TEXT("Return"),0,Studio,0}
};
struct FConcourseStudy
{
    TWeakObjectPtr<AField> Player;
    TWeakObjectPtr<UProceduralMeshComponent> Last;
    FVector Camera=FVector::ZeroVector;
    int32 Index=0,Loaded=-1;
    float Since=0;
    bool Set=false,Done=false;
};
static bool Legacy()
{
    return Galleria::Classic()||FParse::Param(FCommandLine::Get(),TEXT("ClassicConcourse"));
}
static bool Stage(AField& F,FConcourseStudy& S,const FConcourseShot& Shot)
{
    if(S.Loaded!=Shot.Card)
    {
        F.P->Wave=PolarGallery::Sector(757,Shot.Card,Shot.Card==0);
        if(F.P->Wave<=0)return false;
        if(Shot.Card==0)PolarGallery::RestoreBeforeRegions(*F.P);
        else F.P->CacheWave=0;
        F.P->Equip(0);
        F.Sector();
        if(Shot.Card==0&&(F.P->CausewayWave!=F.P->Wave||F.P->WildcoastWave||Wildcoast::Find(F.GetWorld())))return false;
        if(S.Last.IsValid()&&S.Last->IsRegistered())return false;
        S.Loaded=Shot.Card;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.Spawn=999;F.Left=28;F.Anomaly=0;F.BossPending=false;F.HasBoss=false;
        for(auto& B:F.Bots){StormWarden::Silence(B);if(IsValid(B.Actor))B.Actor->Destroy();}
        F.Bots.Reset();
    }
    F.ToastTime=0;F.Menu=F.Chart=false;F.LineOps.Present=false;
    const auto* Sites=Galleria::Probe(F.GetWorld());
    if(!Sites||(Shot.Card==0?Causeway::Card:Breakshore::Card)(uint32(F.LayoutSeed),F.P->Wave)!=Shot.Card)return false;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    int32 Score=-1;
    FVector At=FVector::ZeroVector,Look=FVector::ZeroVector;
    auto Choose=[&](FVector Base,double Yaw,FVector Eye,FVector Target,int32 Weight)
    {
        if(Score>=Weight)return;
        const FRotator Rot(0,Yaw,0);
        const FVector P=Base+Rot.RotateVector(Eye),Q=Base+Rot.RotateVector(Target);
        if(!F.Nav.Walkable(P))return;
        const FCollisionQueryParams Query(NAME_None,false,&F);
        if(F.GetWorld()->LineTraceTestByChannel(P,Q,ECC_Visibility,Query))return;
        At=P;Look=Q;Score=Weight;
    };
    if(Shot.Card==0)
    {
        for(const auto& Site:*Sites)
        {
            const bool Workshop=Shot.View==Shop||Shot.View==Serial;
            if(Site.Shell!=(Workshop?EShell::Shop:EShell::Studio)||Shot.Kit!=int32(Site.Kit))continue;
            for(double Slide:{0.,90.,-90.,165.,-165.})
            {
                if(Shot.View==Studio)
                    Choose(Site.Base,Site.Yaw,{171,-170.+Slide,163},{583,-393,222},5);
                if(Shot.View==Shop)
                    Choose(Site.Base,Site.Yaw,{224.+Slide,-163,163},{475,-642,211},5);
                if(Shot.View==Transom)
                    Choose(Site.Base,Site.Yaw,{20.+Slide,-130.,163},{-73,508,246},5);
                if(Shot.View==Serial)
                    for(int Sign:{1,-1})for(double Range:{660.,509.,361.})
                        Choose(Site.Base,Site.Yaw,{Sign*(237.+Slide),Sign*(745.+Range),163},{Sign*452.,Sign*790.,218},int32(Range));
            }
        }
    }
    else
    {
        auto* Line=FluxRailhead(F.GetWorld());
        if(!Line||Line->Plan.Id!=Shot.Card-80||Line->Plan.Story.IsEmpty())return false;
        for(const auto& H:Line->Plan.Halls)
        {
            const bool Major=FVector::Dist2D(Line->Plan.Story[0].At,H.At)<2100.;
            const double W=Major?3710.:2690.,D=Major?1720.:719.,Bay=Major?2160.:1550.;
            if(Shot.View==Outside)
            {
                for(int A:{1,-1})for(int B:{1,-1})
                for(double Range:{1150.,850.,560.,367.})for(double Offset:{-465.,0.,-251.,-700.})
                {
                    const double X=(W+Bay+241.)*.5;
                    Choose(H.At,H.Yaw,{A*(X+Offset),B*(D+64.+Range),163.},{A*X,B*(D+100.),260.},int32(Range)+(Major?310:0));
                }
            }
            else if(Major)
            {
                for(int A:{1,-1})
                {
                    if(Shot.View==Counter)
                        Choose(H.At,H.Yaw,{110.*A,-280.*A,163},{540.*A,592.*A,178},4);
                    if(Shot.View==Axial)
                        Choose(H.At,H.Yaw,{-3120.*A,163.*A,163},{3100.*A,0,256},4);
                    if(Shot.View==Station)
                        Choose(H.At,H.Yaw,{(W-1130.)*A,145.*A,163},{(W-52.)*A,511.*A,247},4);
                }
            }
        }
    }
    if(Score<0)return false;
    S.Camera=At;
    F.SetActorLocation(At-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation((Look-At).Rotation());
    return true;
}

// The last shot is at the old Crossroads. Visit the identical seed as a
// regional 192-card profile, then locate it on the expanded deck.
static bool FreshCrossroads(AField& F)
{
    const int32 Wave=F.P->Wave,Layout=F.LayoutSeed;
    const FString Name=F.District;
    if(Name!=TEXT("Crossroads")||Causeway::Card(uint32(Layout),Wave)!=0)return false;
    PolarGallery::Restore192(*F.P);
    F.Sector();
    const auto* Current=Wildcoast::Find(F.GetWorld());
    if(F.P->Wave!=Wave||F.LayoutSeed!=Layout||F.District!=Name||F.P->WildcoastWave!=Wave||
       !Current||Current->SitesPlan.Id!=Wildcoast::Plan(0)||Current->SitesPlan.Kind()!=Wildcoast::Cinder||
       Current->SitesPlan.Built!=Wildcoast::Sites||F.BiomeLabel!=TEXT("Lava Fields"))return false;
    F.Nav.Update(FVector::ZeroVector);
    for(const auto& Well:Current->SitesPlan.Wells)
        if(!F.Nav.Walkable(Well)||!F.Nav.Connected(Well))return false;
    UE_LOG(LogTemp,Display,TEXT("Concourse same seed regional Crossroads wave=%d layout=%d wells=%d"),Wave,Layout,Wildcoast::Sites);
    F.P->CacheWave=0;F.P->Wave=PolarGallery::Sector(F.Seed,0);F.Sector();
    Current=Wildcoast::Find(F.GetWorld());
    return Current&&Current->SitesPlan.Id==Wildcoast::Plan(0)&&F.District==Name&&
           F.P->RainfrontWave==F.P->Wave&&Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave)==0;
}

static bool Verify(AField& F,FConcourseStudy& S,const FConcourseShot& V)
{
    if(!F.Eye||FVector::Dist(S.Camera,F.Eye->GetComponentLocation())>12.||!F.Bots.IsEmpty())return false;
    UWorld* W=F.GetWorld();
    int32 Sections=0,Hall=0,GallFaces=0,HallFaces=0,NewVertices=0;
    for(TActorIterator<AActor> It(W);It;++It)
    {
        if(!It->ActorHasTag(TEXT("FluxArena"))||It->IsActorBeingDestroyed())continue;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(*It);
        for(auto* C:Meshes)
        {
            const bool Rail=C->ComponentHasTag(TEXT("ConcourseHall"));
            if(!Rail&&!C->ComponentHasTag(TEXT("Galleria")))continue;
            if(Rail)++Hall;else ++Sections;
            if(!C->IsRegistered()||C->GetNumSections()!=1||!C->GetMaterial(0)||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
               !C->IsVisible()||C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation())return false;
            const auto* Part=C->GetProcMeshSection(0);
            if(!Part||Part->bEnableCollision||!Part->bSectionVisible||Part->ProcIndexBuffer.IsEmpty()||Part->ProcIndexBuffer.Num()%3)return false;
            (Rail?HallFaces:GallFaces)+=Part->ProcIndexBuffer.Num()/3;
            int32 Found=0;
            for(const auto& P:Part->ProcVertexBuffer)
            {
                if(P.Position.ContainsNaN()||P.UV0.ContainsNaN()||!P.Normal.IsNormalized()||
                   FMath::Abs(FVector::DotProduct(P.Normal,P.Tangent.TangentX))>.001)return false;
                if(P.Color.A==129)++Found;
            }
            if(Rail&&!Found)return false;
            NewVertices+=Found;
            S.Last=C;
        }
    }
    uint32 Finger=2166136261u;
    auto Mix=[&](double N){Finger=(Finger^uint32(FMath::RoundToInt(10*N)))*16777619u;};
    for(auto& R:FluxMap(W)){Mix(R.Kind);for(int J=0;J<3;++J){Mix(R.Center[J]);Mix(R.Half[J]);}}
    for(FVector P:FluxObjectiveSites(W)){Mix(P.X);Mix(P.Y);Mix(P.Z);}
    UE_LOG(LogTemp,Display,TEXT("Concourse view=%s card=%d layout=%08x rng=%d eye=%s gallery=%d/%d rail=%d/%d lamps=%d"),
        V.Name,V.Card,Finger,F.Dice.GetCurrentSeed(),*S.Camera.ToString(),Sections,GallFaces,Hall,HallFaces,NewVertices);
    return Hall==((!Legacy()&&V.Card>=80)?4:0)&&Sections<=84&&GallFaces<=100000&&HallFaces<=32000&&
        (Legacy()?NewVertices==0:NewVertices>0);
}
}

void FluxConcourseTrial(AField& F,float Previous)
{
    using namespace ConcourseCapture;
    static FConcourseStudy S;
    if(Previous<=0||S.Player.Get()!=&F){S=FConcourseStudy{};S.Player=&F;}
    if(S.Done)return;
    auto Stop=[&](const TCHAR* Why)
    {
        S.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Concourse FAIL frame=%d reason=%s"),S.Index,Why?Why:TEXT("previous failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Concourse complete PASS classic=%d frames=%d"),int32(Legacy()),S.Index);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(TEXT("disposable offscreen run required"));return;}
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(F.Clock>75.f){Stop(TEXT("timeout"));return;}
    if(F.Clock<.17f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    F.Ready=true;F.SavePending=false;
    if(S.Index>=int32(UE_ARRAY_COUNT(ConcourseFrames)))
    {
        Stop(FreshCrossroads(F)?nullptr:TEXT("current Crossroads and well routes"));
        return;
    }
    const auto& V=ConcourseFrames[S.Index];
    if(!S.Set)
    {
        if(!Stage(F,S,V)){Stop(TEXT("camera or sector"));return;}
        S.Since=F.Clock;S.Set=true;return;
    }
    if(F.Clock-S.Since<.73f)return;
    if(!Verify(F,S,V)){Stop(TEXT("mesh or lens"));return;}
    if(Shots)
    {
        const FString Stem=FString(Legacy()?TEXT("ClassicConcourse"):TEXT("Concourse"))+V.Name;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
    }
    ++S.Index;S.Set=false;
}
#endif
