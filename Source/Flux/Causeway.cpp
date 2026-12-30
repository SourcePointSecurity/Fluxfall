#include "Causeway.h"
#include "Crossrail.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Causeway
{
static FLinearColor Tone(int Index)
{
    static const FLinearColor Tints[]={{.075f,1.67f,2.32f},{.16f,2.11f,.61f},{2.36f,1.11f,.15f}};
    return Tints[Index];
}

void FCourts::Start(AActor* Owner,const FPlan& Plan)
{
    if(!IsValid(Owner)||!Plan.Active())return;
    Sites=Plan;
    const int R=Sites.Region();
    static const TCHAR* const Kits[]={TEXT("causeway_sun_"),TEXT("causeway_brine_"),TEXT("causeway_fig_")};
    const FString Kit=Kits[R];
    auto Make=[&](){
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        return Part;
    };
    TArray<FTransform> Group;
    for(int I=0;I<3;++I)Group.Emplace(FRotator(0,Sites.Yaw[I],0),Sites.Bells[I]);
    for(const TCHAR* PartName:{TEXT("frame"),TEXT("rose")})
    {
        auto* Part=Make();
        if(RailArt::Batch(Part,Kit+PartName,Tone(R),23000.f,Group))
        {
            Part->RegisterComponent();++ArtParts;
        }
        else Part->DestroyComponent();
    }
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Glow)Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    for(int I=0;I<3;++I)
    {
        auto* Wheel=Make();
        Wheel->SetRelativeLocation(Sites.Bells[I]+FVector(0,0,704));
        RailArt::Load(Wheel,Kit+TEXT("wheel"),Tone(I),23000.f,true);
        if(Wheel->GetNumSections())
        {
            Wheel->RegisterComponent();Wheels[I]=Wheel;++ArtParts;
        }
        else Wheel->DestroyComponent();
        if(!Cube||!Glow)continue;
        auto* Part=NewObject<UInstancedStaticMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(Cube);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetVisibleInRayTracing(false);
        Part->SetRelativeLocation(Sites.Bells[I]);
        Hue[I]=UMaterialInstanceDynamic::Create(Glow,Owner);
        if(Hue[I].IsValid())Part->SetMaterial(0,Hue[I].Get());
        Part->RegisterComponent();
        Light[I]=Part;
    }
    Advance(Owner->GetWorld(),0.f);
}

void FCourts::Advance(UWorld* World,float Dt)
{
    Clock+=Dt;
    if(Clock<NextUpdate&&LastMask==Run.Bits)return;
    NextUpdate=Clock+.028;
    const auto* PC=World?World->GetFirstPlayerController():nullptr;
    const FVector Eye=PC&&PC->GetPawn()?PC->GetPawn()->GetActorLocation():FVector::ZeroVector;
    for(int I=0;I<3;++I)
    {
        const bool Live=Run.Live(I),Used=!!(Run.Bits&(1<<I));
        if(auto* Part=Wheels[I].Get())
        {
            const int R=Sites.Region();
            const double Angle=R==2?33.*FMath::Sin(Clock*.85):Clock*(R?-45.:45.);
            Part->SetRelativeRotation(FRotator(0,Sites.Yaw[I],Angle));
        }
        auto* FX=Light[I].Get();
        if(!FX)continue;
        if(LastMask!=Run.Bits)
        {
            if(Hue[I].IsValid())Hue[I]->SetVectorParameterValue(TEXT("Color"),Tone(I)*(Live?1.f:.115f));
            FX->SetVisibility(!Used);
        }
        if(Used||(!Live&&LastMask==Run.Bits))continue;
        Stamps.Reset();
        auto Piece=[&](FVector P,FRotator Facing,FVector Size)
        {
            Stamps.Emplace(Facing.Quaternion(),P,Size/100.);
        };
        // Twin counter-rotating traces, then a column of rising flecks.
        for(int J=0;J<24;++J)
        {
            const FRotator R(0,15.*J+(Live?Clock*26.:0.),0);
            Piece(R.RotateVector({222,0,5}),R,{J%3==0?18.:9.,47,3});
        }
        const FRotator ToEye(0,(Eye-Sites.Bells[I]).Rotation().Yaw,0);
        const double Height=303.+11.*FMath::Sin(Clock*2.1+I);
        for(int K=0;K<=I;++K)
            Piece(ToEye.RotateVector({0,(K-.5*I)*26.,Height}),ToEye,{10,13,72});
        for(int J=0;J<12;++J)
        {
            const double T=FMath::Frac(Clock*.49+J*.079);
            const FRotator R(0,30.*J-Clock*38.,0);
            Piece(R.RotateVector({194.-T*108.,0.,6.+T*234.}),R,{4,4,5.+8.*T});
        }
        if(!FX->GetInstanceCount())FX->AddInstances(Stamps,false,false,false);
        else FX->BatchUpdateInstancesTransforms(0,Stamps,false,true,true);
    }
    LastMask=Run.Bits;
}

