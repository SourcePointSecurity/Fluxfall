#include "TheatreWorks.h"
#include "TheatreClock.h"
#include "RailArt.h"
#include "Field.h"
#include "Fathom.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

namespace TheatrePlan
{
const TCHAR* Name(int32 Beat)
{
    switch(Beat){
    case 0:return TEXT("Overture Quay");
    case 1:return TEXT("Mirror Wardrobe");
    case 2:return TEXT("Fly Gallery");
    case 3:return TEXT("Cathedral Stage");
    default:return TEXT("The Flooded Theatre");
    }
}

namespace Wings
{
#include "TheatreMesh.inl"
static const FLinearColor Amber(1.58f,.91f,.34f),Glass(.25f,.95f,1.11f),Wine(1.19f,.14f,.26f);
static const FLinearColor PearlLight(1.43f,1.18f,.71f),Violet(.38f,.49f,1.16f),Dusk(.023f,.077f,.135f);
static AField* CastMember(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    return PC?Cast<AField>(PC->GetPawn()):nullptr;
}
static bool InPlay(AField* F)
{
    return F&&F->Ready&&!F->Dead&&!F->Chart&&!F->Menu&&!F->Clear&&F->Wait<=0.f;
}
static void Tint(const TWeakObjectPtr<UMaterialInstanceDynamic>& M,FLinearColor C)
{
    if(auto* Active=M.Get())Active->SetVectorParameterValue(TEXT("Color"),C);
}
static FQuat GateYaw(int K)
{
    return FRotator(0,K==1?90.:K==2?180.:0.,0).Quaternion();
}
static FTransform SlabAt(const FSite& Site,int K,double Z)
{
    // The hidden primitive rides the same guide as the visible gilt door.
    return FTransform(GateYaw(K),Site.Gate[K]+FVector(0,0,Z+340.),FVector(2.56,10.,6.8));
}
static void Seal(AActor* Owner,FStage& Rig,int K)
{
    auto* Surface=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Surface){Rig.Loaded=false;return;}
    auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);
    C->SetupAttachment(Owner->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(Surface);C->SetVisibility(false);C->SetHiddenInGame(true);
    C->SetCollisionProfileName(TEXT("BlockAll"));
    C->SetCastShadow(false);C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);C->SetVisibleInRayTracing(false);
    C->AddInstance(SlabAt(Rig.Site,K,0.));C->RegisterComponent();
    Rig.Block[K]=C;
}
static UPointLightComponent* Practical(AActor* Owner,FVector At,FLinearColor Color,float Reach,float Power)
{
    auto* L=NewObject<UPointLightComponent>(Owner);
    L->SetupAttachment(Owner->GetRootComponent());
    L->SetRelativeLocation(At);
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->SetAttenuationRadius(Reach);
    L->SetLightColor(Color);
    L->SetIntensity(Power);
    L->RegisterComponent();
    return L;
}
static void SaltAir(AActor* Owner,FStage& Rig)
{
    if(!FluxAir::Mode()||!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Paint||!Plane)return;
    Rig.Level=FluxAir::Mode();
    for(int K=0;K<3;++K){
        auto* M=UMaterialInstanceDynamic::Create(Paint,Owner);
        if(!M)continue;
        M->SetVectorParameterValue(TEXT("TintA"),K==1?Amber:Glass);
        M->SetVectorParameterValue(TEXT("TintB"),K==1?PearlLight:Violet);
        M->SetScalarParameterValue(TEXT("Glyph"),K==0?0.f:K==1?1.f:2.f);
        auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Plane);C->SetMaterial(0,M);
        C->SetCastShadow(false);C->SetVisibleInRayTracing(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
        C->SetNumCustomDataFloats(2);
        const int N=(Rig.Level==1?1:2)*(K==0?55:K==1?78:23);
        Rig.Rain[K].Init(FTransform::Identity,N);
        Rig.Data[K].Init(0.f,2*N);
        C->AddInstances(Rig.Rain[K],false,false,false);
        C->RegisterComponent();Rig.Mist[K]=C;
    }
}

