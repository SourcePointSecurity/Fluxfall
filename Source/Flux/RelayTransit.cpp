#include "RelayTransit.h"
#include "AudioFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace RelayTransit
{
namespace Detail
{
template<class T> T* Make(AActor* Owner)
{
    T* C=NewObject<T>(Owner);
    C->SetupAttachment(Owner->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    return C;
}
static void Passive(UPrimitiveComponent* C)
{
    C->SetCanEverAffectNavigation(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCastShadow(false);
}
static FLinearColor Paint(int Id,int Mask)
{
    constexpr uint32 RGB[4][3]={
        {0x9e2741,0xffe4a5,0xff9536},
        {0x0960a4,0xdbfbf4,0x45eaff},
        {0xe96b29,0x172746,0xd7fc67},
        {0xffe6cb,0x17616e,0xffc561}
    };
    const uint32 C=RGB[Id][Mask];
    return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
}
struct FGroup
{
    TArray<FVector> Vertices,Normals;
    void Face(FVector A,FVector B,FVector C)
    {
        const FVector N=((C-A)^(B-A)).GetSafeNormal();
        Vertices.Add(A);Vertices.Add(B);Vertices.Add(C);
        for(int I=0;I<3;++I)Normals.Add(N);
    }
};
using FParts=TMap<FColor,FGroup>;

static const FParts& Import(int Index)
{
    // All three assets are shared by the four lines. No per-lap allocation or disk access.
    static FParts Depot[3];
    auto& Groups=Depot[Index];
    if(!Groups.IsEmpty())return Groups;
    static const TCHAR* Names[]={TEXT("relay_engine.tri"),TEXT("relay_wagon.tri"),TEXT("relay_stop.tri")};
    TArray<FString> Rows,Fields;
    static const TCHAR* Lite[]={TEXT("relay_engine_lo.tri"),TEXT("relay_wagon_lo.tri"),TEXT("relay_stop_lo.tri")};
    static const bool Simple=FParse::Param(FCommandLine::Get(),TEXT("LiteTransit"));
    const FString Base=FPaths::ProjectContentDir()/TEXT("Models");
    FString File=Base/(Simple?Lite[Index]:Names[Index]);
    if(!FPaths::FileExists(File))File=Base/(Simple?Names[Index]:Lite[Index]);
    if(!FFileHelper::LoadFileToStringArray(Rows,*File)||Rows.Num()>12500)
    {
        UE_LOG(LogTemp,Warning,TEXT("Relayfall transit asset unavailable %s"),*File);return Groups;
    }
    for(const FString& Row:Rows)
    {
        Row.ParseIntoArrayWS(Fields);
        if(Fields.Num()!=12)continue;
        const FColor Color(FCString::Atoi(*Fields[0]),FCString::Atoi(*Fields[1]),FCString::Atoi(*Fields[2]));
        auto Point=[&](int J)
        {
            return FVector(FCString::Atod(*Fields[J]),FCString::Atod(*Fields[J+1]),FCString::Atod(*Fields[J+2]));
        };
        Groups.FindOrAdd(Color).Face(Point(3),Point(6),Point(9));
    }
    return Groups;
}

static void Airship(FParts& Parts)
{
    // Tapered, ribbed lifting body with underslung cabin and four slanted suspension struts.
    // Wound outwards for UE's procedural section convention.
    const FColor Ivory(254,0,0),Blue(253,0,0),Light(255,0,0),Steel(43,59,81);
    const auto P=[](double I,double J,double Extra=0.)
    {
        const double U=UE_DOUBLE_PI*I/16.;
        const double V=2.*UE_DOUBLE_PI*J/20.;
        const double R=FMath::Pow(FMath::Max(.000001,FMath::Sin(U)),.68)*(1.-.125*FMath::Cos(U));
        return FVector(1570.*FMath::Cos(U)-132.,(437.*R+Extra)*FMath::Cos(V),1040.+(454.*R+Extra)*FMath::Sin(V));
    };
    auto Quad=[&](FColor C,FVector A,FVector B,FVector D,FVector E)
    {
        auto& G=Parts.FindOrAdd(C);
        G.Face(A,D,B);G.Face(A,E,D);
    };
    // The shell, ribs, lights and stabilizers share one pivot with the gondola.
    // Subdivide the envelope separately from its trim to preserve a smooth silhouette.
    const FColor Gold(231,169,65), Porcelain(221,228,223);
    auto Skin=[&](FColor Shade,double I,double End,double J,double Stop,double Extra)
    {
        const int U=FMath::Max(1,FMath::CeilToInt32(2.*(End-I)));
        const int V=FMath::Max(1,FMath::CeilToInt32(2.*(Stop-J)));
        for(int A=0;A<U;++A)
        for(int B=0;B<V;++B)
        {
            const double S=I+(End-I)*A/U,T=I+(End-I)*(A+1)/U;
            const double L=J+(Stop-J)*B/V,R=J+(Stop-J)*(B+1)/V;
            Quad(Shade,P(S,L,Extra),P(T,L,Extra),P(T,R,Extra),P(S,R,Extra));
        }
    };
    for(int I=0;I<16;++I)
    for(int J=0;J<20;++J)
    {
        const bool Band=I==4||I==12;
        const FColor C=Band||I<2||I>=14||(J>=12&&J<18)?Blue:Ivory;
        Skin(C,I,I+1,J,J+1,0);
    }
    // Long gondola line visible even when the pilot is on the ground.
    // Padded separations between each panel keep the chevron pattern visible in motion.
    for(const double V : {0.,10.})
    {
        Skin(Blue,5.55,11.45,V-1.22,V+1.22,8.);
        Skin(Gold,5.39,11.61,V-1.42,V-1.26,9.);
        Skin(Gold,5.39,11.61,V+1.26,V+1.42,9.);
        for(int K=0;K<9;++K)
        {
            const double X=5.76+K*.618;
            const double W=K==0||K==8?.41:K==1||K==7?.61:.85;
            Skin(K==4?Porcelain:Light,X,X+.449,V-W,V+W,16.);
        }
    }
    for(double I:{1.7,3.91,4.93,12.08,12.92,14.4})
        Skin((I<2.||I>14.)?Light:Gold,I,I+.106,0.,20.,8.);
    for(double J : {2.7,5.,7.3,12.2,14.45,15.55,17.8})
        Skin(Steel,2.,14.,J,J+.11,9.);
    for(int K:{-1,1})for(int Side:{-1,1})
    {
        const FVector A(K*434.,Side*141.,298.),B(K*556.,Side*219.,791.);
        const FQuat R=(B-A).ToOrientationQuat();
        auto Ring=[&](int I){return R.RotateVector(FRotator(0,0,I*60.).RotateVector({0,19,0}));};
        for(int J=0;J<6;++J)Quad(Steel,A+Ring(J),A+Ring(J+1),B+Ring(J+1),B+Ring(J));
    }
    // A pair of swept vertical stabilizers, painted on both sides.
    for(int S:{-1,1})
    {
        const FVector A(-1050,0,1070),B(-1440,0,1070),C(-1810,0,1060+S*465.),D(-1505,0,1060+S*488.);
        Quad(Blue,A,B,C,D);Quad(Blue,D,C,B,A);
    }
}

struct FAssembly
{
    AActor* Owner;
    int32 Id;
    UMaterialInterface* Matte;
    UMaterialInterface* Glow;
    TMap<FColor,UMaterialInstanceDynamic*> MIDs;
    bool OK=true;

    UProceduralMeshComponent* Build(int Kit,const TArray<FTransform>& Copies)
    {
        const auto& Source=Import(Kit);
        FParts Extra;
        if(Id==2&&Kit==0)Airship(Extra);
        auto* Mesh=Make<UProceduralMeshComponent>(Owner);
        Passive(Mesh);
        Mesh->ComponentTags.Add(Kit==2?FName(TEXT("RelayKiosk")):FName(TEXT("RelayCar")));
        int32 Section=0;
        auto Submit=[&](const FParts& Groups)
        {
            for(const auto& Pair:Groups)
            {
                const FColor C=Pair.Key;
                const auto& Part=Pair.Value;
                TArray<FVector> P,N;
                TArray<int32> Indices;
                const int32 Count=Part.Vertices.Num()*Copies.Num();
                P.Reserve(Count);N.Reserve(Count);Indices.Reserve(Count);
                for(const FTransform& T:Copies)
                for(int I=0;I<Part.Vertices.Num();++I)
                {
                    Indices.Add(P.Num());
                    P.Add(T.TransformPosition(Part.Vertices[I]));
                    N.Add(T.TransformVectorNoScale(Part.Normals[I]));
                }
                auto*& M=MIDs.FindOrAdd(C);
                if(!M)
                {
                    M=UMaterialInstanceDynamic::Create(C.R==255?Glow:Matte,Owner);
                    const FLinearColor Color=C.R==254?Paint(Id,0):C.R==253?Paint(Id,1):
                        C.R==255?Paint(Id,2)*2.45f:FLinearColor::FromSRGBColor(C);
                    M->SetVectorParameterValue(TEXT("Color"),Color);
                }
                Mesh->CreateMeshSection(Section,P,Indices,N,TArray<FVector2D>{},{},{},false);
                Mesh->SetMaterial(Section++,M);
            }
        };
        OK&=!Source.IsEmpty();
        Submit(Source);Submit(Extra);
        Mesh->RegisterComponent();
        return Mesh;
    }
};
static UInstancedStaticMeshComponent* Strips(AActor* Owner,UStaticMesh* Cube,UMaterialInstanceDynamic* M,FVector Base)
{
    auto* C=Make<UInstancedStaticMeshComponent>(Owner);
    Passive(C);C->SetStaticMesh(Cube);C->SetMaterial(0,M);
    C->SetRelativeLocation(Base);
    C->RegisterComponent();return C;
}
static void Circle(AActor* Owner,int I,FStop& Stop,UStaticMesh* Cube,UMaterialInterface* Glow)
{
    const FVector O=FLine::Station(I);
    auto* M=UMaterialInstanceDynamic::Create(Glow,Owner);
    Stop.Color=M;
    auto* Ring=Strips(Owner,Cube,M,O);
    auto* Wake=Strips(Owner,Cube,M,O);
    TArray<FTransform> Solid,Rays;
    for(int K=0;K<36;++K)
    {
        const FRotator R(0,K*10.,0);
        Solid.Emplace(R,R.RotateVector({Radius,0,3}),FVector(.123,.62,.036));
        if(K%3==0)
        {
            Solid.Emplace(R,R.RotateVector({Radius+38.,0,3.8}),FVector(.48,.11,.045));
            Rays.Emplace(R,R.RotateVector({Radius-4.,0,34}),FVector(.042,.067,.62));
            Rays.Emplace(R,R.RotateVector({Radius,0,213}),FVector(.06,.46,.036));
        }
    }
    Ring->AddInstances(Solid,false,false,false);
    Wake->AddInstances(Rays,false,false,false);
    Wake->SetVisibility(false);
    Stop.Wake=Wake;
    // Directional label behind each pad looks back toward the insertion route.
    auto* Label=Make<UTextRenderComponent>(Owner);
    Passive(Label);
    Label->SetRelativeLocation(O+FVector(I?-661.:661.,0,383));
    Label->SetRelativeRotation(FRotator(0,I?0:180,0));
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetVerticalAlignment(EVRTA_TextCenter);
    Label->SetWorldSize(55);
    Label->SetTextRenderColor(FColor(199,255,240));
    Label->RegisterComponent();
    Stop.Label=Label;
    auto* Lamp=Make<UPointLightComponent>(Owner);
    Lamp->SetRelativeLocation(O+FVector(0,0,369));
    Lamp->SetCastShadows(false);Lamp->SetSourceRadius(71.f);
    Lamp->SetMaxDrawDistance(5180.f);Lamp->SetSpecularScale(.32f);
    Lamp->SetAttenuationRadius(990);Lamp->SetIntensity(0);Lamp->RegisterComponent();
    Stop.Glow=Lamp;
}
}
void FTraffic::Build(AActor* Owner,FLine In)
{
    if(!Owner||!In.Present())return;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Matte=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(!Cube||!Matte||!Glow)return;
    Route=In;
    Detail::FAssembly Builder{Owner,Route.Id,Matte,Glow,{},true};
    CarCount=Route.Id==2?1:Route.Id==0?3:2;
    const TArray<FTransform> Local{FTransform::Identity};
    for(int I=0;I<CarCount;++I)Cars[I]=Builder.Build(I?1:0,Local);
    // A single local pool of light rides just below the nose and sweeps
    // along the loading decks. The engine chassis owns its transform.
    auto* Runner=NewObject<UPointLightComponent>(Owner);
    Runner->SetMobility(EComponentMobility::Movable);
    Runner->SetupAttachment(Cars[0].Get());
    Runner->SetRelativeLocation(FVector(494,0,-61));
    Runner->SetCastShadows(false);Runner->SetLightColor(Detail::Paint(Route.Id,2));
    Runner->SetSourceRadius(135.f);Runner->SetSoftSourceRadius(191.f);Runner->SetSpecularScale(.21f);
    Runner->SetAttenuationRadius(Route.Id==3?2390.f:1720.f);
    Runner->SetMaxDrawDistance(6330.f);Runner->SetIntensity(Route.Id==3?41600.f:27000.f);
    Runner->RegisterComponent();

    auto* Fabric=UMaterialInstanceDynamic::Create(Matte,Owner);
    Fabric->SetVectorParameterValue(TEXT("Color"),Detail::Paint(Route.Id,1));
    TArray<FTransform> Kiosks;
    for(int I=0;I<2;++I)
    {
        Detail::Circle(Owner,I,Stops[I],Cube,Glow);
        const FVector O=FLine::Station(I);
        auto* Flags=Detail::Strips(Owner,Cube,Fabric,O);
        for(int J=0;J<12;++J)Flags->AddInstance(FTransform::Identity);
        Stops[I].Streamers=Flags;
        for(int S:{-1,1})Kiosks.Emplace(FRotator(0,I?0:180,0),O+FVector(I?-665.:665.,S*547.,11));
    }
    Builder.Build(2,Kiosks);
    Loaded=Builder.OK;
    Advance(Owner->GetWorld(),0.);
}
void FTraffic::Advance(UWorld* World,double Dt)
{
    if(!Route.Present())return;
    const double Before=Elapsed;
    Elapsed+=Dt;
    for(int I=0;I<CarCount;++I)
        if(auto* Car=Cars[I].Get())Car->SetWorldTransform(Route.Car(Elapsed,I));
    for(int I=0;I<2;++I)
    {
        auto& Stop=Stops[I];
        const FVector O=FLine::Station(I);
        const double T=Route.Phase(Elapsed,I),Prior=Route.Phase(Before,I);
        const bool Active=T<Duration,Incoming=T>=Route.Period()-Warning;
        auto Cue=[&](int Sound,float Gain)
        {
            FluxWorldSound(World,Sound,O+FVector(0,0,Sound==65?600.:196.),Gain,Sound==65?7750.f:5120.f);
        };
        if(T<Prior)Cue(65,.68f);
        else if(Prior<Duration&&T>=Duration)Cue(67,.47f);
        else if(Incoming&&Prior<Route.Period()-Warning)Cue(64,.52f);
        // Fabric fixed to four horizontal arms. Each strip pivots around
        // its upper edge. Update one tiny dynamic batch only during the gust.
        const double Ahead=(Incoming?T-Route.Period():T)-Lead;
        const double Gust=FMath::Clamp(1.-FMath::Abs(Ahead-.43)*.61,0.,1.);
        if(Gust>0.||Stop.LastGust!=0.)
        {
            Stop.LastGust=Gust;
            if(auto* Flags=Stop.Streamers.Get())
            {
                int K=0;
                for(int Side:{-1,1})for(int End:{-1,1})for(int J=0;J<3;++J)
                {
                    const double Magnitude=Gust*(55.+11.*FMath::Sin(Ahead*12.+J*.7+End)+8.*FMath::Sin(Ahead*17.+Side));
                    const FRotator Angle(0,0,-Route.Sign*(I?-1.:1.)*(Magnitude+4.));
                    const double H=J==0?134.:J==1?97.:69.;
                    const FVector Hinge(Side*(565.-J*53.),End*748.,646.);
                    const FVector At=Hinge+Angle.RotateVector(FVector(0,0,-H*.5));
                    Flags->UpdateInstanceTransform(K,FTransform(Angle,At,FVector(.39,.043,H*.01)),false,K==11,true);
                    ++K;
                }
            }
        }
        const double Time=Remaining(I);
        const bool Closing=Active&&Time<=.85;
        const bool Spark=Stop.NextPulse>Elapsed+.07;
        const int32 Display=FMath::CeilToInt32(Time);
        const int32 State=Display+(Active?100:Incoming?200:0)+(Closing?400:0)+(Spark?800:0);
        if(Stop.LastLabel!=State)
        {
            Stop.LastLabel=State;
            const FLinearColor Tint=Spark?FLinearColor(2.65f,3.14f,3.44f):Closing?FLinearColor(2.8f,.68f,.09f):
                Active?FLinearColor(.047f,2.28f,1.48f):Incoming?FLinearColor(2.35f,1.11f,.15f):FLinearColor(.19f,.36f,.48f);
            if(auto* M=Stop.Color.Get())M->SetVectorParameterValue(TEXT("Color"),Tint);
            if(auto* Wake=Stop.Wake.Get())Wake->SetVisibility(Active);
            if(auto* Label=Stop.Label.Get())
            {
                const TCHAR* Title=Closing ? TEXT("CLOSING") : Active?TEXT("BOLT SHIELD"):TEXT("SHIELD IN");
                Label->SetText(FText::FromString(FString::Printf(TEXT("%s   %02ds"),Title,Display)));
            }
            if(auto* Light=Stop.Glow.Get())
            {
                Light->SetLightColor(Tint);
                Light->SetIntensity(Spark?24400.f:Active?12700.f:Incoming?6200.f:0.f);
            }
        }
        if(Active)
        {
            if(auto* Wake=Stop.Wake.Get())
                Wake->SetRelativeRotation(FRotator(0,T*33.,0));
        }
    }
}
bool FTraffic::Absorb(UWorld* World,FVector Pawn,FVector At)
{
    for(int I=0;I<2;++I)
        if(Open(I)&&Within(Pawn,I))
        {
            auto& Stop=Stops[I];
            ++Stop.Hits;
            if(Elapsed>=Stop.NextPulse)
            {
                Stop.NextPulse=Elapsed+.18;
                FluxWorldSound(World,66,At,.44f,2200.f);
            }
            return true;
        }
    return false;
}
}
