#include "Canticle.h"
#include "CanticleFlight.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

int32 FCanticle::Pieces() const
{
    int32 N=0;
    for(const auto& M:Art)if(M.IsValid())++N;
    return N;
}

void FCanticle::Conjure(AField& F)
{
    // The same vertex colors drive the Blender materials and the game's
    // emissive sections. One compact assembly lives for the current release.
    static const TCHAR* Name[]={
        TEXT("canticle_relay"),TEXT("canticle_skyfall"),TEXT("canticle_frost"),
        TEXT("canticle_starling"),TEXT("canticle_surge"),TEXT("canticle_mirror"),
        TEXT("canticle_briar"),TEXT("canticle_sun")
    };
    static_assert(UE_ARRAY_COUNT(Name)==Canticles::Schools);
    const int Id=Verse.Finish;
    const int Count=Id==2||Id==6?6:Id==3?3:Id==4?2:Id==5?Mirrors:Id==1||Id==7?Verse.Count():1;
    for(int I=0;I<Count;++I)
    {
        const TCHAR* Source=Name[Id];
        Seat[I]=Point;
        if(Id==2||Id==6)
        {
            // Plant against actual architecture. Don't place through a wall.
            // Open an aisle around the cast ray. A center post would hide
            // the actual target behind the nearest ice or briar decoration.
            const auto Offset=Right.RotateAngleAxis(I*60.,FVector::UpVector)*(Id==2?385.:360.);
            const auto Site=Canticles::Clip(F,Point,Point+Offset,39.);
            if((Site-Point).SizeSquared()<120.*120.)continue;
            FHitResult Floor;
            const bool Found=ArcFlight::Trace(F,Site,Site-FVector(0,0,280),Floor)&&!Floor.bStartPenetrating;
            Seat[I]=Found?FVector(Floor.ImpactPoint)+FVector(0,0,4):Site;
        }
        if(Id==3&&I)Source=I==1?TEXT("canticle_wing_l"):TEXT("canticle_wing_r");
        if(Id==1)
        {
            Seat[I]=Side(F,I);
            if(I&&(Seat[I]-Point).SizeSquared()<196.*196.)continue;
        }
        Art[I]=ArcFlight::Part(F,Source,Seat[I]);
    }
    Show(F);
}

