#include "RayvoltVisual.h"
#include "Field.h"
#include "RayvoltMotion.h"
#include "ThunderMetal.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace RayvoltVisual
{
    namespace Motion=RayvoltMotion;
    using FPartRef=TWeakObjectPtr<UProceduralMeshComponent>;
    struct FRig
    {
        TWeakObjectPtr<AActor> Owner;
        FPartRef Parts[Motion::Count],Filament;
        TWeakObjectPtr<UMaterialInstanceDynamic> Materials[Motion::LampCount+1];
        FLinearColor Colors[Motion::LampCount+1];
        TArray<FVector> Vertices;
        Motion::FDrive Drive;
        bool Low=false,Ready=false,Conducting=false;
    };

    static FVector Point(Motion::V Q){return FVector(Q.X,Q.Y,Q.Z);}
    static FTransform Local(const Motion::FJoint& J)
    {
        return FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),Point(J.At));
    }
    static bool Supported(const FHostile& B)
    {
        return B.Type==14&&B.Pursuit.Kind==2&&IsValid(B.Actor)&&B.Scale>0.f&&FMath::IsFinite(B.Scale);
    }
    bool IsBound(const FHostile& B)
    {
        return B.RayRig&&B.RayRig->Ready&&Supported(B)&&B.RayRig->Owner.Get()==B.Actor&&
            B.RayRig->Parts[Motion::Eye].IsValid()&&B.Core==B.RayRig->Parts[Motion::Eye].Get();
    }

    bool Body(const FHostile& B,int32 Slot,FVector& At,float& Radius)
    {
        if(Slot<0||Slot>=6||!IsBound(B))return false;
        const auto& Target=Motion::Targets[Slot];
        const auto* Part=B.RayRig->Parts[Target.Part].Get();
        if(!Part)return false;
        At=Part->GetComponentTransform().TransformPosition(Point(Target.Center));
        Radius=Target.Radius*B.Scale;
        return true;
    }
    FVector Tip(const FHostile& B,int32 Side)
    {
        if(Side>=0&&Side<3&&IsBound(B))
            if(auto* Part=B.RayRig->Parts[Motion::Targets[Side].Part].Get())
                return Part->GetComponentTransform().TransformPosition(Point(Motion::Port(Side)));
        return B.At(154);
    }

    static bool Shadow(int32 I)
    {
        return I==Motion::Keel||I==Motion::Mask||(I>=Motion::ArmL&&I<=Motion::SailR);
    }
    static UProceduralMeshComponent* Part(AActor& Owner,USceneComponent* Parent,int32 Index)
    {
        auto* C=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Parent);
        C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(Shadow(Index));
        C->SetVisibleInRayTracing(false);
        C->SetReceivesDecals(false);
#if !UE_BUILD_SHIPPING
        C->ComponentTags.Add(FName(*FString::Printf(TEXT("Rayvolt_%02d"),Index)));
#endif
        return C;
    }
    static void SetColor(FRig& R,int32 K,Motion::V C)
    {
        const FLinearColor Current(C.X,C.Y,C.Z,1);
        if(R.Colors[K].Equals(Current,.009f))return;
        if(auto* M=R.Materials[K].Get())
        {
            M->SetVectorParameterValue(TEXT("Color"),Current);
            R.Colors[K]=Current;
        }
    }
    static void Points(FRig& R,const Motion::FPose& Frame)
    {
        Motion::FWire Arcs;
        Arcs.Form(Frame,R.Drive.Age);
        for(int32 I=0;I<Motion::Vertices;++I)R.Vertices[I]=Point(Arcs.Points[I]);
    }
    static void Current(FRig& R,const Motion::FPose& Frame)
    {
        auto* C=R.Filament.Get();
        if(!C)return;
        const bool Active=!R.Low&&Frame.Arcs>.02f;
        if(Active)
        {
            Points(R,Frame);
            C->UpdateMeshSection(0,R.Vertices,{},{},{},{});
            SetColor(R,Motion::LampCount,Motion::V{.51f,2.16f,3.31f}*Frame.Arcs);
        }
        if(R.Conducting!=Active)C->SetVisibility(Active);
        R.Conducting=Active;
    }

    void Release(FHostile& B)
    {
        if(!B.RayRig)return;
        auto& R=*B.RayRig;
        if(R.Ready)
        {
            B.Core=nullptr;
            for(auto*& Limb:B.Limb)Limb=nullptr;
        }
        R.Ready=false;
        if(auto* C=R.Filament.Get())C->DestroyComponent();
        R.Filament.Reset();
        for(int I=Motion::Count-1;I>=0;--I)
        {
            auto* C=R.Parts[I].Get();
            if(C)C->DestroyComponent();
            R.Parts[I].Reset();
        }
        R.Owner.Reset();
        B.RayRig.Reset();
    }

    static void Draw(AField& F,FHostile& B,FRig& R,const Motion::FPose& Frame)
    {
        const FVector Base=B.At(0);
        const FVector Eye=F.Eye?F.Eye->GetComponentLocation():F.GetActorLocation();
        const double Dist2=FVector::DistSquared(Eye,B.At(150));
        const bool Low=Dist2>(R.Low?2260.*2260.:2760.*2760.);
        B.Actor->SetActorLocationAndRotation(Base,FRotator(0,B.Turn,0));
        if(!FMath::IsNearlyEqual(B.Actor->GetActorScale3D().X,double(B.Scale)))B.Actor->SetActorScale3D(FVector(B.Scale));
        for(int32 I=0;I<Motion::Count;++I)
        {
            auto* C=R.Parts[I].Get();
            if(!C)continue;
            if(Low!=R.Low)
            {
                ThunderMetal::Detail(*C,Low);
                if(Shadow(I))C->SetCastShadow(!Low);
            }
            C->SetRelativeTransform(Local(Frame.J[I]));
        }
        R.Low=Low;
        for(int32 K=0;K<Motion::LampCount;++K)SetColor(R,K,Frame.Glow[K]);
        Current(R,Frame);
    }
}

