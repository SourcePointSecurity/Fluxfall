#include "Rootwake.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Rootwake
{
namespace Garden
{
static USceneComponent* Piece(FHostile& B,const TCHAR* Name,int Slot=-1)
{
    auto& R=*B.Bloom;
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
    M->SetupAttachment(B.Actor->GetRootComponent());
    M->SetGenerateOverlapEvents(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    auto* Glow=Carillon::Load(M,Name);
    if(Slot>=0)R.Light[Slot]=Glow;
    const int Count=M->GetNumSections();
    R.Sections+=Count;
    if(Count>0)++R.Pieces;
    for(int I=0;I<Count;++I)
        if(const auto* Section=M->GetProcMeshSection(I))R.Triangles+=Section->ProcIndexBuffer.Num()/3;
    M->RegisterComponent();
    return M;
}
static void Glint(FRig& R,int Slot,int Tone,double Power)
{
    // Quantize emissive breathing and avoid per-frame uniform writes.
    const int Glow=FMath::Clamp(FMath::RoundToInt(Power*10.),0,80);
    const int Code=1+Tone*128+Glow;
    if(Code==R.Luma[Slot])return;
    R.Luma[Slot]=Code;
    const FLinearColor Colors[]={{.32f,.049f,.06f},{1.f,.57f,.036f},{.11f,.92f,.89f},
        {1.f,.042f,.16f},{.94f,.27f,.13f}};
    if(auto* M=R.Light[Slot].Get())M->SetVectorParameterValue(TEXT("Color"),Colors[Tone]*(Glow*.1f));
}
static void Legs(FRig& R,double Heave,double Gait)
{
    for(int I=0;I<4;++I)
    {
        const double Hand=I%2?1.:-1.,Fore=I<2?1.:-1.;
        const double Beat=R.Stride+(I==0||I==3?0.:UE_DOUBLE_PI);
        const double Lift=Gait*15.*FMath::Square(FMath::Max(0.,FMath::Sin(Beat)));
        const double Turn=Hand*((Fore>0.?45.:135.)+Gait*6.*FMath::Cos(Beat));
        const auto Angle=FRotator(Pitch(Lift,Heave),Turn,0.);
        const FVector Start(69.*Fore,69.*Hand,120.+Heave);
        R.Leg[I]->SetRelativeLocationAndRotation(Start,Angle);
        R.Foot[I]->SetRelativeLocationAndRotation(Start+Angle.RotateVector({84,0,-35}),FRotator(0,Turn,0));
    }
}
static void Fit(AField& F,FHostile& B,float Dt)
{
    // Radial clearance accounts for both whipping arms. Keep the fitted
    // live transforms authoritative for gun collision and aim selection.
    auto& R=*B.Bloom;
    if(FVector::DistSquared(B.Pos,R.Screened)>14.*14.)
    {
        R.Screened=B.Pos;R.Room=.19f;
        const FCollisionQueryParams Q(NAME_None,false,&F);
        for(float K:{1.f,.85f,.70f,.56f,.43f,.33f,.25f})
        {
            const double S=K*R.Full;
            const FVector Extent(335.*S+15.,335.*S+15.,285.*S);
            if(!F.GetWorld()->OverlapBlockingTestByChannel(B.Pos+FVector(0,0,Extent.Z+10.),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Extent),Q))
            {R.Room=K;break;}
        }
    }
    const float Size=FMath::Min(R.Room*R.Full,B.Scale+Dt*1.64f);
    if(Size!=B.Scale)B.Actor->SetActorScale3D(FVector(Size));
    B.Scale=Size;
}
static void Jaw(FRig& R,int I,double Roll,double Angle,double Heave)
{
    const auto Plane=FRotator(0,0,Roll+30.+I*60.).Quaternion();
    const auto Base=FVector(100,0,315.+Heave)+Plane.RotateVector({0,0,92});
    R.Petal[I]->SetRelativeLocationAndRotation(Base,Plane*FRotator(Angle,0,0).Quaternion());
}
static void Shoulder(FRig& R,int I,double Up,double Down,double Heave)
{
    const double S=I?1.:-1.;
    const FRotator Arm(2.+32.*Up-24.*Down,S*(66.-2.*Up-17.*Down),0.);
    const FRotator Wrist(-20.+29.*Up-33.*Down,S*(28.+16.*Up-4.*Down),0.);
    const FVector Start(18.,109.*S,178.+Heave);
    R.Arm[I]->SetRelativeLocationAndRotation(Start,Arm);
    R.Tip[I]->SetRelativeLocationAndRotation(Start+Arm.RotateVector({122,0,0}),Wrist);
}
}

void Bind(AField& F,FHostile& B)
{
    using Garden::Piece;
    B.Bloom=MakeShared<FRig>();
    auto& R=*B.Bloom;
    R.Full=B.Scale;
    R.Hull=Piece(B,TEXT("rootwake_hull"));
    R.Ring=Piece(B,TEXT("rootwake_ring"));
    R.Iris=Piece(B,TEXT("rootwake_eye"),6);
    for(int I=0;I<Petals;++I)R.Petal[I]=Piece(B,TEXT("rootwake_petal"),I);
    for(int I=0;I<2;++I)
    {
        R.Arm[I]=Piece(B,TEXT("rootwake_arm"));
        R.Tip[I]=Piece(B,TEXT("rootwake_whip"),7+I);
    }
    for(int I=0;I<4;++I)
    {
        B.Limb[I]=R.Leg[I]=Piece(B,TEXT("rootwake_leg"));
        R.Foot[I]=Piece(B,TEXT("rootwake_foot"));
    }
    B.Core=nullptr;
    B.Attack=Intro+.42f;
    Pose(F,B,0.f,0.f);
    FluxWorldSound(F.GetWorld(),145,B.At(124),.72f,6810.f);
}

void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    using namespace Garden;
    auto& R=*B.Bloom;
    R.Age+=Dt;
    R.Rain.Grow(F,B,Dt);
    // Three staggered fans lift from the root crown as its petals unfold.
    for(int Row=0;Row<3&&R.Age<Intro;++Row)
    {
        const float Cue=.15f+Row*.32f;
        if(R.Age<Cue||R.Age-Dt>=Cue)continue;
        for(int J=0;J<6;++J)
        {
            const auto Out=FRotator(0,60.*J+Row*24.,0).Vector();
            const auto Here=B.Pos+(Out*(157.+24.*Row)+FVector(0,0,18))*B.Scale;
            const auto SpeedVector=FVector::UpVector*(339.+Row*77.)+FVector::CrossProduct(FVector::UpVector,Out)*106.;
            F.Particle(Here,SpeedVector*B.Scale,FVector(25,7,4),.52f,Row==1);
        }
    }
    R.JumpCue=false;
    if(R.Front>0)
    {
        const auto Player=F.GetActorLocation();
        const double Distance=FVector::Dist2D(R.Thump,Player);
        const double Gap=Distance-(100.+FMath::Max(0.f,2.6f-R.Front)*1000.);
        if(Gap>0.&&Gap<=422.&&Highline::GroundPath(F.Nav.Spans,R.Thump,Player,[&](FVector A,FVector C)
           {return !F.GetWorld()->LineTraceTestByChannel(A,C,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));}))
        {
            R.JumpCue=true;
            if(!R.Warned)
            {
                R.Warned=true;
                F.LineOps.Feedback(F,.39f,.095f,false);
                FluxWorldSound(F.GetWorld(),146,Player,.28f,1550.f);
            }
        }
        R.Front=Gap<0.?0.f:FMath::Max(0.f,R.Front-Dt);
    }
    R.Throb=FMath::Max(0.f,R.Throb-Dt);
    R.Grow=FMath::Max(0.f,R.Grow-Dt);
    if(R.Crunch>0.f&&(R.Crunch-=Dt)<=0.f)
        FluxWorldSound(F.GetWorld(),152,R.Thump,.63f,3950.f);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/217.f,0.f,1.f),Dt,11.f);
    R.Stride+=Dt*(1.6f+Speed*.021f);
    const bool Casting=B.Wind>0;
    const float Charge=Casting?Ease((B.WindMax-B.Wind)/Reveal):0;
    const float Start=Ease(R.Age/Intro);
    const float React=Ease(B.Strike/.36f);
    const float Hurt=Ease(R.Throb/.33f);
    const float Bloom=Ease(B.Exposure/.30f)*Ease((Open-B.Exposure)/.34f);
    const float Entrance=Ease(R.Age/.67f)*(1.f-Ease((R.Age-.79f)/.56f));
    const FVector Goal=Casting&&R.Locked?R.Goal:F.GetActorLocation();
    const float Yaw=float((Goal-B.Pos).Rotation().Yaw);
    B.Turn=FMath::FixedTurn(B.Turn,Yaw,Dt*(Casting?161.f:231.f));
    Fit(F,B,Dt);
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    const double Roll=FMath::Sin(R.Age*(1.88+.13*R.Phase))*(Casting?2.:6.7);
    const double Heave=FMath::Clamp(-7.*(1.-Start)+2.4*FMath::Sin(R.Age*3.2)+
        3.8*B.Stride*FMath::Sin(R.Stride*2.)+3.*Charge-4.*Hurt-5.*Bloom,-8.,8.);
    Legs(R,Heave,B.Stride);
    R.Hull->SetRelativeLocation({0,0,245.+Heave});
    R.Ring->SetRelativeLocationAndRotation({100,0,315.+Heave},FRotator(0,0,Roll));
    const FVector EyePos(137.,0.,315.+Heave);
    const FVector Delta=B.Actor->GetActorTransform().InverseTransformPosition(Goal)-EyePos;
    const FRotator Track=Delta.Rotation();
    R.Iris->SetRelativeLocationAndRotation(EyePos,FRotator(FMath::Clamp(Track.Pitch,-12.,12.),
        FMath::Clamp(Track.Yaw,-12.,12.),Roll));
    const bool Live=Active(B);
    const double Beat=.5+.5*FMath::Sin(R.Age*8.4);
    Glint(R,6,B.Exposure>0?2:3,B.Exposure>0?3.9+Beat:1.8+Charge*1.4);
    for(int I=0;I<Petals;++I)
    {
        R.Flash[I]=FMath::Max(0.f,R.Flash[I]-Dt);
        const bool Marked=Casting&&R.Buds.Target(I);
        const bool Split=Casting&&(R.Buds.Spent&FBuds::Bit(I));
        const double T=FMath::Sin(R.Age*2.91+I*1.047);
        const double Rest=4.+3.6*T;
        const double Flare=Ease(R.Flash[I]/.39f);
        const double Degrees=Rest*(1.-Charge)+Charge*(Marked?28.:Split?44.:3.)+
            15.*Flare+62.*Bloom+Entrance*(48.+12.*T)+React*(20.+I*2.);
        Jaw(R,I,Roll,FMath::Clamp(Degrees,0.,62.),Heave);
        Glint(R,I,Split||B.Exposure>0?2:Marked?1:0,
            Marked?(Live?3.1+Beat:.9):Split?2.3:B.Exposure>0?1.4:.6);
    }
    for(int I=0;I<2;++I)
    {
        const bool Key=R.Pattern.Move==EMove::Shears||R.Pattern.Move==EMove::Quake;
        const double Lift=Charge*(Key?1.:I==(R.Pattern.Hand>0?1:0)?.76:.24);
        Shoulder(R,I,FMath::Max(double(Entrance),Lift),FMath::Max(double(React),double(Bloom)*.53),Heave);
        Glint(R,7+I,Casting&&Key?1:4,Casting&&Key?2.9+Beat:1.1);
    }
}

