#include "Helio.h"
#include "Field.h"
#include "ShotSweep.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FHelio::Build(AField& F)
{
    auto Add=[&](const TCHAR* Name)
    {
        auto* M=NewObject<UProceduralMeshComponent>(&F);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(false);M->SetReceivesDecals(false);M->SetVisibility(false);
        Lamps.Add(Carillon::Load(M,Name));
        Parts.Add(M);
        M->RegisterComponent();
    };
    if(Kit.Hero==Crew::Kora)
    {
        Add(TEXT("sunsteel_shard"));Add(TEXT("sunsteel_shard"));
        for(int I=0;I<Kit.Capacity;++I)Add(TEXT("sunsteel_knot"));
    }
    else for(int I=0;I<2;++I)
    {
        Add(TEXT("waystone_base"));Add(TEXT("waystone_bloom"));
        for(int J=0;J<3;++J)Add(TEXT("waystone_fin"));
    }
}

void FHelio::Pose(AField& F)
{
    const bool Sun=Kit.Hero==Crew::Kora;
    const FLinearColor Tone=FLinearColor::FromSRGBColor(Sun?FColor(255,207,85):FColor(98,255,224));
    auto Put=[&](int I,FVector P,FRotator R,double Size,float Light)
    {
        if(auto* M=Parts[I].Get())
        {
            if(Size<.02){M->SetVisibility(false);return;}
            M->SetWorldTransform(FTransform(R,P,FVector(Size)));
            M->SetVisibility(true);
            if(auto* Lamp=Lamps[I].Get())Lamp->SetVectorParameterValue(TEXT("Color"),Tone*Light);
        }
    };
    const float Impact=Flash/.16f;
    const double Time=Elapsed;
    if(Sun)
    {
        const FVector Eye=F.Eye->GetComponentLocation();
        const FQuat View=F.GetControlRotation().Quaternion();
        const double Deploy=FMath::SmoothStep(0.,.14,Time);
        const double Fold=FMath::SmoothStep(double(Kit.Duration),double(Kit.Duration)+SunRules::Cut,Time);
        // Scale the fan with horizontal FOV so aiming never loses the guard
        // beyond the frustum. The center of the sight remains open.
        const double Spread=FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(.5*F.Eye->FieldOfView)),.24,1.25);
        const double Gain=Spread*Deploy;
        for(int I=0;I<2;++I)
        {
            const int Sign=I?1:-1;
            const FVector P=Eye+View.RotateVector(FVector(104.-Impact*7.,Sign*(72.-35.*Fold)*Spread,
                Spread*(-21.+4.*FMath::Sin(Time*6.)-17.*(1.-Deploy)+Fold*12.)));
            const FQuat Q=View*FRotator(0,180.+Sign*26.,Sign*(28.+Fold*65.+5.*FMath::Sin(Time*9.))).Quaternion();
            Put(I,P,Q.Rotator(),Nightglass::Projectile::Reach(F,Eye,P)?Gain*.58:0.,
                (Elapsed<=Kit.Mark?3.4f:Charges>=Kit.Capacity?.55f:1.8f)+Impact*2.f);
        }
        for(int I=0;I<Kit.Capacity;++I)
        {
            const int Sign=I%2==0?-1:1;
            const FVector P=Eye+View.RotateVector(FVector(108.,Sign*(57.-20.*Fold)*Spread,
                Spread*(-34.+(I/2)*11.+Fold*24.+2.*FMath::Cos(Time*9.+I))));
            const bool Filled=I<Charges;
            Put(2+I,P,(View*FRotator(0,Time*270.,I*60.).Quaternion()).Rotator(),
                Nightglass::Projectile::Reach(F,Eye,P)?Gain*(Filled?.5:.21):0.,Filled?(Perfect?4.3f:2.7f):.55f);
        }
        return;
    }
    const double Lift=FMath::SmoothStep(0.,.19,Time)*(1.-FMath::SmoothStep(Kit.Duration-.21,double(Kit.Duration),Time));
    const double Yaw=Front.Rotation().Yaw;
    const float Bright=1.95f+Impact*1.6f;
    for(int I=0;I<2;++I)
    {
        const int Sign=I?1:-1;
        const FVector Ground=Anchor+Edge*(Half*Sign);
        const double Spin=Yaw+Sign*(Time*71.+Impact*13.);
        Put(I*5,Ground,FRotator(0,Yaw+180.,0),Lift,Bright);
        Put(I*5+1,Ground+FVector(0,0,(80.+3.*FMath::Sin(Time*5.+I)+8.*Impact)*Lift),
            FRotator(0,Spin,0),Lift,Bright);
        for(int J=0;J<3;++J)
        {
            const FRotator Q(-8.-Impact*14.-4.*FMath::Sin(Time*4.+J),Spin+120.*J,0);
            Put(I*5+J+2,Ground+(FRotator(0,Q.Yaw,0).Vector()*13.+FVector(0,0,45))*Lift,Q,Lift,
                Crossed?.9f:Bright);
        }
    }
    // Low, discontinuous chevrons indicate the reward crossing. The pulse
    // effects alone are transient. Don't fill the firing lane with a beam.
    if(!Crossed&&Frame>0&&FMath::FloorToInt(Time*9.)!=FMath::FloorToInt((Time-Frame)*9.)&&F.Sparks.Num()<248)
    {
        for(int I:{-1,1})
        {
            const FVector Tip=Anchor+Edge*(I*Half*(1.-FMath::Frac(Time*1.24)*.79))+FVector(0,0,14);
            for(int J:{-1,1})F.TraceLight(Tip,Tip+Edge*(I*40.)+Front*(J*31.),1,3,.14f);
        }
    }
}
