#include "SaltVow.h"
#include "SaltVowPose.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SaltVow
{
namespace Workshop
{
bool Quiet(const AField& F)
{
    return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;
}
FLinearColor Light(int Id)
{
    switch(Id)
    {
    case Lancer:return {.08f,1.65f,1.77f};
    case Vane:return {2.22f,.31f,.08f};
    case Cantor:return {1.94f,1.37f,.21f};
    default:return {.23f,.78f,2.1f};
    }
}
FVector Pivot(const FHostile& B,int Part,FVector Offset)
{
    const auto* C=B.Shell->Part[Part].Get();
    return C?C->GetComponentTransform().TransformPosition(Offset):B.At(105);
}
bool Bind(FHostile& B,int Id)
{
    if(!Kind(Id)||B.Shell||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    auto R=MakeShared<ShellBeasts::FRig>();
    R->Vow=MakeShared<FState>();
    R->State.Family=Id;
    R->Cycle=B.Phase;
    const FString Prefix=FString(TEXT("saltvow_"))+ANSI_TO_TCHAR(Style(Id).Piece)+TEXT("_");
    const auto Hue=Light(Id);
    static_assert(PartCount==22);
    for(int I=0;I<PartCount;++I)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
        Part->SetupAttachment(B.Actor->GetRootComponent());
        R->Part[I]=Part;
        auto* Signal=RailArt::Load(Part,Prefix+ANSI_TO_TCHAR(Mesh[I]),Hue,0,true);
        if(!Part->GetNumSections()||((I==0||I==1||I==5||I==6)&&!Signal))
        {
            for(auto& Item:R->Part)if(Item.IsValid())Item->DestroyComponent();
            return false;
        }
        if(I<10)R->Lamp[I]=Signal;
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->RegisterComponent();
    }
    B.Shell=MoveTemp(R);
    B.Core=B.Shell->Part[1].Get();
    for(int I=0;I<4;++I)B.Limb[I]=B.Shell->Part[I<2?18+I:10+I].Get();
    B.Type=1;
    B.Scale=Id==Mason?1.12f:Id==Vane?1.025f:1.065f;
    B.Lift=B.Stun=B.Wind=B.Strike=0;
    B.Actor->SetActorScale3D(FVector(B.Scale));
    return true;
}
}

Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    // No damage to decorative crests, blade tips, or gaps between the feet.
    const float Scale=B.Scale;
    auto At=[&](int Part,double X,double Z,float Radius,bool Critical=false)->Wildhunt::FBodySample
    {
        return {Workshop::Pivot(B,Part,FVector(X,0.,Z)),Radius*Scale,Critical};
    };
    if(Slot==3)return At(1,4.,1.,16.5f,true);
    if(Slot==0)return At(2,0.,0.,21.5f);
    if(Slot==2)return At(0,1.,-20.,19.f);
    if(Slot==4||Slot==5)return At(Slot-1,0.,0.,B.Shell->State.Family==Mason?23.f:19.f);
    if(Slot==6||Slot==7)return At(Slot+12,0.,-14.,13.f);
    if(Slot==8||Slot==9)return At(Slot+4,1.,1.5,15.7f);
    if(Slot==10||Slot==11)return At(Slot+2,0.,-28.,14.f);
    if(Slot==12||Slot==13)return At(Slot+8,0.,0.,11.f);
    return At(0,2.,2.,24.5f);
}

void Animate(AField& F,FHostile& B,float Dt,float Speed)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    const bool Quiet=Workshop::Quiet(F);
    const float Bearing=float(((S.Telling?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw);
    B.Turn=Dt<=0.f?Bearing:FMath::FixedTurn(B.Turn,Bearing,Dt*356.f);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/204.f,0.f,1.f),Dt,13.f);
    B.Lift=0.f;
    B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0.,B.Turn,0.));
    // Solve a 104 cm walking cycle from actual displacement. A frozen gait
    // should not slide through cover as the encounter director brakes.
    R.Cycle=FMath::Fmod(R.Cycle+Dt*Speed*.06041524f/B.Scale,2.f*UE_PI);
    V.Slump=FMath::FInterpTo(V.Slump,S.Open>.0f?FMath::Min(S.Open*3.8f,1.f):0.f,Dt,13.f);
    V.Blink=FMath::Max(0.f,V.Blink-Dt*6.4f);
    const float Progress=S.Telling?FMath::Clamp(V.Cast.Elapsed/FMath::Max(.01f,V.Cast.Duration),0.f,1.f):0.f;
    const auto Form=Pose({S.Family,S.Time+B.Phase,R.Cycle,B.Stride,Progress,
                          B.Strike/Follow,V.Slump,Quiet?.0f:V.Blink,Quiet});
    const auto Frame=B.Actor->GetActorTransform();
    for(int I=0;I<PartCount;++I)
    {
        auto* Piece=R.Part[I].Get();
        if(!Piece)continue;
        const auto& J=Form.Bone[I];
        FVector Point(J.X,J.Y,J.Z-85.);
        if(I==14||I==15)
        {
            const FVector Foot=Frame.TransformPosition(Point);
            const double Step=F.Nav.OnFloor(Foot).Z-B.Pos.Z;
            if(FMath::Abs(Step)<13.)Point.Z+=Step/B.Scale;
        }
        Piece->SetRelativeLocationAndRotation(Point,FRotator(J.Pitch,J.Yaw,J.Roll));
    }
    const float Phase=S.Open>0?-1.f:S.Telling?1.f+FMath::FloorToFloat(Progress*12.f)*.07f:.51f;
    const float Power=Quiet?(S.Open>0?-.5f:S.Telling?.7f:.38f):Phase;
    if(R.Light!=Power)
    {
        R.Light=Power;
        const auto Hue=S.Open>0?FLinearColor(.16f,2.12f,1.04f):Workshop::Light(S.Family);
        const auto Tint=Hue*FMath::Abs(Power);
        for(auto& Mark:R.Lamp)if(Mark.IsValid())Mark->SetVectorParameterValue(TEXT("Color"),Tint);
    }
    if(S.Telling)Workshop::Tint(F,B);
}
}
