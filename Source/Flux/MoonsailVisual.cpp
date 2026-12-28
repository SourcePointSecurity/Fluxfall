#include "MoonsailVisual.h"
#include "SilverLayer.h"
#include "MoonsailDrive.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"

namespace MoonsailVisual
{
static_assert(Count==MoonsailDrive::Count);
bool Load(FRig&,int32,UProceduralMeshComponent&,UMaterialInterface*);

static FVector Position(const MoonsailDrive::V& V){return FVector(V.X,V.Y,V.Z);}
static FVector Place(const FHostile& B,const FVector& V)
{
    return B.At(0)+FRotator(0,B.Turn,0).RotateVector(V*B.Scale);
}
bool IsBound(const FHostile& B)
{
    return B.Moon.Active&&B.MoonRig&&B.MoonRig->Posed&&IsValid(B.Actor)&&IsValid(B.Core)
        &&B.Core==B.MoonRig->Part[1];
}
bool Body(const FHostile& B,int32 I,FVector& At,float& Radius)
{
    if(!IsBound(B)||I<0||I>=MoonsailDrive::Eyes)return false;
    At=Place(B,B.MoonRig->Socket[I]);
    Radius=MoonsailDrive::Radius(I)*B.Scale;
    return true;
}
FVector Core(const FHostile& B)
{
    return IsBound(B)?Place(B,B.MoonRig->Socket[0]):B.At(220);
}
FVector Tip(const FHostile& B,int32 Side)
{
    return IsBound(B)&&Side>=0&&Side<2?Place(B,B.MoonRig->Port[Side]):Core(B);
}
void Release(FHostile& B)
{
    if(!B.MoonRig)return;
    auto& R=*B.MoonRig;
    R.Posed=false;
    if(auto* Fill=R.Fill.Get())Fill->DestroyComponent();
    R.Fill.Reset();
    for(auto*& M:R.Part)
    {
        if(B.Core==M)B.Core=nullptr;
        for(auto*& Limb:B.Limb)if(Limb==M)Limb=nullptr;
        if(IsValid(M))M->DestroyComponent();
        M=nullptr;
    }
    B.MoonRig.Reset();
}
bool Bind(AField& F,FHostile& B)
{
    if(!B.Moon.Active||!IsValid(B.Actor)||!B.Actor->GetRootComponent()||
       B.MoonRig||B.Core||B.Scale<=0||!FMath::IsFinite(B.Scale))return false;
    for(auto* Limb:B.Limb)if(Limb)return false;
    auto* Paint=FluxSilver::Gear();
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Paint||!Glow)return false;
    B.MoonRig=MakeShared<FRig>();
    auto& R=*B.MoonRig;
    for(auto& Lamp:R.Lamps)
    {
        Lamp=UMaterialInstanceDynamic::Create(Glow,B.Actor);
        if(!Lamp.IsValid()){Release(B);return false;}
    }
    for(int32 J=0;J<Count;++J)
    {
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R.Part[J]=M;
        M->SetupAttachment(B.Actor->GetRootComponent());
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetReceivesDecals(false);
        M->SetCastShadow(J==0||J==5||J==9||J==10);
        if(!Load(R,J,*M,Paint))
        {
            UE_LOG(LogTemp,Warning,TEXT("Moonsail incomplete at assembly %d"),J);
            Release(B);return false;
        }
    }
    for(auto* M:R.Part)M->RegisterComponent();
    // The backlit court needs a warm, broad key to keep the white enamel and
    // brass distinct. One unshadowed local light, no per-shot allocations.
    auto* Key=NewObject<UPointLightComponent>(B.Actor);
    Key->SetupAttachment(B.Actor->GetRootComponent());
    Key->SetMobility(EComponentMobility::Movable);
    Key->SetRelativeLocation(FVector(245,-97,357));
    Key->SetAttenuationRadius(675.f);
    Key->SetSourceRadius(107.f);
    Key->SetSpecularScale(.22f);
    Key->SetMaxDrawDistance(6200.f);
    Key->SetCastShadows(false);
    Key->SetIntensity(0.f);
    Key->RegisterComponent();
    R.Fill=Key;
    B.Actor->SetActorScale3D(FVector(B.Scale));
    B.Core=R.Part[1];
    for(int32 J=0;J<4;++J)B.Limb[J]=R.Part[9+J];
    Pose(F,B,0,0);
    return IsBound(B);
}

