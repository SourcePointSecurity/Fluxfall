#include "CisternWater.h"
#include "CisternPlan.h"
#include "CisternJets.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace CisternWaterArt
{
struct FBuild
{
    TArray<FVector>& V;
    TArray<FVector> N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangent;
    TArray<int32> I;
    const bool Full;
    FLinearColor Ink;
    FBuild(TArray<FVector>& Work,bool Clock,bool Complete):V(Work),Full(Complete),
        Ink(Clock?FLinearColor(.045f,.47f,.5f):FLinearColor(.022f,.201f,.36f))
    {
        V.Reset();
    }
    void Quad(CisternJets::FVertex A,CisternJets::FVertex B,CisternJets::FVertex C,CisternJets::FVertex D)
    {
        const int32 K=V.Num();
        auto Pt=[this](CisternJets::FPoint P){V.Emplace(P.X,P.Y,P.Z);};
        Pt(A.Pos);Pt(B.Pos);Pt(C.Pos);Pt(D.Pos);
        if(!Full)return;
        const auto TangentX=(V[K+1]-V[K]).GetSafeNormal(1.e-8,FVector::RightVector);
        auto Normal=((V[K+1]-V[K])^(V[K+2]-V[K])).GetSafeNormal(1.e-8,FVector::UpVector);
        // Face the gallery and the upper deck. The shader is two-sided.
        const FVector Out=V[K].Size2D()>185.?V[K].GetSafeNormal2D():FVector::ForwardVector;
        const bool Flip=FMath::Abs(Normal.Z)>.74?Normal.Z<0.:(Normal|Out)<0.;
        if(Flip)Normal=-Normal;
        if(Flip)I.Append({K,K+1,K+2,K,K+2,K+3});
        else I.Append({K,K+2,K+1,K,K+3,K+2});
        for(const auto& S:{A,B,C,D})
        {
            const float Weight=float(S.Shade);
            N.Add(Normal);
            Tangent.Emplace(TangentX,Flip);
            Colors.Add(FLinearColor(Ink.R*Weight,Ink.G*Weight,Ink.B*Weight,float(S.White)).ToFColor(false));
            UV.Emplace(S.U,S.V);
        }
    }
    void Upload(UProceduralMeshComponent* M,int32 Section)
    {
        if(Full)M->CreateMeshSection(Section,V,I,N,UV,Colors,Tangent,false);
        else M->UpdateMeshSection(Section,V,{},{},{},{});
    }
};

static void Draw(FCisternWater::FEmitter& E,int32 Index,const FCistern& Plan,double Seconds,int32 Tier)
{
    auto* M=E.Mesh.Get();
    if(!M)return;
    if(!Tier)
    {
        if(E.Tier)M->SetVisibility(false);
        E.Tier=0;
        return;
    }
    const bool Hero=Index==0,Clock=Plan.Region()!=0;
    const double Offset=Plan.Id*.38+Index*.73;
    const bool Build=E.Tier!=Tier;
    if(Build)
    {
        // Keep one unchanging curtain, then animate a second, smaller
        // section. The two moving UV layers do most of the work.
        FBuild Surface(E.Buffer,Clock,true);
        if(Hero)CisternJets::Tower(Surface,Tier,Clock);
        else CisternJets::Wall(Surface,Tier,Offset,Clock);
        Surface.Upload(M,0);
        if(Tier==1&&M->GetNumSections()>1)M->ClearMeshSection(1);
        M->SetVisibility(true);
        E.Tier=Tier;
        E.Last=-100.;
    }
    if(Tier==2&&(Seconds-E.Last>=1./30.-.0004||Build))
    {
        const bool Full=Build||M->GetNumSections()<2;
        FBuild Droplets(E.Buffer,Clock,Full);
        CisternJets::Spray(Droplets,Seconds,Offset,Hero,Clock);
        Droplets.Upload(M,1);
        E.Last=Seconds;
    }
}
static FVector Anchor(int Index,bool Clock)
{
    if(Clock)
    {
        if(!Index)return {82.,0.,240.};
        return Index==3?FVector(176.,0.,79.):FVector(54.,Index==1?256.:-256.,202.);
    }
    if(!Index)return {0.,0.,382.};
    constexpr double Level[]={0.,133.,191.,117.};
    return FVector(267.,0.,Level[Index]).RotateAngleAxis((Index-1)*120.,FVector::UpVector);
}
}

