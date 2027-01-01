#include "Outlands.h"
#include "OutlandsRoll.h"
#include "AfterimageRig.h"
#include "LifelineArmor.h"
#include "Mainsail.h"
#include "ShoulderKit.h"
#include "PilotBrace.h"
#include "Field.h"
#include "Hero.h"
#include "VectorRig.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace Outland
{
using namespace Afterimage;
namespace Skeleton
{
constexpr int32 Rifle=JointCount;
constexpr int32 Parts=Rifle+1;

// Classic portraits retain the original helmet, breastplate and instrument.
// Their field suit supplies the lower joints. The standard roster has a
// complete suit for each operator, including the first twelve.
static int32 Suit(int32 Hero)
{
    constexpr int32 Under[]={23,26,28,29,37,33,35,31,41,32,42,25};
    return Afterimage::Available(Hero)?Hero:Under[Hero%int32(UE_ARRAY_COUNT(Under))];
}

static FString Asset(int32 Hero,int32 J)
{
    if(!Afterimage::Available(Hero))
    {
        const FString Base=FString(TEXT("deck_"))+FString(Crew::Name(Hero)).ToLower();
        if(J==Body)return Base+TEXT("_chest");
        if(J==Head)return Base+TEXT("_head");
        if(J==PanelL)return Base+TEXT("_left");
        if(J==PanelR)return Base+TEXT("_right");
        if(J==Device)return Base+TEXT("_tool");
    }
    return Afterimage::Mesh(Suit(Hero),J);
}

static UProceduralMeshComponent* Part(AActor& Actor)
{
    auto* C=NewObject<UProceduralMeshComponent>(&Actor);
    C->SetupAttachment(Actor.GetRootComponent());
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(true);
    C->RegisterComponent();
    return C;
}

// Bend towards Pole in the plane through the two sockets. Bind axes in the
// authored suit run down -Z. The lengths stay fixed even at full extension.
static FVector Reach(FTransform* Socket,int32 J,FVector A,FVector Target,FVector Pole,double Upper,double Lower)
{
    const FVector Delta=Target-A;
    const FVector N=Delta.GetSafeNormal(1.e-6,FVector(0,0,-1));
    const double Span=FMath::Clamp(Delta.Size(),FMath::Abs(Upper-Lower)+.01,Upper+Lower-.01);
    const double Axial=(Upper*Upper-Lower*Lower+Span*Span)/(2.*Span);
    const double Swing=FMath::Sqrt(FMath::Max(0.,Upper*Upper-Axial*Axial));
    const FVector Side=FVector::VectorPlaneProject(Pole,N).GetSafeNormal(1.e-6,FVector::RightVector);
    const FVector Elbow=A+N*Axial+Side*Swing;
    const FVector End=A+N*Span;
    const FVector Down(0,0,-1);
    Socket[J]=FTransform(FQuat::FindBetweenNormals(Down,(Elbow-A).GetSafeNormal()),A);
    Socket[J+1]=FTransform(FQuat::FindBetweenNormals(Down,(End-Elbow).GetSafeNormal()),Elbow);
    return End;
}
}

struct FBody
{
    TWeakObjectPtr<AActor> Root;
    Mainsail::FView Cloth;
    FShoulderKit Hardware;
    TWeakObjectPtr<UProceduralMeshComponent> Part[Skeleton::Parts];
    int32 Hero=INDEX_NONE,Gun=INDEX_NONE;
    double Stride=0.,Time=0.,Barrel=60.,Run=0.;
    double Watch=0.,Tuck=0.;
    const bool Braced=!FParse::Param(FCommandLine::Get(),TEXT("ClassicPilotBrace"));
    PilotBrace::FContacts Contacts{};
#if !UE_BUILD_SHIPPING
    FVector Contact[2]{};
    bool CheckedLeft=false;
#endif
    FVector Heading=FVector::ForwardVector;
    FVector Tip=FVector::ZeroVector;
    // This belongs only to the operator who owns this rig. No global
    // actor pool or strong save reference is needed for a sector change.
    TWeakObjectPtr<UFluxSave> Profile;
    TArray<int32> Outfit;
    int32 Job=INDEX_NONE,Item=INDEX_NONE,Finish=INDEX_NONE,Coat=INDEX_NONE,Tint=0,Mantle=0;
    static int32 Skin(const UFluxSave& P)
    {
        return P.Skins.IsValidIndex(P.Equipped)?P.Skins[P.Equipped]:0;
    }
    void Bind(UFluxSave& P)
    {
        Profile=&P;
        Job=P.Calling();
        Item=P.Equipped;
        Finish=Skin(P);
        Coat=P.Plate;
        Tint=P.Lining;
        Mantle=P.Attire.Mantle;
        P.Attire.Export(Outfit);
    }
    bool Fits(const UFluxSave& P)const
    {
        if(!Hardware.Matches(P)||Profile.Get()!=&P||Hero!=P.Hero||Job!=P.Calling()||Item!=P.Equipped||Gun!=P.Gun().Model||
            Finish!=Skin(P)||Coat!=P.Plate||Tint!=P.Lining||Mantle!=P.Attire.Mantle)return false;
        TArray<int32> Worn;
        P.Attire.Export(Worn);
        return Worn==Outfit;
    }

    void Equip(int32 NewHero,int32 Model,bool Squadmate)
    {
        if(NewHero!=Hero)
        {
            Hero=NewHero;
            for(int32 J=0;J<JointCount;++J)
            {
                auto* C=Part[J].Get();
                const auto Name=Skeleton::Asset(Hero,J);
                if(!Squadmate||J==Head||!LifelineArmor::Bind(*C,Name,Hero))FluxLoadMesh(C,Name);
                if(!C->GetNumSections())FluxLoadMesh(C,Afterimage::Mesh(22,J));
            }
        }
        if(Braced&&Gun!=Model)Contacts=PilotBrace::Family(Model);
        if(!Squadmate&&FShoulderKit::Enabled()){Gun=Model;return;}
        if(Gun!=Model)
        {
            Gun=Model;
            auto* C=Part[Skeleton::Rifle].Get();
            const FString Key(FFluxVectorRig::Asset(Model));
            FluxLoadMesh(C,Key+TEXT("_preview"));
            if(!C->GetNumSections())FluxLoadMesh(C,Key+TEXT("_frame"));
            Barrel=FMath::Clamp(C->CalcBounds(FTransform::Identity).GetBox().Max.X,20.,134.);
        }
    }

    void Animate(const FVector& Local,double Pitch,double Dt,double Duck,double Aim,double Reload,double Kick,double Casting,
                 const FCoverRoll* Transfer)
    {
        const double Curl=Transfer&&Transfer->Active()?Transfer->Curl():0.;
        const double Speed=Local.Size2D();
        const double Weight=FMath::Clamp(Speed/460.,0.,1.);
        Run=FMath::FInterpTo(Run,Weight,Dt,14.);
        if(Speed>15.)Heading=Local.GetSafeNormal2D();
        Time=FMath::Fmod(Time+Dt,600.);
        // A foot supports the ground for half a stride. Turning the stride
        // vector into body space also gives a true sidestep and backpedal.
        Stride=FMath::Fmod(Stride+Dt*FMath::Min(2.75,Speed/196.),1.);
        const double Wave=FMath::Sin(2.*PI*Stride);
        const double Bob=Run*FMath::Cos(4.*PI*Stride);
        const double Air=FMath::Clamp(FMath::Abs(Local.Z)/475.,0.,1.);
        const double Hip=85.-37.*Duck-6.*Run+2.6*Bob-4.*Air;
        const double Sway=Wave*Run*(1.-.68*Aim);
        const double Breath=FMath::Sin(Time*2.6);
        const double SpeedTilt=FMath::Clamp(Local.X/800.,-1.,1.)*(1.-Aim);
        const PilotBrace::FControls Input{Pitch,Aim,Duck,Run,Sway,Kick,Reload,Casting,Watch,Tuck,SpeedTilt};
        const FRotator Upper(-4.-9.*SpeedTilt-16.*Duck+Pitch*.18-25.*Curl,
            Braced?PilotBrace::Turn(Input):-13.+4.*Sway,2.1*Sway+10.*Curl);
        const FTransform Hips(FRotator(-8.*Curl,8.*Wave*Run,2.*Sway),FVector(-8.*Duck-14.*Curl,2.*Sway,Hip-3.*Curl));
        const FTransform Chest(Upper,Hips.GetTranslation()-Upper.RotateVector(FVector(0,0,-52.+4.*Duck-.72*Breath)));
        const bool Bust=!Afterimage::Available(Hero);
        FTransform S[JointCount];
        // The menu and world share the same cm pivots. The idle clip carries
        // the authored helmet tilt and the pilot's folding back mechanisms.
        Afterimage::Pose(Skeleton::Suit(Hero),EMove::Deck,float(Time),S);
        const FVector Neck=Chest.TransformPosition(FVector(2.,0.,0.));
        const FTransform Helmet(FRotator(Pitch*.69+2.*Breath-53.*Curl,1.7*Sway,1.2*Sway+8.*Curl),Neck);
        if(Bust)
        {

            S[PanelL]=S[PanelR]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.82))*Chest;
            S[Device]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.76))*Helmet;
        }
        else
        {
            S[PanelL]=S[PanelL]*Chest;
            S[PanelR]=S[PanelR]*Chest;
            // Keep the operator's instrument secured to the rear shoulder
            // while both hands are needed to work the receiver.
            S[Device]=FTransform(FRotator(0,93,8),FVector(-24,-21,-14),FVector(.65))*Chest;
        }
        S[Body]=Chest;
        S[Head]=Helmet;
        if(Bust){S[Body].SetScale3D(FVector(.86));S[Head].SetScale3D(FVector(.76));}
        S[Waist]=Hips;
        for(int32 Side:{-1,1})
        {
            const int32 J=Side<0?ThighL:ThighR;
            const double T=FMath::Fmod(Stride+(Side>0?.5:0.),1.);
            const double Arc=T<.5?0.:FMath::Sin((T-.5)*2.*PI);
            const double Along=T<.5?1.-4.*T:-FMath::Cos((T-.5)*2.*PI);
            const FVector Leg=Hips.TransformPosition(FVector(0,Side*12.8,-9));
            const FVector Step=FVector(-Side*(7.+8.*Duck),Side*(14.+5.*Duck),10.5+Arc*Arc*Run*22.+Air*(Side>0?21.:6.))
                +Heading*(Run*Along*(26.-10.*Duck));
            const FVector Plant=FMath::Lerp(Step,FVector(-12.+Side*7.,Side*16.,16.-Side*4.),Curl);
            const FVector Ankle=Skeleton::Reach(S,J,Leg,Plant,FVector(1,Side*.34,.69*Curl),39.,35.);
            S[J+2]=FTransform(FRotator(-12.*Arc*Run-16.*Air-29.*Curl,Side*9.,0.),Ankle);
        }
        FTransform RiflePose;
        if(Braced)
        {
            const FQuat Q=Chest.GetRotation();
            const auto Hold=PilotBrace::Hold(Input,Contacts,{Q.X,Q.Y,Q.Z,Q.W});
            const auto Place=[&](PilotBrace::V V){return Chest.GetLocation()+FVector(V.X,V.Y,V.Z);};
            const auto Orient=[](PilotBrace::Q R){return FQuat(R.X,R.Y,R.Z,R.W);};
            RiflePose=FTransform(Orient(Hold.Barrel),Place(Hold.Grip),FVector(PilotBrace::Scale));
            // Fold the receiver across the chest before rotating over the
            // shoulder. Keep both wrists on their actual weapon sockets.
            FQuat Fold=FQuat::Identity;
            if(Curl>0.)
            {
                const auto R=FQuat::Slerp(RiflePose.GetRotation(),FRotator(0.,-90.,54.).Quaternion(),Curl);
                Fold=R*RiflePose.GetRotation().Inverse();
                auto LocalV=[](FVector V){return PilotBrace::V{V.X,V.Y,V.Z};};
                const auto Socket=[&](double Side,PilotBrace::V Wrist)
                {
                    return LocalV(Chest.TransformVectorNoScale(FVector(0.,Side*27.,-13.))-
                        Fold.RotateVector(Place(Wrist)-Place(Hold.Grip)));
                };
                const auto Want=FMath::Lerp(Place(Hold.Grip)-Chest.GetLocation(),FVector(8.,16.,-17.),Curl);
                RiflePose.SetLocation(Place(PilotBrace::Meet(LocalV(Want),Socket(-1.,Hold.L),Socket(1.,Hold.R))));
                RiflePose.SetRotation(R);
            }
            for(int32 Side:{-1,1})
            {
                const bool Left=Side<0;
                const int32 J=Left?UpperL:UpperR;
                const FVector Origin=Chest.TransformPositionNoScale(FVector(0.,Side*27.,-13.));
                const FVector Goal=RiflePose.GetLocation()+Fold.RotateVector(Place(Left?Hold.L:Hold.R)-Place(Hold.Grip));
                const FVector Pole=Upper.RotateVector(FVector(-.37,Side*.66,-1.));
                const FVector WristAt=Skeleton::Reach(S,J,Origin,Goal,Pole,24.,23.);
                S[J+2]=FTransform(Fold*Orient(Left?Hold.Left:Hold.Right),WristAt);
            }
#if !UE_BUILD_SHIPPING
            // Compare the actual final skeleton sockets to the receiver, not
            // just the two solver targets. A casting hand has left the grip.
            Contact[0]=RiflePose.TransformPosition(FVector(Hold.Front.X,Hold.Front.Y,Hold.Front.Z));
            Contact[1]=RiflePose.TransformPosition(FVector(Hold.Back.X,Hold.Back.Y,Hold.Back.Z));
            CheckedLeft=Casting<=0.;
#endif
        }
        else
        {
            const double Drop=FMath::Sin(PI*Reload);
            const double Ready=FMath::Max(Aim,Kick);
            const double Rest=FMath::Max(Duck,Run*(1.-Ready));
            const double Wrist=FMath::Clamp(Pitch*.9,-55.,65.);
            const FRotator BarrelAim(Wrist-8.*(1.-Ready)-24.*Rest+15.*Drop+4.*Kick,
                                     -6.*(1.-Ready)-17.*Drop+Sway*1.8,22.*Drop+5.*Rest);
            const FVector Shoulder=Chest.TransformPosition(FVector(-1,17,-12));
            const FVector Grip=Shoulder+BarrelAim.RotateVector(FVector(24.-3.7*Kick,0,5.5-6.*(1.-Ready)-7.*Rest));
            RiflePose=FTransform(BarrelAim,Grip,FVector(.85));
            for(int32 Side:{-1,1})
            {
                const bool Left=Side<0;
                const int32 J=Left?UpperL:UpperR;
                const FVector Origin=Chest.TransformPosition(FVector(0.,Side*27.,-13.));
                const FVector Anchor=Left?FVector(FMath::Min(19.,Barrel*.48)-8.*Drop,-7.,-3.-20.*Drop):FVector(-4.,4.,-6.);
                const FVector Hold=RiflePose.TransformPosition(Anchor);
                const FVector Goal=Left?FMath::Lerp(Hold,Chest.TransformPosition(FVector(42,-26,7)),Casting):Hold;
                const FVector WristAt=Skeleton::Reach(S,J,Origin,Goal,FVector(-.31,Side*.51,-1.),24.,23.);
                S[J+2]=FTransform(FRotator(BarrelAim.Pitch-(Left?53.:8.),BarrelAim.Yaw+Side*5.,Side*9.),WristAt);
            }
        }
        if(Curl>0.)
        {
            const FVector Pivot(0,0,48.);
            const FQuat Spin(FVector::RightVector,2.*PI*Transfer->Turn());
            const FTransform Around(Spin,Pivot-Spin.RotateVector(Pivot));
            // Seat the folded pose on the floor using this particular
            // helmet, armor and weapon, not a fixed generic shoulder height.
            double Low=100.;
            for(int32 J=0;J<JointCount;++J)
            {
                S[J]=S[J]*Around;
                if(Part[J]->GetNumSections())
                    Low=FMath::Min(Low,double(Part[J]->CalcBounds(S[J]).GetBox().Min.Z));
            }
            RiflePose=RiflePose*Around;
            const FVector Rise(0,0,Curl*FMath::Clamp(-Low,-15.,42.));
            for(auto& Joint:S)Joint.AddToTranslation(Rise);
            RiflePose.AddToTranslation(Rise);
#if !UE_BUILD_SHIPPING
            for(auto& P:Contact)P=Around.TransformPosition(P)+Rise;
#endif
        }
        for(int32 J=0;J<JointCount;++J)Part[J]->SetRelativeTransform(S[J]);
        Part[Skeleton::Rifle]->SetRelativeTransform(RiflePose);
        Tip=Root->GetActorTransform().TransformPosition(RiflePose.TransformPosition(FVector(Barrel,0,2.4)));
    }
};
}

