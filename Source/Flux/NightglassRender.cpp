#include "NightglassRender.h"
#include "Field.h"
#include "Finish.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace Nightglass::Display
{
    static constexpr int N=5;
    static FTransform Hinge(FVector Pivot,FRotator Angle)
    {
        const auto Q=Angle.Quaternion();
        return FTransform(Q,Pivot-Q.RotateVector(Pivot));
    }
    static FVector Port(int32 Id)
    {
        switch(Id)
        {
            case Duet: return {30,0,2.5};
            case Hailstone: return {68,0,1};
            case Shiver: return {55,0,4.8};
            default: return {38,0,2.5};
        }
    }
    static float Dip(float T)
    {
        return FMath::SmoothStep(0.f,.2f,T)*(1-FMath::SmoothStep(.7f,1.f,T));
    }
    static float Drop(float T)
    {
        return FMath::SmoothStep(.16f,.4f,T)*(1-FMath::SmoothStep(.46f,.7f,T));
    }
    static void Pulse(UMaterialInstanceDynamic* Material,FColor Color,float Intensity)
    {
        if(Material)Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Color)*Intensity);
    }
    static void Set(UProceduralMeshComponent* Part,bool Visible)
    {
        if(Part->IsVisible()!=Visible)Part->SetVisibility(Visible);
    }
    // Mirror about the local XZ plane before applying a right-handed parent
    // rotation. Avoid composing rotated negative nonuniform scales.
    static FTransform Reflect(const FTransform& Off,const FTransform& Local)
    {
        const auto A=Local.Rotator();
        const auto R=Off.GetRotation()*FRotator(A.Pitch,-A.Yaw,-A.Roll).Quaternion();
        return FTransform(R,Off.TransformPosition(Local.GetLocation()),FVector(1,-1,1));
    }
}

bool FNightglassRender::LeftFree(const AField& F) const
{
    // Combat asks if the left hand is occupied with a cast.
    return !Paired()||F.Cast>0.f||Stow>.14f;
}

FVector FNightglassRender::Muzzle(AField& F,int32 Hand) const
{
    const FVector Local=Nightglass::Display::Port(F.P->Gun().Model);
    const FVector Point=Hand&&Paired()?OffHand.TransformPosition(Local):Local;
    return F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition(Point),Hand&&Paired()?-11.:0.);
}

FTransform FNightglassRender::Support() const
{
    return Nightglass::Display::Reflect(OffHand,FTransform(FVector(-6,4,-9)));
}

void FNightglassRender::Badge(AField& F)
{
    if(!Paired())return;
    static const TCHAR* Names[]={TEXT("vega_pin"),TEXT("moss_pin"),TEXT("lux_pin"),TEXT("flint_pin"),
        TEXT("nyx_pin"),TEXT("sol_pin"),TEXT("rook_pin"),TEXT("iris_pin"),TEXT("tern"),TEXT("briar"),TEXT("lyra"),TEXT("beryl"),TEXT("echo"),TEXT("ferris"),TEXT("kora"),TEXT("vale"),TEXT("juno"),TEXT("cairn"),TEXT("rill"),TEXT("orris"),TEXT("suri"),TEXT("kest"),TEXT("ziva"),TEXT("garr"),TEXT("ione"),TEXT("hexa"),TEXT("omar"),TEXT("seya"),TEXT("nox"),TEXT("tycho"),TEXT("oona"),TEXT("brax"),TEXT("tala"),TEXT("orin"),TEXT("vexa"),TEXT("ulix"),TEXT("zeno"),TEXT("amra"),TEXT("ivo"),TEXT("reko"),TEXT("opia"),TEXT("wren"),TEXT("neve"),TEXT("doro"),TEXT("suko"),TEXT("jada"),TEXT("voss"),TEXT("myra"),
        TEXT("aris"),TEXT("beck"),TEXT("ceto"),TEXT("dian"),TEXT("enzo"),TEXT("faye"),TEXT("goro"),TEXT("hali"),TEXT("ivar"),TEXT("lumi"),TEXT("pax"),TEXT("yara")};
    static_assert(UE_ARRAY_COUNT(Names)==Crew::Count);
    const int H=Crew::Valid(F.P->Hero)?F.P->Hero:0;
    FFluxVectorRig::Load(F.VectorParts[4].Get(),Names[H],-1);
}