void FCisternWater::Begin(AActor* Owner,const FCistern& Plan)
{
    Reset();
    if(!Owner||!Plan.Present()||Plan.FlowYaw.Num()!=Plan.Fountains.Num())return;
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Torrent.M_Torrent"));
    if(!Surface)Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cistern.M_Cistern"));
    if(!Surface)return;
    for(int32 I=0;I<=Plan.Fountains.Num();++I)
    {
        FEmitter& E=Emitters.AddDefaulted_GetRef();
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetReceivesDecals(false);
        Mesh->SetMobility(EComponentMobility::Movable);
        const auto Center=I==0?Plan.Hero:Plan.Fountains[I-1];
        const double Yaw=I==0?(-Plan.Hero).Rotation().Yaw:double(Plan.FlowYaw[I-1]);
        Mesh->SetRelativeLocationAndRotation(Center,FRotator(0.,Yaw,0.));
        Mesh->SetMaterial(0,Surface);Mesh->SetMaterial(1,Surface);
        Mesh->RegisterComponent();
        E.Mesh=Mesh;
        CisternWaterArt::Draw(E,I,Plan,0.,1);
    }
    for(int I=0;I<4;++I)
    {
        auto* L=NewObject<UPointLightComponent>(Owner);
        L->SetupAttachment(Owner->GetRootComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetRelativeLocation(Plan.Hero+FVector(0,0,490));
        L->SetCastShadows(false);
        L->SetAttenuationRadius(I==0?628.f:385.f);
        L->SetIntensity(0.f);
        L->SetLightColor(Plan.Region()?FLinearColor(1,.71f,.245f):FLinearColor(.11f,.85f,1));
        L->RegisterComponent();
        Lamps[I]=L;
    }
}
void FCisternWater::Step(UWorld* World,const FCistern& Plan,UProceduralMeshComponent* Rotor,float Dt)
{
    if(!World||Emitters.IsEmpty())return;
    Time+=FMath::Max(0.,double(Dt));
    auto* PC=World->GetFirstPlayerController();
    if(!PC||!PC->GetPawn())return;
    const auto Player=PC->GetPawn()->GetActorLocation();
    for(int I=0;I<Emitters.Num();++I)
    {
        auto& E=Emitters[I];
        const auto Focus=I?Plan.Fountains[I-1]:Plan.Hero;
        const double Range=FVector::Dist2D(Player,Focus);
        const int32 Tier=Range<(E.Tier==2?3180.:2750.)?2:Range<(E.Tier?8600.:7800.)?1:0;
        CisternWaterArt::Draw(E,I,Plan,Time,Tier);
    }
    if(Time-LastLight<.04||!Rotor)return;
    LastLight=Time;
    const bool Close=FVector::Dist2D(Player,Plan.Hero)<4780.&&Rotor->IsVisible();
    for(int I=0;I<4;++I)
    {
        auto* L=Lamps[I].Get();
        if(!L)continue;
        if(L->IsVisible()!=Close)L->SetVisibility(Close);
        if(!Close)continue;
        const auto Where=CisternWaterArt::Anchor(I,Plan.Region()!=0);
        L->SetWorldLocation(Rotor->GetComponentTransform().TransformPosition(Where));
        const double Wave=.92+.068*FMath::Cos(Time*2.19+I*1.3)+.035*FMath::Sin(Time*4.2+I);
        L->SetIntensity(float(Wave*(I?7600.:10900.)));
    }
}
void FCisternWater::Reset()
{
    for(auto& E:Emitters)if(auto* M=E.Mesh.Get())M->DestroyComponent();
    Emitters.Reset();
    for(auto& R:Lamps)
    {
        if(auto* L=R.Get())L->DestroyComponent();
        R.Reset();
    }
    Time=0.;LastLight=-100.;
}
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CisternWaterChecks.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCisternSheetCase,"Flux.Cistern.Water",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCisternSheetCase::RunTest(const FString&)
{
    int Faces=0,Poses=0;
    TestTrue(TEXT("Two water regions, close and distant sheets"),CisternJets::Verify(Faces,Poses));
    TestEqual(TEXT("Seams, late clock and ballistic paths"),Poses,14000);
    TestTrue(TEXT("Inspect every sample"),Faces>2000000);
    return true;
}
#endif