static void Detail(FRig& R,double Range2)
{
    const int32 Next=Range2>2760.*2760.?1:Range2<2260.*2260.?0:R.Tier;
    if(R.Tier==Next)return;
    R.Tier=Next;
    for(int32 J=0;J<Count;++J)
    {
        auto& Part=*R.Part[J];
        for(int32 I=0;I<Part.GetNumSections();++I)
            Part.SetMeshSectionVisible(I,(I>=R.Near[J])==(Next==1));
        if(J==0||J==5||J==9||J==10)Part.SetCastShadow(Next==0);
    }
}
static void Light(FRig& R,const MoonsailDrive::Frame& P,int32 Target,int32 Flash)
{
    const float Gain=.53f+.47f*FluxOutput::Signal(Flash);
    for(int32 K=0;K<6;++K)
    {
        const bool Chosen=Target>=0&&(K==Target||(Target>0&&K==Target+2));
        const float Base=P.Level[K];
        const int32 Set=FMath::Clamp(FMath::RoundToInt(14.f*Base*Gain),0,120);
        const int32 NewKey=Set+(Chosen?128:0);
        if(NewKey==R.Keys[K]||!R.Lamps[K].IsValid())continue;
        R.Keys[K]=NewKey;
        const float Amount=Set/14.f;
        const FLinearColor Bronze=K==0?FLinearColor(1.f,.38f,.073f):FLinearColor(1.f,.17f,.032f);
        const FLinearColor Quartz=FLinearColor(1.f,.9f,.64f);
        const auto Hue=Chosen?FMath::Lerp(FLinearColor(1,.54f,.15f),Quartz,FMath::Min(1.f,.32f+.33f*Amount)):
            FMath::Lerp(Bronze,Quartz,FMath::Min(.72f,.18f*Amount));
        auto Signal=Hue*(Amount*(Chosen?1.14f:.91f)+(Chosen?.73f:0.f));
        Signal.A=1;
        R.Lamps[K]->SetVectorParameterValue(TEXT("Color"),Signal);
    }
}

static void Accents(AField& F,const FHostile& B,FRig& R,const MoonsailDrive::Motion& M,double Range2)
{
    const bool Charge=M.Raise>=.67f&&R.LastRaise<.67f;
    const bool Fire=M.Strike>0&&R.LastStrike<=0;
    const bool Broken=M.Stagger>0&&R.LastStagger<=0;
    const bool Wound=M.Hurt>.60f&&R.LastHurt<.05f;
    const bool Collapse=M.Fall>0&&R.LastFall<=0;
    const bool Settle=M.Fall>=.63f&&R.LastFall<.63f;
    const bool Stage=M.Phase>0&&M.Phase<3&&R.LastPhase!=M.Phase;
    R.LastPhase=M.Phase;R.LastRaise=M.Raise;R.LastStrike=M.Strike;
    R.LastStagger=M.Stagger;R.LastHurt=M.Hurt;R.LastFall=M.Fall;
    if(!R.Posed||F.Menu||F.Dead||F.Clear||!F.Eye||B.Actor->IsHidden()||
       F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<50||Range2>3310.*3310.||Range2<321.*321.)return;
    if(!(Charge||Fire||Broken||Collapse||Settle||Stage||Wound))return;

    const bool Flecks=F.OutputCab.Applied.Flash==100;
    const auto Face=FRotator(0,B.Turn,0);
    const auto Ember=FLinearColor(1.f,.31f,.063f);
    const int32 Side=FMath::Clamp(B.Moon.Side,0,2);
    const auto CoreFace=Place(B,R.Socket[0]+FVector(29,0,0));
    const auto Pin=Side?Tip(B,Side-1):CoreFace;
    auto Shards=[&](FVector At,int32 N,float Speed)
    {
        if(!Flecks)return;
        for(int32 I=0;I<N;++I)
        {
            const float A=I*2.4f;
            F.Particle(At,Face.RotateVector(FVector(.26+.056*I,FMath::Cos(A),FMath::Sin(A)+.31))*Speed,
                       FVector(13,2.4,2.4),.19f,false);
        }
    };
    if(Broken||Collapse)
    {
        const auto Source=Collapse?CoreFace:Pin;
        if(Collapse)Shards(Source,7,282);
        F.Flare(Source,Ember*.76f,95,.21f,2,1.61f);
    }
    else if(Charge||Fire)
    {
        F.Flare(Pin,Ember*(Fire?1.04f:.51f),Fire?102.f:79.f,Fire?.145f:.19f,1,Fire?1.63f:1.21f);
        if(Fire)Shards(Pin,3,171);
    }
    else if(Wound&&M.Phase<3)F.Flare(CoreFace,Ember*.43f,53,.086f,1,1.12f);

    if(Stage||Settle||Fire||Broken)
    {
        for(int32 J=0;J<2;++J)
        {
            if((Fire||Broken)&&Side>0&&Side!=J+1)continue;
            const float S=J?1.f:-1.f;
            const auto At=R.Part[11+J]->GetComponentTransform().TransformPosition(FVector(9,S*123,20));
            F.Flare(At,Ember*.7f,Settle?110.f:60.f,.23f,2,1.38f);
            if(Flecks)F.Particle(At,Face.RotateVector(FVector(-71,226*S,Settle?-147:64)),FVector(16,2,2),.28f,false);
        }
    }
}