void FNightglassRender::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Slide)
{
    using namespace Nightglass;
    *this=FNightglassRender{};
    if(!Handles(Id))return;
    Model=Id;
    static constexpr double Offsets[]={2.,3.15,2.15,2.65};
    F.Badge->SetRelativeLocation(FVector(0,-Offsets[Id-Nightglass::Duet],0));
    SlideMesh=Slide;
    const FString Name(Enamel::Model(Id));
    Ready=Slide&&F.Weapon->GetNumSections()>0&&F.ReloadMag->GetNumSections()>0&&F.VectorParts.Num()>=Display::N;
    if(Ready)
    {
        ActionSignal=FFluxVectorRig::Load(Slide,Name+TEXT("_action"),Finish);
        Ready=Slide->GetNumSections()>0;
        auto Mount=[&](int32 I,const TCHAR* Suffix,int32 Style)
        {
            auto* Part=F.VectorParts[I].Get();
            Signal[I]=FFluxVectorRig::Load(Part,Name+Suffix,Style);
            Ready&=Part->GetNumSections()>0;
            Visible[I]=true; LastGlow[I]=-1;
        };
        if(Id==Nightglass::Duet)
        {
            Mount(0,TEXT("_frame"),Finish);Mount(1,TEXT("_action"),Finish);
            Mount(2,TEXT("_mag"),Finish);
            FluxLoadGlove(F.VectorParts[3].Get(),FFluxHandRig::Asset(FFluxHandRig::Trigger),F.Hands);
            Badge(F);
            Visible[3]=Visible[4]=true;
            Ready&=F.VectorParts[3]->GetNumSections()>0&&F.VectorParts[4]->GetNumSections()>0;
        }
        else if(Id==Hailstone)
        {
            Mount(0,TEXT("_pawl_l"),Finish);Mount(1,TEXT("_pawl_r"),Finish);Mount(2,TEXT("_round"),-1);
        }
        else if(Id==Shiver)
        {
            for(int I=0;I<3;++I)Mount(I,TEXT("_blade"),Finish);
        }
        else
        {
            Mount(0,TEXT("_orbit"),Finish);
            for(int I=1;I<=3;++I)Mount(I,TEXT("_mote"),Finish);
        }
    }
    if(!Ready)
    {
        // Preserve a usable single complete assembly if a loose file is missing.
        for(auto& Part:F.VectorParts){Part->SetVisibility(false);Part->ClearAllMeshSections();}
        if(Slide)Slide->ClearAllMeshSections();
        F.ReloadMag->ClearAllMeshSections();
        FFluxVectorRig::Load(F.Weapon.Get(),Name+TEXT("_preview"),Finish);
        UE_LOG(LogTemp,Warning,TEXT("Nightglass fallback assembly %s"),*Name);
        return;
    }
    F.ReloadMag->SetRelativeTransform(FTransform::Identity);
    Step(F,0,0);
}

void FNightglassRender::Restore(AField& F) const
{
    if(!Ready)return;
    for(int I=0;I<Nightglass::Display::N;++I)
        Nightglass::Display::Set(F.VectorParts[I].Get(),Visible[I]&&F.Weapon->IsVisible());
}

FTransform FNightglassRender::CantedMagazine(float T)
{
    using namespace Nightglass::Display;
    const double D=Drop(T),H=FMath::Sin(PI*D);
    FVector Local(-4*D-4*H,2*D+(T<.43f?3:-4)*H,-32*D);
    // After the first 6 cm clear the grip, gravity wins over the tilted axis.
    // Both magazines fall down the view, avoiding the opposite wrist.
    const double Beyond=FMath::Max(0.,-Local.Z-6.);
    const double Pitch=FMath::DegreesToRadians(2.*Dip(T)),Roll=FMath::DegreesToRadians(45.*Dip(T));
    Local+=Beyond*FVector(-FMath::Sin(Pitch),FMath::Cos(Pitch)*FMath::Sin(Roll),1.-FMath::Cos(Pitch)*FMath::Cos(Roll));
    return FTransform(FRotator(-20*D,(T<.43f?16:-19)*H,5*D-14*H),Local);
}

