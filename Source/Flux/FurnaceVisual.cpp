#include "Furnace.h"
#include "Field.h"
#include "RailArt.h"
#include "ShotSweep.h"
#include "OutputRules.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SalvageLight
{
static void Rim(AField& F,FVector Center,double Radius,int Hue,float Width,double Phase,int Count)
{
    FVector Last=Center+FVector(Radius,0,0).RotateAngleAxis(Phase,FVector::UpVector);
    bool Clear=Nightglass::Projectile::Reach(F,Center,Last);
    for(int I=1;I<=Count;I++)
    {
        const FVector Next=Center+FVector(Radius,0,0).RotateAngleAxis(Phase+360.*I/Count,FVector::UpVector);
        const bool Open=Nightglass::Projectile::Reach(F,Center,Next);
        if(Open&&Clear)F.TraceLight(Last,Next,Hue,Width,.105f);
        Last=Next;Clear=Open;
    }
}
}

void FFurnacePowers::ClearRig()
{
    for(const auto& Part:Parts)if(auto* Mesh=Part.Get())Mesh->DestroyComponent();
    Parts.Reset();Lamps.Reset();
}

void FFurnacePowers::Build(AField& F)
{
    auto Add=[&](const TCHAR* Name)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(&F);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetReceivesDecals(false);
        Mesh->SetVisibility(false);
        Mesh->SetCastShadow(Kit.Hero==Crew::Cairn);
        Lamps.Add(RailArt::Load(Mesh,Name,FLinearColor::White,8000.f,true));
        Parts.Add(Mesh);
        Mesh->RegisterComponent();
    };
    if(Kit.Hero==Crew::Juno)Add(TEXT("furnace_disc"));
    else
    {
        Add(TEXT("furnace_cart"));
        Add(TEXT("furnace_turret"));
        Add(TEXT("furnace_barrel"));
    }
}