static void AirStep(FStage& Rig,FVector EyePos,FVector Look,float Zoom,double LightGain)
{
    using namespace TheatreClock;
    const double T=Rig.Wind;
    for(int K=0;K<3;++K){
        auto* Batch=Rig.Mist[K].Get();
        if(!Batch)continue;
        auto& P=Rig.Rain[K];auto& Values=Rig.Data[K];
        const bool Visible=K==1||FVector::DistSquared2D(EyePos,FVector(-8600,-5220,0))<6900.*6900.;
        if(Batch->IsVisible()!=Visible)Batch->SetVisibility(Visible);
        if(!Visible)continue;
        for(int J=0;J<P.Num();++J){
            const auto H=Salt(J,1),A=Salt(J,2),B=Salt(J,3);
            const double V=Part(H+T*(K==0?.64+.21*A:K==1?.159+.06*B:.256+.16*A));
            FVector At,Scale;
            double Strength=0.,Spin=0.;
            if(K==0){
                // The rock face sheds spray along the jetty, away from the
                // indoor fight, with no weather below the proscenium.
                At=FVector(-11350.+1100.*A+331.*V,-9160.+7940.*B,-24.+(1.-V)*1360.);
                Scale=FVector(.14,.94+.62*B,1.);
                Strength=.205;Spin=-17.;
            }else if(K==1){
                const int Room=J%4;
                const bool Wing=Room==3;
                const double Sign=B>.5?1.:-1.;
                At=Room==0?FVector(-9090.+A*5660.,-9050.+7790.*B,376.+V*630.):
                   Room==1?FVector(760.+A*7680.,-8280.+B*4920.,903.+420.*V):
                   Room==2?FVector(330.+A*8220.,490.+8240.*B,1520.+V*789.):
                   FVector(-8540.+A*6920.,5120.+Sign*(2660.+957.*Salt(J,4)),1380.+V*1370.);
                At.Y+=125.*std::sin(T*.9+H*4.);
                const double Size=.064+.095*A;
                Scale=FVector(Size,Size,1.);
                Strength=Wing&&Rig.Done<4?.14:.32;Spin=73.*T+91.*B;
            }else{
                At=FVector(-11170.+A*974.,-9520.+B*8270.,-64.+7.*std::sin(T));
                Scale=FVector(1.5+3.45*V,1.15+2.54*V,1.);Strength=.29;
            }
            const FVector To=At-EyePos;
            const double D=To.Size();
            const double Facing=D>.01?FVector::DotProduct(To,Look)/D:0.;
            const double Attenuation=Ease((D-230.)/380.)*Ease((6730.-D)/3100.)*(1.-Ease((Facing-.94)/.056));
            const double Alpha=4.*V*(1.-V)*Strength*LightGain*Attenuation*(1.-.84*Zoom);
            const auto Q=K==2?FQuat::Identity:FRotator(0,To.Rotation().Yaw+90.,90.).Quaternion()*FRotator(0,Spin,0).Quaternion();
            P[J]=FTransform(Q,At,Scale);Values[J*2]=float(Alpha);Values[J*2+1]=K==0?.08f:float(H*.57);
        }
        Batch->SetCustomData(0,P.Num()-1,MakeArrayView(Values),false);
        Batch->BatchUpdateInstancesTransforms(0,P,false,true,true);
    }
}
}

