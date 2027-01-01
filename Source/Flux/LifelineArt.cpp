#include "LifelinePrivate.h"
#include "Field.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace LifelineOps
{
namespace Rigging
{
// A small faceted brass instrument, with separate solid, gunmetal and light
// sections. The ring is always on the ground at the actual capture radius.
struct FParts
{
    FProcMeshSection Shell[4];
    void Panel(int32 Finish,FVector A,FVector B,FVector C,FVector D)
    {
        auto& Layer=Shell[Finish];
        const int32 Base=Layer.ProcVertexBuffer.Num();
        const auto Tangent=(B-A).GetSafeNormal();
        const auto Normal=((C-A)^(B-A)).GetSafeNormal();
        for(const auto& At:{A,B,C,D})
        {
            auto& Vertex=Layer.ProcVertexBuffer.AddDefaulted_GetRef();
            Vertex.Position=At;Vertex.Normal=Normal;Vertex.Color=FColor::White;
            Vertex.Tangent=FProcMeshTangent(Tangent,false);
            Vertex.UV0=FVector2D(.5+At.X*.003,.5+At.Y*.003);
            Layer.SectionLocalBox+=At;
        }
        for(int32 K:{0,1,2,2,3,0,2,1,0,0,3,2})Layer.ProcIndexBuffer.Add(Base+K);
    }
    static FVector Polar(double R,double A,double H){return FVector(R*FMath::Cos(A),R*FMath::Sin(A),H);}
    void Hoop(int32 Finish,FVector Center,double Radius,double Width,double Rise,int32 Count=20)
    {
        for(int32 I=0;I<Count;++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/Count,B=2.*UE_DOUBLE_PI*(I+1)/Count;
            const auto Lo=Center+Polar(Radius,A,0),Hi=Center+Polar(Radius,B,0);
            const auto Up=FVector(0,0,Rise);
            if(Rise>0)Panel(Finish,Lo,Hi,Hi+Up,Lo+Up);
            Panel(Finish,Lo+Up,Hi+Up,Center+Polar(Radius-Width,B,Rise),Center+Polar(Radius-Width,A,Rise));
            if(Rise>0)Panel(Finish,Hi,Lo,Center+Polar(Radius-Width,A,0),Center+Polar(Radius-Width,B,0));
        }
    }
    void Beam(int32 Finish,FVector A,FVector B,double Width,double Depth,double Taper=1.)
    {
        const FVector Direction=(B-A).GetSafeNormal();
        const FVector U=(Direction^(FMath::Abs(Direction.Z)>.95?FVector::ForwardVector:FVector::UpVector)).GetSafeNormal();
        const FVector V=(U^Direction).GetSafeNormal();
        const FVector Edge[]={U*Width+V*Depth,U*Width-V*Depth,-U*Width-V*Depth,-U*Width+V*Depth};
        for(int32 I=0;I<4;++I)
        {
            const FVector P=Edge[I],Q=Edge[(I+1)%4];
            Panel(Finish,A+P,A+Q,B+Q*Taper,B+P*Taper);
        }
        Panel(Finish,A+Edge[3],A+Edge[2],A+Edge[1],A+Edge[0]);
        Panel(Finish,B+Edge[0]*Taper,B+Edge[1]*Taper,B+Edge[2]*Taper,B+Edge[3]*Taper);
    }
    UProceduralMeshComponent* Bind(AField& F,AActor& Body,int32 Glow)
    {
        auto* Piece=NewObject<UProceduralMeshComponent>(&Body);
        Piece->SetupAttachment(Body.GetRootComponent());
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCastShadow(false);
        const int32 Inks[]={5,6,Glow,7};
        for(int32 I=0;I<4;++I)if(Shell[I].ProcVertexBuffer.Num())
        {
            Shell[I].bEnableCollision=false;
            Piece->SetProcMeshSection(I,Shell[I]);
            Piece->SetMaterial(I,F.Paints[Inks[I]]);
        }
        Piece->RegisterComponent();
        return Piece;
    }
};
static void Windlift(FParts& P)
{
    // Swept foil spars wrap four open fan cages. The painted keel and
    // downward beacons keep the craft identifiable directly from below.
    P.Beam(1,FVector(-156,0,16),FVector(101,0,16),76,40,.85);
    P.Beam(0,FVector(95,0,16),FVector(190,0,-1),65,34,.54);
    P.Beam(3,FVector(82,0,43),FVector(159,0,23),53,15,.74);
    P.Beam(0,FVector(-174,0,-24),FVector(132,0,-24),48,7,.68);
    for(int32 Side:{-1,1})
    {
        P.Beam(1,FVector(-80,Side*73,38),FVector(-258,Side*127,105),23,12,.43);
        P.Beam(0,FVector(-239,Side*121,77),FVector(-258,Side*127,162),27,9,.44);
        P.Beam(2,FVector(-165,Side*53,-27),FVector(101,Side*40,-27),5,4);
        for(int32 Fore:{-1,1})
        {
            const FVector Center(Fore*133,Side*218,5);
            P.Beam(1,FVector(Fore*55,Side*54,19),Center,47,15,.62);
            P.Hoop(0,Center,86,13,18);
            P.Hoop(1,Center-FVector(0,0,11),83,8,11);
            P.Hoop(2,Center-FVector(0,0,14),77,5,4);
            P.Hoop(3,Center-FVector(0,0,21),20,20,49,12);
            P.Hoop(2,Center-FVector(0,0,24),14,14,4,12);
            for(int32 Blade=0;Blade<7;++Blade)
            {
                const double Angle=2.*UE_DOUBLE_PI*Blade/7.;
                P.Beam(1,Center+P.Polar(17,Angle,3),Center+P.Polar(72,Angle+.31,7),7,2,.66);
            }
        }
    }
    P.Hoop(1,FVector(0,0,-48),42,42,16);
    P.Hoop(2,FVector(0,0,-52),33,7,5);
}
static void Terminal(FParts& P,int32 Id,EJob Kind)
{
    if(Id==Detour)
    {
        for(int32 K=0;K<6;++K)
        {
            const double Turn=K*UE_DOUBLE_PI/3.;
            const auto At=P.Polar(26,Turn,0);
            P.Beam(K%2?2:0,At+FVector(0,0,-16),At*.72+FVector(0,0,42),9,8,.27);
            P.Beam(1,At+FVector(0,0,-16),At*.2+FVector(0,0,-43),9,8,.4);
        }
        P.Hoop(2,FVector(0,0,-19),41,5,3);
        return;
    }
    if(Id==Link)
    {
        P.Hoop(1,FVector(0,0,-68),53,26,44);
        P.Hoop(2,FVector(0,0,-23),41,7,6);
        for(int32 K=0;K<3;++K)
        {
            const double A=2.*UE_DOUBLE_PI*K/3.;
            P.Beam(0,P.Polar(41,A,-60),P.Polar(54,A,14),7,8,.7);
        }
        return;
    }
    if(Kind==EJob::Listen)
    {
        P.Beam(1,FVector(0,0,-88),FVector(0,0,30),9,8,.6);
        for(int32 K=0;K<12;++K)
        {
            const double A=K*UE_DOUBLE_PI/6.,B=A+UE_DOUBLE_PI/8.;
            P.Panel(0,P.Polar(12,A,-12),P.Polar(12,B,-12),P.Polar(53,B,18),P.Polar(53,A,18));
        }
        P.Hoop(2,FVector(0,0,18),56,4,4);P.Hoop(2,FVector(0,0,22),13,13,22,8);
        return;
    }
    if(Kind==EJob::Courier)
    {
        P.Hoop(1,FVector(0,0,-35),25,25,69,8);
        for(int32 K:{-1,1})P.Hoop(0,FVector(0,0,K*26-6),31,31,12,8);
        for(int32 I=0;I<6;++I)
        {
            const double A=I*UE_DOUBLE_PI/3.;
            P.Beam(2,P.Polar(26,A,-21),P.Polar(26,A,21),4,4);
        }
        return;
    }
    const int32 Branches=Kind==EJob::Hunt?3:4;
    for(int32 I=0;I<Branches;++I)
    {
        const double A=2.*UE_DOUBLE_PI*I/Branches;
        P.Beam(0,P.Polar(30,A,-73),P.Polar(51,A,35),9,8,.43);
        P.Beam(2,P.Polar(48,A,18),P.Polar(53,A,46),4,4);
    }
    P.Hoop(1,FVector(0,0,-42),23,23,70,8);
    P.Hoop(2,FVector(0,0,-11),25,25,32,8);
    P.Hoop(0,FVector(0,0,22),29,29,11,8);
}
}
static void RescueSkiff(AField& F,AActor& Body,FBeacon& Gear)
{
    // Open stretcher bay, inset rotary lift fan and two articulated rails.
    // A fixed keel gives the moving lights a clear heading in peripheral view.
    Rigging::FParts Hull,Rotor,Lamps;
    Hull.Beam(0,FVector(-96,0,0),FVector(69,0,0),37,16,.9);
    Hull.Beam(1,FVector(-78,0,18),FVector(67,0,18),30,6);
    Hull.Beam(1,FVector(60,0,0),FVector(107,0,7),34,17,.43);
    Hull.Beam(2,FVector(104,-14,11),FVector(104,14,11),3,5);
    Hull.Hoop(1,FVector(0,0,21),31,7,9,24);
    Hull.Hoop(0,FVector(0,0,23),24,24,5,24);
    Rotor.Hoop(2,FVector(0,0,29),8,8,3,8);
    for(int32 I=0;I<6;++I)
    {
        const double A=I*UE_DOUBLE_PI/3.;
        Rotor.Beam(1,Rotor.Polar(5,A,30),Rotor.Polar(23,A+.39,30),2.9,1.3,.66);
    }
    for(int32 Side:{-1,1})
    {
        const double Y=Side*48.;
        Hull.Beam(0,FVector(-72,Y,-14),FVector(52,Y,-14),13,11,.88);
        Hull.Beam(1,FVector(52,Y,-14),FVector(80,Y,-3),12,10,.55);
        Hull.Beam(2,FVector(-55,Y+Side*14,-12),FVector(52,Y+Side*12,-12),2,3);
        Hull.Beam(1,FVector(-84,Y,16),FVector(54,Y,16),5,4);
        for(int32 X:{-64,40})
            Hull.Beam(1,FVector(X,Y,-6),FVector(X,Y,18),4,4);
        Lamps.Hoop(2,FVector(-66,Y,21),7,7,9,8);
    }
    Hull.Beam(2,FVector(-47,-16,25),FVector(-47,16,25),5,1);
    Hull.Beam(2,FVector(-64,0,25),FVector(-30,0,25),5,1);
    Gear.Deck=Hull.Bind(F,Body,4);Gear.Hub=Rotor.Bind(F,Body,1);Gear.Halo=Lamps.Bind(F,Body,4);
    // The tender has no movement collision. If a player walks onto a
    // stationary hull, retain its actual position as a flat aid marker.
    Rigging::FParts Mark;
    Mark.Hoop(2,FVector::ZeroVector,47,3,0,24);
    Mark.Panel(2,FVector(-28,-7,0),FVector(28,-7,0),FVector(28,7,0),FVector(-28,7,0));
    for(int Side:{-1,1})Mark.Panel(2,FVector(-7,Side*7,0),FVector(7,Side*7,0),
        FVector(7,Side*28,0),FVector(-7,Side*28,0));
    Gear.FloorMark=Mark.Bind(F,Body,4);
    Gear.FloorMark->SetVisibility(false);
}
void FBeacon::Tow(float Age,FVector At,float Yaw,float Speed,bool Halted,bool Low)
{
    if(!Actor.IsValid())return;
    if(Actor->IsHidden())Actor->SetActorHiddenInGame(false);
    const double Moving=FMath::Clamp(Speed/360.f,0.f,1.f);
    Actor->SetActorLocationAndRotation(At+FVector(0,0,62.+4.*FMath::Sin(Age*2.8f)),
        FRotator(-3.*Moving,Yaw,1.3*FMath::Sin(Age*1.8)));
    if(Deck.IsValid())Deck->SetVisibility(!Low);
    if(Hub.IsValid())
    {
        Hub->SetVisibility(!Low);
        if(!Low)Hub->SetRelativeRotation(FRotator(0.,Age*286.,0.));
    }
    if(Halo.IsValid())Halo->SetVisibility(!Low&&(!Halted||FMath::Sin(Age*14.f)>0));
    if(FloorMark.IsValid())
    {
        FloorMark->SetVisibility(Low);
        if(Low)FloorMark->SetWorldLocationAndRotation(At+FVector(0,0,10),FRotator(0,Yaw,0));
    }
}
void FBeacon::Build(AField& F,FVector At,int32 Index,EJob Kind)
{
    Reset();
    auto* Body=F.GetWorld()->SpawnActor<AActor>();
    if(!Body)return;
    Actor=Body;
    auto* Root=NewObject<USceneComponent>(Body);
    Body->SetRootComponent(Root);Root->RegisterComponent();Body->SetActorLocation(At);
    if(Index==RescueRoute::Tender){RescueSkiff(F,*Body,*this);Body->SetActorHiddenInGame(true);return;}
    const int32 Color=Index==Pad?4:Index==Detour?3:Index==RescueRoute::Depot?0:1;
    const double Radius=Index==Pad?Board:(Index<2&&Kind==EJob::Beacon)||Index==RescueRoute::Depot?Reach:Pickup;
    Rigging::FParts Frame,Top,Light;
    Frame.Hoop(3,FVector(0,0,4),Radius+4,18,0,64);
    Frame.Hoop(2,FVector(0,0,6),Radius,9,0,64);
    if(Index!=Pad)
    {
        Frame.Hoop(1,FVector(0,0,4),63,63,11,12);
        Frame.Hoop(0,FVector(0,0,15),52,52,9,12);
        Frame.Hoop(2,FVector(0,0,25),34,6,0);
        Rigging::Terminal(Top,Index,Kind);
    }
    else Rigging::Windlift(Top);
    for(int32 K=0;K<24;++K)
    {
        const double A=K*UE_DOUBLE_PI/12.;
        Light.Panel(2,Light.Polar(Radius-23,A,7),Light.Polar(Radius-23,A+.12,7),
            Light.Polar(Radius-(K%3?35:62),A+.12,7),Light.Polar(Radius-(K%3?35:62),A,7));
    }
    Frame.Bind(F,*Body,Color);
    Hub=Top.Bind(F,*Body,Color);
    Halo=Light.Bind(F,*Body,Color);
    Body->SetActorHiddenInGame(true);
}
void FBeacon::Pose(float Age,bool Visible,bool Main,bool Landing,float Lift)
{
    if(!Actor.IsValid())return;
    if(Actor->IsHidden()==Visible)Actor->SetActorHiddenInGame(!Visible);
    if(!Visible)return;
    if(Halo.IsValid())Halo->SetRelativeRotation(FRotator(0,Age*(Main?27.:11.),0));
    if(Hub.IsValid())
    {
        const double Height=Landing?1160.-720.*FMath::Clamp(Lift,0.f,1.f):102.;
        const double Bob=(Landing?13.:4.)*FMath::Sin(Age*(Landing?1.2f:2.2f));
        const FRotator Rotation=Landing?FRotator(1.2*FMath::Sin(Age),-34.+6.*FMath::Sin(Age*.39f),1.8*FMath::Cos(Age*.7f)):FRotator(0,Age*41.,0);
        Hub->SetRelativeLocationAndRotation(FVector(0,0,Height+Bob),Rotation);
    }
}
void FBeacon::Reset()
{
    if(Actor.IsValid())Actor->Destroy();
    Actor.Reset();Hub.Reset();Halo.Reset();Deck.Reset();FloorMark.Reset();
}
}
