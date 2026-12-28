#include "Carillon.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Carillon
{
namespace Clockwork
{
static USceneComponent* Piece(FHostile& B,const TCHAR* Asset,int Index=-1)
{
    auto& R=*B.Chimes;
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
    M->SetupAttachment(B.Actor->GetRootComponent());
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetGenerateOverlapEvents(false);
    M->SetCastShadow(false);
    auto* Glow=Load(M,Asset);
    if(Index>=0)R.Lamps[Index]=Glow;
    const int Total=M->GetNumSections();
    R.Sections+=Total;
    if(Total>0)++R.Pieces;
    for(int I=0;I<Total;++I)if(const auto* Section=M->GetProcMeshSection(I))R.Triangles+=Section->ProcIndexBuffer.Num()/3;
    M->RegisterComponent();
    return M;
}
static void Lamp(FRig& R,int Index,int Hue,float Intensity)
{
    const int Light=FMath::Clamp(FMath::RoundToInt(Intensity*10.f),0,84);
    const int Code=Light+128*Hue;
    if(Code==R.Last[Index])return;
    R.Last[Index]=Code;
    const FLinearColor Tints[]={{.94f,.27f,.046f},{1.f,.73f,.09f},{.045f,.86f,1.f},{1.f,.049f,.014f}};
    if(auto* M=R.Lamps[Index].Get())M->SetVectorParameterValue(TEXT("Color"),Tints[Hue]*(.1f*Light));
}
static void Set(USceneComponent* M,FVector P,double Pitch=0.,double Yaw=0.,double Roll=0.)
{
    M->SetRelativeLocationAndRotation(P,FRotator(Pitch,Yaw,Roll));
}
static void Legs(FRig& R,double Hip,double Stride)
{
    // Hold the lower link vertical, solving the upper angle analytically.
    // Opposite diagonal pairs lift together. No negative component scales.
    for(int I=0;I<4;++I)
    {
        const double Side=I%2?-1.:1.,End=I<2?1.:-1.;
        const double T=R.Step+(I==0||I==3?0.:UE_DOUBLE_PI);
        const double Up=20.*Stride*FMath::Square(FMath::Max(0.,FMath::Sin(T)));
        const double Yaw=(End>0.?45.:135.)*Side+4.*Stride*FMath::Cos(T)*Side;
        const double Pitch=LegPitch(Hip,Up);
        const FVector H(56.*End,56.*Side,Hip);
        const FVector Knee=H+FRotator(Pitch,Yaw,0).RotateVector({94,0,-58});
        Set(R.Leg[I],H,Pitch,Yaw);
        Set(R.Foot[I],Knee,0,Yaw);
    }
}

// The district nav is sized for infantry. Use a folding travel pose under
// lintels and near columns. Envelopes check real world blockers only. The
// same fitted scale drives sockets, aim assist, hits, visuals and ordnance.
static void Fit(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Chimes;
    if(FVector::DistSquared(R.Examined,B.Pos)>14.*14.)
    {
        R.Examined=B.Pos;
        R.Passage=.22f;
        FCollisionQueryParams Q(NAME_None,false,&F);
        for(float Ratio:{1.f,.84f,.7f,.56f,.43f,.31f})
        {
            const double S=Ratio*R.Full;
            const FVector Half(273.*S+18.,273.*S+18.,255.*S);
            if(!F.GetWorld()->OverlapBlockingTestByChannel(B.Pos+FVector(0,0,Half.Z+9.),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Half),Q))
            {R.Passage=Ratio;break;}
        }
    }
    const float Target=R.Passage*R.Full;
    const float Adjusted=FMath::Min(Target,B.Scale+Dt*1.66f);
    if(Adjusted!=B.Scale)B.Actor->SetActorScale3D(FVector(Adjusted));
    B.Scale=Adjusted;
}
}

void Bind(AField& F,FHostile& B)
{
    using Clockwork::Piece;
    B.Chimes=MakeShared<FRig>();
    FRig& R=*B.Chimes;
    R.Full=B.Scale;
    R.Hull=Piece(B,TEXT("carillon_hull"));
    R.Spire=Piece(B,TEXT("carillon_spire"));
    R.Crown=Piece(B,TEXT("carillon_crown"));
    R.Pendulum=Piece(B,TEXT("carillon_pendulum"),3);
    R.Plate=Piece(B,TEXT("carillon_plate"),4);
    for(int I=0;I<3;++I)R.Bell[I]=Piece(B,TEXT("carillon_bell"),I);
    R.Arm[0]=Piece(B,TEXT("carillon_arm_l"));
    R.Arm[1]=Piece(B,TEXT("carillon_arm_r"));
    for(int I=0;I<4;++I)
    {
        B.Limb[I]=R.Leg[I]=Piece(B,TEXT("carillon_leg"));
        R.Foot[I]=Piece(B,TEXT("carillon_foot"));
    }
    // Generic bosses can promote a ray near Core to a crit. Only a lit
    // physical bell or exposed bob counts here, not the pendulum hinge.
    B.Core=nullptr;
    B.Attack=Intro+.28f;
    Pose(F,B,0,0);
    FluxWorldSound(F.GetWorld(),104,B.At(160),.74f,6900.f);
}

