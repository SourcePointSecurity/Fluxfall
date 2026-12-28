#include "Heirloom.h"
#include "HeirloomMotion.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace Heirloom
{
namespace
{
const FLinearColor Violet(.66f,.19f,1.f),Jade(.09f,1.f,.85f);
void Tier(FBoxRig& R,bool Detail)
{
    if(R.Detail==Detail)return;
    R.Detail=Detail;
    if(auto* Shell=R.Shell.Get())
        for(int32 I=0;I<Shell->GetNumSections();++I)Shell->SetMeshSectionVisible(I,!Detail);
    for(int I=0;I<Seed;++I)if(auto* M=R.Part[I].Get())M->SetVisibility(Detail);
}
void Apply(FBoxRig& R)
{
    const bool Taken=R.Elapsed>=0;
    const auto P=HeirloomMotion::Solve(Taken?R.AtTouch:R.Approach,R.Elapsed);
    if(auto* M=R.Part[Lid].Get())M->SetRelativeRotation(FRotator(P.Pitch,0,0));
    for(int I=0;I<2;++I)
        if(auto* M=R.Part[Left+I].Get())M->SetRelativeRotation(FRotator(P.Lock[I],0,0));
    if(auto* M=R.Part[Rose].Get())
        M->SetRelativeLocationAndRotation(FVector(29,0,15+P.Spring),FRotator(0,P.Rose,0));
    if(Taken)
    {
        if(auto* M=R.Part[Seed].Get())
        {
            const bool Show=P.SeedSize>.015f;
            if(Show!=M->IsVisible())M->SetVisibility(Show);
            if(Show)M->SetRelativeTransform(FTransform(FRotator(0,P.Spin,0),FVector(7,0,P.SeedZ),FVector(P.SeedSize)));
        }
        if(auto* Glow=R.Glow.Get())Glow->SetIntensity(2950.f*P.Bloom);
        if(P.Scale<1)if(auto* A=R.Owner.Get())A->SetActorScale3D(FVector(1.5*P.Scale));
    }
    for(int Index:{Case,Lid,Rose,Seed})
        if(auto* Lamp=R.Lamp[Index].Get())
            Lamp->SetVectorParameterValue(TEXT("Color"),(Taken?R.Tint:Index==Rose?Jade:Violet)*P.Bloom);
}
}

bool FDisplay::Assemble(AActor* Owner,UProceduralMeshComponent* Root,UStaticMeshComponent* Beacon,UPointLightComponent* Glow)
{
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicChest"));
    if(Legacy||Chests.Num()>=8||!Owner||!Root||!Beacon||!Glow)return false;
    using namespace HeirloomMotion;
    static const TCHAR* const Names[]={TEXT("heirloom_case"),TEXT("heirloom_lid"),TEXT("heirloom_clasp"),
        TEXT("heirloom_clasp"),TEXT("heirloom_rose"),TEXT("heirloom_seed")};
    FBoxRig R;
    R.Owner=Owner;R.Shell=Root;R.Glow=Glow;R.Beacon=Beacon;
    const FVector Anchors[]={FVector::ZeroVector,FVector(HingeX,0,HingeZ),
        FVector(CatchX,-CatchY,CatchZ),FVector(CatchX,CatchY,CatchZ),FVector(29,0,15),FVector(7,0,34)};
    bool Good=RailArt::Load(Root,TEXT("heirloom_far"),Violet,0,false)!=nullptr;
    for(int32 I=0;I<PartCount&&Good;++I)
    {
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        R.Part[I]=M;
        M->SetupAttachment(I==Rose?R.Part[Lid].Get():Root);
        M->SetRelativeLocation(Anchors[I]);
        R.Lamp[I]=RailArt::Load(M,Names[I],I==Rose?Jade:Violet,0,I==Case||I==Lid);
        M->SetVisibility(false);
        Good=M->GetNumSections()>0&&(I==Left||I==Right||R.Lamp[I].IsValid());
    }
    if(!Good)
    {
        for(int I=PartCount-1;I>=0;--I)if(auto* M=R.Part[I].Get())M->DestroyComponent();
        Root->ClearAllMeshSections();
        Root->EmptyOverrideMaterials();
        Root->SetCastShadow(true);
        return false;
    }
    Root->RegisterComponent();
    for(auto& Part:R.Part)Part->RegisterComponent();
    Chests.Add(MoveTemp(R));
    return true;
}

void FDisplay::Reset()
{
    // AField::Sector owns unopened supplies. Detached displays have already
    // been removed from Supplies and must be released separately.
    for(auto& R:Chests)if(R.Elapsed>=0)if(auto* A=R.Owner.Get())A->Destroy();
    Chests.Reset();
    Quiet=DropQuiet=0;
}

void FDisplay::Collect(AField& F,AActor* Owner,int32 Gun)
{
    auto* R=Chests.FindByPredicate([Owner](const FBoxRig& Box){return Box.Owner.Get()==Owner;});
    if(!R){if(IsValid(Owner))Owner->Destroy();return;}
    if(R->Elapsed>=0)return;
    const bool Valid=F.P&&Gun>=0&&Gun<F.P->GunCount();
    const int Quality=Valid?F.P->Rarity(Gun):0;
    R->Tint=Valid?F.P->LootColor(Gun):Violet;
    R->Elapsed=0;R->AtTouch=R->Approach;
    Owner->SetLifeSpan(HeirloomMotion::Lifetime+.45f);
    Tier(*R,true);
    if(auto* Pole=R->Beacon.Get())Pole->SetVisibility(false);
    if(auto* Glow=R->Glow.Get())Glow->SetLightColor(R->Tint);
    Apply(*R);
    if(DropQuiet<=0)
    {
        const auto At=Owner->GetActorLocation()+FVector(0,0,57);
        FluxWorldSound(F.GetWorld(),397,At,.34f,1700.f);
        const int Layer=HeirloomMotion::Layer(Quality);
        if(Layer)FluxWorldSound(F.GetWorld(),Layer,At,.23f,1700.f);
        DropQuiet=.34f;
    }
}

void FDisplay::Step(AField& F,float Dt)
{
    if(Chests.IsEmpty())return;
    const FVector Player=F.GetActorLocation();
    Quiet-=Dt;DropQuiet-=Dt;
    for(int32 I=Chests.Num()-1;I>=0;--I)
    {
        auto& R=Chests[I];
        auto* A=R.Owner.Get();
        if(!A){Chests.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
        if(R.Elapsed>=0)
        {
            R.Elapsed+=Dt;
            if(R.Elapsed>=HeirloomMotion::Lifetime)
            {
                A->Destroy();Chests.RemoveAtSwap(I,1,EAllowShrinking::No);
            }
            else Apply(R);
            continue;
        }
        const FVector ToViewer=Player-A->GetActorLocation();
        const float Range=float(ToViewer.Size2D());
        Tier(R,Range<(R.Detail?1840.f:1510.f));
        if(!R.Detail&&R.Approach<=0)continue;
        const bool Nearby=F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&FMath::Abs(ToViewer.Z)<187;
        if(Nearby&&!R.Oriented&&Range<1400)
        {
            if(Range>1)A->SetActorRotation(FRotator(0,ToViewer.Rotation().Yaw,0));
            R.Oriented=true;
        }
        if(Nearby&&!R.Chimed&&Range<HeirloomMotion::Alert)
        {
            R.Chimed=true;
            const FVector At=A->GetActorLocation()+FVector(0,0,57);
            if(Quiet<=0&&Range>=155&&!F.GetWorld()->LineTraceTestByChannel(At,F.GetPawnViewLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
            {
                FluxWorldSound(F.GetWorld(),396,At,.48f,1700.f);
                Quiet=1.1f;
            }
        }
        const float Goal=Nearby?HeirloomMotion::Nearness(Range):0.f;
        const float Prev=R.Approach;
        R.Approach=FMath::FInterpConstantTo(Prev,Goal,Dt,5.6f);
        if(Prev!=R.Approach)Apply(R);
    }
}
}
