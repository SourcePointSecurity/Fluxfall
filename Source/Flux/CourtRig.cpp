#include "FoldedCourt.h"
#include "CourtMotion.h"
#include "Field.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "ThunderMetal.h"

namespace FoldedCourt
{
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Body[CourtMotion::Slots];
    TWeakObjectPtr<UMaterialInstanceDynamic> Sensor,Trim;
    FVector Previous=FVector::ZeroVector;
    FVector Socket[2]={};
    float Phase=0,Weight=0,Heading=0;
    int Iris=-1,Tone=-1;
    bool Low=false;
};

static FVector Point(CourtMotion::V P){return FVector(P.X,P.Y,P.Z);}
static FVector WorldPoint(const FHostile& B,FVector P)
{
    return B.At(0)+FRotator(0,B.Turn,0).RotateVector(P*B.Scale);
}

FVector Face(const FHostile& B)
{
    return IsValid(B.Core)?B.Core->GetComponentTransform().TransformPosition(FVector(5.25,0,.5)):B.At(164);
}
FVector Tip(const FHostile& B,int Side)
{
    return B.Court.Rig&&Side>=0&&Side<2?WorldPoint(B,B.Court.Rig->Socket[Side]):B.At(115);
}

static void Light(const AField& F,FRig& R,const FMember& Unit)
{
    const FLinearColor Dye[]={{.96f,.12f,.045f},{.045f,.82f,.64f},{.69f,.29f,.96f},{1,.46f,.05f}};
    const auto Base=Dye[Unit.Kind-1];
    const float Gain=.47f+.53f*FluxOutput::Signal(F.OutputCab.Applied.Flash);
    const int FaceKey=Unit.Broken>0?0:Unit.Casting?15+FMath::RoundToInt(Unit.Tell*9):7;
    const int ToolKey=Unit.Ward>0?17:Unit.Broken>0?1:4+FMath::RoundToInt(Unit.Tell*10+Unit.Strike*14);
    if(R.Iris!=FaceKey&&R.Sensor.IsValid())
    {
        R.Iris=FaceKey;
        auto Hue=Unit.Casting?FLinearColor(1,.81f,.32f):FMath::Lerp(Base,FLinearColor::White,.21f);
        Hue*=.36f+Gain*FaceKey*.125f;Hue.A=1;
        R.Sensor->SetVectorParameterValue(TEXT("Color"),Hue);
    }
    if(R.Tone!=ToolKey&&R.Trim.IsValid())
    {
        R.Tone=ToolKey;
        auto Hue=Base*(.17f+Gain*ToolKey*.084f);Hue.A=1;
        R.Trim->SetVectorParameterValue(TEXT("Color"),Hue);
    }
}

