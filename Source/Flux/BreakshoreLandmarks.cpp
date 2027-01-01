#include "BreakshoreLandmarks.h"
#include "BreakshoreLandmarkArt.h"
#include "FluxShapeData.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#if !UE_BUILD_SHIPPING
#include "UObject/UObjectIterator.h"
#endif

namespace BreakshoreLandmarks
{
namespace Masonry
{
static constexpr const TCHAR* Labels[]={TEXT("BreakshoreNorthLandmark"),TEXT("BreakshoreCardinals")};
static TArray<FFace> Model[Sources];
#if !UE_BUILD_SHIPPING
static double LastBuildMs=0.;
#endif
// Load only the models used on this visit. The compact normalized originals
// hold no scene or material references and can be shared between worlds.
static bool Prepare(int Key)
{
    if(Key<0||Key>=Sources)return false;
    auto& Faces=Model[Key];
    if(!Faces.IsEmpty())return true;
    const auto& Spec=Library[Key];
    const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(FString(ANSI_TO_TCHAR(Spec.Key))+TEXT(".tri"));
    FString Data;
    if(!FFileHelper::LoadFileToString(Data,*Path)||Data.Len()>246000)return false;
    Faces.Reserve(Spec.Faces);
    FBoxFit Fit;
    const bool Read=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),
        [&](FColor Color,const FVector* V){
            if(Faces.Num()>=Spec.Faces)return false;
            const auto Site=[&](int J){
                const FPoint P{V[J].X,V[J].Y,V[J].Z};
                Fit.Include(P);return P;
            };
            Faces.Add(FFace{Site(0),Site(1),Site(2),{Color.R,Color.G,Color.B,0}});
            return true;
        });
    if(!Read||!Fit.Usable()||Faces.Num()!=Spec.Faces){Faces.Empty();return false;}
    for(auto& F:Faces){F.A=Fit.Fit(F.A);F.B=Fit.Fit(F.B);F.C=Fit.Fit(F.C);}
    return true;
}
struct FStone
{
    FProcMeshSection Batch[2];
    int Total=0;
    bool Ready=true;
    explicit FStone(const FPlan& Job)
    {
        const int PrimaryFaces=Library[Primary(Job.Kind)].Faces;
        for(int J=0;J<2;++J){
            auto& Part=Batch[J];
            const int Vertices=3*(J?(Job.Sparse?256:456):(PrimaryFaces+(Job.Sparse?560:1680)));
            Part.ProcVertexBuffer.Reserve(Vertices);Part.ProcIndexBuffer.Reserve(Vertices);
            Part.bEnableCollision=false;Part.bSectionVisible=true;
        }
    }
    template<class TUse>bool Original(int Key,TUse Use)
    {
        if(!Ready||!Prepare(Key))return false;
        for(const auto& F:Model[Key])Use(F);
        return true;
    }
    void Face(int Group,const FFace& F)
    {
        if(!Ready)return;
        if(++Total>MaxFull){Ready=false;return;}
        auto& Section=Batch[Group!=0];
        const FVector A(F.A.X,F.A.Y,F.A.Z),B(F.B.X,F.B.Y,F.B.Z),C(F.C.X,F.C.Y,F.C.Z);
        const auto Normal=((C-A)^(B-A)).GetSafeNormal(1.e-14);
        const auto U=(B-A).GetSafeNormal(1.e-14);
        if(!Normal.IsNormalized()||!U.IsNormalized()){Ready=false;return;}
        const auto V=Normal^U;
        const auto& Dye=F.Pigment;
        auto InkColor=FLinearColor::FromSRGBColor({Dye.R,Dye.G,Dye.B}).ToFColor(false);
        InkColor.A=Dye.Glow;
        const auto Tangent=FProcMeshTangent(U,false);
        for(const auto& P:{A,B,C}){
            Section.ProcIndexBuffer.Add(uint32(Section.ProcVertexBuffer.Num()));
            auto& Corner=Section.ProcVertexBuffer.AddDefaulted_GetRef();
            Corner.Position=P;Corner.Normal=Normal;Corner.Color=InkColor;
            Corner.Tangent=Tangent;Corner.UV0=FVector2D(U|P,V|P)/145.;
            Section.SectionLocalBox+=P;
        }
    }
    UProceduralMeshComponent* Mount(AActor* Owner,UMaterialInterface* Finish,int Slot)
    {
        if(Batch[Slot].ProcIndexBuffer.IsEmpty())return nullptr;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetCanEverAffectNavigation(false);Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetVisibleInRayTracing(false);Mesh->SetReceivesDecals(false);Mesh->SetCastShadow(false);
        Mesh->PrimaryComponentTick.bCanEverTick=false;
        Mesh->PrimaryComponentTick.bStartWithTickEnabled=false;
        Mesh->SetComponentTickEnabled(false);
        Mesh->ComponentTags.Add(FName(Labels[Slot]));
        Mesh->SetProcMeshSection(0,Batch[Slot]);Mesh->SetMaterial(0,Finish);
        Mesh->RegisterComponent();
        if(!Mesh->IsRegistered()){Mesh->DestroyComponent();return nullptr;}
        Mesh->SetComponentTickEnabled(false);
        return Mesh;
    }
};
}

