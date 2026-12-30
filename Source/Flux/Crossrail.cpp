#include "Crossrail.h"
#include "Field.h"
#include "RailArt.h"
#include "AudioFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Crossrail
{
static FLinearColor HueFor(int Index)
{
    return Index==0?FLinearColor(2.16f,.816f,.054f):FLinearColor(.083f,1.299f,2.48f);
}

void FExchange::Start(AActor* Owner,const FPlan& Plan)
{
    if(!IsValid(Owner)||!Plan.Active())return;
    Sites=Plan;
    auto Make=[&]()
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        return Part;
    };
    static const TCHAR* const Names[]={TEXT("crossrail_tram_"),TEXT("crossrail_fen_"),TEXT("crossrail_cliff_")};
    const FString Kit=Names[Sites.Region()];
    const FLinearColor KeyLight(1.85f,1.66f,1.14f);
    for(int I=0;I<2;++I)
    {
        auto* Part=Make();
        TArray<FTransform> Places;
        if(I)for(const auto& Pad:Sites.Pads)Places.Emplace(FRotator::ZeroRotator,Pad);
        else Places.Emplace(FRotator::ZeroRotator,Sites.Gate);
        if(RailArt::Batch(Part,I?FString(TEXT("crossrail_pad")):Kit+TEXT("gate"),KeyLight,23000.f,Places))
        {
            Part->RegisterComponent();++ArtParts;
        }
        else Part->DestroyComponent();
    }
    auto* Rotor=Make();
    Rotor->SetRelativeLocation(Sites.Gate+FVector(0,0,740));
    RailArt::Load(Rotor,Kit+TEXT("motion"),KeyLight,23000.f,true);
    if(Rotor->GetNumSections())
    {
        Rotor->RegisterComponent();Motion=Rotor;++ArtParts;
    }
    else Rotor->DestroyComponent();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Glow)Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Cube||!Glow)return;
    for(int I=0;I<3;++I)
    {
        auto* Part=NewObject<UInstancedStaticMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(Cube);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetVisibleInRayTracing(false);
        if(I<2)Part->SetRelativeLocation(Sites.Pads[I]);
        Hue[I]=UMaterialInstanceDynamic::Create(Glow,Owner);
        if(Hue[I].IsValid())Part->SetMaterial(0,Hue[I].Get());
        Part->RegisterComponent();
        Light[I]=Part;
    }
    Advance(Owner->GetWorld(),0.f);
}

void FExchange::Advance(UWorld* World,float Dt)
{
    Clock+=Dt;
    const int Mask=Run.Ready()?3:Run.Mode;
    if(Clock<NextUpdate&&LastMask==Mask)return;
    NextUpdate=Clock+.028;
    if(auto* Part=Motion.Get())
    {
        // The car travels between pylons. The flower spins on its stalk.
        // The scanning array pitches on a gimbal with a slower azimuth.
        if(Sites.Region()==0)
            Part->SetRelativeLocation(Sites.Gate+FVector(0,462.*FMath::Sin(Clock*.51),740));
        else if(Sites.Region()==1)
            Part->SetRelativeRotation(FRotator(0,Clock*29.,0));
        else
            Part->SetRelativeRotation(FRotator(9.*FMath::Sin(Clock*.71),73.*FMath::Sin(Clock*.41),0));
    }
    const auto* PC=World?World->GetFirstPlayerController():nullptr;
    const FVector Eye=PC&&PC->GetPawn()?PC->GetPawn()->GetActorLocation():FVector::ZeroVector;
    for(int I=0;I<3;++I)
    {
        auto* FX=Light[I].Get();
        if(!FX)continue;
        const bool Boundary=I==2;
        const bool Live=Boundary?Run.Mode!=Waiting:Run.Ready()||Run.Mode==I+1;
        if(LastMask!=Mask)
        {
            FX->SetVisibility(Live);
            if(Hue[I].IsValid())
                Hue[I]->SetVectorParameterValue(TEXT("Color"),HueFor(Boundary?Run.Mode-1:I)*(Boundary?.55f:1.f));
        }
        if(!Live)continue;
        Stamps.Reset();
        auto Part=[&](FVector P,const FRotator& R,FVector Size)
        {
            Stamps.Emplace(R.Quaternion(),P,Size/100.);
        };
        if(Boundary)
        {
            // Gaps between dashes keep the boundary visible without masking fire.
            const double Tide=FMath::Frac(Clock*.77);
            for(int S:{-1,1})
            {
                for(int J=0;J<24;++J)
                    Part({West+(J+Tide)*(East-West)/24.,S*Side,4},FRotator::ZeroRotator,{103,15,3});
                for(int J=0;J<12;++J)
                    Part({S<0?West:East,Side*((J+Tide)/6.-1.),4},FRotator::ZeroRotator,{15,103,3});
                for(int K:{-1,1})
                    Part({K<0?West:East,S*Side,33},FRotator::ZeroRotator,{9,9,66});
            }
        }
        else
        {
            // One illuminated bar denotes suppression. Two denote the shield.
            // Both turn towards the camera, including during a retreat.
            const FRotator Look(0,(Eye-Sites.Pads[I]).Rotation().Yaw,0.);
            const double Z=270.+FMath::Sin(Clock*2.+I)*11.;
            for(int J=0;J<24;++J)
            {
                const FRotator R(0,15.*J+Clock*(I?-34.:34.),0);
                Part(R.RotateVector({Radius,0,5}),R,{J%3==0?21.:10.,43,4});
            }
            for(int J=0;J<=I;++J)
                Part(Look.RotateVector({0,(J-.5*I)*33.,Z}),Look,{9,18,68});
            for(int J=0;J<10;++J)
            {
                const double A=FMath::Frac(Clock*.62+J*.1);
                const FRotator R(0,36.*J-Clock*28.,0);
                Part(R.RotateVector({191.-A*111.,0,7.+A*204.}),R,{4,4,3.+A*12.});
            }
            if(!I)
            {
                for(int J=0;J<3;++J)
                    Part(Look.RotateVector({0,0,Z-61.-J*21.}),Look,{7,82.-J*21.,8});
            }
            else
            {
                for(int S:{-1,1})
                {
                    Part(Look.RotateVector({0,S*49.,Z}),Look,{8,8,88});
                    const FRotator Slant(0,Look.Yaw,S*37.);
                    Part(Look.RotateVector({0,S*24.5,Z-62.}),Slant,{8,64,8});
                }
                Part(Look.RotateVector({0,0,Z+43.}),Look,{8,105,8});
            }
        }
        if(!FX->GetInstanceCount())FX->AddInstances(Stamps,false,false,false);
        else FX->BatchUpdateInstancesTransforms(0,Stamps,false,true,true);
    }
    LastMask=Mask;
}

