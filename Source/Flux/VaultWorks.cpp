#include "VaultWorks.h"
#include "RailArt.h"
#include "Sanctum.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace VaultPlan
{
void FWorks::Build(AActor* Owner,const FSetting& Set)
{
    if(!IsValid(Owner)||!Valid(Resolve(Set.Plan.Dungeon,Set.Plan.Room)))return;
    Plan=Set.Plan;
    ChestYaw=Set.ChestYaw;
    Machine=Set.Machine;
    const int Theme=Plan.Dungeon;
    static const TCHAR* const Series[]={TEXT("cis_spire_"),TEXT("cis_bore_"),TEXT("cis_locks_")};
    static const FColor Light[]={FColor(134,254,218),FColor(255,167,67),FColor(106,247,209)};
    const FString Label=Series[Theme];
    const auto Tint=FLinearColor::FromSRGBColor(Light[Theme])*1.69f;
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
            Loaded=false;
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
            RailArt::Batch(Mesh,Label+Kind,Tint,Distance,Chunk);
            Keep(Mesh);
        }
    };
    Fixed(TEXT("stack"),Set.Stacks,6,25400.f);
    Fixed(TEXT("niche"),Set.Carvings,1,15300.f);
    Fixed(TEXT("branch"),Set.Branches,4,24200.f);
    Fixed(TEXT("mural"),Set.Murals,4,20700.f);
    Fixed(TEXT("header"),Set.Headers,2,25300.f);
    Fixed(TEXT("relief"),Set.Ornaments,2,13700.f);
    auto Piece=[&](const TCHAR* Kind,FVector At,double Yaw,TWeakObjectPtr<UMaterialInstanceDynamic>* Key=nullptr)
    {
        auto* Mesh=Create();
        Mesh->SetRelativeLocationAndRotation(At,FRotator(0.,Yaw,0.));
        auto* Mat=RailArt::Load(Mesh,Label+Kind,Tint,25500.f,false);
        if(!Keep(Mesh))return static_cast<UProceduralMeshComponent*>(nullptr);
        if(Key)
        {
            *Key=Mat;
            if(!Mat)Loaded=false;
        }
        return Mesh;
    };
    Piece(TEXT("machine"),Machine,0.);
    static const TCHAR* const Marks[]={TEXT("one"),TEXT("two"),TEXT("three")};
    for(int I=0;I<3;++I)
    {
        Mechanism[I]=Piece(TEXT("arm"),Machine+FVector(0,0,333.+222.*I),0.);
        Plaques[I]=Piece(TEXT("console"),Plan.Goal[I],0.,&Keys[I]);
        Creases[I]=Piece(Marks[I],Plan.Goal[I]+FVector(0,0,272.),180.);
        // Match the high plaque at point-blank range. This insert is fixed
        // flush with the dial so it remains readable under the player.
        if(auto* Stamp=Piece(Marks[I],Plan.Goal[I]+FVector(0,0,3.68),180.))
        {
            Stamp->SetRelativeRotation(FRotator(90,180,0));
            Stamp->SetRelativeScale3D(FVector(.039,.88,.88));
        }
    }
    Piece(TEXT("chest"),Plan.Chest,ChestYaw);
    Lid=Piece(TEXT("lid"),Plan.Chest+FRotator(0.,ChestYaw,0.).RotateVector(FVector(-42,0,67)),ChestYaw);
    for(int I=0;I<2;++I)Doors[I]=Piece(TEXT("leaf"),Plan.Exit+FVector(222,I?182.:-182.,421),180.);
    Piece(TEXT("exit_console"),Plan.Exit+FVector(195,0,701),180.,&DoorLamp);
    // Warm floor spill from the low inlets and a narrower accent at the exit.
    for(int I=0;I<2;++I)
    {
        auto* Fill=NewObject<UPointLightComponent>(Owner);
        Fill->SetupAttachment(Owner->GetRootComponent());
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetRelativeLocation(I?Plan.Exit+FVector(-169.,0,401):Machine+FVector(0,0,296));
        Fill->SetSourceRadius(I?56.f:185.f);
        Fill->SetLightColor(FLinearColor::FromSRGBColor(Light[Theme]));
        Fill->SetIntensity(I?26800.f:47100.f);
        Fill->SetAttenuationRadius(I?1080.f:1390.f);
        Fill->SetMaxDrawDistance(5800.f);
        Fill->SetCastShadows(false);
        Fill->SetSpecularScale(.28f);
        Fill->RegisterComponent();
    }
    Scenery=Dress(Owner,Plan,Machine);
    Loop.Begin(Owner,478+Theme,Machine+FVector(0,0,404),.16f,13500.f);
    Advance(Owner->GetWorld(),0.f);
}

