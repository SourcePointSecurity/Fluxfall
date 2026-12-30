#include "WildhuntVisual.h"
#include "WildhuntForge.h"
#include "Wildhunt.h"
#include "Field.h"
#include "ArcCombat.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace WildhuntVisual
{
namespace Mechanism
{
static float Smooth(float X)
{
    const float T=FMath::Clamp(X,0.f,1.f);
    return T*T*(3.f-2.f*T);
}

// Match Wildhunt::Detail::Charge, including the linear post-shot extension.
static float Charge(const FHostile& B)
{
    const float Duration=Wildhunt::Tell(B.Type);
    if(B.Wind<=0)return FMath::Clamp(B.Strike/.34f,0.f,1.f);
    return Smooth((Duration-B.Wind)/(Duration-(B.Type==Wildhunt::Sentry?Wildhunt::AimFreeze:0.f)));
}

static UProceduralMeshComponent* Make(FHostile& B,const TCHAR* File,UProceduralMeshComponent* Duplicate=nullptr)
{
    auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
    Part->SetupAttachment(B.Actor->GetRootComponent());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    // Structural shadows remain on the body. Suppress repeated small moving casters.
    Part->SetCastShadow(false);
    if(Duplicate)
    {
        for(int32 I=0;I<Duplicate->GetNumSections();++I)
        {
            if(auto* Section=Duplicate->GetProcMeshSection(I))
            {
                Part->SetProcMeshSection(I,*Section);
                Part->SetMaterial(I,Duplicate->GetMaterial(I));
            }
        }
    }
    else
    {
        FluxLoadMesh(Part,FString(File));
        Forge::Plate(*Part);
    }
    Part->RegisterComponent();
    if(!Part->GetNumSections())UE_LOG(LogTemp,Warning,TEXT("Wildhunt missing visual %s"),File);
    return Part;
}

static void Signal(FHostile& B,UProceduralMeshComponent* Part)
{
    // The optic has blue rail lights AND a pink sight. Address the
    // actual sight by hue, never by section order or map iteration.
    for(int32 I=0;I<Part->GetNumSections();++I)
    {
        auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
        if(!M)continue;
        const FLinearColor C=M->K2_GetVectorParameterValue(TEXT("Color"));
        const bool Match=B.Type==Wildhunt::Prism?C.B>2.f&&C.G>C.R:C.R>2.f&&C.B>C.G;
        if(Match){B.Visual.Signal=M;break;}
    }
}

static void Light(FHostile& B,float Bright,bool Locked=false)
{
    const int32 Step=FMath::Clamp(FMath::RoundToInt(Forge::Intensity(B,Bright)*8),0,104);
    const int32 Code=Step+(Locked?128:0);
    if(B.Visual.LightCode==Code)return;
    B.Visual.LightCode=Code;
    if(auto* M=B.Visual.Signal.Get())
    {
        const FLinearColor Tint=Locked?FLinearColor(1.f,.19f,.022f):
            B.Type==Wildhunt::Prism?FLinearColor(.063f,.776f,1.f):FLinearColor(1.f,.037f,.418f);
        M->SetVectorParameterValue(TEXT("Color"),Tint*(Step*.125f));
    }
}

static void Move(USceneComponent* Part,FVector Loc,double Pitch=0,double Yaw=0,double Roll=0)
{
    Part->SetRelativeLocationAndRotation(Loc,FRotator(Pitch,Yaw,Roll));
}

static void Guard(FHostile& B,float W,float Walk,float C,float Kick,float Hurt,float Age,bool Owns)
{
    const float Swing=FMath::Sin(W)*Walk;
    const float Step=FMath::Cos(W)*Walk;
    const bool Link=B.Hunt.Linked&&(B.Wind>0||B.Strike>0);
    const float LinkStrength=Owns?1.f:Link?C:0.f;
    const float Ready=Owns?1.f:C;
    const float Heave=1.5f*FMath::Sin(2*W)*Walk;
    Move(B.Visual.Trunk,FVector(-2*Kick,0,Heave-1.8f*Hurt),-4*Kick+4*Hurt,3*Swing,-1.4f*Step);
    Move(B.Core,FVector(13,0,44),-3*Hurt,-2*Swing);
    for(int32 I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        const float Pitch=Side*16*Swing;
        float S,A;
        FMath::SinCos(&S,&A,FMath::DegreesToRadians(Pitch));
        // Height of the lower toe/heel on this sole. Keep the support leg planted.
        const float Sole=(5.f-(Pitch>0?21.f:-21.f))*S-79.f*A;
        Move(B.Limb[I],FVector(0,Side*19,-106-Sole+7*FMath::Max(0.f,Side*Step)),Pitch);
    }
    Move(B.Limb[2],FVector(-3*Kick*LinkStrength,-40,15+Heave),
        -5+25*Ready-4*Hurt,-10+10*Ready,4*(1-Ready)-6*LinkStrength);
    const float Fire=Link?0.f:C;
    Move(B.Limb[3],FVector(Link?0:-7*Kick,40,15+Heave),-24*(1-Fire)+11*Kick+3*Swing);
    const float Pulse=1.3f*LinkStrength*(1+FMath::Sin(Age*9));
    Light(B,(B.Stun>0||B.Disrupt>0)?1.f:2.4f+Pulse+5.f*LinkStrength+1.4f*C);
}

static void Skitter(FHostile& B,float W,float Walk,float C,float Kick,float Hurt)
{
    const float S=FMath::Sin(W),A=FMath::Cos(W);
    const float Crouch=(B.Hunt.Hiding?2.5f:0.f)*(1-C);
    Move(B.Visual.Trunk,FVector(-1.6f*Kick,0,1.5f*Walk*S*A-Crouch-3*Kick),
        2*Walk*S-4*Kick,0,-3*Walk*A+5*Hurt);
    Move(B.Core,FVector(31,0,4),-4*Kick,0,4*Walk*S-3*Hurt);
    Move(B.Visual.Extra[2],FVector(-22,0,6-3*Kick),13-33*C+18*Kick+3*Crouch,0,3*Hurt);
    // Tripods alternate. Use one sine pair for all six yaw pivots.
    for(int32 I=0;I<6;++I)
    {
        const int32 Row=I/2;
        const float Side=I%2?1.f:-1.f;
        const float Group=Row==1?-Side:Side;
        const float Lift=Walk*FMath::Max(0.f,A*Group);
        auto* Leg=I<4?B.Limb[I]:B.Visual.Extra[I-4];
        Move(Leg,FVector(24-24*Row,Side*16,3*Lift),6*Lift,
            Side*(48+42*Row-14*Walk*S*Group+3*C*(Row-1)));
    }
    Light(B,(B.Stun>0||B.Disrupt>0)?1.f:2.25f+7*C*C+2*Kick);
}

static void Scope(FHostile& B,float W,float Walk,float C,float Kick,float Hurt)
{
    const bool Fixed=B.Hunt.Locked&&B.Wind>0;
    const float Still=Fixed?0.f:1-C;
    const float S=FMath::Sin(W)*Still;
    const float Bank=FMath::Clamp(B.Strafe,-1.f,1.f)*Walk*Still;
    Move(B.Visual.Trunk,FVector(-6*Kick,0,-1.5f*Hurt),7*Kick-4*Walk*Still,0,5*S+9*Bank+4*Hurt);
    // Keep the lens on Sample(3) throughout the draw and recoil. The optical
    // tube retracts through the housing as the shot decays instead of bobbing.
    Move(B.Core,FVector(17+12*C,0,0),0,0,4*S);
    Move(B.Limb[2],FVector(-18,0,-7),-5+15*C+6*FMath::Sin(2*W)*Still-17*Kick,0,-9*Bank);
    for(int32 I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        Move(B.Limb[I],FVector(-3*Kick,27*Side,0),0,Side*(-9-13*C),
            Side*(8+12*S-27*C+18*Kick)+8*Bank);
    }
    Light(B,(B.Stun>0||B.Disrupt>0)?1.f:Fixed?7.6f:2.6f+6*C*C+2.7f*Kick,Fixed);
}
}

bool Bind(FHostile& B)
{
    if(!Wildhunt::New(B.Type)||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    if(B.Visual.Trunk)return true;
    using Mechanism::Make;
    UProceduralMeshComponent* Trunk=nullptr;
    if(B.Type==Wildhunt::Prism)
    {
        Trunk=Make(B,TEXT("prism_body"));
        B.Core=Make(B,TEXT("prism_core"));
        auto* Leg=Make(B,TEXT("prism_leg"));
        B.Limb[0]=Leg;
        B.Limb[1]=Make(B,TEXT("prism_leg"),Leg);
        auto* Shield=Make(B,TEXT("prism_shield"));
        B.Limb[2]=Shield;
        B.Limb[3]=Make(B,TEXT("prism_cannon"));
        Mechanism::Signal(B,Shield);
    }
    else if(B.Type==Wildhunt::Weevil)
    {
        Trunk=Make(B,TEXT("weevil_body"));
        B.Core=Make(B,TEXT("weevil_core"));
        auto* Leg=Make(B,TEXT("weevil_leg"));
        B.Limb[0]=Leg;
        for(int32 I=1;I<4;++I)B.Limb[I]=Make(B,TEXT("weevil_leg"),Leg);
        for(int32 I=0;I<2;++I)B.Visual.Extra[I]=Make(B,TEXT("weevil_leg"),Leg);
        auto* Pod=Make(B,TEXT("weevil_pod"));
        B.Visual.Extra[2]=Pod;
        Mechanism::Signal(B,Pod);
    }
    else
    {
        Trunk=Make(B,TEXT("sentry_body"));
        auto* Optic=Make(B,TEXT("sentry_core"));
        B.Core=Optic;
        B.Limb[0]=Make(B,TEXT("sentry_left"));
        B.Limb[1]=Make(B,TEXT("sentry_right"));
        B.Limb[2]=Make(B,TEXT("sentry_tail"));
        Mechanism::Signal(B,Optic);
    }
    Trunk->SetCastShadow(true);
    B.Visual.Trunk=Trunk;
    Forge::Attach(B);
    Pose(B,0,0,0,B.Pos+FVector(-100,0,0));
    return true;
}

bool Pose(FHostile& B,float Dt,float Speed,float Age,const FVector& Target,bool PanelOwner)
{
    if(!Wildhunt::New(B.Type))return false;
    if(!B.Visual.Trunk||!IsValid(B.Actor))return true;
    const bool Air=B.Type==Wildhunt::Sentry;
    const bool Fixed=Air&&B.Wind>0&&B.Hunt.Locked;
    const float C=Mechanism::Charge(B);
    const float Scale=FMath::Max(.05f,B.Scale);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/Wildhunt::Speed(B.Type),0.f,1.f),Dt,14);
    const float Walk=(B.Stun>0?0.f:B.Stride)*(1-C);
    const float Frequency=B.Type==Wildhunt::Weevil?.047f:.037f;
    B.Phase=FMath::Fmod(B.Phase+Dt*(Air?2.85f:Speed*Frequency/Scale),2*PI);
    B.Lift=(Wildhunt::RestLift(B.Type)+(Air&&!Fixed?18*FMath::Sin(B.Phase)*(1-C):0))*B.Scale;
    if(!Fixed)
    {
        const FVector Delta=(B.Wind>0?B.Lock:Target)-B.Pos;
        if(Delta.SizeSquared2D()>1)
            B.Turn=FMath::FixedTurn(B.Turn,float(Delta.Rotation().Yaw),Dt*370);
    }
    B.Actor->SetActorLocationAndRotation(Wildhunt::Body(B),FRotator(0,B.Turn,0));
    const float AgeAfter=.34f-FMath::Clamp(B.Strike,0.f,.34f);
    const float Kick=Mechanism::Smooth(AgeAfter/.055f)*(1-Mechanism::Smooth((AgeAfter-.055f)/.235f));
    const float Hurt=FMath::Max(Mechanism::Smooth(B.Flash/.13f),B.Stun>0?.84f:0.f);
    if(B.Type==Wildhunt::Prism)Mechanism::Guard(B,B.Phase,Walk,C,Kick,Hurt,Age,PanelOwner);
    else if(B.Type==Wildhunt::Weevil)Mechanism::Skitter(B,B.Phase,Walk,C,Kick,Hurt);
    else Mechanism::Scope(B,B.Phase,Walk,C,Kick,Hurt);
    Forge::Animate(B,Dt,Walk,C,Kick,Hurt,PanelOwner,Target);
    return true;
}

FVector Projector(const FHostile& B)
{
    return B.Type==Wildhunt::Prism&&IsValid(B.Actor)&&B.Limb[2]?
        B.Limb[2]->GetComponentTransform().TransformPosition(FVector(42.5,-6,0)):Wildhunt::Muzzle(B);
}

FVector Eye(const FHostile& B)
{
    return Wildhunt::Sample(B,3).Center;
}

void Release(FHostile& B)
{
    if(!Wildhunt::New(B.Type))return;
    // Wrecks retain actor ownership. Freeze at death instead of removing the mesh.
    if(B.Visual.Trunk)Mechanism::Light(B,.3f);
    Forge::Retire(B);
    B.Visual=FRig{};
    B.Core=nullptr;
    for(auto& Limb:B.Limb)Limb=nullptr;
}
}

