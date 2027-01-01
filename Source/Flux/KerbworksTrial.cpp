#include "Kerbworks.h"
#include "CausewayRules.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Kerbworks::Gallery
{

struct FView
{
    const TCHAR* Label;
    int Wave,Card;
    EPad Pad;
    double X,Y,AimX,AimY,AimZ;
};
static constexpr FView Stops[]={
    {TEXT("Return"),1,-1,EPad::Brake,-153,-386,21,-52,68},
    {TEXT("Awning"),47,22,EPad::Tram,-216,142,34,555,96},
    {TEXT("Foundry"),189,12,EPad::Through,-759,-184,-258,-513,157},
    {TEXT("Gloaming"),139,21,EPad::Through,-185,-151,24,-516,165},
    {TEXT("Bank"),0,137,EPad::Step,-188,18,8,260,81}
};
struct FKerbSurvey
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    FVector Camera=FVector::ZeroVector;
    int Index=0;
    float Since=0;
    bool Staged=false,Done=false;
};
static bool Compose(AField& F,FKerbSurvey& S,const FView& V)
{
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    F.P->Wave=V.Wave?V.Wave:PolarGallery::Sector(F.Seed,V.Card);
    if(F.P->Wave<=0)return false;
    if(V.Wave>0&&V.Card>=0)PolarGallery::Restore44(*F.P);
    else F.P->CacheWave=0;
    F.P->BeaconWave=0;F.P->Equip(0);F.Sector();
    if(S.Prior.IsValid()&&S.Prior->IsRegistered())return false;
    if(F.LayoutSeed!=757+7919*F.P->Wave)return false;
    if(!V.Wave&&Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave)!=V.Card)return false;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Spawn=999;F.Left=20;F.Anomaly=0;F.HasBoss=false;F.BossPending=false;
    F.Menu=F.Chart=false;F.ToastTime=0;F.LineOps.Present=false;
    for(auto& B:F.Bots)
    {
        StormWarden::Silence(B);
        if(IsValid(B.Actor))B.Actor->Destroy();
    }
    F.Bots.Reset();F.Squad.Reset();

    const auto* Pads=Probe(F.GetWorld());
    if(!Pads)return false;
    for(const FSite& Pad:*Pads)if(Pad.Selected&&Pad.Pad==V.Pad)
    {
        if(V.Pad==EPad::Brake&&(Pad.X> -649.||Pad.Y>0.))continue;
        const FVector Position=Pad.World(FVector(V.X,V.Y,98.));
        if(!F.Nav.Walkable(Position))continue;
        S.Camera=Position+FVector(0,0,68);
        const FVector To=Pad.World(FVector(V.AimX,V.AimY,V.AimZ))-S.Camera;
        F.SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(To.Rotation());
        return true;
    }
    return false;
}

