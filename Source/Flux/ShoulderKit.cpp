#include "ShoulderKit.h"
#include "Field.h"
#include "Finish.h"
#include "VectorRig.h"
#include "WorkshopRig.h"
#include "OpticMount.h"
#include "AuroraRender.h"
#include "OutputRules.h"
#include "PrismRules.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/Actor.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);
void FluxRetireStudioIron(UProceduralMeshComponent& Mesh,int32 Model);
namespace Outland
{
static_assert(FShoulderKit::Main==int32(FWorkshopRig::Count));
static_assert(FShoulderKit::Prisms==FShoulderKit::Aux+FWorkshopRig::AuxCount);
static_assert(PrismHardware::SlotCount==2);

bool FShoulderKit::Enabled()
{
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicShoulderKit"));
    return !Original;
}
FShoulderKit::FFitting FShoulderKit::FFitting::Worn(const UFluxSave& P)
{
    return {P.Equipped,P.Gun().Model,Enamel::Index(&P,P.Equipped),P.PrismKit(P.Equipped),
            P.Bench.Get(P.Equipped),FAuroraRig::InstrumentPreview(P,P.Equipped)!=nullptr};
}
bool FShoulderKit::Matches(const UFluxSave& P)const
{
    if(!Enabled())return true;
    if(!(Worn==FFitting::Worn(P)))return false;
    for(const auto& Ref:Mounts)
    {
        if(Ref.IsStale())return false;
        if(const auto* C=Ref.Get())
            if(!C->IsRegistered()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
               C->IsSimulatingPhysics()||!C->GetAttachParent()||C->GetAttachParent()->GetOwner()!=C->GetOwner())return false;
    }
    return true;
}
UProceduralMeshComponent* FShoulderKit::Require(UProceduralMeshComponent& Rifle,int32 Slot)
{
    if(auto* C=Mounts[Slot].Get())return C;
    auto* C=NewObject<UProceduralMeshComponent>(Rifle.GetOwner(),NAME_None,RF_Transient);
    C->SetupAttachment(&Rifle);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetGenerateOverlapEvents(false);
    C->SetCastShadow(Slot==Optic||Slot==FWorkshopRig::Stock||Slot==FWorkshopRig::Muzzle);
    C->SetReceivesDecals(false);
    C->SetVisibility(false);
    C->ComponentTags.Add(FName(TEXT("FluxFieldKit")));
    C->ComponentTags.Add(FName(*FString::Printf(TEXT("FluxMount%02d"),Slot)));
    C->RegisterComponent();
    Mounts[Slot]=C;
    return C;
}
void FShoulderKit::Dismiss(int32 Slot)
{
    if(auto* C=Mounts[Slot].Get())C->DestroyComponent();
    Mounts[Slot].Reset();
}
void FShoulderKit::Bind(AField& F,UProceduralMeshComponent& Rifle,const FFitting& Next)
{
    const auto& P=*F.P;
    const auto Read=[&](int32 Station){return BenchRules::Read(Next.Design,Station);};
    const int32 Model=Next.Model;
    const bool Swap=Model!=Worn.Model;
    const bool NewOptic=Swap||Read(BenchRules::Optic)!=BenchRules::Read(Worn.Design,BenchRules::Optic)||
        Read(BenchRules::Tint)!=BenchRules::Read(Worn.Design,BenchRules::Tint)||
        Prism::Part(Next.Prism,0)!=Prism::Part(Worn.Prism,0);
    const bool Receiver=NewOptic||Next.Gun!=Worn.Gun||Next.Finish!=Worn.Finish||Next.Unique!=Worn.Unique;
    if(Receiver)FFluxVectorRig::Receiver(&Rifle,&P,Model,Next.Finish,Next.Gun);
    if(Next.Gun!=Worn.Gun||Read(BenchRules::Charm)!=BenchRules::Read(Worn.Design,BenchRules::Charm))Charm.Close();
    for(int S=0;S<Main;++S)
    {
        const int Item=Read(S);
        if(!Swap&&BenchRules::Read(Worn.Design,S)==Item)continue;
        if(Item)FWorkshopRig::MountDisplay(Require(Rifle,S),Model,S,Item);
        else Dismiss(S);
    }
    for(int S=0;S<FWorkshopRig::AuxCount;++S)
    {
        const int Slot=BenchRules::Legacy+S;
        if(!Swap&&BenchRules::Read(Worn.Design,Slot)==Read(Slot))continue;
        if(Read(Slot))FWorkshopRig::AuxDisplay(Require(Rifle,Aux+S),Model,S,Read(Slot));
        else Dismiss(Aux+S);
    }
    if(NewOptic)
    {
        if(Prism::Part(Next.Prism,0)||!FOpticMount::Display(*Require(Rifle,Optic),*Require(Rifle,Optic+1),
                Model,Read(BenchRules::Optic),Read(BenchRules::Tint)))
        {
            Dismiss(Optic);
            Dismiss(Optic+1);
        }
        else if(!Mounts[Optic+1]->GetNumSections())Dismiss(Optic+1);
    }
    const auto* Seat=PrismHardware::Find(PrismHardware::Resolve(Model));
    for(int S=0;S<2;++S)
    {
        const int Slot=Prisms+2*S;
        const int Part=Seat?Prism::Part(Next.Prism,S):0;
        auto& Link=Links[S];
        if(!Part)
        {
            Dismiss(Slot);
            Dismiss(Slot+1);
            Link=PrismHardware::FModule{};
            continue;
        }
        auto* Piece=Require(Rifle,Slot);
        auto* Bracket=Require(Rifle,Slot+1);
        if(!Bracket->GetNumSections())FluxLoadMesh(Bracket,TEXT("prism_shoe"));
        if(Link.Part!=Part)Link.Change(Piece,Part);
        Piece->SetRelativeTransform(Seat->Local(S!=0,false));
        Bracket->SetRelativeTransform(Seat->Local(S!=0,true));
        Piece->SetVisibility(true);Bracket->SetVisibility(true);
    }
    if(Receiver&&(Mounts[Optic].IsValid()||Links[0].Part))FluxRetireStudioIron(Rifle,Model);
    // The muzzle follows the survey socket on the barrel axis. Use bounds
    // for the *length* of an extension, never the top of an optic or charm.
    Exit=FWorkshopRig::Socket(Model,FWorkshopRig::Muzzle).GetLocation();
    if(auto* M=Mounts[FWorkshopRig::Muzzle].Get())
        Exit.X=FMath::Max(Exit.X,M->CalcBounds(M->GetRelativeTransform()).GetBox().Max.X);
    Exit.X=FMath::Clamp(Exit.X,12.,160.);
    Swing=Velocity=0.;
    Worn=Next;
}
void FShoulderKit::Stow()
{
    Swing=Velocity=0.;
    Charm.Hide();
}
void FShoulderKit::Update(AField& F,UProceduralMeshComponent& Rifle,double& Barrel,float Dt,float Kick,float Aim,float Reload)
{
    const auto& P=*F.P;
    const auto Next=FFitting::Worn(P);
    if(!(Next==Worn))Bind(F,Rifle,Next);
    Barrel=Exit.X;
    const bool Motion=F.Tune[6]>.01f;
    const float Shot=Motion?FMath::Clamp(Kick,0.f,1.f):0.f;
    const float Scope=Motion?FMath::Clamp(Aim,0.f,1.f):0.f;
    const int Sling=Aux+BenchRules::Sling-BenchRules::Legacy;
    if(Motion&&Mounts[Sling].IsValid())
    {
        const double Walk=FMath::Min(F.GetVelocity().Size2D()/200.,2.5);
        const double Force=-6.*Shot+(Reload>0?5.:0.)+Walk*FMath::Sin(F.Age*10.);
        double Remaining=FMath::Clamp(double(Dt),0.,.08);
        while(Remaining>0.)
        {
            const double Step=FMath::Min(Remaining,1./120.);
            Velocity+=((Force-Swing)*360.-17.*Velocity)*Step;
            Swing=FMath::Clamp(Swing+Velocity*Step,-8.,8.);
            Remaining-=Step;
        }
    }
    else Swing=Velocity=0.;
    for(int S=0;S<FWorkshopRig::AuxCount;++S)
    {
        auto* Piece=Mounts[Aux+S].Get();
        if(!Piece)continue;
        const auto Pose=FWorkshopRig::AuxSocket(Worn.Model,S,Shot,Scope,float(Swing));
        if(!Piece->GetRelativeTransform().Equals(Pose,.0001))Piece->SetRelativeTransform(Pose);
    }
    const float Bright=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    for(int S=0;S<2;++S)if(Links[S].Part)
    {
        const float Pulse=S?FMath::Clamp((F.Prism.PulseUntil-F.Age)/.48f,0.f,1.f):float(F.Prism.Shot.RailReady);
        Links[S].Material(Links[S].Part,P.PrismGold(Links[S].Part),2.35f+Bright*Pulse*(S?4.2f:1.1f));
    }
    const int32 Item=BenchRules::Read(Worn.Design,BenchRules::Charm);
    if(Item)Charm.Tick(F,Dt,Worn.Model,Item,&Rifle,F.Prism.Shot.RailReady);
}
}
