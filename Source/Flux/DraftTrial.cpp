#include "Draft.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Fathom.h"
#include "SilverLayer.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "InputKeyEventArgs.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxDraftTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Host;
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Material;
        TWeakObjectPtr<UPointLightComponent> Lamp;
        int Views=0,Checks=0,Fixtures=0,Stages=0;
        bool Finished=false;
        FVector Center=FVector::ZeroVector;
        float High=0,Pause=0,Base=0;
    };
    static FRun S;
    if(Previous<=0||S.Host.Get()!=&F){S=FRun{};S.Host=&F;}
    if(S.Finished)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Flags=FCommandLine::Get();
    const bool Old=FParse::Param(Flags,TEXT("ClassicBrazier"))||!FluxSilver::Enabled();
    float T=F.Clock;
    auto Stop=[&](const TCHAR* Why=nullptr){
        S.Finished=true;
        if(Why||F.TrialFail){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Draft FAIL %s clock=%.2f stage=%d checks=%d ignition=%d"),Why?Why:TEXT("trial guard"),T,S.Stages,S.Checks,S.Fixtures);
        }
        else UE_LOG(LogTemp,Display,TEXT("Draft PASS classic=%d weather=%d stages=%d views=%d fixtures=%d checks=%d saves=0"),
            int(Old),FluxAir::Mode(),S.Stages,S.Views,S.Fixtures,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
    auto Shot=[&](const TCHAR* Name){
        ++S.Views;
        if(FParse::Param(Flags,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                (FString(TEXT("Draft"))+Name+TEXT(".png")),false,false);
    };
    if(!F.Test||!F.TrialMode||!PC||!F.P||F.P->SaveRevision()||F.SaveFail||F.Story||F.TrialFail||F.Practice||
       F.Dead||F.P->GetOuter()!=GetTransientPackage()||T>10||!FParse::Param(Flags,TEXT("NoGamepad"))||
       !FParse::Param(Flags,TEXT("RenderOffscreen"))||!FParse::Param(Flags,TEXT("FluxDraft")))return Stop(TEXT("requires transient trial"));
    if(T<.2f)return;
    F.Ready=true;
    auto Place=[&](FVector Offset,double Lift){
        FVector Eye=S.Center+Offset;
        auto Aim=(S.Center+FVector(0,0,Lift)-Eye).Rotation();
        F.SetActorLocation(Eye-FVector(0,0,68.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Aim);
    };
    auto Build=[&](int Wave)->bool{
        auto Prior=S.Mesh;
        ++S.Stages;
        F.P->Wave=Wave;F.P->CampaignSeed=F.Seed=757;
        PolarGallery::Restore44(*F.P);F.P->Equip(0);
        F.Tune[6]=1.f;F.OutputCab.Applied.Flash=100;
        F.Sector();
        F.Spawn=999;F.Left=28;F.ToastTime=0;F.Anomaly=0;
        F.Menu=F.Chart=F.HasBoss=F.BossPending=F.LineOps.Present=false;
        for(auto& B:F.Bots)
        {
            if(B.Pursuit.Kind)Thunder::Release(B);
            if(B.Beacon)TitanBeam::End(B);
            StormWarden::Silence(B);
            if(IsValid(B.Actor))B.Actor->Destroy();
        }
        F.Bots.Reset();F.Squad.Reset();
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
        if(Prior.IsValid())return false;
        S.Lamp.Reset();S.Material.Reset();S.Mesh.Reset();
        int Count=0,Groups=0,Painted=0;
        const bool Glazed=!Old&&!FParse::Param(Flags,TEXT("ClassicCastings"));
        double Minimum=DBL_MAX;
        for(TActorIterator<AActor> It(F.GetWorld());It;++It)
        {
            if(!It->ActorHasTag(TEXT("FluxArena"))||It->IsActorBeingDestroyed())continue;
            TInlineComponentArray<UPointLightComponent*> Lights(*It);
            TInlineComponentArray<UProceduralMeshComponent*> Clouds(*It);
            for(auto* Light:Lights)if(Light&&Light->ComponentHasTag(TEXT("Brazier")))
            {
                if(!Light->IsRegistered()||Light->CastShadows||(!Old&&Light->SourceRadius<=0))return false;
                const auto P=Light->GetComponentLocation()-FVector(0,0,61);
                const auto D=FVector::Dist(P,FVector(1449.,-665.,210.));
                if(D<Minimum){Minimum=D;S.Lamp=Light;S.Center=P;}
                ++Count;
            }
            for(auto* Part:Clouds)if(Part&&Part->ComponentHasTag(TEXT("Annealed")))
            {
                const auto* Castings=Part->GetProcMeshSection(0);
                auto* M=Part->GetMaterial(0);
                if(!Glazed||!M||!M->GetBaseMaterial()||M->GetBaseMaterial()->GetName()!=TEXT("M_Anneal")||
                   Part->GetNumSections()!=1||!Part->CastShadow||!Castings||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
                int Hot=0,Cool=0;
                for(auto& V:Castings->ProcVertexBuffer)
                {
                    if(V.UV0.ContainsNaN()||V.UV1.ContainsNaN()||V.UV2.ContainsNaN()||V.Tangent.TangentX.ContainsNaN())return false;
                    if(V.UV2.Y==0.)
                    {
                        if(V.Color.A)++Hot;else ++Cool;
                    }
                }
                if(Hot<36*Count||Cool<36*Count)return false;
                ++Painted;
            }
            for(auto* Part:Clouds)if(Part&&Part->ComponentHasTag(TEXT("Draft")))
            {
                if(Old||Part->GetNumSections()!=1||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
                   Part->CastShadow||!Part->IsRegistered())return false;
                const auto* Shape=Part->GetProcMeshSection(0);
                auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
                if(!M||!M->GetBaseMaterial()||M->GetBaseMaterial()->GetName()!=TEXT("M_Draft")||!Shape||
                   Shape->ProcVertexBuffer.Num()<Count*24||Shape->ProcIndexBuffer.Num()*2!=Shape->ProcVertexBuffer.Num()*3||
                   M->K2_GetScalarParameterValue(TEXT("Detail"))!=(FluxAir::Mode()==2?1.f:0.f))return false;
                for(auto& V:Shape->ProcVertexBuffer)
                {
                    if(V.Position.ContainsNaN()||V.Normal.ContainsNaN()||V.UV0.ContainsNaN()||V.UV1.ContainsNaN())return false;
                    ++S.Checks;
                }
                S.Mesh=Part;S.Material=M;
                ++Groups;
            }
        }
        S.Fixtures+=Count;
        if(!S.Lamp.IsValid()||Groups!=int(!Old)||Painted!=int(Glazed)||Count<2||Count>6)return false;
        S.Base=F.HP;
        return true;
    };
    if(At(.2f)){
        if(!Build(1))return Stop(TEXT("first assembly"));
        Place({-365.,-108.,-44.},29.);
    }
    if(!S.Lamp.IsValid()||(!Old&&(!S.Material.IsValid()||!S.Mesh.IsValid()))||F.HP!=S.Base)return Stop(TEXT("lost component or damage"));
    auto Read=[&](){return Old?FLinearColor::Black:S.Material->K2_GetVectorParameterValue(TEXT("ClockWind"));};
    auto Force=[&](){
        const auto V=Old?FLinearColor::Black:S.Material->K2_GetVectorParameterValue(TEXT("Disturbance"));
        return float(FMath::Abs(V.R)+FMath::Abs(V.G));
    };
    ++S.Checks;
    if(At(.81f)){Shot(TEXT("01Ember"));S.Pause=Read().R;}
    if(At(1.31f)){
        if(!Old&&(Read().R<=S.Pause||Read().G<.2f))return Stop(TEXT("combustion time or breeze"));
        Shot(TEXT("02Flame"));
    }
    if(At(1.53f))FluxWorldImpact(F.GetWorld(),S.Center+FVector(0,-93.,11.),FVector::RightVector,2.f);
    if(At(1.64f)){
        S.High=Force();
        if(!Old&&S.High<3.f)return Stop(TEXT("no local reaction"));
        Shot(TEXT("03Blast"));
    }
    if(At(1.94f))Place({-628.,158.,-44.},37.);
    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
       EKeys::Gamepad_LeftTriggerAxis,T>=2.05f&&T<2.77f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    if(At(2.62f)){
        if(F.Aim<.8f||(!Old&&Force()>=.24f*S.High))return Stop(TEXT("aim or recovery"));
        Shot(TEXT("04Sight"));
    }
    if(At(2.96f)){
        F.Tune[6]=0.f;F.OutputCab.Applied.Flash=0;
        Place({-183.,-116.,86.},39.);
    }
    if(At(3.49f)){S.Pause=Read().R;Shot(TEXT("05Quiet"));}
    if(At(3.63f))FluxWorldImpact(F.GetWorld(),S.Center+FVector(64.,0,11.),FVector::RightVector,2.f);
    if(At(3.99f)){
        if(!Old&&(Read().R!=S.Pause||Read().B!=0||Force()>.001f||S.Lamp->Intensity!=17400.f))return Stop(TEXT("quiet motion or dimming"));
        Shot(TEXT("06Still"));
    }
    if(At(4.28f)){
        if(!Build(9))return Stop(TEXT("foundry assembly"));
        Place({-156.,-185.,-44.},45.);
    }
    if(At(4.98f))Shot(TEXT("07Kiln"));
    if(At(5.35f))Place({-1449.,665.,-44.},69.);
    if(At(6.14f))Shot(TEXT("08Court"));
    if(At(6.48f)){
        if(!Build(7))return Stop(TEXT("dusk assembly"));
        Place({109.,284.,-19.},21.);
    }
    if(At(7.23f))Shot(TEXT("09Dusk"));
    if(At(7.49f)){
        if(S.Views!=9||S.Stages!=3||F.P->SaveRevision()||F.SaveFail)return Stop(TEXT("checkpoint"));
        Stop();
    }
}
#endif