static bool Verify(AField& F,FKerbSurvey& S,const FView& V)
{
    auto* W=F.GetWorld();
    if(!F.Eye||!F.Weapon||!F.Weapon->IsVisible()||!F.Bots.IsEmpty()||
        FVector::Dist(F.Eye->GetComponentLocation(),S.Camera)>12.)return false;
    const auto* Pads=Probe(W);
    if(!Pads||Pads->IsEmpty())return false;
    int Expected[Cells]={};
    int Selected=0,Goal=0,Clusters=0;
    for(const auto& Pad:*Pads)if(Pad.Selected)
    {
        if(!Pad.Clear())return false;
        Expected[Pad.Cell()]+=Pad.Cost();
        Goal+=Pad.Cost();++Selected;
    }
    for(int N:Expected)if(N)++Clusters;
    if(Selected<2||Goal>TriangleLimit||!Clusters)return false;
    int32 Count=0,Total=0,Corners=0;
    for(TActorIterator<AActor> I(W);I;++I)
    {
        if(!I->ActorHasTag(TEXT("FluxArena"))||I->IsActorBeingDestroyed())continue;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(*I);
        for(auto* C:Meshes)if(C->ComponentHasTag(TEXT("Kerbworks")))
        {
            if(++Count>Cells||!C->IsRegistered()||C->GetNumSections()!=1||!C->IsVisible()||
               !C->GetMaterial(0)||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
               C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation())return false;
            const auto* P=C->GetProcMeshSection(0);
            if(!P||P->bEnableCollision||!P->bSectionVisible||P->ProcIndexBuffer.Num()%3)return false;

            const int Faces=P->ProcIndexBuffer.Num()/3;
            const int Points=P->ProcVertexBuffer.Num();
            if(!Points||Points>Faces*3)return false;
            Total+=Faces;Corners+=Points;
            for(int32 J=0;J<P->ProcIndexBuffer.Num();++J)if(P->ProcIndexBuffer[J]>=uint32(Points))return false;
            for(const auto& T:P->ProcVertexBuffer)
            {
                if(T.Position.ContainsNaN()||T.UV0.ContainsNaN()||!T.Normal.IsNormalized()||
                   FMath::Abs(FVector::DotProduct(T.Normal,T.Tangent.TangentX))>.001||
                   (T.Color.A!=14&&T.Color.A!=24))return false;
            }
            S.Prior=C;
        }
    }
    if(Classic()?Count!=0:Count!=Clusters||Total!=Goal)return false;
    uint32 Finger=2166136261u;
    auto Mix=[&](double N){Finger=(Finger^uint32(FMath::RoundToInt(10*N)))*16777619u;};
    for(auto& R:FluxMap(W))
    {
        Mix(R.Kind);
        for(int J=0;J<3;++J){Mix(R.Center[J]);Mix(R.Half[J]);}
    }
    for(FVector P:FluxObjectiveSites(W)){Mix(P.X);Mix(P.Y);Mix(P.Z);}
    const uint32 Roll=uint32(F.Dice.GetCurrentSeed());

    UE_LOG(LogTemp,Display,TEXT("FieldKit view=%s room=%s wave=%d layout=%08x rng=%08x sites=%d of %d sections=%d faces=%d vertices=%d"),
        V.Label,*F.District,F.P->Wave,Finger,Roll,Selected,Pads->Num(),Count,Total,Corners);
    return true;
}
}

void FluxFieldKitTrial(AField& F,float Previous)
{
    using namespace Kerbworks::Gallery;
    static FKerbSurvey S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FKerbSurvey{};S.Owner=&F;}
    if(S.Done)return;
    auto Finish=[&](const TCHAR* Why)
    {
        S.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FieldKit FAIL frame=%d reason=%s"),S.Index,Why?Why:TEXT("trial"));
        }
        else UE_LOG(LogTemp,Display,TEXT("FieldKit complete PASS classic=%d views=%d"),int32(Kerbworks::Classic()),S.Index);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Proof.Active||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Finish(TEXT("disposable 757 offscreen run required"));return;}
    if(F.Clock>76.f){Finish(TEXT("timeout"));return;}
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(F.Clock<.21f)return;
    F.Ready=true;F.SavePending=false;
    // Keep the staged subject still while the offscreen viewport settles.
    F.Wait=.35f;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Index>=int(UE_ARRAY_COUNT(Stops))){Finish(nullptr);return;}
    const auto& V=Stops[S.Index];
    if(!S.Staged)
    {
        if(!Compose(F,S,V)){Finish(TEXT("deployment"));return;}
        F.Wait=.35f;S.Since=F.Clock;S.Staged=true;return;
    }
    if(F.Clock-S.Since<.74f)return;
    if(!Verify(F,S,V)){Finish(TEXT("pose or sections"));return;}
    if(Shots)
    {
        const FString Name=FString(Kerbworks::Classic()?TEXT("ClassicFieldKit"):TEXT("FieldKit"))+V.Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    }
    ++S.Index;S.Staged=false;
}
#endif