void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!B.Moon.Active||!B.MoonRig||!IsValid(B.Actor))return;
    auto& R=*B.MoonRig;
    const auto& V=B.Moon;
    const auto At=B.At(0);
    const auto Rot=FRotator(0,B.Turn,0);
    B.Actor->SetActorLocationAndRotation(At,Rot);
    const double D2=FVector::DistSquared(F.GetActorLocation(),At);
    Detail(R,D2);
    const auto Travel=Rot.UnrotateVector((B.Pos-B.Prev).GetSafeNormal2D());
    const float Pace=FMath::Clamp(Speed/245.f,0.f,1.f);
    if(Dt>0)
    {
        R.Forward=FMath::FInterpTo(R.Forward,Pace*float(Travel.X),Dt,9.f);
        R.Slip=FMath::FInterpTo(R.Slip,Pace*float(Travel.Y),Dt,8.f);
    }
    const float Flags=V.Phase<=0?0.f:V.Phase==1?.5f:1.f;
    if(!R.Posed||Dt<=0)R.Banners=Flags;
    else if(V.Phase<3)R.Banners=FMath::FInterpConstantTo(R.Banners,Flags,Dt,.64f);
    MoonsailDrive::Motion M;
    M.Clock=F.Clock+B.Phase;M.Forward=R.Forward;M.Slip=R.Slip;M.Banners=R.Banners;
    M.Hurt=MoonsailDrive::Sat(B.Flash/.13f);
    M.Phase=V.Phase;M.Entry=V.Phase<0?V.Entrance:1;M.Fall=V.Phase==3?V.Fall:0;
    M.Raise=V.Raise;M.Strike=V.Strike;M.Stagger=V.Stagger;
    M.Action=V.Action;
    M.Target=V.Target>=0?V.Target:V.Strike>0?V.Side:INDEX_NONE;
    M.Broken=V.Stagger>0?V.Side:INDEX_NONE;
    // Fold back from the actual interrupted stance, including a partial windup.
    if(V.Target>=0){R.LastAction=V.Action;R.Recorded=V.Raise;}
    if(V.Stagger>.91f)
    {
        M.Target=V.Side;M.Action=R.LastAction;
        M.Raise=R.Recorded*MoonsailDrive::Rise(V.Stagger,.91f,1.f);
    }
    MoonsailDrive::Frame P;
    MoonsailDrive::Solve(P,M);
    for(int32 J=0;J<Count;++J)
    {
        const auto& A=P.Part[J];
        R.Part[J]->SetRelativeTransform(FTransform(FRotator(A.Pitch,A.Yaw,A.Roll),
            Position(A.At),FVector(A.SX,1,1)));
    }
    for(int32 J=0;J<6;++J)R.Socket[J]=Position(P.Center[J]);
    for(int32 J=0;J<2;++J)R.Port[J]=Position(P.Port[J]);
    Light(R,P,V.Target,F.OutputCab.Applied.Flash);
    if(auto* Key=R.Fill.Get())
    {
        const int32 Hue=V.Stagger>0?1:V.Phase>=2?2:0;
        const int32 Energy=F.OutputCab.Applied.Flash<50||F.Tune[6]<.5f?0:
            FMath::RoundToInt(6.f*FMath::Max(V.Raise,V.Stagger));
        const int32 Stamp=Hue*10+Energy;
        if(Stamp!=R.LightKey)
        {
            R.LightKey=Stamp;
            Key->SetLightColor(Hue==1?FLinearColor(.32f,.82f,1.f):Hue==2?
                FLinearColor(1.f,.42f,.18f):FLinearColor(1.f,.78f,.54f));
            Key->SetIntensity(24600.f+Energy*2150.f);
        }
    }
    if(Dt>0)Accents(F,B,R,M,D2);
    R.Posed=true;
}
}
