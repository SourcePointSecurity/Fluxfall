#include "Wildcoast.h"
#include "RailArt.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Scalability.h"

namespace Wildcoast
{
namespace Scenic
{
static FLinearColor Tint(int Kind)
{
    static const FLinearColor Glow[]={{3.2f,.53f,.045f},{.15f,1.46f,2.24f},{.43f,1.48f,1.15f},
        {2.08f,1.14f,.32f},{.85f,1.51f,2.28f},{1.21f,1.56f,.39f}};
    return Glow[Kind];
}
static void Setup(AActor* Owner,UPrimitiveComponent* Part,bool Shadow)
{
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(Shadow);
    Part->SetVisibleInRayTracing(false);
}

// All shallow channels in one component, aligned with the same bank boxes
// used in the lot plans. The wading surface is cosmetic, never a hidden step.
static void Sheet(FStage& Area,bool First)
{
    auto* Mesh=Area.Sheets.Get();
    if(!Mesh)return;
    const auto& Plan=Area.SitesPlan;
    const int R=Plan.Kind();
    const bool Fire=R==Cinder;
    auto& V=Area.Surface;
    V.Reset();
    TArray<FColor> Colors;
    TArray<FVector> Normals;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    TArray<FProcMeshTangent> Tangents;
    const double Now=Area.Crossings.Visual;
    auto Tile=[&](FVector Origin,double Yaw,double Length,double Width,double Height,bool Sea)
    {
        const FRotator Facing(0,Yaw,0);
        const int U=Sea?21:9,W=Sea?7:5;
        const double Ph=Origin.X*.0027+Origin.Y*.0011;
        const int Base=V.Num();
        for(int J=0;J<=W;++J)for(int I=0;I<=U;++I)
        {
            const double A=double(I)/U,B=double(J)/W;
            const double X=Length*(A-.5),Y=Width*(B-.5);
            const double Current=FMath::Sin(Ph+I*.85+J*.92-Now*(Fire?.97:1.74))*.45+
                                 FMath::Cos(I*1.15-J*.73+Now*(Fire?.71:1.92))*.35;
            const double Bank=(J==0||J==W)?1.:0.;
            V.Add(Origin+Facing.RotateVector({X,Y,Height+Current*(Sea?32.:1.26)}));
            if(!First)continue;
            const FLinearColor Ink=R==Island?FLinearColor(.032f,.53f,.49f):FLinearColor(.036f,.265f,.41f);
            FLinearColor Foam=Ink*float(.74+.17*Bank+.22*Current);Foam.A=float(.056+Bank*.51);
            Colors.Add(Foam.ToFColor(false));Normals.Add(FVector::UpVector);
            Tangents.Emplace(Facing.Vector(),false);
            UV.Emplace(X/607.,Y/507.);
            if(I&&J)
            {
                const int C=Base+J*(U+1)+I;
                Indices.Append({C-U-2,C-1,C,C-U-2,C,C-U-1});
            }
        }
    };
    for(const auto& Piece:Plan.Streams)Tile(Piece.At,Piece.Facing,1999.,914.,2.21,false);
    if(!Fire)for(int I=0;I<4;++I)
    {
        const FRotator Turn(0,90.*I,0);
        Tile(Turn.Vector()*21925.,90.*I,22940.,66200.,-68.,true);
    }
    if(First)Mesh->CreateMeshSection(0,V,Indices,Normals,UV,Colors,Tangents,false);
    else Mesh->UpdateMeshSection(0,V,{},{},{},{});
}

static void Upload(UInstancedStaticMeshComponent* Part,const TArray<FTransform>& Buffer)
{
    if(Buffer.IsEmpty())return;
    if(Part->GetInstanceCount()==Buffer.Num())Part->BatchUpdateInstancesTransforms(0,Buffer,false,true,true);
    else
    {
        Part->ClearInstances();
        Part->AddInstances(Buffer,false,false,false);
    }
}

static void PaintRing(FStage& Area,int Node,const FVector& Eye)
{
    auto* Part=Area.Rings[Node].Get();
    if(!Part)return;
    const auto StateNow=State(Node,Area.Time);
    const bool HitNow=StateNow==Surge,Alert=StateNow==Warning;
    const bool Done=Area.Run.PaidAt(Node);
    const int Code=int(StateNow)+int(Done)*3;
    const FVector Home=Area.SitesPlan.Wells[Node];
    const double Motion=Area.Crossings.Visual;
    const double Progress=Alert?1.-Until(Node,Area.Time)/Tell:HitNow?1.-Until(Node,Area.Time)/Hit:0.;
    if(Area.Paint[Node]!=Code)
    {
        const FLinearColor TintNow=HitNow?FLinearColor(3.3f,.092f,.038f):Alert?
            FLinearColor(2.86f,1.44f,.077f):Done?FLinearColor(.3f,.39f,.51f):FLinearColor(.09f,1.38f,2.34f);
        if(Area.Tint[Node].IsValid())Area.Tint[Node]->SetVectorParameterValue(TEXT("Color"),TintNow);
        if(auto* Beam=Area.Sparks[Node].Get())Beam->SetLightColor(TintNow);
        Area.Paint[Node]=Code;
    }
    auto& B=Area.Scratch;
    B.Reset();
    for(int J=0;J<24;++J)
    {
        const FRotator Heading(0,J*15,0);
        B.Emplace(Heading,Heading.RotateVector({Radius,0,6}),FVector(.18,.645,.064));
        const double Gap=Alert?Radius*(1.-Progress*.9):HitNow?67.+221.*Progress:Done?228.:192.+11.*FMath::Sin(Motion*2.);
        const FRotator Spin(0,J*15.+Motion*31.,0);
        const double Z=HitNow?19.+67.*FMath::Abs(FMath::Sin(Motion*3.+J)):7.;
        B.Emplace(Spin,Spin.RotateVector({Gap,0,Z}),FVector(.074,.255,HitNow?.31:.049));
    }
    const FRotator Face(0,(Eye-Home).Rotation().Yaw,0);
    for(int J=0;J<3;++J)
    {
        FVector P(0,(J-Node*.5)*21.,261.+6.*FMath::Sin(Motion*2.+Node));
        FVector Size=J<=Node?FVector(8,10,54):FVector(1,1,1);
        double Tilt=0.;
        if(Alert||HitNow||Done)
        {
            P.Y=0.;Size=FVector(8,12,79);
            if(HitNow){Tilt=J?44.:-44.;if(J==2)Size=FVector(1,1,1);}
            else if(Alert){if(J==1){P.Z-=54.;Size=FVector(11,13,13);}if(J==2)Size=FVector(1,1,1);}
            else {Tilt=90.;if(J!=0)Size=FVector(1,1,1);}
        }
        B.Emplace(FRotator(0,Face.Yaw,Tilt),Face.RotateVector(P),Size/100.);
    }
    Upload(Part,B);
    if(auto* L=Area.Sparks[Node].Get())
    {
        const double Dist=FVector::DistSquared(Eye,Home);
        L->SetIntensity(!Area.Crossings.Budget.Lamp||Dist>4100.*4100.||(!HitNow&&!Alert&&Done)?
            0.f:HitNow?2200.f:Alert?1440.f:680.f);
    }
}

static void Spray(FStage& Stage)
{
    auto* FX=Stage.Spray.Get();
    if(!FX)return;
    auto& Buffer=Stage.Scratch;
    Buffer.Reset();
    const auto& Plan=Stage.SitesPlan;
    const int R=Plan.Kind();
    const double Now=Stage.Crossings.Visual;
    for(const auto& Peak:Plan.Peaks)
    {
        for(int I=0;I<19;++I)
        {
            const double Phase=FMath::Frac(Now*(.29+.027*(I%5))+I*.127+Peak.At.Y*.00018+3.);
            const double RadiusNow=101.+47.*FMath::Sin(I*2.)+Phase*(R==Stadium?313.:83.);
            const FRotator Orbit(0,I*139.+(R==Water?0.:Now*28.),0);
            const double S=FMath::Sin(Phase*3.14159265);
            FVector D(RadiusNow,0,0),Size(6,6,12);
            if(R==Cinder){D.Z=604.+430.*S;Size=FVector(11,9,29);}
            else if(R==Water){D.X=224.+18.*S;D.Z=706.-Phase*Phase*678.;Size=FVector(7,10,86);}
            else if(R==Island){D.X+=123.;D.Z=35.+S*37.;Size=FVector(13,6,7);}
            else if(R==Desert){D.X+=187.;D.Z=61.+390.*Phase;Size=FVector(4,26,5);}
            else if(R==Stadium){D.Z=931.-832.*Phase;Size=FVector(19,7,11);}
            else {D.X+=88.;D.Z=193.+172.*S;Size=FVector(7,5,8);}
            Buffer.Emplace(FRotator(S*31.,Orbit.Yaw,Phase*112.),Peak.At+Orbit.RotateVector(D),Size*((.15+S*.85)/100.));
        }
    }
    if(R==Cinder||R==Water||R==Island)
        for(const auto& Piece:Plan.Streams)for(int I=0;I<11;++I)
        {
            const double T=FMath::Frac(I*.119+Now*(R==Cinder?.17:.29));
            const double Y=331.*FMath::Sin(I*7.17+Piece.At.Y);
            const FRotator Turn(0,Piece.Facing,0);
            const auto At=Piece.At+Turn.RotateVector({1810.*T-905.,Y,3.82});
            Buffer.Emplace(Turn,At,FVector(.81,.038,.006));
        }
    Upload(FX,Buffer);
}
}

void FStage::Start(AActor* Owner,FPlan&& Plan)
{
    if(!Owner||!Plan.Active()||Plan.Built!=Sites)return;
    SitesPlan=MoveTemp(Plan);
    const int R=SitesPlan.Kind();
    const auto Light=Scenic::Tint(R);
    const TCHAR* Kits[]={TEXT("lava"),TEXT("tide"),TEXT("island"),TEXT("dune"),TEXT("team"),TEXT("hill")};
    const FString Stem=FString::Printf(TEXT("wildcoast_%s_"),Kits[R]);
    auto Group=[&](const TCHAR* Key,const TArray<FMount>& Mounts,int Limit,bool Distant)
    {
        for(int Base=0;Base<Mounts.Num();Base+=Limit)
        {
            TArray<FTransform> Instances;
            for(int I=Base;I<FMath::Min(Base+Limit,Mounts.Num());++I)
            {
                const auto& M=Mounts[I];
                Instances.Emplace(FRotator(0,M.Facing,0),M.At,FVector(M.Scale));
            }
            auto* Part=NewObject<UProceduralMeshComponent>(Owner);
            Scenic::Setup(Owner,Part,!Distant);
            if(RailArt::Batch(Part,Stem+Key,Light,Distant?54000.f:26000.f,Instances))
            {
                Part->RegisterComponent();++Parts;
            }
            else Part->DestroyComponent();
        }
    };
    Group(TEXT("landmark"),SitesPlan.Peaks,6,false);
    Group(TEXT("grove"),SitesPlan.Stands,12,false);
    Group(TEXT("coast"),SitesPlan.Shores,14,true);
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Signal)Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Cube||!Signal)return;
    auto Effects=[&](FVector Where,float Range)
    {
        auto* Result=NewObject<UInstancedStaticMeshComponent>(Owner);
        Scenic::Setup(Owner,Result,false);
        Result->SetStaticMesh(Cube);
        Result->SetCullDistance(Range);
        Result->SetRelativeLocation(Where);
        return Result;
    };
    const bool Rich=Scalability::GetQualityLevels().EffectsQuality>=2;
    Crossings.Begin(Owner,SitesPlan.Id,SitesPlan.Fords,SitesPlan.Peaks,Cube,Signal,Rich);
    for(int I=0;I<Sites;++I)
    {
        auto* FX=Effects(SitesPlan.Wells[I],18400.f);
        Tint[I]=UMaterialInstanceDynamic::Create(Signal,Owner);
        if(Tint[I].IsValid())FX->SetMaterial(0,Tint[I].Get());
        FX->RegisterComponent();Rings[I]=FX;
        if(Rich)
        {
            auto* L=NewObject<UPointLightComponent>(Owner);
            L->SetupAttachment(Owner->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
            L->SetRelativeLocation(SitesPlan.Wells[I]+FVector(0,0,141));
            L->SetIntensity(0);L->SetCastShadows(false);L->SetAttenuationRadius(512);
            L->RegisterComponent();Sparks[I]=L;
        }
    }
    if(Rich)
    {
        auto* Part=Effects(FVector::ZeroVector,24100.f);
        auto* Hue=UMaterialInstanceDynamic::Create(Signal,Owner);
        if(Hue){Hue->SetVectorParameterValue(TEXT("Color"),Light*.72f);Part->SetMaterial(0,Hue);}
        Part->RegisterComponent();Spray=Part;
    }
    if(!SitesPlan.Streams.IsEmpty())
    {
        auto* Film=NewObject<UProceduralMeshComponent>(Owner);
        Scenic::Setup(Owner,Film,false);
        UMaterialInterface* SurfaceMat=nullptr;
        if(R!=Cinder)SurfaceMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Torrent.M_Torrent"),nullptr,LOAD_NoWarn);
        if(!SurfaceMat)
        {
            auto* Mat=UMaterialInstanceDynamic::Create(Signal,Owner);
            if(Mat)Mat->SetVectorParameterValue(TEXT("Color"),Light*.51f);
            SurfaceMat=Mat;
        }
        Film->SetMaterial(0,SurfaceMat);
        Sheets=Film;Scenic::Sheet(*this,true);
        Film->RegisterComponent();
    }
    Tick(Owner->GetWorld(),0);
}

void FStage::Tick(UWorld* World,float Dt)
{
    const bool Spraying=Crossings.AllowSpray();
    Crossings.Tick(World,Dt);
    if(Spray.IsValid()&&Spray->IsVisible()!=Crossings.AllowSpray())
        Spray->SetVisibility(Crossings.AllowSpray());
    if(Spraying!=Crossings.AllowSpray())NextFX=Visual;
    Visual+=Dt;
    if(Visual<NextFX)return;
    const bool Rich=Spray.IsValid();
    NextFX=Visual+(Rich?.037:.069);
    const auto* PC=World?World->GetFirstPlayerController():nullptr;
    const FVector Eye=PC&&PC->GetPawn()?PC->GetPawn()->GetActorLocation():FVector::ZeroVector;
    for(int I=0;I<Sites;++I)Scenic::PaintRing(*this,I,Eye);
    if(Rich&&Crossings.AllowSpray())Scenic::Spray(*this);
    if(Rich&&Crossings.Budget.Animate)Scenic::Sheet(*this,false);
}
}

