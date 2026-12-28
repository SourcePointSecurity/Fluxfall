#include "PassageWorks.h"
#include "PassageMeshes.h"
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


namespace PassagePlan
{
const TCHAR* Name(int32 Destination)
{
    switch(Destination){
    case 0:return TEXT("Bellweather Rise");
    case 1:return TEXT("Ochre Falls");
    case 2:return TEXT("Neon Night Market");
    default:return TEXT("Passages");
    }
}

void FRunner::Tint(FLinearColor Color) const
{
    if(auto* Mat=Light.Get())Mat->SetVectorParameterValue(TEXT("Color"),Color);
}

namespace Riggers
{
static const FLinearColor RimTone[]={{1.61f,1.17f,.49f},{.33f,1.13f,.96f},{.17f,.83f,1.37f}};
static const FLinearColor Accent[]={{.23f,.69f,.78f},{1.35f,.68f,.22f},{1.41f,.12f,.45f}};
static const FLinearColor Jewel(.21f,1.46f,1.23f),Crown(1.76f,.87f,.21f),Quiet(.06f,.15f,.23f);
inline double Ease(double T){return T<=0.?0.:T>=1.?1.:T*T*(3.-2.*T);}
inline double Part(double T){return T-std::floor(T);}
inline double Salt(int I,int Stream)
{
    uint32 V=uint32(I)*747796405u+uint32(Stream)*2891336453u;
    V=((V>>((V>>28u)+4u))^V)*277803737u;
    return double((V>>22u)^V)/4294967296.;
}
static AField* CastMember(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    return PC?Cast<AField>(PC->GetPawn()):nullptr;
}
static bool InPlay(AField* F)
{
    return F&&F->Ready&&!F->Dead&&!F->Chart&&!F->Menu&&!F->Clear&&F->Wait<=0.f;
}

static FQuat Facing(const FSite& Site)
{
    return FRotator(0.,Site.Yaw[1],0.).Quaternion();
}
static FTransform SlabAt(const FSite& Site,int K,double Slide)
{
    const auto Aim=Facing(Site);
    const auto At=Site.Gate+Aim.RotateVector({0,(K==0?-1.:1.)*(260.+Slide*534.),340.});
    return FTransform(Aim,At,FVector(2.4,5.2,6.8));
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
static void Drizzle(AActor* Owner,FStage& Rig)
{
    if(!FluxAir::Mode()||!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Paint||!Plane)return;
    Rig.Level=FluxAir::Mode();
    for(int K=0;K<3;++K){
        auto* M=UMaterialInstanceDynamic::Create(Paint,Owner);
        if(!M)continue;
        M->SetVectorParameterValue(TEXT("TintA"),K==1?Accent[Rig.Site.Destination()]:RimTone[Rig.Site.Destination()]);
        M->SetVectorParameterValue(TEXT("TintB"),K==1?RimTone[Rig.Site.Destination()]:FLinearColor(.49f,.62f,.85f));
        M->SetScalarParameterValue(TEXT("Glyph"),K==0?0.f:K==1?1.f:2.f);
        auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Plane);C->SetMaterial(0,M);
        C->SetCastShadow(false);C->SetVisibleInRayTracing(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
        C->SetNumCustomDataFloats(2);
        const int N=(Rig.Level==1?1:2)*(K==0?61:K==1?42:19);
        Rig.Rain[K].Init(FTransform::Identity,N);
        Rig.Data[K].Init(0.f,2*N);
        C->AddInstances(Rig.Rain[K],false,false,false);
        C->RegisterComponent();Rig.Mist[K]=C;
    }
}


static double Altitude(const FSite& S,double X,double Y)
{
    // Heights are measured at the top surface so neither descending rain
    // nor its splash is spawned in the passage below the market.
    const int D=S.Destination();
    for(const auto& Span:S.Ramps){
        const auto Delta=Span.High-Span.Low;
        const auto LX=X-Span.Low.X,LY=Y-Span.Low.Y;
        const double A=(LX*Delta.X+LY*Delta.Y)/(2048.*2048.);
        if(A>=0.&&A<=1.&&std::abs(LX*Delta.Y-LY*Delta.X)<2048.*482.)return A*512.;
    }
    if(D==0)return Y>=0.||X>= -1024.?512.:0.;
    if(D==1)return Y>=0.||X>=0.?512.:0.;
    return X<=-3072.?512.:0.;
}

static void AirStep(FStage& Rig,FVector EyePos,FVector Look,float Zoom,double LightGain)
{
    const double T=Rig.Wind;
    const int D=Rig.Site.Destination();
    const auto& Site=Rig.Site;
    // A torus follows the eye, yet the trails stay in world space as the camera pans.
    for(int K=0;K<3;++K){
        auto* Batch=Rig.Mist[K].Get();
        if(!Batch)continue;
        auto& P=Rig.Rain[K];auto& Values=Rig.Data[K];
        for(int J=0;J<P.Num();++J){
            const int Seed=J*251+K*389;
            const double H=Salt(Seed,137),A=Salt(Seed,911),B=Salt(Seed,499);
            const double V=Part(H+T*(D==2?1.24+.28*A:D==0?.162+.08*B:.263+.1*A));
            const double Reach=K==2?3840.:5370.;
            auto Wrap=[Reach](double Value,double E){return E+Reach*(Part((Value-E)/Reach+.5)-.5);};
            const double Drift=K==2?0.:D==0?T*154.:D==1?T*281.:112.*V;
            const double Sway=K==2?0.:D==2?-36.*V:86.*std::sin(T*2.+A*419.);
            const double X=Wrap(A*Reach+Drift,EyePos.X),Y=Wrap(B*Reach+Sway,EyePos.Y);
            double Ground=Altitude(Site,X,Y);
            const bool Hall=D==1&&Y>3510.&&Y<7640.&&X> -8100.&&X< -1010.;
            const bool Eaves=D==2&&X>=-3072.&&X< -670.&&std::abs(Y+7260.-2650.*std::round((Y+7260.)/2650.))<275.;
            if(Hall||Eaves)Ground=2380.;
            double Spin=0.,Z=Ground,Strength=0.;
            FVector Scale(1.);
            if(K==0){
                // Long ribbons of spindrift, winnowed grit or a fine slant of rain.
                Z+=D==1?31.+503.*V:128.+1500.*(1.-V);
                Spin=D==0?73.:D==1?81.:-3.;
                Scale=FVector(D==2?.052:.113,D==2?.92:.35+.27*A,1.);
                Strength=D==2?.223:D==0?.16:.21;
            }else if(K==1){
                Z+=D==2?22.+98.*std::sin(3.14159*V):59.+770.*(1.-V);
                const double Size=D==2?.046:.069+.078*H;
                Scale=FVector(Size,Size,1.);Spin=72.*T+91.*B;
                Strength=D==2?.20:.37;
            }else{
                Z+=7.7;
                const double Radius=D==2?.20+.56*V:.6+1.5*V;
                Scale=FVector(Radius,Radius,1.);
                Strength=D==2?.24:.077;
                if(Ground>600.||(Ground>.1&&Ground<511.))Strength=0.;
            }
            const FVector At(X,Y,Z);
            const FVector To=At-EyePos;
            const double Len=To.Size();
            const double Center=Len>.01?FVector::DotProduct(To,Look)/Len:0.;
            const double Fade=Ease((Len-197.)/335.)*Ease((Reach*.49-Len)/570.)*(1.-Ease((Center-.93)/.065));
            const auto Q=K==2?FQuat::Identity:FRotator(0,To.Rotation().Yaw+90.,90.).Quaternion()*FRotator(0,Spin,0).Quaternion();
            P[J]=FTransform(Q,At,Scale);Values[J*2]=float(4.*V*(1.-V)*Strength*LightGain*Fade*(1.-.84*Zoom));
            Values[J*2+1]=K==0?.08f:float(H*.56);
        }
        Batch->SetCustomData(0,P.Num()-1,MakeArrayView(Values),false);
        Batch->BatchUpdateInstancesTransforms(0,P,false,true,true);
    }
}
}

void FStage::Build(AActor* Owner,const FKit& Kit)
{
    using namespace Riggers;
    Site=Kit.S;Left=Kit.Left;Right=Kit.Right;Study=Kit.Study;
    const int D=Site.Destination();
    Drive=2.+Site.Variant();
    auto Add=[&](const TCHAR* Nameplate,const FTransform& At,FLinearColor Hue,bool Shadow,
                 FRunner* Moving,const TArray<FTransform>* Batch){
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetRelativeTransform(At);
        Mesh->SetVisibleInRayTracing(false);
        if(Batch){
            if(!RailArt::Batch(Mesh,Nameplate,Hue,0.f,*Batch))Loaded=false;
        }else if(Moving){
            Moving->Light=RailArt::Load(Mesh,Nameplate,Hue,0.f,Shadow);
            Moving->Mesh=Mesh;Moving->Socket=At;
        }
        if(!Mesh->GetNumSections()){
            Loaded=false;
            UE_LOG(LogTemp,Warning,TEXT("Passages missing %s"),Nameplate);
            Mesh->DestroyComponent();return;
        }
        ++Count;Sections+=Mesh->GetNumSections();
        Mesh->SetCastShadow(Shadow);
        Mesh->RegisterComponent();
    };
    TArray<FTransform> Chunk;
    for(int I=0;I<StaticCount;++I){
        const auto& List=Kit.Parts[I];
        const bool Shade=I==House||I==Tree||I==Station||I==Shrine||I==Roof||
            I==Wares||I==Barrier||I==Crate||I==Span||I==Portal||I==Column;
        const int N=PassageParts::Caps[D][I];
        for(int J=0;J<List.Num();J+=N){
            Chunk.Reset();Chunk.Append(List.GetData()+J,FMath::Min(N,List.Num()-J));
            const bool Contrast=I==Crest||I==Lamp||I==Sign||I==Cliff||I==Window;
            auto Hue=Contrast?Accent[D]:RimTone[D];
            if(I==Tile||I==Runner||I==Trace||I==Tread||I==Edge)Hue*=.29f;
            Add(PassageParts::Fixed[D][I],FTransform::Identity,Hue,Shade,nullptr,&Chunk);
        }
    }
    auto Motion=[&](EMotion Kind,const FTransform& X){
        auto& M=Units[Kind].AddDefaulted_GetRef();
        Add(PassageParts::Moving[D][Kind],X,RimTone[D],
            Kind==Vehicle||Kind==Array||Kind==Rotor||Kind==Door,&M,nullptr);
        if((Kind==Vehicle||Kind==Clue||Kind==Door||Kind==Disc||Kind==Key||
            Kind==Coffer||Kind==Terminal||Kind==Ripple||(Kind==Rotor&&D==2))&&!M.Light.IsValid())Loaded=false;
    };
    for(int I=0;I<MotionCount;++I)for(const auto& Slot:Kit.Motors[I])Motion(EMotion(I),Slot);
    for(int J=0;J<2;++J){
        Seal(Owner,*this,J);
        const auto DoorAt=SlabAt(Site,J,0.);
        Motion(Door,FTransform(DoorAt.GetRotation(),DoorAt.GetLocation()-FVector(0,0,340.)));
    }
    const auto Q=Facing(Site)*FRotator(0,180,0).Quaternion();
    for(auto Base:Site.Switch){
        Motion(Disc,FTransform(FQuat::Identity,Base+FVector(0,0,5.)));
        Motion(Clue,FTransform(FRotator(0,180,0).Quaternion(),Base+FVector(0,0,150.)));
    }
    Motion(Key,FTransform(FRotator(0,180,0).Quaternion(),Site.Secret+FVector(0,0,92)));
    Motion(Coffer,FTransform(Q,Site.Chest+FVector(0,0,1.5)));
    Motion(Lid,FTransform(Q,Site.Chest+Q.RotateVector({-65.,0,79.5})));
    Motion(Terminal,FTransform(Q,Site.Exit+FVector(0,0,5.)));
    if(FluxAir::Mode()){
        for(int I=0;I<Kit.Lamps.Num()&&I<12;++I){
            const auto P=Kit.Lamps[I];
            const double Floor=Altitude(Site,P.X,P.Y);
            const FVector At(P.X,P.Y,Floor+10.+I*.12);
            Motion(Ripple,FTransform(FRotator(0,D==2?0.:33.*I,0).Quaternion(),At));
        }
    }
    // Three small shadowless practicals; no light follows the player.
    const int32 Indices[]={0,Kit.Lamps.Num()/2,Kit.Lamps.Num()-1};
    for(int K=0;K<3;++K){
        int32 I=Indices[K];
        if(Kit.Lamps.IsValidIndex(I)){
            const auto At=Kit.Lamps[I];
            Practical(Owner,At,K==1?RimTone[D]:Accent[D],D==2?1020.f:847.f,D==2?1140.f:750.f);
        }
    }
    if(D==2)Practical(Owner,Site.Secret+FVector(0,91,295),Accent[D],747.f,689.f);
    Drizzle(Owner,*this);
    Loop.Begin(Owner,646+6*D,Site.Gate+FVector(0,0,430),.14f,18200.f);
    Tick(Owner->GetWorld(),0.f);
}

void FStage::Change(UWorld* World,int32 SwitchMask,bool Heroic,bool OpenGate,bool RewardReady)
{
    const int NewMask=SwitchMask&7;
    if(Mask==NewMask&&Charged==Heroic&&(!OpenGate||Latched)&&RewardReady==Prize)return;
    const bool Restore=Time<.12;
    const bool Audible=!Restore&&Riggers::InPlay(Riggers::CastMember(World));
    const int Base=646+Site.Destination()*6;
    if(Audible){
        if(Heroic&&!Charged)FluxWorldSound(World,Base+5,Site.Secret+FVector(0,0,124),.56f,4160.f);
        for(int I=0;I<3;++I)if(((NewMask&~Mask)&(1<<I))!=0){
            FluxWorldSound(World,Base+3,Site.Switch[I]+FVector(0,0,132),.48f,4810.f);break;
        }
    }
    if(OpenGate&&!Latched){
        Latched=true;Opening=Time-(Restore?2.:0.);
        if(Audible)FluxWorldSound(World,Base+4,Site.Gate+FVector(0,0,234),.67f,7320.f);
    }
    if(!Prize&&RewardReady)End=Time-(Restore?2.:0.);
    Mask=NewMask;Charged=Heroic;Prize=RewardReady;
    Next=Time;
    Tick(World,0.f);
}

void FStage::Tick(UWorld* World,float Dt)
{
    using namespace Riggers;
    auto* Player=CastMember(World);
    const bool Playing=InPlay(Player);
    const FVector View=Player?Player->GetActorLocation():Site.Arrive;
    const auto Speed=Player?.26+.74*FMath::Clamp(double(Player->Tune[6]),0.,1.):1.;
    const auto Gain=Player?.48+.0052*Player->OutputCab.Applied.Flash:1.;
    const int D=Site.Destination(),Base=646+6*D;
    Loop.Feed();
    Time+=Dt;Wind+=Dt*Speed;Drive+=Dt*(.45+.55*Speed)*(Charged?1.18:1.);
    if(Latched&&!Unlocked){
        const double Gap=FClock::Gap(Time-Opening);
        if(Slide!=Gap){
            Slide=Gap;
            for(int I=0;I<2;++I){
                const auto At=SlabAt(Site,I,Slide);
                if(auto* Gate=Block[I].Get()){
                    Gate->UpdateInstanceTransform(0,At,false,true,true);
                    if(Slide>=1.)Gate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
                auto& Leaf=Units[Door][I];
                if(auto* H=Leaf.Mesh.Get())H->SetRelativeLocation(At.GetLocation()-FVector(0,0,340.));
            }
        }
        if(Slide>=1.){
            Unlocked=true;
            if(Player){
                Player->Nav.Init(World);Player->Nav.Update(View);Player->Flow=0;
            }
        }
    }
    if(Time<Next&&Dt!=0.f)return;
    const double Frame=1./(Level==1?24.:48.);
    Next=Time+Frame-Part(Time/Frame)*Frame;
    const double Pace=Drive;
    const double W=Wind;
    const auto Light=Charged?Crown:Jewel;
    const auto Rest=Quiet*float(Gain);
    for(auto& Leaf:Units[Door])Leaf.Tint((Latched?Light:Accent[D])*float(.68*Gain));
    // The trams share one rope. Differentiating their sag keeps the two
    // ends of the carriage level with the line even on the return run.
    const auto Delta=Right-Left;
    const double Yaw=D==0?0.:90.;
    const double RopeLength=Delta.Size2D();
    const auto Normal=FRotator(0,Yaw,0).Quaternion().GetAxisY();
    for(int J=0;J<Units[Vehicle].Num();++J){
        auto& Car=Units[Vehicle][J];
        const double U=FClock::Trip(D,Pace,J);
        const auto At=Left+Delta*U+Normal*(J==0?-FClock::Spread:FClock::Spread)-FVector(0,0,FClock::Sag(D,U));
        const auto Tilt=FClock::Grade(D,U,RopeLength,Delta.Z)*(J==0?1.:-1.);
        if(auto* H=Car.Mesh.Get())
            H->SetRelativeLocationAndRotation(At,FRotator(Tilt,Yaw+J*180.,D==2?0.:1.62*std::sin(1.77*W+J)));
        Car.Tint((Charged?Crown:Accent[D])*float(.92*Gain));
        if(Playing&&Time-LastPass>FClock::Duration(D)*.42&&FVector::DistSquared2D(View,At)<2810.*2810.){
            LastPass=Time;
            FluxWorldSound(World,Base+1,At-FVector(0,0,450),.39f,7110.f);
        }
    }
    for(auto& M:Units[Spool])if(auto* H=M.Mesh.Get()){
        const double Spin=690.*std::cos(Pace*FClock::Tau/FClock::Duration(D));
        H->SetRelativeRotation(M.Socket.GetRotation()*FRotator(0,0,Spin).Quaternion());
    }
    for(auto& M:Units[Rotor])if(auto* H=M.Mesh.Get()){
        const auto Angle=D==0?FRotator(0,13.*Pace,0):FRotator(0,0,(D==1?9.:24.)*Pace);
        H->SetRelativeRotation(M.Socket.GetRotation()*Angle.Quaternion());
        if(D==2)M.Tint((Prize?Light:Accent[2])*float(.91*Gain));
    }
    for(int I=0;I<Units[Flap].Num();++I){
        auto& M=Units[Flap][I];
        if(auto* H=M.Mesh.Get()){
            const double Phase=W*1.81+I*3.64;
            const double Lift=4.2+2.1*std::sin(Phase)+1.93*std::cos(1.7*Phase);
            H->SetRelativeRotation(M.Socket.GetRotation()*FRotator(Lift,0.,1.7*std::cos(Phase)).Quaternion());
        }
    }
    for(int I=0;I<3;++I){
        auto& Gem=Units[Clue][I];auto& Pad=Units[Disc][I];
        const bool Done=(Mask&(1<<I))!=0;
        const double Radius=FVector::Dist(View,Gem.Socket.GetLocation());
        const double Clarity=Ease((Radius-62.)/160.);
        const double Phase=W*1.32+I*1.67;
        Pad.Tint((Done?Light:RimTone[D])*float((Done?.54:.82)*Gain));
        Gem.Tint(Done?Rest:Light*float(Gain*(1.01+.11*std::sin(Phase))));
        if(auto* H=Gem.Mesh.Get()){
            const bool Show=!Done&&Clarity>.11;
            if(H->IsVisible()!=Show)H->SetVisibility(Show);
            if(Show){
                // Always centred on the shootable volume.
                H->SetRelativeRotation(FRotator(0,180.+21.*std::sin(Phase),7.*std::cos(Phase)));
                H->SetRelativeScale3D(FVector(.78*Clarity));
            }
        }
    }
    auto& Sigil=Units[Key][0];
    if(auto* H=Sigil.Mesh.Get()){
        const auto At=Sigil.Socket.GetLocation();
        const bool Show=!Charged&&FVector::DistSquared(At,View)>33.*33.;
        const double RangeScale=.42+.48*Ease((FVector::Dist(At,View)-34.)/138.);
        if(Show)H->SetRelativeScale3D(FVector(RangeScale));
        if(H->IsVisible()!=Show)H->SetVisibility(Show);
        if(Show)H->SetRelativeLocationAndRotation(At+FVector(0,0,9.*std::sin(1.84*W)),FRotator(0,180.+42.*W,0));
    }
    Sigil.Tint(Crown*float(.57*Gain));
    const double Victory=Prize?Ease((Time-End)/1.24):0.;
    auto& Hatch=Units[Lid][0];
    if(auto* H=Hatch.Mesh.Get())H->SetRelativeRotation(Hatch.Socket.GetRotation()*FRotator(106.*Victory,0,0).Quaternion());
    Units[Coffer][0].Tint(Prize?Crown*float(1.17*Gain):Rest);
    Units[Terminal][0].Tint(Prize?Jewel*float(.91*Gain):Rest);

    for(int I=0;I<Units[Ripple].Num();++I){
        auto& M=Units[Ripple][I];
        if(auto* H=M.Mesh.Get()){
            const auto At=M.Socket.GetLocation();
            const auto Distance=FVector::Dist(At,View);
            const double L=Ease((Distance-87.)/195.)*Ease((4160.-Distance)/1210.);
            if(H->IsVisible()!=(L>0.))H->SetVisibility(L>0.);
            if(L<=0.)continue;
            const double Shift=W*.79+I*4.1;
            if(D==2){
                H->SetRelativeScale3D(FVector(.77+.26*std::cos(Shift),1.+.26*std::sin(Shift),.71));
                H->SetRelativeLocation(At+FVector(8.*std::sin(Shift),8.*std::cos(Shift),0));
            }else H->SetRelativeRotation(FRotator(0.,39.*I+12.*std::cos(Shift),0.));
            M.Tint((I%2?RimTone[D]:Accent[D])*float((D==2?.19:.098)*Gain*L*(.81+.16*std::cos(Shift))));
        }
    }
    if(Playing&&Time>=NextIdle){
        const auto Source=Unlocked?Site.Exit:Study;
        if(FVector::DistSquared2D(View,Source)<3900.*3900.){
            FluxWorldSound(World,Base+2,Source+FVector(0,0,267),.23f,4250.f);
            NextIdle=Time+16.+5.*Salt(Site.Id,int(Time));
        }else NextIdle=Time+2.1;
    }
    if(Level>0&&Player&&Time>=Pulse){
        Pulse=Time+1./(Level>1?28.:16.);
        AirStep(*this,Player->GetPawnViewLocation(),Player->GetControlRotation().Vector(),Player->Aim,Gain);
    }
}
}