void FNightglassRender::Duet(AField& F,float T,float Dt)
{
    using namespace Nightglass::Display;
    const auto& G=F.Glass;
    const float A=F.Aim;
    T=FMath::Clamp(T,0.f,1.f);
    const float RightT=FMath::Clamp(T/.88f,0.f,1.f);
    const float OtherT=FMath::Clamp((T-.12f)/.88f,0.f,1.f);
    const float R=G.Recoil(0),L=G.Recoil(1);
    const float Cast=FMath::Clamp(F.Cast/.4f,0.f,1.f);
    Stow=FMath::SmoothStep(0.f,.2f,Cast)*(1-FMath::SmoothStep(.80f,1.f,Cast));
    LeftFinger=FMath::FInterpTo(LeftFinger,L>.12f?1.f:0.f,Dt,34.f);
    const auto Raise=[&](bool Left,float U,float K)
    {
        const float D=Dip(U),Mag=Drop(U),H=Left?-1.f:1.f;
        const float Bob=F.Tune[6]*FMath::Min(1.f,float(F.GetVelocity().Size2D()/500.))*(1-A);
        const float Hold=FMath::SmoothStep(0.f,1.f,FMath::Clamp(F.Swap/.38f,0.f,1.f));
        const float Wrist=Left?Stow:0;
        FVector P(38-(Left?2*A:0)-4.25f*K-3*F.Carry+11*Mag+7*D,
            H*((Left?16+3*A:16-16*A)-3*D+5*Wrist)+Bob*FMath::Sin(F.Walk)*.75f,
            (Left?-16-.5f*A:-16+5*A)+6*D-19*Hold-7*F.Carry-19*Wrist-3*F.Landing+
            Bob*FMath::Sin(F.Walk*2.f)+.14f*FMath::Sin(F.Clock*2.f)*(1-A));
        FRotator Rot((Left?-2*A:0)+K*(5.5f-3.5f*A)+2*D-23*Hold-8*F.Carry-29*Wrist,
            H*((Left?-4-A:-4*(1-A))-10*D-6*F.Carry),H*(45*D+(Left?14*A:0.f)+K*3)+F.Bank*.63-8*F.Roll);
        return FTransform(Rot,P);
    };
    const FTransform Right=Raise(false,RightT,R),Left=Raise(true,OtherT,L);
    F.Weapon->SetRelativeTransform(Right);
    OffHand=Left.GetRelativeTransform(Right);OffHand.SetScale3D(FVector(1,-1,1));
    const auto LeftPart=[&](int I,const FTransform& Local)
    {
        F.VectorParts[I]->SetRelativeTransform(Reflect(OffHand,Local));
        Visible[I]=F.Cast<=.004f||Stow<.42f;
    };
    LeftPart(0,FTransform::Identity);
    LeftPart(1,FTransform(FVector(-3.8*L,0,0)));
    LeftPart(2,CantedMagazine(OtherT));
    LeftPart(3,FTransform(FRotator(0,-10.f*LeftFinger,0),FVector(1,3.45,-5.8)));
    LeftPart(4,FTransform(FVector(0,-2,0)));
    Visible[2]&=Drop(OtherT)<.96f;
    F.ReloadMag->SetRelativeTransform(CantedMagazine(RightT));
    Set(F.ReloadMag.Get(),F.Weapon->IsVisible()&&Drop(RightT)<.96f);
    SlideMesh->SetRelativeLocation(FVector(-3.8*R,0,0));
    const float Bright=G.Linked()?3.85f:1.5f;
    Pulse(ActionSignal.Get(),FColor(80,215,255),Bright+R*3);
    Pulse(Signal[1].Get(),FColor(80,215,255),Bright+L*3);
}

