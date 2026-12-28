#include "ThunderRun.h"
#include "Field.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Thunder
{
namespace Bands
{
static const FName Marker(TEXT("FluxStormfront"));
static UProceduralMeshComponent* Find(FHostile& B)
{
    if(!IsValid(B.Actor))return nullptr;
    TInlineComponentArray<UProceduralMeshComponent*> Parts(B.Actor);
    for(auto* Part:Parts)if(IsValid(Part)&&Part->ComponentHasTag(Marker))return Part;
    return nullptr;
}

// Build once at lock. Both layers follow the live nav surface, subdivided
// at 42 cm to track changes in grade. Never spend from the tracer pool.
struct FLayer
{
    TArray<FVector> Vertices;
    TArray<int32> Indices;
    bool Strip(const FFluxNav& Nav,FVector A,FVector B,double Width,bool Ink)
    {
        const int First=Vertices.Num();
        if(!FFront::Ribbon(Nav,A,B,Width,Ink,[&](FVector P){Vertices.Add(P);}))return false;
        for(int I=First;I+3<Vertices.Num();I+=2)
            Indices.Append({I,I+1,I+2,I+2,I+1,I+3});
        return true;
    }
};
}
bool Project(AField& F,FHostile& B,const FFront& Site)
{
    const int Color=B.Pursuit.Kind==Furnaceback?0:1;
    if(!IsValid(B.Actor)||!F.Paints.IsValidIndex(7)||!F.Paints[7]||!F.Paints[Color])return false;
    auto* M=Bands::Find(B);
    if(!M)
    {
        M=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
        M->ComponentTags.Add(Bands::Marker);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(false);
        M->SetReceivesDecals(false);
        M->SetAbsolute(true,true,true);
        M->SetWorldTransform(FTransform::Identity);
        M->SetComponentTickEnabled(false);
        M->RegisterComponent();
    }
    if(!M->IsRegistered())return false;
    Bands::FLayer Border,Edge,Echo;
    bool Fit=true;
    Site.Sketch(B.Pursuit.Kind,[&](FVector A,FVector C,double W)
    {
        Fit=Fit&&Border.Strip(F.Nav,A,C,W,true)&&Edge.Strip(F.Nav,A,C,W,false);
    });
    if(Site.Echo)
    {
        Site.Sketch(B.Pursuit.Kind,[&](FVector A,FVector C,double W)
        {
            Fit=Fit&&Border.Strip(F.Nav,A,C,W,true)&&Echo.Strip(F.Nav,A,C,W,false);
        },true);
        Fit=Fit&&!Echo.Indices.IsEmpty()&&F.Paints[1-Color];
    }
    if(!Fit||Edge.Indices.IsEmpty()){M->SetVisibility(false);return false;}
    M->CreateMeshSection(0,Border.Vertices,Border.Indices,{}, {}, {}, {},false);
    M->CreateMeshSection(1,Edge.Vertices,Edge.Indices,{}, {}, {}, {},false);
    M->SetMaterial(0,F.Paints[7].Get());
    M->SetMaterial(1,F.Paints[Color].Get());
    if(Site.Echo)
    {
        M->CreateMeshSection(2,Echo.Vertices,Echo.Indices,{}, {}, {}, {},false);
        M->SetMaterial(2,F.Paints[1-Color].Get());
    }
    else if(M->GetNumSections()>2)M->ClearMeshSection(2);
    M->SetVisibility(true);
    return true;
}
void Extinguish(FHostile& B)
{
    if(auto* M=Bands::Find(B))M->SetVisibility(false);
}
}
