#include "PrismHardware.h"
#include "Field.h"
#include "Finish.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace PrismHardware
{
static constexpr FSeat Layout[]={
#include "PrismSeats.inl"
};
static_assert(UE_ARRAY_COUNT(Layout)==62);
const FSeat* Find(int32 Receiver)
{
    return Receiver>=0&&Receiver<int32(UE_ARRAY_COUNT(Layout))?Layout+Receiver:nullptr;
}
int32 Resolve(int32 Family)
{
    if(Family==0||Family==1)return Enamel::HeroReady(Family)?Family:39+Family;
    if(Family>=2&&Family<=4)return Enamel::ServiceReady(Family)?Family:39+Family;
    // The Highwater parts have the same rail and side flanges as Afterstorm.
    Family=Highwater::Socket(Family);
    if(Family>=39&&Family<=56)return Family+5;
    return Family>=0&&Family<39?Family:INDEX_NONE;
}
FTransform FSeat::Local(bool Coupler,bool Shoe)const
{
    if(!Shoe)
    {
        const FVector Pivot=Coupler?FVector(SideX,SideY,SideZ):FVector(RailX,0,Axis);
        return FTransform(FQuat::Identity,Pivot,FVector(Coupler?Scale:Optical));
    }
    if(Coupler)
    {
        const double End=Flank+.31;
        return FTransform(FRotator(0,0,-90),FVector(SideX,.5*(End+SideY),SideZ),FVector(3.64*Scale,1.87*Scale,End-SideY+.04));
    }
    const double Base=Top-.32,Foot=Axis-2.9*Optical;
    return FTransform(FQuat::Identity,FVector(RailX,0,(Foot+Base)*.5),FVector(2.7*Optical,2.06*Optical,Foot-Base+.04));
}
static FLinearColor RGB(unsigned V)
{
    return FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
}
void FModule::Material(int32 Id,bool Mastered,float Power)
{
    if(Part!=Id||!Part)return;
    if(Mastered!=Gold&&Edge.IsValid())
    {
        Gold=Mastered;
        Edge->SetVectorParameterValue(TEXT("Color"),RGB(Gold?0xffcf67:0xb7a074));
    }
    if(FMath::Abs(Light-Power)>.06f&&Beacon.IsValid())
    {
        Light=Power;
        Beacon->SetVectorParameterValue(TEXT("Color"),RGB(Prism::Tint(Part))*Power);
    }
}
}
void FPrismHardware::Setup(AField& F,UProceduralMeshComponent* Moving){Slide=Moving;}
void FPrismHardware::Equip(AField& F)
{
    Receiver=PrismHardware::Resolve(F.P->Gun().Model);
    Update(F,0,F.P->Equipped);
    Update(F,PrismHardware::Twin,F.GlassView.Paired()?F.P->Equipped:INDEX_NONE);
    Move(F);
}
void FPrismHardware::Inspect(AField& F,int32 Id)
{
    Update(F,PrismHardware::Bench,Id);
    Pose(F,PrismHardware::Bench,true);
}
void FPrismHardware::Exit(AField& F)
{
    Pose(F,PrismHardware::Bench,false);
    Move(F);
}
void FPrismHardware::Update(AField& F,int32 Group,int32 Id)
{
    using namespace PrismHardware;
    const FSeat* Site=Id>=0&&Id<F.P->GunCount()?Find(Resolve(F.P->Gun(Id).Model)):nullptr;
    for(int32 I=0;I<SlotCount;++I)
    {
        const int32 J=Group+I*2;
        auto& Module=Modules[J/2];
        const int32 Part=Site?F.P->PrismPart(Id,I):0;
        auto* Piece=F.Fittings[J].Get();
        auto* Support=F.Fittings[J+1].Get();
        if(Part!=Module.Part)Module.Change(Piece,Part);
        if(Part&&Site)
        {
            if(!Support->GetNumSections())FluxLoadMesh(Support,TEXT("prism_shoe"));
            Module.Piece=Site->Local(I!=0,false);
            Module.Mount=Site->Local(I!=0,true);
            Module.Material(Part,F.P->PrismGold(Part),2.35f);
        }
        else
        {
            Piece->SetVisibility(false);
            Support->SetVisibility(false);
        }
    }
}
void FPrismHardware::Pose(AField& F,int32 Group,bool Visible)
{
    using namespace PrismHardware;
    const FSeat* Site=Find(Receiver);
    for(int32 I=0;I<SlotCount;++I)
    {
        const int32 J=Group+I*2;
        auto& Module=Modules[J/2];
        auto* Piece=F.Fittings[J].Get();
        auto* Support=F.Fittings[J+1].Get();
        const bool On=Visible&&Module.Part&&Piece->GetNumSections()&&Support->GetNumSections();
        if(Piece->IsVisible()!=On)Piece->SetVisibility(On);
        if(Support->IsVisible()!=On)Support->SetVisibility(On);
        if(!On)continue;
        FTransform A=Module.Piece,B=Module.Mount;
        if(Group==Twin)
        {
            // The mirrored slide and frame have independent clocks. Use the
            // live parent poses to follow recoil, cast stow and magazine tilt.
            const FTransform& Base=F.VectorParts[I?0:1]->GetRelativeTransform();
            A.SetLocation(Base.TransformPosition(A.GetLocation()));
            B.SetLocation(Base.TransformPosition(B.GetLocation()));
            A.SetRotation(Base.GetRotation());
            FQuat Mirror=B.GetRotation();
            Mirror.X=-Mirror.X;Mirror.Z=-Mirror.Z;
            B.SetRotation(Base.GetRotation()*Mirror);
            A.SetScale3D(A.GetScale3D()*FVector(1,-1,1));
            B.SetScale3D(B.GetScale3D()*FVector(1,-1,1));
        }
        else if(!I&&!Group&&Site&&Site->Traveling&&Slide.IsValid())
        {
            A.AddToTranslation(Slide->GetRelativeLocation());
            B.AddToTranslation(Slide->GetRelativeLocation());
        }
        if(!A.Equals(Piece->GetRelativeTransform(),.0001))Piece->SetRelativeTransform(A);
        if(!B.Equals(Support->GetRelativeTransform(),.0001))Support->SetRelativeTransform(B);
        if(Group==Bench)continue;
        const float Active=I?FMath::Clamp((F.Prism.PulseUntil-F.Age)/.48f,0.f,1.f):(F.Prism.Shot.RailReady?1.f:0.f);
        Module.Material(Module.Part,F.P->PrismGold(Module.Part),2.35f+Active*(I?4.2f:1.1f));
    }
}
void FPrismHardware::Move(AField& F)
{
    if(!F.P||F.Fittings.Num()!=PrismHardware::Count)return;
    const bool Up=F.Weapon->IsVisible()&&F.StyleView<0;
    Pose(F,0,Up);
    const bool Both=Up&&F.GlassView.Paired()&&F.VectorParts[0]->IsVisible();
    Pose(F,PrismHardware::Twin,Both);
}

