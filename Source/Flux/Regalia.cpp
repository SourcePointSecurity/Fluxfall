#include "Regalia.h"
#include "SilverLayer.h"
#include "RegaliaRig.h"
#include "Field.h"
#include "FluxShapeData.h"
#include "Lacquer.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"

namespace Regalia
{
bool Classic()
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicRegalia"));
    return Old;
}
namespace Studio
{
static const FName Mark(TEXT("Regalia"));
static const FName ColorKey(TEXT("Color"));

struct FStamp
{
    FVector3f V[3];
    FColor Fill; // A=253..255 reserves two premium finishes and the animated lamps.
    int Layer()const {return Fill.A==255?Signal:Fill.A==254?ColorPlate:Fill.A==253?Alloy:Enamel;}
};
constexpr uint32 AlloyRGB[]={0xedaf51,0x657180,0xc48958};
constexpr uint32 PaintRGB[]={0x233f91,0x9d2a22,0x56328e};
constexpr uint32 LampRGB[]={0x56f1fb,0xfe802f,0xdb99fc};
static FColor Swatch(uint32 M)
{
    return FColor(uint8(M>>16),uint8(M>>8),uint8(M));
}
struct FPattern
{
    bool Tried=false;
    TArray<FStamp> Stamps;
    int Counts[Layers]={};
    bool Decode(int Style,int Shape,TCHAR* Data,int Length)
    {
        const int Count=Faces[Style][Shape];
        Stamps.Reserve(Count);
        const auto Ok=FluxShapeData::ForEachFace(Data,Length,[&](FColor C,const FVector* P)
        {
            if(Stamps.Num()>=Count)return false;
            for(int J=0;J<3;++J)if(!Bounds(Shape,P[J]))return false;
            auto& E=Stamps.AddDefaulted_GetRef();
            for(int J=0;J<3;++J)E.V[J]=FVector3f(P[J]);
            const FVector N=(FVector(E.V[2]-E.V[0]))^(FVector(E.V[1]-E.V[0]));
            if(N.SizeSquared()<1.e-9)return false;
            const bool Hot=C==FColor(255,53,92);
            const bool Fixed=C==FColor(255,240,255);
            const bool Ember=C==FColor(255,144,66);
            if((Hot&&!Dynamic(Shape))||(C.R==255&&!Hot&&!Fixed&&!Ember))return false;
            if(Fixed)C=Swatch(LampRGB[Style]);
            if(Ember)C=Shape==Engine?FColor(255,185,105):FColor(255,112,30);
            E.Fill=FLinearColor::FromSRGBColor(C).ToFColor(false);
            E.Fill.A=Hot?255:Fixed?232:Ember?208:C==Swatch(PaintRGB[Style])?254:
                C==Swatch(AlloyRGB[Style])?253:N.Z>0?25:16;
            ++Counts[E.Layer()];
            return true;
        });
        if(!Ok||Stamps.Num()!=Count||!Counts[Enamel]||Dynamic(Shape)!=(Counts[Signal]>0))
        {
            Stamps.Empty();
            return false;
        }
        return true;
    }
    bool Read(int Style,int Shape)
    {
        if(Tried)return Stamps.Num()==Faces[Style][Shape];
        Tried=true;
        static constexpr const TCHAR* StylesList[]={TEXT("sol"),TEXT("anvil"),TEXT("seer")};
        static constexpr const TCHAR* ShapeList[]={TEXT("body"),TEXT("leg"),TEXT("arm"),TEXT("off"),TEXT("core")};
        const FString Name=FString::Printf(TEXT("reg_%s_%s.tri"),StylesList[Style],ShapeList[Shape]);
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/Name;
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
        FString Data;
        return Reader&&Reader->TotalSize()>0&&Reader->TotalSize()<=786432&&
            FFileHelper::LoadFileToString(Data,*Reader)&&Decode(Style,Shape,Data.GetCharArray().GetData(),Data.Len());
    }
};
struct FCoating
{
    FProcMeshSection Data;
    int32 L=INDEX_NONE,R=INDEX_NONE;
    void Add(const FStamp& E)
    {
        const FVector A(E.V[0]),B(E.V[1]),C(E.V[2]);
        const FVector N=((C-A)^(B-A)).GetSafeNormal();
        const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
        const FVector V=FVector::CrossProduct(N,U);
        auto& Vert=Data.ProcVertexBuffer;
        const int Pass=E.Layer();
        const double Tile=Pass==Alloy||Pass==ColorPlate?25.:61.;
        FColor Tint=E.Fill;
        if(Tint.A>=253)Tint.A=15;
        auto Append=[&](const FVector& P)
        {
            const int32 Idx=Vert.AddDefaulted();
            auto& D=Vert[Idx];
            D.Position=P;
            D.Tangent=FProcMeshTangent(U,false);
            D.Normal=N;
            D.UV0={FVector::DotProduct(P,U)/Tile,FVector::DotProduct(P,V)/Tile};
            D.Color=Tint;
            Data.SectionLocalBox+=P;
            return Idx;
        };
        const bool Share=L>=0&&Vert[L].Position==A&&Vert[R].Position==C&&
            Vert[L].Color==Tint&&Vert[L].Normal.Equals(N,1.e-7);
        if(!Share)L=Append(A);
        const int32 Last=Share?R:Append(C);
        R=Append(B);
        Data.ProcIndexBuffer.Add(L);
        Data.ProcIndexBuffer.Add(R);
        Data.ProcIndexBuffer.Add(Last);
    }
};
static void Paint(UMaterialInstanceDynamic* Mat,FSignal SignalValue)
{
    Mat->SetVectorParameterValue(ColorKey,FLinearColor(SignalValue.R,SignalValue.G,SignalValue.B,1.f));
}
static UMaterialInstanceDynamic* Plate(AActor* Owner,UMaterialInterface* Parent,int Style,bool Metal)
{
    auto* Mat=UMaterialInstanceDynamic::Create(Parent,Owner);
    if(!Mat)return nullptr;
    const FLinearColor Ink=FLinearColor::FromSRGBColor(Swatch((Metal?AlloyRGB:PaintRGB)[Style]));
    Mat->SetVectorParameterValue(ColorKey,Ink);
    Mat->SetVectorParameterValue(TEXT("Surface"),Metal?FLinearColor(.34f,.76f,0.f,1.f):FLinearColor(.399f,0.f,0.f,1.f));
    return Mat;
}
}
bool Bind(FHostile& B)
{
    using namespace Studio;
    if(!Supported(B.Type)||Classic()||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    const int Style=B.Type-Begin;
    auto* Base=FluxSilver::Gear();
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Base||!Glow)return false;
    static FPattern Cache[Styles][Shapes];
    for(int K=0;K<Shapes;++K)if(!Cache[Style][K].Read(Style,K))return false;
    auto* Tools=UMaterialInstanceDynamic::Create(Glow,B.Actor);
    auto* Heart=UMaterialInstanceDynamic::Create(Glow,B.Actor);
    if(!Tools||!Heart)return false;
    Paint(Tools,Light(Style,false,0,0,0,false));
    Paint(Heart,Light(Style,true,0,0,0,false));
    UMaterialInterface* LayersPaint[Layers]={Base,Tools,Base,Base};
    if(FluxLacquer::Detail())
    {
        auto* Premium=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Lacquer.M_Lacquer"),nullptr,LOAD_NoWarn);
        if(Premium)
        {
            if(auto* Skin=Plate(B.Actor,Premium,Style,false))LayersPaint[ColorPlate]=Skin;
            if(auto* Trim=Plate(B.Actor,Premium,Style,true))LayersPaint[Alloy]=Trim;
        }
    }
    UProceduralMeshComponent* Joint[Joints]={};
    for(int I=0;I<Joints;++I)
    {
        const auto& Src=Cache[Style][Piece[I]];
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        Joint[I]=M;
        M->SetupAttachment(B.Actor->GetRootComponent());
        M->SetRelativeLocation(Anchor<FVector>(I));
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(I!=Core);
        M->SetReceivesDecals(false);
        M->ComponentTags.Add(Mark);
        FCoating Pass[Layers];
        for(int K=0;K<Layers;++K)
        {
            Pass[K].Data.ProcVertexBuffer.Reserve(Src.Counts[K]*3);
            Pass[K].Data.ProcIndexBuffer.Reserve(Src.Counts[K]*3);
        }
        for(const auto& E:Src.Stamps)Pass[E.Layer()].Add(E);
        int Section=0;
        for(int K=0;K<Layers;++K)
        {
            if(!Src.Counts[K])continue;
            Pass[K].Data.bEnableCollision=false;
            M->SetProcMeshSection(Section,Pass[K].Data);
            M->SetMaterial(Section++,K==Signal&&I==Core?Heart:LayersPaint[K]);
        }
    }
    for(auto* M:Joint)
    {
        M->RegisterComponent();
        if(!M->IsRegistered())
        {
            for(auto* P:Joint)P->DestroyComponent();
            return false;
        }
    }
    B.Core=Joint[Core];
    for(int I=0;I<4;++I)B.Limb[I]=Joint[I];
    return true;
}
void Tell(FHostile& B,float Windup,float Strike,float Flash)
{
    if(!Supported(B.Type)||!IsValid(B.Core)||!B.Core->ComponentHasTag(Studio::Mark))return;
    // Both hands share the same MID. Section 1 is reserved for signal masks.
    for(int K=0;K<2;++K)
    {
        auto* Mesh=Cast<UProceduralMeshComponent>(K?B.Core:B.Limb[2]);
        if(!Mesh)continue;
        if(auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(1)))
            Studio::Paint(Mat,Light(B.Type-Begin,K!=0,Windup,Strike,Flash,B.Stun>0));
    }
}
}
