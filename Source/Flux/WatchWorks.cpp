#include "WatchWorks.h"
#include "WatchMeshes.h"
#include "RailArt.h"
#include "Field.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Fathom.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"


namespace WatchPlan
{
const TCHAR* Name(int32 Destination)
{
    switch(Destination){
    case 0:return TEXT("Storm Mill");
    case 1:return TEXT("Jade Bell");
    case 2:return TEXT("Brass Citadel");
    default:return TEXT("Redoubt");
    }
}

void FRunner::Tint(FLinearColor Color) const
{
    if(TintCache.Equals(Color,.003f))return;
    if(auto* Mat=Light.Get()){
        Mat->SetVectorParameterValue(TEXT("Color"),Color);
        TintCache=Color;
    }
}

namespace Riggers
{
static const FLinearColor RimTone[]={{1.22f,1.01f,.68f},{.29f,1.14f,.87f},{1.22f,.56f,.19f}};
static const FLinearColor Accent[]={{.33f,.81f,.78f},{1.03f,.75f,.29f},{.39f,.81f,.95f}};
static const FLinearColor Jade(.24f,1.52f,1.15f),Flame(1.91f,.74f,.16f),Quiet(.072f,.17f,.235f);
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
        M->SetVectorParameterValue(TEXT("TintA"),K==1?Accent[Rig.Site.Id]:RimTone[Rig.Site.Id]);
        M->SetVectorParameterValue(TEXT("TintB"),K==1?RimTone[Rig.Site.Id]:FLinearColor(.49f,.62f,.85f));
        M->SetScalarParameterValue(TEXT("Glyph"),K==0?0.f:K==1?1.f:2.f);
        auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);
        C->SetupAttachment(Owner->GetRootComponent());C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Plane);C->SetMaterial(0,M);
        C->SetCastShadow(false);C->SetVisibleInRayTracing(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
        C->SetNumCustomDataFloats(2);
        const int N=(Rig.Level==1?1:2)*(K==0?48:K==1?36:14);
        Rig.Rain[K].Init(FTransform::Identity,N);
        Rig.Data[K].Init(0.f,2*N);
        C->AddInstances(Rig.Rain[K],false,false,false);
        C->RegisterComponent();Rig.Mist[K]=C;
    }
}


static double Altitude(const FSite& S,double X,double Y)
{
    // Use top surfaces for squalls. The sheltered bridge has a second
    // walkable surface directly beneath it, which never receives spindrift.
    if((S.Id==0&&X*Y>0.&&std::abs(X)>3072.&&std::abs(Y)>3072.&&std::abs(X)<7168.&&std::abs(Y)<7168.)||
       (S.Id==1&&Y>=4096.&&Y<=6144.&&std::abs(X)<7168.)||
       (S.Id==2&&X*Y<0.&&std::abs(X)>4096.&&std::abs(X)<8192.&&std::abs(Y)>3072.&&std::abs(Y)<6144.))return 512.;
    if(S.Id==2&&X*Y>0.&&std::abs(X)>3770.&&std::abs(X)<7890.&&std::abs(Y)>3330.&&std::abs(Y)<7460.)return 2100.;
    for(const auto& Span:S.Ramps){
        const auto Delta=Span.High-Span.Low;
        const auto LX=X-Span.Low.X,LY=Y-Span.Low.Y;
        const double A=(LX*Delta.X+LY*Delta.Y)/(2048.*2048.);
        if(A>=0.&&A<=1.&&std::abs(LX*Delta.Y-LY*Delta.X)<2048.*482.)return A*512.;
    }
    return 0.;
}

