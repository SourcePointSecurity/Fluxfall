#include "Draft.h"
#include "Field.h"
#include "Fathom.h"
#include "OutputRules.h"
#include "SilverLayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FluxDraft
{
static float Phase(int32 I){return .7f+I*1.6181640625f;}
bool FColumns::Prepare(AActor* Owner)
{
    if(Requested||!Owner)return Active();
    Requested=true;
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicBrazier"));
    if(!Old&&FluxSilver::Enabled())
        Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Draft.M_Draft"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    return Active();
}
void FColumns::Build(AActor* Owner,const TArray<FTransform>& Fixtures)
{
    if(!Active()||!Owner||Fixtures.IsEmpty()||Shader.IsValid())return;
    auto* Part=NewObject<UProceduralMeshComponent>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->ComponentTags.Add(TEXT("Draft"));
    TArray<FVector> V,N;
    TArray<FVector2D> XY,Z;
    TArray<int32> Tri;
    // Front face winding in Unreal is clockwise. Back faces are culled, so
    // the custom program is evaluated only once per pixel per visible bowl.
    static constexpr int32 Faces[][4]={{0,2,6,4},{1,5,7,3},{0,4,5,1},{2,3,7,6},{0,1,3,2},{4,6,7,5}};
    for(const auto& T:Fixtures)
    {
        const FVector Center=T.GetLocation()+FVector(0,0,99);
        const auto Seed=Phase(Centers.Add(Center));
        for(auto& Face:Faces)
        {
            int32 Start=V.Num();
            for(int32 Corner:Face)
            {
                const FVector P(Corner&1?69.:-69.,Corner&2?128.:-66.,Corner&4?244.:-4.);
                V.Add(Center+P);
                XY.Emplace(P.X,P.Y);
                Z.Emplace(P.Z,Seed);
            }
            const FVector Out=FVector::CrossProduct(V[Start+2]-V[Start],V[Start+1]-V[Start]).GetSafeNormal();
            for(int I=0;I<4;++I)N.Add(Out);
            for(int K:{0,1,2,0,2,3})Tri.Add(Start+K);
        }
    }
    auto* MID=UMaterialInstanceDynamic::Create(Source.Get(),Part);
    MID->SetScalarParameterValue(TEXT("Detail"),FluxAir::Mode()==2?1.f:0.f);
    Part->CreateMeshSection(0,V,Tri,N,XY,Z,{},{},{},{},false);
    Part->SetMaterial(0,MID);
    Part->RegisterComponent();
    Yard=Owner;Shader=MID;
}
void FColumns::Blow(FVector P,FVector N,float Force)
{
    if(!Shader.IsValid()||Still)return;
    float Best=0;
    FLinearColor Wind=FLinearColor::Black;
    for(int32 I=0;I<Centers.Num();++I)
    {
        const FVector V=Centers[I]+FVector(0,0,34)-P;
        const float Falloff=FMath::Max(0.f,1.f-float(V.Size())/350.f);
        const float Value=FMath::Clamp(Falloff*Force,0.f,1.f);
        if(Value<=Best)continue;
        Best=Value;
        FVector D=V.GetSafeNormal2D();
        if(D.IsNearlyZero())D=N.GetSafeNormal2D();
        if(D.IsNearlyZero())D=FVector::RightVector;
        Wind=FLinearColor(D.X,D.Y,Phase(I),1);
    }
    if(Best>0&&Best>=.4f*Pulse)
    {
        Pulse=Best;
        Pressure=Wind;
    }
}
void FColumns::Step(float Dt,float Breeze)
{
    auto* M=Shader.Get();
    if(!M)return;
    auto* L=Yard.IsValid()?Yard->GetWorld():nullptr;
    const auto* PC=L?L->GetFirstPlayerController():nullptr;
    const auto* F=PC?Cast<AField>(PC->GetPawn()):nullptr;
    const float Light=F?FluxOutput::Lamp(F->OutputCab.Applied.Flash):1.f;
    const bool Freeze=F&&F->Tune[6]<=.5f;
    const bool Changed=Still!=Freeze||Level!=Light;
    Still=Freeze;Level=Light;
    if(!Still)Time+=Dt;
    if(Still)Pulse=0;
    if(!Changed&&Last>=0&&Time-Last<1./60.-.00001)return;
    const float Delta=Last<0?0.f:float(Time-Last);
    Last=Time;
    M->SetVectorParameterValue(TEXT("ClockWind"),FLinearColor(FMath::Fmod(Time,128.),Breeze,Level,1));
    if(Pulse>0||Pressed)
    {
        const float DX=FMath::Min(.79f,Pulse)*24.f;
        M->SetVectorParameterValue(TEXT("Disturbance"),FLinearColor(DX*Pressure.R,DX*Pressure.G,Pressure.B,1));
        Pressed=Pulse>0;
        Pulse*=FMath::Exp(-Delta*5.4f);
        if(Pulse<.012f)Pulse=0;
    }
}
}