FString FExchange::Status(double Now)const
{
    const int Seconds=FMath::Max(0,FMath::CeilToInt(Run.Stop-Now));
    if(Run.Live(Brake,Now))return FString::Printf(TEXT("SLOW FIELD   /   %ds in the foyer"),Seconds);
    if(Run.Live(Screen,Now))
        return FString::Printf(TEXT("SCREEN   /   %d bolts left   /   %ds"),Run.Charges,Seconds);
    return Run.Ready()?TEXT("CROSS ONE PAD   /   Pick each wave"):TEXT("PADS SPENT   /   Return next wave");
}

void FExchange::Touch(AField& Field)
{
    if(!Field.P||Field.Dead||Field.Clear||Field.HP<=0||!Field.Ready||Field.Menu||
       Field.Chart||Field.Practice||Field.Proof.Active||Field.Automation||Field.Wait>0||
       Field.Trek.Choosing(Field)||Field.ConfirmQuit)return;
    const FVector Here=Field.GetActorLocation();
    int Foot=Waiting;
    for(int I=0;I<2;++I)
    {
        const FVector Delta=Here-Sites.Pads[I];
        if(Over(Delta.SizeSquared2D(),Delta.Z)){Foot=I+1;break;}
    }
    const int Wave=FMath::Max(1,int(Field.Opening.Siege.Round));
    const int Event=Run.Advance(Wave,Field.Age,Foot);
    if(Event==Slowing||Event==Protected)
    {
        Hinted=true;
        const bool Slow=Event==Slowing;
        const int Sound=Slow?1169:1170;
        if(Field.ToastTime<=0)
            Field.Message(Slow?TEXT("FOYER   /   Slows enemies for 24s"):TEXT("FOYER   /   Stops 8 bolts for 24s"),Sound);
        else FluxSoundAtGain(Field.GetWorld(),Sound,.53f);
        Field.Flare(Sites.Pads[Run.Mode-1]+FVector(0,0,17),HueFor(Run.Mode-1),377.f,.39f,1,1.9f,true);
        return;
    }
    if(Event==Refilled&&FVector::DistSquared2D(Here,Sites.Gate)<5500.*5500.)
        FluxSoundAtGain(Field.GetWorld(),1172,.34f);
    if(!Hinted&&Field.Age>2.f&&Field.ToastTime<=0&&Run.Ready()&&InField(Here.X,Here.Y,Here.Z))
    {
        Field.Message(TEXT("CROSS A PAD   /   I  Slow mobs     II  Stop bolts"),1172);
        Hinted=true;
    }
}

bool FExchange::Intercept(AField& Field,bool Boss,const FVector& AtContact,const FVector& Impact)
{
    if(Field.Practice||Field.HP<=0||!Run.Block(Boss,AtContact.X,AtContact.Y,AtContact.Z,Field.Age))return false;
    Field.Flare(Impact,HueFor(1),119,.14f,1);
    if(SoundAt<=Field.Age)
    {
        FluxSoundAtGain(Field.GetWorld(),1171,.39f);
        SoundAt=Field.Age+.14;
    }
    return true;
}
}