void FWorks::Advance(UWorld* World,float Dt)
{
    if(!World||Dt<0.f||!Valid(Resolve(Plan.Dungeon,Plan.Room)))return;
    const int D=Plan.Dungeon;
    if(Motion.Step(Dt))
        FluxWorldSound(World,481+D,Machine+FVector(0,0,404),.53f,10050.f);
    Loop.Feed();
    AdvanceArt(Scenery.Get(),World,Motion,Dt);
    const double T=Motion.Time;
    const auto* PC=World->GetFirstPlayerController();
    const APawn* Rover=PC?PC->GetPawn():nullptr;
    const FVector Eye=Rover?Rover->GetActorLocation():FVector::ZeroVector;
    const bool NewState=OldDone!=Motion.Linked||OldFocus!=Motion.Focus||OldGate!=Motion.Exit;
    for(int I=0;I<3;++I)
    {
        if(auto* Ring=Mechanism[I].Get())
        {
            // Lens carriers index, the speed governor coasts to a stop and the
            // three tide wheels lift and yaw with the lock.
            const double S=Motion.Phase[I],Side=I==1?-1.:1.;
            const double Lift=D==2?13.*S:0.;
            const double Roll=D==0?14.*FMath::Sin(.65*T+2.1*I):D==1?24.*T:23.*FMath::Sin(.92*T+1.7*I);
            const double Start=I<Motion.Done?FMath::Max(0.,Motion.At[I]):T;
            const double Spin=D==1?24.*Start+62.*S:Roll*(1.-S)+(D==2?119.:73.)*S;
            const double Angle=Side*Spin+77.*I;
            Ring->SetRelativeLocationAndRotation(Machine+FVector(0,0,333.+222.*I+Lift),FRotator(0,Angle,0));
        }
        if(NewState)
            if(auto* Color=Keys[I].Get())
                Color->SetVectorParameterValue(TEXT("Color"),(Motion.Linked&(1<<I))?FLinearColor(.13f,.55f,.40f):
                    I==Motion.Focus?FLinearColor(2.14f,1.62f,.23f):FLinearColor(.17f,.23f,.30f));
        if(auto* Sign=Creases[I].Get())
        {
            const FVector ToEye=Eye-Plan.Goal[I];
            const double ReadSize=FMotion::Ease((ToEye.Size2D()-404.)/495.);
            const bool Show=Motion.Focus>=0&&!(Motion.Linked&(1<<I))&&ReadSize>.04;
            if(Sign->IsVisible()!=Show)Sign->SetVisibility(Show);
            if(Show)
            {
                const double Lift=I==Motion.Focus?11.*FMath::Sin(2.1*T):0.;
                Sign->SetRelativeScale3D(FVector(ReadSize*(I==Motion.Focus?1.:.76)));
                Sign->SetRelativeLocationAndRotation(Plan.Goal[I]+FVector(0,0,272.+Lift),
                    FRotator(0.,ToEye.Rotation().Yaw,0.));
            }
        }
    }
    if(NewState)
        if(auto* Lamp=DoorLamp.Get())
            Lamp->SetVectorParameterValue(TEXT("Color"),Motion.Exit?FLinearColor(.21f,2.15f,1.39f):FLinearColor(.23f,.095f,.039f));
    if(Motion.Chest&&!LidSettled)
        if(auto* Hinge=Lid.Get())Hinge->SetRelativeRotation(FRotator(97.2*Motion.Lid(),ChestYaw,0.));
    if(Motion.Exit&&!GateSettled)
        for(int I=0;I<2;++I)
            if(auto* Leaf=Doors[I].Get())Leaf->SetRelativeLocation(Plan.Exit+FVector(222.,(I?1.:-1.)*(182.+378.*Motion.Gate()),421.));
    LidSettled=Motion.Lid()>=1.;
    GateSettled=Motion.Gate()>=1.;
    OldDone=Motion.Linked;OldFocus=Motion.Focus;OldGate=Motion.Exit;
}
}