void FOutlandsRig::Pose(AField& F,int32 Hero,int32 GunModel,FVector Feet,FRotator Facing,FVector Velocity,
                        float Dt,float Duck,float Aim,float Reload,float Kick,float Cast,bool Squadmate,bool Wall,
                        const Outland::FCoverRoll* Transfer)
{
    if(!F.GetWorld()||Feet.ContainsNaN()||Facing.ContainsNaN()||Velocity.ContainsNaN())return;
    if(!Body||!Body->Root.IsValid())
    {
        Body=MakeShared<Outland::FBody>();
        AActor* ActorRoot=F.GetWorld()->SpawnActor<AActor>();
        if(!ActorRoot)return;
        Body->Root=ActorRoot;
        auto* C=NewObject<USceneComponent>(ActorRoot);
        ActorRoot->SetRootComponent(C);
        C->RegisterComponent();
        for(auto& Part:Body->Part)Part=Outland::Skeleton::Part(*ActorRoot);
    }
    const FRotator Yaw(0,Transfer?Transfer->BodyYaw(Facing.Yaw):Facing.Yaw,0);
    const bool Hidden=Body->Root->IsHidden();
    Body->Root->SetActorLocationAndRotation(Feet,Yaw);
    Body->Root->SetActorHiddenInGame(false);
    if(!Squadmate&&F.P&&F.P->JourneyId==FluxJourney::Outlands&&Body->Hero!=Hero)Body->Bind(*F.P);
    Body->Equip(Crew::Valid(Hero)?Hero:0,FMath::Max(0,GunModel),Squadmate);
    const bool Equipped=!Squadmate&&F.P&&F.P->Hero==Hero&&F.P->Gun().Model==GunModel&&Outland::FShoulderKit::Enabled();
    if(Equipped)
        Body->Hardware.Update(F,*Body->Part[Outland::Skeleton::Rifle].Get(),Body->Barrel,Dt,Kick,Aim,Reload);
    if(Body->Braced)
    {
        // Shoulder the rifle between rounds. The stance stays stable when
        // the firing impulse decays between shots or the view is restored.
        const bool Attack=Kick>.05f||Aim>.09f||(!Squadmate&&F.Firing);
        const double Elapsed=FMath::Clamp(double(Dt),0.,.08);
        Body->Watch=Attack?1.:Hidden?0.:FMath::Max(0.,Body->Watch-Elapsed*3.);
        const double Hold=Wall?1.:0.;
        Body->Tuck=Hidden?Hold:FMath::FInterpConstantTo(Body->Tuck,Hold,Elapsed,Wall?6.8:9.5);
    }
    const double Free=Transfer&&Transfer->Active()?1.-Transfer->Curl():1.;
    Body->Animate(Yaw.UnrotateVector(Velocity),Free*FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch),-75.,75.),
                  FMath::Clamp(Dt,0.f,.08f),FMath::Clamp(Duck,0.f,1.f),Free*FMath::Clamp(Aim,0.f,1.f),
                  Free*FMath::Clamp(Reload,0.f,1.f),Free*FMath::Clamp(Kick,0.f,1.f),Free*FMath::Clamp(Cast,0.f,1.f),Transfer);
    if(Equipped)
        Body->Tip=Body->Hardware.Muzzle(Body->Part[Outland::Skeleton::Rifle]->GetComponentTransform());
    if(!Squadmate&&F.P&&Hero==F.P->Hero){
        const auto Chest=Body->Part[Afterimage::Body]->GetRelativeTransform();
        Body->Cloth.Tick(F,*Body->Root.Get(),Chest,Yaw.UnrotateVector(Velocity),Facing.Yaw,Dt,Duck,Hidden);
    }
    else if(Body->Cloth.Worn>=0)Body->Cloth.Remove();
}