FVector Bud(const FHostile& B,int Index)
{
    return B.Bloom->Petal[Index]->GetComponentTransform().TransformPosition({88,0,-26});
}
FVector Eye(const FHostile& B){return B.Bloom->Iris->GetComponentLocation();}
FVector Tendril(const FHostile& B,int Index)
{
    return B.Bloom->Tip[Index]->GetComponentTransform().TransformPosition({119,0,0});
}
FVector Aim(const FHostile& B)
{
    if(!B.Bloom->Alive||B.HP<=0)return B.At(202.f);
    if(Active(B))
        for(int I=0;I<Petals;++I)if(B.Bloom->Buds.Target(I))return Bud(B,I);
    return B.Exposure>0?Eye(B):B.At(202.f);
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    const auto& R=*B.Bloom;
    const float S=B.Scale;
    if(Slot==0)return {B.At(79),73.f*S,false};
    if(Slot==1)return {B.At(169),92.f*S,false};
    if(Slot==2)return {R.Hull->GetComponentLocation(),99.f*S,false};
    if(Slot==3)return {Eye(B),58.f*S,R.Alive&&B.HP>0&&B.Exposure>0};
    if(Slot>=PodFirst&&Slot<WhipFirst)
    {
        const int I=Slot-PodFirst;
        const bool Live=Active(B)&&R.Buds.Target(I);
        return {Bud(B,I),(Live?35.f:29.f)*S,Live};
    }
    if(Slot<12)return {Tendril(B,Slot-WhipFirst),29.f*S,false};
    if(Slot<16)return {R.Foot[Slot-12]->GetComponentTransform().TransformPosition({10,0,-43}),43.f*S,false};
    return {R.Tip[Slot-16]->GetComponentLocation(),38.f*S,false};
}
void Death(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    R.Alive=false;R.Full=B.Scale;
    FluxWorldSound(F.GetWorld(),155,B.At(186),.81f,7150.f);
    for(int I=0;I<Petals;++I)
    {
        const auto P=Bud(B,I);
        F.Flare(P,FLinearColor(2.5f,.49f,.16f),111,.26f,1,1.83f);
        for(int J=0;J<5;++J)
        {
            const auto D=FRotator(15.+J*14.,I*60.+J*7.,0).Vector();
            F.Particle(P,D*(365.+I*21.),FVector(37,7,4),.47f+.042f*I,I%2==0);
        }
        const auto Plane=FRotator(0,0,R.Ring->GetRelativeRotation().Roll+30.+60.*I).Quaternion();
        R.Flash[I]=float((Plane.Inverse()*R.Petal[I]->GetRelativeRotation().Quaternion()).Rotator().Pitch);
    }
}
void Fall(AField& F,AActor* Actor,FRig& R,float Time,float Dt)
{
    using namespace Garden;
    R.Rain.Fold(Time);
    const float Arch=Ease(Time/.29f);
    const float Fade=Ease((Time-.35f)/1.36f);
    const float Sink=Ease((Time-1.28f)/.83f);
    const double Roll=6.*FMath::Sin(8.*Time)*(1.-Fade);
    const double Heave=-8.*Fade;
    Legs(R,Heave,0.);
    for(int I=0;I<Petals;++I)
    {
        const float Shut=Ease((Time-.34f-I*.093f)/.63f);
        const double OpenAngle=R.Flash[I]+(62.-R.Flash[I])*Arch;
        Jaw(R,I,Roll,FMath::Clamp(OpenAngle*(1.-Shut),0.,62.),Heave);
        Glint(R,I,Shut>.44f?0:2,(1.-Shut)*2.3);
        const float When=.32f+I*.113f;
        if(Time>=When&&Time-Dt<When)
        {
            const auto Center=R.Petal[I]->GetComponentTransform().TransformPosition({88,0,-26});
            for(int J=0;J<4;++J)
            {
                const auto D=FRotator(48.+J*11.,I*60.+J*90.,0).Vector();
                F.Particle(Center,D*312.,FVector(16,7,3),.65f,true);
            }
        }
    }
    R.Hull->SetRelativeLocation({0,0,245.+Heave});
    R.Ring->SetRelativeLocationAndRotation({100,0,315.+Heave},FRotator(0,0,Roll));
    R.Iris->SetRelativeLocationAndRotation({137,0,315.+Heave},FRotator(-12.*Fade,0,Roll));
    Glint(R,6,2,4.6*(1.-Fade));
    for(int I=0;I<2;++I)
    {
        const double Lower=Ease((Time-.22f-I*.21f)/.39f);
        Shoulder(R,I,Arch*(1.-Lower),Lower,Heave);
        Glint(R,7+I,3,(1.-Lower)*2.7);
    }
    Actor->SetActorScale3D(FVector(R.Full*(1.-.71*Sink),R.Full*(1.-.71*Sink),R.Full*(1.-.99*Sink)));
}
}
