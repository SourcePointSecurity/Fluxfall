#include "Fairwind.h"
#include "FairwindRules.h"
#include "Field.h"
#include "Fathom.h"
#include "FluxShapeData.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace Fairwind
{
// Read the fleet once. A distant mountain range is one material section per
// quadrant. Moving vessels get one transform each and no per-frame skinning.
namespace Geometry
{
constexpr const TCHAR* Title[]={
    TEXT("karst"),TEXT("caldera"),TEXT("citadel"),TEXT("spire"),TEXT("arch"),TEXT("beacon"),
    TEXT("zeppelin"),TEXT("glider"),TEXT("caravel"),TEXT("cutter"),TEXT("tug")};
static_assert(UE_ARRAY_COUNT(Title)==End);
struct FGallery
{
    FProcMeshSection Model[End];
    bool Ready=false;
    FGallery()
    {
        for(int Kind=0;Kind<End;++Kind){
            FString Data;
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/FString::Printf(TEXT("fleet_%s.tri"),Title[Kind]);
            if(!FFileHelper::LoadFileToString(Data,*Path)||Data.Len()>228000)return;
            auto& S=Model[Kind];
            auto& V=S.ProcVertexBuffer;
            auto& I=S.ProcIndexBuffer;
            const int Corners=Faces[Kind]*3;
            V.Reserve(Corners);I.Reserve(Corners);
            if(!FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),
                [&](FColor RGB,const FVector* P){
                    if(V.Num()+3>Corners)return false;
                    const auto N=((P[2]-P[0])^(P[1]-P[0])).GetSafeNormal();
                    const auto U=(P[1]-P[0]).GetSafeNormal();
                    if(!N.IsNormalized()||!U.IsNormalized())return false;
                    const auto Side=N^U;
                    FColor Ink=FLinearColor::FromSRGBColor(RGB).ToFColor(false);
                    const uint32 RGB24=(uint32(RGB.R)<<16)|(uint32(RGB.G)<<8)|RGB.B;
                    Ink.A=Finish(Kind,RGB24,(P[0].Z+P[1].Z+P[2].Z)/3.);
                    for(int J=0;J<3;++J){
                        if(P[J].ContainsNaN()||P[J].GetAbsMax()>7400.)return false;
                        I.Add(uint32(V.Num()));
                        auto& Vertex=V.AddDefaulted_GetRef();
                        Vertex.Position=P[J];S.SectionLocalBox+=P[J];
                        Vertex.Normal=N;Vertex.Tangent=FProcMeshTangent(U,false);
                        Vertex.UV0=FVector2D(U|P[J],Side|P[J])/(Kind<Zeppelin?300.:125.);
                        Vertex.Color=Ink;
                    }
                    return true;
                })||V.Num()!=Corners)return;
            S.bEnableCollision=false;S.bSectionVisible=true;
        }
        Ready=true;
    }

    void Land(FProcMeshSection& Section,FPosition Point)const{
        const auto& Unit=Model[Point.Model];
        const auto Rot=FRotator(Point.Pitch,Point.Yaw,Point.Roll).Quaternion();
        const FVector At(Point.X,Point.Y,Point.Z);
        auto& V=Section.ProcVertexBuffer;
        auto& I=Section.ProcIndexBuffer;
        V.Reserve(V.Num()+Unit.ProcVertexBuffer.Num());
        I.Reserve(I.Num()+Unit.ProcIndexBuffer.Num());
        for(const auto& Original:Unit.ProcVertexBuffer){
            I.Add(uint32(V.Num()));
            auto& P=V.Add_GetRef(Original);
            P.Position=At+Rot.RotateVector(Original.Position)*Point.Size;
            P.Normal=Rot.RotateVector(Original.Normal);
            P.Tangent.TangentX=Rot.RotateVector(Original.Tangent.TangentX);
            Section.SectionLocalBox+=P.Position;
        }
    }
};

static void Place(UProceduralMeshComponent* Body,FPosition Point)
{
    const FTransform T(FRotator(Point.Pitch,Point.Yaw,Point.Roll),FVector(Point.X,Point.Y,Point.Z),FVector(Point.Size));
    Body->SetRelativeTransform(T,false,nullptr,ETeleportType::None);
}
}

struct FReach
{
    FPlan Plan{};
    int Parts=0,Draws=0,Polys=0;
    TWeakObjectPtr<UProceduralMeshComponent> Islands[4],Fleet[SeaLanes+AirLanes];
    TWeakObjectPtr<AActor> Host;
    double Stamp=0.,Clock=0.;
    float Water=1.f;
    bool Reduced=false;
};

