#include "FurnacebackVisual.h"
#include "FurnacebackBody.h"
#include "Field.h"
#include "ThunderMetal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace FurnacebackVisual
{
struct FPart
{
    const TCHAR* Name;
    int32 Main,Aux;
};
#include "FurnacebackParts.inl"

static FVector Position(const FurnacebackDrive::V& V)
{
    return FVector(V.X,V.Y,V.Z);
}
static FVector Place(const FHostile& B,const FVector& Local)
{
    return B.At(0)+FRotator(0,B.Turn,0).RotateVector(Local*B.Scale);
}
bool IsBound(const FHostile& B)
{
    return B.Pursuit.Kind==1&&B.ForgeRig&&B.ForgeRig->Posed&&IsValid(B.Actor)&&B.ForgeRig->Piece[3].IsValid();
}
bool Body(const FHostile& B,int32 Slot,FVector& At,float& Radius)
{
    if(!IsBound(B)||Slot<0||Slot>=6)return false;
    At=Place(B,B.ForgeRig->Center[Slot]);
    Radius=FurnacebackDrive::Radius(Slot)*B.Scale;
    return true;
}
FVector Tip(const FHostile& B,int32 Side)
{
    return IsBound(B)&&Side>=0&&Side<3?Place(B,B.ForgeRig->Mouth[Side]):B.At(94);
}
void Release(FHostile& B)
{
    if(!B.ForgeRig)return;
    auto& R=*B.ForgeRig;
    R.Posed=false;
    for(auto& Slot:R.Piece)
    {
        if(auto* M=Slot.Get())
        {
            if(B.Core==M)B.Core=nullptr;
            for(auto*& L:B.Limb)if(L==M)L=nullptr;
            M->DestroyComponent();
        }
        Slot.Reset();
    }
    B.ForgeRig.Reset();
}
static bool Shadow(int32 Index)
{
    return Index==0||Index==1||Index==2||Index==5||Index==6||
        Index==8||Index==9||Index==19||Index==22||Index==25||Index==28;
}

bool Bind(AField& F,FHostile& B)
{
    if(B.Pursuit.Kind!=1||B.Type!=13||B.ForgeRig||!IsValid(B.Actor)||
        !IsValid(B.Actor->GetRootComponent())||!FMath::IsFinite(B.Scale)||B.Scale<=0||B.Core)return false;
    for(auto* L:B.Limb)if(L)return false;
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Glow)return false;
    B.ForgeRig=MakeShared<FRig>();
    auto& R=*B.ForgeRig;
    for(auto& Light:R.Signal)
    {
        Light=UMaterialInstanceDynamic::Create(Glow,B.Actor);
        if(!Light.IsValid()){Release(B);return false;}
    }
    for(int32 I=0;I<FurnacebackDrive::Count;++I)
    {
        const auto& Part=Castings[I];
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R.Piece[I]=M;
        M->SetupAttachment(B.Actor->GetRootComponent());
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetReceivesDecals(false);
        M->SetCastShadow(Shadow(I));
        if(!ThunderMetal::Pair(*M,Part.Name,Part.Main<0?nullptr:R.Signal[Part.Main].Get(),
            Part.Aux<0?nullptr:R.Signal[Part.Aux].Get()))
        {
            UE_LOG(LogTemp,Warning,TEXT("Furnaceback missing casting %s"),Part.Name);
            Release(B);
            return false;
        }
    }
    B.Core=R.Piece[3].Get();
    for(int32 I=0;I<4;++I)B.Limb[I]=R.Piece[19+3*I].Get();
    B.Actor->SetActorScale3D(FVector(B.Scale));
    Pose(F,B,0,0);
    for(auto& Slot:R.Piece)Slot->RegisterComponent();
    return IsBound(B);
}
static void Enamel(FRig& R,const FPursuitState& S,const FurnacebackDrive::Frame& Frame,int32 Flash)
{
    // Signal changes also have an iris, slide or body cue, independently of
    // luminance. The interrupted vent goes dark as the cold iris takes over.
    const FLinearColor Hues[]={{1.f,.122f,.013f},{1.f,.044f,.009f},{1.f,.37f,.043f},
        {1.f,.73f,.255f},{.47f,.91f,1.f},{.68f,.032f,.01f}};
    for(int32 I=0;I<6;++I)
    {
        auto* MID=R.Signal[I].Get();
        if(!MID)continue;
        int32 Hue=S.Enraged?1:0;
        float Power=Frame.Power[I];
        if(I==1)
        {
            Hue=S.Broken>0?4:2;
            if(S.Tell>0)Power*=.65f;
        }
        if(I==2||I==3)
        {
            const bool Chosen=I==1+S.Side;
            const bool Active=Chosen&&S.Tell>0;
            Hue=Active?3:S.Strike>0&&Chosen?1:5;
            if(!Active&&S.Strike<=0)Power*=.72f;
        }
        if(Flash<100)
        {
            const bool Critical=(I==1&&S.Broken>0)||((I==2||I==3)&&I==S.Side+1&&S.Tell>0);
            Power=Critical?1.16f:FMath::Clamp(Power,.22f,.74f);
        }
        const int32 Gain=FMath::Clamp(FMath::RoundToInt(16*Power),2,53);
        const int32 Key=64*Hue+Gain;
        if(R.Stamp[I]==Key)continue;
        auto Tint=Hues[Hue]*(Gain/16.f);
        Tint.A=1;
        MID->SetVectorParameterValue(TEXT("Color"),Tint);
        R.Stamp[I]=Key;
    }
}

