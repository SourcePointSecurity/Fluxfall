#include "Spillway.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FSpillway::Erase()
{
    if(Owner.IsValid())Owner->Destroy();
    Owner.Reset();
    for(auto& M:Part)M.Reset();
    for(auto& L:Lamp)L.Reset();
    Run.Stage=Sliprace::EStage::Absent;
    Visible=Looking=OnGrate=false;
}
bool FSpillway::Bind(AField& F)
{
    auto* Host=F.GetWorld()->SpawnActor<AActor>();
    if(!Host)return false;
    Owner=Host;
    Host->SetActorEnableCollision(false);
    auto* Base=NewObject<USceneComponent>(Host);
    Base->SetMobility(EComponentMobility::Movable);
    Host->SetRootComponent(Base);
    Base->RegisterComponent();
    Host->Tags.Add(TEXT("Sliprace"));
    static const TCHAR* const Meshes[]={
        TEXT("sliprace_sluice"),TEXT("sliprace_rotor"),TEXT("sliprace_grate"),
        TEXT("sliprace_coin"),TEXT("sliprace_coin"),TEXT("sliprace_coin"),
        TEXT("sliprace_tide"),TEXT("sliprace_tide"),TEXT("sliprace_spray"),TEXT("sliprace_spray")};
    for(int I=0;I<10;++I)
    {
        auto* M=NewObject<UProceduralMeshComponent>(Host);
        M->SetupAttachment(Base);
        M->SetMobility(EComponentMobility::Movable);
        M->SetVisibleInRayTracing(false);
        M->SetComponentTickEnabled(false);
        Lamp[I]=RailArt::Load(M,Meshes[I],FLinearColor(.24f,1.7f,1.52f),7700.f,I<2);
        if(!Lamp[I].IsValid()||!M->GetNumSections())
        {
            UE_LOG(LogTemp,Warning,TEXT("Sliprace skipped, missing %s"),Meshes[I]);
            M->DestroyComponent();
            return false;
        }
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        M->SetVisibility(I<6);
        M->RegisterComponent();
        Part[I]=M;
        Tints[I]=-1;
    }
    const auto Facing=(-Track.Along).Rotation();
    auto Place=[&](int Index,FVector At)
    {
        Part[Index]->SetWorldLocationAndRotation(At,Facing);
    };
    const auto Origin=Track.Feet(F.Nav,Track.Length);
    Place(0,Origin);
    Place(2,Track.Grate);
    for(int N=0;N<3;++N)Place(3+N,Origin-Track.Along*9+Track.Across*((N-1)*39.)+FVector(0,0,N==1?182:171));
    Pose(F,0);
    return true;
}

void FSpillway::Pose(AField& F,float Dt)
{
    using namespace Sliprace;
    const bool Playing=Active(),Finish=Run.Stage==EStage::Done;
    if(!Playing&&Dt>0&&FVector::DistSquared(F.GetActorLocation(),Track.Grate)>5900.*5900.)return;
    const bool Motion=F.Tune[6]>.5f;
    const auto Facing=(-Track.Along).Rotation();
    Turn=std::fmod(Turn+Dt*(Motion?1.:.28)*(Playing?(Run.Released?136.:72.+Run.Ready()*64.):14.+(Finish?65.:68.*Run.Charge())),360.);
    const auto Motor=Facing.Quaternion()*FRotator(0,0,Turn).Quaternion();
    if(auto* M=Part[1].Get())M->SetWorldLocationAndRotation(Wheel(F)-Track.Along*28,Motor);

    const int Shade=F.OutputCab.Applied.Flash;
    const float Glow=.45f+.55f*float(Unit(Shade*.01));
    auto Light=[&](int Index,int Color)
    {
        const int Key=Color*256+Shade;
        if(Key==Tints[Index])return;
        const FLinearColor CrestPalette[]={
            {.044f,.079f,.103f},{.07f,1.78f,1.45f},{2.35f,.79f,.081f},
            {1.58f,.22f,1.24f},{.30f,2.13f,.72f},{.43f,.052f,.036f},
            {.28f,.56f,.7f},{1.6f,1.48f,1.1f}};
        if(auto* D=Lamp[Index].Get())
        {
            auto H=CrestPalette[Color]*Glow;
            H.A=1;
            D->SetVectorParameterValue(TEXT("Color"),H);
            Tints[Index]=Key;
        }
    };
    const int Tone=Playing?1+Run.Beat:Finish?4:Run.Stage==EStage::Cool?0:1;
    Light(0,Tone);
    Light(1,Playing&&!Run.Released?7:Tone);
    Light(2,!Playing&&OnGrate?7:Tone);
    for(int K=0;K<3;++K)
    {
        const bool Complete=Finish||Run.Stage==EStage::Cool||Run.Beat>K||(K==Run.Beat&&Run.Judged);
        Light(K+3,Complete?((Run.Bits&(1<<K))?4:5):(K==Run.Beat?Tone:0));
    }

    const bool Wave=Playing&&Run.Released&&Run.Front()>Rear;
    const bool Spray=Wave&&Motion&&Shade>=50;
    for(int I=6;I<10;++I)if(auto* M=Part[I].Get())
    {
        const bool Needed=I<8?Wave:Spray;
        if(M->IsVisible()!=Needed)M->SetVisibility(Needed);
    }
    if(!Wave)return;
    const double X=Run.Front();
    const double Speed=(Run.Length-103.)/Pace(Run.Beat);
    const auto A=Track.Feet(F.Nav,X);
    const auto B=Track.Feet(F.Nav,X-16.);
    const auto Q=(B-A).Rotation().Quaternion();
    for(int I=0;I<2;++I)
    {
        double Low=I?0.:-Half,High=I?Half:0.;
        if(Run.Beat==1)
        {
            const double Center=Run.Right?Hole:-Hole;
            if(I)Low=Center+Window;else High=Center-Window;
        }
        const double Width=(High-Low)/Half;
        const double Height=Run.Beat==1?Head/Lip:1.;
        const auto Base=A+Track.Across*((Low+High)*.5)+FVector(0,0,1);
        Light(I+6,Tone);
        if(auto* M=Part[I+6].Get())M->SetWorldTransform(FTransform(Q,Base,FVector(1.,Width,Height)));
        if(Spray)
        {
            const double Spin=std::fmod(Run.Time*3.4+.5*I,1.);
            const double Lift=4.*Spin*(1.-Spin);
            const auto Pos=Base-Track.Along*(Speed*.028*Spin)+FVector(0,0,33.*Height+Lift*13.);
            Light(I+8,Tone);
            if(auto* M=Part[I+8].Get())M->SetWorldTransform(FTransform(Q,Pos,FVector(1.,Width,.12+Lift)));
        }
    }
}
