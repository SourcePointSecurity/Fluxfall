#include "ZephyrMotion.h"
#include "Cistern.h"
#include "RailArt.h"
#include "Fathom.h"
#include "Field.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

const Zephyr::FSite* FluxZephyr(UWorld* World)
{
    auto* Water=World?FluxCistern(World):nullptr;
    return Water&&Water->Aerie()?&Water->Air:nullptr;
}

namespace Zephyr
{
void Mark(UWorld* World,int32 CollectedMask)
{
    auto* Owner=World?FluxWaterway(World):nullptr;
    if(!Owner||!Owner->Plan.Aerie())return;
    const int32 Bits=CollectedMask&7;
    if(Bits==Owner->Plan.Air.CollectedMask)return;
    Owner->Plan.Air.CollectedMask=Bits;
    for(int32 I=0;I<3;++I)
        if(auto* Mesh=Owner->Wind.Ring[I].Get())Mesh->SetVisibility(!(Bits&(1<<I)));
}

void FWind::Begin(Waterway::FPlant& Plant,AActor* Owner)
{
    if(!IsValid(Owner))return;
    auto& Plan=Plant.Plan;
    auto& Site=Plan.Air;
    Site.SoundAnchor=Owner;
    Valid=true;
    const int Region=Site.Region();
    static const FColor Tint[]={FColor(138,255,223),FColor(255,196,83),FColor(103,233,245)};
    static const TCHAR* const Kit[]={TEXT("cis_nacre_"),TEXT("cis_silk_"),TEXT("cis_vane_")};
    const FLinearColor Lamp=FLinearColor::FromSRGBColor(Tint[Region])*1.55f;
    const FString Root=Kit[Region];
    const FString Iron=Region?TEXT("cis_reservoir_"):TEXT("cis_clock_");
    auto Build=[Owner]()
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetVisibleInRayTracing(false);
        return Part;
    };
    auto Keep=[&](UProceduralMeshComponent* Part)->UProceduralMeshComponent*
    {
        if(!Part->GetNumSections()){Valid=false;Part->DestroyComponent();return nullptr;}
        Plant.Sections+=Part->GetNumSections();
        Part->RegisterComponent();
        return Part;
    };
    const TCHAR* Names[]={TEXT("base"),TEXT("rotor"),TEXT("base_lo"),TEXT("rotor_lo")};
    const FRotator Bearing(0.,(-Site.Hero).Rotation().Yaw,0.);
    const FVector Axle=Bearing.RotateVector(Region==2?FVector(219,0,800):FVector(0,0,470));
    for(int I=0;I<4;++I)
    {
        auto* Part=Build();
        Part->SetRelativeLocationAndRotation(Site.Hero+(I%2?Axle:FVector::ZeroVector),Bearing);
        RailArt::Load(Part,Root+Names[I],Lamp,29000.f,true);
        Part->SetVisibility(I<2);
        Plant.Tower[I]=Keep(Part);
    }
    Plant.Detail=true;
    // Keep independent clusters small enough to cull the opposite street.
    const auto Place=[&](const FString& Name,const TArray<FTransform>& List,int Size,float Cull)
    {
        for(int I=0;I<List.Num();I+=Size)
        {
            TArray<FTransform> Group;
            Group.Append(List.GetData()+I,FMath::Min(List.Num()-I,Size));
            auto* Part=Build();
            RailArt::Batch(Part,Name,Lamp,Cull,Group);
            if(Keep(Part))++Batches;
        }
    };
    Place(Iron+TEXT("rail"),Plan.Grilles,32,10400);
    Place(Iron+TEXT("endpost"),Plan.Posts,10,9900);
    Place(Iron+TEXT("rib"),Plan.Ribs,5,12200);
    Place(Root+TEXT("portal"),Plan.Doors,2,12100);
    TArray<FTransform> Inside;
    for(const auto& Door:Plan.Doors)
    {
        const auto Out=Door.GetRotation();
        Inside.Emplace(Out*FRotator(0,180,0).Quaternion(),Door.GetLocation()-Out.RotateVector(FVector(72,0,0)),
            FVector(.41,1.033,1.02));
    }
    Place(Root+TEXT("portal"),Inside,2,6300);
    Place(Root+TEXT("apron"),{FTransform(FRotator::ZeroRotator,Site.Hero)},1,9100);
    Place(Root+TEXT("facade"),Plan.Facades,2,10400);
    Place(Root+TEXT("plate"),Plan.Stories,2,5900);
    Place(Root+TEXT("stall"),Plan.Grafts,6,7600);
    Place(Root+TEXT("foyer"),Plan.Coffers,1,6200);
    Place(Root+TEXT("eave"),Plan.Trusses,4,17500);
    Place(Root+TEXT("shrine"),Plan.Garlands,8,10700);
    Place(Root+TEXT("sky"),Plan.Skyline,5,34400);
    for(int I=0;I<3;++I)
    {
        auto* Part=Build();
        Part->SetRelativeLocationAndRotation(Site.Seal[I],(-Site.Seal[I]).Rotation());
        RailArt::Load(Part,Root+TEXT("seal"),Lamp,18700.f,false);
        Ring[I]=Keep(Part);
    }
    SkyCount=FMath::Clamp(FluxAir::Mode(),0,2);
    StreamCount=SkyCount==2?6:SkyCount==1?2:0;
    for(int I=0;I<SkyCount;++I)
    {
        auto* Part=Build();
        Part->SetRelativeLocation(Site.Hero+FVector(0,0,1800+330*I));
        RailArt::Load(Part,Root+TEXT("sail"),Lamp,26200.f,false);
        Sail[I]=Keep(Part);
    }
    for(int I=0;I<StreamCount;++I)
    {
        auto* Part=Build();
        Part->SetVisibility(false);
        RailArt::Load(Part,Root+TEXT("gust"),Lamp,5700.f,false);
        Trail[I]=Keep(Part);
    }
    Step(Plant,Owner->GetWorld(),0);
}

