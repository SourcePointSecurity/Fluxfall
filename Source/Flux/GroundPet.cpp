#include "GroundPet.h"
#include "EscortMetal.h"
#include "EscortRig.h"
#include "Field.h"
#include "GroundKinetics.h"
#include "PetReplyPose.h"
#include "BondPose.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace GroundPet
{
#include "GroundParts.inl"
#include "PartnerParts.inl"
static_assert(GroundKinetics::Rime==FieldPet::Rime&&GroundKinetics::Brim==FieldPet::Brim&&GroundKinetics::Mica==FieldPet::Mica);

struct FRig
{
    int32 Id=0;
    bool Low=false;
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Part[GroundKinetics::MaxJoints];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[2];
    int32 Keys[2]={INDEX_NONE,INDEX_NONE};
    FVector Tip=FVector::ZeroVector;
};

static FTransform Local(const GroundKinetics::Joint& J)
{
    return FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.At.X,J.At.Y,J.At.Z),FVector(J.SX,J.SY,J.SZ));
}

void Release(FRig& R)
{
    for(auto& M:R.Part)
    {
        if(auto* Part=M.Get())Part->DestroyComponent();
        M.Reset();
    }
    R.Owner.Reset();
    for(auto& Lamp:R.Lamp)Lamp.Reset();
    R.Id=0;
}
static bool Shadow(int32 I){return I==0||I==1||I==4||I==5;}
TSharedPtr<FRig> Bind(AField& F,AActor& Owner,int32 Id)
{
    if(!IsValid(&Owner)||!IsValid(Owner.GetRootComponent())||!GroundKinetics::Count(Id))return {};
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Signal)return {};
    const int32 Level=F.P?FieldPet::Level(FieldPet::XP(*F.P,Id)):1;
    const int32 Tier=Level>=12?2:Level>=6?1:0;
    auto Rig=MakeShared<FRig>();
    Rig->Id=Id;
    Rig->Owner=&Owner;
    for(auto& V:Rig->Lamp)
    {
        V=UMaterialInstanceDynamic::Create(Signal,&Owner);
        if(!V.IsValid())return {};
    }
    const auto* Names=Id==FieldPet::Rime?RimeParts:Id==FieldPet::Brim?BrimParts:Id==FieldPet::Mica?MicaParts:
        Id==1?FaroParts:Id==2?GasketParts:TockParts;
    for(int32 J=0;J<GroundKinetics::Count(Id);++J)
    {
        const int32 K=GroundKinetics::Channel(Id,J);
        auto* Part=NewObject<UProceduralMeshComponent>(&Owner);
        Rig->Part[J]=Part;
        Part->SetupAttachment(Owner.GetRootComponent());
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetReceivesDecals(false);
        if(GroundKinetics::NewRig(Id))Part->SetVisibleInRayTracing(false);
        Part->SetCastShadow(Shadow(J));
        if(!EscortMetal::Pair(*Part,Names[J],Tier,K<0?nullptr:Rig->Lamp[K].Get())||
           Part->GetNumSections()!=(K<0?2:4))
        {
            UE_LOG(LogTemp,Warning,TEXT("Escort missing assembly %s"),Names[J]);
            Release(*Rig);
            return {};
        }
    }
    FEscortPose Rest;
    Rest.Id=Id;
    Rest.Bond=Level;
    Rest.Tier=Tier;
    Pose(*Rig,Rest);
    for(auto& Part:Rig->Part)if(Part.IsValid())Part->RegisterComponent();
    return Rig;
}
static void Dye(FRig& R,int32 I,float Amount)
{
    const int32 Key=FMath::Clamp(FMath::RoundToInt(Amount*14.f),2,48);
    if(Key==R.Keys[I])return;
    if(auto* MID=R.Lamp[I].Get())
    {
        const FLinearColor Lens=R.Id==FieldPet::Rime?FLinearColor(.09f,.86f,1.f):
            R.Id==FieldPet::Brim?FLinearColor(1.f,.76f,.15f):R.Id==FieldPet::Mica?FLinearColor(.51f,1.f,.54f):
            R.Id==1?FLinearColor(1.f,.55f,.117f):
            R.Id==2?FLinearColor(.475f,1.f,.092f):FLinearColor(.18f,.89f,1.f);
        const FLinearColor Drive=R.Id==FieldPet::Rime?FLinearColor(.22f,.54f,1.f):
            R.Id==FieldPet::Brim?FLinearColor(1.f,.142f,.025f):R.Id==FieldPet::Mica?FLinearColor(1.f,.49f,.075f):
            R.Id==5?FLinearColor(.55f,.22f,1.f):Lens;
        auto Tone=(I==0?Lens:Drive)*(Key/14.f);
        Tone.A=1;
        MID->SetVectorParameterValue(TEXT("Color"),Tone);
        R.Keys[I]=Key;
    }
}
void Pose(FRig& R,const FEscortPose& P,FHeels* Heels)
{
    if(R.Id<=0||P.Id!=R.Id||!R.Owner.IsValid())return;
    GroundKinetics::Frame Result;
    GroundKinetics::Solve(Result,P);
    FieldPet::FReplyPose::Sample(P.LinkLeft,P.AnswerLeft,P.Flash,P.Reduced).Ground(R.Id,Result);
    FieldPet::FBondPose::Sample(P).Ground(R.Id,Result);
    if(Heels&&P.Air<.08f&&!P.Low)
    {
        Heels->Id=R.Id;Heels->Mask=0;
        Heels->Speed=P.Speed;Heels->Pivot=P.Pivot;
        const auto T=R.Owner->GetActorTransform();
        const float Facing=R.Owner->GetActorRotation().Yaw;
        for(int32 I=0;I<(R.Id==2?6:4);++I)if(Result.Planted[I])
        {
            const auto& End=Result.Parts[10+3*I];
            Heels->Mask|=1<<I;
            const auto Sole=End.Place(0.f,0.f,-GroundKinetics::Foot(R.Id,I).Z);
            Heels->At[I]=T.TransformPosition(FVector(Sole.X,Sole.Y,Sole.Z));
            Heels->Yaw[I]=Facing+End.Yaw;
        }
    }
    for(int32 J=0;J<GroundKinetics::Count(R.Id);++J)
    {
        auto* M=R.Part[J].Get();
        if(!M)continue;
        if(R.Low!=P.Low)
        {
            EscortMetal::Detail(*M,P.Low);
            if(Shadow(J))M->SetCastShadow(!P.Low);
        }
        M->SetRelativeTransform(Local(Result.Parts[J]));
    }
    R.Low=P.Low;
    R.Tip=FVector(Result.Tip.X,Result.Tip.Y,Result.Tip.Z);
    Dye(R,0,Result.Face);
    Dye(R,1,Result.Lamp);
}
FVector Muzzle(const FRig& R)
{
    const auto* Owner=R.Owner.Get();
    return Owner?Owner->GetActorTransform().TransformPosition(R.Tip):FVector::ZeroVector;
}
}

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroundPetKinematics,"Flux.Escort.Ground",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FGroundPetKinematics::RunTest(const FString&)
{
    using namespace GroundKinetics;
    for(int32 Id:{1,2,5,6,7,9})for(int32 N=0;N<1024;++N)
    {
        FEscortPose P;
        P.Id=Id;P.Time=N*.013f;P.Move=1;P.Stride=(N%64)/64.f;P.Speed=(N%128)*6.f;
        P.Air=(N%67)/67.f;
        P.Wind=(N%59)/59.f;P.Yaw=Sin(P.Time)*68;P.Pitch=Cos(P.Time)*24;
        P.FootZ[0]=9.f;P.FootZ[1]=-9.f;
        P.Low=N%2==0;
        Frame Out;
        Solve(Out,P);
        for(int32 J=0;J<GroundKinetics::Count(Id);++J)
        {
            const auto& Part=Out.Parts[J];
            const auto Test=Part.Place(1.3f,2.7f,-3);
            const auto Local=GroundPet::Local(Part);
            if(Local.ContainsNaN()||Local.GetScale3D().GetMin()<=0||
               !Local.TransformPosition(FVector(1.3,2.7,-3)).Equals(FVector(Test.X,Test.Y,Test.Z),.001))
            {
                AddError(TEXT("Pet pose basis"));
                return false;
            }
        }
        for(int32 I=0;I<Feet(Id);++I)
        {
            const int32 K=8+3*I;
            const float L=Length(Id,I<2);
            const auto* Leg=Out.Parts+K;
            if((Leg[0].Place(L)-Leg[1].At).Len()>.001f||(Leg[1].Place(L)-Leg[2].At).Len()>.001f)
            {
                AddError(TEXT("Pet foot discontinuity"));
                return false;
            }
        }
    }
    return true;
}
#endif
