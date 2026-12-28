#include "Kerbworks.h"
#include "FluxShapeData.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"

namespace Kerbworks
{
bool Classic()
{
    static const bool bPlain=FParse::Param(FCommandLine::Get(),TEXT("ClassicFieldKit"));
    return bPlain;
}
namespace Tooling
{
struct FFace
{
    FVector3f V[3];
    uint8 Pigment=0;
};
struct FTemplate
{
    bool bRead=false;
    TArray<FFace> Faces;
    bool Load(int Part)
    {
        const int Required=Limits[Part].Faces;
        if(bRead)return Faces.Num()==Required;
        bRead=true;
        static constexpr const TCHAR* Keys[]={TEXT("brake"),TEXT("cargo"),TEXT("drum"),TEXT("box"),
            TEXT("conduit"),TEXT("tray"),TEXT("bank"),TEXT("strut"),TEXT("coil"),TEXT("sled"),TEXT("desk")};
        static_assert(UE_ARRAY_COUNT(Keys)==Units);
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/FString::Printf(TEXT("kerb_%s.tri"),Keys[Part]);
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
        FString Data;
        if(!Reader||Reader->TotalSize()<=0||Reader->TotalSize()>131072||
            !FFileHelper::LoadFileToString(Data,*Reader)||Data.IsEmpty())return false;
        Faces.Reserve(Required);
        const bool Valid=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),[&](FColor C,const FVector* P)
        {
            const int Code=Slot((unsigned(C.R)<<16)|(unsigned(C.G)<<8)|unsigned(C.B));
            if(Code<0||Faces.Num()>=Required)return false;
            FFace Face;
            Face.Pigment=uint8(Code);
            for(int J=0;J<3;++J)
            {
                if(!Inside(Part,P[J]))return false;
                Face.V[J]=FVector3f(P[J]);
            }
            const FVector3f Normal=(Face.V[2]-Face.V[0])^(Face.V[1]-Face.V[0]);
            if(Normal.SizeSquared()<1.e-6f)return false;
            Faces.Add(Face);
            return true;
        });
        if(!Valid||Faces.Num()!=Required)Faces.Empty();
        return Faces.Num()==Required;
    }
};
struct FSwatches
{
    FColor Color[16];
    FSwatches(int Climate,const FLinearColor& Hull,const FLinearColor& Stripe,const FLinearColor& Deck)
    {
        // Match structural enamel to the actual district at the final palette
        // step. Dark steel, rubber and fasteners stay neutral across climates.
        for(int I=0;I<16;++I)
        {
            const unsigned RGB=Hues[Climate][I];
            auto L=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
            switch(I)
            {
            case 8:L=L*.59f+Hull*.41f;break;
            case 9:L=L*.82f+Deck*.18f;break;
            case 10:L=L*.27f+Stripe*.73f;break;
            case 11:L=L*.73f+Stripe*.27f;break;
            case 15:L=L*.54f+Deck*.46f;break;
            default:break;
            }
            Color[I]=L.ToFColor(false);
            Color[I].A=I==10||I==11?24:14;
        }
    }
};
struct FCluster
{
    FProcMeshSection Section;
    void Stamp(const FTemplate& Piece,const FSite& Site,int Copy,const FSwatches& Hue)
    {
        auto& Vertices=Section.ProcVertexBuffer;
        auto& Indices=Section.ProcIndexBuffer;
        int32 L=INDEX_NONE,R=INDEX_NONE;
        auto Position=[&](const FVector3f& P){return Site.World(Site.LocalPoint(Copy,FVector(P)));};
        for(const auto& Face:Piece.Faces)
        {
            const FVector A=Position(Face.V[0]),B=Position(Face.V[1]),C=Position(Face.V[2]);
            const FVector N=((C-A)^(B-A)).GetSafeNormal();
            const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
            const FVector V=N^U;
            const FColor Tint=Hue.Color[Face.Pigment];
            auto Add=[&](const FVector& P)
            {
                const int32 Index=Vertices.AddDefaulted();
                auto& D=Vertices[Index];
                D.Position=P;
                D.Tangent=FProcMeshTangent(U,false);
                D.Normal=N;
                D.UV0={FVector::DotProduct(P,U)/150.,FVector::DotProduct(P,V)/150.};
                D.Color=Tint;
                Section.SectionLocalBox+=P;
                return Index;
            };
            // Preserve hard normals, texture orientation and all finish changes.
            const bool Share=L>=0&&Vertices[L].Position==A&&Vertices[R].Position==C&&
                Vertices[L].Normal.Equals(N,1.e-8)&&Vertices[L].Color==Tint;
            if(!Share)L=Add(A);
            const int32 K=Share?R:Add(C);
            R=Add(B);
            Indices.Add(L);Indices.Add(R);Indices.Add(K);
        }
    }
};
}

void FBook::Add(EPad Pad,const FVector& Origin,const FQuat& Facing)
{
    const FVector Axis=Facing.GetAxisX();
    Sites.Add(FSite{Pad,Origin.X,Origin.Y,Origin.Z,Axis.X,Axis.Y});
}

void FBook::Build(AActor* Owner,int32 Climate,const FLinearColor& Hull,const FLinearColor& Stripe,const FLinearColor& Deck)
{
    if(!Owner||Climate<0||Climate>=4||Sites.IsEmpty())return;
    Sites.Sort();
    if(!Plan(Sites.GetData(),Sites.Num())||Classic())return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Paint)return;
    // Validate every required template before attaching any geometry. The
    // original level is untouched and complete in the absence of any asset.
    static Tooling::FTemplate Library[Units];
    int32 Totals[Cells]={};
    for(const auto& Site:Sites)if(Site.Selected)
    {
        const int Part=Site.Part();
        if(!Library[Part].Load(Part))return;
        Totals[Site.Cell()]+=Site.Cost();
    }
    const Tooling::FSwatches Swatches(Climate,Hull,Stripe,Deck);
    for(int Cell=0;Cell<Cells;++Cell)
    {
        if(!Totals[Cell])continue;
        Tooling::FCluster Batch;
        // Build and release one cell at a time to bound transient memory.
        Batch.Section.ProcVertexBuffer.Reserve(2*Totals[Cell]+128);
        Batch.Section.ProcIndexBuffer.Reserve(3*Totals[Cell]);
        for(const auto& Site:Sites)if(Site.Selected&&Site.Cell()==Cell)
            for(int J=0;J<Site.Halves();++J)Batch.Stamp(Library[Site.Part()],Site,J,Swatches);
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetReceivesDecals(false);
        Mesh->ComponentTags.Add(TEXT("Kerbworks"));
        Mesh->SetProcMeshSection(0,Batch.Section);
        Mesh->SetMaterial(0,Paint);
        Mesh->SetCullDistance(10400.f);
        Mesh->RegisterComponent();
    }
}
}
