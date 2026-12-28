#include "BasinDecor.h"
#include "EstuaryClock.h"
#include "Field.h"
#include "Fathom.h"
#include "RailArt.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

namespace BasinPlan
{
const TCHAR* Name(int32 Ward)
{
    switch(Ward){
        case 0:return TEXT("Rainharp Beds");
        case 1:return TEXT("Honeyglass Exchange");
        case 2:return TEXT("Stormcrown");
        default:return TEXT("The Hanging Estuary");
    }
}
namespace Grow
{
static constexpr const TCHAR* AssetKeys[]={
    TEXT("estuary_stem"),TEXT("estuary_fern"),TEXT("estuary_iris"),TEXT("estuary_fruit"),TEXT("estuary_grove"),
    TEXT("estuary_basket"),TEXT("estuary_glass"),TEXT("estuary_lintel"),TEXT("estuary_viaduct"),TEXT("estuary_ladder"),
    TEXT("estuary_grille"),TEXT("estuary_reed"),TEXT("estuary_barrel"),TEXT("estuary_crate"),TEXT("estuary_path"),
    TEXT("estuary_weather"),TEXT("estuary_shelf"),TEXT("estuary_shoal"),TEXT("estuary_cloud"),TEXT("estuary_rope"),
    TEXT("estuary_stream"),TEXT("estuary_delta"),TEXT("estuary_drain"),TEXT("estuary_hedge"),TEXT("estuary_gantry"),
    TEXT("estuary_vine"),TEXT("estuary_rib"),TEXT("estuary_bloom"),TEXT("estuary_elder"),TEXT("estuary_fin"),TEXT("estuary_court"),
    TEXT("estuary_water"),TEXT("estuary_comb"),TEXT("estuary_pearled"),TEXT("estuary_lightning"),
    TEXT("estuary_strut"),TEXT("estuary_risers"),TEXT("estuary_wildrice"),TEXT("estuary_lily"),
    TEXT("estuary_bract"),TEXT("estuary_orange"),TEXT("estuary_fulgur"),TEXT("estuary_lichen"),
    TEXT("estuary_pomelo"),TEXT("estuary_skiff"),TEXT("estuary_press"),TEXT("estuary_field"),
    TEXT("estuary_kite"),TEXT("estuary_hawser"),TEXT("estuary_pump")};
static constexpr int Limit[]={28,30,46,128,19,48,14,128,70,128,128,128,78,128,128,118,113,68,106,128,128,40,128,45,51,47,128,20,68,69,23,128,85,128,128,128,128,58,66,23,18,35,53,22,48,60,46,101,107,50};
static_assert(UE_ARRAY_COUNT(AssetKeys)==PropCount&&UE_ARRAY_COUNT(Limit)==PropCount);
static const FLinearColor Color[3]={{.26f,1.17f,1.42f},{1.45f,.74f,.14f},{.69f,.53f,1.55f}};
static const FLinearColor Gold(1.32f,.81f,.22f),Mint(.21f,1.27f,.78f),Ruby(1.18f,.23f,.69f);
static void Tint(const TWeakObjectPtr<UMaterialInstanceDynamic>& Ink,FLinearColor Hue)
{
    if(auto* I=Ink.Get())I->SetVectorParameterValue(TEXT("Color"),Hue);
}
static auto* Pilot(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    return PC?Cast<AField>(PC->GetPawn()):nullptr;
}
static bool Live(const AField* F)
{
    return F&&F->Ready&&!F->Menu&&!F->Dead&&!F->Chart&&!F->Clear&&F->Wait<=0.f;
}
static void Air(AActor* Owner,FGrove& G)
{
    if(!FluxAir::Mode()||!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    auto* Tile=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Paint||!Tile)return;
    G.RainLevel=FluxAir::Mode();
    for(int I=0;I<3;++I){
        auto* Ink=UMaterialInstanceDynamic::Create(Paint,Owner);
        if(!Ink)continue;
        Ink->SetVectorParameterValue(TEXT("TintA"),Color[I]);
        Ink->SetVectorParameterValue(TEXT("TintB"),I==2?Mint:Gold);
        Ink->SetScalarParameterValue(TEXT("Glyph"),I==0?0.f:I==1?1.f:2.f);
        auto* M=NewObject<UInstancedStaticMeshComponent>(Owner);
        M->SetupAttachment(Owner->GetRootComponent());
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Tile);M->SetMaterial(0,Ink);
        M->SetCastShadow(false);M->SetVisibleInRayTracing(false);
        M->SetCanEverAffectNavigation(false);M->SetGenerateOverlapEvents(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetNumCustomDataFloats(2);
        const int Slots=(G.RainLevel==1?1:2)*(I==0?70:I==1?40:15);
        G.Pose[I].Init(FTransform::Identity,Slots);
        G.Data[I].Init(0.f,Slots*2);
        M->AddInstances(G.Pose[I],false,false,false);M->RegisterComponent();
        G.Mist[I]=M;
    }
}
// Preallocated translucent cards. Local rain, drifting pollen and the
// vapour escaping the turbine use separate materials, each a single draw.
static void Drift(FGrove& G,FVector Player,FVector Aim,double Zoom,double Amount)
{
    using namespace EstuaryClock;
    for(int I=0;I<3;++I){
        auto* M=G.Mist[I].Get();
        if(!M)continue;
        const FVector Center=G.Site.Ward[I].Elite;
        const double D=FVector::Dist2D(Center,Player);
        const bool Wet=I==2&&FVector::DistSquared2D(Player,G.Site.Ward[0].Elite)<7800.*7800.;
        const double Fade=Wet?1.:Ease((8700.-D)/2950.);
        if(Fade<=0.){
            if(M->IsVisible())M->SetVisibility(false);
            continue;
        }
        if(!M->IsVisible())M->SetVisibility(true);
        const double Work=G.Power[I],T=G.Breeze;
        auto& P=G.Pose[I];
        auto& Light=G.Data[I];
        for(int J=0;J<P.Num();++J){
            const double K=Seed(J,1),A=Seed(J,2),B=Seed(J,3);
            const double V=Phase(K+T*(I==0?.72+A*.2:I==1?.22+B*.07:.53+A*.24));
            FVector At,Size;
            double Roll=0.,Alpha=0.;
            const bool Drip=I==2&&(J%2)==0;
            if(Drip){
                const int Row=J/2;
                const double Wave=28.+124.*V;
                At=FVector((J%4?-1.:1.)*1120.+A*236.-118.,-1580.-1024.*(Row%8)+B*293.-147.,3.2);
                Size=FVector(Wave*.01,Wave*.0092,1.);
                Alpha=.18+.13*G.Power[0];
            }else if(I==0){
                // Keep liquid showers off the sheds, undercrofts and faces.
                At=Center+FVector((A-.5)*5100.+V*242.,(B-.5)*5300.,40.+1120.*(1.-V));
                Size=FVector(.072,.76+.28*K,1.);
                Alpha=.17+.08*Work;Roll=-10.;
            }else if(I==1){
                At=Center+FVector((A-.5)*4560.+128.*std::sin(T*1.3+J), (B-.5)*4500.+V*118.,136.+570.*V);
                Size=FVector(.136+.12*A,.19+.15*A,1.);
                Alpha=.33+.21*Work;Roll=T*43.+511.*B;
            }else{
                At=G.Works[I]+FVector(335.*std::cos(J*2.4)+V*292.,335.*std::sin(J*2.4),580.+V*576.);
                Size=FVector(.94+.65*V,.50+.6*V,1.);Alpha=.12+.15*Work;
            }
            const auto Direction=Player-At;
            const double Distance=Direction.Size();
            const double EyeDot=Distance>1.?-FVector::DotProduct(Direction,Aim)/Distance:0.;
            const double Cone=1.-Ease((EyeDot-.974)/.024);
            const double Gain=Alpha*Amount*Fade*(1.-.75*Zoom)*Cone*4.*V*(1.-V)*Ease((Distance-171.)/230.)*Ease((7300.-Distance)/2600.);
            const auto Rot=Drip?FQuat::Identity:FRotator(0,Direction.Rotation().Yaw-90.,90.).Quaternion()*FRotator(0,Roll,0).Quaternion();
            P[J]=FTransform(Rot,At,Size);
            Light[J*2]=float(Gain);Light[J*2+1]=I==0?.07f:float(K*.73);
        }
        M->SetCustomData(0,P.Num()-1,MakeArrayView(Light),false);
        M->BatchUpdateInstancesTransforms(0,P,false,true,true);
    }
}
}


void FGrove::Build(AActor* Owner,const FScenery& Set)
{
    using namespace Grow;
    Site=Set.Site;
    auto Add=[&](const TCHAR* ModelName,FVector At,bool CastShadow,
        TWeakObjectPtr<UMaterialInstanceDynamic>* Signal=nullptr,const TArray<FTransform>* Instances=nullptr)->USceneComponent*{
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetVisibleInRayTracing(false);
        Mesh->SetRelativeLocation(At);
        if(Instances){
            if(!RailArt::Batch(Mesh,ModelName,(FCString::Strcmp(ModelName,TEXT("estuary_fulgur"))==0||FCString::Strcmp(ModelName,TEXT("estuary_lichen"))==0)?FLinearColor(.39f,1.f,1.71f):Gold,0.f,*Instances))Loaded=false;
        }else{
            auto* Cue=RailArt::Load(Mesh,ModelName,Gold,0.f,CastShadow);
            if(Signal){*Signal=Cue;if(!Cue)Loaded=false;}
        }
        if(!Mesh->GetNumSections()){
            Loaded=false;
            UE_LOG(LogTemp,Warning,TEXT("Estuary installation unavailable %s"),ModelName);
            Mesh->DestroyComponent();return nullptr;
        }
        ++Parts;Sections+=Mesh->GetNumSections();
        Mesh->SetCastShadow(CastShadow);
        Mesh->RegisterComponent();
        return Mesh;
    };
    TArray<FTransform> Chunk;
    for(int K=0;K<PropCount;++K){
        const bool Shadow=K==Stem||K==Grove||K==Glass||K==Gantry||K==Viaduct||K==Crate||K==Fern||K==Hedge||K==Press||K==Pump||K==Inductor||K==Skiff;
        const auto& List=Set.Group[K];
        for(int Offset=0;Offset<List.Num();Offset+=Limit[K]){
            Chunk.Reset();
            Chunk.Append(List.GetData()+Offset,FMath::Min(Limit[K],List.Num()-Offset));
            Add(Grow::AssetKeys[K],FVector::ZeroVector,Shadow,nullptr,&Chunk);
        }
    }
    for(const FTransform& SailPose:Set.Sails){
        auto* Fan=Add(TEXT("estuary_grove"),SailPose.GetLocation(),true);
        if(Fan){
            Fan->SetRelativeTransform(SailPose);
            Fans.Add(Fan);Lean.Add(SailPose.GetRotation());
        }
    }
    for(int I=0;I<3;++I){
        const auto& W=Site.Ward[I];
        Works[I]=Set.Works[I];
        Add(I==0?TEXT("estuary_weir"):I==1?TEXT("estuary_hive"):TEXT("estuary_turbine"),Works[I],true);
        Rotor[I]=Add(I==0?TEXT("estuary_ladle"):I==1?TEXT("estuary_reel"):TEXT("estuary_vane"),
            Works[I]+FVector(0,0,470),true,&Motor[I]);
        const auto Post=W.Start+(I==2?FVector(-313,-361,0):FVector(357.,330.,0.));
        const auto Mount=FRotator(0,I==0?90.:I==1?-90.:180.,0);
        if(auto* Pole=Add(TEXT("estuary_sign"),Post,true))Pole->SetRelativeRotation(Mount);
        for(int J=0;J<3;++J){
            if(auto* Pip=Add(TEXT("estuary_bulb"),Post+Mount.RotateVector({0,47.*(J-1),133}),false,&Count[I][J]))
                Pip->SetRelativeRotation(Mount);
        }
        for(int J=0;J<5;++J){
            const auto P=J<3?W.Goal[J]:J==3?W.Start:W.Risk;
            Add(TEXT("estuary_stamp"),P+FVector(0,0,4),false,&Face[I][J]);
        }
        Add(TEXT("estuary_stamp"),Site.Vista[I]+FVector(0,0,4),false,&Study[I]);
        Beacon[I]=Add(TEXT("estuary_wheel"),W.Risk+FVector(0,0,96),false,&Glow[I]);
        Chest[I]=Add(TEXT("estuary_chest"),W.Chest+FVector(0,0,3),true,&Port[I]);
        Lid[I]=Add(TEXT("estuary_lid"),W.Chest+FVector(-37,0,64),true);
        // The maintenance rooms are lit by local practicals only.
        auto* GlowLamp=NewObject<UPointLightComponent>(Owner);
        GlowLamp->SetupAttachment(Owner->GetRootComponent());
        GlowLamp->SetRelativeLocation(I==0?FVector(4460,-8430,317):I==1?FVector(5650,5670,320):FVector(-6610,3280,412));
        GlowLamp->SetMobility(EComponentMobility::Movable);
        GlowLamp->SetCastShadows(false);
        GlowLamp->SetLightColor(I==0?Gold:I==1?Mint:Color[2]);
        GlowLamp->SetAttenuationRadius(I==0?767.f:1230.f);
        GlowLamp->SetIntensity(1900.f);
        GlowLamp->RegisterComponent();Lamp[I]=GlowLamp;
        Loops[I].Begin(Owner,576+I,W.Elite+FVector(0,0,217),.155f,6940.f);
    }
    Add(TEXT("estuary_stamp"),Site.Departure+FVector(0,0,4),false,&Moor);
    for(int I=0;I<6;++I){
        Add(TEXT("estuary_stamp"),Site.Secret[I]+FVector(0,0,4),false,&Specimen[I]);
        Pod[I]=Add(TEXT("estuary_fruiting"),Site.Secret[I]+FVector(0,0,96),false,&Gem[I]);
    }
    Bug=Target=From=Site.Ward[1].Elite+FVector(0,0,810);
    Courier=Add(TEXT("estuary_courier"),Bug,false,&Dial);
    Cargo=Add(TEXT("estuary_packet"),FVector::ZeroVector,false);
    Spin=Add(TEXT("estuary_sail"),FVector::ZeroVector,false,&Tail);
    Coil=Add(TEXT("estuary_armature"),FVector::ZeroVector,false,&Neon);
    for(int I=0;I<4;++I)Blades[I]=Add(TEXT("estuary_finlet"),FVector::ZeroVector,false,&Edge[I]);
    Air(Owner,*this);
    PointCoil(1.f,1.,Site.Arrival);
    Tick(Owner->GetWorld(),0.f);
}

void FGrove::Change(UWorld* World,int32 Selected,int32 Steps,int32 Escalation,int32 Complete,
                    int32 Finds,int32 Views,bool Prize)
{
    const int New=Selected>=0&&Selected<3?Selected:-1;
    const int Stage=New<0?0:FMath::Clamp(Steps,0,3);
    const int Opt=New<0?0:FMath::Clamp(Escalation,0,2);
    Prize=Prize&&New>=0;
    Complete&=7;Finds&=63;Views&=7;
    if(New==Active&&Stage==Done&&Opt==Heroic&&Complete==Cleared&&Finds==Secrets&&Views==Vistas&&Prize==Reward)return;
    const bool LiveEvent=Active>=0&&Active==New&&Time>.1&&Grow::Live(Grow::Pilot(World));
    if(LiveEvent&&Prize&&!Reward)FluxWorldSound(World,583,Site.Ward[New].Chest,.53f,6300.f);
    else if(LiveEvent&&Opt==2&&Heroic!=2)FluxWorldSound(World,582,Works[New]+FVector(0,0,385),.5f,7340.f);
    if(Active!=New||Stage!=Done)Deployed=Time;
    Active=New;Done=Stage;Heroic=Opt;Cleared=Complete;Secrets=Finds;Vistas=Views;Reward=Prize;
    DecorAt=0.;
    const auto* Pilot=Grow::Pilot(World);
    PointCoil(Pilot?.49f+.0051f*Pilot->OutputCab.Applied.Flash:1.f,1.,Pilot?Pilot->GetActorLocation():Site.Arrival);
    const bool Dock=New==1&&Stage<3&&!Prize;
    const FVector Next=Dock?Site.Ward[1].Goal[Stage]+FVector(0,0,273):Site.Ward[1].Elite+FVector(0,0,810);
    if((Target-Next).SizeSquared()>.1){
        Home=!Dock;From=Bug;Target=Next;Began=Time;
    }
}
void FGrove::PointCoil(float Flash,double Motion,FVector Player)
{
    const bool Shoot=Active==2&&Done<3&&!Reward;
    if(!Shoot){
        if(Coil.IsValid())Coil->SetVisibility(false);
        for(auto& B:Blades)if(B.IsValid())B->SetVisibility(false);
        return;
    }
    const FVector Center=Site.Ward[2].Goal[Done]+FVector(0,0,170);
    const double Dist=FVector::Dist2D(Center,Player);
    const double Size=EstuaryClock::Ease((Dist-66.)/107.);
    const double Open=EstuaryClock::Ease((Time-Deployed)*4.);
    const double Scale=.74+.26*Size;
    const double SpinYaw=Breeze*61.;
    if(auto* Core=Coil.Get()){
        Core->SetVisibility(Dist>61.);
        Core->SetRelativeTransform(FTransform(FRotator(0,SpinYaw,0),Center,FVector(Scale)));
    }
    if(DecorAt<=Time)Grow::Tint(Neon,FLinearColor(2.78f,1.41f,.18f)*Flash);
    for(int I=0;I<4;++I){
        const double Yaw=I*90.-SpinYaw*.67;
        const auto Flare=FRotator(-12.-26.*Open+Motion*3.*std::sin(Breeze*3.),Yaw,0);
        if(auto* Blade=Blades[I].Get()){
            Blade->SetVisibility(Size>.03);
            Blade->SetRelativeTransform(FTransform(Flare,Center+FRotator(0,Yaw,0).RotateVector({57,0,-31})*Scale,
                FVector(FMath::Max(.01,Size))));
        }
        if(DecorAt<=Time)Grow::Tint(Edge[I],Grow::Gold*Flash);
    }
}
void FGrove::Hush()
{
    for(auto& Loop:Loops)Loop.Voice.Reset();
}


void FGrove::Tick(UWorld* World,float Dt)
{
    using namespace Grow;
    using namespace EstuaryClock;
    for(auto& Loop:Loops)Loop.Feed();
    const auto* F=Pilot(World);
    const FVector Player=F?F->GetActorLocation():Site.Arrival;
    const bool Audible=Live(F);
    const double Motion=!F||F->Tune[6]>.5f?1.:.24;
    const float Flash=F?.49f+.0051f*F->OutputCab.Applied.Flash:1.f;
    Time+=Dt;Breeze+=Dt*(.31+.69*Motion);
    for(int I=0;I<3;++I){
        const bool Working=I==Active&&!Reward;
        const double Amount=Working?(Heroic==2?1.:.35+.1*Done):0.;
        const double Next=Mix(Power[I],Amount,2.8,Dt);
        Reveal[I]=Mix(Reveal[I],(Reward&&Active==I)?1.:0.,4.2,Dt);
        Turns[I]=Turn(Turns[I],I,Power[I],Next,Dt*(.37+.63*Motion));
        Power[I]=Next;
        if(auto* R=Rotor[I].Get())R->SetRelativeRotation(FRotator(0,Turns[I],0));
    }

    // A permanent 64 s packet circuit, with no spawn or wrap seam.
    const auto B=Packet(Time);
    const FVector Pos(B.X,B.Y,B.Z);
    const auto Facing=FRotator(0,B.Heading,B.Heel*Motion).Quaternion();
    if(auto* Hull=Cargo.Get())Hull->SetRelativeLocationAndRotation(Pos,Facing);
    if(auto* Sail=Spin.Get())Sail->SetRelativeLocationAndRotation(Pos+Facing.RotateVector({0,0,251.}),
        Facing*FRotator(0,Breeze*112.,0).Quaternion());
    if(Audible&&Time>=Ship&&FVector::DistSquared2D(Player,Pos)<3800.*3800.){
        FluxWorldSound(World,579,Pos,.36f,7620.f);Ship=Time+25.;
    }

    // Rise first, then cross above roofs, descend on the numbered mark.
    // Re-target from the current pose when mission progress skips ahead.
    const double T=(Time-Began)/3.1,D=Ease((T-.22)/.56);
    const auto Hover=Target+(Home?FVector(std::cos(Breeze)*310.,std::sin(Breeze)*288.,0):FVector::ZeroVector);
    Bug=From+(Hover-From)*D;
    const double Top=1650.;
    Bug.Z=From.Z+(Top-From.Z)*Ease(T/.22)+(Target.Z-Top)*Ease((T-.78)/.22);
    Bug.Z+=Motion*16.*std::sin(Breeze*3.);
    if(auto* Bee=Courier.Get()){
        const auto Chord=Hover-From;
        const double Yaw=Chord.SizeSquared2D()>1.?Chord.Rotation().Yaw:90.;
        Bee->SetRelativeLocationAndRotation(Bug,FRotator(0,Home?Breeze*Rad+90.:Yaw,Motion*7.*std::sin(Breeze*3.)));
    }

    if(Active==2&&Done<3&&!Reward)PointCoil(Flash,Motion,Player);
    if(DriftAt<=Time&&RainLevel>0){
        DriftAt=Time+(RainLevel==1?.067:.041);
        Drift(*this,Player+FVector(0,0,64),F?F->GetControlRotation().Vector():FVector(1,0,0),
            F?FMath::Clamp(F->Aim,0.f,1.f):0.,Flash*(.31+.69*Motion));
    }
    if(WindAt<=Time){
        WindAt=Time+.049;
        for(int I=0;I<Fans.Num();++I)if(auto* Fan=Fans[I].Get()){
            const auto J=FRotator(Motion*3.*Sway(Breeze,I),0,Motion*4.6*Sway(Breeze+.4,I+1));
            Fan->SetRelativeRotation(Lean[I]*J.Quaternion());
        }
    }
    if(DecorAt>Time)return;
    DecorAt=Time+.037;
    Tint(Moor,Mint*(1.21f*Flash));Tint(Dial,Gold*Flash);Tint(Tail,Mint*Flash);
    for(int I=0;I<3;++I){
        const auto& W=Site.Ward[I];
        const bool Running=Active==I&&!Reward;
        const bool Open=Running&&Heroic==1;
        const bool Seen=(Cleared&(1<<I))!=0;
        const auto Tone=Color[I];
        Tint(Study[I],Tone*(Flash*((Vistas&(1<<I))?.22f:1.f)));
        Tint(Motor[I],(Running&&Heroic==2?Ruby:Tone)*(Flash*float(.69+Power[I]*.76)));
        Tint(Glow[I],Ruby*Flash);Tint(Port[I],Gold*Flash);
        Tint(Face[I][3],(Seen?Mint:Tone)*(Flash*(Running?.43f:1.f)));
        Tint(Face[I][4],(Open?Ruby:Tone)*(Flash*(Open?1.1f:.16f)));
        for(int K=0;K<3;++K){
            const auto ColorHere=Running&&K==Done?Gold*1.4f:Running&&K<Done?Mint*.51f:Tone*.19f;
            Tint(Face[I][K],ColorHere*Flash);
            const bool Earned=Running?K<Done:(Seen||I==Active);
            const auto Pip=Earned?Mint:(Running&&K==Done?Gold:Tone*.12f);
            Tint(Count[I][K],Pip*Flash);
        }
        if(auto* Wheel=Beacon[I].Get()){
            const double Dst=Ease((FVector::Dist(W.Risk,Player)-133.)/112.);
            Wheel->SetVisibility(Open&&Dst>.01);
            if(Open)Wheel->SetRelativeTransform(FTransform(FRotator(76.,Breeze*27.,0),
                W.Risk+FVector(0,0,97.+Motion*14.*std::sin(Breeze*2.1)),FVector(FMath::Max(.01,Dst))));
        }
        // Reward silhouette retracts in the player's last two steps so the
        // cache cannot hide a low enemy or intersect a weapon during pickup.
        const double Z=Ease((FVector::Dist(Player,W.Chest)-122.)/66.);
        const double Scale=Reveal[I]*Z;
        const auto Yaw=(Site.Arrival-W.Chest).GetSafeNormal2D().Rotation().Quaternion();
        const auto BoxFloor=W.Chest+FVector(0,0,4);
        const auto Magnify=FVector(FMath::Max(.001,Scale));
        if(auto* Base=Chest[I].Get()){
            Base->SetVisibility(Scale>.01);
            if(Scale>.01)Base->SetRelativeTransform(FTransform(Yaw,BoxFloor,Magnify));
        }
        if(auto* Upper=Lid[I].Get()){
            Upper->SetVisibility(Scale>.01);
            if(Scale>.01)Upper->SetRelativeTransform(FTransform(Yaw*FRotator(Ease((Reveal[I]-.54)/.46)*83.,0,0).Quaternion(),
                BoxFloor+Yaw.RotateVector({-37,0,61})*Scale,Magnify));
        }
    }
    for(int I=0;I<6;++I){
        const bool Found=(Secrets&(1<<I))!=0;
        Tint(Specimen[I],Mint*(Found?.15f:Flash));Tint(Gem[I],Mint*Flash);
        if(auto* SeedPod=Pod[I].Get()){
            const auto At=Site.Secret[I];
            const double R=Ease((FVector::Dist(Player,At)-143.)/80.);
            SeedPod->SetVisibility(!Found&&R>.01);
            if(!Found&&R>.01)SeedPod->SetRelativeTransform(FTransform(FRotator(0,Breeze*29.+I*31.,0),
                At+FVector(0,0,119.+Motion*9.*std::sin(Breeze*2.+I)),FVector(R)));
        }
    }
    if(Audible&&Time>=Rain&&FVector::DistSquared(Player,Site.Ward[0].Elite)<3330.*3330.){
        FluxWorldSound(World,580,Site.Ward[0].Goal[2]+FVector(0,0,171),.26f,5370.f);Rain=Time+14.;
    }
    if(Audible&&Time>=Chimes&&Player.Z>905.){
        FluxWorldSound(World,581,Works[2]+FVector(0,0,710),.24f,6800.f);Chimes=Time+16.;
    }
}
}
