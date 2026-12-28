#include "Cartouche.h"
#include "CartoucheSeat.h"
#include "RailArt.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Cartouche
{
bool Disabled(bool ExpeditionSummit)
{
    const auto* Line=FCommandLine::Get();
    return FParse::Param(Line,TEXT("ClassicCartouche"))||FParse::Param(Line,TEXT("BasicRailArt"))||
        (!ExpeditionSummit&&FParse::Param(Line,TEXT("ClassicSanctums")));
}
void Fit(AActor* Owner,int32 Collection,const TArray<FTransform>& Steel,const TArray<FTransform>& Hull)
{
    static const TCHAR* const Keys[]={TEXT("spire"),TEXT("bore"),TEXT("locks"),TEXT("nacre"),TEXT("dynamo"),TEXT("weaver")};
    const bool Summit=Collection>=3;
    if(!IsValid(Owner)||!Owner->GetRootComponent()||Collection<0||Collection>=6||Disabled(Summit))return;
    TArray<FTransform> Shields,Feet;
    for(const auto* Source:{&Steel,&Hull})
    for(const FTransform& Host:*Source)
    {
        const FVector P=Host.GetLocation(),S=Host.GetScale3D()*100.;
        if(Host.GetRotation().GetUpVector().Z<.99999)continue;
        const FSeat Fitment=Seat(Summit,P.X,P.Y,P.Z,S.X,S.Y,S.Z);
        if(Fitment.Kind==ESeat::Skip)continue;
        const bool Boot=Fitment.Kind==ESeat::Foot;
        if(Boot&&Source!=&Steel)continue;
        auto& Instances=Boot?Feet:Shields;
        if(Instances.Num()>=(Boot?10:16))continue;
        Instances.Emplace(Host.GetRotation(),FVector(P.X,P.Y,P.Z-.5*S.Z),FVector(Fitment.X,Fitment.Y,Fitment.Z));
    }
    auto Batch=[&](const TCHAR* Part,const TArray<FTransform>& Instances)
    {
        if(Instances.IsEmpty())return;
        const FString Name=FString::Printf(TEXT("cartouche_%s_%s"),Keys[Collection],Part);
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());
        // Fail closed if the vertex material is absent. Never fall back to a draw per colour.
        if(!RailArt::Batch(C,Name,FLinearColor::White,0.f,Instances)||C->GetNumSections()!=1)
        {
            C->DestroyComponent();
            return;
        }
        C->ComponentTags.Add(TEXT("FluxCartouche"));
        C->ComponentTags.Add(FName(*Name));
        C->RegisterComponent();
    };
    Batch(TEXT("shield"),Shields);
    Batch(TEXT("boot"),Feet);
}
}
