#include "SightlineVisual.h"
#include "SlipstreamMotion.h"
#include "BattalionMotion.h"
#include "SightlineMotion.h"
#include "ArcCombat.h"
#include "ImpactRig.h"
#include "Engine/World.h"
#include "Field.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PursuitMotion.h"
#include "BreakshoreCrest.h"

namespace RivetGuard
{
bool Ready(int32 Type,int32 Tier);
void Emit(int32 Type,int32 Tier,int32 Slot,int32 House,UProceduralMeshComponent& Mesh,
    UMaterialInterface* Surface,UMaterialInstanceDynamic* Light);
}

namespace RivetArms
{
bool Ready(int32 Type,int32 Tier);
void Emit(int32 Type,int32 Tier,bool Sleeve,UProceduralMeshComponent& M,
          UMaterialInterface* Surface,UMaterialInstanceDynamic* Signal);
}

namespace PursuitArt
{
bool Ready(int32 Family,int32 Tier);
void Emit(int32 Family,int32 Tier,int32 Slot,UProceduralMeshComponent& Mesh,
    UMaterialInterface* Paint,UMaterialInstanceDynamic* Light);
}

bool StudioMotion::Legacy()
{
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicCombatMotion"));
    return Original;
}

namespace SightlineVisual
{
namespace Assembly
{
static FString Name(int32 Type,int32 Tier,int32 Slot)
{
    static const TCHAR* const Roles[]={TEXT("vanguard"),TEXT("lancer"),TEXT("bulwark")};
    static const TCHAR* const Quality[]={TEXT("near"),TEXT("mid"),TEXT("far")};
    static const TCHAR* const Key[]={TEXT("thigh"),TEXT("thigh"),TEXT("upper"),TEXT("upper"),TEXT("torso"),
        TEXT("head"),TEXT("shin"),TEXT("shin"),TEXT("foot"),TEXT("foot"),TEXT("hand"),TEXT("hand")};
    if(BattalionMotion::Supports(Type))
    {
        static const TCHAR* const Squad[]={TEXT("sentinel"),TEXT("harvester"),TEXT("mender"),TEXT("bastion"),TEXT("scorpion"),TEXT("sapper"),TEXT("monk")};
        return FString::Printf(TEXT("batt_%s_%s_%s"),Squad[BattalionMotion::Index(Type)],Quality[Tier],Key[Slot]);
    }
    if(SlipstreamMotion::Supports(Type))
    {
        static const TCHAR* const Wings[]={TEXT("wisp"),TEXT("reaper"),TEXT("hornet"),TEXT("wasp")};
        return FString::Printf(TEXT("slip_%s_%s_%s"),Wings[SlipstreamMotion::Index(Type)],Quality[Tier],Key[Slot]);
    }
    return FString::Printf(TEXT("sight_%s_%s_%s"),Roles[Type],Quality[Tier],Key[Slot]);
}

static bool Available(int32 Type,int32 Tier)
{
    if(Type<0||(Type>2&&!SlipstreamMotion::Supports(Type)&&!BattalionMotion::Supports(Type))||Count(Tier)==0)return false;
    // Actor binding runs on the game thread. Probe once per family and tier.
    static int8 Checked[14][3]={};
    const int32 Family=BattalionMotion::Supports(Type)?7+BattalionMotion::Index(Type):Type<=2?Type:3+SlipstreamMotion::Index(Type);
    int8& State=Checked[Family][Tier];
    if(!State)
    {
        State=1;
        for(int32 Slot=0;Slot<Count(Tier);++Slot)
        {
            if((Slot&1)&&Slot!=5)continue;
            if(IFileManager::Get().FileSize(*(FPaths::ProjectContentDir()/TEXT("Models")/(Name(Type,Tier,Slot)+TEXT(".tri"))))<=0)
            {
                UE_LOG(LogTemp,Warning,TEXT("Incomplete Sightline model %d tier %d"),Type,Tier);
                State=-1;
                break;
            }
        }
    }
    return State>0;
}

static void Lamp(FHostile& B)
{
    B.Sight.LightCode=INDEX_NONE;
    B.Sight.Signal.Reset();
    auto* Part=B.Sight.Part[B.Sight.Tier==0?5:4];
    for(int32 I=0;I<Part->GetNumSections();++I)
    {
        auto* Material=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
        if(!Material)continue;
        const auto Color=Material->K2_GetVectorParameterValue(TEXT("Color"));
        if(FMath::Max3(Color.R,Color.G,Color.B)>2)
        {
            B.Sight.Signal=Material;
            break;
        }
    }
}

// Telegraphs, strikes and interrupts own their original animation outright.
static bool Committed(const FHostile& B)
{
    return B.Wind>0||B.Strike>0||B.Stun>0||B.Dash>0||B.Guard>0;
}
static bool Locked(const FHostile& B)
{
    return Committed(B)||B.Flash>0||B.Sight.Pulse.Active()||B.Sight.PursuitTrail>0;
}
static void Travel(FHostile& B,float Dt)
{
    if(B.Sight.Pulse.Active())B.Sight.Pulse.Step(Dt,Committed(B));
    if(B.Sight.Pursuit&&B.Type==4)
        B.Sight.PursuitTrail=PursuitMotion::Follow(B.Sight.PursuitTrail,B.Dash,Dt);
    B.Sight.Detail.Travel(Dt,B.Sight.Tier,Locked(B));
    B.Sight.Mount.Travel(Dt);
    if(StudioMotion::Legacy()||(!B.Sight.Pursuit&&SlipstreamMotion::Supports(B.Type)))return;
    const FVector Delta=B.Pos-B.Actor->GetActorLocation();
    const FVector Step=FRotator(0,B.Turn,0).UnrotateVector(Delta)/FMath::Max(.01f,B.Scale);
    const bool Travel=B.Wind<=0&&B.Dash<=0&&B.Stun<=0&&B.Strike<=0;
    B.Sight.Feet.Step(float(Step.X),float(Step.Y),Dt,Travel);
    const float Heading=FMath::UnwindDegrees(B.Turn-float(B.Actor->GetActorRotation().Yaw));
    B.Sight.Body.Observe(B.Sight.Feet,float(Step.X),float(Step.Y),Heading,Dt,
        B.Sight.Tier==0,ImpactMotion::Heavy(B.Type),Travel,B.Sight.Detail.Still,B.Strafe);
}
// Read just the navigable strip below this actor. An actor under a gallery
// never adopts the height of its ceiling. Include one stride outside the
// ramp ends for the preceding and trailing foot.
static RailSoles::FGrade Surface(const FFluxNav& Nav,const FHostile& B)
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicRailSoles"));
    if(!Nav.Spans.Num()||B.Scale<.01f||B.Patrol.Kind||Old||ImpactRig::Classic()||
       StudioMotion::Legacy()||(ImpactMotion::Role(B.Type)<0&&!B.Sight.Pursuit))return {};
    const double SideMargin=80.*B.Scale;
    for(const auto& S:Nav.Spans)
    {
        if(S.Layer==1||S.Layer==3)continue;
        const bool Stacked=S.Layer==2||S.Layer==4;
        FVector Unit;
        double Along;
        if(Stacked)
        {
            if(FMath::Abs(S.Across(B.Pos))>S.Width+.01)continue;
            Unit=S.Axis;
            Along=S.Along(B.Pos);
        }
        else
        {
            const FVector D=S.Local(B.Pos);
            if(FMath::Abs(D.Y)>Highline::Lane+.01)continue;
            Unit=S.Vertical?FVector::RightVector:FVector::ForwardVector;
            if(D.X>0)Unit=-Unit;
            Along=S.Outer()-FMath::Abs(D.X);
        }
        const double Run=Stacked?2048.:Highline::Run;
        const double Slope=Stacked?.25:Highline::Grade;
        if(Along<=-SideMargin||Along>=Run+SideMargin||
           FMath::Abs(B.Pos.Z-(S.Layer==4?512.:0.)-Slope*FMath::Clamp(Along,0.,Run))>1.)continue;
        const FVector Local=B.Actor->GetActorQuat().UnrotateVector(Unit);
        return {float(Local.X),float(Local.Y),float(Slope),float(-Along/B.Scale),float((Run-Along)/B.Scale)};
    }
    return {};
}
static void Apply(FHostile& B,float Age,float Look)
{
    auto& Joints=B.Sight.Last;
    const float Reaction=B.Sight.Pulse.Active()&&!Committed(B)?B.Sight.Pulse.Read():-1.f;
    const SightlineMotion::FInput Input={B.Type,B.Sight.Tier,B.Phase,B.Stride,B.Strafe,Age,
        B.Wind>0?1.f-B.Wind/FMath::Max(.001f,B.WindMax):0.f,B.Strike,B.Flash,B.Stun,Look,
        ((B.Pattern-((B.Strike>0||B.Sight.PursuitTrail>0)?1:0))&1)?1.f:-1.f};
    const bool Wing=SlipstreamMotion::Supports(B.Type);
    const bool Ground=BattalionMotion::Supports(B.Type);
    const auto* Feet=((!Wing||B.Sight.Pursuit)&&!StudioMotion::Legacy()&&B.Sight.Feet.Blend>.001f)?
        &B.Sight.Feet:nullptr;
    const float Power=B.Sight.Pursuit?PursuitMotion::Evaluate(Input,B.Sight.PursuitTrail,Joints,Feet,Reaction):
        Ground?BattalionMotion::Evaluate(Input,B.Dash,B.Guard,Joints,Feet,Reaction):
        Wing?SlipstreamMotion::Evaluate(Input,B.Dash,Joints):SightlineMotion::Evaluate(Input,Joints,Feet,Reaction);
    B.Sight.Detail.Apply(Input,Locked(B),Joints);
    if((!Wing||B.Sight.Pursuit)&&!StudioMotion::Legacy())
        B.Sight.Body.Pose(Input,B.Sight.Feet,B.Sight.Detail.Still,Locked(B),Joints);
    auto& Mount=B.Sight.Mount;
    if(Mount.Armed)
    {
        const FVector Local=B.Actor->GetActorTransform().InverseTransformPosition(
            B.Sight.Aiding?B.Sight.Patient:B.Lock);
        Mount.Aim={float(Local.X),float(Local.Y),float(Local.Z)};
        Mount.Pose(Input,B.Sight.Body,B.Sight.Detail.Still,Joints);
        if(B.Sight.Implement)
        {
            const auto& Grip=Mount.Palm;
            B.Sight.Implement->SetRelativeTransform(FTransform(FRotator(Grip.Pitch,Grip.Yaw,Grip.Roll),
                FVector(Grip.X,Grip.Y,Grip.Z)));
        }
    }
    // Keep the uncorrected source as the reference for the folding animation.
    // In the first step of a fall the same per-boot placement is still applied.
    SightlineMotion::FJoint Display[12];
    const auto* Draw=Joints;
    if(B.Sight.FeetSurface.Rate>0)
    {
        FMemory::Memcpy(Display,Joints,sizeof(Display));
        RailSoles::Set(B.Sight.FeetSurface,B.Type,B.Sight.Tier,Display);
        Draw=Display;
    }
    for(int32 Slot=0;Slot<Count(B.Sight.Tier);++Slot)
    {
        const auto& J=Draw[Slot];
        B.Sight.Part[Slot]->SetRelativeTransform(FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),
            FVector(J.X,J.Y,J.Z),FVector(1,1,J.Stretch)));
    }
    if(IsValid(B.Sight.Crest[0]))BreakshoreCrest::Turn(B,Input);
    const int32 Level=FMath::RoundToInt(Power*5);
    if(B.Sight.LightCode!=Level)
    {
        B.Sight.LightCode=Level;
        if(auto* Material=B.Sight.Signal.Get())
        {
            const FColor Lamps[]={FColor(255,32,57),FColor(49,238,255),FColor(255,57,13)};
            const int32 Tint=Ground?BattalionMotion::Lamp(B.Type):SlipstreamMotion::Lamp(B.Type);
            const FColor Signal=(Ground||Wing)?FColor(uint8((Tint>>16)&255),uint8((Tint>>8)&255),uint8(Tint&255)):Lamps[B.Type];
            const float Gain=B.Sight.Detail.Fitted||B.Sight.Mount.Armed||IsValid(B.Sight.Crest[0])?B.Sight.Detail.Gain:1.f;
            Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Signal)*(Level*.2f*Gain));
        }
    }
}