void FStage::Build(AActor* Owner,const FGallery& Gallery)
{
    using namespace Wings;
    Site=Gallery.S;
    // Keep door, aim, chest and enemy signals independent of the show's lighting.
    const bool Velvet=Site.Variant==1,Moonlit=Site.Variant==2;
    const FLinearColor ReefLight=Moonlit?FLinearColor(.16f,1.18f,1.72f):Velvet?FLinearColor(1.42f,.29f,1.02f):FLinearColor(1.51f,.70f,.20f);
    const FLinearColor HouseLight=Moonlit?FLinearColor(.54f,.74f,1.66f):Velvet?FLinearColor(1.70f,.49f,.63f):Amber;
    const FLinearColor TrimLight=Moonlit?FLinearColor(.71f,1.24f,1.57f):Velvet?FLinearColor(1.47f,.89f,1.23f):PearlLight;
    auto Add=[&](const TCHAR* Key,FVector At,bool Shadow,TWeakObjectPtr<UMaterialInstanceDynamic>* Signal=nullptr,
                 const TArray<FTransform>* Group=nullptr,FLinearColor Hue=PearlLight)->USceneComponent*{
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetRelativeLocation(At);
        Mesh->SetVisibleInRayTracing(false);
        if(Group){
            if(!RailArt::Batch(Mesh,Key,Hue,0.f,*Group))Loaded=false;
        }else{
            auto* Material=RailArt::Load(Mesh,Key,Hue,0.f,Shadow);
            if(Signal){*Signal=Material;if(!Material)Loaded=false;}
        }
        if(!Mesh->GetNumSections()){
            Loaded=false;Mesh->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Opera fixture missing %s"),Key);return nullptr;
        }
        ++Count;Sections+=Mesh->GetNumSections();
        Mesh->SetCastShadow(Shadow);Mesh->RegisterComponent();
        return Mesh;
    };

    TArray<FTransform> Chunk;
    for(int K=0;K<DecorCount;++K){
        const bool Shadow=K==Karst||K==Grotto||K==Kiosk||K==Spire||K==Marquee||K==Nave||
            K==Partition||K==Support||K==Tribune||K==Choir||K==Winch||K==Box;
        const auto& List=Gallery.Parts[K];
        const auto Hue=K==Twig||K==Stipe||K==Prism?ReefLight:K==Lamp||K==Entrance?HouseLight:TrimLight;
        for(int N=0;N<List.Num();N+=Sizes[K]){
            Chunk.Reset();Chunk.Append(List.GetData()+N,FMath::Min(Sizes[K],List.Num()-N));
            Add(Keys[K],FVector::ZeroVector,Shadow,nullptr,&Chunk,Hue);
        }
    }
    for(int K=0;K<3;++K){
        Seal(Owner,*this,K);
        Door[K]=Add(TEXT("opera_door"),Site.Gate[K],true);
        Lock[K]=Add(TEXT("opera_lock"),Site.Gate[K]+FVector(0,0,307),false,&Face[K]);
        if(Door[K].IsValid())Door[K]->SetRelativeRotation(GateYaw(K));
        if(auto* L=Lock[K].Get()){L->SetRelativeRotation(GateYaw(K));L->SetRelativeScale3D(FVector(.92,1.,1.));}
    }
    for(int I=0;I<4;++I){
        Add(TEXT("opera_badge"),Site.Goal[I]+FVector(0,0,7),false,&Spot[I]);
        Relic[I]=Add(TEXT("opera_irispoint"),Site.Secret[I]+FVector(0,0,116),false,&Hidden[I]);
        Loops[I].Begin(Owner,608+I,Site.Landing[I]+FRotator(0,Site.Yaw[I],0).Vector()*1950.+FVector(0,0,277),.14f,6420.f);
    }
    for(auto P:Site.Prelude){
        TWeakObjectPtr<UMaterialInstanceDynamic> Guide;
        if(auto* Sigil=Add(TEXT("opera_badge"),P+FVector(0,0,6),false,&Guide)){
            Sigil->SetRelativeScale3D(FVector(.84,.84,1.));
            Tint(Guide,Violet*.44f);
        }
    }
    auto Hang=[&](const TArray<FTransform>& Poses,const TCHAR* Key,TArray<TWeakObjectPtr<USceneComponent>>& Drawn,TArray<FTransform>& Offsets){
        for(auto In:Poses){
            if(auto* Prop=Add(Key,In.GetLocation(),false)){
                Prop->SetRelativeTransform(In);
                Drawn.Add(Prop);Offsets.Add(In);
            }
        }
    };
    Hang(Gallery.Banners,TEXT("opera_banner"),Cloth,Staves);
    Hang(Gallery.Drums,TEXT("opera_drum"),Reels,Shafts);
    Hang(Gallery.Glows,TEXT("opera_surf"),Foam,FoamAt);
    const FVector P=Gallery.Chandelier-FVector(0,0,100);
    Hub=Add(TEXT("opera_mandala"),P,false,&Wheel);
    Crown=Add(TEXT("opera_crown"),P+FVector(0,0,520),false,nullptr,nullptr,Dusk);
    Clapper=Add(TEXT("opera_clapper"),P,false,nullptr,nullptr,Dusk);
    Basket=Add(TEXT("opera_basket"),Gallery.Lift-FVector(0,0,540),true);
    Aperture=Add(TEXT("opera_lunette"),FVector(-8670,5120,2580),false,&Glow);
    if(auto* Lens=Aperture.Get())Lens->SetRelativeScale3D({1.2,1.28,1.28});
    if(auto* Shield=Add(TEXT("opera_vellum"),FVector(-8710,5120,1730),false,&Point))
        Shield->SetRelativeScale3D({1.32,1.92,1.92});
    Add(TEXT("opera_goblet"),Site.Exit+FVector(0,0,6),false,&Trophy);
    Chest=Add(TEXT("opera_drawer"),Site.Chest+FVector(0,0,4),false,&Coffer);
    Lid=Add(TEXT("opera_lid"),Site.Chest+FVector(-57,0,59),false);
    for(int J=0;J<Gallery.Lanterns.Num();++J){
        const FVector At=Gallery.Lanterns[J];
        Practical(Owner,At,(J%3==0)?ReefLight:HouseLight,At.Z<400.?1050.f:1390.f,At.Z<400.?3200.f:4400.f);
    }
    for(int I=0;I<2;++I){
        const double D=I==0?-1.:1.;
        Rim[I]=Practical(Owner,{-7950,5120.+D*1340.,1920.},I==0?Glass:Wine,1640.f,0.f);
    }
    if(FluxAir::Mode()){
        const FVector Places[]={
            {-8720,-4720,4.1},{-9290,-6070,4.1},{-8640,-7240,4.1},{-8360,-2630,4.1},
            {-6850,-3520,2.8},{-5740,-6080,2.8},{-3640,-4660,4.1},{-7780,-8010,4.1},
            {2070,6470,4.1},{7400,2210,4.1},{3330,700,4.1},{5420,630,4.1},
            {-4170,2410,1031.},{-3490,7920,1031.}
        };
        for(FVector Pos:Places){
            TWeakObjectPtr<UMaterialInstanceDynamic> TintKey;
            if(auto* H=Add(TEXT("opera_echo"),Pos,false,&TintKey)){
                Glints.Add(H);SprayLight.Add(TintKey);
                GlintAt.Emplace(FQuat::Identity,Pos,FVector(1.));
            }
        }
    }
    SaltAir(Owner,*this);
    Tick(Owner->GetWorld(),0.f);
}

