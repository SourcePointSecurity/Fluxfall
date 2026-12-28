#include "MoonVisual.h"
#include "Field.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"

namespace MoonVisual
{
bool Install(FRig& R,int32 K,UProceduralMeshComponent& Mesh,UMaterialInterface* Paint,UMaterialInstanceDynamic* Glow);

void Release(FRig& R)
{
    for(auto& W:R.Part)if(auto* Mesh=W.Get())Mesh->DestroyComponent();
    R=FRig();
}
bool Bind(AField& F,FRig& R,int32 Form)
{
    Release(R);
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicWolves"));
    if(Legacy||Form<0||Form>2)return false;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    auto* Lamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Paint||!Lamp)return false;
    auto* Glow=UMaterialInstanceDynamic::Create(Lamp,&F);
    if(!Glow)return false;
    R.Form=Form;R.Cue=Glow;R.Tier=0;
    for(int32 K=0;K<MoonStride::Count;++K)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(&F);
        R.Part[K]=Mesh;
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetReceivesDecals(false);
        Mesh->ComponentTags.Add(TEXT("MoonSpirit"));
        if(!Install(R,K,*Mesh,Paint,Glow))
        {
            Release(R);return false;
        }
    }
    for(auto& W:R.Part)W->RegisterComponent();
    return true;
}
static void Retier(FRig& R,int32 Tier)
{
    if(Tier==R.Tier)return;
    R.Tier=Tier;
    for(int32 K=0;K<MoonStride::Count;++K)
    {
        auto* M=R.Part[K].Get();if(!M)continue;
        const int32 Start=K==3?2:1;
        if(M->GetNumSections()<=Start)M->SetVisibility(!Tier);
        else for(int32 S=0;S<M->GetNumSections();++S)M->SetMeshSectionVisible(S,(S>=Start)==(Tier==1));
    }
}
bool Pose(AField& F,FRig& R,const FFluxNav& Hunt,FVector At,float Facing,float Motion,
          float Stride,float Dt,FVector Face,bool Close,float Wind,float Lunge,float Age,int32 Index,FVector& Tail)
{
    if(R.Form<0||!R.Part[0].IsValid())return false;
    const double D2=FVector::DistSquared(At,F.GetActorLocation());
    Retier(R,D2>1680.*1680.?1:D2<1410.*1410.?0:R.Tier);
    const FQuat Yaw=FRotator(0,Facing,0).Quaternion();
    auto Point=[&](MoonStride::V V){return At+Yaw.RotateVector(FVector(V.X,V.Y,V.Z));};
    MoonStride::FInputs I;
    I.Form=R.Form;I.Index=Index;I.Age=Age;I.Motion=Motion;I.Stride=Stride;
    I.Wind=Wind;I.Lunge=Lunge;I.Guard=R.Guard;
    I.Aim=Close?float((Face-Point({42,0,78})).Rotation().Pitch):0.f;
    I.Turn=Dt>0&&R.Drive.Started?FMath::FindDeltaAngleDegrees(R.PriorYaw,Facing)/(Dt*460.f):0.f;
    R.PriorYaw=Facing;
    R.Drive.Follow(I,Dt);
    MoonStride::Shape(R.Local,I,R.Drive);
    float Steps[4]{};
    for(int32 L=0;L<4;++L)
    {
        const FVector P=Point(R.Local.Toes[L]);
        // Never stretch a leg between unrelated bridge decks.
        Steps[L]=FMath::Clamp(float(Highline::Floor(Hunt.Spans,P)-At.Z),-21.f,21.f);
    }
    MoonStride::SetLegs(R.Local,Steps);
    Tail=Point(R.Local.Tip);
    for(int32 K=0;K<MoonStride::Count;++K)
    {
        auto* M=R.Part[K].Get();
        if(!M||(R.Tier&&!M->IsVisible()))continue;
        const auto& J=R.Local.J[K];
        M->SetWorldTransform(FTransform(Yaw*FRotator(J.Pitch,J.Yaw,J.Roll).Quaternion(),Point(J.P),FVector(1,1,J.SZ)));
    }
    // Quantize to avoid 180 material invalidations per second for a pack.
    const int32 Level=FMath::RoundToInt(8*MoonStride::Clamp(Wind+.75f*R.Local.Attack+.27f*R.Guard));
    if(Level!=R.Light&&R.Cue.IsValid())
    {
        static const FLinearColor Hue[]={{.09f,.86f,.98f},{1.f,.51f,.12f},{.65f,.29f,1.f}};
        R.Light=Level;
        R.Cue->SetVectorParameterValue(TEXT("Color"),Hue[R.Form]*(1.65f+.31f*Level));
    }
    return true;
}
}
