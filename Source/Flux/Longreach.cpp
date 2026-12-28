#include "Longreach.h"
#include "Components/PointLightComponent.h"
#include "Field.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace Longreach
{
namespace Shop
{
struct FStrip
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Order;
    void Add(FVector A,FVector B,FVector C)
    {
        const FVector V=((C-A)^(B-A)).GetSafeNormal();
        Order.Add(P.Add(A)); Order.Add(P.Add(B)); Order.Add(P.Add(C));
        N.Add(V); N.Add(V); N.Add(V);
        const FVector Normal=V.GetAbs();
        for(FVector Point:{A,B,C})
            UV.Add((Normal.Z>=FMath::Max(Normal.X,Normal.Y)?FVector2D(Point.X,Point.Y):
                Normal.X>Normal.Y?FVector2D(Point.Y,Point.Z):FVector2D(Point.X,Point.Z))*.025);
    }
};

template <typename T>
T* Part(AActor* Owner)
{
    T* Mesh=NewObject<T>(Owner);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    return Mesh;
}

// Bake repeated placements into one set of swatches. Each sector loads its
// own theme, retaining no text or geometry cache for any previous level.
struct FBench
{
    FStation& Gear;
    AActor* Owner;
    UMaterialInterface* Lit;
    UMaterialInterface* Signal;
    TMap<FColor,UMaterialInstanceDynamic*> Paint;

    UMaterialInstanceDynamic* Color(FColor Original)
    {
        if(auto** Cached=Paint.Find(Original))return *Cached;
        UMaterialInstanceDynamic* M=UMaterialInstanceDynamic::Create(Original.R==255?Signal:Lit,Owner);
        const FColor Light[]={{104,245,239},{255,209,122},{255,196,84}};
        const FColor Winter[]={{84,225,255},{128,255,188},{255,148,68},{255,211,122}};
        const FColor Value=Original==FColor(255,250,255)?(Gear.Polar?Winter:Light)[Gear.Plan.Family()]:Original;
        M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Value));
        Paint.Add(Original,M);
        return M;
    }

    UProceduralMeshComponent* Build(FString Name,const TArray<FPort>& At)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
        TArray<FString> Rows,Values;
        if(At.IsEmpty()||!FFileHelper::LoadFileToStringArray(Rows,*File)||Rows.Num()>10000)
        {
            UE_LOG(LogTemp,Warning,TEXT("Longreach mesh unavailable %s"),*File);
            return nullptr;
        }
        const FVector Pivot=At.Num()==1?At[0].At:FVector::ZeroVector;
        TArray<FTransform> Frames;
        for(auto& Item:At)Frames.Add(FTransform(FRotator(0,Item.Yaw,0),Item.At-Pivot));
        TMap<FColor,FStrip> Strips;
        for(const FString& Row:Rows)
        {
            Row.ParseIntoArrayWS(Values);
            if(Values.Num()!=12)continue;
            const FColor C(FCString::Atoi(*Values[0]),FCString::Atoi(*Values[1]),FCString::Atoi(*Values[2]));
            auto Read=[&](int I)
            {
                return FVector(FCString::Atod(*Values[I]),FCString::Atod(*Values[I+1]),FCString::Atod(*Values[I+2]));
            };
            const FVector A=Read(3),B=Read(6),D=Read(9);
            auto& Set=Strips.FindOrAdd(C);
            for(auto& T:Frames)Set.Add(T.TransformPosition(A),T.TransformPosition(B),T.TransformPosition(D));
        }
        if(Strips.IsEmpty())return nullptr;
        UProceduralMeshComponent* Mesh=Part<UProceduralMeshComponent>(Owner);
        Mesh->SetRelativeLocation(Pivot);
        int32 I=0;
        for(auto& Pair:Strips)
        {
            auto& Set=Pair.Value;
            Mesh->CreateMeshSection(I,Set.P,Set.Order,Set.N,Set.UV,{},{},false);
            Mesh->SetMaterial(I++,Color(Pair.Key));
            Gear.Triangles+=Set.Order.Num()/3;
        }
        Mesh->RegisterComponent();
        Gear.Sections+=I; ++Gear.Shapes;
        return Mesh;
    }
};
}