void FNightglassRender::Animate(AField& F,float T,float Dt)
{
    using namespace Nightglass;
    const auto& G=F.Glass;
    const float K=G.Recoil(0);
    const float Rack=FMath::Sin(PI*FMath::Clamp((T-.65f)*4.f,0.f,1.f));
    const float Travel=FMath::Max(K,Rack);
    auto Glow=[&](int I,FColor C,float V)
    {
        const float Q=FMath::RoundToInt(V*12.f)/12.f;
        if(Q!=LastGlow[I]){Display::Pulse(Signal[I].Get(),C,Q);LastGlow[I]=Q;}
    };
    const float Lift=Model==Hailstone?1.37f:Model==Shiver?.67f:.82f;
    if(K>0)
    {
        F.Weapon->AddLocalOffset(FVector(-3.34*Lift*K,0,.56*Lift*K));
        F.Weapon->AddLocalRotation(FRotator((3.15-1.78*F.Aim)*Lift*K,0,-.98*K));
    }
    if(Model==Hailstone)
    {
        SlideMesh->SetRelativeLocation(FVector(-4.2*Travel,0,0));
        for(int I=0;I<2;++I)
        {
            const int Side=I?1:-1;
            F.VectorParts[I]->SetRelativeTransform(Display::Hinge(FVector(42,Side*7,1),FRotator(0,Side*24*Travel,0)));
        }
        Visible[2]=F.Ammo>0&&K<.48f&&(T==0.f||T>.69f);
        const float Radius=.53f*(1.f-.68f*FMath::SmoothStep(.04f,.48f,K));
        Phase=FMath::Fmod(Phase+Dt*float(71+118*G.Flash()),360.f);
        F.VectorParts[2]->SetRelativeTransform(FTransform(FRotator(0,0,Phase),FVector(49,0,1-11*K),FVector(Radius)));
        Glow(2,FColor(61,249,232),2.14f+G.Flash()*2);
    }
    else if(Model==Shiver)
    {
        const float C=FMath::Clamp(G.Charge(),0.f,1.f);
        const float Stroke=3.6f*Travel+2.84f*C;
        SlideMesh->SetRelativeLocation(FVector(-Stroke,0,0));
        for(int I=0;I<3;++I)
        {
            const int Side=I==0?0:I==1?-1:1;
            const float Held=I==0?1.f:FMath::SmoothStep(I*.5f-.23f,I*.5f,C);
            const float Reach=(.25f+.75f*Held)*(1.f-FMath::SmoothStep(.05f,.84f,K));
            const float Scale=FMath::Max(.08f,Reach);
            const float Open=(2+4*C)*(1-.84f*F.Aim);
            const FVector P(40-Stroke-(I?1.1:0.),Side*(7.04+.34*C),4.79+(I?.28:0));
            F.VectorParts[I]->SetRelativeTransform(FTransform(FRotator(0,Side*Open,Side*12),P,FVector(Scale)));
            Visible[I]=F.Ammo>I&&K<.83f&&T<.12f;
            Glow(I,FColor(68,236,254),G.Blades()>I?2.8f+2.1f*C:1.12f);
        }
    }
    else
    {
        SlideMesh->SetRelativeLocation(FVector(-2.38*Travel,0,0));
        Phase=FMath::Fmod(Phase+Dt*(39.f+G.Streak()*44.f+202.f*K),360.f);
        const auto Orbit=Display::Hinge(FVector(26.11,0,2.5),FRotator(0,0,Phase));
        F.VectorParts[0]->SetRelativeTransform(Orbit);
        const FColor C=G.Crowned()?FColor(255,181,67):FColor(255,41,154);
        Display::Pulse(ActionSignal.Get(),C,G.Crowned()?5.f:1.61f);
        Display::Pulse(Signal[0].Get(),C,2.32f+2.f*G.Flash());
        for(int I=0;I<3;++I)
        {
            const int Side=I-1;
            const bool Lit=G.Streak()>I;
            const float Scale=Lit?1.f:.61f;
            const float R=Lit?FMath::Sin(F.Clock*4+I)*.19f:0.f;
            F.VectorParts[I+1]->SetRelativeTransform(FTransform(FRotator(0,0,Side*-18+R*44),
                FVector(-4.51,Side*3.22,7.86-.71*FMath::Abs(Side)+R),FVector(Scale)));
            Display::Pulse(Signal[I+1].Get(),C,Lit?4.41f:.28f);
        }
    }
}

void FNightglassRender::Step(AField& F,float Reload,float Dt)
{
    if(!Ready||!SlideMesh.IsValid())return;
    if(Model==Nightglass::Duet)Duet(F,Reload,Dt);
    else Animate(F,Reload,Dt);
    Restore(F);
}
