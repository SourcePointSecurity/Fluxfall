#include "Field.h"
#include "SilverLayer.h"
#if !UE_BUILD_SHIPPING
#include "Strato.h"
#include "PolarGallery.h"
#include "InputKeyEventArgs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Identical contract, signed once with A, across the first biome permutation.
// Look down while strafing, without detaching the camera or overriding character physics.
void FluxStrataTrial(AField& F,float Previous)
{
    struct FState
    {
        TWeakObjectPtr<AField> Field;
        TWeakObjectPtr<UFluxSave> Pilot;
        int Seen=0,Checks=0,Views=0,Rooms=0;
        bool Over=false;
    };
    static FState S;
    if(Previous<=0||S.Field.Get()!=&F){S=FState{};S.Field=&F;S.Pilot=F.P.Get();}
    if(S.Over)return;
    const bool Classic=Strato::Classic(),Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const float T=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto Stop=[&](bool Success)
    {
        S.Over=true;
        if(Success&&!F.TrialFail)
        {
            UE_LOG(LogTemp,Display,TEXT("Strata complete PASS rooms=%d checks=%d views=%d climates=%d classic=%d"),
                S.Rooms,S.Checks,S.Views,S.Seen,int32(Classic));
        }else{
            UE_LOG(LogTemp,Error,TEXT("Strata complete FAIL rooms=%d checks=%d views=%d climates=%d t=%.3f"),
                S.Rooms,S.Checks,S.Views,S.Seen,T);
            F.TrialFail=true;
        }
        FPlatformMisc::RequestExit(false);
    };
    if(!F.P||!F.Test||!F.TrialMode||F.Story||F.Proof.Active||F.Practice||F.TrialFail||T>15.f||
       !PC||S.Pilot.Get()!=F.P.Get()||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){ Stop(false);return; }
    auto& P=*F.P;
    auto Check=[&](bool OK,const TCHAR* Name)
    {
        ++S.Checks;
        if(!OK)
        {
            UE_LOG(LogTemp,Error,TEXT("Strata FAIL %s sector=%d t=%.3f at=%s biome=%d"),
                Name,P.Wave,T,*F.GetActorLocation().ToCompactString(),F.Biome);
            F.TrialFail=true;
        }
    };
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto Axis=[&](FKey Key,float V)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            Key,V,T-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Snap=[&](const TCHAR* Label)
    {
        if(!Capture)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("last frame saved"));
        const FString File=FString::Printf(TEXT("Strata%s%d%s.png"),Classic?TEXT("Old"):TEXT(""),F.Biome-1,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        ++S.Views;
    };
    if(At(.08f))
    {
        P.JourneyId=1;P.Wave=1;P.CampaignSeed=F.Seed=757;
        P.TrekHall=P.TrekLane=P.TrekPaid=0;
        P.Owned={0,1};P.Equipped=0;P.Spec=0;P.Hero=0;
        PolarGallery::Restore44(P);
        F.Ready=true;F.Sector();
    }
    F.Spawn=120;
    if(At(.39f))Check(F.Trek.Choosing(F),TEXT("contract"));
    if(At(.61f)||At(.72f))
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_FaceButton_Bottom,At(.61f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(At(.94f))Check((!F.Trek.Pending&&P.TrekLane&&F.Trek.Room==P.Wave&&!F.Menu&&F.Ready),TEXT("A signed the route"));
    for(int I=0;I<4;++I)
    {
        const float Start=1.08f+I*2.85f;
        const float Local=T-Start;
        if(Local<0||Local>=2.85f)continue;
        auto Now=[&](float Phase){return At(Start+Phase);};
        if(Now(0))
        {
            P.Wave=I+1;PolarGallery::Restore44(P);
            F.Sector();F.Spawn=120;F.ToastTime=0;
            F.Anomaly=0;F.GetCharacterMovement()->GravityScale=1.f;
        }
        if(Now(.32f))
        {
            const int Zone=F.Biome-1;
            if(Zone<0||Zone>=4){Stop(false);return;}
            // The same pre-regional profile must drive the shader and
            // classic passes, including the wave reloaded after signing.
            Check(P.CacheWave==P.Wave&&P.RelayfallWave==P.Wave&&P.UndertowWave==0&&
                  P.CausewayWave==0&&P.WildcoastWave==0&&F.LayoutSeed==757+7919*P.Wave,
                  TEXT("historical sector version and layout seed"));
            Check(!(S.Seen&(1<<Zone)),TEXT("fresh climate"));
            S.Seen|=1<<Zone;
            int Batches=0,Floors=0,Old=0,Solids=0,Count=0;
            TSet<UMaterialInterface*> Surfaces;
            UTexture2D* SharedRoof=nullptr;
            for(TActorIterator<AActor> It(F.GetWorld());It;++It)
            {
                if(!It->ActorHasTag(TEXT("FluxArena"))||It->IsActorBeingDestroyed())continue;
                TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
                for(auto* C:Parts)
                {
                    ++Batches;
                    Count+=C->GetInstanceCount();
                    if(C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)Solids+=C->GetInstanceCount();
                    auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
                    if(!M||!M->GetBaseMaterial())continue;
                    const FString Name=M->GetBaseMaterial()->GetName();
                    if(Name==(FluxSilver::Mill()?TEXT("M_Refinery"):TEXT("M_ProofSurface")))++Old;
                    if(Name!=(FluxSilver::Enabled()?TEXT("M_Rill"):TEXT("M_Strato")))continue;
                    if(FluxSilver::Enabled()){
                        UTexture* Lots=nullptr;
                        float Covered=0.f;
                        Check(M->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Covered")),Covered)&&Covered==1.f&&
                              M->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Parcels")),Lots),TEXT("live overhang map"));
                        auto* Mask=Cast<UTexture2D>(Lots);
                        Check(Mask&&Mask->HasAnyFlags(RF_Transient)&&Mask->GetSizeX()==11&&Mask->GetSizeY()==22&&
                              Mask->GetPixelFormat()==PF_FloatRGBA&&Mask->Filter==TF_Nearest&&!Mask->SRGB&&
                              Mask->NeverStream&&(!SharedRoof||SharedRoof==Mask),TEXT("shared shelter lookup"));
                        SharedRoof=Mask;
                        FLinearColor Exposure;
                        Check(M->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Exposure")),Exposure)&&
                             Exposure.R==Zone&&Exposure.G>=.1f&&Exposure.G<=.8f&&Exposure.B>=0&&Exposure.B<=1&&
                             (Zone==3||Exposure.B==0),TEXT("exposure and rain isolation"));
                    }
                    ++Floors;
                    Surfaces.Add(M);
                    UTexture* Tex=nullptr;
                    FLinearColor Grade;
                    Check(M->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Surface")),Tex)&&
                        Tex&&Tex->GetPathName()==Strato::Path(Zone),TEXT("texture climate"));
                    auto* Sheet=Cast<UTexture2D>(Tex);
                    Check(Sheet&&Sheet->GetSizeX()==2048&&Sheet->GetSizeY()==2048&&!Sheet->SRGB&&
                        Sheet->CompressionSettings==TC_BC7,TEXT("linear 2K"));
                    Check(M->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Finish")),Grade)&&
                        Grade.Equals(Strato::Finish(Zone),.0001f),TEXT("patina"));
                }
            }
            Check(Old>0&&Solids>0&&(!F.Trek.Pending&&P.TrekLane&&F.Trek.Room==P.Wave&&!F.Menu&&F.Ready),TEXT("active deck and sheet metal"));
            Check(Classic?Floors==0:Floors>0&&Surfaces.Num()<=4,TEXT("bounded dynamic materials"));
            UE_LOG(LogTemp,Display,TEXT("Strata census zone=%d batches=%d instances=%d solid=%d floors=%d sheet=%d unique=%d"),
                Zone,Batches,Count,Solids,Floors,Old,Surfaces.Num());
        }
        if(Now(.54f))Snap(TEXT("Entry"));
        if(Now(.71f))PC->SetControlRotation(FRotator(-48,0,0));
        if(Now(1.06f))Snap(TEXT("Relief"));
        Axis(EKeys::Gamepad_LeftX,Local>1.28f&&Local<1.80f?.59f:0.f);
        Axis(EKeys::Gamepad_LeftY,Local>1.28f&&Local<2.42f?.96f:0.f);
        if(Now(1.94f))
        {
            const auto Where=F.GetActorLocation();
            Check(Where.X>90&&Where.Y>20&&F.GetCharacterMovement()->IsMovingOnGround(),TEXT("grounded strafe"));
            Snap(TEXT("Motion"));
            ++S.Rooms;
        }
    }
    if(At(12.68f))Stop(S.Rooms==4&&S.Seen==15&&S.Views==(Capture?12:0));
}
#endif