void FWind::Step(Waterway::FPlant& Plant,UWorld* World,float Dt)
{
    const auto& Site=Plant.Plan.Air;
    const auto* PC=World?World->GetFirstPlayerController():nullptr;
    const APawn* Pawn=PC?PC->GetPawn():nullptr;
    const auto* Field=Cast<AField>(Pawn);
    const FVector View=Pawn?Pawn->GetActorLocation():FVector::ZeroVector;
    const bool Quiet=Field&&Field->Tune[6]<.5f;
    const bool Streams=!Quiet&&(!Field||Field->OutputCab.Applied.Flash>25)&&FVector::DistSquared2D(View,Site.Launch)<4900.*4900.;
    const int Region=Site.Region();
    const double Facing=(-Site.Hero).Rotation().Yaw;
    Plant.Age+=Dt;
    // A slow prevailing wind and two beat frequencies. All angles continuous
    // through weather and LOD changes; no per-frame geometry or material work.
    const double Gust=.21*FMath::Sin(Plant.Age*.83+Site.Id)+.13*FMath::Sin(Plant.Age*1.31);
    const double StepSize=Dt*(Quiet?.26:1.)*(.41+.59*Force)*(1.+Gust);
    Spin=FMath::Fmod(Spin+StepSize*(Region==2?42.:Region?18.:9.),360.);
    Phase+=StepSize;
    const bool Near=FVector::Dist2D(View,Site.Hero)<(Plant.Detail?7860.:6850.)||
        !Plant.Tower[2].IsValid()||!Plant.Tower[3].IsValid();
    if(Plant.Detail!=Near)
    {
        Plant.Detail=Near;
        for(int I=0;I<4;++I)if(auto* Part=Plant.Tower[I].Get())Part->SetVisibility((I<2)==Near);
    }
    if(auto* Rotor=Plant.Tower[Near?1:3].Get())
        Rotor->SetRelativeRotation(Region==2?FRotator(0,Facing,-Spin):FRotator(0,Facing+Spin,0));
    for(int I=0;I<3;++I)
    {
        if(Site.CollectedMask&(1<<I))continue;
        if(auto* Part=Ring[I].Get())
        {
            const FVector Delta=View-Site.Seal[I];
            const bool Hide=Delta.SizeSquared()<86.*86.;
            if(Part->IsVisible()==Hide)Part->SetVisibility(!Hide);
            if(Hide)continue;
            const double T=Phase*1.32+2.1*I;
            Part->SetRelativeLocationAndRotation(Site.Seal[I]+FVector(0,0,Quiet?0.:4.*FMath::Sin(T)),
                FRotator(0,Delta.Rotation().Yaw,Quiet?0.:T*18.));
        }
    }
    for(int I=0;I<SkyCount;++I)if(auto* Part=Sail[I].Get())
    {
        const double T=Phase*(.108+Region*.018)+I*2.94+Site.Id*.31;
        const double A=5650.+I*1400.,B=6660.-Region*681.;
        const double X=FMath::Sin(T),Y=FMath::Cos(T);
        const FVector At(A*X,B*Y,1840.+412*I+152.*FMath::Sin(T*3.));
        const FRotator R=FVector(A*Y,-B*X,456.*FMath::Cos(T*3.)).Rotation();
        Part->SetRelativeLocationAndRotation(At,FRotator(R.Pitch,R.Yaw,6.+Gust*26.));
    }
    const FVector Route=(Site.Land-Site.Launch).GetSafeNormal2D();
    const FVector Side(-Route.Y,Route.X,0);
    for(int I=0;I<StreamCount;++I)if(auto* Part=Trail[I].Get())
    {
        if(Part->IsVisible()!=Streams)Part->SetVisibility(Streams);
        if(!Streams)continue;
        const double T=FMath::Fmod(Phase*.57+(I/2)*.333+I*.037,1.);
        const double Wave=FMath::Sin(T*UE_PI);
        Part->SetRelativeLocationAndRotation(Site.Launch+Route*(195.+461*T)+Side*((I%2?1:-1)*(321.+26.*Wave))+
            FVector(0,0,28.+49*Wave),Route.Rotation());
        Part->SetRelativeScale3D(FVector(.025+.83*Wave));
    }
}
}