void FCanticle::Show(AField& F)
{
    const int Id=Verse.Finish;
    const double T=Elapsed;
    const double Detail=F.Tune[6]<.5f?.22:1.;
    const auto Lens=F.Eye->GetComponentLocation();
    const double Tail=FMath::Clamp((Verse.Life()-T)/.21,0.,1.);
    const double Rise=FMath::Clamp(T/.14,0.,1.);
    const double Scale=(1.-FMath::Square(1.-Rise))*Tail;
    const bool Spark=T>=GlowTime&&Detail>.5;
    if(Spark)GlowTime=T+.082;
    const auto Tint=ArcFlight::Tint(Id);
    auto Put=[&](int N,FVector Where,FRotator Angle,double Size)
    {
        auto* Mesh=Art[N].Get();
        if(!Mesh)return;
        const bool Visible=Size>.01&&(Where-Lens).SizeSquared()>116.*116.;
        if(Mesh->IsVisible()!=Visible)Mesh->SetVisibility(Visible);
        if(Visible)ArcFlight::Place(Art[N],Where,Angle,Size);
    };
    switch(Id)
    {
    case 0:
    {
        const auto P=Relay+FVector(0,0,81.+Detail*19.*FMath::Sin(T*8.));
        Put(0,P,FRotator(0,T*410.*Detail,T*80.*Detail),Scale);
        if(Spark)F.Flare(P,Tint,121,.12f,1);
        break;
    }
    case 1:
        for(int I=0;I<Verse.Count();++I)
        {
            if(!Art[I].IsValid())continue;
            const double Flight=FMath::Clamp((T-I*.17)/.66,0.,1.);
            const double Size=FMath::Min(1.,Flight*3.)*(I?.74:1.)*(Flight>=1.?0.:1.);
            const auto Summit=!I?Ledge:Canticles::Clip(F,Seat[I],Seat[I]+FVector(0,0,570),34.);
            const auto Where=FMath::Lerp(Summit,Seat[I],Flight*Flight);
            Put(I,Where,FRotator(0,T*270.*Detail+I*33.,0),Size);
            if(Spark&&Size>.15)
            {
                F.Flare(Where,Tint,155,.13f,1);
                F.Particle(Where,FVector(0,0,256),FVector(9,6,19),.18f,false);
            }
        }
        break;
    case 2:
    case 6:
        for(int I=0;I<6;++I)
        {
            if(!Art[I].IsValid())continue;
            const double Burst=FMath::Max(0.,FMath::Cos(7.95*(T-.18)));
            const double Beat=Id==2?.22*Burst:.085*FMath::Sin(T*6.+I*.55);
            const double Bloom=FMath::Clamp((T-I*.023)/.18,0.,1.);
            const FVector Ray=F.GetControlRotation().Vector();
            const auto Stem=Seat[I]+FVector(0,0,84)-Lens;
            const auto SideGap=(Stem-Ray*FMath::Max(0.,Ray|Stem)).Size();
            const double Sight=.17+.83*FMath::SmoothStep(55.,141.,SideGap);
            const double Size=(1.+Detail*Beat)*(1.-FMath::Square(1.-Bloom))*Tail*Sight;
            const auto Yaw=(Eye-Seat[I]).Rotation().Yaw;
            Put(I,Seat[I],FRotator(0,Yaw+Detail*12.*FMath::Sin(T*4.+I),0),Size);
            if(Spark&&Size>.32&&(I+int(T*11.))%3==0)
                F.Particle(Seat[I]+FVector(0,0,86.*Size),FVector(0,0,119),FVector(6,5,11),.24f,true);
        }
        break;
    case 3:
    {
        const auto Previous=Hawk;
        Hawk=Canticles::Familiar(F,T);
        const auto Yaw=F.GetControlRotation().Yaw;
        const auto Pitch=Detail*(5.*FMath::Sin(6.*T)+4.);
        const auto Roll=Detail*7.*FMath::Sin(3.1*T);
        const double Flap=Detail*30.*FMath::Sin(T*14.5+.53*FMath::Sin(T*5.))+6.;
        const FRotator Body(Pitch,Yaw,Roll);
        Put(0,Hawk,Body,Scale);
        for(int I=1;I<=2;++I)
        {
            const int Sign=I==1?-1:1;
            const auto Joint=Hawk+Body.RotateVector(FVector(0,Sign*7.,3.)*Scale);
            Put(I,Joint,FRotator(Pitch,Yaw,Roll-Sign*Flap),Scale);
        }
        if(Spark&&(Previous-Hawk).SizeSquared()<130.*130.)
            F.Particle(Hawk,Body.RotateVector(FVector(-110,0,-30)),FVector(11,3,3),.21f,true);
        break;
    }
    case 4:
        for(int I=0;I<2;++I)
        {
            const auto P=Surge(F,I,FMath::Clamp((T-.08)/.77,0.,1.));
            const double Yaw=(Right*(I?1.:-1.)).Rotation().Yaw;
            Put(I,P,FRotator(0,Yaw,Detail*7.*FMath::Sin(T*10.)),Scale);
            if(Spark)F.Particle(P,FVector(0,0,238),FVector(13,4,7),.25f,true);
        }
        break;
    case 5:
        for(int I=0;I<Verse.Mirrors();++I)
        {
            const auto Yaw=F.GetControlRotation().Yaw+360.*(I+.5)/Verse.Mirrors()+T*98.*Detail;
            const auto Offset=FRotator(0,Yaw,0).Vector()*192.+FVector(0,0,-79.+Detail*14.*FMath::Sin(T*6.+I));
            const auto P=Canticles::Clip(F,Lens,Lens+Offset,21.);
            Put(I,P,FRotator(0,Yaw,15.*Detail*FMath::Cos(T*4.+I)),I<Mirrors?Scale:0.);
        }
        break;
    case 7:
        for(int I=0;I<Verse.Count();++I)
        {
            const auto Axis=Direction.RotateAngleAxis(!I?0.:I==1?-9.:9.,FVector::UpVector);
            const auto P=Canticles::Clip(F,Eye,Eye+Axis*(315.+70.*I),14.);
            const double Spin=Detail*(I==1?-1.:1.)*T*235.;
            Put(I,P,FRotator(Axis.Rotation().Pitch,Axis.Rotation().Yaw,Spin),Scale*(I?.64:1.));
        }
        break;
    }
}