static void AirStep(FStage& Rig,FVector EyePos,FVector Look,float Zoom,double LightGain)
{
    const double T=Rig.Wind;
    const int D=Rig.Site.Id;
    const auto& Site=Rig.Site;
    // A torus follows the eye, yet the trails stay in world space as the camera pans.
    for(int K=0;K<3;++K){
        auto* Batch=Rig.Mist[K].Get();
        if(!Batch)continue;
        auto& P=Rig.Rain[K];auto& Values=Rig.Data[K];
        for(int J=0;J<P.Num();++J){
            const int Seed=J*251+K*389;
            const double H=Salt(Seed,137),A=Salt(Seed,911),B=Salt(Seed,499);
            const double V=Part(H+T*(D==2?.42+.25*A:D==0?.43+.18*B:.188+.09*A));
            const double Reach=K==2?3840.:5370.;
            auto Wrap=[Reach](double Value,double E){return E+Reach*(Part((Value-E)/Reach+.5)-.5);};
            const double Drift=K==2?0.:D==0?T*479.:D==1?T*58.:T*195.;
            const double Sway=K==2?0.:D==2?-36.*V:86.*std::sin(T*2.+A*419.);
            const double X=Wrap(A*Reach+Drift,EyePos.X),Y=Wrap(B*Reach+Sway,EyePos.Y);
            double Ground=Altitude(Site,X,Y);

            double Spin=0.,Z=Ground,Strength=0.;
            FVector Scale(1.);
            if(K==0){
                // Sea spray, suspended flecks and rising arcs of slag.
                Z+=D==1?149.+711.*V:D==0?78.+841.*(1.-V):34.+644.*V*V;
                Spin=D==0?69.:D==1?39.:-31.;
                Scale=FVector(.068,D==0?.41:.11+.16*A,1.);
                Strength=D==2?.17:D==0?.166:.195;
            }else if(K==1){
                Z+=D==0?129.+745.*(1.-V):83.+847.*V;
                const double Size=D==0?.074:.049+.063*H;
                Scale=FVector(Size,Size,1.);Spin=35.*T+91.*B;
                Strength=D==2?.22:.284;
            }else{
                Z+=8.7;
                const double Radius=.34+.76*V;
                Scale=FVector(Radius,Radius,1.);
                Strength=D==0?.135:.049;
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
    Site=Kit.S;
    const int D=Site.Id;
    Drive=.1;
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
            UE_LOG(LogTemp,Warning,TEXT("Redoubt missing %s"),Nameplate);
            Mesh->DestroyComponent();return;
        }
        ++Count;Sections+=Mesh->GetNumSections();
        Mesh->SetCastShadow(Shadow);
        Mesh->RegisterComponent();
    };
    TArray<FTransform> Chunk;
    for(int I=0;I<StaticCount;++I){
        const auto& List=Kit.Parts[I];
        const bool Shade=I==Building||I==Tree||I==Pylon||I==Attic||I==Gallery||
            I==Sacks||I==Barricade||I==Chestnut||I==Beam||I==Arch||I==Column||I==Frame;
        const int N=WatchParts::Caps[D][I];
        for(int J=0;J<List.Num();J+=N){
            Chunk.Reset();Chunk.Append(List.GetData()+J,FMath::Min(N,List.Num()-J));
            const bool Contrast=I==Insignia||I==Lamp||I==Lantern||I==Cliff||I==Window;
            auto Hue=Contrast?Accent[D]:RimTone[D];
            if(I==Tile||I==Runner||I==Track||I==Tread||I==Plate)Hue*=.29f;
            Add(WatchParts::Fixed[D][I],FTransform::Identity,Hue,Shade,nullptr,&Chunk);
        }
    }
    auto Motion=[&](EMotion Kind,const FTransform& X){
        auto& M=Units[Kind].AddDefaulted_GetRef();
        Add(WatchParts::Moving[D][Kind],X,RimTone[D],
            Kind==Crown||Kind==Drop,&M,nullptr);
        if((Kind==Lever||Kind==Signal||Kind==Marquee||Kind==Pad||Kind==Brace||Kind==Screen||Kind==Bearing)&&!M.Light.IsValid())Loaded=false;
    };
    for(int I=0;I<MotionCount;++I)for(const auto& Slot:Kit.Motors[I])Motion(EMotion(I),Slot);
    for(int32 I=0;I<8&&I<Kit.Lamps.Num();I+=2)
        Practical(Owner,Kit.Lamps[I],Accent[D],1220.f,1060.f);
    if(D==1)Practical(Owner,FVector(0,5100,351),Accent[D],1240.f,827.f);
    Drizzle(Owner,*this);
    Loop.Begin(Owner,688+6*D,FVector(0,0,771),.127f,15800.f);
    Tick(Owner->GetWorld(),0.f);
}

void FStage::Change(UWorld* World,int32 HotLaneMask,int32 Wave,bool Armed,bool Victory)
{
    const int NextMask=Victory?0:(HotLaneMask&15);
    if(NextMask==Mask&&Round==Wave&&Won==Victory&&Live==Armed)return;
    const bool Audible=Riggers::InPlay(Riggers::CastMember(World))&&Time>.12;
    const int Cue=688+Site.Id*6;
    const auto Origin=Site.Center+FVector(0,0,253);
    if(!Won&&Victory){
        if(Audible)FluxWorldSound(World,Cue+5,Origin,.65f,14500.f);
    }else if(Armed&&(!Live||Wave!=Round)){
        if(Audible)FluxWorldSound(World,Cue+4,Origin,.54f,13700.f);
        LastWarning=Time;
    }else if(Audible&&(NextMask&~Mask)!=0&&Time-LastWarning>1.2){
        for(int I=0;I<4;++I)if(NextMask&~Mask&(1<<I)){
            const auto At=(Site.Spawn[2*I]+Site.Spawn[2*I+1])*.5+FVector(0,0,414);
            FluxWorldSound(World,Cue+3,At,.57f,16720.f);
            LastWarning=Time;
            break;
        }
    }
    Mask=NextMask;Round=Wave;Live=Armed;Won=Victory;
}

void FStage::Tick(UWorld* World,float Dt)
{
    using namespace Riggers;
    auto* Player=CastMember(World);
    const bool Playing=InPlay(Player);
    const double Speed=Player?.28+.72*FMath::Clamp(double(Player->Tune[6]),0.,1.):1.;
    const double Gain=Player?.46+.0054*Player->OutputCab.Applied.Flash:1.;
    const int D=Site.Id,Base=688+6*D;
    Loop.Feed();
    const double OldDrive=Drive;
    Time+=Dt;
    Wind+=Dt*Speed;
    Power=FMath::FInterpConstantTo(Power,Live&&!Won?1.:0.,double(Dt),.75);
    Drive+=Dt*(.27+.73*Speed)*(1.+.29*Power);
    // One embodied clock per skyline. All attached parts use the same
    // unwrapped phase so a change of round never re-seeds an animation.
    const double Span=FClock::Stroke(D);
    const auto Animate=[this,D,Span](FRunner& Motor,int Index,EMotion Kind){
        const double Phase=Drive+Index*Span*.153;
        const double R=FClock::Sweep(D,Phase);
        const double Z=FClock::Reach(D,Phase);
        if(auto* M=Motor.Mesh.Get()){
            if(Kind==Drop)M->SetRelativeLocation(Motor.Socket.GetLocation()-FVector(0,0,Z*Motor.Socket.GetScale3D().Z*.5));
            else{
                const double Roll=Kind==Crown?R:-Phase*576./Span;
                M->SetRelativeRotation(Motor.Socket.GetRotation()*FRotator(0,0,Roll).Quaternion());
            }
        }
    };
    for(int J=0;J<Units[Crown].Num();++J){
        Animate(Units[Crown][J],J,Crown);
        Animate(Units[Drop][J],J,Drop);
        Animate(Units[Bearing][J],J,Bearing);
        auto& Cap=Units[Bearing][J];
        Cap.Tint((Won?Jade:Accent[D])*float(Gain*(.49+.25*Power)));
        if(Playing&&Time>=NextIdle){
            const double Phase=J*.153;
            const bool Low=std::floor(Drive/Span+.5+Phase)>std::floor(OldDrive/Span+.5+Phase);
            const bool High=std::floor(Drive/Span+Phase)>std::floor(OldDrive/Span+Phase);
            if(Low||High){
                FluxWorldSound(World,Base+(Low?2:1),Cap.Socket.GetLocation(),.41f,15800.f);
                NextIdle=Time+9.4+Salt(J,int(Time))*3.81;
            }
        }
    }
    for(auto& Pennant:Units[Banner]){
        if(auto* M=Pennant.Mesh.Get()){
            const double Wave=Wind*(D==0?3.21:D==1?.86:1.74)+.002*Pennant.Socket.GetLocation().X;
            const double Angle=(D==0?18.:D==1?7.:12.)*(.69*std::sin(Wave)+.31*std::sin(1.72*Wave));
            M->SetRelativeRotation(Pennant.Socket.GetRotation()*FRotator(0,0,Angle).Quaternion());
        }
    }
    int SwarmIndex=0;
    for(auto& Flock:Units[Swarm]){
        const double Phase=Wind*(D==2?.17:.28)+2.79*SwarmIndex++;
        const double Glide=D==0?4450.:D==1?707.:5920.;
        const auto Offset=FVector(0,Glide*std::sin(Phase),171.*std::cos(1.7*Phase));
        if(auto* M=Flock.Mesh.Get()){
            const auto Rot=Flock.Socket.GetRotation();
            M->SetRelativeLocationAndRotation(Flock.Socket.GetLocation()+Rot.RotateVector(Offset),
                Rot*FRotator(0,22.*std::sin(Phase),9.*std::cos(Phase)).Quaternion());
        }
    }
    for(int I=0;I<4;++I){
        const bool Hot=(Mask&(1<<I))!=0;
        Alarm[I]=FMath::FInterpConstantTo(Alarm[I],Hot?1.:0.,double(Dt),3.1);
        const double Amount=Ease(Alarm[I]);
        const auto Color=(Won?Jade:Quiet+(Flame-Quiet)*float(Amount))*float(Gain);
        Units[Marquee][I].Tint(Color);
        auto& Seal=Units[Screen][I];
        Seal.Tint(Color);
        if(auto* M=Seal.Mesh.Get())M->SetRelativeLocation(Seal.Socket.GetLocation()+FVector(0,0,336.*Amount));
        for(int J=0;J<2;++J){
            auto& Handle=Units[Lever][I*2+J];
            if(auto* M=Handle.Mesh.Get()){
                const double Roll=(J==0?1.:-1.)*(Won?76.:56.*Amount);
                M->SetRelativeRotation(Handle.Socket.GetRotation()*FRotator(0,0,Roll).Quaternion());
            }
            Handle.Tint(Color);
            Units[Signal][I*2+J].Tint(Color);
        }
    }
    for(int I=0;I<Site.Springs;++I){
        const double V=Part(Wind*.57+I*.2);
        const double Cycle=.5-.5*std::cos(FClock::Tau*V);
        const auto Color=Won?Jade:Live?RimTone[D]:Quiet;
        Units[Pad][I].Tint(Color*float(Gain));
        auto& R=Units[Brace][I];
        if(auto* M=R.Mesh.Get())
            M->SetRelativeLocation(R.Socket.GetLocation()+FVector(0,0,Power*3.7*Cycle));
        R.Tint(Color*float(Gain*(.67+.31*Cycle)));
    }
    if(Level&&Player&&Time>=SprayAt){
        AirStep(*this,Player->GetPawnViewLocation(),Player->GetControlRotation().Vector(),Player->Aim,Gain);
        SprayAt=Time+(Level==1?1./20.:1./30.);
    }
}

bool Spring(AField& F,FVector Wish)
{
    auto* Stage=Locate(F.GetWorld());
    if(!Stage||!Stage->Live||Stage->Won||Stage->Time-Stage->LastJump<.44||!Riggers::InPlay(&F))return false;
    auto* M=F.GetCharacterMovement();
    if(!M||!M->IsMovingOnGround()||!M->PendingLaunchVelocity.IsNearlyZero()||
       F.Slip.IsTethered()||F.Slip.Riding()||F.Evade>0||F.Slide>0||F.Mobility.Launch||F.Bind>0||!F.CanJump())return false;
    const auto At=F.GetActorLocation();
    const auto& Site=Stage->Site;
    const double Feet=At.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto In=(Site.Center-At).GetSafeNormal2D();
    const auto Look=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    for(int I=0;I<Site.Springs;++I){
        if(!FClock::Intent(FVector::Dist2D(At,Site.SpringAt[I]),Feet,FVector::DotProduct(In,Look),FVector::DotProduct(In,Wish)))continue;
        const double Gravity=-M->GetGravityZ();
        if(Gravity<520.||Gravity>1260.)return false;
        const double Speed=FClock::Planar(Site.Id,FVector::Dist2D(At,Site.Center),Gravity);
        // No state overrides. Air control, collisions, and the player's
        // next dash or power keep their normal priority after launch.
        F.LaunchCharacter(In*Speed+FVector(0,0,FClock::LaunchZ(Site.Id)),true,true);
        FluxWorldSound(F.GetWorld(),690+6*Site.Id,At,.52f,5410.f);
        ++Stage->Kicks;
        Stage->LastJump=Stage->Time;
        return true;
    }
    return false;
}
}