void Assemble(AActor* Owner,int District,int Climate,int Coast,int Weather)
{
    if(!IsValid(Owner)||!Owner->GetRootComponent()||District<0||District>=Coverage)return;
    const auto* Command=FCommandLine::Get();
    const bool Classic=FParse::Param(Command,TEXT("ClassicLandmarks"))||
        FParse::Param(Command,TEXT("ClassicBuildings"))||FParse::Param(Command,TEXT("ClassicHorizon"))||
        FParse::Param(Command,TEXT("ClassicHorizonKit"));
    if(!Enabled(District,Coast,Weather,Classic))return;
    const auto Job=Design(District,Climate,Weather!=2);
    if(Job.District<0)return;
#if !UE_BUILD_SHIPPING
    const double Started=FPlatformTime::Seconds();
#endif
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Finish)return;
    Masonry::FStone Stone(Job);
    TWorkshop<Masonry::FStone> Assembly(Stone,Job);
    if(!Assembly.Build()||!Stone.Ready||Stone.Total>Job.Budget())return;
    auto* North=Stone.Mount(Owner,Finish,0);
    if(!North)return;
    if(!Stone.Mount(Owner,Finish,1)){North->DestroyComponent();return;}
#if !UE_BUILD_SHIPPING
    Masonry::LastBuildMs=(FPlatformTime::Seconds()-Started)*1000.;
#endif
}

#if !UE_BUILD_SHIPPING
bool Inspect(UWorld* World,FAudit& Status)
{
    Status={};
    Status.BuildMs=Masonry::LastBuildMs;
    for(const auto& Source:Masonry::Model)Status.LibraryBytes+=Source.GetAllocatedSize();
    for(TObjectIterator<UProceduralMeshComponent> It;It;++It){
        auto* Mesh=*It;
        if(!IsValid(Mesh)||!Mesh->IsRegistered()||Mesh->GetWorld()!=World)continue;
        const int Slot=Mesh->ComponentHasTag(FName(Masonry::Labels[0]))?0:
            Mesh->ComponentHasTag(FName(Masonry::Labels[1]))?1:-1;
        if(Slot<0)continue;
        if(Status.Mesh[Slot].IsValid()||!Mesh->IsVisible()||Mesh->IsComponentTickEnabled()||
           Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Mesh->GetGenerateOverlapEvents()||
           Mesh->GetNumSections()!=1||!Mesh->GetMaterial(0))return false;
        Status.Mesh[Slot]=Mesh;
        const auto* Section=Mesh->GetProcMeshSection(0);
        if(!Section||Section->bEnableCollision||!Section->bSectionVisible)return false;
        const auto& V=Section->ProcVertexBuffer;
        const auto& I=Section->ProcIndexBuffer;
        if(I.IsEmpty()||V.Num()!=I.Num()||I.Num()%3)return false;
        Status.Bytes+=V.GetAllocatedSize()+I.GetAllocatedSize();
        ++Status.Sections;Status.Triangles+=I.Num()/3;
        const auto Transform=Mesh->GetComponentTransform();
        for(int J=0;J<V.Num();++J){
            const auto P=Transform.TransformPosition(V[J].Position);
            if(P.ContainsNaN()||uint32(J)!=I[J]||!V[J].Normal.IsNormalized())return false;
            const int Group=!Slot?0:FMath::Abs(P.X)>FMath::Abs(P.Y)?(P.X>0?1:3):(P.Y>0?2:4);
            if(!Within(Group,{P.X,P.Y,P.Z}))return false;
            if(!Slot)Status.Height=FMath::Max(Status.Height,P.Z);
            if(J%3==0)++Status.Surfaces[Group];
        }
    }
    return true;
}
#endif
}
