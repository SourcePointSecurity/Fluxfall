#include "WakeEngines.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace WakeEngines
{
using ConvoyGiants::FRig;
using ConvoyGiants::EKind;
namespace Shipyard
{
constexpr const TCHAR* Crane[]={
    TEXT("shuttle"),TEXT("ring"),TEXT("cab"),TEXT("derrick"),TEXT("pulley"),
    TEXT("drum"),TEXT("anchor"),TEXT("buckle"),TEXT("track"),TEXT("track"),
    TEXT("roller"),TEXT("roller"),TEXT("roller"),TEXT("roller"),TEXT("roller"),TEXT("roller"),
    TEXT("rod"),TEXT("rod"),TEXT("guard"),TEXT("guard"),TEXT("fly"),TEXT("vent"),TEXT("vent"),
    TEXT("chain"),TEXT("chain"),TEXT("chain"),TEXT("chain"),TEXT("chain"),
    TEXT("chain"),TEXT("chain"),TEXT("chain"),TEXT("chain"),TEXT("chain"),TEXT("rope"),TEXT("trace")
};
constexpr const TCHAR* Heron[]={
    TEXT("keel"),TEXT("crop"),TEXT("spine"),TEXT("face"),TEXT("bill"),TEXT("jaw"),
    TEXT("plume"),TEXT("plume"),TEXT("caudal"),TEXT("torch"),TEXT("sail"),TEXT("sail"),
    TEXT("flight"),TEXT("flight"),TEXT("flight"),TEXT("flight"),TEXT("flight"),
    TEXT("flight"),TEXT("flight"),TEXT("flight"),TEXT("flight"),TEXT("flight"),
    TEXT("upper"),TEXT("hock"),TEXT("foot"),TEXT("upper"),TEXT("hock"),TEXT("foot"),
    TEXT("seed"),TEXT("seed"),TEXT("seed"),TEXT("rudder"),TEXT("rudder"),TEXT("comb"),TEXT("bead")
};
static_assert(UE_ARRAY_COUNT(Crane)==Parts&&UE_ARRAY_COUNT(Heron)==Parts);
static_assert(Parts<=GlassMarshal::Parts+GlassMarshal::Plates);
bool World(bool Machine,int I){return Machine?(I==6||I==7||(I>=23&&I<=32)||I==34):I>=28&&I<=30;}
FLinearColor Mark(bool Machine)
{
    return Machine?FLinearColor(.10f,1.14f,1.72f):FLinearColor(2.35f,.43f,.07f);
}
void Lamps(AField& F,FRig& R,float Pressure)
{
    const auto& Drive=R.Drive;const auto& T=R.Davit->Travel;
    const int Flash=F.OutputCab.Applied.Flash;
    const int Tone=FMath::Clamp(FMath::RoundToInt(Pressure*9.f),0,9);
    const int Key=Tone+10*(T.Target+1)+100*int(Drive.Live)+200*int(T.Live)+
                  400*int(Drive.Exposed>0)+1000*Flash;
    if(R.Glow==Key)return;
    R.Glow=Key;
    const bool Machine=Drive.Kind==EKind::Chainwright;
    const FLinearColor Heat(2.64f,1.29f,.14f),Open(.10f,2.32f,1.62f);
    const auto Color=Mark(Machine);
    const auto Pulse=FluxOutput::Signal(Flash);
    for(int J=0;J<Parts;++J)if(auto* L=R.Lamp[J].Get()){
        FLinearColor Value=Color*(.46f+.34f*Pressure);
        if(Drive.Exposed>0)Value=Open*.67f;
        if(Machine){
            if(J==6)Value=T.Live?Heat*1.28f:Drive.Exposed>0?Open:Color*(.54f+Pressure*.76f);
            if(J==34)Value=T.Time>T.Length?FLinearColor(2.7f,.093f,.036f):Heat;
            if(J==20)Value=Drive.Exposed>0?Open:Drive.Live?Heat:Color;
        }else{
            if(J>=28&&J<=30){
                Value=T.Live&&J==28+T.Target?FLinearColor(3.33f,1.91f,.43f):
                      T.Live?FLinearColor(.94f,.05f,.032f):Color*(.36f+.47f*Pressure);
            }
            if(J==3||J==34)Value=Drive.Exposed>0?Open:Drive.Live?Heat:Color;
        }
        L->SetVectorParameterValue(TEXT("Color"),Value*Pulse);
    }
}
void Fit(AField& F,FHostile& B,FRig& R,bool Machine,float Dt)
{
    R.Probe-=Dt;
    if(Dt<=0||R.Probe<=0){
        R.Probe=.108f;
        const auto Forward=FRotator(0,B.Turn,0).Vector();
        const auto Side=FVector::CrossProduct(FVector::UpVector,Forward);
        const FCollisionQueryParams Query(NAME_None,false,&F);
        auto Probe=[&](FVector Start,FVector Dir,double Need){
            FHitResult Hit;
            if(!F.GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Dir*Need,ECC_Visibility,Query))return 1.f;
            return FMath::Clamp(float((Hit.Distance-13.)/Need),.29f,1.f);
        };
        const auto Center=B.Pos+FVector(0,0,120);
        const double Width=Machine?136.:283.;
        R.Length=FMath::Min(Probe(Center,Forward,217.),Probe(Center,-Forward,Machine?156.:216.));
        R.Span=FMath::Min(Probe(Center,Side,Width),Probe(Center,-Side,Width));
        R.Height=1;
        const double MaxHeight=Machine?387.:441.;
        for(int I:{-1,0,1}){
            const FVector Start=B.Pos+FVector(0,0,10)+(Machine?Forward:Side)*(I*R.Span*111.);
            R.Height=FMath::Min(R.Height,Probe(Start,FVector::UpVector,MaxHeight));
        }
    }
    auto Ease=[&](double Last,float Wanted){
        return Wanted<Last||Dt<=0?Wanted:FMath::FInterpTo(float(Last),Wanted,Dt,7.f);
    };
    R.Size=FVector(Ease(R.Size.X,R.Length),Ease(R.Size.Y,R.Span),Ease(R.Size.Z,R.Height));
    B.Actor->SetActorScale3D(R.Size);
}
struct FMount
{
    FRig& R;
    const FTransform Base;
    FVector At(FVector V)const{return Base.TransformPosition(V);}
    void Put(int I,FVector A,FRotator Turn=FRotator::ZeroRotator)const
    {
        if(auto* Part=R.Part[I].Get())Part->SetRelativeLocationAndRotation(A,Turn);
    }
    void Outside(int I,FVector A,FRotator Turn,bool Visible=true,double Width=1.)const
    {
        if(auto* Part=R.Part[I].Get()){
            if(Part->IsVisible()!=Visible)Part->SetVisibility(Visible);
            if(!Visible)return;
            Part->SetWorldLocationAndRotation(A,Turn);
            Part->SetWorldScale3D(FVector(Width));
        }
    }
    void Connect(int I,FVector A,FVector B,bool Absolute=false,float Roll=0.f)const
    {
        auto* Part=R.Part[I].Get();if(!Part)return;
        const auto D=B-A;
        auto Turn=D.Rotation();Turn.Roll=Roll;
        const double Stretch=FMath::Clamp(D.Size()/72.,.01,41.);
        if(Absolute){
            Part->SetWorldLocationAndRotation(A,Turn);
            Part->SetWorldScale3D(FVector(Stretch,1.,1.));
        }else{
            Part->SetRelativeLocationAndRotation(A,Turn);
            Part->SetRelativeScale3D(FVector(Stretch,1.,1.));
        }
    }
};
// The anchor and individual links have absolute transforms. The chassis may
// tuck under a roof without shrinking a flying projectile or moving its trace.
void Tracks(AField& F,FHostile& B,const FMount& Mount,float Dt,float Speed)
{
    auto& R=Mount.R;auto& D=R.Drive;auto& Gear=*R.Davit;
    const auto& T=Gear.Travel;
    const float Time=D.Clock;
    const double Motion=F.Tune[6]>.5f?1.:.15;
    const double Light=R.Filter,Open=R.Landing;
    const double Sway=FMath::Sin(Time*2.f)*Motion;
    Gear.Wheel=FMath::Fmod(Gear.Wheel+Speed*Dt*2.16f,360.f);
    const double Yaw=D.Live?0.:7.*Sway;
    const FRotator Turn(0,Yaw,0);
    auto Deck=[&](double X,double Y,double Z){return Turn.RotateVector(FVector(X,Y,Z));};
    Mount.Put(0,FVector(0,0,54));Mount.Put(1,FVector(0,0,81),Turn);Mount.Put(2,Deck(0,0,122),Turn);
    const auto Hinge=Deck(52,0,158);
    const double Pitch=73.-12.*Light-21.*Open+(T.Live?3.*Sway:0.);
    const FRotator Arm(Pitch,Yaw,0);
    const auto Tip=Hinge+Arm.Vector()*176.;
    Mount.Put(3,Hinge,Arm);
    const double Roll=Gear.Wheel*.22+T.Time*171.;
    Mount.Put(4,Tip,FRotator(Roll,Yaw,0));Mount.Put(5,Deck(-72,0,237),FRotator(-Roll,Yaw,0));
    const auto Stowed=Mount.At(Deck(153,13.*Sway,157+47.*Light-45.*Open));
    const auto& Lane=Gear.Routes[0];
    const auto End=T.Live?Lane.Point:Stowed;
    const auto Socket=Mount.At(Tip);
    const auto Dir=D.Live?R.Frame.Rotation():FRotator(0,B.Turn,0);
    const double Scale=T.Live?1.:FMath::Min3(R.Size.X,R.Size.Y,R.Size.Z);
    Mount.Outside(6,End,FRotator(3.*Sway,Dir.Yaw,Time*(T.Live?172.:23.)),true,Scale);
    Mount.Outside(7,End-Dir.Vector()*13.*Scale,Dir,true,Scale);
    for(int I=0;I<2;++I){
        const int S=I*2-1;
        Mount.Put(8+I,FVector(0,S*90,35));
        for(int K=0;K<3;++K)Mount.Put(10+3*I+K,FVector((K-1)*63,105*S,34),FRotator(-Gear.Wheel,0,0));
        Mount.Connect(16+I,Deck(-28,S*44,150),Hinge+Arm.Vector()*107.+Deck(0,S*29,0));
        Mount.Put(18+I,Deck(76,S*(52+28*Light),123-16.*Open),FRotator(14.-23.*Open,Yaw+15.*S,0));
        Mount.Put(21+I,Deck(-82,48*S,194),Turn);
    }
    Mount.Put(20,Deck(70,0,117),FRotator(0,Yaw,Time*75.));
    Mount.Connect(33,Deck(-72,0,259),Tip+FVector(0,0,25));
    const double Sag=T.Live?20.:23.+6.*Sway;
    auto Knot=[&](double W){return FMath::Lerp(Socket,End,W)-FVector(0,0,Sag*4.*W*(1.-W));};
    for(int I=0;I<10;++I)Mount.Connect(23+I,Knot(.1*I),Knot(.1*(I+1)),true,I%2?90.f:0.f);
    if(auto* Trace=R.Part[34].Get()){
        const bool Marked=D.Live&&Gear.Armed&&Lane.Good;
        if(Trace->IsVisible()!=Marked)Trace->SetVisibility(Marked);
        if(Marked){
            const auto A=F.Nav.OnFloor(Lane.Origin)+FVector(0,0,4);
            const auto Z=F.Nav.OnFloor(Lane.Destination)+FVector(0,0,4);
            Mount.Connect(34,A,Z,true);
        }
    }
    B.Core=R.Part[6].Get();
}
void Pinions(AField& F,FHostile& B,const FMount& Mount)
{
    auto& R=Mount.R;auto& D=R.Drive;auto& W=*R.Davit;
    const auto& T=W.Travel;
    const double Clock=D.Clock,Hot=R.Filter,Open=R.Landing;
    const double Motion=F.Tune[6]>.5f?1.:.16;
    const double Beat=FMath::Sin(Clock*4.75)*Motion;
    const double Bow=FMath::Cos(Clock*2.55)*Motion;
    const double Fold=FMath::Clamp((1.-R.Size.Y)*1.28,0.,1.);
    const FVector Core(-5.+6.*Bow,0,183.+5.*Beat+20.*Hot-28.*Open);
    const auto Crop=Core+FVector(44,0,6);
    const auto Head=Core+FVector(81.+23.*Hot,7.*Bow,114.-24.*Hot+8.*Beat-17.*Open);
    Mount.Put(0,Core,FRotator(2.*Beat,0,0));Mount.Put(1,Crop,FRotator(-2.*Bow,0,0));
    Mount.Connect(2,Crop,Head);
    Mount.Put(3,Head,FRotator(-9.*Hot,0,0));
    Mount.Put(4,Head+FVector(25,0,0),FRotator(-8.*Hot,0,0));
    Mount.Put(5,Head+FVector(25,0,-12),FRotator(-3.-19.*Hot,0,0));
    for(int I=0;I<2;++I){
        const int S=2*I-1;
        Mount.Put(6+I,Head+FVector(-24,S*9,23),FRotator(-18.*Hot,8.*S,0));
        const auto Shoulder=Core+FVector(0,S*59,9);
        const double Angle=47.-24.*Hot+15.*Beat-23.*Open;
        const double Heading=S*(132.-27.*Hot+26.*Fold);
        const FRotator Wing(Angle,Heading,0);
        Mount.Put(10+I,Shoulder,Wing);
        for(int J=0;J<5;++J){
            const auto Root=Shoulder+Wing.Vector()*(28+21*J);
            Mount.Put(12+5*I+J,Root,FRotator(6.*J-24.+29.*Hot-28.*Open,S*(171.-15.*J-10.*Hot+21.*Fold),-S*17.));
        }
        const auto Hip=Core+FVector(-8,S*32,-23);
        const float Swing=R.Cycle+I*UE_PI;
        const auto Toe=FVector(11.+22.*R.Gait*FMath::Sin(Swing),S*45,0);
        const auto Floor=F.Nav.OnFloor(Mount.At(Toe));
        const double Rise=FMath::Clamp((Floor.Z-B.Pos.Z)/R.Size.Z,-11.,24.);
        const auto Heel=Toe+FVector(0,0,13.+Rise+R.Gait*23.*FMath::Max(0.f,FMath::Cos(Swing)));
        const auto Knee=FVector(-47.-8.*Hot+9.*Beat*S,S*42,95.+5.*Bow+Rise*.43);
        Mount.Connect(22+3*I,Hip,Knee);Mount.Connect(23+3*I,Knee,Heel);
        Mount.Put(24+3*I,Heel-FVector(0,0,13),FRotator(0,S*13.,0));
        Mount.Put(31+I,Core+FVector(-34,S*43,0),FRotator(13.,23.*S,0));
    }
    Mount.Put(8,Core+FVector(-58,0,2),FRotator(5.-8.*Hot,0,0));
    Mount.Put(9,Core+FVector(13,0,-39),FRotator(-6.*Beat,0,0));
    const int Total=Count(false,D.Live?D.WindPhase:D.Phase);
    for(int I=0;I<MaxShells;++I){
        const auto A=I*UE_DOUBLE_PI*2./3.+Clock*.85*Motion;
        const auto Nest=Mount.At(FVector(55.+25.*Hot,(85.+21.*Hot)*FMath::Sin(A),107.+31.*FMath::Cos(A)+26.*Hot));
        const bool Cast=T.Available(I);
        const bool Ready=I<Total&&(!T.Live||!(T.Mask&(1<<I)));
        const auto Scale=Cast?1.:FMath::Min3(R.Size.X,R.Size.Y,R.Size.Z);
        Mount.Outside(28+I,Cast?W.Routes[I].Point:Nest,FRotator(-8.*FMath::Sin(A),B.Turn-A*113.,-2.*Beat),Ready,Scale);
    }
    Mount.Put(33,Head+FVector(-9,0,20),FRotator(-6.*Hot,0,0));
    Mount.Put(34,Head+FVector(27,0,-32),FRotator(-9.*Beat,0,0));
    B.Core=R.Part[T.Live&&T.Target>=0?28+T.Target:3].Get();
}
}

