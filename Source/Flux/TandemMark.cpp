#include "TandemMark.h"
#include "TandemGears.h"
#include "Field.h"
#include "Carillon.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace TandemMark
{
using Rig=FFluxHandRig;
#if !UE_BUILD_SHIPPING
UProceduralMeshComponent* FDisplay::Part(int32 Id)const
{
    return Id==0||Id==1?Plates[Id].Get():nullptr;
}
#endif
void FDisplay::Fit(AField& F,int32 Choice)
{
    static const TCHAR* const Names[][2]={
        {TEXT("raidmark_nacre_base"),TEXT("raidmark_nacre_dial")},
        {TEXT("raidmark_anvil_base"),TEXT("raidmark_anvil_dial")},
        {TEXT("raidmark_weaver_base"),TEXT("raidmark_weaver_dial")},
        {TEXT("raidmark_nacre_base_aureate"),TEXT("raidmark_nacre_dial_aureate")},
        {TEXT("raidmark_anvil_base_aureate"),TEXT("raidmark_anvil_dial_aureate")},
        {TEXT("raidmark_weaver_base_aureate"),TEXT("raidmark_weaver_dial_aureate")}
    };
    Variant=Choice;
    Loaded=false;
    Bright=INDEX_NONE;
    if(Choice<0||Choice>=int32(UE_ARRAY_COUNT(Names)))return;
    auto* Sleeve=F.HandParts[Rig::LeftSleeve].Get();
    bool Complete=true;
    for(int32 I=0;I<2;++I)
    {
        auto* Parent=I==0?Sleeve:Plates[0].Get();
        auto* Mesh=Plates[I].Get();
        if(!Mesh)
        {
            Mesh=NewObject<UProceduralMeshComponent>(&F);
            Mesh->SetupAttachment(Parent);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCastShadow(false);
            Mesh->SetReceivesDecals(false);
            Mesh->SetVisibility(false);
            if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
                Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            Mesh->RegisterComponent();
            Plates[I]=Mesh;
        }
        Mesh->SetVisibility(false);
        Mesh->ClearAllMeshSections();
        Lamps[I]=Carillon::Load(Mesh,Names[Choice][I]);
        Complete&=Mesh->GetNumSections()>0&&Lamps[I].IsValid()&&Mesh->GetAttachParent()==Parent;
    }
    Loaded=Complete;
}
void FDisplay::Restore(const AField& F,bool Show)const
{
    const bool On=Show&&Exposed&&Loaded&&F.P&&Variant==Key(*F.P)&&!F.Dead&&F.StyleView<0&&
        F.Aim<.05f&&F.Weapon->IsVisible()&&F.HandParts[Rig::LeftSleeve]->IsVisible()&&
        Plates[0].IsValid()&&Plates[1].IsValid();
    for(const auto& Weak:Plates)
        if(auto* PartMesh=Weak.Get();PartMesh&&PartMesh->IsVisible()!=On)PartMesh->SetVisibility(On);
}
void FDisplay::Pose(AField& F,int32 Model,int32 Hand,float Reload,float Spell,float Inspect)
{
    const int32 Choice=F.P?Key(*F.P):INDEX_NONE;
    if(Choice==INDEX_NONE&&Variant==INDEX_NONE&&!Plates[0].IsValid())return;
    if(Choice!=Variant)Fit(F,Choice);
    Exposed=false;
    if(Loaded&&F.Aim<.05f&&!F.Dead&&F.Swap<=0&&Inspect<=0&&F.StyleView<0&&
       F.Weapon->IsVisible()&&Plates[0].IsValid()&&Plates[1].IsValid())
    {
        auto* Sleeve=F.HandParts[Rig::LeftSleeve].Get();
        const FTransform& Arm=Sleeve->GetRelativeTransform();
        const FVector Pin(-3.6,-1.76,7.95);
        const FVector Local=Arm.TransformPosition(Pin);
        const FVector Eye=F.Weapon->GetRelativeTransform().TransformPosition(Local);
        const bool Gesture=Hand>=Rig::CastOpen&&Hand<=Rig::Point;
        const bool Feed=Hand==Rig::Load||Hand==Rig::Box;
        const bool Supported=Hand==Rig::Vertical||Hand==Rig::Cradle;
        // Pair grips tuck below the pistol. Courier and Diadem roll a cassette
        // directly beneath the cuff. Skipper flares over the support hand.
        // The reflected Duet gets the mark only on its free, fully open hand.
        const bool Solo=Model!=35;
        const bool Route=(Gesture&&(Solo||(Spell>=.14f&&Spell<=.28f)))||
            (Solo&&((Feed&&Model!=1&&Model!=38)||(Supported&&Model!=29)));
        Exposed=Route&&Safe(Eye.X,Eye.Y,Eye.Z);
        if(Exposed)
        {
            // Only the attachment location follows the arm stretch. Undo the
            // inherited axis scale for the watch itself to preserve roundness.
            const double S=FMath::Max(.01,Arm.GetScale3D().X);
            Plates[0]->SetRelativeTransform(FTransform(FRotator(18,0,24),Pin,FVector(1./S,1,1)));
            const FMotion Motion=Sample(Variant,F.Clock,Reload,Spell);
            Plates[1]->SetRelativeLocationAndRotation(FVector(0,0,Motion.Lift),FRotator(0,Motion.Yaw,0));
            if(Bright!=Motion.Glow)
            {
                Bright=Motion.Glow;
                static const FLinearColor Tint[]={
                    FLinearColor(.10f,.93f,.91f),FLinearColor(1.f,.19f,.025f),
                    FLinearColor(.60f,.25f,1.f),FLinearColor(1.f,.86f,.38f)};
                const FLinearColor Hue=Tint[FMath::Min(Choice,3)];
                for(int32 I=0;I<2;++I)
                    if(auto* Lamp=Lamps[I].Get())Lamp->SetVectorParameterValue(TEXT("Color"),Hue*(Bright*(I?.165f:.125f)));
            }
        }
    }
    Restore(F,true);
}
}