#if !UE_BUILD_SHIPPING
bool FOutlandsRig::Gloves(double& MaxGap,bool& Both)const
{
    using namespace Afterimage;
    if(!Body||!Body->Root.IsValid()||Body->Root->IsHidden()||!Body->Braced)return false;
    const auto* Stock=Body->Part[Outland::Skeleton::Rifle].Get();
    if(!Stock||!Stock->IsVisible()||!Stock->GetNumSections())return false;
    Both=Body->CheckedLeft;
    const FTransform Base=Body->Root->GetActorTransform();
    for(int32 Side=Both?0:1;Side<2;++Side)
    {
        const int32 Hand=Side?HandR:HandL;
        const auto* Glove=Body->Part[Hand].Get();
        const auto* Forearm=Body->Part[Hand-1].Get();
        const auto* Limb=Body->Part[Hand-2].Get();
        if(!Glove||!Forearm||!Limb||!Glove->IsVisible()||!Glove->GetNumSections())return false;
        const FVector Palm=Glove->GetComponentTransform().TransformPosition(FVector(0,0,-8.7));
        const double Gap=FVector::Distance(Palm,Base.TransformPosition(Body->Contact[Side]));
        const double Upper=FVector::Distance(Forearm->GetComponentLocation(),Limb->GetComponentLocation());
        const double Lower=FVector::Distance(Glove->GetComponentLocation(),Forearm->GetComponentLocation());
        if(!FMath::IsFinite(Gap)||FMath::Abs(Upper-24.)>.01||FMath::Abs(Lower-23.)>.01)return false;
        MaxGap=FMath::Max(MaxGap,Gap);
    }
    return MaxGap<=.05;
}
bool FOutlandsRig::RollPose(double& Inversion,double& LegError)const
{
    if(!Body||!Body->Root.IsValid()||Body->Root->IsHidden())return false;
    auto Position=[&](int32 Id){return Body->Part[Id]->GetComponentLocation();};
    const FVector Back=Position(Afterimage::Body)-Position(Afterimage::Waist);
    if(Back.ContainsNaN()||Back.Size()<40.||Back.Size()>56.)return false;
    Inversion=FMath::Max(Inversion,-Back.GetSafeNormal().Z);
    for(int32 J:{int32(Afterimage::ThighL),int32(Afterimage::ThighR)})
    {
        const double Thigh=FVector::Distance(Position(J),Position(J+1));
        const double Shin=FVector::Distance(Position(J+1),Position(J+2));
        if(!FMath::IsFinite(Thigh)||!FMath::IsFinite(Shin))return false;
        LegError=FMath::Max(LegError,FMath::Max(FMath::Abs(Thigh-39.),FMath::Abs(Shin-35.)));
    }
    return LegError<=.01;
}
#endif

