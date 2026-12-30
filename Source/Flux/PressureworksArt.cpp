#include "Pressureworks.h"
#include "Field.h"
#include "RailArt.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Pressureworks
{
namespace Workshop
{
static constexpr const TCHAR* Files[][Pieces]={
    {TEXT("springworks_jack_foot"),TEXT("springworks_jack_fork"),TEXT("springworks_jack_head"),TEXT("springworks_jack_catch")},
    {TEXT("springworks_bell_foot"),TEXT("springworks_bell_yoke"),TEXT("springworks_bell_bell"),TEXT("springworks_bell_tongue")},
    {TEXT("springworks_reel_foot"),TEXT("springworks_reel_bow"),TEXT("springworks_reel_flywheel"),TEXT("springworks_reel_cap")}
};
static const FVector Pivot[][Pieces]={
    {{0,0,11},{0,0,56},{0,0,61},{-11,0,95}},
    {{0,0,8},{0,0,59},{0,0,73},{0,0,35}},
    {{0,0,13},{0,0,75},{0,0,84},{0,0,142}}
};
static constexpr float Radii[][Pieces]={{0,24,27,16},{0,26,24,12},{0,34,41,26}};
bool Still(const AField& F){return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;}
void ReflectPart(AField& F,FRun& R,FFragment& Part,const FHitResult& Contact)
{
    const FVector N=Contact.Normal;
    const double Speed=Part.Velocity|N;
    ++Part.Bounces;
    if(Contact.bStartPenetrating||Speed>=0||Part.Bounces>3){
        Part.Rest=true;return;
    }
    Part.Position=Contact.Location+N*.85;
    const FVector Tangent=Part.Velocity-N*Speed;
    Part.Velocity=.62*Tangent-N*(.39*Speed);
    Part.Spin=Part.Spin*.53;
    if(Part.Velocity.SizeSquared()<96.*96.)Part.Rest=true;
    if(Speed< -170.&&R.Clatter<=0){
        R.Clatter=.135f;
        FluxWorldSound(F.GetWorld(),1214,Contact.ImpactPoint,.26f,1330);
    }
}
}
FLinearColor Light(EKind K)
{
    return K==EKind::Jack?FLinearColor(2.23f,.63f,.035f):
        K==EKind::Bell?FLinearColor(.10f,1.65f,1.94f):FLinearColor(1.01f,.22f,2.47f);
}
bool Assemble(AField& F,FMachine& M,FVector At,float Heading)
{
    auto* A=F.GetWorld()->SpawnActor<AActor>();
    if(!A)return false;
    A->SetActorEnableCollision(false);A->SetActorTickEnabled(false);
    auto* Root=NewObject<USceneComponent>(A);
    Root->SetCanEverAffectNavigation(false);
    A->SetRootComponent(Root);Root->RegisterComponent();
    A->SetActorLocationAndRotation(At,FRotator(0,Heading,0));
    M.Parent=A;M.Source=At;
    const int K=int(M.Kind);
    for(int J=0;J<Pieces;++J){
        auto& Part=M.Part[J];
        auto* Mesh=NewObject<UProceduralMeshComponent>(A);
        Part.Model=Mesh;
        Mesh->SetupAttachment(Root);Mesh->SetRelativeLocation(Workshop::Pivot[K][J]);
        auto* Lamp=RailArt::Load(Mesh,Workshop::Files[K][J],Light(M.Kind)*.55f,0.f,true);
        if(!Mesh->GetNumSections()||!Lamp){A->Destroy();return false;}
        Part.Lamp=Lamp;Part.Radius=Workshop::Radii[K][J];
        Mesh->SetCastShadow(J==1||J==2);Mesh->RegisterComponent();
    }
    return true;
}
void Idle(AField& F,FMachine& M)
{
    if(F.Age<M.Next)return;
    const double D2=FVector::DistSquared(F.GetActorLocation(),M.Source);
    M.Next=F.Age+(D2>3000.*3000.?.31f:D2>1400.*1400.?.083f:.035f);
    if(D2>3200.*3200.)return;
    const auto Joints=Gear(M.Kind,F.Age+M.Source.X*.000318309886,Workshop::Still(F));
    const auto Tint=Light(M.Kind)*Joints.Lamp*FluxOutput::Signal(F.OutputCab.Applied.Flash);
    for(int J=2;J<Pieces;++J){
        const bool Main=J==2;
        auto* Mesh=M.Part[J].Model.Get();if(!Mesh)return;
        auto P=Workshop::Pivot[int(M.Kind)][J];
        FRotator Angles=FRotator::ZeroRotator;
        switch(M.Kind){
        case EKind::Jack:
            if(Main)P.X+=Joints.Piston;else Angles.Pitch=Joints.Lock;
            break;
        case EKind::Bell:
            if(Main)Angles.Roll=Joints.Skirt;
            else {P.Y+=Joints.Clapper;Angles.Roll=Joints.Counter;}
            break;
        case EKind::Reel:
            if(Main)Angles.Pitch=Joints.Wheel;
            else {P.Z+=Joints.Hood;Angles.Pitch=Joints.Rock;}
            break;
        }
        Mesh->SetRelativeLocationAndRotation(P,Angles);
        if(auto* Lamp=M.Part[J].Lamp.Get())Lamp->SetVectorParameterValue(TEXT("Color"),Tint);
    }
}
void Split(AField& F,FMachine& M)
{
    // Pin the plinth and detach the thrown pieces. Every piece keeps the
    // same actor owner so a retry can retire everything in one operation.
    M.Reduced=Workshop::Still(F)||FVector::DistSquared(F.GetActorLocation(),M.Source)>3000.*3000.;
    M.Here=M.Source+FVector(0,0,M.Kind==EKind::Reel?84:M.Kind==EKind::Bell?73:61);
    const auto Side=FVector::CrossProduct(FVector::UpVector,M.Heading);
    for(int J=0;J<Pieces;++J){
        auto& Part=M.Part[J];
        auto* Mesh=Part.Model.Get();if(!Mesh)continue;
        const bool Live=J==2&&M.Kind!=EKind::Bell;
        if(auto* Lamp=Part.Lamp.Get())
            Lamp->SetVectorParameterValue(TEXT("Color"),Light(M.Kind)*(Live?.72f:.096f)*FluxOutput::Signal(F.OutputCab.Applied.Flash));
        if(!J)continue;
        const auto Pose=Mesh->GetComponentTransform();
        Part.Position=Pose.GetLocation();Part.Facing=Pose.Rotator();
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetWorldTransform(Pose);
        if(Live)continue;
        if(M.Reduced){Mesh->SetVisibility(false);Part.Rest=true;continue;}
        const int S=J==1?-1:1;
        Part.Velocity=M.Heading*(J==2?168.:-85.)+Side*(J==2?24.:S*172.)+FVector(0,0,232+63*J);
        Part.Spin=FRotator(141.+39.*J,97.*S,-88.*S);
        Mesh->SetCastShadow(false);
    }
    if(!M.Reduced){
        F.Flare(M.Here,Light(M.Kind),61,.19f,1);
        F.Burst(M.Here,5,M.Kind!=EKind::Jack);
    }
    FluxWorldSound(F.GetWorld(),1210+int(M.Kind),M.Here,.59f,3100);
}
void Fragments(AField& F,FRun& R,FMachine& M,float Dt)
{
    if(M.Clock>=RestLife){
        if(auto* A=M.Parent.Get())A->Destroy();
        M.Parent.Reset();return;
    }
    const bool Gentle=M.Reduced||Workshop::Still(F);
    const auto Ignore=FCollisionQueryParams(NAME_None,false,&F);
    for(int J=0;J<Pieces;++J){
        auto& Part=M.Part[J];
        auto* Mesh=Part.Model.Get();if(!Mesh)continue;
        if(M.Clock>=RestLife-.24f)Mesh->SetWorldScale3D(FVector(FMath::Max(.02f,(RestLife-M.Clock)/.24f)));
        if(!J)continue;
        if(J==2&&M.Kind!=EKind::Bell){
            Mesh->SetVisibility(M.Live);
            if(M.Live){
                const FRotator A=FRotator(M.Kind==EKind::Reel?-double(M.Cycle):0.,M.Heading.Rotation().Yaw,0.);
                Mesh->SetWorldLocationAndRotation(M.Here,A);
            }
            continue;
        }
        if(Gentle){Mesh->SetVisibility(false);Part.Rest=true;continue;}
        if(Part.Rest)continue;
        const double Fall=F.GetWorld()->GetGravityZ();
        const auto End=Part.Position+Part.Velocity*Dt+FVector(0,0,.5*Fall*Dt*Dt);
        FHitResult Hit;
        const bool Block=F.GetWorld()->SweepSingleByChannel(Hit,Part.Position,End,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(Part.Radius),Ignore);
        const double Travel=Dt*(Block?Hit.Time:1.);
        Part.Velocity.Z+=Fall*Travel;
        Part.Facing=(Part.Facing+Part.Spin*Travel).GetNormalized();
        if(Block){Workshop::ReflectPart(F,R,Part,Hit);++R.Debris;}
        else Part.Position=End;
        if(Part.Position.Z< -80.){Mesh->SetVisibility(false);Part.Rest=true;}
        Mesh->SetWorldLocationAndRotation(Part.Position,Part.Facing);
    }
}
}

