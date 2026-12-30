#include "SkyPet.h"
#include "SkyPetMotion.h"
#include "EscortRig.h"
#include "EscortMetal.h"
#include "Field.h"
#include "PetLaw.h"
#include "PetReplyPose.h"
#include "BondPose.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SkyPet
{
    namespace Motion=SkyPetMotion;
    static_assert(Motion::Nori==FieldPet::Nori&&Motion::Cirrus==FieldPet::Cirrus);
    static_assert(Motion::Fin==FieldPet::Fin&&Motion::Lux==FieldPet::Lux);

    struct FRig
    {
        int32 Id=0;
        TWeakObjectPtr<AActor> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Parts[Motion::Capacity];
        TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[2];
        FLinearColor Hue[2];
        float Gain[2]={-1.f,-1.f};
        bool Low=false;
    };

    static FVector Point(Motion::V V){return FVector(V.X,V.Y,V.Z);}
    static FTransform Local(const Motion::FJoint& J)
    {
        return FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),Point(J.At),FVector(J.SX,J.SY,J.SZ));
    }

    // Shared across both detail levels. The eyes and the action lights
    // have separate responses, with no periodic flashing or local lights.
    static void Shine(FRig& Rig,int32 Index,float Gain)
    {
        if(FMath::Abs(Gain-Rig.Gain[Index])<.006f)return;
        if(auto* Material=Rig.Lamps[Index].Get())
        {
            Rig.Gain[Index]=Gain;
            Material->SetVectorParameterValue(TEXT("Color"),Rig.Hue[Index]*Gain);
        }
    }

    TSharedPtr<FRig> Bind(AField& F,AActor& Owner,int32 Id)
    {
        auto* Base=Owner.GetRootComponent();
        if(!Motion::Count(Id)||!IsValid(Base)||!IsValid(&Owner)||!Owner.GetWorld())return {};
        auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
        if(!Signal)return {};
        auto Rig=MakeShared<FRig>();
        Rig->Owner=&Owner;
        Rig->Id=Id;
        const bool Swimmer=Id==Motion::Nori;
        const int32 Tier=Motion::Finish(F.P?FieldPet::Level(FieldPet::XP(*F.P,Id)):1);
        const FString Prefix=Id==Motion::Fin?TEXT("partner_fin_"):Id==Motion::Lux?TEXT("partner_lux_"):
            Swimmer?TEXT("skypet_nori_"):TEXT("skypet_cirrus_");
        Rig->Hue[0]=FLinearColor::FromSRGBColor(Id==Motion::Fin?FColor(162,255,244):
            Id==Motion::Lux?FColor(242,255,192):Swimmer?FColor(51,189,202):FColor(251,177,76))*1.52f;
        Rig->Hue[1]=FLinearColor::FromSRGBColor(Id==Motion::Fin?FColor(70,212,255):
            Id==Motion::Lux?FColor(250,155,254):Swimmer?FColor(131,239,224):FColor(98,229,252))*1.43f;
        for(auto& Lamp:Rig->Lamps)
        {
            Lamp=UMaterialInstanceDynamic::Create(Signal,&Owner);
            if(!Lamp.IsValid()){Release(*Rig);return {};}
        }
        FEscortPose AtRest;
        AtRest.Flash=0;
        const auto Frame=Motion::Solve(Id,AtRest,0,0);
        Shine(*Rig,0,Frame.Eyes);
        Shine(*Rig,1,Frame.Signal);

        // Build the complete hierarchy under the existing moving root.
        // Partial binds release only these parts, leaving the owner alone.
        for(int32 I=0;I<Motion::Count(Id);++I)
        {
            const auto& B=Motion::Bone(Id,I);
            auto* Part=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient);
            Rig->Parts[I]=Part;
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetupAttachment(B.Parent<0?Base:Rig->Parts[B.Parent].Get());
            Part->SetRelativeTransform(Local(Frame.J[I]));
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);
            Part->SetReceivesDecals(false);
            Part->SetVisibleInRayTracing(false);
            auto* Lamp=B.Lamp<0?nullptr:Rig->Lamps[B.Lamp].Get();
            if(!EscortMetal::Pair(*Part,Prefix+UTF8_TO_TCHAR(B.Name),Tier,Lamp)||
                Part->GetNumSections()!=(Lamp?4:2))
            {
                Release(*Rig);
                return {};
            }
        }
        for(int32 I=0;I<Motion::Count(Id);++I)
        {
            auto* Part=Rig->Parts[I].Get();
            if(!Part){Release(*Rig);return {};}
            Part->RegisterComponent();
            if(!Part->IsRegistered()){Release(*Rig);return {};}
        }
        return Rig;
    }

    void Pose(FRig& Rig,const FEscortPose& P)
    {
        const AActor* Owner=Rig.Owner.Get();
        if(!Owner)return;
        const FRotator Attitude=Owner->GetActorRotation();
        auto Frame=Motion::Solve(Rig.Id,P,float(Attitude.Pitch),float(Attitude.Roll));
        FieldPet::FReplyPose::Sample(P.LinkLeft,P.AnswerLeft,P.Flash,P.Reduced).Sky(Rig.Id,Frame);
        FieldPet::FBondPose::Sample(P).Sky(Rig.Id,Frame);
        for(int32 I=0;I<Motion::Count(Rig.Id);++I)
        {
            if(auto* Part=Rig.Parts[I].Get())
            {
                if(P.Low!=Rig.Low)EscortMetal::Detail(*Part,P.Low);
                Part->SetRelativeTransform(Local(Frame.J[I]));
            }
        }
        Rig.Low=P.Low;
        Shine(Rig,0,Frame.Eyes);
        Shine(Rig,1,Frame.Signal);
    }

    FVector Muzzle(const FRig& Rig)
    {
        if(const auto* Head=Rig.Parts[1].Get())
            return Head->GetComponentTransform().TransformPosition(Point(Motion::Port(Rig.Id)));
        if(const auto* Owner=Rig.Owner.Get())return Owner->GetActorLocation();
        return FVector::ZeroVector;
    }

    void Release(FRig& Rig)
    {
        for(int32 I=Motion::Count(Rig.Id)-1;I>=0;--I)
        {
            if(auto* Part=Rig.Parts[I].Get())Part->DestroyComponent();
            Rig.Parts[I].Reset();
        }
        for(auto& Lamp:Rig.Lamps)Lamp.Reset();
        Rig.Owner.Reset();
        Rig.Id=0;
    }
}