// The silhouette is different on each side of a pilot. Test the five tall
// rigid pieces against the *unadjusted* boom, never against our result. That
// keeps a broad pauldron from driving a camera oscillation at the edge.
double FOutlandsRig::Clearance(FVector From,FVector Focus,FVector Side)const
{
    if(!Body||!Body->Root.IsValid()||Side.IsNearlyZero())return 0.;
    const FVector Ray=(Focus-From).GetSafeNormal();
    const FVector Across=FVector::VectorPlaneProject(Side,Ray).GetSafeNormal();
    const FVector Vertical=(Ray^Across).GetSafeNormal();
    if(Vertical.IsNearlyZero())return 0.;
    double Needed=0.;
    for(int32 J : {Afterimage::Head,Afterimage::Body,Afterimage::PanelL,Afterimage::PanelR,Afterimage::Device})
    {
        const auto* Shell=Body->Part[J].Get();
        if(!Shell||!Shell->IsVisible())continue;
        const FVector Extent=Shell->Bounds.BoxExtent;
        const FVector Delta=Shell->Bounds.Origin-From;
        if((Delta|Ray)<0.)continue;
        const double Height=FMath::Abs(Delta|Vertical)-(Extent|Vertical.GetAbs());
        const double Ignore=FMath::SmoothStep(2.,16.,Height);
        const double Edge=(Delta|Across)+(Extent|Across.GetAbs())+11.;
        Needed=FMath::Max(Needed,(1.-Ignore)*FMath::Clamp(Edge*1.22,0.,15.));
    }
    return Needed;
}

