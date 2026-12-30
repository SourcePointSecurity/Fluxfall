#include "Argent.h"
#include "Wardrobe.h"
#include "Field.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace Argent
{
using Rig=FFluxHandRig;
static const TCHAR* const Extras[]={TEXT("distal"),TEXT("distal"),TEXT("shuttle"),TEXT("cast_flex"),TEXT("cup_flex"),TEXT("point_flex")};
static_assert(UE_ARRAY_COUNT(Extras)==Links);

UProceduralMeshComponent* Parent(AField& F,int32 Link)
{
    if(Link==Reflected)return F.VectorParts[3].Get();
    if(Link==Distal)return F.HandParts[Rig::Trigger].Get();
    if(Link==Shuttle)return F.HandParts[Rig::LeftSleeve].Get();
    return F.HandParts[int32(Rig::CastOpen)+Link-int32(Fan)].Get();
}

FString File(int32 Style,const TCHAR* Part)
{
    return FString(Style==0?TEXT("argent_g_"):Style==1?TEXT("argent_m_"):TEXT("argent_a_"))+Part;
}

bool Complete(int32 Style)
{
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicArgent"));
    if(Style<0||Style>2||Legacy)return false;
    static int32 Cached[3]={};
    if(!Cached[Style])
    {
        Cached[Style]=1;
        for(int32 I=0;I<int32(Rig::Capacity)+int32(Links);++I)
        {
            const auto* S=I<Rig::Capacity?Rig::Asset(I):Extras[I-Rig::Capacity];
            const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(File(Style,S)+TEXT(".tri"));
            const int64 Bytes=IFileManager::Get().FileSize(*Path);
            if(Bytes<=64||Bytes>2097152){Cached[Style]=-1;break;}
        }
    }
    return Cached[Style]==1;
}

bool Mount(AField& F,int32 Style)
{
    if(F.ArgentParts.Num()!=Links)return false;
    bool Good=true;
    for(int32 I=0;I<Links;++I)
    {
        auto* Part=F.ArgentParts[I].Get();
        Part->SetVisibility(false);
        if(Style<0){Part->ClearAllMeshSections();continue;}
        FluxLoadGlove(Part,*File(Style,Extras[I]),F.Hands);
        Good&=Part->GetNumSections()>0;
        Part->SetRelativeLocation(I<Shuttle?FVector(3.02,-2.54,2.74):
            I==Shuttle?FVector(-22.24,0,6.62):FVector(7,.55,.23));
    }
    return Good;
}

void Visible(AField& F,bool Enabled,bool Paired,int32 Active)
{
    for(int32 I=0;I<F.ArgentParts.Num();++I)
    {
        const bool Show=Enabled&&F.Weapon->IsVisible()&&
            (I==Distal||I==Shuttle||(I==Reflected&&Paired&&Active==Rig::Pair)||(I>=Fan&&Active==int32(Rig::CastOpen)+I-int32(Fan)));
        auto* Part=F.ArgentParts[I].Get();
        if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
    }
}

void Drive(AField& F,int32 Active,float Finger,float Gesture,float Charge)
{
    const bool Paired=F.GlassView.Paired();
    Visible(F,true,Paired,Active);
    if(F.ArgentParts.Num()!=Links)return;
    F.ArgentParts[Distal]->SetRelativeRotation(FRotator(0,-5.f*Finger,0));
    if(Paired)F.ArgentParts[Reflected]->SetRelativeRotation(FRotator(0,-5.f*F.GlassView.ArgentPull(),0));
    F.ArgentParts[Shuttle]->SetRelativeLocation(FVector(-22.24+2.04*Charge,0,6.62));
    if(Active>=Rig::CastOpen&&Active<=Rig::Point)
        F.ArgentParts[Fan+Active-Rig::CastOpen]->SetRelativeRotation(FRotator(0,7.f*Gesture,0));
}

UMaterialInstanceDynamic* Surface(UProceduralMeshComponent* Mesh,FColor Color,
    const TArray<FVector>& Normals,TArray<FProcMeshTangent>& Basis)
{
    const bool Fabric=Color==FColor(60,67,77)||Color==FColor(41,85,116)||
        Color==FColor(70,40,83)||Color==FColor(177,145,110);
    const bool Rubber=Color==FColor(18,22,36);
    const bool Steel=Color==FColor(135,153,163)||Color==FColor(119,125,130)||Color==FColor(234,184,95);
    FLinearColor GloveColor;
    auto* MID=FluxWardrobe::Glove(Mesh,Color,Fabric,Rubber,Steel,GloveColor);
    if(!MID){
        static TWeakObjectPtr<UMaterialInterface> Cached;
        static bool Missing=false;
        if(Missing)return nullptr;
        if(!Cached.IsValid())Cached=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Argent.M_Argent"),nullptr,LOAD_NoWarn);
        if(!Cached.IsValid()){Missing=true;return nullptr;}
        MID=UMaterialInstanceDynamic::Create(Cached.Get(),Mesh);
        if(!MID)return nullptr;
        MID->SetVectorParameterValue(TEXT("Color"),GloveColor);
        MID->SetScalarParameterValue(TEXT("Weave"),Fabric?1.f:0.f);
        MID->SetScalarParameterValue(TEXT("Strength"),Fabric?1.18f:Rubber?.76f:.53f);
        MID->SetScalarParameterValue(TEXT("Roughness"),Fabric?.74f:Rubber?.58f:Steel?.29f:.39f);
        MID->SetScalarParameterValue(TEXT("Metal"),Fabric||Rubber?.015f:Steel?.81f:.22f);
    }
    Basis.Reset(Normals.Num());
    for(const auto& N:Normals)
    {
        // Match Shape's dominant-axis UV0, including handedness at the underside.
        const FVector A=N.GetAbs();
        const bool Top=A.Z>FMath::Max(A.X,A.Y);
        const bool Side=!Top&&A.X>A.Y;
        const FVector V=Top?FVector::RightVector:FVector::UpVector;
        const FVector U=Side?FVector::RightVector:FVector::ForwardVector;
        const FVector X=(V^N).GetSafeNormal();
        const bool Flip=(X|U)<0;
        Basis.Emplace(Flip?-X:X,Flip);
    }
    return MID;
}
}
