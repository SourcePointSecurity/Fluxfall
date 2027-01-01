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

namespace Galleria
{
struct FCapture
{
    const TCHAR* Label;
    int32 District;
    EShell Kind;
    int32 Family;
    bool Interior;
};
static constexpr FCapture Shots[]={
    {TEXT("Exchange"),0,EShell::Studio,0,false},
    {TEXT("FieldClinic"),0,EShell::Studio,2,false},
    {TEXT("Stores"),0,EShell::Studio,3,false},
    {TEXT("Repair"),0,EShell::Shop,1,false},
    {TEXT("Clock"),0,EShell::Studio,0,true},
    {TEXT("Compressor"),0,EShell::Shop,1,true},
    {TEXT("Triage"),0,EShell::Studio,2,true},
    {TEXT("Sapling"),0,EShell::Studio,3,true},
    {TEXT("Terminal"),0,EShell::Terminal,-1,false},
    {TEXT("Atrium"),24,EShell::Atrium,-1,false},
    {TEXT("Drift"),36,EShell::Drift,-1,false},
    {TEXT("Line"),40,EShell::Line,-1,false},
    {TEXT("Tide"),44,EShell::Tide,-1,false},
    {TEXT("Drive"),56,EShell::Wind,-1,false},
    {TEXT("Hangar"),68,EShell::Hangar,-1,false}
};
struct FStudy
{
    TWeakObjectPtr<AField> Player;
    TWeakObjectPtr<UProceduralMeshComponent> Last;
    FVector Camera=FVector::ZeroVector;
    int32 I=0,Loaded=-1;
    float Since=0;
    bool Set=false,Done=false;
};
static bool Choose(AField& F,FStudy& Study,const FCapture& Shot)
{
    if(Study.Loaded!=Shot.District)
    {
        F.P->Wave=PolarGallery::Sector(757,Shot.District,Shot.District==0);
        if(F.P->Wave<=0)return false;
        // The studio, terminal and shop interiors belong to the saved
        // pre-regional Crossroads. Later districts remain fresh draws.
        if(Shot.District==0)PolarGallery::RestoreBeforeRegions(*F.P);
        else F.P->CacheWave=0;
        F.P->Equip(0);
        F.Sector();
        if(Shot.District==0&&(F.P->CausewayWave!=F.P->Wave||F.P->WildcoastWave||Wildcoast::Find(F.GetWorld())))return false;
        if(auto* Old=Study.Last.Get())if(Old->IsRegistered())return false;
        Study.Loaded=Shot.District;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.Spawn=999; F.Left=28; F.Anomaly=0; F.BossPending=false; F.HasBoss=false;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();
    }
    F.ToastTime=0;
    const auto* Sites=Probe(F.GetWorld());
    if(!Sites||(Shot.District==0?Causeway::Card:Breakshore::Card)(uint32(F.LayoutSeed),F.P->Wave)!=Shot.District)return false;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    int32 Score=-1;
    FVector At=FVector::ZeroVector,Look=FVector::ZeroVector;
    const bool Inside=Shot.Interior;
    for(const FSite& S:*Sites)
    {
        if(S.Shell!=Shot.Kind||(Shot.Family>=0&&Shot.Family!=int32(S.Kit)))continue;
        const bool Shop=S.Shell==EShell::Shop;
        const bool Side=Shop||S.Shell==EShell::Tide||S.Shell==EShell::Wind||S.Shell==EShell::Hangar;
        const bool Large=S.Shell==EShell::Atrium||S.Shell==EShell::Drift;
        const double Face=S.Shell==EShell::Studio?672.:Shop?744.:S.Shell==EShell::Terminal?1712.:
            S.Shell==EShell::Line?1709.:S.Shell==EShell::Wind?1752.:S.Shell==EShell::Tide?1780.:
            S.Shell==EShell::Hangar?1794.:1744.;
        const double Along=Inside?(Shop?-496.:-407.):S.Shell==EShell::Wind?2322.:S.Shell==EShell::Hangar?3082.:
            S.Shell==EShell::Tide?2336.:Large?650.:0.;
        for(int32 Sign:{-1,1})
        {
            const FRotator Basis(0,S.Yaw,0);
            auto Local=[&](double U,double V,double Z)
            {
                return S.Base+Basis.RotateVector((Side?FVector(V,U,Z):FVector(U,V,Z))*FVector(Sign,Sign,1.));
            };
            const FVector Target=Local(Face+(Inside?-82.:36.),Along,Inside?226.:S.Height*.46);
            for(double Range:{1120.,890.,710.,535.,413.,314.})
            for(double Slide:{0.,-208.,208.,-370.,370.})
            {
                if(Inside&&Range>535.)continue;
                const FVector P=Local(Face+(Inside?-Range:Range),Along+Slide,163.);
                if(P.Size2D()>14500.||!F.Nav.Walkable(P))continue;
                const FCollisionQueryParams Query(NAME_None,false,&F);
                if(F.GetWorld()->LineTraceTestByChannel(P,Target,ECC_Visibility,Query))continue;
                const int32 Weight=int32(Range*.3-FMath::Abs(FMath::Abs(Slide)-(Inside?130.:215.))*.19);
                if(Weight>Score){At=P;Look=Target;Score=Weight;}
            }
        }
    }
    if(Score<0)return false;
    Study.Camera=At;
    F.SetActorLocation(At-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation((Look-At).Rotation());
    return true;
}
static bool Check(AField& F,FStudy& Study,const FCapture& View)
{
    if(!F.Eye||FVector::Dist(Study.Camera,F.Eye->GetComponentLocation())>12.||!F.Bots.IsEmpty())return false;
    auto* W=F.GetWorld();
    const auto* Sites=Probe(W);
    if(!Sites||Sites->IsEmpty())return false;
    int32 Components=0,Triangles=0,Trams=0;
    int32 Roles[4]={};
    for(const auto& S:*Sites){++Roles[int32(S.Kit)];if(S.Shell==EShell::Tram)++Trams;}
    for(TActorIterator<AActor> It(W);It;++It)
    {
        if(!It->ActorHasTag(TEXT("FluxArena"))||It->IsActorBeingDestroyed())continue;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(*It);
        for(auto* C:Meshes)
        {
            if(!C->ComponentHasTag(TEXT("Galleria")))continue;
            ++Components;
            if(!C->IsRegistered()||C->GetNumSections()!=1||!C->GetMaterial(0)||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
                !C->IsVisible()||C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation())return false;
            const auto* Part=C->GetProcMeshSection(0);
            if(!Part||Part->bEnableCollision||!Part->bSectionVisible||Part->ProcIndexBuffer.IsEmpty()||Part->ProcIndexBuffer.Num()%3)return false;
            Triangles+=Part->ProcIndexBuffer.Num()/3;
            int32 Light=0;
            for(const auto& V:Part->ProcVertexBuffer)
            {
                if(V.Position.ContainsNaN()||V.UV0.ContainsNaN()||!V.Normal.IsNormalized()||
                   FMath::Abs(FVector::DotProduct(V.Normal,V.Tangent.TangentX))>.001)return false;
                if(V.Color.A>=112)++Light;
            }
            if(!Light)return false;
            Study.Last=C;
        }
    }
    uint32 Finger=2166136261u;
    auto Mix=[&](double V){Finger=(Finger^uint32(FMath::RoundToInt(10*V)))*16777619u;};
    for(auto& R:FluxMap(W)){Mix(R.Kind);for(int32 J=0;J<3;++J){Mix(R.Center[J]);Mix(R.Half[J]);}}
    for(FVector V:FluxObjectiveSites(W)){Mix(V.X);Mix(V.Y);Mix(V.Z);}
    UE_LOG(LogTemp,Display,TEXT("Galleria shot=%s plan=%d wave=%d layout=%08x rng=%d camera=%s roles=%d,%d,%d,%d sections=%d triangles=%d"),
        View.Label,View.District,F.P->Wave,Finger,F.Dice.GetCurrentSeed(),*Study.Camera.ToString(),Roles[0],Roles[1],Roles[2],Roles[3],Components,Triangles);
    return Classic()?Components==0:(Components==Sites->Num()*2-Trams&&Components<=84&&Triangles<=100000);
}
}
void FluxGalleriaTrial(AField& F,float Previous)
{
    static Galleria::FStudy Study;
    if(Previous<=0||Study.Player.Get()!=&F){Study=Galleria::FStudy{};Study.Player=&F;}
    if(Study.Done)return;
    auto Stop=[&](const TCHAR* Why)
    {
        Study.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Galleria FAIL view=%d reason=%s"),Study.I,Why?Why:TEXT("previous failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Galleria complete PASS classic=%d views=%d"),int32(Galleria::Classic()),Study.I);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(TEXT("disposable offscreen run required"));return;}
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(F.Clock>66.f){Stop(TEXT("timeout"));return;}
    if(F.Clock<.17f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    F.Ready=true;F.SavePending=false;
    if(Study.I>=int32(UE_ARRAY_COUNT(Galleria::Shots))){Stop(nullptr);return;}
    const auto& V=Galleria::Shots[Study.I];
    if(!Study.Set)
    {
        if(!Galleria::Choose(F,Study,V)){Stop(TEXT("setup"));return;}
        Study.Since=F.Clock;Study.Set=true;return;
    }
    if(F.Clock-Study.Since<.73f)return;
    if(!Galleria::Check(F,Study,V)){Stop(TEXT("validation"));return;}
    if(Shots)
    {
        const FString Stem=FString(Galleria::Classic()?TEXT("ClassicGalleria"):TEXT("Galleria"))+V.Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
    }
    ++Study.I;Study.Set=false;
}
#endif
