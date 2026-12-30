#include "CoastRun.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"

namespace CoastRun
{
namespace Motion
{
static void Upload(UInstancedStaticMeshComponent* Group,const TArray<FTransform>& Buffer)
{
    if(!Group||Buffer.IsEmpty())return;
    if(Group->GetInstanceCount()!=Buffer.Num())
    {
        Group->ClearInstances();
        Group->AddInstances(Buffer,false,false,false);
    }
    else Group->BatchUpdateInstancesTransforms(0,Buffer,false,true,true);
    if(!Group->IsVisible())Group->SetVisibility(true);
}

static void Set(UProceduralMeshComponent* Mesh,const FTransform& Local)
{
    if(Mesh)Mesh->SetRelativeTransform(Local,false,nullptr,ETeleportType::TeleportPhysics);
}

// A single travelling wave climbs along 32 sections of the grandstand.
// Each baton originates at the right hand of a real fan in coastrun_terrace.
static void Stands(TArray<FTransform>& Out,double Now,double Response)
{
    constexpr double Hands[Seats][2]={{-799.,147.929},{-292.088,162.114},{183.918,148.601},{685.647,169.029}};
    for(int I=0;I<Sections;++I)
    {
        const FRotator Face(0,90.*(I/Rows),0);
        const FVector At(TerraceX-32.,TerraceY(I%Rows),TerraceZ);
        for(int J=0;J<Seats;++J)
        {
            const double Raise=Cheer(Now-.087*J,I);
            const FRotator Tilt(0,0,16.*std::sin(Now*1.62+J*1.88+I));
            const double Half=8.+53.*Raise+24.*Response;
            const FVector Palm=At+FVector(0,Hands[J][0]+5.,Hands[J][1]+13.);
            const FVector Point=Face.RotateVector(Palm+Tilt.RotateVector(FVector(0,0,Half)));
            Out.Emplace(Face.Quaternion()*Tilt.Quaternion(),Point,FVector(.145,.175,Half*.02));
        }
    }
}

// Regional particles stay above cover or beyond the perimeter. Only the
// player's finish ripples rise from the floor and they never reach the eye.
static void Drift(TArray<FTransform>& Out,const FMountRig& Rig,int Kind,const FPose& Frame,
                  double Now,double Response)
{
    for(int J=0;J<Fragments;++J)
    {
        const double Phase=Wrap(J*.6180339+Now*(.32+.049*(J%5)));
        const double Height=4.*Phase*(1.-Phase);
        const double Scatter=.08+.92*std::sin(Phase*ArcLength);
        const double T=J*2.399963+Now*.22;
        const double DX=std::cos(T),DY=std::sin(T);
        double Fade=Scatter*(.63+.37*Frame.Spray);
        FVector Local=FVector::ZeroVector,Size=FVector::OneVector;
        FRotator Facing(0,T*360./Turn,0);
        if(Kind==Wildcoast::Cinder)
        {
            const double Radius=44.+(163.+31.*std::sin(J))*Phase;
            Local={DX*Radius,DY*Radius,667.+Height*(123.+387.*Frame.Stretch+23.*(J%3))};
            Size={13.,13.,39.};
            Facing.Pitch=119.*Phase-48.;
        }
        else if(Kind==Wildcoast::Water)
        {
            // Blue beads thrown off alternating sides of the upper rim.
            const double X=(J%2?1.:-1.)*(238.+Phase*(24.+68.*Height));
            Local={X,174.+131.*Phase+29.*DX,749.+96.*Height-Phase*Phase*679.};
            Size={9.,11.,55.};
            Facing=FRotator(0,0,21.*(1.-Phase));
        }
        else if(Kind==Wildcoast::Island)
        {
            const double Radius=68.+208.*Phase;
            const bool Surfacing=Frame.Pitch>=0.;
            Local={Frame.X+DX*Radius,Frame.Y+DY*Radius+(Surfacing?-78.:78.),-64.+267.*Height};
            Size={13.,16.,52.};
            Facing.Pitch=85.*Phase-29.;
            Fade*=Frame.Spray;
            if(Frame.Spray<.01)Local.Z=-205.;
        }
        else if(Kind==Wildcoast::Desert)
        {
            // Small strips of loose sailcloth in the gust behind each kite.
            const double Fall=Phase*(402.+20.*(J%5));
            Local={Frame.X+63.+662.*Phase,Frame.Y+143.*DY+53.*Height,Frame.Z-Fall+46.*DX};
            Size={58.,14.,4.};
            Facing=FRotator(17.*DY,13.*DX,Phase*200.+14.*J);
        }
        else
        {
            // A wide arch of smaller samaras, falling outside the pine crown.
            const double Radius=120.+388.*Phase;
            Local={Frame.X+Radius*DX,Frame.Y+Radius*DY,Frame.Z+46.*Height-Phase*571.};
            Size={35.,12.,5.};
            Facing.Roll=102.*std::sin(Now*2.+J);
        }
        const double Strength=FMath::Max(.002,Fade*(1.+Response*.33));
        Out.Emplace(Rig.Base.GetRotation()*Facing.Quaternion(),Rig.Base.TransformPosition(Local),
                    Size*(Strength/100.));
    }
}

static void Ripples(TArray<FTransform>& Out,const FCourse& Course,int Kind)
{
    const bool Finished=Course.LastRoute>=0&&Course.Clock-Course.Finish<1.43;
    if(!Finished)
    {
        // Keep the batch size stable without moving any visible motes.
        for(int I=0;I<Wake;++I)
            Out.Emplace(FQuat::Identity,FVector(0,0,-2600.),FVector(.001));
        return;
    }
    const auto& Target=Course.Route.Sites[Course.LastRoute];
    const double Since=Course.Clock-Course.Finish;
    for(int I=0;I<Wake;++I)
    {
        const double A=I*Turn/Wake;
        const double T=Clamp((Since-(I%2)*.16)/(1.27-.085*(I%3)));
        const double W=4.*T*(1.-T),Ring=43.+278.*(1.-(1.-T)*(1.-T));
        const double X=Course.ExitSign*(Stripe+161.*T)+Ring*std::cos(A);
        const double Y=Ring*std::sin(A);
        const double Lift=Kind==Wildcoast::Water||Kind==Wildcoast::Island?4.:18.+18.*(I%3);
        const FVector At(Target.WorldX(X,Y),Target.WorldY(X,Y),12.+Lift*W);
        const FRotator Look(0,A*360./Turn+(Target.Vertical?90.:0.),Kind==Wildcoast::Cinder?24.:0.);
        Out.Emplace(Look,At,FVector(.048,.56,.033)*FMath::Max(.003,W));
    }
}
}

void FMountRig::Place(int Kind,const FPose& Frame)const
{
    const FRotator Angle(Frame.Pitch,Frame.Yaw,Frame.Roll);
    const FVector At(Frame.X,Frame.Y,Frame.Z);
    const FVector Scale(Frame.Scale,Frame.Scale,Frame.Stretch*Frame.Scale);
    const FTransform World=FTransform(Angle,At,Scale)*Base;
    Motion::Set(Body.Get(),World);
    if(Kind==Wildcoast::Island)
    {
        auto Wing=[&](int Sign,UProceduralMeshComponent* Part){
            // A positive UE roll sends +Y down. Both tips rise together.
            const FTransform Joint(FRotator(0,0,-Sign*Frame.Flap),FVector(0,Sign*64.,0));
            Motion::Set(Part,Joint*World);
        };
        Wing(-1,Port.Get());
        Wing(1,Starboard.Get());
    }
}

void FChannel::ShowGauges()
{
    GaugeBatch.Reset();
    for(int I=0;I<Course.Route.Built;++I)
    {
        const auto& Site=Course.Route.Sites[I];
        const auto& State=Course.Runner[I];
        const double Charge=State.Ready(Course.Clock)?1.:Clamp(1.-(State.Next-Course.Clock)/Reset);
        const FRotator Facing(0,Site.Vertical?90.:0.,0);
        for(int End:{-1,1})for(int Side:{-1,1})
        {
            const bool Destination=State.Direction==End;
            const double U=End*Stripe,V=Side*393.;
            const double Span=State.Ready(Course.Clock)?119.:10.+76.*Charge;
            const double X=U+End*47.-End*Span*.5;
            const FVector Bar(Site.WorldX(X,V),Site.WorldY(X,V),9.);
            GaugeBatch.Emplace(Facing,Bar,FVector(Span*.01,Destination?.28:.135,.033));
            const double Indicator=Destination&&Budget.Animate?Wave(Wrap(Visual*.94)-.5,.49):0.;
            const double Rail=End*(Stripe-99.-196.*Indicator);
            const FVector Tick(Site.WorldX(Rail,V*.89),Site.WorldY(Rail,V*.89),9.5);
            GaugeBatch.Emplace(Facing,Tick,FVector(Destination?.78:.18,Destination?.17:.096,.025));
        }
    }
    Motion::Upload(Gauges.Get(),GaugeBatch);
}

void FChannel::Illuminate()
{
    auto* Glow=Light.Get();
    if(!Glow||!Budget.Lamp)return;
    double Closest=1610.*1610.;
    int Selected=INDEX_NONE;
    if(Course.OnGround)for(int I=0;I<Course.Route.Built;++I)
    {
        const auto& Site=Course.Route.Sites[I];
        const double D=Site.Distance2(Course.LastX,Course.LastY);
        if(D<Closest){Closest=D;Selected=I;}
    }
    if(Selected==INDEX_NONE){Glow->SetIntensity(0.f);return;}
    const auto& Site=Course.Route.Sites[Selected];
    const double Offset=FMath::Clamp(Site.Along(Course.LastX,Course.LastY),-Stripe,Stripe);
    const double Response=Course.LastRoute==Selected?Answer(Course.Clock-Course.Finish):0.;
    const double Energy=Smooth(1.-Closest/(1610.*1610.));
    const double GlowBase=Course.Runner[Selected].Ready(Course.Clock)?574.:72.;
    Glow->SetRelativeLocation(FVector(Site.WorldX(Offset,0.),Site.WorldY(Offset,0.),159.));
    Glow->SetIntensity(float(Energy*(GlowBase+928.*Response)));
}

void FChannel::Atmosphere()
{
    ParticleBatch.Reset();
    const double Response=Answer(Course.Clock-Course.Finish);
    for(const auto& Rig:Rigs)
    {
        const double Seconds=Visual+Rig.Phase;
        const auto Frame=Pose(Kind,Seconds,Response);
        Rig.Place(Kind,Frame);
        if(Budget.Particles&&Kind!=Wildcoast::Stadium)
            Motion::Drift(ParticleBatch,Rig,Kind,Frame,Seconds,Response);
    }
    if(!Budget.Particles)return;
    if(Kind==Wildcoast::Stadium)Motion::Stands(ParticleBatch,Visual,Response);
    Motion::Ripples(ParticleBatch,Course,Kind);
    Motion::Upload(Particles.Get(),ParticleBatch);
}

void FChannel::Drive(FLimits Settings,double Dt)
{
    Budget=Settings;
    if(LastKey!=Budget.Key())
    {
        LastKey=Budget.Key();
        UntilUpdate=0.;
        // Hide on the exact frame an accessibility or focus guard starts.
        if(Particles.IsValid()&&!Budget.Particles)Particles->SetVisibility(false);
        if(Light.IsValid()&&!Budget.Lamp)Light->SetIntensity(0.f);
    }
    const double Delta=FMath::Clamp(Dt,0.,.1);
    if(Budget.Animate)Visual+=Delta;
    UntilUpdate-=Delta;
    if(UntilUpdate>0.)return;
    UntilUpdate=Budget.Animate?(HighFX?.041:.067):.12;
    ShowGauges();
    if(Budget.Animate)Atmosphere();
    Illuminate();
}
}
