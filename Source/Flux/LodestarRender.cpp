#include "LodestarRender.h"
#include "Field.h"
#include "Finish.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace LodestarArt
{
    using namespace Lodestar;
    static FLinearColor Ink(int32 Id)
    {
        static const FColor Colors[]={FColor(255,53,110),FColor(115,229,255),FColor(68,247,225),FColor(97,197,255)};
        return FLinearColor::FromSRGBColor(Colors[FMath::Clamp(Id-Sundog,0,3)]);
    }
    static FTransform Hinge(const FQuat& R,const FVector& Q)
    {
        return FTransform(R,Q-R.RotateVector(Q));
    }
    struct FTravel
    {
        FTransform Parts[4]={FTransform::Identity,FTransform::Identity,FTransform::Identity,FTransform::Identity};
        float Slide=0,Cradle=0;
        bool Loaded=false;
    };
    static FTravel Read(int Id,float Phase,float Spin,float Wind,float T,bool Loaded)
    {
        FTravel R;
        if(!Handles(Id))return R;
        const double A=FMath::Clamp(double(Phase),0.,1.);
        const double K=1.-FMath::SmoothStep(.05,.94,A);
        const double Push=FMath::SmoothStep(.10,.44,A)*(1.-FMath::SmoothStep(.5,.995,A));
        const double Slide=FMath::Sin(PI*FMath::Clamp((T-.68f)/.22f,0.f,1.f));
        constexpr float HeatTravel[]={4.6f,4.9f,4.4f,5.6f};
        R.Slide=-HeatTravel[Id-Sundog]*float(FMath::Max(K,Slide));
        if(Id==Sundog)
        {
            R.Parts[0]=Hinge(FRotator(0,0,Spin).Quaternion(),{43,0,2.5});
            R.Parts[1].SetTranslation({-3.6*K,0,0});
        }
        if(Id==Chasm)
        {
            const double Pump=FMath::Max(Push,Slide);
            R.Cradle=float(-6.4*Pump);
            R.Parts[0].SetTranslation({R.Cradle,0,0});
            for(int32 I=0;I<2;++I)
            {
                const double Side=I?1.:-1.;
                const double Vent=FMath::Max(Pump,.42*Wind);
                R.Parts[1+I]=Hinge(FRotator(0,30.*Side*Vent,0).Quaternion(),{43,4.6*Side,2.5});
            }
        }
        if(Id==Bellvine)
        {
            const double Bloom=1.-FMath::SmoothStep(.29,.89,A);
            for(int32 I=0;I<3;++I)
            {
                const auto P=FRotator(0,0,60.+120.*I).Quaternion();
                const FVector Q=FVector(44,0,2.5)+P.RotateVector({0,0,5});
                R.Parts[I]=Hinge(P*FRotator(32.*Bloom,0,0).Quaternion()*P.Inverse(),Q);
            }
            R.Loaded=Loaded&&A>=.76&&(T<=0.f||T>.78f);
            R.Parts[3]=FTransform(FQuat::Identity,{47.+3.*FMath::SmoothStep(.76,1.,A),0,2.5},FVector(.51));
        }
        if(Id==Krait)
        {
            const double P=FMath::SmoothStep(.04,.38,A)*(1.-FMath::SmoothStep(.48,.97,A));
            R.Parts[0].SetTranslation({-4.5*K,-1.9*K,0});
            R.Parts[1].SetTranslation({-4.5*P,1.9*P,0});
            R.Parts[2]=Hinge(FRotator(0,0,Spin).Quaternion(),{56,0,2.5});
        }
        return R;
    }
}

void FLodestarRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Signal)
{
    *this=FLodestarRig{};
    if(!Lodestar::Handles(Id)||!Action||F.VectorParts.Num()<4)return;
    Model=Id;Drive=Action;Lamps[0]=Signal;
    F.Badge->SetRelativeLocation({0,-3.15,0});
    bool Valid=F.Weapon->GetNumSections()&&Action->GetNumSections()&&F.ReloadMag->GetNumSections();
    const FString Name(Enamel::Model(Model));
    auto Load=[&](int I,const TCHAR* Suffix)
    {
        auto* Part=F.VectorParts[I].Get();
        Lamps[I+1]=I==3?Lodestar::Projectile(Part,Model):FFluxVectorRig::Load(Part,Name+Suffix,Finish);
        Visible[I]=Part->GetNumSections()>0;
        Valid&=Visible[I];
    };
    switch(Id)
    {
    case Lodestar::Sundog: Load(0,TEXT("_rotor"));Load(1,TEXT("_sleeve"));break;
    case Lodestar::Chasm: Load(0,TEXT("_cradle"));Load(1,TEXT("_vent_l"));Load(2,TEXT("_vent_r"));break;
    case Lodestar::Bellvine: Load(0,TEXT("_petal0"));Load(1,TEXT("_petal1"));Load(2,TEXT("_petal2"));Load(3,TEXT("_seed"));break;
    case Lodestar::Krait: Load(0,TEXT("_fin_l"));Load(1,TEXT("_fin_r"));Load(2,TEXT("_rotor"));break;
    default:break;
    }
    if(!Valid)
    {
        UE_LOG(LogTemp,Warning,TEXT("Incomplete Lodestar assembly. Using preview for %s"),*Name);
        for(auto& Part:F.VectorParts)Part->SetVisibility(false);
        Action->ClearAllMeshSections();
        F.ReloadMag->ClearAllMeshSections();
        FFluxVectorRig::Load(F.Weapon.Get(),Name+TEXT("_preview"),Finish);
        *this=FLodestarRig{};
        return;
    }
    Pose(F,0,0);
    Restore(F);
}
void FLodestarRig::Restore(AField& F)const
{
    if(!Active())return;
    for(int32 I=0;I<F.VectorParts.Num();++I)
    {
        auto* Part=F.VectorParts[I].Get();
        const bool Show=I<4&&Visible[I]&&F.Weapon->IsVisible();
        if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
    }
}
void FLodestarRig::Shot(AField& F)
{
    if(!Active())return;
    Fresh=true;Elapsed=0;
    const float Interval=FMath::Max(.03f,F.P->IntervalFor(F.P->Equipped));
    Duration=FMath::Clamp(Interval*.94f,.055f,Model==Lodestar::Chasm?.4f:Model==Lodestar::Bellvine?.32f:.18f);
    PrevSpin=FMath::Fmod(Spin,360.f);
    Spin=PrevSpin+(Model==Lodestar::Krait?120.f:90.f);
}
void FLodestarRig::Pose(AField& F,float T,float Delta)
{
    if(!Active()||!Drive.IsValid())return;
    if(!Fresh)Elapsed=FMath::Min(1.f,Elapsed+Delta);
    Fresh=false;
    const auto& L=F.Lode;
    const float R=FMath::Clamp(Elapsed/Duration,0.f,1.f);
    const float Start=Model==Lodestar::Sundog&&L.Chain==4?.54f:1.f;
    const float Angle=FMath::Lerp(PrevSpin,Spin,FMath::SmoothStep(0.f,Start,R));
    const auto Play=LodestarArt::Read(Model,R,Angle,L.Wind,T,F.Ammo>0);
    Stroke=Play.Slide;
    Cradle=Play.Cradle;
    Drive->SetRelativeLocation({Stroke,0,0});
    if(Model==Lodestar::Bellvine)Visible[3]=Play.Loaded;
    for(int I=0;I<4;++I)if(Visible[I])F.VectorParts[I]->SetRelativeTransform(Play.Parts[I]);
    Restore(F);
    const bool Ready=(Model==Lodestar::Krait&&L.WindowOpen())||(Model==Lodestar::Chasm&&L.Perfect())||
                     (Model==Lodestar::Sundog&&L.Chain==3);
    const float Pre=Model==Lodestar::Krait?L.Beat:Model==Lodestar::Chasm?L.Wind:L.Chain*.14f;
    const int32 Level=FMath::Clamp(FMath::RoundToInt(3.f+4.f*Pre+5.f*L.Pulse+L.Cooled*6.f),0,16);
    const int32 Code=Level+(Ready?32:0);
    if(LastStage==Code)return;
    LastStage=Code;
    const auto Tint=FMath::Lerp(LodestarArt::Ink(Model),FLinearColor::White,Ready?.66f:0.f);
    for(const auto& Lamp:Lamps)if(auto* Mat=Lamp.Get())Mat->SetVectorParameterValue(TEXT("Color"),Tint*(.61f*Level));
}
void FLodestarRig::ReloadPose(AField& F,float Dip)const
{
    if(!Active()||Dip<=0)return;
    FRotator R=F.Weapon->GetRelativeRotation();
    FVector P=F.Weapon->GetRelativeLocation();
    P.Z-=6.3*Dip;
    R.Pitch-=7.*Dip;R.Yaw+=9.*Dip;R.Roll-=5.*Dip;
    F.Weapon->SetRelativeLocationAndRotation(P,R);
}
namespace Lodestar
{
FVector Tip(AField& F,int Side)
{
    const int M=F.P->Gun().Model;
    const double X=M==Sundog?57.:M==Chasm?64.:M==Bellvine?63.:75.;
    return F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition({X,M==Chasm?2.25*Side:0.,2.5}),M==Chasm?2.25*Side:0.);
}
UMaterialInstanceDynamic* Projectile(UProceduralMeshComponent* Part,int Model)
{
    if(!Part||(Model!=Chasm&&Model!=Bellvine))return nullptr;
    auto* Glow=FFluxVectorRig::Load(Part,Model==Bellvine?TEXT("bellvine_seed"):TEXT("chasm_shard"),-1);
    if(Glow)Glow->SetVectorParameterValue(TEXT("Color"),LodestarArt::Ink(Model)*4.2f);
    return Glow;
}
void Flash(AField& F,int Side)
{
    const int M=F.P->Gun().Model;
    if(!Handles(M))return;
    F.LodeView.Shot(F);
    const bool PairShot=M==Chasm&&!Side;
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Center=Tip(F,Side);
    const double Gap=FVector::DistSquared(Eye,Center);
    if(Gap<16.*16.||Gap>285.*285.)return;
    FCollisionQueryParams Params(NAME_None,false,&F);
    if(F.GetWorld()->LineTraceTestByChannel(Eye,Center,ECC_Visibility,Params))return;
    const auto Ink=LodestarArt::Ink(M);
    F.FlashLight->SetWorldLocation(Center);
    F.FlashLight->SetLightColor(Ink);
    F.Energy=PairShot?.064f:M==Krait?.027f:.045f;
    F.FlashLight->SetIntensity(F.Energy*26300.f*FluxOutput::Lamp(F.OutputCab.Applied.Flash));
    const auto Orientation=F.Weapon->GetComponentQuat();
    const auto D=Orientation.GetAxisX(),L=Orientation.GetAxisY();
    const auto Axis=M==Krait?Orientation.GetAxisZ():L;
    const int Rays=M==Bellvine?3:M==Chasm?6:M==Krait?2:4;
    const int Hue=M==Sundog?0:M==Bellvine?1:2;
    for(int Port=0;Port<(PairShot?2:1);++Port)
    {
        const FVector Start=PairShot?Tip(F,Port?1:-1):Center;
        F.Flare(Start,Ink,M==Krait?9:PairShot?17:13,.048f,M==Bellvine?1:2,1.38f);
        for(int I=0;I<Rays&&F.Sparks.Num()<238;++I)
        {
            const double Spin=M==Sundog?F.LodeView.Spin:M==Bellvine?60.:M==Krait?F.LodeView.Spin*.5:Port*30.;
            const auto Out=Axis.RotateAngleAxis(I*360./Rays+Spin,D);
            if(M==Chasm)F.Particle(Start+Out*2.,Out*172.+D*288.,FVector(8,1,1),.088f,true);
            else if(M==Krait)
            {
                const FVector Mid=Start+D*12.+Out*(4.+1.6*I);
                F.TraceLight(Start,Mid,Hue,.72f,.042f);
                F.TraceLight(Mid,Start+D*24.+Out*.3,Hue,.55f,.052f);
            }
            else F.TraceLight(Start+Out*1.4,Start+D*(M==Sundog?21.:13.)+Out*(M==Sundog?6.:10.),Hue,.92f,.055f);
        }
    }
}
}


