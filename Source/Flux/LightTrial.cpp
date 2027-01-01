#include "Field.h"
#include "PolarGallery.h"
#include "ProofLight.h"
#include "SilverLayer.h"
#include "Engine/Texture2D.h"
#include "Aperture.h"
#include "AdaptiveLens.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
int32 FluxRenderEstimate();
#include "HAL/IConsoleManager.h"
#include "FrameSamples.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace FluxLight
{
enum class EFrame { Snow, Relay, Nimbus, Core, Plant, Wall, Copper, Skyline, Night, Overlook };
struct FShot { EFrame View; int32 Wave; const TCHAR* Name; };
constexpr FShot Frames[]={
    {EFrame::Snow,1,TEXT("Snow")},
    {EFrame::Relay,1,TEXT("Relay")},
    {EFrame::Nimbus,8,TEXT("Nimbus")},
    {EFrame::Core,8,TEXT("Core")},
    {EFrame::Plant,71,TEXT("Plant")},
    {EFrame::Wall,71,TEXT("Wall")},
    {EFrame::Copper,9,TEXT("Copper")},
    {EFrame::Skyline,3,TEXT("Skyline")},
    {EFrame::Night,7,TEXT("Night")},
    {EFrame::Overlook,8,TEXT("Overlook")}
};
struct FTrialState
{
    TWeakObjectPtr<AField> Pawn;
    int32 I=0, N=0, Enemies=0;
    bool Done=false;
    FVector Eye{}, Aim{};
    double Last=0;
    TArray<double> Samples;
    FFluxFrameSamples Hardware;
};

static bool Census(AField& F,const FShot& Shot,const FVector& Plant)
{
    AActor* Yard=nullptr;
    for(TActorIterator<AActor> It(F.GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("FluxArena"))&&!It->IsActorBeingDestroyed())
        {
            if(Yard)return false;
            Yard=*It;
        }
    if(!Yard)return false;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(Yard);
    TInlineComponentArray<UProceduralMeshComponent*> Props(Yard);
    TInlineComponentArray<ULightComponent*> Lamps(Yard);
    TSet<UMaterialInterface*> Unique;
    int32 Instances=0,CastBatches=0,Solids=0,Surfaces=0,Cladding=0,Signals=0,Sections=0,Faces=0,LeafVertices=0,Points=0;
    int32 PlateCount=0,Lenses=0;
    for(auto* C:Batches)
    {
        auto* Mat=C->GetMaterial(0);
        if(!C->GetStaticMesh()||!Mat||!C->IsRegistered()||!Mat->GetBaseMaterial())return false;
        Unique.Add(Mat);
        const FString Name=Mat->GetBaseMaterial()->GetName();
        if(Name==TEXT("M_Refinery"))
        {
            FLinearColor Response,Sheet;
            if(!Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Foundry")),Response)||
               !Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Sheet")),Sheet)||
               Response.R<.08f||Response.R>.6f||Response.G<=.2f||Response.B>=1||Sheet.B<.4f)return false;
            ++PlateCount;
        }
        if(Name==TEXT("M_Louver"))++Lenses;
        Surfaces+=int32(Name==TEXT("M_ProofSurface")||Name==TEXT("M_Strato")||Name==TEXT("M_Rill")||Name==TEXT("M_Refinery"));
        Cladding+=int32(Name==TEXT("M_Cladding"));
        Signals+=int32(Name==TEXT("M_Signal")||Name==TEXT("M_Louver"));
        Instances+=C->GetInstanceCount();
        if(C->CastShadow)++CastBatches;
        if(C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)Solids+=C->GetInstanceCount();
    }
    int32 Keys=0;
    for(auto* L:Lamps)
    {
        if(L->IsA<UPointLightComponent>())++Points;
        if(auto* Sun=Cast<UDirectionalLightComponent>(L))
        {
            if(Sun->ForwardShadingPriority>3)return false;
            if(Sun->ForwardShadingPriority==3)++Keys;
        }
    }
    if(Keys!=1)return false;
    for(auto* Mesh:Props)
        for(int32 I=0;I<Mesh->GetNumSections();++I)
        {
            const auto* Part=Mesh->GetProcMeshSection(I);
            if(!Part||!Part->bSectionVisible||!Mesh->IsVisible())continue;
            ++Sections;
            Faces+=Part->ProcIndexBuffer.Num()/3;
            // Exclude ceiling and bed geometry. Count imported nursery vertices above the trunk.
            if(Shot.View==EFrame::Plant)
                for(const auto& V:Part->ProcVertexBuffer)
                {
                    const FVector Local=Mesh->GetComponentTransform().TransformPosition(V.Position)-Plant;
                    if(Local.SizeSquared2D()<235.*235.&&Local.Z>0.&&Local.Z<205.)++LeafVertices;
                }
        }
    const auto& Map=FluxMap(F.GetWorld());
    uint32 Fingerprint=2166136261u;
    auto Hash=[&](double Value){ Fingerprint=(Fingerprint^uint32(FMath::RoundToInt(Value*10.)))*16777619u; };
    for(const auto& R:Map)
    {
        Hash(R.Kind);
        for(int32 Axis=0;Axis<3;++Axis){ Hash(R.Center[Axis]); Hash(R.Half[Axis]); }
    }
    const auto Sites=FluxObjectiveSites(F.GetWorld());
    for(const auto& Site:Sites){ Hash(Site.X); Hash(Site.Y); Hash(Site.Z); }
    UE_LOG(LogTemp,Display,TEXT("FluxLight count mask=%d shot=%s wave=%d seed=%d biome=%d rectangles=%d sites=%d layout=%08x solids=%d instances=%d batches=%d shadowBatches=%d uniqueISM=%d original=%d sheet=%d signal=%d procSections=%d procFaces=%d lights=%d points=%d plantVertices=%d"),
        Mask(),Shot.Name,F.P->Wave,F.LayoutSeed,F.Biome,Map.Num(),Sites.Num(),Fingerprint,Solids,Instances,
        Batches.Num(),CastBatches,Unique.Num(),Cladding,Surfaces,Signals,Sections,Faces,Lamps.Num(),Points,LeafVertices);
    const bool Shading=(Mask()&Surface)?Surfaces>0&&Cladding==0:Surfaces==0&&Cladding>0;
    const bool Mill=(Mask()&Surface)&&FluxSilver::Mill();
    const bool Matched=Mill?(PlateCount>0&&Lenses>0):(!PlateCount&&!Lenses);
    UE_LOG(LogTemp,Display,TEXT("FluxLight detail shot=%s mill=%d plate=%d lens=%d"),Shot.Name,int(Mill),PlateCount,Lenses);
    return Shading&&Matched&&Signals>0&&Solids>0&&CastBatches>0&&Points>0&&!Sites.IsEmpty()&&
           (Shot.View!=EFrame::Plant||LeafVertices>=90);
}

static bool Setup(AField& F,FTrialState& Tour,const FShot& Shot)
{
    const EFrame V=Shot.View;
    const bool Warden=V==EFrame::Core||V==EFrame::Nimbus;
    // Wave eight now selects a Highline layout. Pin only the two old Floodgate views.
    F.P->Wave=Shot.Wave;
    F.P->CacheWave=F.P->DistrictWave=Warden?8:0;
    F.P->HighlineWave=F.P->DriftWave=0;
    if(!Warden)PolarGallery::Restore44(*F.P);
    F.P->BeaconWave=0;
    F.P->Equip(0);
    F.Sector();
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Spawn=999;F.Left=24;F.Anomaly=0;F.BossPending=false;F.ToastTime=0;
    for(auto& Bot:F.Bots){StormWarden::Silence(Bot);if(Bot.Actor)Bot.Actor->Destroy();}
    F.Bots.Reset();
    Tour.Enemies=0;
    Tour.Eye=FVector(0,0,166);
    Tour.Aim=FVector(1610,0,160);
    FVector Plant=FVector::ZeroVector;
    auto Unit=[&](int32 Type,FVector Place)
    {
        const int32 Index=F.Bots.Num();
        F.AddBot(Type);
        if(F.Bots.Num()!=Index+1)return false;
        auto& E=F.Bots.Last();
        E.Pos=E.Prev=Place;E.Attack=50;E.Stun=9;E.Variant=0;
        E.Turn=180;E.HP=E.Max=30000;
        if(!E.Actor||E.Type!=Type)return false;
        E.Actor->SetActorLocation(E.At(85));
        ++Tour.Enemies;
        return true;
    };
    FCollisionQueryParams Params(NAME_None,false,&F);
    auto Blocked=[&](FVector A,FVector B){return F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Params);};
    if(V==EFrame::Snow)
    {
        Tour.Aim=FVector(1060,0,115);
        if(F.Biome!=3||!Unit(0,{1050,0,0})||!Unit(1,{1080,221,0})||!Unit(2,{1260,-260,0}))return false;
    }
    else if(V==EFrame::Relay)
    {
        if(F.Biome!=3||!F.LineOps.Present)return false;
        const FVector At=F.LineOps.Site;
        Tour.Aim=At+FVector(0,0,32);
        bool Found=false;
        for(double D:{695.,520.,415.})
        {
            for(int32 I=0;I<16;++I)
            {
                const FVector P=At-FRotator(0,22.5*I,0).Vector()*D;
                const FVector Eye=P+FVector(0,0,166);
                if(!F.Nav.Walkable(P)||Blocked(Eye,Tour.Aim)||Blocked(Eye,At+FVector(0,0,8)))continue;
                Tour.Eye=Eye;Found=true;break;
            }
            if(Found)break;
        }
        if(!Found)return false;
    }
    else if(Warden)
    {
        if(F.District!=TEXT("Floodgate"))return false;
        const bool Flying=V==EFrame::Nimbus;
        if(!Unit(Flying?26:25,FVector(Flying?1550.:1100.,0,0)))return false;
        if(!Flying)F.Bots[0].Exposure=4.f;
        Tour.Aim=FVector(Flying?1550.:1100.,0,Flying?205.:111.);
    }
    else if(V==EFrame::Plant||V==EFrame::Wall||V==EFrame::Copper)
    {
        if(F.District!=(V==EFrame::Copper?TEXT("Furnace Mile"):TEXT("Sky Garden")))return false;
        const auto* Room=FluxMap(F.GetWorld()).FindByPredicate([](const FFluxMapRect& R){
            return R.Kind==2&&R.Half.X>1730.&&R.Half.Y>1730.;
        });
        if(!Room)return false;
        const FVector O=Room->Center;
        auto LowSill=[&](FVector D){return Blocked(O+D*1480.+FVector(0,0,83),O+D*1860.+FVector(0,0,83));};
        const bool X=LowSill(FVector::ForwardVector);
        if(X==LowSill(FVector::RightVector))return false;
        const FVector Along=X?FVector::RightVector:FVector::ForwardVector;
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Along);
        Plant=O+Along*638.+Right*790.+FVector(0,0,308);
        if(V==EFrame::Plant)
        {
            Tour.Eye=O-Along*133.+Right*126.+FVector(0,0,166);
            Tour.Aim=Plant-FVector(0,0,45);
            if(Blocked(Tour.Eye,Tour.Aim))return false;
        }
        else if(V==EFrame::Wall)
        {
            // Walkable ring outside the four beds, toward a real solid wall beside a door.
            Tour.Eye=O+Along*392.+Right*1310.+FVector(0,0,166);
            Tour.Aim=O+Along*1700.+Right*1180.+FVector(0,0,212);
            if(!Blocked(Tour.Eye,Tour.Aim+Along*115.)||Blocked(Tour.Eye,Tour.Aim-Along*180.))return false;
        }
        else
        {
            Tour.Eye=O-Along*1390.+FVector(0,0,166);
            Tour.Aim=O+Right*284.+FVector(0,0,218);
        }
        if(!Blocked(Tour.Eye,Tour.Eye+FVector(0,0,680))||!F.Nav.Walkable(Tour.Eye))return false;
    }
    else
    {
        Tour.Aim=FVector(1930,0,V==EFrame::Skyline?770.:487.);
    }
    if(!Census(F,Shot,Plant))return false;
    F.SetActorLocation(Tour.Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
    CastChecked<APlayerController>(F.Controller)->SetControlRotation((Tour.Aim-Tour.Eye).Rotation());
    Tour.Last=0;Tour.Samples.Reset();Tour.Hardware.Reset();
    return true;
}
}
#endif

void FluxLightingTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace FluxLight;
    static FTrialState Tour;
    if(Tour.Pawn.Get()!=&F||Previous<=0){Tour=FTrialState{}; Tour.Pawn=&F;}
    if(Tour.Done)return;
    auto Stop=[&](const TCHAR* Why)
    {
        Tour.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxLight complete FAIL mask=%d step=%d district=%s reason=%s"),Mask(),
                Tour.I,*F.District,Why?Why:TEXT("external trial failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxLight complete PASS mask=%d shots=%d"),Mask(),Tour.I);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||!F.Controller||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Stop(TEXT("requires disposable offscreen trial"));return;
    }
    const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Sample=!Capture&&FParse::Param(FCommandLine::Get(),TEXT("FluxLightProfile"));
    const bool Extended=Sample&&FParse::Param(FCommandLine::Get(),TEXT("FluxExtended"));
    const int32 Hold=Sample?(Extended?700:220):48;
    if(F.Clock>(Sample?145.f:38.f)){Stop(TEXT("timeout"));return;}
    if(F.Clock<.13f)return;
    if(Tour.I>=int32(UE_ARRAY_COUNT(Frames))){Stop(nullptr);return;}
    const auto& Shot=Frames[Tour.I];
    F.Ready=true;
    F.SavePending=false;
    if(!Tour.N)
    {
        if(!Setup(F,Tour,Shot)){Stop(TEXT("fixture, material, world or view setup"));return;}
        ++Tour.N;
        return;
    }
    if(Tour.N==36)
    {
        const FVector Direction=(Tour.Aim-Tour.Eye).GetSafeNormal();
        if(FVector::Dist(Tour.Eye,F.Eye->GetComponentLocation())>6.||(Direction|F.GetControlRotation().Vector())<.998||
           !F.Weapon||F.Weapon->GetNumSections()<1||!F.Weapon->IsVisible()||F.Bots.Num()!=Tour.Enemies||
           (Shot.View==EFrame::Relay&&!F.LineOps.Present))
        {
            Stop(TEXT("lost view, weapon, objective or opponents"));return;
        }
        FString Name=FString::Printf(TEXT("Light%d%s"),Mask(),Shot.Name);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxAperture")))
        {
            const auto& S=F.OutputCab.Applied;
            int32 A=0,D=0;
            FParse::Value(FCommandLine::Get(),TEXT("FluxEdges="),A);
            FParse::Value(FCommandLine::Get(),TEXT("FluxGrade="),D);
            auto* Policy=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
            auto* Fog=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
            auto* Close=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ContactShadows"));
            const int32 Edge=Policy?Policy->GetInt():-1;
            int32 Hz=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("FluxAutoScale="),Hz))
            {
                auto* Budget=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicRes.FrameTimeBudget"));
                auto* Bound=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicRes.MinScreenPercentage"));
                const int32 LiveScale=FluxRenderEstimate();
                int32 W=0,H=0;
                if(auto* Player=Cast<APlayerController>(F.GetController()))Player->GetViewportSize(W,H);
                const int Floor=FluxLens::Floor(W,H,S.Scale);
                if(!Budget||!Bound||W<=0||H<=0||Bound->GetInt()!=Floor||F.OutputCab.Viewport.Applied!=Floor||
                    S.Scale!=-Hz||!FluxLens::Automatic(S.Scale)||Edge!=4||
                    !FMath::IsNearlyEqual(Budget->GetFloat(),float(FluxLens::BudgetMicros(S.Scale,S.Cap))*.001f,.005f)||
                    LiveScale<Bound->GetInt()-1||LiveScale>100)
                {
                    UE_LOG(LogTemp,Error,TEXT("AutoScale FAIL requested=%d active=%d aa=%d scene=%d min=%d budget=%.3f"),
                        Hz,S.Scale,Edge,LiveScale,Bound?Bound->GetInt():-1,Budget?Budget->GetFloat():0.f);
                    Stop(TEXT("automatic scaling was not active"));return;
                }
                UE_LOG(LogTemp,Display,TEXT("AutoScale PASS target=%d scene=%d min=%d budget=%.3f viewport=%dx%d"),Hz,LiveScale,Bound->GetInt(),Budget->GetFloat(),W,H);
            }
            const int32 Volume=Fog?Fog->GetInt():-1;
            const int32 Contact=Close?Close->GetInt():-1;
            UE_LOG(LogTemp,Display,TEXT("Aperture trial %s grade=%d aa=%d fog=%d close=%d"),Shot.Name,D,Edge,Volume,Contact);
            if(S.Lighting!=D||S.Edges!=A||(A&&FluxAperture::Edges(A)!=Edge)||
              !FluxAperture::Verify(F.GetWorld(),D)||!F.FlashLight||!F.SpellLight||
              F.FlashLight->VolumetricScatteringIntensity!=0||F.SpellLight->VolumetricScatteringIntensity!=0||
              (D>=2&&Contact<=0)||(D==3&&Volume<=0))
            {
                Stop(TEXT("optical settings unavailable or inconsistent"));return;
            }
            Name=FString::Printf(TEXT("Aperture%d%d%s"),D,A,Shot.Name);
        }
        if(Capture)
        {
            if(FScreenshotRequest::IsScreenshotRequested()){Stop(TEXT("capture overlap"));return;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("FluxLight shot %s save=%d eye=%s aim=%s bots=%d"),
            *Name,int(Capture),*Tour.Eye.ToString(),*Tour.Aim.ToString(),F.Bots.Num());
    }
    if(Sample&&Tour.N>=59)
    {
        const double Now=FPlatformTime::Seconds();
        if(Tour.Last>0){Tour.Samples.Add((Now-Tour.Last)*1000.);Tour.Hardware.Add();}
        Tour.Last=Now;
    }
    if(++Tour.N<Hold)return;
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxAperture")))
    {
        // Exercise an actual reversible in-world change. The next scene must
        // independently pick up the saved draft without touching the INI.
        const int32 Value=F.OutputCab.Applied.Lighting;
        for(int32 M:{3,1,2,0,Value})
        {
            FluxAperture::Apply(F.GetWorld(),M);
            if(!FluxAperture::Verify(F.GetWorld(),M)){Stop(TEXT("light switch or restore"));return;}
        }
    }
    if(Capture&&FScreenshotRequest::IsScreenshotRequested())return;
    if(Sample)
    {
        auto& Times=Tour.Samples;
        Times.Sort();
        if(Times.Num()!=Hold-60){Stop(TEXT("incomplete timing window"));return;}
        UE_LOG(LogTemp,Display,TEXT("FluxLight wallMs mask=%d shot=%s samples=%d p50=%.3f p95=%.3f p99=%.3f"),
            Mask(),Shot.Name,Times.Num(),Times[Times.Num()/2-1],Times[Times.Num()*95/100-1],Times[(Times.Num()*99+99)/100-1]);
        Tour.Hardware.Report(TEXT("Light"),Mask(),Shot.Name);
    }
    ++Tour.I;Tour.N=0;
#endif
}