static void Stoke(AField& F,const FHostile& B,FRig& R,const FurnacebackDrive::Frame& Frame,double D2,float Dt)
{
    const auto& Old=R.Previous;
    const auto& S=B.Pursuit;
    if(!R.Posed||Dt<=0||!F.Eye||F.Dead||F.Menu||F.Clear||B.Actor->IsHidden()||
        D2>3200.*3200.||D2<300.*300.||F.OutputCab.Applied.Flash<100||F.Tune[6]<.5f)return;
    // Emission uses the physical top of the two chimneys. No gameplay RNG
    // or extra persistent lights. Avoid filling the slots needed by attacks.
    const bool Fire=S.Strike>0&&Old.Strike<=0;
    const bool Cut=S.Broken>0&&Old.Broken<=0;
    const bool Rising=S.Tell>=.7f&&Old.Tell<.7f;
    const bool Slide=S.Rush>.18f&&Old.Rush<=.18f;
    R.Chimney-=Dt;
    const bool Idle=R.Chimney<=0&&!R.Low;
    if(!(Fire||Cut||Rising||Slide||Idle))return;
    R.Chimney=FMath::Max(.16f,.54f-.22f*S.Tell-(S.Enraged?.12f:0));
    const auto Face=FRotator(0,B.Turn,0);
    const auto Warm=FLinearColor(1.f,.218f,.028f);
    const FVector Drift=Face.RotateVector(FVector(-1,0,0));
    if(Cut)
    {
        const auto At=Place(B,R.Center[FMath::Clamp(S.Side,1,2)]);
        F.Flare(At,Warm*.6f,66,.16f,2,1.29f);
        return;
    }
    for(int32 I=0;I<2;++I)
    {
        if(!(Fire||Slide||Rising)&&I!=R.Stack)continue;
        const auto Port=Slide?Place(B,Position(Frame.J[25+3*I].At)):Place(B,Position(Frame.Flue[I]));
        if(Fire||Rising)F.Flare(Port,Warm*(Fire?.87f:.41f),Fire?80.f:54.f,Fire?.138f:.11f,1,1.4f);
        const int32 Bits=Fire?4:Slide?3:Rising?2:1;
        for(int32 J=0;J<Bits&&F.Sparks.Num()<205;++J)
        {
            const double Spin=R.Clock*7.1+I*1.4+J*2.491;
            const auto Wind=Face.RotateVector(FVector(FMath::Cos(Spin)*66.,FMath::Sin(Spin)*79.,
                (Slide?58.:Fire?169.:114.)+J*29.));
            F.Particle(Port,Wind+Drift*(Slide?350.:91.),FVector(8+J*1.4,2.3,2.3),Slide?.18f:.27f,false);
        }
    }
    R.Stack^=1;
}

void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(B.Pursuit.Kind!=1||!B.ForgeRig||!IsValid(B.Actor))return;
    auto& R=*B.ForgeRig;
    const auto Base=B.At(0);
    const auto Rot=FRotator(0,B.Turn,0);
    B.Actor->SetActorLocationAndRotation(Base,Rot);
    const double D2=FVector::DistSquared(F.GetActorLocation(),Base);
    const bool Low=R.Low?D2>2060.*2060.:D2>2510.*2510.;
    Dt=FMath::Clamp(Dt,0.f,.15f);
    R.Clock+=Dt;
    const auto Heading=Rot.UnrotateVector((B.Pos-B.Prev).GetSafeNormal2D());
    FurnacebackDrive::Motion M;
    M.State=B.Pursuit;
    M.Time=R.Clock;
    const float LocalSpeed=FMath::Clamp(Speed,0.f,4000.f)/B.Scale;
    M.Forward=LocalSpeed*float(Heading.X);
    M.Right=LocalSpeed*float(Heading.Y);
    if(Dt>.00001f&&R.Posed&&B.Pursuit.Arrival<.98f)
    {
        const float YawDelta=FMath::FindDeltaAngleDegrees(R.LastYaw,B.Turn);
        M.Turn=FMath::Clamp(YawDelta*FurnacebackDrive::Rad*FurnacebackDrive::TurnArc/Dt,-255.f,255.f);
        M.Turn*=FMath::Clamp(1-LocalSpeed/164.f,0.f,1.f);
    }
    R.LastYaw=B.Turn;
    if(B.Pursuit.Tell>0)R.Recover=B.Pursuit.Tell;
    else if(B.Pursuit.Broken<=0)R.Recover=0;
    M.Interrupted=R.Recover;
    M.MotionScale=F.Tune[6]<.5f?.28f:1.f;
    const float Pace=(LocalSpeed+FMath::Abs(M.Turn))/FurnacebackDrive::Stride;
    R.Course=FurnacebackDrive::Loop(R.Course+Dt*FMath::Min(Pace,2.6f));
    M.Cycle=R.Course;
    FurnacebackDrive::Frame Frame;
    FurnacebackDrive::Solve(Frame,M);
    for(int32 I=0;I<FurnacebackDrive::Count;++I)
    {
        auto* Part=R.Piece[I].Get();
        if(!Part)continue;
        if(Low!=R.Low)
        {
            ThunderMetal::Detail(*Part,Low);
            if(Shadow(I))Part->SetCastShadow(!Low);
        }
        const auto& J=Frame.J[I];
        Part->SetRelativeTransform(FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),
            Position(J.At),FVector(J.SX,J.SY,J.SZ)));
    }
    R.Low=Low;
    for(int32 I=0;I<6;++I)R.Center[I]=Position(Frame.Centers[I]);
    for(int32 I=0;I<3;++I)R.Mouth[I]=Position(Frame.Tip[I]);
    Enamel(R,B.Pursuit,Frame,F.OutputCab.Applied.Flash);
    Stoke(F,B,R,Frame,D2,Dt);
    R.Previous=B.Pursuit;
    R.Posed=true;
}
}
