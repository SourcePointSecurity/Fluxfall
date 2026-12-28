#include "ProofroomArena.h"
#include "Arena.h"
#include "AudioFX.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace FluxTurbine
{
enum EFinish : int32
{
    Void, Charcoal, Iron, Tiles, Slate, Verdigris, Brass, Enamel, Orange,
    Channel, Glass, Signal, Amber, Ceramic, Aqua, Count
};
constexpr int Circle=32, Solid=64, Fence=128, Thin=256;
const FLinearColor Colors[Count]={
    {.009f,.018f,.027f},{.023f,.034f,.048f},{.094f,.144f,.171f},{.137f,.211f,.215f},
    {.17f,.214f,.247f},{.035f,.27f,.244f},{.54f,.25f,.074f},{.72f,.79f,.713f},{.93f,.309f,.049f},
    {.012f,.12f,.168f},{.16f,.58f,.69f},{.24f,2.48f,2.36f},{3.49f,1.47f,.38f},{2.69f,2.59f,2.14f},{.16f,.87f,1.05f}
};
const FVector Hubs[]={{1790,1306,481},{2575,-1338,489}};
constexpr int NX=54, NY=17;
struct FSurface
{
    TWeakObjectPtr<UProceduralMeshComponent> Skin;
    TArray<FVector> V,N;
    // The bath is below the platform. The actual wave surface is opaque
    // geometry, with two intersecting wave fronts and a stronger rotor wake.
    void Shape(double T)
    {
        int I=0;
        for(int S:{-1,1})for(int Y=0;Y<=NY;++Y)for(int X=0;X<=NX;++X)
        {
            const double A=-905.+X*89.,B=812.+Y*89.;
            const double L=A-(S>0?Hubs[0].X:Hubs[1].X),R=B-1320.;
            const double Dist=FMath::Sqrt(L*L+R*R+400.);
            const double Wake=10./(1.+Dist*.00185);
            const double U=A*.012+B*.021+2.2*T, W=B*.036-A*.014+3.6*T;
            const double Swirl=Dist*.019-T*3.87;
            V[I]={A,S*B,-24.+3.2*FMath::Sin(U)+2.6*FMath::Sin(W)+Wake*FMath::Cos(Swirl)};
            const double D=Wake*.019*FMath::Sin(Swirl)/Dist;
            N[I]=FVector(-.0384*FMath::Cos(U)+.0364*FMath::Cos(W)+L*D,
                S*(-.0672*FMath::Cos(U)-.0936*FMath::Cos(W)+R*D),1.).GetSafeNormal();
            ++I;
        }
    }
    void Start(UProceduralMeshComponent* Mesh,UMaterialInterface* M)
    {
        Skin=Mesh;
        V.SetNum(2*(NX+1)*(NY+1));N.SetNum(V.Num());
        Shape(0.);
        TArray<int32> Tri;
        Tri.Reserve(12*NX*NY);
        for(int Side=0;Side<2;++Side)for(int Y=0;Y<NY;++Y)for(int X=0;X<NX;++X)
        {
            const int A=Side*(NX+1)*(NY+1)+Y*(NX+1)+X, B=A+NX+1;
            if(Side)Tri.Append({A,B,A+1,A+1,B,B+1});
            else Tri.Append({A,A+1,B,A+1,B+1,B});
        }
        Mesh->CreateMeshSection(0,V,Tri,N,TArray<FVector2D>{},{},{},false);
        Mesh->SetMaterial(0,M);
        Mesh->RegisterComponent();
    }
    void Tick(double T)
    {
        if(!Skin.IsValid())return;
        Shape(T);
        Skin->UpdateMeshSection(0,V,N,TArray<FVector2D>{},TArray<FColor>{},TArray<FProcMeshTangent>{});
    }
};
struct FMotion
{
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Wheels[2];
    FFluxRoomLoop Turbine[2];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Froth,Glints;
    TArray<FTransform> Spray,Streak;
    FSurface Basin;
    double Time=0,Last=-1.;
    void Particles()
    {
        for(int I=0;I<Spray.Num();++I)
        {
            // Droplets thrown tangentially by the lower buckets. The same
            // fixed pool wraps at the waterline, independent of gameplay RNG.
            const FVector& Hub=Hubs[I&1];
            const bool Rear=I%5==1;
            const double Phase=FMath::Fmod(Time*(1.28+.055*(I%6))+.618034*I,1.);
            const double Life=4.*Phase*(1.-Phase);
            const double Spread=FMath::Sin(7.51*I);
            const double DX=(Rear?-1.:1.)*(342.+137.*Phase+26.*Spread);
            const FVector P=Hub+FVector(DX,(I%13-6)*21.+Phase*Spread*92.,
                -Hub.Z-24.+Life*(38.+(Rear?17.:97.)*(.5+.5*FMath::Cos(I*3.47))));
            const double K=.017+Life*(.014+.012*(I%4));
            Spray[I]=FTransform(FRotator((1.-Phase*2.)*72.,Rear?180.:0.,0.),P,FVector(K*3.8,K,K));
        }
        for(int I=0;I<Streak.Num();++I)
        {
            const double U=FMath::Fmod(.061*Time+.754877*I,1.);
            const double X=-504.+U*4020.;
            const double Y=((I&1)?-1.:1.)*(881.+(I%29)*44.+21.*FMath::Sin(Time+I));
            const double A=X*.012+FMath::Abs(Y)*.021+2.2*Time;
            const double Width=FMath::Max(.02,FMath::Sin(U*PI)*(.55+.41*FMath::Sin(I*2.13+Time)));
            Streak[I]=FTransform(FRotator(0,7*FMath::Cos(I+Time),0),
                FVector(X,Y,-18.+3.2*FMath::Sin(A)),FVector(Width,.024,.013));
        }
    }
    void Step(float Dt)
    {
        Time+=Dt;
        if(Wheels[0].IsValid())Wheels[0]->SetRelativeRotation(FRotator(Time*26.,0,0));
        if(Wheels[1].IsValid())Wheels[1]->SetRelativeRotation(FRotator(-Time*23.,180.,0));
        if(Time-Last<1./24.)return;
        Last=Time;
        Basin.Tick(Time);Particles();
        if(Froth.IsValid())Froth->BatchUpdateInstancesTransforms(0,Spray,false,true,true);
        if(Glints.IsValid())Glints->BatchUpdateInstancesTransforms(0,Streak,false,true,true);
    }
};
static TMap<TWeakObjectPtr<UWorld>,FMotion> Active;

struct FHall
{
    AActor* Root;
    FMotion& Motion;
    TMap<int,TArray<FTransform>> Batches;
    UMaterialInterface* Coating[Count]={};
    UMaterialInterface* Standard=nullptr;
    UMaterialInterface* Luminous=nullptr;
    UStaticMesh* Cube=nullptr;
    UStaticMesh* Tube=nullptr;
    FHall(AActor* In,FMotion& State):Root(In),Motion(State)
    {
        Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Standard=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        Luminous=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
        auto* Clad=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cladding.M_Cladding"));
        if(!Luminous)Luminous=Standard;
        for(int I=0;I<Count;++I)
        {
            auto* Base=I>=Signal?Luminous:(I==Channel || !Clad)?Standard:Clad;
            if(!Base)continue;
            auto* Instance=UMaterialInstanceDynamic::Create(Base,Root);
            Instance->SetVectorParameterValue(TEXT("Color"),Colors[I]);
            Coating[I]=Instance;
        }
    }
    template<typename T> T* Part()
    {
        auto* P=NewObject<T>(Root);
        P->SetMobility(EComponentMobility::Movable);
        P->SetupAttachment(Root->GetRootComponent());
        return P;
    }
    UProceduralMeshComponent* Visual()
    {
        auto* P=Part<UProceduralMeshComponent>();
        P->SetCanEverAffectNavigation(false);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetCastShadow(false);
        return P;
    }
    void Box(FVector Center,FVector Size,int Style,FRotator Rotation=FRotator::ZeroRotator)
    {
        Batches.FindOrAdd(Style).Emplace(Rotation,Center,Size*.01);
    }
    void Brace(FVector A,FVector B,double Width,int Style)
    {
        const FVector D=B-A;
        Box((A+B)*.5,{D.Size()+2.,Width,Width},Style,D.Rotation());
    }
    void Letter(FVector P,double Yaw,float Size,const FString& Text)
    {
        auto* M=Part<UTextRenderComponent>();
        M->SetRelativeLocation(P);M->SetRelativeRotation(FRotator(0,Yaw,0));
        M->SetHorizontalAlignment(EHTA_Center);
        M->SetVerticalAlignment(EVRTA_TextCenter);
        M->SetWorldSize(Size);M->SetCastShadow(false);M->SetText(FText::FromString(Text));
        M->RegisterComponent();
    }
    UInstancedStaticMeshComponent* Objects(int Style,const TArray<FTransform>& Items)
    {
        auto* M=Part<UInstancedStaticMeshComponent>();
        M->SetCanEverAffectNavigation(false);
        M->SetStaticMesh((Style&Circle) && Tube ? Tube:Cube);
        M->SetGenerateOverlapEvents(false);
        M->SetCollisionProfileName((Style&Solid)?FName(TEXT("BlockAll")):FName(TEXT("NoCollision")));
        if(Style&Fence)
        {
            M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            M->SetCollisionResponseToAllChannels(ECR_Ignore);
            M->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            M->SetHiddenInGame(true);
        }
        M->SetCastShadow((Style&31)<Signal && !(Style&(Thin|Fence)));
        M->SetMaterial(0,Coating[Style&31]);
        M->AddInstances(Items,false,false,false);
        M->RegisterComponent();
        return M;
    }

    // Parse each local Blender export once for the two corresponding rigs.
    struct FGroup
    {
        TArray<FVector> Points, Normals;
        TArray<int32> Indices;
    };
    void Models()
    {
        for(int Kind=0;Kind<2;++Kind)
        {
            TMap<FColor,FGroup> Groups;
            TArray<FString> Rows;
            const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(Kind?TEXT("proof_gauge.tri"):TEXT("proof_wheel.tri"));
            if(!FFileHelper::LoadFileToStringArray(Rows,*Path))
            {
                UE_LOG(LogTemp,Warning,TEXT("Missing Proofroom model %s"),*Path);
                continue;
            }
            for(const auto& Row:Rows)
            {
                TArray<FString> Tokens;
                if(Row.ParseIntoArrayWS(Tokens)!=12)continue;
                FColor C(FCString::Atoi(*Tokens[0]),FCString::Atoi(*Tokens[1]),FCString::Atoi(*Tokens[2]));
                auto& G=Groups.FindOrAdd(C);
                int First=G.Points.Num();
                for(int J=3;J<12;J+=3)
                {
                    G.Indices.Add(G.Points.Num());
                    G.Points.Emplace(FCString::Atod(*Tokens[J]),FCString::Atod(*Tokens[J+1]),FCString::Atod(*Tokens[J+2]));
                }
                const FVector N=((G.Points[First+2]-G.Points[First])^(G.Points[First+1]-G.Points[First])).GetSafeNormal();
                for(int J=0;J<3;++J)G.Normals.Add(N);
            }
            for(int I=0;I<2;++I)
            {
                auto* Model=Visual();
                int Section=0;
                for(const auto& Pair:Groups)
                {
                    const auto& G=Pair.Value;
                    Model->CreateMeshSection(Section,G.Points,G.Indices,G.Normals,TArray<FVector2D>{},{},{},false);
                    const bool Lit=Pair.Key.R==255;
                    if(auto* Base=Lit?Luminous:Standard)
                    {
                        auto* Tint=UMaterialInstanceDynamic::Create(Base,Root);
                        Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Pair.Key)*(Lit?1.86f:1.f));
                        Model->SetMaterial(Section,Tint);
                    }
                    ++Section;
                }
                if(Kind)
                {
                    Model->SetRelativeLocation(FVector(3490,I?-921.:921.,431));
                    Model->SetRelativeRotation(FRotator(0,180,0));
                    Model->ComponentTags.Add(TEXT("ProofGauge"));
                }
                else
                {
                    Model->SetRelativeLocation(Hubs[I]);
                    Model->SetRelativeRotation(FRotator(0,I?180.:0.,0));
                    Model->ComponentTags.Add(TEXT("ProofWheel"));
                    Motion.Wheels[I]=Model;
                }
                Model->RegisterComponent();
            }
        }
    }
    void Illumination()
    {
        auto* Post=Part<UPostProcessComponent>();
        Post->bUnbound=true;Post->Priority=1.f;
        auto& S=Post->Settings;
        S.bOverride_AutoExposureMethod=true;
        S.AutoExposureMethod=AEM_Manual;
        S.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        S.AutoExposureApplyPhysicalCameraExposure=false;
        S.bOverride_AutoExposureBias=true; S.AutoExposureBias=0.f;
        S.bOverride_MotionBlurAmount=true; S.MotionBlurAmount=0;
        S.bOverride_BloomIntensity=true; S.BloomIntensity=.49f;
        S.bOverride_VignetteIntensity=true; S.VignetteIntensity=.28f;
        S.bOverride_ColorContrast=true; S.ColorContrast=FVector4(1,1,1,1.045);
        Post->RegisterComponent();
        auto Directional=[&](FRotator Rotation,FLinearColor Color,float Strength,bool Shadows)
        {
            auto* Key=Part<UDirectionalLightComponent>();
            Key->SetRelativeRotation(Rotation);Key->SetIntensity(Strength);
            Key->SetLightColor(Color);Key->SetLightSourceAngle(4.5f);
            Key->SetDynamicShadowDistanceMovableLight(6500);
            Key->SetAtmosphereSunLight(false);
            Key->SetCastShadows(Shadows);Key->RegisterComponent();
        };
        // Soft high windows across the right turbine. The fill is directed
        // along the firing lane so that the calibration plates stay legible.
        Directional({-49,-122,0},{.71f,.88f,1},4.55f,true);
        Directional({-34,26,0},{.73f,.92f,1},2.15f,false);
        Directional({-31,148,0},{1,.66f,.37f},1.17f,false);
        const auto Lantern=[&](FVector P,FLinearColor Color,float Power,float Reach)
        {
            auto* L=Part<UPointLightComponent>();
            L->SetRelativeLocation(P);
            L->SetCastShadows(false);L->SetLightColor(Color);
            L->SetSourceRadius(117);L->SetSoftSourceRadius(159);
            L->SetIntensity(Power);L->SetAttenuationRadius(Reach);
            L->RegisterComponent();
        };
        for(auto Hub:Hubs)
        {
            const int HubSide=Hub.Y>0?1:-1;
            Lantern(Hub+FVector(-410,-HubSide*395.,417),{1,.55f,.22f},91300.f,1200);
            Lantern(Hub+FVector(298.,-HubSide*193.,-344.),{.16f,.84f,1},50700.f,943);
        }
        Lantern({1030,17,648},{.73f,.93f,1},69600.f,1419);
        Lantern({3134,527,673},{1,.56f,.25f},58000.f,923);
        Lantern({-366,431,319},{1,.47f,.29f},34000.f,871);
        auto* Haze=Part<UExponentialHeightFogComponent>();
        Haze->SetFogDensity(.017f);
        Haze->SetFogHeightFalloff(.17f);
        Haze->SetStartDistance(1050);
        Haze->SetFogInscatteringColor(FLinearColor(.14f,.29f,.35f));
        Haze->RegisterComponent();
    }
    void Lane()
    {
        using namespace ProofLane;
        // One plane for all walking, strafe, and projectile-floor queries.
        Box({(Front+Rear)*.5,0,-54},{Front-Rear,HalfWidth*2,108},Iron|Solid);
        Box({Rear-36,0,403},{72,2*HalfWidth,806},Charcoal|Solid);
        Box({Front+40,0,436},{80,2*HalfWidth,872},Charcoal|Solid);
        for(int J=-2;J<=14;++J)
        {
            const double X=J*246.;
            Box({X,0,.29},{240,711,.44},J%2?Tiles|Thin:Slate|Thin);
            for(int S:{-1,1})
            {
                Box({X,S*538.,.38},{241,339,.67},Charcoal|Thin);
                for(int K=-3;K<=3;++K)
                    Box({X+K*33.,S*532.,.97},{22,319,.42},Iron|Thin);
                for(int K:{-1,1})
                    Box({X+K*98.,S*335.,.75},{9,9,.43},Void|Circle|Thin);
            }
        }
        for(int S:{-1,1})
        {
            const double Y=S*HalfWidth;
            // A high pawn-only extension sits over the visible, low flood
            // rail. Neither the extension nor the posts catch bank previews.
            Box({1510,Y+S*23.,304},{4300,46,608},Void|Fence);
            Box({1510,Y+S*23.,17},{4300,46,34},Verdigris|Solid);
            Box({1510,Y,126},{4300,30,17},Brass);
            Box({1510,Y,80},{4300,14,7},Iron);
            Box({1510,S*353.,1.1},{4100,8,.48},Enamel|Thin);
            Box({1510,S*367.,1.3},{4100,9,.51},Orange|Thin);
            Box({1510,S*743.,.94},{4100,43,.71},Void|Thin);
            for(int J=-2;J<=13;++J)
            {
                const double X=J*265.;
                Box({X,Y,74},{21,33,142},Iron);
                Box({X,Y,125},{24,39,17},Orange);
                Box({X,Y-S*25.,20},{118,9,8},J%2?Enamel:Amber);
                Box({X,S*741.,1.88},{159,19,.57},J%3?Verdigris:Signal);
            }
            for(int J=0;J<34;++J)
            {
                const double X=J*100.;
                const bool Major=(J==6||J==14||J==28);
                Box({X,S*311.,1.12},{Major?23.:7.,Major?69.:35.,.62},Major?Orange:Enamel|Thin);
            }
        }
        for(int M:{6,14,28})
        {
            const double X=M*100.;
            const int Tint=M==14?Amber:Signal;
            for(int S:{-1,1})
            {
                Box({X,S*508.,2.08},{17,308,.68},Orange|Thin);
                if(S<0 && M!=28)continue;
                Box({X,S*672.,84},{86,127,168},Iron);
                Box({X-41.,S*672.,94},{13,119,79},Void);
                Box({X-48.,S*672.,138},{7,112,8},Tint);
                Letter({X-50.,S*672.,89},180,42,FString::Printf(TEXT("%02d"),M));
            }
            Box({X,0,1.63},{6,558,.34},Enamel|Thin);
        }
        for(int J=0;J<32;++J)
        {
            const FRotator R(0,11.25*J,0);
            Box(R.Vector()*148.+FVector(0,0,1.7),{13,27,.45},J%4?Orange:Amber,R);
        }
        // Exact bank plane. All graphics are thin non-colliding overlays.
        const double Mid=(BankNear+BankFar)*.5;
        Box({Mid,BankY-39.,242.5},{BankFar-BankNear,78,485},Slate|Solid);
        Box({Mid,BankY+1.,214},{BankFar-BankNear-27.,2,319},Charcoal|Thin);
        Box({Mid,BankY+4.,430},{BankFar-BankNear-30.,4,78},Verdigris);
        Box({Mid,BankY-18.,486},{BankFar-BankNear+14.,107,18},Brass);
        Letter({645,BankY+8.,429},90,55,TEXT("BANK    /    14 M"));
        for(int J=0;J<=18;++J)
        {
            const double X=175.+J*89.;
            Box({X,BankY+3.,217},{3,1,308},Iron|Thin);
            Box({X,BankY+4.,67},{13,3,J%3?27.:57.},Brass);
            Box({X,BankY+4.,362},{13,3,J%3?18.:39.},Enamel);
        }
        for(int S:{-1,1})
        {
            Brace({700.+S*99.,BankY+9,206},{700,BankY+9,151},7,Amber);
            Brace({700.+S*99.,BankY+9,96},{700,BankY+9,151},7,Amber);
            Box({Mid+S*814.,BankY+5.,230},{27,13,439},Orange);
            Box({Mid+S*814.,BankY+13.,260},{12,4,159},Signal);
        }
        // Calm, dark impact curtain behind the active target silhouettes.
        for(int I=-6;I<=6;++I)
        {
            Box({Front-1,I*117.,287},{1.7,111,556},I%2?Void|Thin:Charcoal|Thin);
            for(int K=1;K<=6;++K)Box({Front-3,I*117.,K*82.},{2,91,3},Iron|Thin);
        }
        Box({Front-12,0,609},{23,1542,52},Verdigris);
        Box({Front-24,0,639},{12,1515,9},Signal);
        Letter({Front-22,0,729},180,99,TEXT("PROOFROOM   /   04"));
    }

    void Plant()
    {
        // The machine house extends past the backstop. A pale glass clerestory,
        // riveted trusses and overhead catwalks silhouette the wheels.
        Box({1510,0,-415},{5050,4840,120},Void);
        Box({1510,0,2563},{5076,4950,142},Charcoal);
        for(int S:{-1,1})
        {
            const double Wall=S*2318.;
            Box({1510,Wall,1008},{5088,96,2911},Verdigris);
            Box({1510,Wall-S*91.,411},{5070,126,158},Iron);
            Box({1510,Wall-S*161.,362},{5068,17,18},Amber);
            for(int J=0;J<13;++J)
            {
                double X=-782.+J*386.;
                Box({X,Wall-S*53.,1656},{374,20,1210},J%3?Glass|Thin:Aqua|Thin);
                for(int K=0;K<5;++K)
                    Box({X,Wall-S*71.,1137.+K*230.},{377,21,17},Iron);
                Box({X-183.,Wall-S*87.,1684},{36,47,1254},Charcoal);
                Box({X,Wall-S*97.,758},{289,26,344},Charcoal);
                for(int K=0;K<6;++K)
                    Box({X,Wall-S*131.,611.+K*56.},{270,51,26},Iron,FRotator(0,0,S*22.));
                Box({X,Wall-S*121.,950},{207,37,24},J%2?Amber:Enamel);
            }
            for(int H=0;H<3;++H)
            {
                const FVector Axis(1510,S*(1766.+H*140.),1340.+H*87.);
                Box(Axis,{127,127,4998},H?Verdigris|Circle:Brass|Circle,FRotator(90,0,0));
                for(int J=0;J<11;++J)
                    Box(Axis+FVector(J*467.-2297.,0,0),{156,156,42},Iron|Circle,FRotator(90,0,0));
            }
            // Vertical pipe galleries frame two spill chutes per side.
            for(int J=0;J<3;++J)
            {
                const double X=235.+J*1471.;
                for(int K:{-1,1})
                {
                    Box({X+K*220.,S*2093.,491},{165,165,1730},Brass|Circle);
                    for(int L=0;L<6;++L)
                        Box({X+K*220.,S*2093.,92.+L*229.},{185,185,39},Charcoal|Circle);
                }
                Box({X,S*2150.,274},{342,207,137},Iron);
                Box({X,S*2040.,241},{281,14,43},Aqua|Thin);
                for(int K=0;K<9;++K)
                {
                    const double Offset=K*30.-120.;
                    Box({X+Offset,S*1997.,89.},{32,25,342},K%3?Glass|Thin:Channel|Thin,FRotator(0,0,S*13.));
                    Box({X+Offset,S*1954.,-14.},{67,96,17},K%3?Glass|Circle:Enamel|Circle);
                }
            }
            // Rope lights follow the service ledges above the race channels.
            Box({1510,S*1943.,1192},{5012,534,97},Iron);
            Box({1510,S*1673.,1199},{5006,16,42},Orange);
            Box({1510,S*1667.,1157},{4998,12,17},Ceramic);
        }
        for(int J=0;J<6;++J)
        {
            const double X=-755.+J*911.;
            for(int S:{-1,1})
            {
                Box({X,S*2210.,804},{132,145,2094},Iron);
                Box({X,S*2117.,813},{35,126,2070},Brass);
                for(int K=0;K<8;++K)
                {
                    const double A=K*PI/16., B=(K+1)*PI/16.;
                    auto Node=[&](double Q,double V){return FVector(X,S*2190.*FMath::Cos(Q),1107.+1213.*FMath::Sin(Q)+V);};
                    Brace(Node(A,0),Node(B,0),103,Verdigris);
                    Brace(Node(A,-216),Node(B,-216),37,Brass);
                    Brace(Node(A,K%2?-216.:0.),Node(B,K%2?0.:-216.),25,Iron);
                    if(K>3)Brace(Node(A,-242),Node(B,-242),11,Glass|Thin);
                }
                Box({X,S*601.,1904},{121,143,112},Charcoal);
                Box({X,S*601.,1835},{122,147,31},Ceramic);
            }
        }
        // Rear wall and mounting piers. The gauges face the shooter.
        for(int S:{-1,1})
        {
            Box({3619,S*921.,553},{258,294,1793},Verdigris);
            Box({3490,S*921.,431},{219,219,28},Brass|Circle,FRotator(90,0,0));
            Box({3490,S*921.,657},{114,135,127},Iron);
            Box({3424,S*921.,657},{25,99,56},Amber);
            for(int J=0;J<6;++J)
                Box({3482,S*921.,84.+J*42.},{39,198,23},J%2?Brass:Charcoal);
            for(int J=0;J<5;++J)
            {
                Box({3632,S*(1210.+J*229.),671},{101,181,1593},Iron);
                Box({3568,S*(1210.+J*229.),680},{47,64,1484},Verdigris);
                Box({3540,S*(1210.+J*229.),689},{17,13,1164},J%2?Amber:Glass);
            }
        }
        for(int X:{-894,3920})
        {
            Box({double(X),0,1035},{109,4792,2813},Charcoal);
            for(int J=-6;J<=6;++J)
            {
                Box({double(X-61),J*300.,1542},{32,278,1169},J%3?Glass|Thin:Aqua|Thin);
                Box({double(X-99),J*300.,1538},{51,31,1198},Iron);
            }
            for(int J=0;J<6;++J)
                Box({double(X-109),0,1118.+J*181.},{61,4450,17},Charcoal);
        }
        // Suspended inspection bridge with a barber-pole safety stripe.
        Box({2960,0,974},{257,4500,122},Iron);
        Box({2816,0,974},{39,4459,78},Orange);
        Box({2814,0,1147},{26,4445,21},Brass);
        for(int J=-15;J<=15;++J)
        {
            Box({2795,J*141.,976},{9,37,96},Charcoal,FRotator(0,0,33.));
            Box({2814,J*141.,1084},{23,13,123},Brass);
        }
        for(int S:{-1,1})
        {
            Box({2960,S*609.,1532},{29,35,1092},Charcoal);
            Box({2900,S*567.,895},{141,301,29},Ceramic);
        }
        for(int I=0;I<2;++I)
        {
            const FVector P=Hubs[I];
            const int S=I?-1:1;
            // The axle terminates in a forked steel bearing above the water.
            const FVector Bearing=P-FVector(0,S*224.,0);
            Box(P+FVector(0,S*247.,0),{87,87,1118},Brass|Circle,FRotator(0,0,90));
            Box(Bearing,{191,191,96},Iron|Circle,FRotator(0,0,90));
            Box(Bearing-FVector(0,S*53.,0),{121,121,19},Brass|Circle,FRotator(0,0,90));
            for(int K:{-1,1})
            {
                FVector Foot=Bearing+FVector(K*238.,0,-P.Z-65.);
                Brace(Foot,Bearing,64,Verdigris);
                Box(Foot,{148,132,231},Iron);
                Box(Foot+FVector(0,0,89),{152,137,17},Orange);
            }
        }
    }
    void Build()
    {
        Illumination();Lane();Plant();
        for(const auto& Pair:Batches)Objects(Pair.Key,Pair.Value);
        Models();
        Motion.Basin.Start(Visual(),Coating[Channel]);
        Motion.Spray.SetNum(154);
        Motion.Streak.SetNum(186);
        Motion.Particles();
        Motion.Froth=Objects(Aqua|Thin,Motion.Spray);
        Motion.Glints=Objects(Glass|Thin,Motion.Streak);
    }
};
}

