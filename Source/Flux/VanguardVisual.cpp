#include "VanguardVisual.h"
#include "SilverLayer.h"
#include "VanguardKinetics.h"
#include "AetherKinetics.h"
#include "Field.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace VanguardVisual
{
static_assert(Count==VanguardKinetics::Count);
bool Install(FRig&,int32,UProceduralMeshComponent&,UMaterialInterface*,UMaterialInstanceDynamic*,UMaterialInstanceDynamic*);
bool PrepareWitness(FRig&,UProceduralMeshComponent&,UProceduralMeshComponent&,UMaterialInterface*);
bool ClassicWitness()
{
    static const bool Old=[](){
        const TCHAR* Cmd=FCommandLine::Get();
        for(const auto* Flag:{TEXT("ClassicWitness"),TEXT("ClassicPatrol"),TEXT("ClassicLieutenants"),
                              TEXT("ClassicMotes"),TEXT("ClassicCombatMotion"),TEXT("BasicRailArt")})
            if(FParse::Param(Cmd,Flag))return true;
        return false;
    }();
    return Old;
}
FVector Muzzle(const FHostile& B)
{
    return B.At(122)+FRotator(0,B.Turn,0).Vector()*32.;
}
FVector Tip(const FHostile& B,int32 Index)
{
    if(!B.PatrolRig.IsValid()||Index<0||Index>1)return Muzzle(B);
    return B.At(0)+FRotator(0,B.Turn,0).RotateVector(B.PatrolRig->Sockets[Index]);
}
bool Bind(AField&,FHostile& B)
{
    const int32 K=B.Patrol.Kind;
    if(K<1||K>4||!IsValid(B.Actor)||!B.Actor->GetRootComponent()||B.PatrolRig.IsValid())return false;
    auto* Paint=FluxSilver::Gear();
    auto* Lamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Paint||!Lamp)return false;
    auto* Iris=UMaterialInstanceDynamic::Create(Lamp,B.Actor);
    auto* Arms=UMaterialInstanceDynamic::Create(Lamp,B.Actor);
    if(!Iris||!Arms)return false;
    const auto Rig=MakeShared<FRig>();
    auto& R=*Rig;
    R.Rank=B.Patrol.Rank;
    R.Style=K;R.Iris=Iris;R.Arms=Arms;
    if(!ClassicWitness())
    {
        for(auto& Lid:R.Leaf)
        {
            Lid=NewObject<UProceduralMeshComponent>(B.Actor);
            Lid->SetCanEverAffectNavigation(false);
            Lid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Lid->SetGenerateOverlapEvents(false);
            Lid->SetCastShadow(false);
            Lid->SetReceivesDecals(false);
        }
        R.Witness=PrepareWitness(R,*R.Leaf[0],*R.Leaf[1],Paint);
        if(!R.Witness)
        {
            for(auto& Lid:R.Leaf){Lid->DestroyComponent();Lid=nullptr;}
            UE_LOG(LogTemp,Warning,TEXT("Witness eye incomplete, using original guild mask %d/%d"),K,R.Rank);
        }
    }
    for(int32 N=0;N<Count;++N)
    {
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R.Part[N]=M;
        M->SetupAttachment(B.Actor->GetRootComponent());
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(N==1||N==5||N==6);
        M->SetReceivesDecals(false);
        if(!Install(R,N,*M,Paint,Iris,Arms))
        {
            for(auto* P:R.Leaf)if(P)P->DestroyComponent();
            for(auto* P:R.Part)if(P)P->DestroyComponent();
            return false;
        }
    }
    for(auto* M:R.Part)M->RegisterComponent();
    if(R.Witness)for(auto* M:R.Leaf){M->SetupAttachment(R.Part[3]);M->RegisterComponent();}
    B.PatrolRig=Rig;
    B.Core=R.Part[3];
    for(int32 N=0;N<4;++N)B.Limb[N]=R.Part[N<2?5+N:9+N];
    return true;
}
static void Retier(FRig& R,int32 Tier)
{
    if(R.Tier==Tier)return;
    R.Tier=Tier;
    if(R.Witness)for(auto* M:R.Leaf)M->SetVisibility(Tier==0);
    for(int32 K=0;K<Count;++K)
    {
        auto* M=R.Part[K];
        const int32 Start=(K==3||K==4||K==15||K==16)?2:1;
        if(M->GetNumSections()<=Start)M->SetVisibility(!Tier);
        else for(int32 S=0;S<M->GetNumSections();++S)M->SetMeshSectionVisible(S,(S>=Start)==(Tier==1));
        if(K==1||K==5||K==6)M->SetCastShadow(!Tier);
    }
}
static void Signal(FRig& R,const VanguardKinetics::FFrame& Frame,const VanguardKinetics::FInput& I,int32 Flash)
{
    const bool Interrupted=I.Broken>0;
    const float Pulse=I.Telling?.08f*FMath::Square(FMath::Sin(I.Age*10.f)):0;
    const int32 Glow=Interrupted?-1:FMath::RoundToInt(12*FMath::Clamp(Frame.Open+Pulse,0.f,1.f));
    const int32 Level=R.Witness?FMath::Clamp(Flash,0,100):0;
    const int32 State=Glow+1+(I.Telling?16:0)+(I.Hurt>.07f?32:0)+Level*64;
    if(State==R.Light||!R.Iris.IsValid()||!R.Arms.IsValid())return;
    R.Light=State;
    static const FLinearColor Hue[]={{.63f,.31f,1.f},{1.f,.416f,.066f},{.082f,.913f,.445f},{1.f,.162f,.107f}};
    static const FLinearColor Ensign[]={{.052f,.905f,.73f},{1.f,.43f,.034f},{.62f,.26f,1.f}};
    const FLinearColor Base=R.Rank?Ensign[R.Rank-1]:Hue[R.Style-1];
    const FLinearColor White(1,.95f,.72f);
    const float U=FMath::Max(0,Glow)/12.f;
    FLinearColor Face=FMath::Lerp(Base,White,I.Hurt>.07f?.95f:I.Telling?.52f+.42f*U:.22f)*(1.95f+U*2.3f);
    FLinearColor Drive=Base*(.41f+2.9f*U);
    if(Interrupted){Face=FLinearColor(.038f,.084f,.1f);Drive=Base*.08f;}
    if(R.Witness)
    {
        // Keep a continuous dark break around the hot center in sun and shade.
        // The warning remains legible even at minimum flash. Arm signals stay stock.
        const float Scale=Level*.01f;
        const bool Blink=I.Hurt>.07f&&Level==100;
        const float Blend=I.Telling?.49f+.33f*U:Blink?.41f:.22f;
        Face=Interrupted?FMath::Lerp(Base,FLinearColor(.09f,.11f,.16f),.62f):
            FMath::Lerp(Base,White,Blend)*(1.08f+.87f*Scale+U*(.69f+.45f*Scale));
    }
    Face.A=Drive.A=1;
    R.Iris->SetVectorParameterValue(TEXT("Color"),Face);
    R.Arms->SetVectorParameterValue(TEXT("Color"),Drive);
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!B.PatrolRig.IsValid()||!IsValid(B.Actor))return;
    auto& R=*B.PatrolRig;
    const FVector At=B.At(0);
    const double D2=FVector::DistSquared(At,F.GetActorLocation());
    Retier(R,D2>2050.*2050.?1:D2<1700.*1700.?0:R.Tier);
    B.Actor->SetActorLocationAndRotation(At,FRotator(0,B.Turn,0));
    VanguardKinetics::FInput I;
    if(R.Rank)
    {
        const FVector Delta=B.Pos-R.Position;
        if(R.Started&&Dt>0&&Speed>0&&Delta.SizeSquared2D()>.001&&Delta.SizeSquared2D()<FMath::Square(double(Dt)*950.))
        {
            const float Desired=float(Delta.Rotation().Yaw)-B.Turn;
            R.Bearing=R.Walk<.08f?Desired:FMath::FixedTurn(R.Bearing,Desired,720.f*Dt);
        }
        R.Position=B.Pos;
        const float Half=AetherGuard::ReachStep(R.Style,FMath::Sin(R.Bearing*MoonStride::Rad));
        R.Step=FMath::Fmod(R.Step+Dt*Speed*(PI/(2*Half)),2.f*PI);
    }
    else R.Step=FMath::Fmod(R.Step+Dt*Speed*.034f,2.f*PI);
    I.Kind=R.Style;I.Age=F.Clock;I.Seed=B.Phase;I.Step=R.Step;I.Move=Speed/260.f;
    I.Strike=B.Strike;I.Hurt=B.Flash;I.Lift=B.Lift;I.Telling=B.Patrol.Telling;
    I.Wind=FMath::Clamp(1-B.Wind/FMath::Max(.001f,B.WindMax),0.f,1.f);
    I.Mending=B.Patrol.Mending;I.Broken=B.Patrol.Broken;I.Run=B.Patrol.Run;
    VanguardKinetics::FFrame Frame;
    VanguardKinetics::Follow(R,I,Dt);
    if(R.Rank)AetherGuard::Pose(Frame,I,R,R.Bearing);
    else VanguardKinetics::Solve(Frame,I,R);
    if(R.Witness)
    {
        const auto Detail=WitnessOptic::Detail(Frame,I,R.Rank,R.Precision,F.OutputCab.Applied.Flash<100);
        if(!R.Tier)for(int32 J=0;J<2;++J)
        {
            const auto& Leaf=Detail.Leaf[J];
            R.Leaf[J]->SetRelativeLocationAndRotation(FVector(Leaf.P.X,Leaf.P.Y,Leaf.P.Z),
                FRotator(Leaf.Pitch,Leaf.Yaw,Leaf.Roll));
        }
    }
    for(int32 K=0;K<Count;++K)
    {
        auto* M=R.Part[K];
        if(R.Tier&&K!=3&&!M->IsVisible())continue;
        const auto& J=Frame.Part[K];
        FQuat Q=FRotator(J.Pitch,J.Yaw,J.Roll).Quaternion();
        if(K==15||K==16)Q=Q*FQuat(FVector::UpVector,FMath::DegreesToRadians(Frame.Twist[K-15]));
        M->SetRelativeTransform(FTransform(Q,FVector(J.P.X,J.P.Y,J.P.Z),FVector(1,1,J.SZ)));
    }
    for(int32 K=0;K<2;++K)
    {
        const auto& P=Frame.Tip[K];R.Sockets[K]=FVector(P.X,P.Y,P.Z);
    }
    Signal(R,Frame,I,F.OutputCab.Applied.Flash);
}
}