void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    using namespace Clockwork;
    auto& R=*B.Chimes;
    R.Age+=Dt;
    R.Recoil=FMath::Max(0.f,R.Recoil-Dt);
    R.Wave=FMath::Max(0.f,R.Wave-Dt);
    R.Recent=FMath::Max(0.f,R.Recent-Dt);
    const bool Casting=B.Wind>0;
    const float Charge=Casting?FMath::Clamp(B.WindMax-B.Wind,0.f,B.WindMax):0.f;
    const float Startup=Ease(R.Age/Intro);
    const float Force=Ease(Charge/OpenAfter);
    const float Broken=Ease(B.Exposure/.34f);
    const float Hit=Ease(R.Recoil/.36f);
    const float Tilt=Ease(B.Strike/.33f);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/235.f,0.f,1.f),Dt,12.f);
    R.Step+=Dt*(2+Speed*.017f);
    const float AimYaw=float(((Casting&&R.Locked?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw);
    B.Turn=FMath::FixedTurn(B.Turn,AimYaw,Dt*(Casting?136.f:245.f));
    Fit(F,B,Dt);
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));

    const float Down=FMath::Max(Broken*22.f,17.f*Hit);
    R.Shift=FMath::Clamp(-44.f*(1.f-Startup)-Down+B.Stride*6.f*FMath::Sin(R.Step*2)+
        Startup*(2.f*FMath::Sin(R.Age*3.74f)+Force*2.2f),-44.f,9.f);
    const double Z=R.Shift;
    Legs(R,170.+Z,B.Stride);
    Set(R.Hull,{0,0,200.+Z});
    Set(R.Spire,{0,0,334.+Z});
    if(Casting)R.Dial=R.Origin+R.Travel*Force;
    else if(R.Age<Intro)R.Dial=4.+116.*(1.-Startup);
    else R.Dial=FMath::UnwindDegrees(R.Dial+Dt*(Broken>0?-11.:R.Wave>0?160.:31.));
    Set(R.Crown,{0,0,334.+Z},0,R.Dial);
    for(int I=0;I<3;++I)
    {
        const double A=R.Dial+120.*I;
        const FVector P=FRotator(0,A,0).RotateVector({Radius,0,385.+Z});
        Set(R.Bell[I],P,0,A);
        const bool Played=(R.Phrase.Mask&(1<<I))!=0;
        const bool Focus=I==R.Phrase.Selected&&Casting;
        const float Pulse=.5f+.5f*FMath::Sin(R.Age*10.f);
        // The three candle banks wake in sequence. Emit once at each
        // crossing, independent of frame rate and the looping idle animation.
        const float Wake=.31f+I*.33f;
        if(R.Age>=Wake&&R.Age-Dt<Wake)
        {
            const FVector Mouth=Socket(B,I)-FVector(0,0,42.*B.Scale);
            F.Flare(Mouth,FLinearColor(2.1f,.71f,.12f),56,.19f,1,.98f);
            for(int J=0;J<6;++J)
            {
                const FVector Drift=FRotator(-17.,A+J*60.,0).Vector()*(82.*B.Scale);
                F.Particle(Mouth,Drift,FVector(26,3,3),.32f,I==1);
            }
        }
        if(Broken>0)Lamp(R,I,2,1.4f+.3f*Pulse);
        else if(Played)Lamp(R,I,2,1.12f+R.Recent*3.5f);
        else if(Focus)Lamp(R,I,1,Active(B)?4.6f+Pulse:.81f+Force);
        else Lamp(R,I,0,.37f+.4f*(1-Startup));
    }
    const double Swing=(23.-Broken*19.)*FMath::Sin(R.Age*(R.Stage==2?5.4:4.1));
    Set(R.Pendulum,{PendulumX,0,PivotZ+Z},0,0,Swing);
    Set(R.Plate,{PendulumX-7.*Broken,0,PivotZ+Z-65.*Broken},-17.*Broken);
    R.Plate->SetVisibility(Broken<.82f);
    Lamp(R,3,Broken>0?2:0,Broken>0?4.8f:.9f);
    Lamp(R,4,R.Wave>0?3:0,1.f+3.4f*R.Wave);
    for(int I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        const double Ready=R.Score.Call==ECall::Toll?1.:S==R.Score.Hand?1.:.28;
        const double Angle=FMath::Clamp(-6.-10.*(1.-Startup)+20.*Force*Ready-14.*Tilt-
            8.*Broken+1.7*B.Stride*FMath::Sin(R.Step+I*UE_DOUBLE_PI),-20.,14.);
        Set(R.Arm[I],{20,109.*S,224.+Z},Angle,S*(34.+10.*(14.-Angle)/34.));
    }
}