TSharedPtr<FReach> Build(AActor* Owner,int Site,int Coast,int Mood)
{
    const int Tier=FluxAir::Mode();
    const auto* Command=FCommandLine::Get();
    if(!IsValid(Owner)||!Owner->GetRootComponent()||Site<0||Site>=450||Tier<1||Tier>2||
       (!Coast&&Tier==1)||FParse::Param(Command,TEXT("ClassicHorizon"))||
       FParse::Param(Command,TEXT("ClassicHorizonKit"))||FParse::Param(Command,TEXT("ClassicFleet"))||
       FParse::Param(Command,TEXT("ClearSky")))return nullptr;
    auto* PaintKit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fairwind.M_Fairwind"),nullptr,LOAD_NoWarn);
    if(!PaintKit)PaintKit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!PaintKit)return nullptr;
    static const Geometry::FGallery Shapes;
    if(!Shapes.Ready)return nullptr;
    auto S=MakeShared<FReach>();
    S->Plan={Site,Coast,Mood,Tier==1};S->Host=Owner;
    auto Mount=[&](const FProcMeshSection& Group,const FPosition* Initial){
        auto* C=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);
        C->SetReceivesDecals(false);
        C->SetVisibleInRayTracing(false);
        C->ComponentTags.Add(TEXT("Fairwind"));
        C->SetMaterial(0,PaintKit);
        C->SetProcMeshSection(0,Group);
        if(Initial)Geometry::Place(C,*Initial);
        C->RegisterComponent();
        S->Polys+=Group.ProcIndexBuffer.Num()/3;
        ++S->Draws;
        return C;
    };
    if(Coast){
        for(int Side=0;Side<4;++Side){
            FProcMeshSection Batch;
            Batch.bEnableCollision=false;Batch.bSectionVisible=true;
            for(int I=Side;I<S->Plan.RockCount();I+=4){
                Shapes.Land(Batch,Reef(S->Plan,I));
                ++S->Parts;
            }
            S->Islands[Side]=Mount(Batch,nullptr);
        }
    }
    for(int I=0;I<S->Plan.Sails()+S->Plan.Wings();++I){
        auto P=I<S->Plan.Sails()?Sailing(S->Plan,I,0.,1.):FromAbove(S->Plan,I-S->Plan.Sails(),0.,1.);
        S->Fleet[I]=Mount(Shapes.Model[P.Model],&P);
        ++S->Parts;
    }
    return S;
}

void Travel(const TSharedPtr<FReach>& Display,double Time,float Wind)
{
    if(!Display||!Display->Host.IsValid())return;
    auto& S=*Display;
    const double Delta=Time-S.Stamp;
    if(Delta<(S.Plan.Sparse?1./15.:1./30.)-1.e-6)return;
    S.Stamp=Time;
    const auto* World=S.Host->GetWorld();
    const auto* Controller=World?World->GetFirstPlayerController():nullptr;
    const auto* Pawn=Controller?Cast<AField>(Controller->GetPawn().Get()):nullptr;
    S.Reduced=Pawn&&Pawn->Tune[6]<=.5f;
    if(S.Reduced)return;
    S.Clock+=Delta;
    S.Water=FMath::Lerp(S.Water,FMath::Clamp(Wind,.37f,1.32f),float(1.-std::exp(-Delta*.92)));
    for(int I=0;I<S.Plan.Sails()+S.Plan.Wings();++I){
        if(auto* Moving=S.Fleet[I].Get()){
            const auto At=I<S.Plan.Sails()?Sailing(S.Plan,I,S.Clock,S.Water):
                FromAbove(S.Plan,I-S.Plan.Sails(),S.Clock,S.Water);
            Geometry::Place(Moving,At);
        }
    }
}

#if !UE_BUILD_SHIPPING
bool Inspect(const FReach* Display,FCheck& Verify)
{
    if(!Display||!Display->Host.IsValid())return false;
    auto& S=*Display;
    Verify={};
    Verify.Tide=S.Plan.Water;Verify.Sail=S.Plan.Sails();Verify.Flights=S.Plan.Wings();
    Verify.Clock=S.Clock;Verify.Quiet=S.Reduced;Verify.Models=S.Parts;
    auto Good=[&](UProceduralMeshComponent* C){
        if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->CanEverAffectNavigation()||
           C->GetGenerateOverlapEvents()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           C->GetNumSections()!=1||!C->GetMaterial(0)||C->GetMaterial(0)->GetFName()!=FName(TEXT("M_Fairwind"))||
           C->GetRelativeTransform().ContainsNaN())return false;
        const auto* Data=C->GetProcMeshSection(0);
        if(!Data||!Data->bSectionVisible||Data->bEnableCollision||Data->ProcIndexBuffer.Num()<=0)return false;
        ++Verify.Sections;Verify.Faces+=Data->ProcIndexBuffer.Num()/3;
        return true;
    };
    if(S.Plan.Water)for(auto K:S.Islands)if(!Good(K.Get()))return false;
    for(int I=0;I<S.Plan.Sails()+S.Plan.Wings();++I){
        auto* Part=S.Fleet[I].Get();
        if(!Good(Part)||Part->GetRelativeLocation().Size2D()<21200.)return false;
        if(!I)Verify.Witness=Part->GetRelativeLocation();
    }
    return Verify.Models==S.Plan.RockCount()+Verify.Sail+Verify.Flights&&
        Verify.Sections==S.Draws&&S.Draws<=9&&Verify.Faces==S.Polys&&
        S.Polys<=(S.Plan.Water?(S.Plan.Sparse?11200:31600):1300);
}
#endif
}