static void Populate(FHostile& B,int32 Tier)
{
    auto& Rig=B.Sight;
    BreakshoreCrest::Strip(B);
    const int32 Before=Count(Rig.Tier);
    const int32 After=Count(Tier);
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicPursuit"))||
        FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
    const int32 Family=PursuitMotion::Index(B.Type);
    UMaterialInterface* Paint=nullptr;
    UMaterialInstanceDynamic* Light=nullptr;
    static const bool Stock=FParse::Param(FCommandLine::Get(),TEXT("ClassicLivery"));
    const bool Modern=!Classic&&!StudioMotion::Legacy();
    const bool Fitted=Modern&&!Stock&&Rig.Detail.House>=0&&RivetGuard::Ready(B.Type,Tier);
    static const bool OldArms=FParse::Param(FCommandLine::Get(),TEXT("ClassicSidearms"));
    const bool Armed=Modern&&!OldArms&&RivetArms::Ready(B.Type,Tier);
    const bool Hunter=Family>=0&&Modern&&PursuitArt::Ready(Family,Tier);
    if(Fitted||Hunter||Armed)
    {
        Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
        auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
        if(Paint&&Signal)
        {
            Light=UMaterialInstanceDynamic::Create(Signal,B.Actor);
            if(Light)Light->SetVectorParameterValue(TEXT("Color"),FLinearColor(4,.1f,.1f));
        }
    }
    Rig.Detail.Fitted=Fitted&&Light!=nullptr;
    if(!Rig.Detail.Fitted||Tier!=0)Rig.Detail.Rest=0;
    if(Tier!=0)for(auto& Foot:Rig.Body.Foot)Foot.Held=false;
    Rig.Pursuit=Family>=0&&Light!=nullptr&&(Hunter||Fitted);
    Rig.Mount.Armed=Armed&&Light!=nullptr&&(B.Type!=4||Rig.Pursuit);
    if(Rig.Implement)
    {
        Rig.Implement->DestroyComponent();
        Rig.Implement=nullptr;
    }
    const auto Special=[&](int32 I)
    {
        return Rig.Mount.Armed&&(Tier?I==3:(I==11||(I==10&&RivetArms::Pair(B.Type))));
    };
    if(!Rig.Pursuit)Rig.PursuitTrail=0;
    for(int32 I=After;I<Before;++I)
    {
        Rig.Part[I]->DestroyComponent();
        Rig.Part[I]=nullptr;
    }
    for(int32 I=0;I<After;++I)
    {
        auto*& Part=Rig.Part[I];
        const bool Fresh=I>=Before;
        if(Fresh)
        {
            Part=NewObject<UProceduralMeshComponent>(B.Actor);
            Part->SetupAttachment(B.Actor->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
        }
        else
        {
            Part->ClearAllMeshSections();
            Part->EmptyOverrideMaterials();
        }
        Part->SetCastShadow(I==4 || (Tier==0&&(I<4 || (BattalionMotion::Supports(B.Type)&&(I==5||I>=10)))));
        // Fitted pairs keep asymmetrical shoulder and greave colors.
        if(Special(I))RivetArms::Emit(B.Type,Tier,Tier==0,*Part,Paint,Light);
        else if((I&1)&&I!=5&&(!Rig.Detail.Fitted||I>=9))
        {
            // Mesh and material match its pair. No second parsing or material instances.
            auto* First=Rig.Part[I-1];
            for(int32 Index=0;Index<First->GetNumSections();++Index)
            {
                if(auto* Section=First->GetProcMeshSection(Index))
                {
                    Part->SetProcMeshSection(Index,*Section);
                    Part->SetMaterial(Index,First->GetMaterial(Index));
                }
            }
        }
        else if(Rig.Detail.Fitted)RivetGuard::Emit(B.Type,Tier,I,Rig.Detail.House,*Part,Paint,Light);
        else if(Rig.Pursuit)PursuitArt::Emit(Family,Tier,I,*Part,Paint,Light);
        else FluxLoadMesh(Part,Name(B.Type,Tier,I));
        if(Fresh)Part->RegisterComponent();
        if(I<4)B.Limb[I]=Part;
    }
    Rig.Tier=Tier;
    // Keep the core handle current after every tier change. Near rigs have a
    // separate animated head. The reduced tiers merge its lamp into the shell.
    // Damage uses the tier-independent Wildhunt eye, never the shell pivot.
    if(B.Type==8||B.Type==20||BattalionMotion::Supports(B.Type))B.Core=Rig.Part[Tier==0?5:4];
    Lamp(B);
    if(Tier==0&&Modern&&!Stock)BreakshoreCrest::Fit(B);
    if(Rig.Mount.Armed)
    {
        // A stock body has its own dynamic signal. The weapon and both
        // wrist pistons always follow that same attack and visibility lamp.
        auto* LampMaterial=Rig.Signal.IsValid()?Rig.Signal.Get():Light;
        if(LampMaterial!=Light)
            for(int32 I=0;I<After;++I)if(Special(I)&&Rig.Part[I]->GetNumSections()>1)
                Rig.Part[I]->SetMaterial(1,LampMaterial);
        if(!Tier)
        {
            auto*& Part=Rig.Implement;
            Part=NewObject<UProceduralMeshComponent>(B.Actor);
            Part->SetupAttachment(B.Actor->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCastShadow(true);
            RivetArms::Emit(B.Type,0,false,*Part,Paint,LampMaterial);
            Part->RegisterComponent();
        }
    }
    Apply(B,Rig.LastAge,Rig.LastAim);
}
}

FVector Port(const FHostile& B)
{
    const auto& P=B.Sight.Mount.Port;
    return B.Actor->GetActorTransform().TransformPosition(FVector(P.X,P.Y,P.Z));
}

FVector Discharge(AField& F,FHostile& B,const FVector& Stock,const FVector& Target)
{
    auto& Mount=B.Sight.Mount;
    if(B.Maneuver.Custom()||!Mount.Armed||!RivetArms::Shooter(B.Type)||!IsValid(B.Actor)||B.Sight.Tier<0)return Stock;
    Mount.FiringEvent();
    const FVector Tip=Port(B);
    const FVector To=Target-Stock;
    // A projected barrel may overlap a close target, a pillar or a barred
    // door. Never let a pose bypass the old cover test or fire backwards.
    if(!F.GetWorld()||To.SizeSquared()<1||(To|(Target-Tip))<10*To.Size()||
       FVector::DistSquared(B.At(85),B.Actor->GetActorLocation())>64.)return Stock;
    FCollisionQueryParams Skip(NAME_None,false,&F);
    Skip.AddIgnoredActor(B.Actor);
    auto Clear=[&](const FVector& From,const FVector& End)
    {
        return !F.GetWorld()->LineTraceTestByChannel(From,End,ECC_Visibility,Skip);
    };
    if(!Clear(Stock,Tip)||!Clear(Stock,Target)||!Clear(Tip,Target))return Stock;
    const float Range=float(FVector::DistSquared(Tip,F.GetActorLocation()));
    if(F.OutputCab.Applied.Flash>15&&!F.OutputCab.Applied.Compact&&Range>165*165&&Range<2350*2350)
    {
        const FLinearColor Hue=B.Type==18?FLinearColor(3.3f,.64f,.11f):
            B.Type==9?FLinearColor(2.96f,.25f,1.36f):B.Type==10?FLinearColor(.22f,2.72f,1.26f):
            B.Type==19?FLinearColor(.49f,1.57f,3.12f):FLinearColor(.23f,1.84f,3.11f);
        const bool Broad=B.Type==9||B.Type==15||B.Type==18;
        F.Flare(Tip,Hue,(Broad?29.f:21.f)*B.Scale,.083f,Broad?1:2,1.52f);
    }
    return Tip;
}

bool Bind(FHostile& B,int32 Tier)
{
    if(B.Maneuver.Custom()||B.Sight.Tier!=INDEX_NONE||!IsValid(B.Actor)||!B.Actor->GetRootComponent()||!Assembly::Available(B.Type,Tier))return false;
    Assembly::Populate(B,Tier);
    return true;
}

bool Retier(FHostile& B,int32 Tier)
{
    if(B.Maneuver.Custom()||B.Sight.Tier==INDEX_NONE||!IsValid(B.Actor)||!Assembly::Available(B.Type,Tier))return false;
    if(B.Sight.Tier!=Tier)Assembly::Populate(B,Tier);
    return true;
}

void SlipPose(const FFluxNav& Nav,FHostile& B,float Dt,float Age,const FVector& Target)
{
    auto& Rig=B.Sight;
    if(RivetGuardMotion::Index(B.Type)>=0)B.Lift=Rig.Body.Air;
    Assembly::Travel(B,Dt);
    B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
    Rig.LastAge=Age;
    const bool Follow=Rig.Mount.Armed&&RivetArms::Shooter(B.Type)&&B.Strike>.2f;
    const FVector AimAt=Rig.Aiding?Rig.Patient:B.Wind>0||B.Dash>0||Follow?B.Lock:Target;
    const float Aim=FMath::Clamp(float((AimAt-B.At(164)).Rotation().Pitch),-13.f,13.f);
    Rig.LastAim=FMath::FInterpTo(Rig.LastAim,Aim,Dt,14.f);
    Rig.FeetSurface=Assembly::Surface(Nav,B);
    Assembly::Apply(B,Age,Rig.LastAim);
}

bool Pose(const FFluxNav& Nav,FHostile& B,float Dt,float Speed,float Age,const FVector& Target)
{
    // Proofroom uses Type 0 on its own fixtures. Only this explicit binding opts in.
    if(B.Sight.Tier==INDEX_NONE||B.Type<0||B.Type>2||!IsValid(B.Actor))return false;
    B.Lift=B.Sight.Body.Air;
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/250.f,0.f,1.f),Dt,13.f);
    B.Phase+=Dt*Speed*.038f/FMath::Max(B.Scale,.01f);
    const bool Follow=B.Sight.Mount.Armed&&RivetArms::Shooter(B.Type)&&B.Strike>.2f;
    const FVector Delta=(B.Wind>0||B.Dash>0||Follow?B.Lock:Target)-B.Pos;
    B.Turn=FMath::FixedTurn(B.Turn,float(Delta.Rotation().Yaw),Dt*370.f);
    Assembly::Travel(B,Dt);
    B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
    auto& Rig=B.Sight;
    Rig.LastAge=Age;
    const float Aim=FMath::Clamp(float((Delta-FVector(0,0,164*B.Scale)).Rotation().Pitch),-13.f,13.f);
    Rig.LastAim=FMath::FInterpTo(Rig.LastAim,Aim,Dt,14.f);
    Rig.FeetSurface=Assembly::Surface(Nav,B);
    Assembly::Apply(B,Age,Rig.LastAim);
    return true;
}
}