namespace RayvoltVisual
{
    static Motion::FInput Input(const AField& F,const FHostile& B,float Dt,float Speed)
    {
        Motion::FInput I;
        I.State=B.Pursuit;
        I.Dt=Dt;
        I.Turn=B.Turn;
        I.Speed=Speed;
        I.Reduced=F.Tune[6]<.5f;
        I.Flash=Motion::Limit(float(F.OutputCab.Applied.Flash)*.01f);
        return I;
    }

    bool Bind(AField& F,FHostile& B)
    {
        if(B.RayRig||!Supported(B)||!IsValid(B.Actor->GetRootComponent())||!B.Actor->GetWorld())return false;
        auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
        if(!Signal)return false;
        B.RayRig=MakeShared<FRig>();
        auto& R=*B.RayRig;
        R.Owner=B.Actor;
        const auto I0=Input(F,B,0,0);
        R.Drive.Step(I0);
        const auto Initial=Motion::Solve(R.Drive,I0);
        for(int32 K=0;K<=Motion::LampCount;++K)
        {
            R.Materials[K]=UMaterialInstanceDynamic::Create(Signal,B.Actor);
            if(!R.Materials[K].IsValid()){Release(B);return false;}
            R.Colors[K]=FLinearColor::Black;
            if(K<Motion::LampCount)SetColor(R,K,Initial.Glow[K]);
        }

        // Each parent is established before its children. Both detail sets
        // share the same local pivots and material instances for this spawn.
        for(int32 I=0;I<Motion::Count;++I)
        {
            const auto& Recipe=Motion::Parts[I];
            auto* Parent=Recipe.Parent<0?B.Actor->GetRootComponent():R.Parts[Recipe.Parent].Get();
            auto* C=Part(*B.Actor,Parent,I);
            R.Parts[I]=C;
            C->SetRelativeTransform(Local(Initial.J[I]));
            auto* Lamp=Recipe.Lamp>=0?R.Materials[Recipe.Lamp].Get():nullptr;
            auto* Aux=Recipe.Aux>=0?R.Materials[Recipe.Aux].Get():nullptr;
            const FString Name=FString(TEXT("rayvolt_"))+UTF8_TO_TCHAR(Recipe.Name);
            if(!ThunderMetal::Pair(*C,Name,Lamp,Aux)||C->GetNumSections()!=2*(1+int32(Lamp!=nullptr)+int32(Aux!=nullptr)))
            {
                Release(B);
                return false;
            }
        }

        auto* Lines=Part(*B.Actor,B.Actor->GetRootComponent(),Motion::Count);
        R.Filament=Lines;
        R.Vertices.SetNumUninitialized(Motion::Vertices);
        Points(R,Initial);
        TArray<int32> Indices;
        Indices.Reserve(Motion::Faces*3);
        Motion::FWire::Topology([&](int A,int C,int D){Indices.Add(A);Indices.Add(C);Indices.Add(D);});
        Lines->CreateMeshSection(0,R.Vertices,Indices,{},{},{},{},false);
        Lines->SetMaterial(0,R.Materials[Motion::LampCount].Get());
        Lines->SetVisibility(false);
        for(int32 I=0;I<=Motion::Count;++I)
        {
            auto* C=I==Motion::Count?Lines:R.Parts[I].Get();
            if(!C){Release(B);return false;}
            C->RegisterComponent();
            if(!C->IsRegistered()){Release(B);return false;}
        }
        B.Core=R.Parts[Motion::Eye].Get();
        B.Limb[0]=R.Parts[Motion::CoilL].Get();
        B.Limb[1]=R.Parts[Motion::CoilR].Get();
        B.Limb[2]=R.Parts[Motion::FoilL].Get();
        B.Limb[3]=R.Parts[Motion::FoilR].Get();
        Draw(F,B,R,Initial);
        R.Ready=true;
        return true;
    }

    void Pose(AField& F,FHostile& B,float Dt,float Speed)
    {
        if(!IsBound(B))return;
        auto& R=*B.RayRig;
        const auto I=Input(F,B,Dt,Speed);
        R.Drive.Step(I);
        Draw(F,B,R,Motion::Solve(R.Drive,I));
    }
}
