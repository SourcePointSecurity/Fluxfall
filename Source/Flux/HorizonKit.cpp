#include "HorizonKit.h"
#include "HorizonLayout.h"
#include "HorizonCounts.inl"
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

namespace HorizonKit
{
bool Classic()
{
    static const bool bOld=FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizonKit"));
    return bOld;
}
namespace Insertion
{
struct FFace
{
    FVector V[3];
    FColor Tint;
};
struct FTemplate
{
    bool bRead=false;
    TArray<FFace> Faces;
    bool Load(int Climate,EUnit Kind)
    {
        const int Required=Expected[Climate][Kind];
        if(bRead)return Faces.Num()==Required;
        bRead=true;
        static constexpr const TCHAR* Routes[]={TEXT("orbit"),TEXT("forge"),TEXT("floe"),TEXT("bower")};
        static constexpr const TCHAR* Parts[]={TEXT("shoe"),TEXT("gate"),TEXT("finial"),TEXT("hearth"),TEXT("tread")};
        const FString Name=FString::Printf(TEXT("hzn_%s_%s.tri"),Routes[Climate],Parts[Kind]);
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/Name;
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
        FString Data;
        if(!Reader||Reader->TotalSize()<=0||Reader->TotalSize()>262144||
            !FFileHelper::LoadFileToString(Data,*Reader)||Data.IsEmpty())return false;
        Faces.Reserve(Required);
        const bool Ok=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),[&](FColor C,const FVector* P)
        {
            if(Faces.Num()>=Required)return false;
            for(int J=0;J<3;++J)if(!Contains(Kind,Climate,P[J]))return false;
            const FVector N=(P[2]-P[0])^(P[1]-P[0]);
            if(N.SizeSquared()<1.e-9)return false;
            auto& Face=Faces.AddDefaulted_GetRef();
            for(int J=0;J<3;++J)Face.V[J]=P[J];
            const bool Lit=C.R==255;
            if(C==FColor(255,99,236))C=FColor(94,234,255);
            Face.Tint=FLinearColor::FromSRGBColor(C).ToFColor(false);
            // Quiet ground paint and directional edge lift. No new dynamic lights.
            Face.Tint.A=Kind==Tread?7:Lit?114:N.Z>0?27:18;
            return true;
        });
        if(!Ok||Faces.Num()!=Required)Faces.Empty();
        return Faces.Num()==Required;
    }
};
struct FDeck
{
    FProcMeshSection Section;
    void Stamp(const FTemplate& Part,const FPlacement& Socket)
    {
        auto& Vertices=Section.ProcVertexBuffer;
        auto& Indices=Section.ProcIndexBuffer;
        int32 L=INDEX_NONE,R=INDEX_NONE;
        for(const auto& Face:Part.Faces)
        {
            const FVector A=Socket.Place(Face.V[0]),B=Socket.Place(Face.V[1]),C=Socket.Place(Face.V[2]);
            const FVector N=FVector::CrossProduct(Socket.Flip()?B-A:C-A,Socket.Flip()?C-A:B-A).GetSafeNormal();
            const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
            const FVector V=FVector::CrossProduct(N,U);
            auto Add=[&](const FVector& P)
            {
                int32 I=Vertices.AddDefaulted();
                auto& D=Vertices[I];
                D.Position=P;
                D.Tangent=FProcMeshTangent(U,false);
                D.Normal=N;
                D.UV0={FVector::DotProduct(P,U)/150.,FVector::DotProduct(P,V)/150.};
                D.Color=Face.Tint;
                Section.SectionLocalBox+=P;
                return I;
            };
            // Native triangle fans share A and the previous B. Do not smear a
            // hard edge, tangent-space seam or change of enamel across panels.
            const bool Share=L>=0&&Vertices[L].Position==A&&Vertices[R].Position==C&&
                Vertices[L].Normal.Equals(N,1.e-8)&&Vertices[L].Color==Face.Tint;
            if(!Share)L=Add(A);
            const int32 K=Share?R:Add(C);
            R=Add(B);
            Indices.Add(L);
            Indices.Add(Socket.Flip()?K:R);
            Indices.Add(Socket.Flip()?R:K);
        }
    }
};
}

bool Build(AActor* Owner,int32 Climate,int32 District)
{
    if(!Owner||Climate<0||Climate>=Climates||District<0||Classic())return false;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Paint)return false;
    // All-or-nothing dressing. FYard emits the same floor, beacons,
    // collision and effects whether or not this visual pass is present.
    static Insertion::FTemplate Library[Climates][Units];
    int32 Faces=0;
    for(int J=0;J<Units;++J)
    {
        if(!Present(EUnit(J),District))continue;
        auto& Part=Library[Climate][J];
        if(!Part.Load(Climate,EUnit(J)))return false;
        Faces+=2*Part.Faces.Num();
    }
    if(Faces>12500)return false;
    Insertion::FDeck Deck;
    Deck.Section.ProcVertexBuffer.Reserve(3*Faces);
    Deck.Section.ProcIndexBuffer.Reserve(3*Faces);
    for(int Side:{-1,1})for(int J=0;J<Units;++J)
        if(Present(EUnit(J),District))Deck.Stamp(Library[Climate][J],At(EUnit(J),District,Side));
    auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->SetReceivesDecals(false);
    Mesh->ComponentTags.Add(TEXT("HorizonKit"));
    Mesh->SetProcMeshSection(0,Deck.Section);
    Mesh->SetMaterial(0,Paint);
    Mesh->SetCullDistance(11400.f);
    Mesh->RegisterComponent();
    return Mesh->IsRegistered();
}
}