void FStage::Change(UWorld* World,int32 Cleared,int32 SecretsMask,bool RewardReady)
{
    const int Target=FMath::Max(Done,FMath::Clamp(Cleared,0,4));
    const bool Reveal=Target==4&&RewardReady;
    if(Target==Done&&Found==(SecretsMask&15)&&Prize==Reveal)return;
    Found=SecretsMask&15;
    Prize=Reveal;
    const bool Restore=Time<.12;
    for(int I=Done;I<Target&&I<3;++I){
        LiftAt[I]=Time-(Restore?2.:0.);
        if(!Restore&&I==Done)FluxWorldSound(World,612,Site.Gate[I]+FVector(0,0,186),.6f,5610.f);
    }
    if(Target==4&&Done<4){
        Reverb=Time-(Restore?4.:0.);
        if(!Restore)FluxWorldSound(World,615,Site.Boss+FVector(0,0,750),.65f,7790.f);
    }
    Done=Target;
    Next=Time;
    Tick(World,0.f);
}

void FStage::Tick(UWorld* World,float Dt)
{
    using namespace Wings;
    using namespace TheatreClock;
    auto* Player=CastMember(World);
    const bool Playing=InPlay(Player);
    const FVector View=Player?Player->GetActorLocation():Site.Arrival;
    const double Gain=Player?.49+.0051*Player->OutputCab.Applied.Flash:1.;
    const double Motion=Player?.22+.78*FMath::Clamp(double(Player->Tune[6]),0.,1.):1.;
    for(auto& Loop:Loops)Loop.Feed();
    Time+=Dt;Wind+=double(Dt)*Motion;
    const double Victory=Done==4?After(Time-Reverb):0.;
    bool Rebuild=false;
    for(int I=0;I<3;++I){
        const bool Lifting=Done>I;
        const double T=Lifting?Time-LiftAt[I]:0.;
        if(Lifting&&Phase[I]<696.){
            const double Z=Slide(T);
            if(Z!=Phase[I]){
                Phase[I]=Z;
                if(auto* C=Block[I].Get()){
                    C->UpdateInstanceTransform(0,SlabAt(Site,I,Z),false,true,true);
                    if(Z>=696.)C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
                if(auto* Piece=Door[I].Get())Piece->SetRelativeLocation(Site.Gate[I]+FVector(0,0,Z));
            }
            if(auto* Piece=Lock[I].Get()){
                Piece->SetRelativeLocationAndRotation(Site.Gate[I]+FVector(0,0,Z+307.),
                    GateYaw(I)*FRotator(0,0,Latch(T)).Quaternion());
            }
            if(!Unlocked[I]&&Pass(T)){
                Unlocked[I]=true;
                Rebuild=true;
                if(T<1.6)FluxWorldSound(World,613,Site.Gate[I]+FVector(0,0,Z),.54f,5200.f);
            }
        }
        if(!Ready||(Lifting&&T<1.5)||Dt==0.f)Tint(Face[I],(Lifting?Glass:Wine)*float(Gain*LockPower(T)));
    }
    if(Rebuild&&Player){
        Player->Nav.Init(World);
        Player->Nav.Update(View);
        Player->Flow=0;
    }
    if(Playing&&Time>=Spray){
        const int I=FMath::Min(Done,3);
        const auto& Where=Site.Spawn[I][int(Time*.52)%6];
        if(Done!=3)FluxWorldSound(World,614,Where+FVector(0,0,363),.21f,4480.f);
        Spray=Time+15.+4.*Salt(I+int(Time),2);
    }
    if(Time<Next&&Ready)return;
    const double Frame=1./(Level==1?24.:45.);
    Next=Time+Frame-Part(Time/Frame)*Frame;
    Ready=true;
    Release=Victory;
    const double W=Wind;
    const double Heave=Hoist(W);
    for(int I=0;I<4;++I){
        const bool Lit=I==Done;
        Tint(Spot[I],(Lit?Glass:I<Done?Violet:Dusk)*float(Gain*(Lit?1.1+.28*Glance(W,I):.32)));
        const bool Seen=(Found&(1<<I))!=0;
        Tint(Hidden[I],Amber*float(Gain*(.77+.25*Glance(W,I))));
        if(auto* H=Relic[I].Get()){
            const bool Show=!Seen&&FVector::DistSquared(View,Site.Secret[I]+FVector(0,0,98))>95.*95.;
            if(H->IsVisible()!=Show)H->SetVisibility(Show);
            if(Show)H->SetRelativeLocationAndRotation(Site.Secret[I]+FVector(0,0,116.+8.*std::sin(W+I)),
                FRotator(0,40.*W+41.*I,0));
        }
    }
    // The boss silhouette and all of its attack lamps take precedence.
    // Keep every large luminous surface behind and above it midnight blue.
    const float F=float(Gain);
    const auto Finish=[&](FLinearColor Warm){return (Dusk*float(1.-Victory)+Warm*float(Victory))*F;};
    Tint(Glow,Finish(PearlLight*1.1f));Tint(Point,Finish(Amber*.95f));
    Tint(Wheel,Finish(Glass*.8f));Tint(Trophy,Finish(Amber*1.4f));
    Tint(Coffer,Glass*F);
    for(auto& L:Rim)if(auto* P=L.Get())P->SetIntensity(float(Victory*Gain*8200.));
    if(auto* P=Aperture.Get())P->SetRelativeRotation(FRotator(0,0,W*.97+Victory*27.));
    if(auto* P=Hub.Get())P->SetRelativeRotation(FRotator(0,W*4.1+Victory*24.,0));
    if(auto* P=Crown.Get())P->SetRelativeRotation(FRotator(0,-W*2.7,0));
    if(auto* P=Clapper.Get())P->SetRelativeRotation(FRotator(0,0,std::sin(.67*W)*3.+Victory*5.));
    if(auto* P=Basket.Get())P->SetRelativeLocation(FVector(5120.+Traverse(W),5150.,1940.+60.*Heave));
    const bool Offer=Prize&&FVector::DistSquared(View,Site.Chest+FVector(0,0,98))>90.*90.;
    if(auto* P=Chest.Get())if(P->IsVisible()!=Offer)P->SetVisibility(Offer);
    if(auto* P=Lid.Get()){
        if(P->IsVisible()!=Offer)P->SetVisibility(Offer);
        if(Offer)P->SetRelativeRotation(FRotator(36.*Victory,0,0));
    }


    for(int I=0;I<Cloth.Num();++I)if(auto* H=Cloth[I].Get()){
        H->SetRelativeRotation(Staves[I].GetRotation()*FRotator(TheatreClock::Cloth(W,I),0,0).Quaternion());
    }
    for(int I=0;I<Reels.Num();++I)if(auto* H=Reels[I].Get()){
        const double Angle=(I%2?-1.:1.)*(125.*Heave+24.*Victory);
        H->SetRelativeRotation(Shafts[I].GetRotation()*FRotator(0,0,Angle).Quaternion());
    }
    for(int I=0;I<Foam.Num();++I)if(auto* H=Foam[I].Get()){
        const double T=W+.72*I;
        H->SetRelativeLocation(FoamAt[I].GetLocation()+FVector(9.*std::sin(.59*T),26.*std::cos(.36*T),Tide(T)));
    }
    for(int I=0;I<Glints.Num();++I)if(auto* H=Glints[I].Get()){
        const double A=Glance(W,I);
        const auto At=GlintAt[I].GetLocation();
        const double L=Ease((3890.-FVector::Dist2D(View,At))/1110.);
        if(H->IsVisible()!=(L>0.))H->SetVisibility(L>0.);
        if(L<=0.)continue;
        const double PhaseAngle=W*.43+I*.91;
        H->SetRelativeLocationAndRotation(At+FVector(26.*std::sin(PhaseAngle),14.*std::cos(PhaseAngle),0),
            FRotator(0,33.*I+17.*std::sin(PhaseAngle),0));
        H->SetRelativeScale3D(FVector(.91+.24*A,1.14-.34*A,1.));
        Tint(SprayLight[I],Glass*float(Gain*(.12+.31*A)*L*(I>=12?.46:1.)));
    }
    if(Level>0&&Player&&Time>=Pulse){
        Pulse=Time+1./(Level>1?25.:14.);
        AirStep(*this,Player->GetPawnViewLocation(),Player->GetControlRotation().Vector(),Player->Aim,Gain);
    }
}
void FStage::Hush()
{
    for(auto& Loop:Loops)Loop.Voice.Reset();
}
}