FString FCourts::Status(int Kills)const
{
    if(Run.Bits==Full)return FString::Printf(TEXT("BELLS   /   %d kills to recharge"),Run.Need(Kills));
    if(!Run.Bits)return TEXT("BELLS   /   Cross 1 to unlock 2 and 3");
    return FString::Printf(TEXT("BELLS   %d / 3   /   Cross %s"),Run.Paid(),
        Run.Bits==1?TEXT("2 or 3"):Run.Live(1)?TEXT("2"):TEXT("3"));
}

void FCourts::Touch(AField& Field)
{
    if(!Field.P||Field.Dead||Field.Clear||Field.HP<=0||!Field.Ready||Field.Menu||
       Field.Chart||Field.Practice||Field.Proof.Active||Field.Automation||Field.Wait>0||
       Field.Trek.Choosing(Field)||Field.ConfirmQuit)return;
    const int Kills=Field.P->Kills;
    Run.Rearm(Kills);
    for(int I=0;I<3;++I)
    {
        const FVector Offset=Field.GetActorLocation()-Sites.Bells[I];
        if(!Run.Enter(I,Offset.SizeSquared2D(),Offset.Z,Kills))continue;
        const float Max=Field.P->MaxHP();
        if(I==0)
        {
            Field.DashCD=0;
            Field.Magic.Mana=FMath::Min(Field.Magic.MaxMana,Field.Magic.Mana+30.f);
        }
        else if(I==1)Field.HP=FMath::Min(Max,Field.HP+.25f*Max);
        else
        {
            Field.HeroCD=FMath::Max(0.f,Field.HeroCD-6.f);
            Field.Shield=FMath::Max(Field.Shield,.25f*Max);
        }
        const bool Done=Run.Bits==Full;
        if(Done)Field.Magic.Mana=Field.Magic.MaxMana;
        const TCHAR* Detail=I==0?TEXT("Mana +30   /   Dodge ready   /   2 and 3 open"):
            I==1?TEXT("Health +25%"):TEXT("Shield raised   /   Power -6s");
        const FString Note=FString::Printf(TEXT("BELL %d   /   %s%s"),I+1,Detail,Done?TEXT("   /   Mana full"):TEXT(""));
        if(Field.ToastTime<=0)Field.Message(Note,Done?945:944);
        else FluxSound(Field.GetWorld(),Done?945:944);
        Field.Flare(Sites.Bells[I]+FVector(0,0,19),Tone(I),Done?690.f:440.f,.48f,1,2.1f,true);
        break;
    }
}

void Visit(AField& Field)
{
    if(auto* Stage=Find(Field.GetWorld()))Stage->Touch(Field);
    else if(auto* Rail=Crossrail::Find(Field.GetWorld()))Rail->Touch(Field);
}
}
