#include "ZenithHarness.h"
#include "ZenithLinkage.h"
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ZenithHarness
{
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Part[3];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[3];
    ZenithLinkage::FState Motion;
    int32 Kind=0;
    int32 ColorCode=INDEX_NONE;
};

void Release(FHostile& B)
{
    if(!B.Harness)return;
    for(auto& Piece:B.Harness->Part)
        if(auto* Mesh=Piece.Get())Mesh->DestroyComponent();
    B.Harness.Reset();
}

void Pose(FHostile& B,float Dt,float Open,float Cracked)
{
    if(!B.Harness)return;
    auto& R=*B.Harness;
    auto& S=R.Motion;
    S.Advance(R.Kind,Dt,Open,Cracked);
    const int32 Next=64*S.Signal+S.Brightness;
    if(Next!=R.ColorCode)
    {
        static const FColor Role[]={FColor(255,179,49),FColor(185,119,255),FColor(55,255,226)};
        const FColor Hue=S.Signal==1?FColor(243,255,219):S.Signal==2?FColor(255,107,53):Role[R.Kind];
        const FLinearColor Light=FLinearColor::FromSRGBColor(Hue)*(S.Brightness/6.f);
        for(auto& L:R.Lamp)
            if(auto* MID=L.Get())MID->SetVectorParameterValue(TEXT("Color"),Light);
        R.ColorCode=Next;
    }
    for(int I=0;I<2;++I)
    {
        const auto& P=S.Blade[I];
        if(auto* Mesh=R.Part[I+1].Get())
            Mesh->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(P.Pitch,P.Yaw,P.Roll));
    }
}

bool Bind(AField&,FHostile& B,int32 Kind)
{
    Release(B);
    static constexpr int32 Host[]={2,9,19};
    if(Kind<0||Kind>=3||Host[Kind]!=B.Type||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    // Every quality tier reuses torso component 4. The classic actor already
    // places its root at the equivalent 85 cm waist height.
    USceneComponent* Base=B.Actor->GetRootComponent();
    if(B.Sight.Tier!=INDEX_NONE&&IsValid(B.Sight.Part[4]))Base=B.Sight.Part[4];
    static const TCHAR* const Family[]={TEXT("orbit"),TEXT("relay"),TEXT("thurible")};
    static const TCHAR* const Pieces[]={TEXT("pack"),TEXT("port"),TEXT("star")};
    B.Harness=MakeShared<FRig>();
    B.Harness->Kind=Kind;
    for(int I=0;I<3;++I)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
        B.Harness->Part[I]=Mesh;
        Mesh->SetupAttachment(Base);
        const FString Asset=FString::Printf(TEXT("zenith_%s_%s"),Family[Kind],Pieces[I]);
        auto* Lamp=RailArt::Load(Mesh,Asset,FLinearColor::White,0.f,true);
        if(!Lamp||!Mesh->GetNumSections())
        {
            Release(B);
            return false;
        }
        B.Harness->Lamp[I]=Lamp;
        Mesh->SetCastShadow(false);
        Mesh->RegisterComponent();
    }
    Pose(B,0,0,0);
    return true;
}
}