#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLodestarMotions,"Flux.Lodestar.Art",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLodestarMotions::RunTest(const FString&)
{
    using namespace Lodestar;
    int Tests=0;
    for(int M=Sundog;M<=Krait;++M)
    for(int Step=0;Step<=110;++Step)
    for(int Input=0;Input<4;++Input)
    for(int Load=0;Load<=16;++Load)
    {
        const float U=Step*.01f;
        const float T=Load/16.f;
        const auto R=LodestarArt::Read(M,U,132.*Step,Input/3.f,T,Input!=3);
        ++Tests;
        for(const auto& Part:R.Parts)
            if(Part.ContainsNaN()||!Part.GetRotation().IsNormalized()||Part.GetScale3D().GetMin()<.50)
                return TestTrue(TEXT("finite positive transforms"),false);
        if(R.Slide>1.e-4f||R.Slide<-5.601f)return TestTrue(TEXT("bolt stroke within socket"),false);
        if(M==Sundog||M==Krait)
        {
            const FVector Pin(M==Krait?56.:43.,0,2.5);
            const int I=M==Krait?2:0;
            if(!R.Parts[I].TransformPosition(Pin).Equals(Pin,.001))return TestTrue(TEXT("axial pivot"),false);
        }
        if(M==Chasm)
        {
            if(!FMath::IsNearlyEqual(R.Parts[0].GetTranslation().X,double(R.Cradle),.001)||R.Cradle< -6.401f)
                return TestTrue(TEXT("sliding hand contact"),false);
            for(int I=0;I<2;++I)
            {
                const FVector Port(43,I?4.6:-4.6,2.5);
                if(!R.Parts[I+1].TransformPosition(Port).Equals(Port,.001))return TestTrue(TEXT("vent pivot"),false);
            }
        }
        if(M==Bellvine)
        {
            if(R.Loaded&&(Step<76||Input==3||(Load>0&&Load<=12)))return TestTrue(TEXT("seed handoff"),false);
            for(int I=0;I<3;++I)
            {
                const FVector Pin=FVector(44,0,2.5)+FRotator(0,0,60.+I*120.).RotateVector({0,0,5});
                if(!R.Parts[I].TransformPosition(Pin).Equals(Pin,.001))return TestTrue(TEXT("petal hinge"),false);
            }
        }
    }
    return TestEqual(TEXT("Transform samples"),Tests,30192);
}
#endif

