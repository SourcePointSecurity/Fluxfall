#include "MantleTrim.h"
#include "Attire.h"
#if defined(FLUX_VICTORY_MANTLES)
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace VictoryMantles
{
namespace Detail
{
static FString Name(int32 Id,EPart Part)
{
    return FString::Printf(TEXT("victor_%02d_%s"),Id,ANSI_TO_TCHAR(Mesh(Part)));
}

// Keep this loop and its socket origins aligned with Art/MantleStudio.py.
// Unreal roll is opposite the local X rotation of the authored Blender mesh.
static FTransform Pose(int32 Id,EPart Part,float Time,bool Animate)
{
    const double Phase=Animate?FMath::Fmod(double(Time),8.)*.7853981633974483:0.;
    const double J=Id-1;
    if(Part==EPart::Crown){
        const double Rise=Animate?.42*(1.+FMath::Sin(Phase*2.+.69*J)):0.;
        const double Yaw=Animate?3.1*FMath::Sin(Phase*2.+.62*J):0.;
        return FTransform(FRotator(0.,Yaw,0.),FVector(-.7,0.,26.7+Rise));
    }
    if(Part==EPart::Dial){
        const double Angle=Phase*57.29577951308232*(Id%2?1.:-1.)+12.*FMath::Sin(Phase*5.);
        return FTransform(FRotator(0.,0.,-Angle),FVector(19.94,0.,1.69));
    }
    const double Side=Part==EPart::Port?-1.:1.;
    const double Roll=Animate?Side*((6.+1.3*J)*FMath::Sin(Phase*3.+.93*J)+1.95*FMath::Sin(Phase*6.+.43*J)):0.;
    const double Yaw=Animate?Side*3.2*FMath::Cos(Phase*3.+.84*J):0.;
    return FTransform(FRotator(0.,Yaw,-Roll),FVector(-18.7,Side*14.,15.),FVector(1.,Side,1.));
}
}

void FTrim::Remove(int32 Index)
{
    if(auto* Item=Metal[Index].Get())Item->DestroyComponent();
    Metal[Index].Reset();Lamp[Index].Reset();
}

void FTrim::Hide()
{
    for(int32 I=0;I<Hinges;++I)Remove(I);
    Current=0;
}

bool FTrim::Show(AField& Field,int32 Id,float Time,bool Animate,bool Visible,
    USceneComponent* Head,USceneComponent* Chest,USceneComponent* Belt)
{
    const int32 Next=Safe(Id);
    if(Current!=Next){Hide();Current=Next;}
    if(!Current)return true;
    USceneComponent* Nodes[]={Head,Chest,Chest,Belt};
    static_assert(UE_ARRAY_COUNT(Nodes)==Hinges);
    bool Ready=true;
    for(int32 I=0;I<Hinges;++I){
        auto* Mount=Nodes[I];
        auto* Item=Metal[I].Get();
        if(!Mount){
            if(Item)Remove(I);
            continue;
        }
        const auto Part=EPart(I);
        if(!Item||Item->GetAttachParent()!=Mount){
            Remove(I);
            Item=NewObject<UProceduralMeshComponent>(&Field);
            Item->SetupAttachment(Mount);
            Item->SetCanEverAffectNavigation(false);
            Item->SetGenerateOverlapEvents(false);
            Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->SetCastShadow(false);
            const FString Asset=Detail::Name(Current,Part);
            Lamp[I]=RailArt::Load(Item,Asset,Tone(Spec(Current).Light)*1.19f,0.f,false);
            Metal[I]=Item;
#if !UE_BUILD_SHIPPING
            if(Item->GetNumSections())Item->ComponentTags.Add(FName(*Asset));
#endif
            Item->RegisterComponent();
            if(!Item->GetNumSections()||!Lamp[I].IsValid())
                UE_LOG(LogTemp,Warning,TEXT("Missing mantle trim %s"),*Asset);
        }
        Item->SetRelativeTransform(Detail::Pose(Current,Part,Time,Animate));
        if(Item->IsVisible()!=Visible)Item->SetVisibility(Visible);
        Ready=Ready&&Item->IsRegistered()&&Item->GetNumSections()>0&&Lamp[I].IsValid();
    }
    return Ready;
}

#if !UE_BUILD_SHIPPING
bool FTrim::Inspect(int32 Id,int32 Expected)const
{
    if(Id!=Current)return false;
    int32 Mounted=0;
    for(int32 I=0;I<Hinges;++I){
        const auto* Item=Metal[I].Get();
        if(!Item)continue;
        ++Mounted;
        const auto* Parent=Item->GetAttachParent();
        if(!Parent||!Parent->IsRegistered()||Item->GetOwner()!=Parent->GetOwner()||
            !Item->IsVisible()||!Item->IsRegistered()||!Item->GetNumSections()||
            !Item->GetMaterial(0)||!Lamp[I].IsValid()||Item->GetComponentTransform().ContainsNaN()||
            Item->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Item->Bounds.SphereRadius<=0.||
            !Item->ComponentHasTag(FName(*Detail::Name(Id,EPart(I)))))return false;
    }
    return Mounted==Expected;
}
FQuat FTrim::Rotation()const
{
    const auto* Item=Metal[int32(EPart::Dial)].Get();
    return Item?Item->GetRelativeTransform().GetRotation():FQuat::Identity;
}
#endif
}
#endif
