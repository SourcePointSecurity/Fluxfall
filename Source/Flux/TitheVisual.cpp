#include "SkyTithe.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SkyTithe
{
static const FLinearColor Ice(.105f,1.02f,1.34f),Copper(1.39f,.36f,.106f),Mint(.31f,1.21f,.77f);
static UProceduralMeshComponent* BandMesh(AActor* Host,UMaterialInterface* Lamp,UMaterialInterface* Dark)
{
    auto* M=NewObject<UProceduralMeshComponent>(Host);
    M->SetupAttachment(Host->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetGenerateOverlapEvents(false);
    M->SetVisibleInRayTracing(false);
    M->SetCastShadow(false);
    // Inbound pulse and stationary safe-space outline are separate. The
    // dark lip remains visible against Whitecap's brightest surfaces.
    TArray<FVector> V;TArray<int32> T;
    for(int I=0;I<48;++I){
        const int N=V.Num();
        const auto A=FVector::ForwardVector.RotateAngleAxis(7.5*I,FVector::UpVector);
        const auto B=FVector::ForwardVector.RotateAngleAxis(7.5*I+6.8,FVector::UpVector);
        const double Inside=I%4?92.:80.;
        V.Add(A*Inside);V.Add(B*Inside);V.Add(B*100.);V.Add(A*100.);
        T.Append({N,N+1,N+2,N,N+2,N+3,N+2,N+1,N,N+3,N+2,N});
    }
    M->CreateMeshSection(0,V,T,{}, {}, {}, {},false);M->SetMaterial(0,Lamp);
    for(int I=0;I<V.Num();++I){
        V[I]+=V[I].GetSafeNormal2D()*(I%4<2?-3.:3.);V[I].Z=-1.25;
    }
    M->CreateMeshSection(1,V,T,{}, {}, {}, {},false);M->SetMaterial(1,Dark);
    M->SetVisibility(false);
    M->RegisterComponent();
    return M;
}
}

bool FSkyTithe::Assemble(AField& F)
{
    auto* Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(!Light||!F.Paints.IsValidIndex(7)||!F.Paints[7])return false;
    auto* Host=F.GetWorld()->SpawnActor<AActor>();
    if(!Host)return false;
    Owner=Host;
    auto* Base=NewObject<USceneComponent>(Host);
    Base->SetMobility(EComponentMobility::Movable);
    Host->SetRootComponent(Base);Base->RegisterComponent();
    Host->SetActorEnableCollision(false);
    Host->Tags.Add(TEXT("SkyTithe"));
    static const TCHAR* const Art[]={TEXT("tithe_body"),TEXT("tithe_vane"),TEXT("tithe_tail"),
      TEXT("tithe_sail_l"),TEXT("tithe_sail_r"),TEXT("tithe_fork"),TEXT("tithe_cannon"),TEXT("tithe_coffer"),TEXT("tithe_lid")};
    for(int I=0;I<9;++I){
        auto* Mesh=NewObject<UProceduralMeshComponent>(Host);
        Mesh->SetupAttachment(Base);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetVisibleInRayTracing(false);
        Lamps[I]=RailArt::Load(Mesh,Art[I],FLinearColor(1.f,.82f,.47f),0.f,I==0);
        if(!Mesh->GetNumSections()||((!I||I>=5)&&!Lamps[I].IsValid())){
            UE_LOG(LogTemp,Warning,TEXT("Sky Tithe skipped. Missing %s"),Art[I]);
            Mesh->DestroyComponent();Erase();return false;
        }
        Mesh->RegisterComponent();Parts[I]=Mesh;
    }
    auto* Ink=UMaterialInstanceDynamic::Create(Light,Host);
    if(!Ink){Erase();return false;}
    BandColor=Ink;
    Band=SkyTithe::BandMesh(Host,Ink,F.Paints[7]);
    Sweep=SkyTithe::BandMesh(Host,Ink,F.Paints[7]);
    return true;
}

void FSkyTithe::Pose(AField& F,float Dt)
{
    using namespace SkyTithe;
    const auto S=Run.Stage;
    const double T=Run.Age;
    const double Motion=F.Tune[6]>.5f?1.:.33;
    const double Flash=Unit(F.OutputCab.Applied.Flash*.01);
    const double Spool=S==EStage::Lower?Ease(Run.Since/.61):1.;
    const double Exit=Run.Terminal()?Ease((Run.Since-.82)/.68):0.;
    const double EndScale=1.-.999*Exit;
    if(S==EStage::Drift)Along=Glide(T);
    else if(S==EStage::Lower)Along=Dock+(1.-Dock)*Spool;
    else if(S==EStage::Bid)Along=1.;
    else if(S==EStage::Fly){
        Along=Flyway(Dock,Run.Last(),Run.Since);
    }
    else if(S==EStage::Tell||S==EStage::Coast){
        // Acquire smoothly, then keep drifting during the shot window.
        const double Target=1.+.56*std::sin(1.03*Run.Clock);
        Along+=(Target-Along)*(1.-std::exp(-3.1*Dt));
    }
    At=Lane.Point(Along)+FVector(0,0,Lane.Level+Motion*10.*std::sin(T*2.08));
    const FVector Delta=F.GetActorLocation()-At;
    if(Delta.SizeSquared2D()>180.*180.){
        const double Yaw=Delta.Rotation().Yaw;
        Heading=Dt>0.?FMath::FixedTurn(Heading,Yaw,150.*Dt):Yaw;
    }
    const FQuat Face=FRotator(0,Heading,0).Quaternion();
    auto Fly=[&](int I,FVector P,FQuat Q){
        if(auto* Piece=Parts[I].Get())Piece->SetRelativeTransform(FTransform(Face*Q,At+Face.RotateVector(P*EndScale),FVector(EndScale)));
    };
    Fly(0,FVector::ZeroVector,FQuat::Identity);
    Fly(1,{-33,0,32},FRotator(0,143.*T*Motion,0).Quaternion());
    Fly(2,{-72,0,0},FRotator(0,10.5*Motion*std::sin(T*2.65+.49),0).Quaternion());
    Core=At+Face.RotateVector(FVector(74,0,-7));
    for(int I=0;I<2;++I){
        const int Side=I?-1:1;
        const FVector Hinge(-7,Side*36.,0);
        const FQuat Roll=FRotator(0,0,-Side*Motion*9.*std::sin(T*2.65)).Quaternion();
        const FVector Pivot=Hinge+Roll.RotateVector(FVector(37,Side*69.,6));
        Fly(3+I,Hinge,Roll);Fly(5+I,Pivot,Roll);
        const FVector Signal=At+Face.RotateVector(Pivot+FVector(I?25.:16.,0,0));
        if(I)Right=Signal;else Left=Signal;
    }
    const double Ground=S==EStage::Drift?0.:S==EStage::Lower?Ease((Run.Since-.61)/.64):1.;
    const double Scale=(.51+.49*Ground)*EndScale;
    const FVector Keel=At+Face.RotateVector(FVector(-7,0,-32));
    const FVector From=Keel-FVector(0,0,79*.51);
    Box=From+(Lane.B-From)*Ground;
    const double Pop=S==EStage::Paid?Ease(Run.Since/.27):0.;
    const FQuat Chest=FRotator(0,Heading+FMath::FindDeltaAngleDegrees(Heading,180.)*Ground,0).Quaternion();
    if(auto* Lid=Parts[7].Get())Lid->SetRelativeTransform(FTransform(Chest,Box,FVector(Scale)));
    if(auto* Lid=Parts[8].Get())Lid->SetRelativeTransform(FTransform(Chest*FRotator(0,Pop*45.,0).Quaternion(),Box+FVector(0,0,(49.+Pop*34.)*Scale),FVector(Scale)));
    auto Glow=[&](int I,FLinearColor Color,double Brightness){
        if(auto* MID=Lamps[I].Get())MID->SetVectorParameterValue(TEXT("Color"),
            Color*float(Brightness*(.54+.46*Flash)));
    };
    const bool Duel=S==EStage::Tell||S==EStage::Coast;
    const double Wake=.11*Flash*std::sin(T*3.);
    Glow(0,Ice,S==EStage::Drift?1.41+Wake:.18);
    Glow(5,Ice,S==EStage::Bid||S==EStage::Fly?.94+Wake:Duel&&Run.Wins&&S==EStage::Tell?1.75:.095);
    Glow(6,Copper,S==EStage::Bid?1.+Wake:Duel&&!Run.Wins&&S==EStage::Tell?1.76:.095);
    Glow(7,Mint,Run.Engaged()||S==EStage::Paid?.94:.12);
    Glow(8,Mint,S==EStage::Paid?1.71:.48);
    Telegraph(F);
}

void FSkyTithe::Telegraph(AField& F)
{
    using namespace SkyTithe;
    if(!Band.IsValid()||!Sweep.IsValid()||!BandColor.IsValid())return;
    const bool Danger=Run.Stage==EStage::Tell;
    const bool Racing=Run.Stage==EStage::Fly;
    const bool Lowering=Run.Stage==EStage::Lower;
    const bool Mark=Danger||Racing||Run.Stage==EStage::Bid;
    const FVector Pad=Danger?Pulse:Racing?Goal():Lane.B;
    Band->SetVisibility(Mark);
    Sweep->SetVisibility(Danger);
    if(Mark){
        const double R=Danger?Radius:Racing?Grab:BaseRange;
        Band->SetRelativeTransform(FTransform(FQuat::Identity,Pad+FVector(0,0,8),FVector(R*.01,R*.01,1.)));
        BandColor->SetVectorParameterValue(TEXT("Color"),(Danger?Copper:Racing?Ice:Mint)*float(.81+.004*F.OutputCab.Applied.Flash));
        if(Danger){
            const double Rim=.01*Radius*(1.-.945*Unit(Run.Since/Charge));
            Sweep->SetRelativeTransform(FTransform(FQuat::Identity,Pad+FVector(0,0,12),FVector(Rim,Rim,1.)));
        }
    }
    if(Run.Age<NextRay)return;
    NextRay=Run.Age+.088;
    if(Lowering&&Run.Since>.60)
        F.TraceLight(At-FVector(0,0,24),Box+FVector(0,0,55),1,1.7f,.11f);
    if(Racing){
        F.TraceLight(Pad+FVector(0,0,10),Pad+FVector(0,0,144),1,2.5,.12f);
        const FVector Root=Pad+FVector(0,0,159);
        for(int S:{-1,1})F.TraceLight(Root,Root+FVector(0,S*34.,42),1,2.6f,.12f);
    }
    const bool Fine=F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>50;
    if(Racing&&Fine&&!LastRibbon.IsNearlyZero()&&FVector::DistSquared(LastRibbon,Left)<180.*180.)
        F.TraceLight(LastRibbon,Left,1,1.42f,.24f);
    LastRibbon=Racing?Left:FVector::ZeroVector;
    if(Danger){
        const FVector Stop=Pad+FVector(0,0,13);
        if(Run.Since<.32)F.TraceLight(Vent(),Stop,2,2.1f,.14f);
        else if(Fine&&Run.Since>Charge-.51){
            const double P=Unit(1.-(Charge-Run.Since)/.51);
            const auto Path=Stop-Vent();
            F.TraceLight(Vent()+Path*Unit(P-.13),Vent()+Path*P,2,3.1f,.12f);
        }
    }
}
