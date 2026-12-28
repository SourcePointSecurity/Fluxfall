#include "CaravanArsenal.h"
#include "CaravanPose.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace CaravanGear
{
    static FLinearColor Signal(int32 Type,const FLinearColor& Flag)
    {
        if(Type==CaravanLaw::Murmur)
            return FLinearColor::FromSRGBColor(Flag.G>2.f?FColor(112,236,255):FColor(166,136,255));
        if(Type==CaravanLaw::Cinderwell)
            return FLinearColor::FromSRGBColor(Flag.G>2.f?FColor(136,255,216):FColor(255,101,44));
        return FLinearColor::FromSRGBColor(Flag.B>2.f?FColor(115,242,236):FColor(255,190,75));
    }
    void FRig::Bind(AField& F,int32 Die)
    {
        if(!CaravanLaw::Signature(Die)||!F.Weapon)return;
        Type=Die;
        // The existing lacquer family supplies a receiver-fixed grain and an
        // R=255 emission mask. Each resource is local to this weapon rig.
        static const TCHAR* const Paths[3][Sockets+Effects]={
            {TEXT("gilt_body"),TEXT("gilt_feed"),TEXT("gilt_crown"),TEXT("gilt_shot"),
                TEXT("gilt_break"),TEXT("gilt_break"),TEXT("gilt_break"),nullptr},
            {TEXT("wing_body"),TEXT("wing_upper"),TEXT("wing_lower"),TEXT("wing_dart"),
                TEXT("wing_dart"),TEXT("wing_dart"),TEXT("wing_dart"),TEXT("wing_dart")},
            {TEXT("cask_body"),TEXT("cask_wheel"),TEXT("cask_valve"),TEXT("cask_seed"),
                TEXT("cask_ring"),TEXT("cask_jet"),nullptr,nullptr}
        };
        for(int I=0;I<Sockets+Effects;++I)
        {
            const auto* Name=Paths[Die-CaravanLaw::Giltspike][I];
            if(!Name)continue;
            auto* C=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
            Pieces[I]=C;
            C->SetCastShadow(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCanEverAffectNavigation(false);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(I<Sockets)C->SetupAttachment(F.Weapon);
            else C->SetAbsolute(true,true,true);
            C->SetVisibility(false);
            FluxLoadMesh(C,FString(TEXT("beacon_gear_"))+Name);
            for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
            {
                auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(Slot));
                if(!M)continue;
                const FLinearColor Flag=M->K2_GetVectorParameterValue(TEXT("Color"));
                if(Flag.R>3.95f)Lamps.Add(FLight{M,Signal(Die,Flag),I});
            }
            C->RegisterComponent();
        }
    }
    void FRig::Clear()
    {
        for(auto& Ref:Pieces)if(auto* Part=Ref.Get())Part->DestroyComponent();
        Lamps.Reset();Type=0;
    }
    void FRig::Bright(int32 Index,float Gain)
    {
        for(auto& Lamp:Lamps)if(Lamp.Id==Index&&FMath::Abs(Gain-Lamp.Gain)>.018f)
        {
            if(auto* M=Lamp.Material.Get())
            {
                FLinearColor Value=Lamp.Ink*Gain;Value.A=1;
                M->SetVectorParameterValue(TEXT("Color"),Value);
            }
            Lamp.Gain=Gain;
        }
    }
    void FRig::World(int32 I,FVector P,FRotator Rotation,FVector Scale,bool On)
    {
        if(auto* Part=Pieces[Sockets+I].Get())
        {
            if(On)Part->SetWorldTransform(FTransform(Rotation,P,Scale));
            if(Part->IsVisible()!=On)Part->SetVisibility(On);
        }
    }
    void FRig::Hide(int32 I)
    {
        if(auto* Part=Pieces[Sockets+I].Get();Part&&Part->IsVisible())Part->SetVisibility(false);
    }
    FVector FRig::Muzzle(const AField& F)const
    {
        if(auto* Part=Pieces[0].Get();Part&&Part->IsVisible())
            return Part->GetComponentTransform().TransformPosition(FVector(5.3,0,0));
        return F.Eye->GetComponentLocation()+F.Eye->GetForwardVector()*30;
    }
}

