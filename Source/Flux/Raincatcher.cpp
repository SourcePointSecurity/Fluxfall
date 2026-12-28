#include "Rootwake.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Rootwake
{
void FRainfall::Plant(AField& F,const FHostile& B)
{
    Planted=true;
    const FCollisionQueryParams Query(NAME_None,false,&F);
    const auto From=B.Pos;
    const double Heading=(F.GetActorLocation()-From).Rotation().Yaw;
    // A broken circle leaves two wide access paths. Every location must
    // have walkable, nearly flat ground and room for the full metal bloom.
    for(const int32 K:{30,-30,90,-90,150,-150})
    {
        const FVector D=FRotator(0,Heading+K,0).Vector();
        for(const double Radius:{462.,353.,595.})
        {
            auto Base=F.Nav.OnFloor(From+D*Radius);
            if(!F.Nav.Walkable(Base)||FMath::Abs(Base.Z-From.Z)>61.)continue;
            bool Level=true;
            for(int J=0;J<4&&Level;++J)
            {
                const FVector Rim=Base+FRotator(0,J*90.,0).Vector()*44.;
                Level=F.Nav.Walkable(Rim)&&FMath::Abs(F.Nav.OnFloor(Rim).Z-Base.Z)<3.;
            }
            if(!Level)continue;
            if(F.GetWorld()->OverlapBlockingTestByChannel(Base+FVector(0,0,43),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(51,51,40)),Query))continue;
            if(F.GetWorld()->LineTraceTestByChannel(From+FVector(0,0,118),Base+FVector(0,0,33),ECC_Visibility,Query))continue;
            auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
            Part->SetupAttachment(B.Actor->GetRootComponent());
            Part->SetAbsolute(true,true,true);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->SetCastShadow(false);
            auto* Glow=Carillon::Load(Part,TEXT("rootwake_font"));
            if(!Glow||!Part->GetNumSections()){Part->DestroyComponent();return;}
            Part->SetWorldTransform(FTransform(FRotator(0,Heading+K,0),Base,FVector(.025)));
            Part->RegisterComponent();
            auto& Spot=Sites.AddDefaulted_GetRef();
            Spot.Mesh=Part;Spot.Lamp=Glow;Spot.Base=Base;Spot.Yaw=Heading+K;
            break;
        }
    }
}
bool FRainfall::Open(const FHostile& B) const
{
    return B.Bloom&&B.Bloom->Alive&&!Sites.IsEmpty()&&B.HP>0&&B.Exposure>0&&B.Bloom->Pairs>Spent;
}
float FRainfall::Collect(AField& F,const FHostile& B)
{
    if(!Open(B)||F.Menu||F.Dead||F.Chart||F.Magic.Mana>=F.Magic.MaxMana-.1f)return 0;
    const auto At=F.GetActorLocation();
    for(auto& Spot:Sites)
    {
        if(!Spot.Mesh.IsValid()||FVector::DistSquared2D(At,Spot.Base)>Reach*Reach||
            FMath::Abs(At.Z-Spot.Base.Z-92)>90)continue;
        const FVector Tip=Spot.Base+FVector(0,0,49);
        if(F.GetWorld()->LineTraceTestByChannel(At,Tip,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
        const float Mana=FMath::Min(Reward,F.Magic.MaxMana-F.Magic.Mana);
        F.Magic.Mana+=Mana;Spent=B.Bloom->Pairs;Grant=Mana;
        F.Flare(Tip,FLinearColor(.1f,1.5f,1.2f),103,.21f,1,1.1f);
        for(int J=0;J<9;++J)
        {
            F.Particle(Tip,FRotator(48.+J*4,J*89.,0).Vector()*302.,FVector(19,4,4),.34f,true);
        }
        FluxWorldSound(F.GetWorld(),158,Tip,.44f,1400.f);
        F.LineOps.Feedback(F,.16f,.125f,false);
        return Mana;
    }
    return 0;
}
void FRainfall::Grow(AField& F,const FHostile& B,float Dt)
{
    const auto& R=*B.Bloom;
    if(!Planted&&R.Age>.115f)Plant(F,B);
    if(!Planted)return;
    Collect(F,B);
    const bool Live=Open(B);
    const bool Settled=Lift==0.f&&!Live&&R.Age>1.3f;
    if(Settled)return;
    Lift=FMath::FInterpTo(Lift,Live?1.f:0.f,Dt,Live?12.f:9.f);
    for(int32 I=0;I<Sites.Num();++I)
    {
        FBloom& Site=Sites[I];
        if(!Site.Mesh.IsValid())continue;
        const double Size=.025+.975*FMath::SmoothStep(.1+I*.075,.7+I*.075,double(R.Age));
        const double Pulse=FMath::Sin(R.Age*6.+I*1.74);
        const double Width=Size*(1.+Lift*.12);
        const double Height=Size*(1.+Lift*(.39+Pulse*.08));
        const double Turn=Site.Yaw+Size*21.+Lift*12.;
        Site.Mesh->SetWorldTransform(FTransform(FRotator(0,Turn,0),Site.Base,FVector(Width,Width,Height)));
        const int32 Code=FMath::RoundToInt(4.f+Lift*float(42.+7.*Pulse));
        if(Site.Code==Code||!Site.Lamp.IsValid())continue;
        Site.Code=Code;
        Site.Lamp->SetVectorParameterValue(TEXT("Color"),(Live?FLinearColor(.12f,1,.8f):
            FLinearColor(.37f,.55f,.29f))*(Code*.1f));
    }
}
void FRainfall::Fold(float Time)
{
    for(int32 I=0;I<Sites.Num();++I)
    {
        auto& Site=Sites[I];
        if(!Site.Mesh.IsValid())continue;
        const double Size=1.-FMath::SmoothStep(.025+I*.05,.82+I*.05,double(Time));
        if(Size<.018){Site.Mesh->SetVisibility(false);continue;}
        Site.Mesh->SetWorldTransform(FTransform(FRotator(0,Site.Yaw+Size*21.,0),Site.Base,FVector(Size,Size,Size*Size)));
    }
}
}