void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!B.Court.Rig||!IsValid(B.Actor))return;
    FRig& R=*B.Court.Rig;
    const auto& Unit=B.Court;
    const int Count=CourtMotion::Count(Unit.Kind);
    const double Dist=FVector::DistSquared(F.GetActorLocation(),B.Pos);
    const bool Low=R.Low?Dist>1740.*1740.:Dist>2150.*2150.;
    const FVector Aim=Unit.Casting?B.Lock:F.GetActorLocation();
    if(Unit.Strike<=0&&Unit.Broken<=0&&FVector::DistSquared2D(Aim,B.Pos)>1)
        B.Turn=FMath::FixedTurn(B.Turn,float((Aim-B.Pos).Rotation().Yaw),395*Dt);
    const auto Delta=B.Pos-R.Previous;
    R.Previous=B.Pos;
    if(Speed>0&&Dt>0&&Delta.SizeSquared2D()>.001&&Delta.Size2D()<Dt*1150.)
    {
        const float Bearing=float(Delta.Rotation().Yaw)-B.Turn;
        R.Heading=R.Weight<.12f?Bearing:FMath::FixedTurn(R.Heading,Bearing,Dt*960.f);
    }
    R.Weight=FMath::FInterpTo(R.Weight,FMath::Clamp(Speed/105.f,0.f,1.f),Dt,15.f);
    R.Phase=FMath::Fmod(R.Phase+Dt*FMath::Clamp(Speed/(71.f*B.Scale),0.f,5.4f),1.f);
    CourtMotion::Input I;
    I.Kind=Unit.Kind;I.Time=F.Clock+B.Phase;I.LowMotion=F.Tune[6]<.5f;
    I.Phase=R.Phase;I.Heading=R.Heading;I.Walk=R.Weight;
    I.Hit=CourtMotion::Sat(B.Flash/.13f);
    I.Tell=Unit.Tell;I.Strike=Unit.Strike;I.Broken=FMath::Max(Unit.Broken,CourtMotion::Sat(B.Stun*2));
    CourtMotion::Rig Out;
    CourtMotion::Solve(Out,I);
    if(!B.Flying()&&!Low&&F.Nav.Spans.Num())
    {
        bool Different=false;
        for(int N=0;N<2;++N)
        {
            const auto At=WorldPoint(B,Point(Out.Part[15+N].At));
            const auto Floor=F.Nav.OnFloor(At);
            const float Z=float((Floor.Z-B.Pos.Z)/B.Scale);
            if(FMath::Abs(Z)<19.f&&FMath::Abs(Z)>.02f){I.Ground[N]=Z;Different=true;}
        }
        if(Different)CourtMotion::Solve(Out,I);
    }
    B.Actor->SetActorLocationAndRotation(B.At(0),FRotator(0,B.Turn,0));
    for(int J=0;J<Count;++J)if(auto* Mesh=R.Body[J].Get())
    {
        if(Low!=R.Low)
        {
            ThunderMetal::Detail(*Mesh,Low);
            if(J<2)Mesh->SetCastShadow(!Low);
        }
        const auto& M=Out.Part[J];
        Mesh->SetRelativeTransform(FTransform(FRotator(M.Pitch,M.Yaw,M.Roll),Point(M.At),FVector(M.Stretch,1,1)));
    }
    R.Low=Low;
    for(int N=0;N<2;++N)R.Socket[N]=Point(Out.Tip[N]);
    Light(F,R,Unit);
}

bool Bind(AField& F,FHostile& B)
{
    const int K=B.Court.Kind;
    if(!Valid(K)||B.Court.Rig||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    auto* SignalMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!SignalMat)return false;
    auto R=MakeShared<FRig>();
    R->Sensor=UMaterialInstanceDynamic::Create(SignalMat,B.Actor);
    R->Trim=UMaterialInstanceDynamic::Create(SignalMat,B.Actor);
    if(!R->Sensor.IsValid()||!R->Trim.IsValid())return false;
    const TCHAR* Tags[]={TEXT("red"),TEXT("teal"),TEXT("veil"),TEXT("gold")};
    const int Count=CourtMotion::Count(K);
    for(int J=0;J<Count;++J)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Body[J]=Part;
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(J<2);
        Part->SetReceivesDecals(false);
        Part->SetupAttachment(B.Actor->GetRootComponent());
        const FString Key=FString::Printf(TEXT("fold_%s_%s"),Tags[K-1],ANSI_TO_TCHAR(CourtMotion::PartName(K,J)));
        if(!ThunderMetal::Pair(*Part,Key,R->Sensor.Get(),R->Trim.Get()))
        {
            for(auto& Weak:R->Body)if(auto* M=Weak.Get())M->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Folded Court unavailable at %s, retaining ordinary host"),*Key);
            return false;
        }
    }
    B.Actor->SetActorScale3D(FVector(B.Scale));
    B.Actor->SetActorLocationAndRotation(B.At(0),FRotator(0,B.Turn,0));
    for(int J=0;J<Count;++J)R->Body[J]->RegisterComponent();
    B.Core=R->Body[1].Get();
    for(int J=0;J<4;++J)B.Limb[J]=R->Body[7+J].Get();
    B.Court.Rig=R;
    Pose(F,B,0,0);
    return true;
}
}
