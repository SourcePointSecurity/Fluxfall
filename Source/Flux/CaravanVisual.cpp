#include "CaravanVisual.h"
#include "SilverLayer.h"
#include "CaravanDrive.h"
#include "Field.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"

namespace CaravanVisual
{
static_assert(Capacity==CaravanDrive::Capacity);
bool Load(FRig&,int32,UProceduralMeshComponent&,UMaterialInterface*,UMaterialInstanceDynamic*,UMaterialInstanceDynamic*);

FVector Tip(const FHostile& B,int32 Side)
{
    return B.CaravanRig&&B.CaravanRig->Posed&&Side>=0&&Side<2?
        B.At(0)+FRotator(0,B.Turn,0).RotateVector(B.CaravanRig->Ports[Side]*B.Scale):B.At(119);
}

bool Bind(AField& F,FHostile& B)
{
    const int32 Kind=B.Caravan.Kind;
    const int32 Count=CaravanDrive::Parts(Kind);
    if(!Count||!IsValid(B.Actor)||!B.Actor->GetRootComponent()||B.CaravanRig)return false;
    auto* Paint=FluxSilver::Gear();
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Paint||!Signal)return false;
    auto* Iris=UMaterialInstanceDynamic::Create(Signal,B.Actor);
    auto* Tools=UMaterialInstanceDynamic::Create(Signal,B.Actor);
    if(!Iris||!Tools)return false;
    auto Rig=MakeShared<FRig>();
    Rig->Kind=Kind;Rig->Count=Count;Rig->Iris=Iris;Rig->Tools=Tools;
    for(int32 J=0;J<Count;++J)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
        Rig->Part[J]=Part;
        Part->SetupAttachment(B.Actor->GetRootComponent());
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(J==0||J==1);
        Part->SetReceivesDecals(false);
        if(!Load(*Rig,J,*Part,Paint,Iris,Tools))
        {
            for(auto* M:Rig->Part)if(M)M->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Caravan part unavailable (%d, %d), keeping ordinary host"),Kind,J);
            return false;
        }
    }
    for(int32 J=0;J<Count;++J)Rig->Part[J]->RegisterComponent();
    static constexpr int32 Wreck[3][4]={{5,8,15,16},{9,10,5,6},{4,5,10,11}};
    for(int32 J=0;J<4;++J)B.Limb[J]=Rig->Part[Wreck[Kind-1][J]];
    B.Core=Rig->Part[2];
    B.CaravanRig=Rig;
    Pose(F,B,0,0);
    return true;
}
static void SetTier(FRig& R,int32 Tier)
{
    if(R.Tier==Tier)return;
    R.Tier=Tier;
    for(int32 J=0;J<R.Count;++J)
    {
        auto* M=R.Part[J];
        for(int32 K=0;K<M->GetNumSections();++K)
            M->SetMeshSectionVisible(K,(K>=R.Near[J])==(Tier==1));
        if(J<=1)M->SetCastShadow(!Tier);
    }
}
static FLinearColor Tint(int32 Kind)
{
    const FLinearColor Colors[]={{1.f,.44f,.044f},{.39f,.28f,1.f},{1.f,.125f,.038f}};
    return Colors[Kind-1];
}
static void Lamps(FRig& R,const CaravanDrive::Frame& P,int32 Flash)
{
    const FLinearColor Base=Tint(R.Kind);
    const float Gain=.49f+.51f*FluxOutput::Signal(Flash);
    const int32 Eye=FMath::RoundToInt(P.Iris*Gain*12);
    const int32 Tool=FMath::RoundToInt(P.Tools*Gain*12);
    if(R.LastFace!=Eye&&R.Iris.IsValid())
    {
        R.LastFace=Eye;
        const float Level=Eye/12.f;
        const auto Hue=FMath::Lerp(Base,FLinearColor(1,.98f,.75f),FMath::Clamp(.23f+.19f*Level,.16f,.87f));
        auto C=Hue*(.68f+Level*1.26f);C.A=1;
        R.Iris->SetVectorParameterValue(TEXT("Color"),C);
    }
    if(R.LastTool!=Tool&&R.Tools.IsValid())
    {
        R.LastTool=Tool;
        auto C=FMath::Lerp(Base,FLinearColor(1,.95f,.81f),FMath::Min(.43f,Tool/136.f))*(Tool/12.f);
        C.A=1;
        R.Tools->SetVectorParameterValue(TEXT("Color"),C);
    }
}
static void Accents(AField& F,const FHostile& B,FRig& R,const CaravanDrive::Input& I,double D2)
{
    const bool Fire=I.Strike>0&&R.PrevStrike<=0;
    const bool Shatter=I.Broken>0&&R.PrevBroken<=0;
    const bool Gather=I.Tell>=.68f&&R.PrevTell<.68f;
    const bool Hurt=I.Hurt>.70f&&R.PrevHurt<.12f;
    R.PrevTell=I.Tell;R.PrevStrike=I.Strike;R.PrevBroken=I.Broken;R.PrevHurt=I.Hurt;
    // Real gestures and the brighter lens remain at full geometry with motion
    // disabled. The extra wisps are edge-triggered and do not advance RNG.
    if(!(Fire||Shatter||Gather||Hurt)||D2>2200.*2200.||D2<157.*157.||
       B.Actor->IsHidden()||F.Menu||F.Dead||F.Clear||!F.Eye||F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<50)return;
    const auto Color=Tint(R.Kind);
    const auto Basis=FRotator(0,B.Turn,0);
    const bool Cool=R.Kind==2;
    if(Shatter||Hurt)
    {
        const FVector E=R.Part[2]->GetComponentLocation();
        F.Flare(E+FVector(0,0,7),Color*(Shatter?.94f:.47f),Shatter?63.f:31.f,.12f,1,1.21f);
        if(Shatter&&F.OutputCab.Applied.Flash==100)
        {
            for(int32 J=-2;J<=2;++J)
                F.Particle(E,Basis.RotateVector(FVector(72-7*J,84*J,104-16*J*J)),FVector(8,2,2),.19f,Cool);
        }
        return;
    }
    for(int32 S=0;S<2;++S)
    {
        const float Sign=S?1.f:-1.f;
        const FVector Pin=R.Kind==1?
            R.Part[15+S]->GetComponentTransform().TransformPosition(FVector(20,Sign*7,69)):
            B.At(0)+Basis.RotateVector(R.Ports[S]*B.Scale);
        F.Flare(Pin,Color*(Fire?1.16f:.62f),Fire?52.f:38.f,Fire?.12f:.18f,R.Kind==2?2:1,Fire?1.51f:1.07f);
        if(F.OutputCab.Applied.Flash<100)continue;
        const auto V=Basis.RotateVector(FVector(Fire?110:14,Sign*(Fire?126:56),R.Kind==3?172:92));
        if(Fire)F.Particle(Pin,V,FVector(11,2,2),.19f,Cool);
        else F.Particle(Pin+V*.167,-V,FVector(8,1.7,1.7),.16f,Cool);
    }
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!B.CaravanRig||!IsValid(B.Actor))return;
    auto& R=*B.CaravanRig;
    const auto At=B.At(0);
    const double D2=FVector::DistSquared(At,F.GetActorLocation());
    SetTier(R,D2>2240.*2240.?1:D2<1840.*1840.?0:R.Tier);
    const auto& H=B.Caravan;
    if(H.Strike<=0)
    {
        const auto Delta=(B.Wind>0||H.Tell>0?B.Lock:F.GetActorLocation())-B.Pos;
        if(Delta.SizeSquared2D()>1.)B.Turn=FMath::FixedTurn(B.Turn,float(Delta.Rotation().Yaw),Dt*370);
    }
    B.Actor->SetActorLocationAndRotation(At,FRotator(0,B.Turn,0));
    const auto Diff=B.Pos-R.Previous;
    if(R.Posed&&Dt>0&&Speed>0&&Diff.SizeSquared2D()>.001&&Diff.SizeSquared2D()<FMath::Square(double(Dt)*1100.))
    {
        const float Angle=float(Diff.Rotation().Yaw)-B.Turn;
        R.Heading=R.Walk<.07f?Angle:FMath::FixedTurn(R.Heading,Angle,Dt*720);
    }
    R.Previous=B.Pos;
    R.Walk=FMath::FInterpTo(R.Walk,FMath::Clamp(Speed/220.f,0.f,1.f),Dt,13.f);
    const float Step=Dt*FMath::Max(Speed,0.f)/FMath::Max(.1f,B.Scale);
    R.Step=FMath::Fmod(R.Step+(R.Kind==3?Step*FMath::Cos(FMath::DegreesToRadians(R.Heading))/23.f:Step*(PI/34.f)),2.f*PI);
    CaravanDrive::Input I;
    I.Kind=R.Kind;I.Age=F.Clock+B.Phase;I.Step=R.Step;I.Walk=R.Walk;I.Bearing=R.Heading;
    I.Tell=H.Tell;I.Strike=H.Strike;I.Broken=H.Broken;I.Hurt=CaravanDrive::Unit(B.Flash/.13f);
    CaravanDrive::Frame Frame;
    CaravanDrive::Solve(Frame,I);
    for(int32 J=0;J<R.Count;++J)
    {
        const auto& Q=Frame.Part[J];
        const FRotator Rotation(Q.Pitch,Q.Yaw,Q.Roll);
        R.Part[J]->SetRelativeTransform(FTransform(Rotation,FVector(Q.At.X,Q.At.Y,Q.At.Z),FVector(Q.SX,1,1)));
    }
    for(int32 J=0;J<2;++J)
    {
        const auto& P=Frame.Socket[J];
        R.Ports[J]={P.X,P.Y,P.Z};
    }
    Lamps(R,Frame,F.OutputCab.Applied.Flash);
    if(Dt>0&&R.Posed)Accents(F,B,R,I,D2);
    R.Posed=true;
}
}