AActor* FOutlandsRig::Actor()const{return Body?Body->Root.Get():nullptr;}
FVector FOutlandsRig::Muzzle()const{return Body?Body->Tip:FVector::ZeroVector;}
const UProceduralMeshComponent* FOutlandsRig::Weapon(int32 Id)const
{
    return Body&&Body->Hardware.Carries(Id)?Body->Part[Outland::Skeleton::Rifle].Get():nullptr;
}
void FOutlandsRig::Hide()
{
    if(auto* A=Actor()){
        if(!A->IsHidden()){Body->Cloth.Park();Body->Hardware.Stow();}
        A->SetActorHiddenInGame(true);
    }
}
void FOutlandsRig::Reset()
{
    if(auto* A=Actor()){A->SetActorHiddenInGame(true);A->Destroy();}
    Body.Reset();
}

bool FOutlandsRig::CanTravel(const AField& F)const
{
    const auto* A=Actor();
    if(!A||!F.P||F.P->JourneyId!=FluxJourney::Outlands||F.Practice||F.Proof.Active||
        !F.Ready||F.Dead||F.HP<=0.f||F.Clear||A->GetWorld()!=F.GetWorld()||
        A->IsActorBeingDestroyed()||F.GetCapsuleComponent()->IsSimulatingPhysics()||
        (F.GetMesh()&&F.GetMesh()->IsAnySimulatingPhysics())||!Body->Fits(*F.P))return false;
    if(!Body->Cloth.AttachedTo(A))return false;
    for(const auto& Joint:Body->Part)
    {
        const auto* Piece=Joint.Get();
        if(!Piece||!Piece->IsRegistered()||Piece->GetOwner()!=A||
            Piece->GetAttachParent()!=A->GetRootComponent()||Piece->IsSimulatingPhysics()||
            Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
    }
    return true;
}

void FOutlandsRig::Park()
{
    Hide();
    if(!Body)return;
    Body->Cloth.Park();
    Body->Run=Body->Stride=Body->Tuck=Body->Watch=0.;
    Body->Heading=FVector::ForwardVector;
    Body->Tip=FVector::ZeroVector;
}
