#include "Cistern.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "ProceduralMeshComponent.h"

namespace Waterway
{
void FPlant::Begin(AActor* Owner,FCistern&& Data)
{
    Plan=MoveTemp(Data);
    if(Plan.Aerie()){Wind.Begin(*this,Owner);return;}
    const int Region=Plan.Region();
    const int Cultivar=Plan.Cultivar();
    static const FColor Lights[]={FColor(120,255,204),FColor(255,178,68),FColor(114,223,255),FColor(255,216,98)};
    static const TCHAR* const Stems[]={TEXT("cis_palm_"),TEXT("cis_copper_"),TEXT("cis_ceramic_"),TEXT("cis_citrus_")};
    const FLinearColor Emission=Plan.Garden()?FLinearColor::FromSRGBColor(Lights[Cultivar])*2.2f:FLinearColor::FromSRGBColor(Region?FColor(255,229,138):FColor(119,247,228))*2.4f;
    const FString Root=Plan.Garden()?Stems[Cultivar]:Region?TEXT("cis_clock_"):TEXT("cis_reservoir_");
    auto Build=[Owner]()
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        return Mesh;
    };
    auto Keep=[&](UProceduralMeshComponent* Mesh)
    {
        if(!Mesh->GetNumSections()){Mesh->DestroyComponent();return false;}
        Sections+=Mesh->GetNumSections();
        Mesh->RegisterComponent();
        return true;
    };
    const TCHAR* Parts[]={TEXT("base"),TEXT("rotor"),TEXT("base_lo"),TEXT("rotor_lo")};
    for(int I=0;I<4;++I)
    {
        auto* Mesh=Build();
        Mesh->SetRelativeLocationAndRotation(Plan.Hero+FVector(0,0,(I%2)*470.),(-Plan.Hero).Rotation());
        RailArt::Load(Mesh,Root+Parts[I],Emission,28500.f,true);
        if(Keep(Mesh))Tower[I]=Mesh;
    }
    const auto Place=[&](const FString& Name,const TArray<FTransform>& List,float Cull)
    {
        for(const auto& T:List)
        {
            auto* Mesh=Build();
            Mesh->SetRelativeTransform(T);
            RailArt::Load(Mesh,Root+Name,Emission,Cull,false);
            Keep(Mesh);
        }
    };
    Place(TEXT("portal"),Plan.Doors,10000);
    Place(TEXT("facade"),Plan.Facades,8800);
    Place(FString::Printf(TEXT("story%d"),Plan.Garden()?(Plan.Id-Waterway::Total)%3:Plan.Id%5),Plan.Stories,5100);
    const auto Batch=[&](const FString& Name,const TArray<FTransform>& List,int Group)
    {
        for(int I=0;I<List.Num();I+=Group)
        {
            TArray<FTransform> Cluster;
            for(int J=I;J<FMath::Min(I+Group,List.Num());++J)Cluster.Add(List[J]);
            auto* Mesh=Build();
            const bool Common=Name==TEXT("rail")||Name==TEXT("rib")||Name==TEXT("endpost");
            const FString Family=Common&&Plan.Garden()?(Region?TEXT("cis_clock_"):TEXT("cis_reservoir_")):Root;
            RailArt::Batch(Mesh,Family+Name,Emission,9400,Cluster);
            Keep(Mesh);
        }
    };
    Batch(TEXT("rail"),Plan.Grilles,32);
    Batch(TEXT("endpost"),Plan.Posts,10);
    Batch(TEXT("rib"),Plan.Ribs,5);
    Detail=true;
    for(int I=2;I<4;++I)if(auto* P=Tower[I].Get())P->SetVisibility(false);
    Next=1.9f;Nearby=2.f;
    if(Plan.Garden())
    {
        Batch(TEXT("bough"),Plan.Grafts,4);
        Batch(TEXT("arch"),Plan.Trusses,5);
        Batch(TEXT("garland"),Plan.Garlands,12);
        for(int J=0;J<2;++J)
        {
            auto* Car=Build();
            RailArt::Load(Car,Root+TEXT("carrier"),Emission,13200.f,false);
            if(Keep(Car))Bed.Carrier[J]=Car;
        }
        Bed.Build(Owner,Plan);
        return;
    }
    Loop.Begin(Owner,378+Region,Plan.Hero,.20f,12200.f);
    Falls.Begin(Owner,Plan);
}

void FPlant::Step(UWorld* World,float Dt)
{
    if(Plan.Aerie()){Wind.Step(*this,World,Dt);return;}
    Age+=Dt;Next-=Dt;Nearby-=Dt;
    if(!Plan.Garden())Loop.Feed();
    if(Plan.Garden()&&Plan.Sites.Num()==3)
    {
        Bed.Rate=FMath::FInterpTo(Bed.Rate,Bed.Timer.Current>=0?1.64f:1.f,Dt,1.35f);
        Bed.Track+=Dt*Bed.Rate;
        const double North=Plan.Sites[1].Y>0.?1.:-1.;
        for(int J=0;J<2;++J)if(auto* Car=Bed.Carrier[J].Get())
        {
            const int Side=2*J-1;
            const double Phase=Bed.Track*.159+J*2.64+Plan.Id*.34;
            Car->SetRelativeLocationAndRotation(FVector(9250.*FMath::Sin(Phase),North*(1540.+Side*265.),1920.),
                FRotator(4.*FMath::Sin(Phase),0,1.8*FMath::Sin(Phase*4.1)));
        }
    }
    auto* PC=World->GetFirstPlayerController();
    if(PC&&PC->GetPawn())
    {
        const FVector Foot=PC->GetPawn()->GetActorLocation()-FVector(0,0,96);
        const double Range=FVector::Dist2D(Foot,Plan.Hero);
        const bool Near=Range<(Detail?6200.:5200.)||!Tower[2].IsValid()||!Tower[3].IsValid();
        if(Near!=Detail)
        {
            Detail=Near;
            for(int I=0;I<4;++I)if(auto* P=Tower[I].Get())P->SetVisibility((I<2)==Near);
        }
        if(!Plan.Garden()&&Next<=0&&Range<3870.)
        {
            FluxWorldSound(World,380+Plan.Region(),Plan.Hero+FVector(0,0,324),.48f,4600.f);
            Next=7.25f+Plan.Id*.24f;
        }
        if(!Plan.Garden()&&Nearby<=0&&Plan.Deck(Foot))
        {
            const bool Top=Plan.Upper(Foot);
            FluxWorldSound(World,(Top?384:382)+Plan.Region(),Foot+FVector(80,-193,Top?114.:342.),.33f,1800.f);
            Nearby=6.7f+Plan.Region()*.74f;
        }
    }
    const double Angle=(-Plan.Hero).Rotation().Yaw+
        (Plan.Garden()?Age*(9.+5.*Plan.Cultivar()):
         Plan.Region()?48.*FMath::Sin(Age*.31f):Age*13.);
    if(auto* Rotor=Tower[Detail?1:3].Get())Rotor->SetRelativeRotation(FRotator(0,Angle,0));
    if(!Plan.Garden())Falls.Step(World,Plan,Tower[1].Get(),Dt);
}
}
