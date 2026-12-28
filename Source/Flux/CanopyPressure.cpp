#include "CanopyPressure.h"
#include "Cistern.h"
#include "Field.h"
#include "RailArt.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Glasshouse
{
// Only the pulse and marker have animated colors. A maximum of twelve
// components is created at district assembly. No spawning during launch.
void FCanopy::Build(AActor* Owner,const FCistern& Layout)
{
    if(!Layout.Garden()||Layout.Sites.Num()!=Beds)return;
    auto Make=[&](const TCHAR* Name,FVector At,bool On,UMaterialInstanceDynamic*& Dynamic)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetRelativeLocation(At);
        Dynamic=RailArt::Load(Part,Name,FLinearColor(.28f,2.62f,1.24f),7400,false);
        if(!Part->GetNumSections()){Part->DestroyComponent();return static_cast<UProceduralMeshComponent*>(nullptr);}
        Part->SetCastShadow(false);
        Part->SetVisibility(On);
        Part->RegisterComponent();
        return Part;
    };
    UMaterialInstanceDynamic* M=nullptr;
    for(int K=0;K<Beds;++K)
    {
        auto At=Layout.Sites[K]+FVector(0,0,3);
        Make(TEXT("cis_bed_console"),At,true,M);
        Lamps[K]=M;
        Wheel[K]=Make(TEXT("cis_bed_wheel"),At,true,M);
    }
    for(auto& P:Seedling)P=Make(TEXT("cis_bed_seed"),Layout.Hero,false,M);
    Halo=Make(TEXT("cis_bed_alert"),Layout.Hero,false,M);
}

static FVector Soles(const AField& F)
{
    return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
int FCanopy::Nearby(const AField& F,const FCistern& Layout)const
{
    if(!Layout.Garden()||Layout.Sites.Num()!=Beds||F.Proof.Active||F.Practice||!F.Ready||F.Dead||F.Clear)return -1;
    const FVector Foot=Soles(F);
    for(int K=0;K<Beds;++K)
    {
        const FVector L=Foot-Layout.Sites[K];
        if(Wheel[K].IsValid()&&FMath::Abs(L.Z)<32.&&L.SizeSquared2D()<=TriggerRadius*TriggerRadius)return K;
    }
    return -1;
}

static void Chaff(FFluxPen& Pen,const FFluxPulse& P,double T)
{
    const int Plumes=P.Event?10:6;
    for(int J=0;J<Plumes;++J)
    {
        const auto Out=FFluxPen::Radial(P.Phase+J*6.28318530718/Plumes);
        const double Lift=P.Event?248.:104.;
        const auto At=[&](double S)
        {
            return P.A+Out*((P.Event?272.:23.)+S*(P.Event?61.:90.))+
                FVector(0,0,Lift*S*(1.65-S)+21.*S*(J%3));
        };
        Pen.Line(P.Event?1:2,At(T),At(FMath::Max(0.,T-.17)),4.*(1.-T)+.7,.3);
    }
}
bool FCanopy::Arm(AField& F,const FCistern& Layout)
{
    if(!F.P||F.Menu||F.Chart||!F.GetCharacterMovement()->IsMovingOnGround())return false;
    const int Bed=Nearby(F,Layout);
    if(!Halo.IsValid()||!Timer.Try(Bed))return false;
    ++Fired;
    Origin=Layout.Sites[Bed];
    const double Angle=F.GetControlRotation().Yaw;
    for(int K=0;K<Seeds;++K)
    {
        Path[K]=FRotator(0,Angle+FClock::Yaw(K),0).Vector()*(Velocity*Span);
        Previous[K]=0;Spent[K]=false;Tagged[K].Reset();
    }
    Halo->SetWorldLocation(Origin+FVector(0,0,5.6));
    Halo->SetVisibility(true);
    F.Ribbons.Queue(Chaff,0,0,Origin+FVector(0,0,25),Origin,.42,Age);
    FluxWorldSound(F.GetWorld(),418,Origin,.52f,2150.f);
    return true;
}
FVector FCanopy::Position(int K,double U)const
{
    return Origin+Path[K]*U+FVector(0,0,FClock::Height(U));
}

void Jump(AField& F)
{
    if(auto* Plant=FluxWaterway(F.GetWorld());Plant&&Plant->Plan.Garden())
        Plant->Bed.Arm(F,Plant->Plan);
}
void Tick(AField& F,float Dt)
{
    if(auto* Plant=FluxWaterway(F.GetWorld());Plant&&Plant->Plan.Garden())
        Plant->Bed.Step(F,Plant->Plan,Dt);
}

static bool Clear(AField& F,FVector A,FVector B)
{
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Ignore);
}

