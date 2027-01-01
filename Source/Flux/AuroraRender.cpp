#include "AuroraRender.h"
#include "KeeperMotion.h"
#include "BeaconBook.h"
#include "Field.h"
#include "Finish.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AuroraMotion
{
static FColor Primary(int32 Id)
{
    static const FColor Tint[]={
        FColor(97,238,255),FColor(255,224,122),FColor(255,147,80),
        FColor(175,255,114),FColor(80,255,182),FColor(233,154,255)
    };
    static_assert(UE_ARRAY_COUNT(Tint)==Models);
    return Tint[FMath::Clamp(Id-Fanlight,0,Models-1)];
}
static FTransform Map(const FLink& Link)
{
    const FVector Q(Link.Pivot.X,Link.Pivot.Y,Link.Pivot.Z);
    const FVector D(Link.Shift.X,Link.Shift.Y,Link.Shift.Z);
    const auto R=FRotator(Link.Pitch,Link.Yaw,Link.Roll).Quaternion();
    return FTransform(R,Q-R.RotateVector(Q)+D);
}
}
int32 FAuroraRig::Identify(const FString& Key)
{
    static const TCHAR* const Files[]={TEXT("fanlight_"),TEXT("tapper_"),TEXT("stoker_"),TEXT("longspur_"),TEXT("cicada_"),TEXT("tine_")};
    static_assert(UE_ARRAY_COUNT(Files)==AuroraBook::Models);
    for(int I=0;I<AuroraBook::Models;++I)
        if(Key.StartsWith(Files[I],ESearchCase::CaseSensitive))return I+AuroraBook::Fanlight;
    return INDEX_NONE;
}
bool FAuroraRig::IsEmitter(int32 Receiver,FColor Ink)
{
    return AuroraBook::Handles(Receiver)&&Ink==AuroraMotion::Primary(Receiver);
}
const TCHAR* FAuroraRig::Unique(int32 GunId)
{
    switch(GunId)
    {
    case AuroraBook::Sunspoke:return TEXT("fanlight_sunspoke_preview");
    case AuroraBook::Counterflow:return TEXT("stoker_counterflow_preview");
    case AuroraBook::Lockwing:return TEXT("cicada_lockwing_preview");
    default:return nullptr;
    }
}
const TCHAR* FAuroraRig::InstrumentPreview(const UFluxSave& Profile,int32 GunId)
{
    if(KeeperMotion::Family(GunId)<0||!BeaconBook::Worn(Profile,GunId))return nullptr;
    switch(GunId)
    {
    case 415:return TEXT("tapper_breaksong_preview");
    case 431:return TEXT("longspur_northglass_preview");
    case 447:return TEXT("tine_twinflash_preview");
    default:return nullptr;
    }
}
void FAuroraRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp)
{
    using namespace AuroraBook;
    *this=FAuroraRig{};
    if(!Handles(Id)||!Action||F.VectorParts.Num()<6)return;
    Model=Id;Drive=Action;Lamps[0]=Lamp;
    SignatureZone=Zone(F.P->Equipped);
    if(SignatureZone>=0&&Model!=Fanlight+2*SignatureZone)SignatureZone=INDEX_NONE;
    F.Badge->SetRelativeLocation({0,-3.15,0});
    bool Complete=F.Weapon->GetNumSections()>0&&F.ReloadMag->GetNumSections()>0&&Action->GetNumSections()>0;
    const FString Prefix=Enamel::Model(Id);
    const auto Skin=[&](int32 Slot,const TCHAR* Key)
    {
        auto* Mesh=F.VectorParts[Slot].Get();
        Lamps[Slot+1]=FFluxVectorRig::Load(Mesh,Prefix+Key,Finish);
        Mesh->SetRelativeTransform(FTransform::Identity);
        Visible[Slot]=Bound[Slot]=Mesh->GetNumSections()>0;
        Complete&=Bound[Slot];
    };
    // Attempt the collector rig only on a matching item and a worn frame.
    // Roll back the whole set on a missing instrument mesh. No partial swap.
    const int32 Item=F.P->Equipped;
    if(Complete&&KeeperMotion::Family(Item)==Model&&InstrumentPreview(*F.P,Item))
    {
        const TCHAR* Body=Model==Tapper?TEXT("_breaksong_frame"):Model==Longspur?TEXT("_northglass_frame"):TEXT("_twinflash_frame");
        Lamps[0]=FFluxVectorRig::Load(F.Weapon.Get(),Prefix+Body,Finish);
        Complete=F.Weapon->GetNumSections()>0&&Lamps[0].IsValid();
        Skin(4,Model==Tapper?TEXT("_breaksong_choir"):Model==Longspur?TEXT("_northglass_rose"):TEXT("_twinflash_key"));
        if(Model==Tine)
        {
            Skin(0,TEXT("_twinflash_mirror_l"));
            Skin(1,TEXT("_twinflash_mirror_r"));
            Complete=Complete&&Lamps[1].IsValid()&&Lamps[2].IsValid();
        }
        Instrument=Complete&&Lamps[5].IsValid();
        if(!Instrument)
        {
            auto* Detail=F.VectorParts[4].Get();
            Detail->SetVisibility(false);
            Detail->ClearAllMeshSections();
            Bound[4]=Visible[4]=false;
            Lamps[5].Reset();
            Lamps[0]=FFluxVectorRig::Load(F.Weapon.Get(),Prefix+TEXT("_frame"),Finish);
            Complete=F.Weapon->GetNumSections()>0;
        }
    }
    switch(Model)
    {
    case Fanlight:
        Skin(0,TEXT("_bow_l"));Skin(1,TEXT("_bow_r"));Skin(2,TEXT("_nock"));
        if(SignatureZone==0)Skin(4,TEXT("_sunspoke"));
        break;
    case Tapper:
        Skin(0,TEXT("_pump"));Skin(1,TEXT("_pistons"));Skin(2,TEXT("_gauge"));
        break;
    case Stoker:
        Skin(0,TEXT("_coil"));Skin(1,TEXT("_jaw_l"));Skin(2,TEXT("_jaw_r"));
        if(SignatureZone==1)Skin(4,TEXT("_counterflow"));
        break;
    case Longspur:
        Skin(0,TEXT("_loop"));Skin(1,TEXT("_hammer"));Skin(2,TEXT("_lifter"));
        break;
    case Cicada:
        Skin(0,TEXT("_tape"));Skin(1,TEXT("_hub"));
        if(SignatureZone==2){Skin(2,TEXT("_fin_l"));Skin(4,TEXT("_fin_r"));}
        break;
    case Tine:
        if(!Instrument){Skin(0,TEXT("_fork_l"));Skin(1,TEXT("_fork_r"));}
        Skin(2,TEXT("_bridge"));
        break;
    default:break;
    }
    Skin(3,TEXT("_trigger"));
    // The iron furniture is one dedicated rigid mesh. The original frame
    // stays complete while the zoom optic is active, avoiding index cuts.
    Skin(5,TEXT("_iron"));
    if(!Complete)
    {
        for(auto& P:F.VectorParts){P->SetVisibility(false);P->ClearAllMeshSections();}
        Action->ClearAllMeshSections();F.ReloadMag->ClearAllMeshSections();
        const TCHAR* Special=Unique(F.P->Equipped);
        if(Special)FFluxVectorRig::Load(F.Weapon.Get(),Special,Finish);
        if(!Special||!F.Weapon->GetNumSections())FFluxVectorRig::Load(F.Weapon.Get(),Prefix+TEXT("_preview"),Finish);
        UE_LOG(LogTemp,Warning,TEXT("Incomplete Aurora kit %s. Using inventory geometry."),*Prefix);
        *this=FAuroraRig{};
        return;
    }
    Pose(F,0,0);Pull(F,0);
}
void FAuroraRig::Restore(AField& F)const
{
    if(!Active())return;
    const bool Held=F.Weapon->IsVisible();
    for(int I=0;I<6;++I)
    {
        const bool Show=Held&&Visible[I]&&(I!=5||!F.Sights.Ready());
        if(F.VectorParts[I]->IsVisible()!=Show)F.VectorParts[I]->SetVisibility(Show);
    }
}
void FAuroraRig::Pull(AField& F,float Finger)const
{
    if(Active()&&Bound[3])F.VectorParts[3]->SetRelativeTransform(AuroraMotion::Map(AuroraMotion::Trigger(Finger)));
}
void FAuroraRig::Shot(AField& F,float Strength,bool Bonus,bool Clear)
{
    using namespace AuroraBook;
    if(!Active())return;
    Movement.Fire(Model,F.P->IntervalFor(F.P->Equipped),Strength,Bonus);
    // Gameplay has already swept eye to muzzle. Never project a flare through cover.
    if(!Clear)return;
    const FVector Start=Tip(F);
    if(Start.ContainsNaN())return;
    const double Gap=FVector::DistSquared(Start,F.Eye->GetComponentLocation());
    if(Gap<256.||Gap>285.*285.)return;
    const int K=Model-Fanlight;
    constexpr float Duration[]={.038f,.062f,.025f,.048f,.028f,.033f};
    constexpr float Size[]={10.f,17.f,7.f,10.f,9.f,9.f};
    const float Lamp=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    const auto Base=FLinearColor::FromSRGBColor(AuroraMotion::Primary(Model));
    const auto Hue=FMath::Lerp(Base,FLinearColor::White,Bonus?.42f:.08f);
    F.FlashLight->SetWorldLocation(Start);
    F.FlashLight->SetLightColor(Hue);
    F.Energy=Duration[K];
    F.FlashLight->SetIntensity(F.Energy*23500.f*Lamp);
    if(Lamp<=0.f||F.Sparks.Num()>=223)return;
    const float Width=Size[K]*(Bonus?1.12f:1.f);
    F.Flare(Start,Hue*FMath::Min(1.f,Lamp),Width,F.Energy,Model==Stoker?1:2,1.14f);
    if(F.Sparks.Num()>=218)return;
    const auto Q=F.Weapon->GetComponentQuat();
    const FVector X=Q.GetAxisX(),Y=Q.GetAxisY(),Z=Q.GetAxisZ();
    const int S=(int(Movement.Index)&1)?1:-1;
    if(Model==Fanlight||Model==Tine)
    {
        // Split fins trace parallel, tapering wake marks. Keep the center open.
        for(int D=-1;D<=1;D+=2)
        {
            const FVector Wing=Y*double(D);
            const FVector A=Start+Wing*(Model==Tine?3.3:1.);
            const FVector B=Start+X*8.+Wing*(Model==Tine?4.8:7.);
            F.TraceLight(A,B,5,.42f,.039f);
            F.TraceLight(B,Start+X*19.+Wing*2.,5,.39f,.038f);
        }
    }
    else if(Model==Tapper)
    {
        for(int J=0;J<6;++J)
        {
            const auto Ray=Y.RotateAngleAxis(60.*J+12.*S,X);
            F.TraceLight(Start+Ray,Start+Ray*8.5+X*(J%2?13.:9.),0,.62f,.049f);
        }
    }
    else if(Model==Stoker)
    {
        const auto Ray=Y.RotateAngleAxis(Movement.Coil,X);
        for(int D=-1;D<=1;D+=2)
            F.TraceLight(Start+Ray*(3.8*D),Start+X*13.+Z*(.8*D),0,.70f,.039f);
    }
    else if(Model==Longspur)
    {
        F.TraceLight(Start+X*1.6,Start+X*24.,2,.7f,.038f);
        for(int D=-1;D<=1;D+=2)
            F.TraceLight(Start+X*3.,Start+X*9.+Y*(6.*D),2,.35f,.033f);
    }
    else F.TraceLight(Start,Start+X*12.+Y*(4.5*S)-Z*2.5,5,.81f,.026f);
}
FVector FAuroraRig::Tip(const AField& F)const
{
    const int Family=F.P->Gun().Model;
    const double End=AuroraMotion::Barrel[FMath::Clamp(Family-AuroraBook::Fanlight,0,AuroraBook::Models-1)];
    return F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition(FVector(End,0,2.5)));
}
void FAuroraRig::Pose(AField& F,float ReloadAlpha,float Delta)
{
    if(!Active()||!Drive.IsValid())return;
    const auto& State=F.Aurora;
    const bool Ready=State.Ready&&ReloadAlpha<=0.f;
    Movement.Advance(Delta,State.Charge,State.Heat,State.Signature);
    const bool Chambered=ReloadAlpha>=.76f||(F.Ammo>0&&ReloadAlpha<=0.f);
    const bool Seated=F.ReloadMag->IsVisible()&&(ReloadAlpha<=.05f||ReloadAlpha>=.70f);
    auto Out=Movement.Solve(Model,Chambered,Seated,ReloadAlpha);
    if(Instrument)KeeperMotion::Articulate(Model,Movement,Out,ReloadAlpha);
    Stroke=Out.Stroke;Cradle=Out.Cradle;
    Drive->SetRelativeLocation(FVector(Stroke,0,0));
    for(int I=0;I<5;++I)
    {
        if(I==3||!Bound[I])continue;
        Visible[I]=Out.Present[I];
        if(Visible[I])F.VectorParts[I]->SetRelativeTransform(AuroraMotion::Map(Out.Motion[I]));
    }
    Restore(F);
    const float Fill=FMath::Max3(Movement.Draw,Movement.Bloom,Movement.Temp);
    const int Gain=FMath::Clamp(FMath::RoundToInt(4+4*Fill+5*Out.Kick),4,13);
    const bool Mastered=SignatureZone>=0&&F.P->DungeonStage(SignatureZone)>=2;
    const int Code=Gain+(Ready?32:0)+(Mastered?64:0);
    if(Stage==Code)return;
    Stage=Code;
    auto Ink=AuroraMotion::Primary(Model);
    if(Instrument)
        Ink=Model==AuroraBook::Tapper?FColor(255,196,83):Model==AuroraBook::Longspur?FColor(115,255,212):FColor(202,167,255);
    const auto Tint=FMath::Lerp(FLinearColor::FromSRGBColor(Ink),FLinearColor::White,Ready?.38f:0.f);
    for(int I=0;I<7;++I)
        if(auto* M=Lamps[I].Get())
        {
            const bool Prize=Mastered&&(I==5||(Model==AuroraBook::Cicada&&I==3));
            const bool Tool=Instrument&&(I==5||(Model==AuroraBook::Tine&&I>=1&&I<=2));
            const auto Mark=Tool?FMath::Lerp(Tint,FLinearColor::White,.21f):Tint;
            M->SetVectorParameterValue(TEXT("Color"),(Prize?FLinearColor(1,.64f,.145f):Mark)*(.51f*Gain));
        }
}
void FAuroraRig::ReloadPose(AField& F,float Dip)const
{
    if(!Active()||Dip<=0.f)return;
    FVector P=F.Weapon->GetRelativeLocation();
    FRotator R=F.Weapon->GetRelativeRotation();
    // Additional local offsets from Field's reference 70/2/-23/+9.5 pose.
    const auto& Path=AuroraMotion::Paths[Model-AuroraBook::Fanlight];
    P.Z+=(Path.Lift-9.5)*Dip;
    R.Pitch+=(Path.Pitch-2.)*Dip;
    R.Yaw+=(Path.Yaw+23.)*Dip;
    R.Roll+=(Path.Roll-70.)*Dip;
    F.Weapon->SetRelativeLocationAndRotation(P,R);
}
