#include "TitanBeam.h"
#include "Field.h"
#include "AudioFX.h"
#include "Tactics.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace TitanBeam
{
namespace FoundryArt
{
static USceneComponent* Part(FHostile& B,const TCHAR* Name,int Index=-1)
{
    auto& R=*B.Beacon;
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
    M->SetupAttachment(B.Actor->GetRootComponent());
    M->SetGenerateOverlapEvents(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    auto* Light=Carillon::Load(M,Name);
    if(Index>=0)R.LEDs[Index]=Light;
    const int Count=M->GetNumSections();
    R.Sections+=Count;
    if(Count>0)++R.Pieces;
    for(int I=0;I<Count;++I)
        if(const auto* Section=M->GetProcMeshSection(I))R.Triangles+=Section->ProcIndexBuffer.Num()/3;
    M->RegisterComponent();
    return M;
}
static void Color(FRig& R,int Slot,int Hue,float Gain)
{
    const int V=FMath::Clamp(FMath::RoundToInt(12*Gain),0,96);
    const int Key=100*Hue+V+1;
    if(R.Tone[Slot]==Key)return;
    R.Tone[Slot]=Key;
    const FLinearColor Swatch[]={{.13f,.73f,1.f},{1.f,.39f,.04f},{1.f,.84f,.51f},{.49f,.03f,.01f}};
    if(auto* Material=R.LEDs[Slot].Get())Material->SetVectorParameterValue(TEXT("Color"),Swatch[Hue]*(V/12.f));
}
static void SizeForRoom(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Beacon;
    if(FVector::DistSquared(B.Pos,R.ScanAt)>16.*16.)
    {
        R.ScanAt=B.Pos;R.Space=.26f;
        const FCollisionQueryParams Q(NAME_None,false,&F);
        for(float Nominal:{1.f,.84f,.70f,.57f,.43f,.33f})
        {
            const double S=R.Full*Nominal;
            const FVector Extent(113.*S+12.,113.*S+12.,112.*S);
            if(!F.GetWorld()->OverlapBlockingTestByChannel(B.Pos+FVector(0,0,Extent.Z+9.),FQuat::Identity,
                ECC_Pawn,FCollisionShape::MakeBox(Extent),Q))
            {R.Space=Nominal;break;}
        }
    }
    const float Next=FMath::Min(R.Full*R.Space,B.Scale+Dt*1.7f);
    if(Next!=B.Scale)B.Actor->SetActorScale3D(FVector(Next));
    B.Scale=Next;
}
// Sample the exported sole once, then interpolate two cached heights. This
// removes toe penetration as the heavy boots pitch forward or backward.
static float Sole(USceneComponent* Leg,double Pitch)
{
    static float Depth[35]={};
    if(Depth[17]==0)
    {
        auto* M=CastChecked<UProceduralMeshComponent>(Leg);
        if(M->GetNumSections()==0)return 85;
        for(int I=0;I<35;++I)
        {
            const auto Q=FRotator(I-17,0,0).Quaternion();
            for(int J=0;J<M->GetNumSections();++J)
                for(const auto& V:M->GetProcMeshSection(J)->ProcVertexBuffer)
                    if(V.Position.Z< -56.)Depth[I]=FMath::Max(Depth[I],float(-Q.RotateVector(V.Position).Z));
        }
    }
    const float Sample=FMath::Clamp(float(Pitch)+17.f,0.f,34.f);
    const int I=FMath::Min(33,int(Sample));
    return FMath::Lerp(Depth[I],Depth[I+1],Sample-I);
}
}

void Bind(AField& F,FHostile& B)
{
    using FoundryArt::Part;
    B.Beacon=MakeShared<FRig>();
    auto& R=*B.Beacon;
    R.Full=B.Scale;
    R.Hull=Part(B,TEXT("beacon_hull"),2);
    for(int I=0;I<2;++I)
    {
        B.Limb[I]=Part(B,TEXT("beacon_leg"));
        R.Arm[I]=Part(B,TEXT("beacon_arm"));
        R.Fist[I]=Part(B,TEXT("beacon_fist"));
        R.Lamp[I]=Part(B,TEXT("beacon_lamp"));
        R.Glass[I]=Part(B,TEXT("beacon_lens"),I);
    }
    R.Lesson=F.Practice&&!F.Proof.Active&&F.Vault.TrialType==Type;
    if(R.Lesson)
    {
        const auto S=F.P->Spell(1);
        const float Drill=9.f*F.P->DPSFor(0)+S.Damage*S.Count*(S.Echo?1.5f:1.f);
        B.Max=B.HP=FMath::Max(B.Max,Drill);
    }
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    Pose(F,B,0,0);
    FluxWorldSound(F.GetWorld(),232,B.At(120),.71f,7500.f);
}
FVector Lens(const FHostile& B,int I)
{
    auto* M=B.Beacon->Glass[I];
    return M->GetComponentLocation()+M->GetForwardVector()*(11.*B.Scale);
}
FVector Face(const FHostile& B)
{
    return B.Beacon->Hull->GetComponentTransform().TransformPosition(FVector(25,0,83));
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    const auto& R=*B.Beacon;
    if(Slot==3)return {Face(B),23*B.Scale,true};
    if(Slot==4||Slot==5)return {Lens(B,Slot-4),27*B.Scale,true};
    if(Slot==6||Slot==7)return {R.Fist[Slot-6]->GetComponentLocation(),26*B.Scale,false};
    return {B.At(38+42*Slot),(Slot==0?37:43)*B.Scale,false};
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    using FoundryArt::Color;
    auto& R=*B.Beacon;
    R.Age+=Dt;
    FoundryArt::SizeForRoom(F,B,Dt);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/240.f,0.f,1.f),Dt,10.f);
    R.Roll=FMath::Fmod(R.Roll+Dt*(R.Burn>0?509.f:B.Wind>0?327.f:82.f),360.f);
    R.Walk+=Dt*(Speed*.027f/B.Scale);
    R.Flinch=FMath::Max(0.f,R.Flinch-Dt);
    R.Flash=FMath::Max(0.f,R.Flash-Dt);
    const bool Locked=B.Wind>0||R.Burn>0;
    const FVector Goal=Locked?R.Goal:F.GetActorLocation();
    B.Turn=FMath::FixedTurn(B.Turn,float((Goal-B.Pos).Rotation().Yaw),Dt*246.f);
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    const float Wind=B.Wind>0?FluxTactics::Smooth(1.f-B.Wind/B.WindMax):0;
    const double Heave=2.*FMath::Sin(R.Age*3.5)+FMath::Cos(2*R.Walk)*B.Stride;
    const float Crank=Move(B.Pattern)==EMove::Hammer?Wind:0;
    const float Stagger=FluxTactics::Smooth(R.Flinch/.54f);
    const float Impact=FluxTactics::Smooth(R.Flash/.34f);
    R.Hull->SetRelativeLocation(FVector(0,0,85.+Heave));
    Color(R,2,B.Exposure>0?2:B.Enraged?1:0,B.Exposure>0?4.1f:1.f);
    const FVector Relative=B.Actor->GetActorTransform().InverseTransformPosition(Goal);
    for(int I=0;I<2;++I)
    {
        const double Sign=I?1.:-1.;
        const double Step=Sign*B.Stride*FMath::Sin(R.Walk);
        const double Lift=FMath::Max(0.,Sign*FMath::Cos(R.Walk))*B.Stride;
        const double Angle=17.*Step;
        B.Limb[I]->SetRelativeLocationAndRotation(
            FVector(0,22*Sign,FoundryArt::Sole(B.Limb[I],Angle)+9.*Lift),FRotator(Angle,4*Step,0));
        const FVector Hinge(0,69*Sign,129+Heave);
        const double Pitch=FMath::Clamp(47.*Crank-10.*Impact-17.*Stagger-9.*Step,-20.,49.);
        const auto Arm=FRotator(Pitch,0,0).Quaternion();
        R.Arm[I]->SetRelativeLocationAndRotation(Hinge,Arm);
        const double Stroke=16.*Impact*FMath::Clamp(5.-FMath::Abs(Pitch)*.5,0.,1.);
        R.Fist[I]->SetRelativeLocationAndRotation(Hinge+Arm.RotateVector({36,0,-47-Stroke}),Arm);
        const FVector Pivot(5,68*Sign,183+Heave);
        const FRotator To=(Relative-Pivot).Rotation();
        const bool Live=Active(B)&&Side(B.Pattern)==I;
        const auto Mount=FRotator(FMath::Clamp(To.Pitch,-9.,9.),
            FMath::Clamp(To.Yaw+Sign*(Live?0.:12.*FMath::Cos(R.Age*1.67)),-26.,26.),0).Quaternion();
        R.Lamp[I]->SetRelativeLocationAndRotation(Pivot,Mount);
        const auto Spin=FRotator(0,0,Sign*(R.Roll)).Quaternion();
        R.Glass[I]->SetRelativeLocationAndRotation(Pivot+Mount.RotateVector({38,0,0}),Mount*Spin);
        Color(R,I,Live?(R.Burn>0||Wind>.8f?2:1):B.Exposure>0?3:0,Live?2.4f+Wind*2.5f:.87f);
    }
}
}