void FFurnacePowers::Pose(AField& F,float Dt)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const bool Blade=Kit.Hero==Crew::Juno;
    const float Ease=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    const float Pulse=.75f+Ease*(.7f+Light*12.f);
    const auto Color=FLinearColor::FromSRGBColor(Blade?FColor(255,167,48):FColor(118,255,182));
    auto Put=[&](int I,FVector Center,FRotator Rotation,double Size)
    {
        if(auto* Part=Parts[I].Get())
        {
            if(Size<.02){Part->SetVisibility(false);return;}
            Part->SetWorldTransform(FTransform(Rotation,Center,FVector(Size)));
            Part->SetVisibility(true);
            if(auto* Lamp=Lamps[I].Get())
                Lamp->SetVectorParameterValue(TEXT("Color"),Color*Pulse);
        }
    };
    Frame-=Dt;
    if(Deployed&&Blade)
    {
        const bool Return=Spin.Pass==FurnaceLogic::EPass::Back;
        const double Clear=FMath::SmoothStep(85.,180.,FVector::Dist(At,Eye));
        const double Scale=(Kit.Mode==1?.85:Kit.Mode==2?1.4:1.)*Clear;
        const double Pitch=Return?-21.:Spin.Pass==FurnaceLogic::EPass::Wait?32.:23.;
        // Bank in the plane of travel, then spin around the disc's own
        // normal so the profile stays readable at every camera angle.
        const FVector Course=Return?Eye-At:Direction;
        const FRotator Bank(Pitch,Course.Rotation().Yaw,9.*FMath::Sin(Time*8.));
        const FRotator Turn(0,Time*(Return?-1020.:870.),0);
        Put(0,At,(Bank.Quaternion()*Turn.Quaternion()).Rotator(),Scale);
        if(Frame<=0&&Clear>.6&&Nightglass::Projectile::Reach(F,Eye,At))
        {
            const double Phase=Time*(Return?-190.:150.);
            // One small spoke per banked gun hit. Charge is also explicit on the HUD.
            for(int I=0;I<Spin.Charge;++I)
            {
                const FVector Out=FVector(1,0,0).RotateAngleAxis(Phase+360.*I/Kit.Capacity,FVector::UpVector);
                if(Nightglass::Projectile::Reach(F,At,At+Out*78.))
                    F.TraceLight(At+Out*(38.*Scale),At+Out*78.,0,4,.11f);
            }
            if(Spin.Pass==FurnaceLogic::EPass::Wait)
                SalvageLight::Rim(F,At,55.*Scale,1,1.6f,Phase,12);
        }
    }
    if(Deployed&&!Blade)
    {
        const double Size=FMath::SmoothStep(35.,100.,FVector::Dist(At+FVector(0,0,83),Eye));
        const FRotator Top(0,Aim.Yaw,0);
        const FVector Turret=At+FVector(0,0,52.*Size);
        const double Kick=8.*FMath::Clamp(double(Light)/.22,0.,1.);
        const FVector Barrel=Turret+(Top.RotateVector(FVector(2,0,26))-Aim.Vector()*Kick)*Size;
        Put(0,At,Body,Size);Put(1,Turret,Top,Size);Put(2,Barrel,Aim,Size);
    }
    if(Frame>0)return;
    Frame=.085f;
    for(const auto& Mark:Marks)
    {
        const int I=Nightglass::Projectile::Find(F,Mark.Key.Get());
        if(I==INDEX_NONE||!Mark.Armor.Live(Time))continue;
        const FVector Center=Wildhunt::Body(F.Bots[I]);
        if(!Nightglass::Projectile::Reach(F,Eye,Center))continue;
        const FVector Side=FRotator(0,F.GetControlRotation().Yaw,0).Vector().RotateAngleAxis(90.,FVector::UpVector);
        const FVector Front=Center+(Eye-Center).GetSafeNormal()*38.;
        for(int Sign:{-1,1})
        {
            const FVector Point=Front+Side*(Sign*46.);
            const FVector Root=Front+Side*(Sign*65.);
            F.TraceLight(Root+FVector(0,0,19),Point,4,3,.11f);
            F.TraceLight(Root-FVector(0,0,19),Point,4,3,.11f);
        }
    }
}

void FFurnacePowers::ShowShell(AField& F,FSalvo& Shell,FVector Tail,FVector Nose,float Fraction)
{
    // Warnings, like the halo on the cart, stay visible with flashes reduced.
    F.TraceLight(Tail,Nose,Shell.Manual?0:4,7,.09f);
    if(Shell.Draw>0)return;
    Shell.Draw=.085f;
    const FVector Center=Shell.To;
    if(!Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Center))return;
    const FVector Ground=F.Nav.OnFloor(Center);
    const double Gap=Center.Z-Ground.Z;
    const FVector Ring=Gap>10.&&Gap<210.?Ground+FVector(0,0,9):Center;
    SalvageLight::Rim(F,Ring,Kit.Radius,4,2.8f,0.,16);
    for(int I=0;I<4;++I)
    {
        const FVector Axis=FVector(1,0,0).RotateAngleAxis(I*90.,FVector::UpVector);
        const FVector Tip=Ring+Axis*(Kit.Radius*(1.-Fraction));
        if(Nightglass::Projectile::Reach(F,Ring,Tip))
            F.TraceLight(Tip,Tip+Axis*32.,Shell.Manual?0:1,6,.11f);
    }
}

void FFurnacePowers::ShowImpact(AField& F,FVector Spot)
{
    if(!Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Spot))return;
    const float Ease=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    for(int I=0;I<12;++I)
    {
        const FVector Axis=FVector(Kit.Radius*.68,0,I%2?48.:95.).RotateAngleAxis(30.*I,FVector::UpVector);
        if(Nightglass::Projectile::Reach(F,Spot,Spot+Axis))
            F.TraceLight(Spot+Axis*.14,Spot+Axis,Kit.Stun>0?1:4,2.f+4.f*Ease,.14f);
    }
}