void FStation::Begin(AActor* Owner,FPlan&& Spec,const TArray<FPort>* Ribs)
{
    Plan=MoveTemp(Spec);
    Polar=Ribs!=nullptr;
    if((Polar?(Plan.Id<0||Plan.Id>=16):!Plan.Present())||Plan.Near.Num()!=1||Plan.Far.Num()!=1||Plan.Lanes.Num()!=2||Plan.Consoles.Num()!=2)return;
    // Read the moving hardware and both cross streets under the high roof.
    // Lamp placement comes from the drive and ceiling lamps. No layout RNG.
    if(!Polar&&!FParse::Param(FCommandLine::Get(),TEXT("NoWorksLight")))
    {
        const int32 Family=Plan.Family();
        const FRotator Bay(0,Plan.Far[0].Yaw+(Family==1?0.:90.),0);
        const FVector Center=Plan.Far[0].At-Bay.RotateVector({0,800,157});
        const double Roof=1208.+47.*Family+32.*(Plan.Id%4);
        constexpr float Gains[]={1.16f,1.05f,.88f};
        const FLinearColor Colors[]={{.17f,.95f,.78f},{1.f,.42f,.13f},{1.f,.57f,.19f}};
        const FLinearColor Key[]={{.88f,.94f,1.f},{.47f,.84f,1.f},{.72f,.78f,1.f}};
        for(int32 S:{-1,0,1})
        {
            auto* Light=NewObject<UPointLightComponent>(Owner);
            Light->SetupAttachment(Owner->GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->ComponentTags.Add(TEXT("WorksLamp"));
            const FVector Local=S?FVector(S*797.,294.,621.):FVector(0,-434.,Roof-299.);
            Light->SetRelativeLocation(Center+Bay.RotateVector(Local));
            Light->SetLightColor(S?Colors[Family]:Key[Family]);
            Light->SetSourceRadius(S?83.f:124.f);
            Light->SetSoftSourceRadius(S?130.f:181.f);
            Light->SetSpecularScale(S?.25f:.42f);
            Light->SetAttenuationRadius(S?1420.f:2040.f);
            Light->SetMaxDrawDistance(5810.f);
            Light->SetIntensity((S?38700.f:68700.f)*Gains[Family]);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
        }
    }
    Loop.Begin(Owner,(Polar?185:133)+Plan.Family(),Plan.Near[0].At,.32f,5100.f);
    auto* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cladding.M_Cladding"));
    auto* Emissive=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Lit||!Emissive||!Cube)return;
    Shop::FBench Bench{*this,Owner,Lit,Emissive,{}};
    const TCHAR* Families[]={TEXT("canopy"),TEXT("driver"),TEXT("summit")};
    const TCHAR* Arctic[]={TEXT("floe"),TEXT("aurora"),TEXT("rift"),TEXT("kites")};
    const FString Name=FString(Polar?TEXT("white_"):TEXT("long_"))+
        (Polar?Arctic:Families)[Plan.Family()]+TEXT("_");
    if(Ribs)Bench.Build(TEXT("white_rib"),*Ribs);
    Bench.Build(Name+TEXT("portal"),Plan.Doors);
    Bench.Build(Name+TEXT("facade"),Plan.Facades);
    Bench.Build(Name+FString::Printf(TEXT("story%d"),Plan.Id%4),Plan.Story);
    // Two silhouettes and one detailed rig shared by the nearest station.
    // Pose the same pivot and phase across swaps to avoid a moving seam.
    for(int K=0;K<3;++K)
    {
        const auto& Port=K==1?Plan.Far[0]:Plan.Near[0];
        const TCHAR* Suffix=K==2?TEXT(""):TEXT("_lo");
        Base[K]=Bench.Build(Name+TEXT("base")+Suffix,{{Port.At,0.}});
        Rotor[K]=Bench.Build(Name+TEXT("rotor")+Suffix,{{Port.At+FVector(0,0,470),0.}});
        if(Base[K].IsValid())Base[K]->SetRelativeRotation(FRotator(0,Port.Yaw,0));
        if(Rotor[K].IsValid())Rotor[K]->SetRelativeRotation(FRotator(0,Port.Yaw,0));
    }
    if(Base[2].IsValid())Base[2]->SetVisibility(false);
    if(Rotor[2].IsValid())Rotor[2]->SetVisibility(false);
    for(int K=0;K<2;++K)
    {
        // Separate cue MIDs so cooling one jet never changes its partner.
        Bench.Paint.Remove(FColor(255,184,74));
        Bench.Build(Name+TEXT("console"),{Plan.Consoles[K]});
        Signal[K]=Bench.Color(FColor(255,184,74));
        auto* Marks=Shop::Part<UInstancedStaticMeshComponent>(Owner);
        Marks->SetStaticMesh(Cube);
        Marks->SetMaterial(0,Signal[K].Get());
        Marks->SetCullDistances(3670,5080);
        Gust[K]=Marks;
    }
    if(Polar)Armed=0;
    Viewer(FVector::ZeroVector);
    Animate();
    for(auto& Part:Gust)if(Part.IsValid())Part->RegisterComponent();
}
void FStation::Viewer(FVector Eye)
{
    if(!Base[2].IsValid()||!Rotor[2].IsValid())return;
    const double A=FVector::Dist(Eye,Plan.Near[0].At),B=FVector::Dist(Eye,Plan.Far[0].At);
    int Pick=A<=B?0:1;
    if(Focus>=0&&FMath::Abs(A-B)<375.)Pick=Focus;
    if((Pick==0?A:B)>(Focus<0?3790.:4320.))Pick=-1;
    if(Focus==Pick)return;
    Focus=Pick;
    if(Focus>=0)
    {
        const auto& Port=Focus?Plan.Far[0]:Plan.Near[0];
        Base[2]->SetRelativeLocationAndRotation(Port.At,FRotator(0,Port.Yaw,0));
        Rotor[2]->SetRelativeLocationAndRotation(Port.At+FVector(0,0,470),FRotator(0,Port.Yaw+Spin,0));
    }
    for(int K=0;K<3;++K)
    {
        const bool Show=K==2?Focus>=0:K!=Focus;
        if(Base[K].IsValid())Base[K]->SetVisibility(Show);
        if(Rotor[K].IsValid())
        {
            if(Show&&K!=2)
            {
                const auto& Port=K==1?Plan.Far[0]:Plan.Near[0];
                Rotor[K]->SetRelativeRotation(FRotator(0,Port.Yaw+Spin,0));
            }
            Rotor[K]->SetVisibility(Show);
        }
    }
}
void FStation::Animate()
{
    if(Polar){PolarMarks();return;}
    for(int I=0;I<2;++I)
    {
        auto* Marks=Gust[I].Get();
        if(!Marks)continue;
        const auto& Lane=Plan.Lanes[I];
        const int Mode=!Online?0:Flying==I?3:Cool[I]>0?0:Armed==I?2:1;
        const double Pulse=.5+.5*FMath::Sin(Seconds*5.8);
        if(Last[I]!=Mode&&Signal[I].IsValid())
        {
            const FLinearColor Tint[]={{.108f,.14f,.19f},{1.98f,.92f,.194f},{.154f,2.27f,1.28f},{.42f,1.96f,3.21f}};
            Signal[I]->SetVectorParameterValue(TEXT("Color"),Tint[Mode]);Last[I]=Mode;
        }
        if(!Online&&Marks->GetInstanceCount())continue;
        Lines.Reset();
        for(int J=0;J<12;++J)
        {
            const double Heading=J*30.+Seconds*29.;
            const auto Offset=FRotator(0,Heading,0).RotateVector({202.+5.*Pulse,0.,0.});
            Lines.Emplace(FRotator(0,Heading+90.,0),Lane.Start+Offset+FVector(0,0,6.8),FVector(.56,.077,.021));
        }
        for(int K=0;K<9;++K)
        for(int S:{-1,1})
        {
            const double T=K/9.+Seconds*(Mode==3?.79:Mode==2?.37:.16);
            const double U=T-FMath::FloorToDouble(T);
            const double X=260.+U*2720.;
            const double Lift=Mode==3?139.:Mode==2?31.:0.;
            Lines.Emplace(FRotator(0,Lane.Yaw+34.*S,0),Lane.At(X,S*66.,5.4),FVector(.101,1.04,.017));
            Lines.Emplace(FRotator(0,Lane.Yaw,0),Lane.At(X,S*232.,7.+Lift*4.*U*(1.-U)),
                          FVector(Mode==3?1.41:.71,.045,.046));
        }
        if(!Marks->GetInstanceCount())Marks->AddInstances(Lines,false,false,false);
        else Marks->BatchUpdateInstancesTransforms(0,Lines,false,true,true);
    }
}
void FStation::Advance(UWorld* World,float Dt)
{
    Loop.Feed();
    Seconds+=Dt;
    constexpr double Rates[]={8.5,13.,6.};
    constexpr double IceRates[]={5.5,8.,17.,21.};
    Surge=FMath::FInterpTo(Surge,Flying>=0?1.f:0.f,Dt,4.f);
    Spin=FMath::Fmod(Spin+Dt*(Polar?IceRates:Rates)[Plan.Family()]*(1.+4.*Surge),360.);
    for(int I=0;I<3;++I)
    {
        auto* Mesh=Rotor[I].Get();
        if(!Mesh||!Mesh->IsVisible())continue;
        const bool Inside=I==1||(I==2&&Focus==1);
        Mesh->SetRelativeRotation(FRotator(0,Spin+(Inside?Plan.Far[0].Yaw:Plan.Near[0].Yaw),0));
    }
    if(Seconds>=NextFrame)
    {
        Animate();
        NextFrame=Seconds+(Polar?(Armed==2?.049:.078):(Flying>=0?.032:Armed>=0?.05:.083));
    }
}
void FStation::Stop(){Loop.Voice.Reset();}
}

