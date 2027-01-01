#include "RivetAction.h"
#include "MachinedPose.h"
#include "Gunplay.h"
#include "StudioMotion.h"
#include "Finish.h"
#include "Misc/Paths.h"
#include "VectorRig.h"
#include "Field.h"
#include "Carillon.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Rivet
{
static UProceduralMeshComponent* Piece(AField& F,bool Local)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->SetReceivesDecals(false);
    Mesh->SetVisibility(false);
    if(Local)
    {
        Mesh->SetupAttachment(F.Weapon.Get());
        if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
            Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    }
    Mesh->RegisterComponent();
    return Mesh;
}
static FLinearColor Tint(EFeed Feed)
{
    switch(Feed)
    {
        case EFeed::Frost:return {.24f,.74f,1};
        case EFeed::Steam:return {.58f,.64f,.7f};
        case EFeed::Fire:return {1,.28f,.045f};
        case EFeed::Bloom:return {.32f,1,.37f};
        case EFeed::Arc:return {.12f,.82f,1.f};
        default:return {1,.43f,.085f};
    }
}
static EDie Type(EFeed Feed)
{
    return Feed==EFeed::Short||Feed==EFeed::Hold?EDie::Short:
           Feed==EFeed::Hull||Feed==EFeed::Double?EDie::Hull:EDie::Rifle;
}
static void Reveal(UProceduralMeshComponent* Part,bool Show)
{
    if(!Part)return;
    // The armory restores weapon visibility recursively. A hidden component
    // must remain suppressed until this rig explicitly presents it again.
    if(Part->bHiddenInGame==Show)Part->SetHiddenInGame(!Show);
    if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
}
}
bool FRivetAction::Classic()
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicAction"));
    return Old;
}
bool FRivetAction::Machined(int32 Id)
{
    if(!MachinedPose::Handles(Id)||Classic())return false;
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicMachined"));
    if(Disabled)return false;
    // Main thread only, on equip and when entering the catalogue. Resolve the
    // three resources as a set so inventory and first-person variants agree.
    static int8 Available[13]={};
    if(!Available[Id])
    {
        const FString Base=FPaths::ProjectContentDir()/TEXT("Models")/Enamel::Model(Id);
        Available[Id]=FPaths::FileExists(Base+TEXT("_machined_jacket.tri"))&&
                      FPaths::FileExists(Base+TEXT("_machined_dial.tri"))&&
                      FPaths::FileExists(Base+TEXT("_machined_preview.tri"))?1:-1;
    }
    return Available[Id]>0;
}
void FRivetAction::Reset()
{
    Cycle={};Quiet=0;HandIndex=0;Reed=false;
    Shoulder={};Handling={};Released=0;BoundGun=INDEX_NONE;
    for(auto& Item:Casings)
    {
        Item.Body={};
        Rivet::Reveal(Item.Part.Get(),false);
    }
    for(auto Part:{Track,Slide,Valve,Mist,Jacket,Dial})Rivet::Reveal(Part.Get(),false);
}
void FRivetAction::Bind(AField& F,int32 Family,UProceduralMeshComponent* Action)
{
    const int32 Gun=F.P?F.P->Equipped:INDEX_NONE;
    const int32 Retain=Ready&&Gun==BoundGun&&Model==Family?Cycle.Held:0;
    for(auto Part:{Track,Slide,Valve,Mist,Jacket,Dial})Rivet::Reveal(Part.Get(),false);
    Fitted=false;JacketInk.Reset();DialInk.Reset();
    Model=INDEX_NONE;Ready=Reed=false;HandIndex=0;Cycle={};Shade=-1;Existing=Action;
    Shoulder={};Handling={};Released=0;BoundGun=Gun;Cycle.Held=Retain;
    if(Classic()||!Rivet::Valid(Family))return;
    Model=Family;
    auto Attach=[&](FMesh& Weak,TWeakObjectPtr<UMaterialInstanceDynamic>& Ink,const FString& Name)
    {
        if(!Weak.IsValid())Weak=Rivet::Piece(F,true);
        auto* Mesh=Weak.Get();
        Ink=Carillon::Load(Mesh,*Name);
        return Mesh->GetNumSections()>0;
    };
    if(Model>=5&&Model<=12)
    {
        const FString Stem=FString::Printf(TEXT("rivet_%d_"),Model);
        if(!Attach(Track,RailInk,Stem+TEXT("rail"))||!Attach(Slide,SlideInk,Stem+TEXT("drive")))return;
    }
    if(Rivet::Gas(Model))
    {
        if(!Attach(Valve,ValveInk,TEXT("rivet_valve"))||!Attach(Mist,MistInk,TEXT("rivet_vapor")))return;
    }
    else
    {
        // Prepare the first live die in advance. A missing mesh restores the
        // existing sprite path instead of displaying an incomplete assembly.
        const auto Feed=Rivet::Ports[Model].Feed;
        if(!Acquire(F,Rivet::Type(Feed)))return;
        if(Feed==Rivet::EFeed::Belt&&!Acquire(F,Rivet::EDie::Link))return;
    }
    if(F.P&&Machined(Model))
    {
        if(!Jacket.IsValid())Jacket=Rivet::Piece(F,true);
        if(!Dial.IsValid())Dial=Rivet::Piece(F,true);
        const FString Base(Enamel::Model(Model));
        const int32 Finish=Enamel::Index(F.P,F.P->Equipped);
        JacketInk=FFluxVectorRig::Load(Jacket.Get(),Base+TEXT("_machined_jacket"),Finish);
        DialInk=FFluxVectorRig::Load(Dial.Get(),Base+TEXT("_machined_dial"),Finish);
        Fitted=Jacket->GetNumSections()>0&&Dial->GetNumSections()>0;
    }
    Ready=true;
    Show(F,0);
}
void FRivetAction::Press(int32 Family,float Interval,int32 Hand,int32 Units)
{
    if(!Replaces(Family))return;
    Cycle.Press(Model,Interval);
    HandIndex=Hand==1&&Model==35?1:0;
    Count=FMath::Clamp(Units,1,2);
    ++Sequence;
#if !UE_BUILD_SHIPPING
    ++Reports;
#endif
}
void FRivetAction::Carry(AField& F,float Reload,float Dt)
{
    static_assert(ReceiverMotion::Count==Rivet::Families);
    // The shot has already sampled the authoritative muzzle. Field resets
    // this receiver from its logical pose on the next tick. Apply this
    // before the lens seats so the support hand and all child rigs follow.
    if(!Ready||!F.Weapon||!F.Weapon->IsVisible()||F.Menu||F.Clear||F.Dead||F.Swap>0||F.Cast>0||
       F.Tune[6]<=.5f||Gunplay::Classic()||StudioMotion::Legacy())
    {
        Shoulder={};Handling={};return;
    }
    const float Age=Cycle.NewShot?0.f:Cycle.Age+Dt;
    Handling=Shoulder.Sample(Model,Dt,Age,F.Aim,Reload,Cycle.NewShot,F.Kick,Cycle.Heat,HandIndex==1,Sequence);
    const auto& H=Handling;
    if(!H.Active())return;
    F.Weapon->SetRelativeLocationAndRotation(F.Weapon->GetRelativeLocation()+FVector(H.X,H.Y,H.Z),
        F.Weapon->GetRelativeRotation()+FRotator(H.Pitch,H.Yaw,H.Roll));
}
bool FRivetAction::Port(const AField& F,FVector& At,FVector& Direction)const
{
    if(!Ready)return false;
    const auto& Seat=Rivet::Ports[Model];
    const auto Local=HandIndex&&F.GlassView.Paired()?F.GlassView.OffHand:FTransform::Identity;
    const auto Gun=F.Outlands.CaseSocket(F,F.Weapon->GetComponentTransform());
    At=Gun.TransformPosition(Local.TransformPosition(FVector(Seat.X,Seat.Y,Seat.Z)));
    Direction=Gun.TransformVectorNoScale(Local.TransformVector(FVector(Seat.Rear,1,Seat.Lift))).GetSafeNormal();
    return true;
}
FRivetAction::FSpent* FRivetAction::Acquire(AField& F,Rivet::EDie Die)
{
    FSpent* Free=nullptr;
    FSpent* Oldest=nullptr;
    FSpent* Matching=nullptr;
    for(auto& Item:Casings)
    {
        if(!Item.Body.Live())
        {
            if(Item.Die==Die&&Item.Part.IsValid()&&Item.Part->GetNumSections())return &Item;
            if(!Free||!Item.Part.IsValid())Free=&Item;
        }
        if(!Oldest||Item.Body.Age>Oldest->Body.Age)Oldest=&Item;
        if(Item.Die==Die&&(!Matching||Item.Body.Age>Matching->Body.Age))Matching=&Item;
    }
    // Prefer a settled casing, then a warmed die. Avoid rebuilding meshes
    // when a burst alternates empty cases and disintegrated belt links.
    auto* Pick=Free?Free:Matching&&Matching->Body.Age>.33f?Matching:Oldest;
    if(!Pick->Part.IsValid())Pick->Part=Rivet::Piece(F,false);
    auto* Mesh=Pick->Part.Get();
    Rivet::Reveal(Mesh,false);
    Pick->Body={};
    if(!Mesh->GetNumSections()||Pick->Die!=Die)
    {
        static const TCHAR* const Names[]={TEXT("rivet_short"),TEXT("rivet_rifle"),TEXT("rivet_hull"),TEXT("rivet_link")};
        Pick->Die=Die;
        Carillon::Load(Mesh,Names[int(Die)]);
    }
    return Mesh->GetNumSections()?Pick:nullptr;
}
void FRivetAction::Eject(AField& F,bool Link,int32 J)
{
    using namespace Rivet;
    FVector Point,Out;
    if(!Port(F,Point,Out))return;
    const auto Gun=F.Outlands.CaseSocket(F,F.Weapon->GetComponentTransform());
    const FVector Side=Gun.GetUnitAxis(EAxis::Y)*(HandIndex?-1.:1.);
    const FVector Up=Gun.GetUnitAxis(EAxis::Z),Front=Gun.GetUnitAxis(EAxis::X);
    const EFeed Feed=Ports[Model].Feed;
    const EDie Die=Link?EDie::Link:Type(Feed);
    const bool Handoff=Model==2&&F.Service.Family()==2;
    float Scale=Feed==EFeed::Heavy?1.21f:1.f;
    const float Radius=Scale*(Die==EDie::Hull?1.03f:Die==EDie::Link?1.09f:Die==EDie::Rifle?.76f:.67f);
    if(Handoff)Point=Gun.TransformPosition(FVector(11,25,5.5));
    else if(Feed==EFeed::Hold)
        Point+=Side*(Radius+.62)+(Front*FMath::Cos(J*PI/3)+Up*FMath::Sin(J*PI/3))*1.45;
    else Point+=Side*(Radius+.42)+Front*(J*(Link?-2.5:2.65));
    FCollisionQueryParams Query(NAME_None,false,&F);
    if(F.GetWorld()->LineTraceTestByObjectType(F.Eye->GetComponentLocation(),Point,FCollisionObjectQueryParams(ECC_WorldStatic),Query))return;
    auto* Item=Acquire(F,Die);
    if(!Item)return;
    auto* Part=Item->Part.Get();
    const uint32 Serial=Sequence*7u+uint32(J);
    const auto Force=Launch(Model,Serial,Link);
    Item->Velocity=F.GetVelocity().GetClampedToMaxSize(690.)*.58+Front*Force.Fore+Side*Force.Side+Up*(Handoff?-34.:Force.Up+23*J);
    if(Feed==EFeed::Hold){
        const float Speed=.01f*ReceiverMotion::Profile(Model).Throw;
        Item->Velocity=F.GetVelocity()*.38+Side*((54+7*J)*Speed)-Front*((84-11*J)*Speed)-Up*21;
    }
    // A single local angular velocity integrated as a quaternion follows the
    // same arc at 30 or 144 Hz. Euler increments do not commute.
    const FVector Rates(-Force.Roll,-Force.Pitch,Force.Yaw*(HandIndex?-1:1));
    Item->Axis=Rates.GetSafeNormal();
    Item->AngularSpeed=float(FMath::DegreesToRadians(Rates.Size()));
    Item->Settling=false;
    Item->Radius=Radius;Item->Size=Scale;
    Item->Body.Start(Serial);
    auto Q=Gun.GetRotation();
    if(Handoff)Q=Q*FRotator(35,115,0).Quaternion();
    Part->SetWorldTransform(FTransform(Q,Point,FVector(Scale)));
    Reveal(Part,true);
#if !UE_BUILD_SHIPPING
    ++Launches;
#endif
}
void FRivetAction::Update(AField& F,FSpent& Shell,float Dt)
{
    using namespace Rivet;
    auto& Body=Shell.Body;
    if(!Body.Live())return;
    Body.Age+=Dt;
    auto* Part=Shell.Part.Get();
    if(!Part||!Body.Live())
    {
        Reveal(Part,false);Body={};return;
    }
    FVector P=Part->GetComponentLocation();
    FQuat R=Part->GetComponentQuat();
    if(!Body.Settled)
    {
        const FVector Goal=P+Shell.Velocity*Dt-FVector(0,0,Drop(Dt));
        R=(R*FQuat(Shell.Axis,Shell.AngularSpeed*Dt)).GetNormalized();
        FHitResult Hit;
        const FCollisionQueryParams Query(NAME_None,false,&F);
        if(F.GetWorld()->SweepSingleByObjectType(Hit,P,Goal,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),
                                                FCollisionShape::MakeSphere(Shell.Radius),Query))
        {
            if(Hit.bStartPenetrating){Body={};Part->SetVisibility(false);return;}
            const FVector N=Hit.ImpactNormal;
            P=Hit.Location+N*.03;
            Shell.Velocity.Z-=Gravity*Dt*FMath::Clamp(Hit.Time,0.f,1.f);
            const float Incoming=float(FMath::Max(0.,-(Shell.Velocity|N)));
            const float Rise=Body.Rebound(Incoming,Shell.Die);
            const bool Floor=N.Z>.55;
            if(!Floor)
            {
                if(Body.Impacts>=Taps){Body={};Part->SetVisibility(false);return;}
                Body.Settled=false;
            }
            else if(Body.Settled)
            {
                const FVector Axis=FVector::VectorPlaneProject(R.GetAxisX(),N);
                Shell.Rest=FRotationMatrix::MakeFromZX(N,Axis.IsNearlyZero()?FVector::ForwardVector:Axis).ToQuat();
                Shell.Settling=true;
            }
            Shell.Velocity=FVector::VectorPlaneProject(Shell.Velocity,N)*.56+N*Rise;
            Shell.AngularSpeed*=Shell.Die==EDie::Link?.33f:.48f;
            if(Body.Impacts==1&&Incoming>110&&Quiet<=0.f&&FVector::DistSquared(P,F.Eye->GetComponentLocation())<420.*420.)
            {
                const int32 Id=Shell.Die==EDie::Link?572:Shell.Die==EDie::Hull?571:570;
                FluxWorldSound(F.GetWorld(),Id,P,.115f,540.f);
                Quiet=.23f;
            }
#if !UE_BUILD_SHIPPING
            ++Bounces;
#endif
        }
        else {P=Goal;Shell.Velocity.Z-=Gravity*Dt;}
    }
    const bool Rotate=Shell.Settling;
    if(Rotate){
        R=FQuat::Slerp(R,Shell.Rest,1.-FMath::Exp(-28.*Dt));
        if(R.Equals(Shell.Rest,.001)){R=Shell.Rest;Shell.Settling=false;}
    }
    if(Rotate||!Body.Settled||Body.Fade()<1.f||!Part->GetComponentLocation().Equals(P,.001))
        Part->SetWorldTransform(FTransform(R,P,FVector(Shell.Size*Body.Fade())));
    // Never put a returning cosmetic fragment through a player or over an aimed target.
    const auto Relative=F.Eye->GetComponentTransform().InverseTransformPosition(P);
    const bool Clear=Relative.SizeSquared()>18.*18&&
        (Relative.X<0||Relative.Y*Relative.Y+Relative.Z*Relative.Z>FMath::Square(.035*Relative.X+Shell.Radius));
    Reveal(Part,Clear);
}
void FRivetAction::Show(AField& F,float Reload)
{
    using namespace Rivet;
    const auto Motion=Cycle.Sample(Model,Reload);
    const bool Held=F.Weapon->IsVisible()&&!F.Menu&&!F.Dead&&!F.Clear;
    if(Fitted)
    {
        Reveal(Jacket.Get(),Held);
        Reveal(Dial.Get(),Held);
        if(auto* Rotor=Dial.Get())
        {
            const auto P=MachinedPose::Resolve(Model,Cycle,Reload);
            const FTransform Pose(FRotator(P.Pitch,P.Yaw,P.Roll),FVector(P.X,P.Y,P.Z));
            if(!Rotor->GetRelativeTransform().Equals(Pose,.0001))Rotor->SetRelativeTransform(Pose);
        }
    }
    if(Model>=5&&Model<=12)
    {
        const auto& Bed=Seats[Model-5];
        const FVector Offset(Model==7||Model==10?0.:Model==11?1.28:Model==5?2.16:1.86,
                             Model==7||Model==10?-1.15:-1.1,0);
        if(auto* Rail=Track.Get())Reveal(Rail,Held);
        if(auto* M=Slide.Get())
        {
            const FTransform Pose(FRotator(Motion.Pitch,0,0),FVector(Bed.X,Bed.Y,Bed.Z)+Offset+FVector(Motion.X,Motion.Y,Motion.Z));
            if(!M->GetRelativeTransform().Equals(Pose,.0001))M->SetRelativeTransform(Pose);
            Reveal(M,Held);
        }
    }
    if(Model>=13&&Model<=25&&Model!=21&&Reload<=0&&Cycle.Age<Cycle.Interval)
    {
        // Retain the original stroke and rotation limits. Hold the stop open a
        // little longer at high frame rates before the return spring seats.
        if(auto* Action=Existing.Get())
        {
            constexpr float Travel[]={6,4.5f,3,5,6,5,7,6,3,4,6,5,8};
            auto P=Action->GetRelativeLocation();
            const double Open=-Travel[Model-13]*Motion.Stroke;
            if(Open<P.X){P.X=Open;Action->SetRelativeLocation(P);}
        }
    }
    const auto& Seat=Ports[Model];
    const bool Thermal=Gas(Model);
    const float Gain=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    if(Thermal)
    {
        const FVector Outlet(Seat.X,Seat.Y,Seat.Z);
        const FRotator Angle(0,0,-22);
        const bool Visible=Held&&Reload<=.01f;
        if(auto* M=Valve.Get())
        {
            const FTransform Pose(FRotator(0,0,-22).Quaternion()*FRotator(Motion.Valve*59,0,0).Quaternion(),
                                  Outlet+FVector(0,.4*Motion.Valve,.14*Motion.Valve));
            if(!M->GetRelativeTransform().Equals(Pose,.0001))M->SetRelativeTransform(Pose);
            Reveal(M,Visible);
        }
        if(auto* M=Mist.Get())
        {
            const bool Spray=Visible&&Motion.Mist>.02f&&Gain>.01f;
            if(Spray)
            {
                const auto Jet=Vent(Seat.Feed,Cycle.Age,Cycle.Heat,Motion.Mist);
                M->SetRelativeTransform(FTransform(Angle.Quaternion()*FRotator(Jet.Twist,0,0).Quaternion(),
                    Outlet+FVector(0,1.18+Cycle.Age*9,.49+Jet.Lift),FVector(Jet.Width,Jet.Length,Jet.Width)));
            }
            Reveal(M,Spray);
        }
    }
    const int32 Glow=FMath::RoundToInt(10*Gain*(Motion.Mist*.64f+Cycle.Heat*.36f));
    if(Shade!=Glow)
    {
        Shade=Glow;
        if(Fitted)
        {
            const FLinearColor Light=Model==5?FLinearColor(1,.045f,.06f):
                Model==7||Model==8?FLinearColor(1,.18f,.032f):
                Model==12?FLinearColor(1,.048f,.47f):FLinearColor(.075f,.75f,1);
            for(const auto& Mat:{JacketInk,DialInk})
                if(auto* M=Mat.Get())M->SetVectorParameterValue(TEXT("Color"),Light*(.72f+.13f*Glow));
        }
        auto Ink=Tint(Seat.Feed);
        for(const auto& Mat:{RailInk,SlideInk,ValveInk,MistInk})
            if(auto* M=Mat.Get())M->SetVectorParameterValue(TEXT("Color"),Ink*(.49f+.164f*Glow));
    }
}
void FRivetAction::Step(AField& F,float Reload,float Dt)
{
    using namespace Rivet;
    if(Classic())return;
    Quiet=FMath::Max(Quiet-Dt,0.f);
    for(auto& Item:Casings)if(Item.Body.Live())Update(F,Item,Dt);
    if(!Ready)return;
    Cycle.Step(Dt);
    const auto Kind=Ports[Model].Feed;
    Show(F,Reload);
    if(Kind==EFeed::Hold)
    {
        // The wheel gun retains its brass until the reload hand tips the cylinder.
        if(Reload<=0.f)Released=0;
        // Release at normalized times, so a long frame queues all newly
        // crossed chambers. Retain unspent chambers if a reload is aborted.
        while(Cycle.Held&&Reload>.35f+.025f*Released){
            Eject(F,false,Released);
            ++Released;--Cycle.Held;
        }
        Cycle.Pending=false;
    }
    else if(Cycle.Pending&&Model==2&&F.Service.Family()==2)
    {
        // Continue the authored shell path at the first frame it leaves the rack.
        Reed|=F.Service.Ejecting();
        if(!F.Service.Ejecting()&&(Reed||Cycle.Age>.39f))
        {
            Eject(F,false,0);Reed=false;Cycle.Pending=false;
#if !UE_BUILD_SHIPPING
            ++Pumps;
#endif
        }
    }
    else if(Cycle.Due(Model))
    {
        Cycle.Pending=false;
        if(!Gas(Model))
        {
            Eject(F,false,0);
            if(Kind==EFeed::Belt)Eject(F,true,1);
            else if(Kind==EFeed::Double||Count==2)Eject(F,false,1);
        }
    }
#if !UE_BUILD_SHIPPING
    Peak=FMath::Max(Peak,Live());
#endif
}
#if !UE_BUILD_SHIPPING
int32 FRivetAction::Live()const
{
    int32 N=0;
    for(const auto& Item:Casings)if(Item.Body.Live())++N;
    return N;
}
#endif
