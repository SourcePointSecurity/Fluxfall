#include "SummitSite.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SummitPlan
{
void FHouse::Begin(AActor* Owner,int32 InZone,const FAssembly& Assembly)
{
    if(!IsValid(Owner)||!Valid(InZone))return;
    Zone=InZone;
    Hub=Assembly.Hub;
    const int Theme=Zone%3;
    static const TCHAR* const Series[]={TEXT("cis_pearl_"),TEXT("cis_ohm_"),TEXT("cis_weft_")};
    static const FColor Light[]={FColor(113,241,235),FColor(255,166,89),FColor(179,211,255)};
    const FString Name=Series[Theme];
    const auto Tint=FLinearColor::FromSRGBColor(Light[Theme])*1.85f;
    auto Create=[&]()
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        return Mesh;
    };
    auto Keep=[&](UProceduralMeshComponent* Mesh)
    {
        if(!Mesh->GetNumSections())
        {
            Complete=false;
            Mesh->DestroyComponent();
            return false;
        }
        ++Parts;
        Sections+=Mesh->GetNumSections();
        Mesh->RegisterComponent();
        return true;
    };
    auto Fixed=[&](const TCHAR* Kind,const TArray<FTransform>& Items,int Group,float Distance)
    {
        TArray<FTransform> Chunk;
        for(int I=0;I<Items.Num();I+=Group)
        {
            Chunk.Reset(Group);
            for(int J=I;J<FMath::Min(I+Group,Items.Num());++J)Chunk.Add(Items[J]);
            auto* Mesh=Create();
            RailArt::Batch(Mesh,Name+Kind,Tint,Distance,Chunk);
            Keep(Mesh);
        }
    };
    Fixed(TEXT("post"),Assembly.Buttress,5,26400.f);
    Fixed(TEXT("vault"),Assembly.Canopy,4,27000.f);
    Fixed(TEXT("choir"),Assembly.Outer,8,32000.f);
    Fixed(TEXT("frieze"),Assembly.Screen,4,10800.f);
    Fixed(TEXT("dish"),Assembly.Dish,2,19000.f);
    auto Piece=[&](const TCHAR* Kind,FVector At,FRotator Q,double Size,FInstrument* Dial=nullptr)
    {
        auto* Mesh=Create();
        Mesh->SetRelativeLocationAndRotation(At,Q);
        Mesh->SetRelativeScale3D(FVector(Size));
        auto* Material=RailArt::Load(Mesh,Name+Kind,Tint,26800.f,false);
        if(!Keep(Mesh))return static_cast<UProceduralMeshComponent*>(nullptr);
        if(Dial)
        {
            Dial->Color=Material;
            if(Material)Material->SetVectorParameterValue(TEXT("Color"),FLinearColor(.13f,.19f,.23f));
            else Complete=false;
        }
        return Mesh;
    };
    Piece(TEXT("ring"),Hub,FRotator(0,180,0),1.);
    Rotor=Piece(TEXT("dial"),Hub+FVector(-108,0,0),FRotator(0,180,0),1.);
    Piece(TEXT("rug"),Center(Theme)+FVector(0,0,1.96),FRotator::ZeroRotator,1.63);
    for(int I=0;I<4;++I)
        Sails[I]=Piece(TEXT("flag"),Hub+FVector(-312,(I<2?-1.:1.)*(I%2?1035.:755.),682.),FRotator(0,180,0),1.);
    for(int I=0;I<SealCount;++I)
    {
        const auto At=Seal(Theme,I);
        auto& Dial=Seals[I];
        Dial.Face=Piece(TEXT("console"),At+FVector(0,0,1.4),FRotator::ZeroRotator,1.,&Dial);
        if(Live(Zone))
        {
            Dial.Needle=Piece(TEXT("iris"),At+FVector(0,0,5.3),FRotator::ZeroRotator,1.);
            Dial.Chevron=Piece(TEXT("key"),At+FVector(0,0,271.),FRotator::ZeroRotator,1.);
            if(auto* Key=Dial.Chevron.Get())Key->SetVisibility(false);
        }
    }
    Loop.Begin(Owner,424+Theme,Center(Theme)+FVector(0,0,902),.165f,14300.f);
    Advance(Owner->GetWorld(),0.f);
}

void FHouse::Change(UWorld* World,int Index,int State,float Fraction)
{
    if(!Live(Zone)||Index<0||Index>=SealCount)return;
    auto& Dial=Seals[Index];
    if(Dial.Set(State,Fraction,float(Time)))
        FluxWorldSound(World,427,Seal(Zone,Index)+FVector(0,0,42),.47f,1360.f);
}

void FHouse::Advance(UWorld* World,float Dt)
{
    if(!Valid(Zone)||Dt<0.f)return;
    Time+=Dt;
    const int Theme=Zone%3;
    Loop.Feed();
    if(auto* Part=Rotor.Get())Part->SetRelativeRotation(FRotator(0,180,Spin(Theme,Time)));
    for(int I=0;I<4;++I)
        if(auto* Pennant=Sails[I].Get())
            Pennant->SetRelativeRotation(FRotator(Pendant(I,Time),180,0));
    Until-=Dt;
    if(Until<=0.f)
    {
        if(Time-PreviousBeat>4.)FluxWorldSound(World,429,Hub,.31f,10100.f);
        Until=29.f+Theme*2.f;
    }
    if(!Live(Zone))return;
    const auto* PC=World->GetFirstPlayerController();
    const APawn* Pawn=PC?PC->GetPawn():nullptr;
    for(int I=0;I<SealCount;++I)
    {
        auto& Dial=Seals[I];
        if(Dial.Advance(float(Time),Dt))
        {
            PreviousBeat=float(Time);
            FluxWorldSound(World,428,Seal(Zone,I)+FVector(0,0,58),.36f,2470.f);
        }
        // A hollow emblem identifies the approach. Clear it from the sight
        // picture at close range and when the key has seated.
        if(auto* Key=Dial.Chevron.Get())
        {
            const auto Foot=Seal(Theme,I);
            const FVector Eye=Pawn?Pawn->GetActorLocation()-Foot:FVector::ZeroVector;
            const bool Seen=Dial.State==1&&Eye.SizeSquared2D()>480.*480.;
            if(Key->IsVisible()!=Seen)Key->SetVisibility(Seen);
            if(Seen)
            {
                const double Hover=271.+8.*FMath::Sin(Time*2.4+I);
                Key->SetRelativeLocationAndRotation(Foot+FVector(0,0,Hover),FRotator(0,Eye.Rotation().Yaw,0));
            }
        }
        const float Angle=Dial.Angle(float(Time));
        if(FMath::Abs(Dial.LastAngle-Angle)<.01f&&Dial.Pulse<=0.f&&Dial.State==2)continue;
        Dial.LastAngle=Angle;
        if(auto* Part=Dial.Needle.Get())
            Part->SetRelativeRotation(FRotator(0,Angle,0));
        if(auto* Glow=Dial.Color.Get())
        {
            const FLinearColor Copper(2.05f,1.24f,.19f);
            const FLinearColor Turquoise(.22f,2.21f,1.69f);
            const FLinearColor Ink(.13f,.19f,.23f);
            const auto Color=Dial.State==0?Ink:Dial.State==2?
                Turquoise*(1.f+.25f*Dial.Pulse):
                Copper*(.83f+.42f*Dial.Fraction+.09f*FMath::Sin(2.f*float(Time)+I));
            Glow->SetVectorParameterValue(TEXT("Color"),Color);
        }
    }
}
}
