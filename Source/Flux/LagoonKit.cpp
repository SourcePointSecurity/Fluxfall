#include "LagoonKit.h"
#include "Breakshore.h"
#include "FluxShapeData.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Breakshore::Coastal
{
namespace Carver
{
enum EItem {Trade,Lee,Atoll,Islet,Shell,Fan,Rush,Gravel,Star,Caisson,Fender,Bush,ECount};
constexpr const TCHAR* Name[]={TEXT("trade"),TEXT("leeward"),TEXT("atoll"),TEXT("islet"),
    TEXT("shell"),TEXT("fan"),TEXT("rush"),TEXT("shingle"),TEXT("star"),TEXT("caisson"),
    TEXT("fender"),TEXT("bush")};
constexpr int Size[]={1096,1096,1096,1492,180,168,132,240,176,344,200,56};
static_assert(UE_ARRAY_COUNT(Size)==ECount&&UE_ARRAY_COUNT(Name)==ECount);
struct FFace
{
    FVector V[3],Up,Right;
    FVector2D UV[3];
    FColor Shade;
};
struct FBook
{
    TArray<FFace> Faces[ECount];
    bool Ready=false;
    FBook(){
        for(int I=0;I<ECount;++I){
            auto& Out=Faces[I];
            FString Data;
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/
                FString::Printf(TEXT("lagoon_%s.tri"),Name[I]);
            if(!FFileHelper::LoadFileToString(Data,*Path)||Data.Len()>184320)return;
            Out.Reserve(Size[I]);
            const bool Ok=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),
              [&](FColor Color,const FVector* P){
                if(Out.Num()>=Size[I])return false;
                for(int J=0;J<3;++J)if(P[J].ContainsNaN()||P[J].GetAbsMax()>3800.)return false;
                auto& Face=Out.AddDefaulted_GetRef();
                Face.Up=((P[2]-P[0])^(P[1]-P[0])).GetSafeNormal();
                Face.Right=(P[1]-P[0]).GetSafeNormal();
                if(!Face.Up.IsNormalized()||!Face.Right.IsNormalized())return false;
                const FVector Side=Face.Up^Face.Right;
                Face.Shade=FLinearColor::FromSRGBColor(Color).ToFColor(false);
                Face.Shade.A=I==Shell||I==Star?18:5;
                for(int J=0;J<3;++J){
                    Face.V[J]=P[J];
                    Face.UV[J]=FVector2D(P[J]|Face.Right,P[J]|Side)/(I<=Islet||I==Caisson?146.:18.);
                }
                return true;
            });
            if(!Ok||Out.Num()!=Size[I])return;
        }
        Ready=true;
    }
};
struct FBatch
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<FColor> Ink;
    TArray<FProcMeshTangent> Grain;
    TArray<int32> I;
    void Lay(const FBook& Book,int Part,FVector Spot,double Turn,double Scale){
        const auto R=FRotator(0,Turn,0).Quaternion();
        for(const auto& Face:Book.Faces[Part]){
            const auto Up=R.RotateVector(Face.Up),Right=R.RotateVector(Face.Right);
            for(int J=0;J<3;++J){
                I.Add(V.Num());
                V.Add(Spot+R.RotateVector(Face.V[J])*Scale);
                N.Add(Up);
                Ink.Add(Face.Shade);
                Grain.Emplace(Right,false);
                UV.Add(Face.UV[J]);
            }
        }
    }
    void Finish(AActor* Anchor,UMaterialInterface* Paint,FScenery& Kit,bool Near){
        if(V.IsEmpty())return;
        auto* Part=NewObject<UProceduralMeshComponent>(Anchor);
        Part->SetupAttachment(Anchor->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(Near);
        Part->SetReceivesDecals(false);
        Part->SetMaterial(0,Paint);
        Part->CreateMeshSection(0,V,I,N,UV,Ink,Grain,false);
        Part->RegisterComponent();
        if(Part->IsRegistered()){
            Kit.Parts.Add(Part);
            Kit.Faces+=I.Num()/3;
        }
    }
};
}