FVector Socket(const FHostile& B,int Index)
{
    return B.Chimes->Bell[Index]->GetComponentTransform().TransformPosition({0,0,-51});
}
FVector Bob(const FHostile& B)
{
    return B.Chimes->Pendulum->GetComponentTransform().TransformPosition({0,0,-121});
}
FVector Hammer(const FHostile& B,int Hand)
{
    return B.Chimes->Arm[Hand>0?1:0]->GetComponentTransform().TransformPosition({172,0,0});
}
FVector Aim(const FHostile& B)
{
    if(Active(B))return Socket(B,B.Chimes->Phrase.Selected);
    return B.Exposure>0?Bob(B):B.At(171.f+B.Chimes->Shift);
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    auto& R=*B.Chimes;
    const float S=B.Scale;
    if(Slot==0)return {B.At(79.f),75.f*S,false};
    if(Slot==1)return {B.At(168.f+R.Shift),95.f*S,false};
    if(Slot==2)return {B.At(253.f+R.Shift),78.f*S,false};
    if(Slot==3)return {Bob(B),45.f*S,B.Exposure>0};
    if(Slot>=4&&Slot<=6)return {Socket(B,Slot-4),46.f*S,Active(B)&&Slot-4==R.Phrase.Selected};
    if(Slot==7||Slot==8)return {Hammer(B,Slot==7?-1:1),35.f*S,false};
    if(Slot>=9&&Slot<=12)return {R.Foot[Slot-9]->GetComponentTransform().TransformPosition({16,0,-45}),42.f*S,false};
    if(Slot==13)return {R.Spire->GetComponentLocation(),60.f*S,false};
    return {R.Spire->GetComponentTransform().TransformPosition({0,0,105}),55.f*S,false};
}

void Death(AField& F,FHostile& B)
{
    auto& R=*B.Chimes;
    R.Alive=false;
    R.Full=B.Scale;R.Passage=1.f;
    FluxWorldSound(F.GetWorld(),111,B.At(200),.84f,7300.f);
    for(int I=0;I<3;++I)
    {
        const FVector Center=Socket(B,I);
        F.Flare(Center,FLinearColor(2.4f,.78f,.07f),177,.37f,1,2.2f);
        for(int J=0;J<9;++J)
        {
            const FVector Vel=FRotator(26+J*3,J*40.+I*16.,0).Vector()*(240.+I*72.);
            F.Particle(Center,Vel,FVector(65,5,4),.62f,I==1);
        }
    }
}
void Fall(AField& F,AActor* Body,FRig& R,float Time,float Dt)
{
    using namespace Clockwork;
    const float FallTime=Ease(Time/.92f),Sink=Ease((Time-.92f)/.49f);
    const double Z=R.Shift*(1.-FallTime)-44.*FallTime;
    Legs(R,170.+Z,0.);
    Set(R.Hull,{0,0,200.+Z},-21.*FallTime);
    Set(R.Spire,{-75.*FallTime,0,334.+Z-54.*FallTime},-54.*FallTime,0,22.*FallTime);
    const double Jump=FMath::Sin(UE_DOUBLE_PI*FMath::Min(1.f,Time/.77f));
    Set(R.Crown,{0,0,334.+Z+Jump*87.-152.*FallTime},0,R.Dial+Time*154.,35.*FallTime);
    for(int I=0;I<3;++I)
    {
        const double Yaw=R.Dial+Time*154.+120.*I;
        const FVector P=FRotator(0,Yaw,0).RotateVector({Radius+74.*FallTime,0,385.+Z+Jump*97.-199.*FallTime});
        Set(R.Bell[I],P,67.*FallTime,Yaw,29.*FallTime);
        Lamp(R,I,2,4.7f*(1.f-FallTime));
    }
    for(int I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        Set(R.Arm[I],{20,S*109.,224.+Z},-20.,S*(40.+50.*FallTime));
    }
    R.Plate->SetVisibility(false);
    Set(R.Pendulum,{PendulumX,0,215.+Z},0,0,FMath::Sin(Time*9.)*23.);
    if(Time>=.71f&&Time-Dt<.71f)
    {
        F.Burst(Body->GetActorLocation()+FVector(0,0,108),24,true);
        F.Flare(Body->GetActorLocation()+FVector(0,0,16),FLinearColor(.11f,1.47f,2.8f),118,.29f,1,5,true);
    }
    Body->SetActorScale3D(FVector(R.Full*R.Passage*(1.-Sink*.985)));
}
}
