#include "HorizonKit.h"
#include "CausewayRules.h"
#if !UE_BUILD_SHIPPING
#include "HorizonLayout.h"
#include "HorizonCounts.inl"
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

namespace HorizonKit::Gallery
{
struct FShot
{
    const TCHAR* Label;
    // A positive fixed wave replays an established 44-card scene except for
    // District=-1, which selects a fresh journey on the current generation.
    int Wave,District,Theme;
    double X,Y,Pitch,Yaw;
    bool Target;
};
static constexpr FShot Tour[]={
    // Current first card is Noon Chapel. It wears the Foundry palette.
    {TEXT("Arrival"),1,-1,1,0,0,0,0,true},
    {TEXT("Flight"),1,-1,1,0,0,6,0,false},
    {TEXT("Treads"),1,-1,1,0,0,-14,-7,false},
    {TEXT("Ice"),1,0,2,121,30,-6,41,false},
    {TEXT("Floe"),1,0,2,851,0,19,24,false},
    {TEXT("Transit"),47,22,0,0,0,3,0,true},
    {TEXT("Coupler"),47,22,0,127,30,3,45,false},
    {TEXT("Copper"),189,12,1,0,0,0,0,true},
    {TEXT("Bellows"),189,12,1,121,-15,-6,-46,false},
    {TEXT("Leaves"),139,21,3,0,0,1,0,true},
    {TEXT("Tickets"),139,21,3,137,-41,-3,-44,false},
    // The two fresh regional cards use Floodwater and Cloud Hills.
    {TEXT("Shields"),0,11,0,0,0,8,0,false},
    {TEXT("Rotor"),0,20,3,0,0,9,0,false},
    {TEXT("Offset"),0,36,-1,444,0,-7,34,false},
    {TEXT("Station"),0,84,3,991,0,14,-26,false},
    {TEXT("Archive"),0,94,0,636,0,10,0,false},
    {TEXT("Return"),1,-1,1,0,0,0,0,true}
};
struct FPlazaSurvey
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    int Index=0;
    uint32 Layout=0;
    float Since=0;
    bool Staged=false,Done=false;
};
static bool ComposeKit(AField& F,FPlazaSurvey& S,const FShot& V)
{
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    F.P->Wave=V.Wave?V.Wave:PolarGallery::Sector(F.Seed,V.District);
    if(F.P->Wave<=0)return false;
    if(V.Wave>0&&V.District>=0)PolarGallery::Restore44(*F.P);
    else F.P->CacheWave=0;
    F.P->BeaconWave=0;F.P->Equip(0);F.Sector();
    if(S.Prior.IsValid()&&S.Prior->IsRegistered())return false;
    if(F.LayoutSeed!=757+7919*F.P->Wave||F.Biome!=FluxRun::Biome(F.Seed,F.P->Wave))return false;
    const int Stamp=V.Wave>0&&V.District>=0?0:F.P->Wave;
    if(F.P->WildcoastWave!=Stamp||F.P->CausewayWave!=Stamp)return false;
    if(!V.Wave&&Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave)!=V.District)return false;
    if(V.District<0&&Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave)!=Causeway::First+3)return false;
    if(!V.Wave&&V.District==11&&F.BiomeLabel!=TEXT("Floodwater"))return false;
    if(!V.Wave&&V.District==20&&F.BiomeLabel!=TEXT("Cloud Hills"))return false;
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
    const FVector Position(V.X,V.Y,98.);
    F.SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(FRotator(V.Pitch,V.Yaw,0));
    if(V.Target)
    {
        F.AddBot(0);
        if(F.Bots.Num()!=1||!IsValid(F.Bots[0].Actor))return false;
        auto& B=F.Bots[0];
        B.Pos=B.Prev=FVector(1830,0,0);B.Phase=.82f;B.Turn=180;
        B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;
        F.Anim(B,0,0);
    }
    return F.Nav.Walkable(Position);
}
static bool VerifyKit(AField& F,FPlazaSurvey& S,const FShot& V)
{
    auto* W=F.GetWorld();
    if(!F.Eye||!F.Weapon||!F.Weapon->IsVisible()||
       FVector::Dist(F.Eye->GetComponentLocation(),FVector(V.X,V.Y,166.))>12.)return false;
    if(F.Bots.Num()!=int32(V.Target))return false;
    const int D=V.District<0?Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave):V.District;
    // Each overriding palette is an independent expectation in Tour.
    // The unmodified Tideglass Terminal card uses the campaign weather.
    const int Theme=V.Theme<0?F.Biome-1:V.Theme;
    if(Theme<0||Theme>=Climates)return false;
    int32 Count=0,Total=0,Corners=0,Light=0;
    for(TActorIterator<AActor> I(W);I;++I)
    {
        if(!I->ActorHasTag(TEXT("FluxArena"))||I->IsActorBeingDestroyed())continue;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(*I);
        for(auto* C:Meshes)if(C->ComponentHasTag(TEXT("HorizonKit")))
        {
            if(++Count>1||!C->IsRegistered()||C->GetNumSections()!=1||!C->IsVisible()||
               !C->GetMaterial(0)||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
               C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation())return false;
            const auto* P=C->GetProcMeshSection(0);
            if(!P||P->bEnableCollision||!P->bSectionVisible||P->ProcIndexBuffer.Num()%3)return false;
            Total=P->ProcIndexBuffer.Num()/3;
            Corners=P->ProcVertexBuffer.Num();
            if(!Corners||Corners>Total*3)return false;
            for(const auto& T:P->ProcVertexBuffer)
            {
                if(T.Position.ContainsNaN()||T.UV0.ContainsNaN()||!T.Normal.IsNormalized()||
                   FMath::Abs(FVector::DotProduct(T.Normal,T.Tangent.TangentX))>.001)return false;
                const auto& A=T.Position;
                if(A.X<=423||A.X>=2489||FMath::Abs(A.Y)<136.||A.Z< -1.||A.Z>1161.)return false;
                if(A.Z>=3.&&FMath::Abs(A.Y)<A.X*.24)return false;
                if(T.Color.A==114)++Light;
            }
            S.Prior=C;
        }
    }
    int Desired=0;
    for(int J=0;J<Units;++J)if(Present(EUnit(J),D))Desired+=Expected[Theme][J]*2;
    if(Classic()?Count!=0:Count!=1||Total!=Desired||!Light)
    {
        UE_LOG(LogTemp,Error,TEXT("Horizon %s plan=%d theme=%d kit=%d faces=%d/%d lit=%d"),
            V.Label,D,Theme,Count,Total,Desired,Light);
        return false;
    }
    uint32 Finger=2166136261u;
    auto Mix=[&](double N){Finger=(Finger^uint32(FMath::RoundToInt(10*N)))*16777619u;};
    for(auto& R:FluxMap(W))
    {
        Mix(R.Kind);
        for(int J=0;J<3;++J){Mix(R.Center[J]);Mix(R.Half[J]);}
    }
    for(FVector P:FluxObjectiveSites(W)){Mix(P.X);Mix(P.Y);Mix(P.Z);}
    const uint32 Roll=uint32(F.Dice.GetCurrentSeed());
    UE_LOG(LogTemp,Display,TEXT("Horizon view=%s room=%s wave=%d theme=%d layout=%08x rng=%08x sections=%d faces=%d vertices=%d light=%d"),
        V.Label,*F.District,F.P->Wave,Theme,Finger,Roll,Count,Total,Corners,Light);
    if(!S.Index){S.Layout=Finger;}
    if(S.Index==int(UE_ARRAY_COUNT(Tour))-1&&S.Layout!=Finger)return false;
    return true;
}
}

void FluxHorizonTrial(AField& F,float Previous)
{
    using namespace HorizonKit::Gallery;
    static FPlazaSurvey S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FPlazaSurvey{};S.Owner=&F;}
    if(S.Done)return;
    auto Finish=[&](const TCHAR* Why)
    {
        S.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Horizon FAIL frame=%d reason=%s"),S.Index,Why?Why:TEXT("trial"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Horizon complete PASS classic=%d views=%d"),int32(HorizonKit::Classic()),S.Index);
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
    if(S.Index>=int(UE_ARRAY_COUNT(Tour))){Finish(nullptr);return;}
    const auto& V=Tour[S.Index];
    if(!S.Staged)
    {
        if(!ComposeKit(F,S,V)){Finish(TEXT("deployment"));return;}
        F.Wait=.35f;S.Since=F.Clock;S.Staged=true;return;
    }
    if(F.Clock-S.Since<.74f)return;
    if(!VerifyKit(F,S,V)){Finish(TEXT("pose or sections"));return;}
    if(Shots)
    {
        const FString Name=FString(HorizonKit::Classic()?TEXT("ClassicHorizonKit"):TEXT("Horizon"))+V.Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    }
    ++S.Index;S.Staged=false;
}
#endif
