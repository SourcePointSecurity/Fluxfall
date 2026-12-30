#include "ImpactRig.h"
#include "Field.h"
#include "ImpactSeam.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace ImpactRig
{
bool Classic()
{
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicImpact"));
    return Original;
}
static bool Walker(const FHostile& B)
{
    return SightlineVisual::Count(B.Sight.Tier)>0&&ImpactMotion::Role(B.Type)>=0&&!B.Patrol.Kind&&!Classic();
}
void React(const AField& F,FHostile& B,float Amount,bool Critical)
{
    if(Amount>0&&B.Max>0&&Walker(B))
        B.Sight.Pulse.Catch(Amount/B.Max,Critical,ImpactMotion::Heavy(B.Type),F.Tune[6]>.5f);
}

static bool MatchRidge(const FHostile& B,FFall& Fall,float West,float East,float South,float North,
                       float Grade,float& Raise)
{
    // Most actors are on a single plane and never visit the mesh buffers.
    // A discontinuity between decks is not a valid ramp profile.
    const bool AlongX=FMath::Abs(West+East)>FMath::Abs(South+North);
    float Low=(AlongX?West:South)/B.Scale, High=(AlongX?East:North)/B.Scale;
    FVector Uphill=AlongX?FVector::ForwardVector:FVector::RightVector;
    if(Low>High){Swap(Low,High);Uphill=-Uphill;}
    ImpactSeam::FRidge Ground;
    if(!Ground.Init(Low,High,Grade))return false;
    const FVector Direction=Fall.ActorYaw.UnrotateVector(Uphill);
    SightlineMotion::FJoint End[12];
    ImpactMotion::Pose(Fall.Start,1,End);
    ImpactSeam::FFootprint Shape;
    const int32 Count=SightlineVisual::Count(Fall.Start.Tier);
    for(int32 I=0;I<Count+int32(Fall.Implement.IsValid());++I)
    {
        auto* Part=I==Count?Fall.Implement.Get():B.Sight.Part[I];
        const auto Pose=I==Count?RivetArms::Rest(Fall.Grasp,End[11],1):End[I];
        const ImpactSeam::FRows Rows(Pose,float(Direction.X),float(Direction.Y));
        for(int32 Index=0;Index<Part->GetNumSections();++Index)
        {
            if(const auto* Section=Part->GetProcMeshSection(Index))
            {
                for(const auto& Vertex:Section->ProcVertexBuffer)
                {
                    const auto& V=Vertex.Position;
                    Rows.Include(Shape,float(V.X),float(V.Y),float(V.Z));
                }
            }
        }
    }
    const auto Solution=Shape.Solve(Ground);
    if(FMath::Abs(Solution.Raise)>48.f)return false;
    Raise=Solution.Raise*B.Scale;
    const FVector Normal=(FVector::UpVector-Uphill*Solution.Slope).GetSafeNormal();
    Fall.Plane=FQuat::FindBetweenNormals(FVector::UpVector,Normal);
    return true;
}

static void Support(const FFluxNav& Nav,const FHostile& B,FFall& Fall)
{
    const float Scale=B.Scale;
    Fall.Hip=85*Scale;
    Fall.ActorYaw=B.Actor->GetActorQuat();
    const FVector Feet=B.Actor->GetActorLocation()-FVector(0,0,Fall.Hip+Fall.Air);
    Fall.FloorPivot=Feet;
    // A rearward fall needs about one metre of floor. Reuse the conservative
    // movement grid to choose the tucked pose beside a wall or a drop.
    const auto BacksOntoWall=[&](double Y)
    {
        const FVector P=Feet+Fall.ActorYaw.RotateVector(FVector(-95,Y,0)*Scale);
        if(!Nav.Walkable(P))return true;
        return Nav.Spans.Num()>0&&FMath::Abs(P.Z-Nav.OnFloor(P).Z)>34*Scale;
    };
    Fall.Start.Compact=BacksOntoWall(0)||BacksOntoWall(43)||BacksOntoWall(-43);
    if(!Nav.Spans.Num())return;
    const double Floor=Nav.OnFloor(Feet).Z;
    if(FMath::Abs(Feet.Z-Floor)>32.)return;
    const float Radius=68*Scale;
    const auto Offset=[&](double X,double Y)
    {
        return float(Nav.OnFloor(Feet+FVector(X,Y,0)).Z-Floor);
    };
    const auto S=ImpactMotion::Fit(Radius,Offset(-Radius,0),Offset(Radius,0),Offset(0,-Radius),Offset(0,Radius));
    Fall.Stance=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-S.X,-S.Y,1).GetSafeNormal());
    const float Width=ImpactSeam::FRidge::Extent*Scale;
    float Raise=0;
    if(MatchRidge(B,Fall,Offset(-Width,0),Offset(Width,0),Offset(0,-Width),Offset(0,Width),
                  Nav.Layered()?.25f:.30f,Raise))
    {
        Fall.FloorPivot.Z=Floor+Raise;
        Fall.Shift=S.Raise-Raise;
        Fall.Seam=Fall.Tilt=true;
        return;
    }
    Fall.FloorPivot.Z=Floor+S.Raise;
    Fall.Plane=Fall.Stance;
    Fall.Tilt=FMath::Abs(Feet.Z-Fall.FloorPivot.Z)>.01||FMath::Abs(S.X)+FMath::Abs(S.Y)>.0001f;
}
TSharedPtr<FFall> Capture(const AField& F,const FHostile& B,bool Critical)
{
    const bool Razor=B.Type==4&&B.Sight.Pursuit&&B.Sight.Tier>=0&&!Classic()&&!B.Patrol.Kind;
    if((!Walker(B)&&!Razor)||!IsValid(B.Actor)||B.Scale<=.01f)return {};
    auto Fall=MakeShared<FFall>();
    auto& Start=Fall->Start;
    Start.Hard=Critical;
    Start.Type=Razor?0:B.Type;
    Start.Razor=Razor;
    Start.Held=B.Sight.Mount.Armed;
    Fall->Implement=B.Sight.Implement;
    Fall->Grasp=B.Sight.Mount.Palm;
    Start.Pursuit=Start.Type==0&&B.Sight.Pursuit;
    Start.Tier=B.Sight.Tier;
    Start.Calm=F.Tune[6]<=.5f;
    Start.Side=B.Sight.Last[0].Pitch>B.Sight.Last[1].Pitch?1.f:-1.f;
    for(int32 I=0;I<SightlineVisual::Count(Start.Tier);++I)
    {
        if(!IsValid(B.Sight.Part[I]))return {};
        Fall->Part[I]=B.Sight.Part[I];
        // Use authored joint angles directly. Recovering Euler angles from a
        // quaternion can introduce a 180 degree twist on an upraised weapon.
        Start.J[I]=B.Sight.Last[I];
    }
    if(auto* Lamp=B.Sight.Signal.Get())
    {
        Fall->Signal=Lamp;
        Fall->Initial=Lamp->K2_GetVectorParameterValue(TEXT("Color"));
    }
    Fall->FeetSurface=B.Sight.FeetSurface;
    // Subtract the actual rendered lift, not the next navigation sample.
    // This also handles a killing hit between movement and animation.
    if(B.Sight.Body.Air>0||B.Lift>0)
    {
        Fall->Air=FMath::Max(0.f,float(B.Actor->GetActorLocation().Z-B.Pos.Z)-85*B.Scale);
        Fall->Climb=B.Sight.Body.Climb;
    }
    Support(F.Nav,B,*Fall);
    return Fall;
}
void Step(FWreck& W)
{
    auto& Fall=*W.Fall;
    if(Fall.Settled)return;
    const float Time=ImpactMotion::Duration(Fall.Start.Type);
    if(Fall.Tilt||Fall.Air>0)
    {
        // Set the boot plane first. Delay any descent over a crest until
        // the legs have opened and the upper chassis can carry the weight.
        const float A=ImpactMotion::Ease(W.Age/.105f);
        FVector Pivot=Fall.FloorPivot;
        FQuat Plane=Fall.Plane;
        if(Fall.Seam)
        {
            const float Weight=ImpactMotion::Stage(W.Age/Time,.18f,.76f);
            Plane=FQuat::Slerp(Fall.Stance,Fall.Plane,Weight);
            Pivot.Z+=Fall.Shift*(1-(Fall.Shift>0?ImpactMotion::Stage(W.Age/Time,.55f,1.f):Weight));
        }
        const FQuat Tilt=FQuat::Slerp(FQuat::Identity,Plane,A);
        FVector At=FMath::Lerp(W.Start-FVector(0,0,Fall.Hip+Fall.Air),Pivot,double(A));
        At.Z+=RivetArms::Descent(Fall.Air,Fall.Climb,W.Age);
        W.Body->SetActorLocationAndRotation(At+Tilt.RotateVector(FVector(0,0,Fall.Hip)),Tilt*Fall.ActorYaw);
    }
    SightlineMotion::FJoint J[12];
    ImpactMotion::Pose(Fall.Start,W.Age,J);
    if(Fall.FeetSurface.Rate>0&&W.Age<.105f)
        RailSoles::Set(Fall.FeetSurface,Fall.Start.Type,Fall.Start.Tier,J,1-ImpactMotion::Ease(W.Age/.105f));
    for(int32 I=0;I<SightlineVisual::Count(Fall.Start.Tier);++I)
    {
        if(auto* Part=Fall.Part[I].Get())
        {
            const auto& P=J[I];
            Part->SetRelativeTransform(FTransform(FRotator(P.Pitch,P.Yaw,P.Roll),
                FVector(P.X,P.Y,P.Z),FVector(1,1,P.Stretch)));
        }
    }
    if(auto* Implement=Fall.Implement.Get())
    {
        const auto Grip=RivetArms::Rest(Fall.Grasp,J[11],W.Age/Time);
        Implement->SetRelativeTransform(FTransform(FRotator(Grip.Pitch,Grip.Yaw,Grip.Roll),
            FVector(Grip.X,Grip.Y,Grip.Z)));
    }
    const int32 StepLevel=FMath::RoundToInt(8*(1-ImpactMotion::Stage(W.Age,.025f,.34f)));
    if(StepLevel!=Fall.Level)
    {
        Fall.Level=StepLevel;
        if(auto* Lamp=Fall.Signal.Get())
            Lamp->SetVectorParameterValue(TEXT("Color"),Fall.Initial*(.035f+.965f*StepLevel/8));
    }
    Fall.Settled=W.Age>=Time;
}
}