void FScenery::Build(AActor* Owner,const FSite& Plan)
{
    using namespace Carver;
    const int Water=Coast(Plan.District);
    if(!Water||!IsValid(Owner)||!Owner->GetRootComponent()||Plan.Channels.IsEmpty())return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    static const FBook Kit;
    if(!Paint||!Kit.Ready)return;
    int32 Tier=0;
    FParse::Value(FCommandLine::Get(),TEXT("FluxWeather="),Tier);
    const bool Sparse=Tier==1;
    const int Region=Breakshore::Region(Plan.District),Course=Breakshore::Course(Plan.District);
    // The same offshore moorings as BreakshoreHorizon. The low collars and
    // wet stripe visibly connect every support to the steepest trough.
    for(int Side=0;Side<4;++Side){
        FBatch Horizon;
        const FRotator Heading(0,90.*Side,0);
        for(int K=0;K<3;++K){
            const double R=12745.+K*5727.+297.*((K+Side+Region)%4);
            const double V=(K==0?6811.:K==1?-9612.:13272.)+Side*557.;
            const FVector Base=Heading.RotateVector({R,V,0.});
            const double Yaw=90.*Side+13.*K;
            const auto Drum=FRotator(0,Yaw,0).Quaternion();
            if(Water==Offshore){
                for(int X:{-1,1})for(int Y:{-1,1}){
                    Horizon.Lay(Kit,Caisson,Base+Drum.RotateVector({X*794.,Y*1340.,0.}),Yaw,1.);
                    ++Bases;
                }
            }else{
                const int Seed=Side*41+K*19+Course*7;
                const double Scale=.898+.061*(Seed%7);
                Horizon.Lay(Kit,Islet,Base,Yaw,Scale);++Islands;
                const int Pebbles=Sparse?2:2+(Seed%3);
                for(int J=0;J<Pebbles;++J){
                    const double U=-920.+1840.*J/(Pebbles-1.);
                    const FVector Stem=Drum.RotateVector({(J%2?-.75:1.)*(278.+Seed%102),U,122.});
                    const double Bend=245.+(.5+J)*91.+(Seed%31);
                    const double Tall=.78+.047*((Seed+J*3)%11);
                    Horizon.Lay(Kit,(J+Side+K+Course)%3,Base+Stem*Scale,Yaw+Bend,Tall);++Palms;
                }
            }
        }
        Horizon.Finish(Owner,Paint,*this,false);
    }
    // Only a few centimetres above ground. No collision, no visibility
    // occluders, and no changes to the gameplay PRNG or patrol layout.
    FBatch Lot[4];
    for(int Row=0;Row<Plan.Channels.Num();++Row){
        const auto& L=Plan.Channels[Row];
        auto& Batch=Lot[(L.Origin.X>0?1:0)|(L.Origin.Y>0?2:0)];
        const double Yaw=L.Forward.Rotation().Yaw;
        for(int Sign:{-1,1}){
            const int Seed=(Row+1)*23+17*Course+Sign*7;
            if(Water==Offshore){
                Batch.Lay(Kit,Fender,L.At((Seed%2?630.:-572.),Sign*919.,1.4),Yaw,1.26);
                if(!Sparse)Batch.Lay(Kit,Fender,L.At(235.,Sign*926.,1.4),Yaw,1.);
            }else{
                const double X=-786.+(Seed*43%1352);
                const double Width=Bank(Water,X,Row);
                const double D=Water==Strand?1.12:2.14;
                Batch.Lay(Kit,Water==Strand?Fan:Rush,L.At(X,Sign*(Width+145.),D),Yaw+Seed*2.,.83);
                if(Sparse)continue;
                Batch.Lay(Kit,Water==Strand?Gravel:Bush,L.At(X+87.,Sign*(Width+98.),D),Yaw,1.);
                const double U=-705.+(Seed*97%1453);
                const int32 Find=Water==Delta?Gravel:(Seed%3==0?Star:Shell);
                Batch.Lay(Kit,Find,L.At(U,Sign*(Bank(Water,U,Row)+52.),D),Yaw+Seed*23.,.96+(Seed%9)*.05);
            }
        }
    }
    for(auto& Part:Lot)Part.Finish(Owner,Paint,*this,!Sparse);
    Views=Parts.Num();
}

#if !UE_BUILD_SHIPPING
bool FScenery::Validate(const FSite& Plan)const
{
    int Measured=0;
    if(Views!=Parts.Num()||Views<5||Views>8||Faces<16000||Faces>168000)return false;
    if(Coast(Plan.District)==Offshore?Bases!=48:(Islands!=12||Palms<24||Palms>48))return false;
    for(const auto& Part:Parts){
        if(!Part.IsValid()||!Part->IsRegistered()||Part->GetNumSections()!=1||!Part->IsVisible()||
           Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Part->GetMaterial(0))return false;
        const auto* Mesh=Part->GetProcMeshSection(0);
        if(!Mesh||Mesh->ProcVertexBuffer.Num()!=Mesh->ProcIndexBuffer.Num()||Mesh->bEnableCollision)return false;
        Measured+=Mesh->ProcIndexBuffer.Num()/3;
    }
    return Measured==Faces;
}
#endif
}