bool Assemble(FHostile& B,bool Machine)
{
    auto Rig=MakeShared<FRig>();
    Rig->Drive.Kind=Machine?EKind::Chainwright:EKind::Heron;
    Rig->Davit=MakeShared<FDavit>();
    Rig->Davit->Travel.Crane=Machine;
    for(int J=0;J<Parts;++J){
        auto* Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
        Mesh->SetupAttachment(B.Actor->GetRootComponent());
        Rig->Part[J]=Mesh;
        if(Shipyard::World(Machine,J)){
            Mesh->SetAbsolute(true,true,true);
            Mesh->SetWorldLocation(B.Pos);Mesh->SetVisibility(false);
        }
        const auto Asset=FString(TEXT("lastwatch_"))+(Machine?Shipyard::Crane[J]:Shipyard::Heron[J]);
        auto* Lamp=RailArt::Load(Mesh,Asset,Shipyard::Mark(Machine),0.f,true);
        Rig->Lamp[J]=Lamp;
        const bool Signal=Machine?(J==6||J==20||J==34):(J==3||(J>=28&&J<=30));
        if(!Mesh->GetNumSections()||(Signal&&!Lamp)){
            for(auto& Handle:Rig->Part)if(Handle.IsValid())Handle->DestroyComponent();
            return false;
        }
        Mesh->SetCastShadow(Machine?(J<=9||J==18||J==19):(J<6||J==8||J==10||J==11||(J>=22&&J<28)));
        Mesh->RegisterComponent();
    }
    B.Giant=MoveTemp(Rig);
    B.Core=B.Giant->Part[Machine?6:3].Get();
    for(int I=0;I<4;++I)B.Limb[I]=B.Giant->Part[Machine?10+I:22+I].Get();
    return true;
}
void Reset(FRig& R)
{
    auto& S=*R.Davit;
    S.Armed=S.Travel.Live=false;
    if(R.Drive.Kind==EKind::Chainwright){
        if(auto* M=R.Part[34].Get())M->SetVisibility(false);
    }else for(int I=0;I<MaxShells;++I)if(auto* M=R.Part[28+I].Get())M->SetVisibility(false);
}
void Animate(AField& F,FHostile& B,float Dt,float Speed)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    const auto& T=R.Davit->Travel;
    const bool Machine=D.Kind==EKind::Chainwright;
    const auto Target=((D.Live?B.Lock:F.GetActorLocation())-B.Pos).Rotation();
    B.Turn=Dt<=0?float(Target.Yaw):FMath::FixedTurn(B.Turn,float(Target.Yaw),Dt*(Machine?152.f:214.f));
    B.Lift=0;
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    Shipyard::Fit(F,B,R,Machine,Dt);
    const float Power=D.Live?T.Live?1.f:FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0.f;
    R.Cycle=FMath::Fmod(R.Cycle+Dt*Speed/35.f,2.f*UE_PI);
    R.Gait=FMath::FInterpTo(R.Gait,FMath::Clamp(Speed/109.f,0.f,1.f),Dt,14.f);
    R.Filter=FMath::FInterpTo(R.Filter,Power,Dt,8.f);
    R.Landing=FMath::FInterpTo(R.Landing,D.Exposed>0?1.f:0.f,Dt,8.f);
    const Shipyard::FMount Mount{R,B.Actor->GetActorTransform()};
    if(Machine)Shipyard::Tracks(F,B,Mount,Dt,Speed);
    else Shipyard::Pinions(F,B,Mount);
    Shipyard::Lamps(F,R,Power);
}
Wildhunt::FBodySample Sample(const FHostile& B,int I)
{
    const auto& R=*B.Giant;
    const auto& S=*R.Davit;
    const auto& T=S.Travel;
    const float W=FMath::Clamp(float(FMath::Min3(R.Size.X,R.Size.Y,R.Size.Z)),.44f,1.f);
    auto At=[&](int J,FVector Offset=FVector::ZeroVector){
        if(auto* Part=R.Part[J].Get())return Part->GetComponentTransform().TransformPosition(Offset);
        return B.At(122);
    };
    if(I==3&&T.Available(T.Target))return {S.Routes[T.Target].Point,T.Crane?40.f:32.f,true};
    if(R.Drive.Kind==EKind::Chainwright){
        if(I==0)return {At(2),W*72,false};
        if(I==1)return {At(0),W*66,false};
        if(I==2)return {At(4),W*36,false};
        if(I==3)return {At(6),W*38,true};
        if(I==4)return {At(5),W*41,false};
        if(I==5)return {At(20,FVector(18,0,0)),W*32,false};
        if(I==6||I==7)return {At(18+I-6),W*37,false};
        if(I==8)return {At(3,FVector(86,0,0)),W*36,false};
        return {At(8+(I-9)/2,FVector((I%2?1:-1)*54,0,0)),W*49,false};
    }
    if(I==0)return {At(0),W*61,false};
    if(I==1)return {At(1),W*43,false};
    if(I==2)return {At(2,FVector(36,0,0)),W*23,false};
    if(I==3)return {At(3),W*31,true};
    if(I==4||I==5)return {At(10+I-4,FVector(58,0,0)),W*39,false};
    if(I==6||I==7)return {At(14+(I-6)*5,FVector(55,0,0)),W*40,false};
    if(I==8)return {At(8,FVector(-52,0,-3)),W*42,false};
    if(I==9||I==10)return {At(22+(I-9)*3,FVector(61,0,0)),W*29,false};
    if(I==11)return {At(4,FVector(21,0,-3)),W*20,false};
    return {At(3),W*29,false};
}
}
