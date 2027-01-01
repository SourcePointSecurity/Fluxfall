#include "BreakshoreCrest.h"
#include "Field.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace BreakshoreCrest
{
namespace Forge
{
struct FPoint {int16 X,Y,Z;};
struct FFace {uint16 A,B,C;uint8 Dye;};
struct FKit {const FPoint* Corners;const FFace* Faces;int32 Size;uint32 Tints[7];};
#include "BreakshoreCrestData.inl"
static_assert(UE_ARRAY_COUNT(Kits)==Kinds);

static void Append(FProcMeshSection& Out,FVector A,FVector B,FVector C,FColor Ink)
{
    const FVector N=((C-A)^(B-A)).GetSafeNormal();
    const FVector U=(B-A).GetSafeNormal();
    const uint32 Start=uint32(Out.ProcVertexBuffer.Num());
    for(const auto& P:{A,B,C}){
        auto& V=Out.ProcVertexBuffer.AddDefaulted_GetRef();
        V.Position=P;V.Normal=N;V.Color=Ink;
        V.Tangent=FProcMeshTangent(U,false);
        V.UV0=FVector2D((P|U)/41.,(P|(N^U))/41.);
        Out.SectionLocalBox+=P;
    }
    Out.ProcIndexBuffer.Append({Start,Start+1u,Start+2u});
}
struct FBaked
{
    FProcMeshSection Side[2];
    FProcMeshSection Mark;
    void Bake(int Key)
    {
        if(!Mark.ProcIndexBuffer.IsEmpty())return;
        const auto& Kit=Kits[Key];
        FColor Enamel[7];
        for(int J=0;J<7;++J){
            const uint32 RGB=Kit.Tints[J];
            Enamel[J]=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))).ToFColor(false);
            Enamel[J].A=0;
        }
        for(int K=0;K<2;++K){
            const auto Point=[&](int I){
                const auto& P=Kit.Corners[I];
                return FVector(P.X,K?P.Y:-P.Y,P.Z)*.01;
            };
            for(int I=0;I<Kit.Size;++I){
                const auto& Face=Kit.Faces[I];
                const bool Glow=Face.Dye==6;
                Append(Glow?Mark:Side[K],Point(Face.A),Point(K?Face.B:Face.C),Point(K?Face.C:Face.B),
                    Glow?FColor::White:Enamel[Face.Dye]);
            }
            Side[K].bEnableCollision=false;
        }
        Mark.bEnableCollision=false;
    }
};
}

void Strip(FHostile& B)
{
    for(auto*& P:B.Sight.Crest){
        if(IsValid(P))P->DestroyComponent();
        P=nullptr;
    }
}
void Fit(FHostile& B)
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicCrests"));
    auto& Rig=B.Sight;
    const int Key=Index(B.Type);
    if(Old||Key<0||Rig.Tier||!Rig.Signal.IsValid()||B.Maneuver.Custom()||Rig.Crest[0])return;
    auto* Eye=Rig.Part[5];
    if(!IsValid(Eye))return;
    int Channel=INDEX_NONE;
    for(int J=0;J<Eye->GetNumSections();++J)if(Eye->GetMaterial(J)==Rig.Signal.Get()){Channel=J;break;}
    if(Channel==INDEX_NONE||!Eye->GetProcMeshSection(Channel))return;
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Surface)return;
    static Forge::FBaked Stock[Kinds];
    auto& Art=Stock[Key];
    Art.Bake(Key);
    // One small pair of indicator marks, batched into the actual weak-point
    // material. It inherits both the warning clock and the flash limit.
    FProcMeshSection Signal=*Eye->GetProcMeshSection(Channel);
    const auto Offset=uint32(Signal.ProcVertexBuffer.Num());
    Signal.ProcVertexBuffer.Append(Art.Mark.ProcVertexBuffer);
    for(uint32 Id:Art.Mark.ProcIndexBuffer)Signal.ProcIndexBuffer.Add(Offset+Id);
    Signal.SectionLocalBox+=Art.Mark.SectionLocalBox;
    Eye->SetProcMeshSection(Channel,Signal);
    for(int K=0;K<2;++K){
        auto*& P=Rig.Crest[K];
        P=NewObject<UProceduralMeshComponent>(B.Actor);
        P->SetupAttachment(Eye);
        P->SetCanEverAffectNavigation(false);
        P->SetGenerateOverlapEvents(false);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetCastShadow(false);
        P->SetVisibleInRayTracing(false);
        P->SetProcMeshSection(0,Art.Side[K]);
        P->SetMaterial(0,Surface);
        P->RegisterComponent();
    }
}
void Turn(FHostile& B,const FInput& I)
{
    for(int K=0;K<2;++K)if(auto* P=B.Sight.Crest[K];IsValid(P)){
        const auto J=Pose(I,B.Dash,B.Sight.Detail.Still,K);
        P->SetRelativeLocationAndRotation(FVector(J.X,J.Y,J.Z),FRotator(J.Pitch,J.Yaw,J.Roll));
    }
}
}