AActor* ProofroomOwner(UWorld* World)
{
    if(const auto* Room=FluxTurbine::Active.Find(World))return Room->Owner.Get();
    return nullptr;
}
void ReleaseProofroom(UWorld* World)
{
    for(auto It=FluxTurbine::Active.CreateIterator();It;++It)
        if(!It.Key().IsValid() || It.Key().Get()==World)It.RemoveCurrent();
}
void BuildProofroom(UWorld* World)
{
    if(!World)return;
    ClearFluxArena(World);
    auto* Owner=World->SpawnActor<AActor>();
    if(!Owner)return;
    Owner->Tags.Add(TEXT("FluxArena"));
    Owner->Tags.Add(TEXT("FluxProofroom"));
    auto* Root=NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();
    auto& State=FluxTurbine::Active.Add(World);
    State.Owner=Owner;
    FluxTurbine::FHall Hall(Owner,State);
    Hall.Build();
    for(int I=0;I<2;++I)State.Turbine[I].Begin(Owner,60+I,FluxTurbine::Hubs[I],I==0?.19f:.24f,5100.f);
}
void FeedProofroom(UWorld* World)
{
    if(!World)return;
    if(auto* State=FluxTurbine::Active.Find(World))
        if(State->Owner.IsValid())for(auto& Voice:State->Turbine)Voice.Feed();
}
void TickProofroom(UWorld* World,float Dt)
{
    if(World && Dt>0)
        if(auto* State=FluxTurbine::Active.Find(World))
            if(State->Owner.IsValid())State->Step(Dt);
}
bool VerifyProofroom(UWorld* World,FString& Error)
{
    using namespace ProofLane;
    Error.Reset();
    auto Fail=[&](const TCHAR* Message){Error=Message;return false;};
    auto* Owner=ProofroomOwner(World);
    if(!World || !Owner || !Owner->ActorHasTag(TEXT("FluxProofroom")))return Fail(TEXT("missing chamber"));
    int Found=0;
    for(TActorIterator<AActor> It(World);It;++It)
        if(It->ActorHasTag(TEXT("FluxArena")) && !It->IsActorBeingDestroyed())++Found;
    if(Found!=1 || !FluxMap(World).IsEmpty() || !FluxPlates(World).IsEmpty() || !FluxObjectiveSites(World).IsEmpty())
        return Fail(TEXT("stale district geometry or mission state"));
    TInlineComponentArray<UProceduralMeshComponent*> Parts(Owner);
    int Dials=0,Rotors=0;
    for(auto* M:Parts)
    {
        if(!M->IsRegistered() || M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision || !M->IsVisible())
            return Fail(TEXT("incorrect fixture visibility or collision"));
        if(M->ComponentHasTag(TEXT("ProofWheel")) && M->GetNumSections()>=6)++Rotors;
        if(M->ComponentHasTag(TEXT("ProofGauge")) && M->GetNumSections()>=5)++Dials;
    }
    if(Dials!=2 || Rotors!=2)return Fail(TEXT("missing paired turbines or gauges"));
    const FCollisionQueryParams Params(NAME_None,false,World->GetFirstPlayerController()?World->GetFirstPlayerController()->GetPawn():nullptr);
    const FVector Eye(0,0,166);
    FFluxNav Lane;
    Lane.Init(World);
    if(!Lane.Spans.IsEmpty() || !Lane.Walkable(Eye))return Fail(TEXT("stale ramp or blocked spawn"));
    const auto Disc=FCollisionShape::MakeSphere(8.f);
    for(int X:{0,600,800,1200,1400,1600,2800})
    {
        for(double Y:{-350.,-280.,0.,280.,350.})
        {
            FVector At(X,Y,0);
            FHitResult Ground;
            if(!Lane.Walkable(At) ||
              !World->LineTraceSingleByChannel(Ground,At+FVector(0,0,260),At-FVector(0,0,70),ECC_Visibility,Params) ||
              FMath::Abs(Ground.ImpactPoint.Z)>.5 || Ground.ImpactNormal.Z<.99)
                return Fail(TEXT("invalid walking surface"));
            if(X>0 && World->SweepTestByChannel(Eye,At+FVector(0,0,151),FQuat::Identity,ECC_Visibility,Disc,Params))
                return Fail(TEXT("obstructed direct plate"));
        }
        if(World->SweepTestByChannel({double(X),-353.,98},{double(X),353.,98},FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(43.f,94.f),Params))return Fail(TEXT("strafe capsule obstructed"));
    }
    for(const FVector& Target:{FVector(600,0,145),FVector(1200,-350,145),FVector(1400,0,145),
                                FVector(1600,350,145),FVector(2800,0,145)})
    {
        // Reflect the target about the swept centre plane, not the wall face.
        FVector Mirror=Target;
        Mirror.Y=2.*(BankY+8.)-Target.Y;
        FHitResult Hit;
        if(!World->SweepSingleByChannel(Hit,Eye,Mirror,FQuat::Identity,ECC_Visibility,Disc,Params) ||
           Hit.bStartPenetrating || Hit.ImpactNormal.Y<.999 || FMath::Abs(Hit.ImpactPoint.Y-BankY)>1. ||
           Hit.ImpactPoint.X<BankNear || Hit.ImpactPoint.X>BankFar)return Fail(TEXT("invalid bank contact"));
        const FVector V=(Mirror-Eye).GetSafeNormal().MirrorByVector(Hit.ImpactNormal);
        const FVector End=Hit.Location+V*FVector::Dist(Hit.Location,Target);
        if(FVector::Dist(End,Target)>2. ||
           World->SweepTestByChannel(Hit.Location+V*7.,End,FQuat::Identity,ECC_Visibility,Disc,Params))
            return Fail(TEXT("blocked or inaccurate reflected path"));
    }
    return true;
}