void FCaravanArsenal::Visual(AField& F)
{
    using namespace CaravanLaw;
    const bool Motion=F.Tune[6]>.5f;
    const float Light=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
    const auto& State=Drive;
    const float Charge=State.Die==Giltspike?State.Wind/Brace(State.Rank):State.Die==Murmur?
        float(State.Load)/CaravanLaw::Darts(State.Rank):State.Window>0?1.f:0.f;
    const auto Pose=CaravanPose::Pose(State.Die,Charge,Impulse/.52f,F.Age,Motion);
    const int32 Slot=F.Hardware.Receiver;
    const bool Receiver=Slot>=0&&Slot<int32(UE_ARRAY_COUNT(CaravanPose::Seats))&&
        F.Weapon&&F.Weapon->IsVisible()&&F.StyleView<0;
    for(int32 I=0;I<CaravanGear::FRig::Sockets;++I)
    {
        auto* C=Rig.Pieces[I].Get();
        if(!C)continue;
        if(Receiver)
        {
            const auto& Base=CaravanPose::Seats[Slot];
            const auto& X=Pose.Part[I];
            const FVector At=FVector(Base.X,Base.Y,Base.Z)+FVector(X.X,X.Y,X.Z)*Base.Scale;
            C->SetRelativeTransform(FTransform(FRotator(X.Pitch,X.Yaw,X.Roll),At,FVector(Base.Scale)));
        }
        if(C->IsVisible()!=Receiver)C->SetVisibility(Receiver);
        Rig.Bright(I,FMath::Lerp(.78f,Pose.Energy,Light));
    }
    for(int I=0;I<CaravanGear::FRig::Effects;++I)Rig.Bright(CaravanGear::FRig::Sockets+I,.78f+.82f*Light);
    if(State.Die==Giltspike)
    {
        if(Flight>0&&Motion)
        {
            const double T=1.-Flight/.175;
            FRotator Aim=(End-Source).Rotation();Aim.Roll=T*295;
            const FVector At=FMath::Lerp(Source,End,T);
            Rig.World(0,At,Aim,FVector(FMath::Clamp(FVector::Dist(At,Eye)/215.,.12,1.)));
        }
        else Rig.Hide(0);
        for(int I=0;I<3;++I)
        {
            if(I>=StrikeCount||Impulse<=.16f){Rig.Hide(1+I);continue;}
            const double T=Motion?1.-(Impulse-.16)/.36:.6;
            FRotator Aim=(End-Source).Rotation();Aim.Roll=124*T;
            Rig.World(1+I,Strikes[I],Aim,FVector(.56+T));
        }
    }
    else if(State.Die==Murmur)
    {
        for(int I=0;I<MaxDarts;++I)
        {
            if(Darts[I].Flying)continue;
            if(I>=State.Load){Rig.Hide(I);continue;}
            const auto& Mark=Darts[I].Target;
            const FHostile* B=F.Bots.FindByPredicate([&](const FHostile& Candidate){
                return Candidate.Actor==Mark.Actor.Get()&&Candidate.HP>0;
            });
            const double Span=I-(State.Load-1)*.5;
            const FVector Pivot=B?Wildhunt::Body(*B):Mark.Site;
            const FVector At=Pivot+F.Eye->GetRightVector()*(21.*Span)+FVector(0,0,76.-3.*FMath::Abs(Span));
            Rig.World(I,At,FRotator(-72,F.GetControlRotation().Yaw,Span*14),FVector(.62));
        }
    }
    else
    {
        const bool Active=State.Pulsed>0&&(State.Pulsed<Pulses(State.Rank)||Impulse>0);
        const double Turns=Motion?F.Age*81.:0.;
        if(State.Window>0||Active)
            Rig.World(0,Foot,FRotator(0,Turns,0),FVector(Active?1.:.63));
        else Rig.Hide(0);
        if(Active)
        {
            const double T=Motion?1.-Impulse/.52:.35;
            const double R=Radius(State.Rank)/100.;
            Rig.World(1,Foot,FRotator(0,-.4*Turns,0),FVector(R,R,1));
            if(Impulse>0)
                Rig.World(2,Foot+FVector(0,0,2),FRotator(0,Turns,0),FVector(.48+.62*T,.48+.62*T,.29+1.15*FMath::Sin(T*PI)));
            else Rig.Hide(2);
        }
        else{Rig.Hide(1);Rig.Hide(2);}
    }
}