void FCanopy::Step(AField& F,const FCistern& Layout,float Dt)
{
    if(!Layout.Garden()||!F.P||Layout.Sites.Num()!=Beds||Dt<=0)return;
    Age+=Dt;
    const int Signals=Timer.Advance(Dt);
    const int Slot=Timer.Current;
    const FVector Foot=Soles(F);
    for(int K=0;K<Beds;++K)
    {
        const bool Locked=Timer.Rest[K]>0.;
        const bool Hot=Slot==K;
        const bool Close=FVector::DistSquared2D(Foot,Layout.Sites[K])<2400.*2400.;
        if(Close||Hot||(Signals&(FClock::Return<<K)))
        {
            Turn[K]=FMath::Fmod(Turn[K]+Dt*(Hot?211.:Locked?3.6:13.),360.);
            if(auto* Spin=Wheel[K].Get())Spin->SetRelativeRotation(FRotator(0,Turn[K],0));
            if(auto* Tint=Lamps[K].Get())
                Tint->SetVectorParameterValue(TEXT("Color"),
                    Hot?FLinearColor(3.1f,1.05f,.14f):Locked?FLinearColor(.04f,.10f,.17f):
                    FLinearColor(.18f,2.1f,1.15f)*(1.f+.12f*FMath::Sin(2.f*Age)));
        }
        if(Close&&(Signals&(FClock::Return<<K)))
            FluxWorldSound(F.GetWorld(),423,Layout.Sites[K],.32f,2200.f);
    }
    if(Slot<0)return;
    if(Signals&FClock::Launch)FluxWorldSound(F.GetWorld(),419,Origin,.54f,2600.f);
    const double Progress=Timer.Progress();
    bool Heard=false;
    for(int K=0;K<Seeds;++K)
    {
        if(Spent[K]||Progress<=Previous[K])continue;
        const FVector A=Position(K,Previous[K]),B=Position(K,Progress);
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        FHitResult Wall;
        const bool Stop=F.GetWorld()->SweepSingleByChannel(Wall,A,B,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(12.f),Ignore);
        const FVector End=Stop?Wall.Location:B;
        const FVector Delta=End-A;
        const double Den=FMath::Max(Delta.SizeSquared(),.00001);
        // Closest contact on this swept, wall-clipped subpath. No collision
        // against a player capsule or a directly attached companion.
        int Best=INDEX_NONE;
        double When=2.;
        FVector Touch=End;
        for(int I=0;I<F.Bots.Num();++I)
        {
            const auto& Enemy=F.Bots[I];
            if(Enemy.HP<=0||!IsValid(Enemy.Actor))continue;
            const FVector Mark=Enemy.At(100);
            if(FMath::Abs(Mark.Z-A.Z)>246.||FVector::DistSquared2D(Mark,A)>270.*270.)continue;
            bool Known=false;
            for(const auto& Tag:Tagged)if(Tag.Get()==Enemy.Actor){Known=true;break;}
            if(Known)continue;
            const double T=FMath::Clamp(FVector::DotProduct(Mark-A,Delta)/Den,0.,1.);
            const auto Point=A+Delta*T;
            const auto Gap=Mark-Point;
            if(T>=When||Gap.SizeSquared2D()>116.*116.||FMath::Abs(Gap.Z)>147.||!Clear(F,Point,Mark))continue;
            Best=I;When=T;Touch=Point;
        }
        Previous[K]=Progress;
        if(Best!=INDEX_NONE)
        {
            auto& Victim=F.Bots[Best];
            Tagged[K]=Victim.Actor;
            const bool Chief=Victim.Boss();
            if(!Chief)Victim.Stun=FMath::Max(Victim.Stun,.72f);
            ++Hits;
            F.Damage(Best,(68.f+3.4f*F.P->Level)*(Chief?.55f:1.f));
        }
        if(Stop&&Best==INDEX_NONE)++Blocked;
        const bool DoneHere=Stop||Best!=INDEX_NONE||Progress>=1.;
        if(auto* Mesh=Seedling[K].Get())
        {
            if(!Mesh->IsVisible()&&!DoneHere)Mesh->SetVisibility(true);
            if(DoneHere)Mesh->SetVisibility(false);
            else
            {
                auto Spin=(B-A).Rotation();
                Spin.Roll=Progress*800.+K*72.;
                Mesh->SetWorldLocationAndRotation(B,Spin);
            }
        }
        if(DoneHere)
        {
            Spent[K]=true;
            F.Ribbons.Queue(Chaff,0,0,Touch,Touch,.29,K+Age);
            if(!Heard&&Best!=INDEX_NONE){FluxWorldSound(F.GetWorld(),420,Touch,.37f,2500.f);Heard=true;}
        }
    }
    if(Halo.IsValid())
    {
        const double Speed=Timer.Since<Warn?39.:94.;
        Halo->SetRelativeRotation(FRotator(0,Speed*(Timer.Since-Warn),0));
    }
    if(Signals&FClock::Hiss)
    {
        ++Hisses;
        FluxWorldSound(F.GetWorld(),421,Origin,.49f,2260.f);
    }
    if(Signals&FClock::Drain)
    {
        const FVector Delta=Foot-Origin;
        if(FClock::Above(Delta.SizeSquared2D(),Delta.Z,BackwashRadius)&&
           Clear(F,Origin+FVector(0,0,82),Foot+FVector(0,0,72))&&
           FClock::Cost(F.Shield,F.Magic.Mana)>0.f)++Taxes;
        F.Ribbons.Queue(Chaff,1,0,Origin+FVector(0,0,8),Origin,.54,Age);
        FluxWorldSound(F.GetWorld(),422,Origin,.51f,2380.f);
    }
    if(Signals&FClock::Finish)
    {
        if(Halo.IsValid())Halo->SetVisibility(false);
        Timer.Current=-1;
    }
}
}
