#include "HighAir.h"
#include "SkyDrift.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"

namespace Skyvault
{
namespace DriftArt
{
static FVector V(SkyDrift::FPoint P){return FVector(P.X,P.Y,P.Z);}
static FColor Pigment(int R,int I,int Shade)
{
    // Color is linear in M_Galleria and A controls the backlight.
    static const FColor Ink[4][4]={
        {{244,69,11,68},{248,183,36,111},{249,117,9,89},{97,22,3,12}},
        {{24,124,164,27},{128,242,232,101},{58,176,209,39},{60,145,166,25}},
        {{103,190,21,9},{185,217,61,17},{219,146,17,13},{103,164,16,9}},
        {{193,195,242,17},{117,171,204,35},{34,74,138,43},{72,52,140,15}}};
    return Ink[R][(I%3==2&&Shade<2)?1-Shade:Shade];
}
}
void FHighAir::Pose(int Theme,double Time,bool Assemble)
{
    auto* Mesh=Body.Get();
    if(!Mesh)return;
    TArray<int32> Indices;
    TArray<FColor> Tints;
    TArray<FVector2D> Coords;
    Vertices.Reset();Normals.Reset();
    constexpr int32 Limit=SkyDrift::Count*32*3;
    if(Assemble)
    {
        Indices.Reserve(Limit);Tints.Reserve(Limit);Coords.Reserve(Limit);
        Vertices.Reserve(Limit);Normals.Reserve(Limit);
    }
    for(int I=0;I<SkyDrift::Count;++I)
    {
        auto Frame=SkyDrift::Motion(Theme,I,Time);
        SkyDrift::Facets(Theme,Frame,[&](auto A,auto B,auto C,int Shade)
        {
            const FVector U=DriftArt::V(A),V=DriftArt::V(B),W=DriftArt::V(C);
            const FVector N=FVector::CrossProduct(V-U,W-U).GetSafeNormal(1.e-12);
            for(const FVector& Point:{U,W,V})
            {
                Vertices.Add(Point);
                Normals.Add(N);
                if(Assemble)
                {
                    Indices.Add(Indices.Num());
                    Tints.Add(DriftArt::Pigment(Theme,I,Shade));
                }
            }
            if(Assemble)
            {
                Coords.Add(FVector2D(.1,.1));Coords.Add(FVector2D(.1,.8));Coords.Add(FVector2D(.8,.1));
            }
        });
    }
    if(Assemble)
    {
        Faces=Indices.Num()/3;
        Mesh->CreateMeshSection(0,Vertices,Indices,Normals,Coords,Tints,{},false);
    }
    else Mesh->UpdateMeshSection(0,Vertices,Normals,{},{},{});
    PaintedAt=Time;
}
void FHighAir::Mount(AActor* Host,int Theme,FVector Origin,double Heading,FLinearColor Key)
{
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Paint||!Host)return;
    auto* Mesh=NewObject<UProceduralMeshComponent>(Host);
    Mesh->SetupAttachment(Host->GetRootComponent());
    Mesh->SetRelativeLocationAndRotation(Origin,FRotator(0,Heading,0));
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);Mesh->SetReceivesDecals(false);
    Mesh->SetCullDistance(8350.f);Mesh->SetMaterial(0,Paint);
    Mesh->RegisterComponent();Body=Mesh;
    Pose(Theme,0.,true);
    for(int I=0;I<3;++I)
    {
        auto* Light=NewObject<UPointLightComponent>(Host);
        Light->SetupAttachment(Host->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation(Origin+FVector(0,0,525));
        Light->SetCastShadows(false);
        Light->SetLightColor(Key);
        Light->SetAttenuationRadius(I?373.f:513.f);
        Light->SetIntensity(0.f);
        Light->RegisterComponent();
        Glow[I]=Light;
    }
}
void FHighAir::Sample(int Theme,FVector Eye,FVector Origin,double Angle,double Time)
{
    auto* Mesh=Body.Get();
    if(!Mesh)return;
    const double Range=FVector::Dist(Eye,Origin+FVector(0,0,428));
    const int Visible=Range<(Level==2?3740.:3240.)?2:Range<(Level?8250.:7540.)?1:0;
    if(Visible==Level&&Time<Next&&Time>=PaintedAt)return;
    if(!Visible&&Level==0&&!Mesh->IsVisible())return;
    Level=Visible;
    const bool Enabled=Level!=0;
    if(Mesh->IsVisible()!=Enabled)Mesh->SetVisibility(Enabled);
    const double Blend=FMath::Clamp((7500.-Range)/2450.,0.,1.);
    const auto Rotor=FRotator(0,Angle,0);
    for(int I=0;I<3;++I)if(auto* Light=Glow[I].Get())
    {
        if(Blend>0.)Light->SetRelativeLocation(Origin+FVector(0,0,470)+Rotor.RotateVector(DriftArt::V(SkyDrift::Beacon(Theme,I))));
        Light->SetIntensity(float(Blend*(I?4000.:7200.)));
    }
    if(Enabled)Pose(Theme,Time,false);
    Next=Time+(Level==2?1./36.:1./14.);
}
bool FHighAir::Valid(int Theme) const
{
    const int Expected[]={20,32,12,24};
    if(!Body.IsValid()||!Body->IsRegistered()||Body->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
       Body->GetNumSections()!=1||Faces!=Expected[Theme]*SkyDrift::Count||Vertices.Num()!=3*Faces||
       Normals.Num()!=Vertices.Num())return false;
    for(const auto& Light:Glow)if(!Light.IsValid()||!Light->IsRegistered()||Light->CastShadows)return false;
    return true;
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFloatShapes,"Flux.Skyvault.Kites",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFloatShapes::RunTest(const FString& Parameters)
{
    int32 Tested=0;
    for(int Theme=0;Theme<4;++Theme)for(int I=0;I<SkyDrift::Count;++I)for(int J=0;J<49;++J)
    {
        auto F=SkyDrift::Motion(Theme,I,J*.29);
        bool Good=true;
        SkyDrift::Facets(Theme,F,[&](auto A,auto B,auto C,int Shade)
        {
            const FVector U=Skyvault::DriftArt::V(A),V=Skyvault::DriftArt::V(B),W=Skyvault::DriftArt::V(C);
            Good&=FVector::CrossProduct(V-U,W-U).SizeSquared()>1.e-11&&
                U.Z>80.&&U.Z<1120.&&U.SizeSquared2D()<495.*495.&&Shade>=0&&Shade<4;
            ++Tested;
        });
        if(!Good)return TestTrue(TEXT("Bounded and nondegenerate"),false);
    }
    return TestEqual(TEXT("Four themes keep constant topology"),Tested,49*SkyDrift::Count*(20+32+12+24));
}
#endif
