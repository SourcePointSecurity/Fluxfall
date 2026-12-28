#include "NightglassPanorama.h"
#include "AtlasRidge.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace Nightglass
{
namespace SkyKit
{
static bool Ready(UProceduralMeshComponent& Mesh)
{
    const int32 Sections=Mesh.GetNumSections();
    if(!Sections||Sections>8)return false;
    for(int32 I=0;I<Sections;++I)
    {
        const auto* Faces=Mesh.GetProcMeshSection(I);
        auto* M=Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(I));
        if(!Faces||Faces->ProcIndexBuffer.IsEmpty()||!M)return false;
        const FLinearColor Dye=M->K2_GetVectorParameterValue(TEXT("Color"));
        // The shared loader sets signal sections to 4x. Keep the distant
        // windows quieter than enemy emitters while retaining their hue.
        if(FMath::Max3(Dye.R,Dye.G,Dye.B)>2.f)
            M->SetVectorParameterValue(TEXT("Color"),Dye*.395f);
    }
    return true;
}
}
void FPanorama::Build(AActor* Owner,int32 Zone,int32 Plan,int32 Weather,bool ShiftedEclipse)
{
    if(Climate!=INDEX_NONE||!IsValid(Owner)||!Owner->GetRootComponent()||Zone<0||Zone>=4)return;
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"));
    if(Classic)return;
    Range.Install(Owner,Zone,Plan,Weather,ShiftedEclipse);
    static const TCHAR* const Keys[]={TEXT("halcyon"),TEXT("bellows"),TEXT("cirrus"),TEXT("garland")};
    static const TCHAR* const Roles[]={TEXT("hull"),TEXT("drive"),TEXT("tender"),TEXT("range")};
    static_assert(UE_ARRAY_COUNT(Roles)==NightglassMotion::Count);
    FString Names[NightglassMotion::Count];
    for(int32 I=0;I<NightglassMotion::Count;++I)
    {
        Names[I]=FString::Printf(TEXT("night_%s_%s"),Keys[Zone],Roles[I]);
        if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Models")/(Names[I]+TEXT(".tri"))))
        {
            UE_LOG(LogTemp,Warning,TEXT("Panorama unavailable: missing %s"),*Names[I]);
            return;
        }
    }
    for(int32 I=0;I<NightglassMotion::Count;++I)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetReceivesDecals(false);
        C->SetVisibleInRayTracing(false);
        C->SetAffectDistanceFieldLighting(false);
        C->ComponentTags.Add(FName(TEXT("NightglassPanorama")));
        FluxLoadMesh(C,Names[I]);
        Part[I]=C;
        if(!SkyKit::Ready(*C))
        {
            UE_LOG(LogTemp,Warning,TEXT("Panorama unavailable: incomplete %s"),*Names[I]);
            for(auto& Handle:Part)
            {
                if(auto* P=Handle.Get())P->DestroyComponent();
                Handle.Reset();
            }
            return;
        }
    }
    if(auto* Terrace=Part[NightglassMotion::Terraces].Get())AtlasRidge::Shade(*Terrace,Zone,false);
    Climate=Zone;District=Plan;Mood=Weather;Skyline=ShiftedEclipse;
    Berth.Install(Owner,Zone,Plan,Weather,ShiftedEclipse);
    Advance(0.);
    for(auto& Handle:Part)Handle->RegisterComponent();
}
void FPanorama::Advance(double Time)
{
    Range.Advance(Time);
    #if !UE_BUILD_SHIPPING
    if(ReviewAt>=0.)Time=ReviewAt;
    #endif
    if(Climate==INDEX_NONE||Time-PosedAt<1./30.-1.e-6)return;
    Berth.Advance(Time);
    const auto Frame=SkylineCourse::Route(Climate,District,Mood,Skyline,Time,Berth.Present());
    for(int32 I=0;I<NightglassMotion::Terraces;++I)
    {
        if(auto* C=Part[I].Get())
        {
            const auto& P=Frame.Part[I];
            C->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(0.,P.Yaw,P.Roll));
        }
    }
    PosedAt=Time;
}
}
