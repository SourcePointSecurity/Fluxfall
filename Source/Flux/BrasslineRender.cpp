#include "BrasslineRender.h"
#include "Field.h"
#include "AudioFX.h"
#include "Finish.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace BrassMotion
{
    using namespace Brassline;
    static FColor Primary(int32 Id)
    {
        static const FColor Colors[]={FColor(219,155,255),FColor(255,173,73),FColor(81,245,178),FColor(255,112,92)};
        return Colors[FMath::Clamp(Id-Bobbin,0,3)];
    }
    static FLinearColor Hue(int32 Id){return FLinearColor::FromSRGBColor(Primary(Id));}
    static FTransform Joint(FRotator Rotation,FVector Pivot)
    {
        const auto Q=Rotation.Quaternion();
        return FTransform(Q,Pivot-Q.RotateVector(Pivot));
    }
    static FTransform Trigger(float Amount)
    {
        return Joint(FRotator(-12.*FMath::Clamp(Amount,0.f,1.f),0,0),{2.5,0,.5});
    }
    static double Swing(double U,double Attack,double Rise,double Hold,double Settle)
    {
        return FMath::SmoothStep(Attack,Rise,U)*(1.-FMath::SmoothStep(Hold,Settle,U));
    }
    struct FPose
    {
        FTransform Parts[3]={FTransform::Identity,FTransform::Identity,FTransform::Identity};
        float Cradle=0,Slide=0;
        bool Feed=false,Round=false;
    };
    // U is the elapsed stroke, R the magazine transfer. The recoil rail is
    // independent from the counter-rotating crank, pump, feed cover and vanes.
    static FPose Solve(int32 Model,float U,float Angle,float R,float Torque,bool HasAmmo,bool Magazine)
    {
        FPose P;
        if(!Handles(Model))return P;
        const double T=FMath::Clamp(double(U),0.,1.);
        const double Reload=FMath::Clamp(double(R),0.,1.);
        const double Kick=1.-FMath::SmoothStep(.046,.78,T);
        const double Rack=Swing(Reload,.68,.78,.79,.94);
        const double Dip=Swing(Reload,0,.2,.7,1.);
        constexpr float Stroke[]={5.8f,4.9f,6.1f,3.7f};
        P.Slide=-Stroke[Model-Bobbin]*float(FMath::Max(Kick,Rack));
        if(Model==Bobbin)
        {
            P.Parts[0]=Joint({0,0,Angle},{48,0,2.5});
            P.Parts[1].SetTranslation({-4.8*FMath::Max(Swing(T,.04,.42,.5,1.),Rack),0,0});
        }
        else if(Model==Ratchet)
        {
            P.Cradle=-6.4f*float(FMath::Max(Swing(T,.071,.40,.5,1.),Rack));
            P.Parts[0].SetTranslation({P.Cradle,0,0});
            P.Parts[1]=Joint({0,0,Angle},{49,0,2.5});
        }
        else if(Model==Accord)
        {
            P.Feed=Magazine;
            P.Parts[0].SetTranslation({0,0,2.2*Swing(T,.045,.33,.49,.98)});
            P.Parts[1]=Joint({-50.*Dip,0,0},{20.25,0,5});
            P.Parts[2]=Joint({0,0,Angle},{12.25,-5,1});
        }
        else if(Model==Shrike)
        {
            const double Splay=FMath::Max(Swing(T,0,.19,.46,.98),double(FMath::Clamp(Torque,0.f,1.f))*.58);
            for(int I=0;I<2;++I)
            {
                const double Side=I?1.:-1.;
                P.Parts[I]=Joint({0,Side*34.*Splay,0},{18,3.*Side,2.5});
            }
            P.Round=HasAmmo&&T>=.86&&(Reload<=0.||Reload>.78);
            P.Parts[2].SetTranslation({21.-4.*(1.-FMath::SmoothStep(.86,1.,T)),0,2.5});
        }
        return P;
    }
}

bool FBrasslineRig::IsEmitter(int32 Id,FColor Color)
{
    return Brassline::Handles(Id)&&(Color==BrassMotion::Primary(Id)||
        (Id==Brassline::Shrike&&Color==FColor(255,41,81)));
}
void FBrasslineRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp)
{
    *this=FBrasslineRig{};
    if(!Brassline::Handles(Id)||!Action||F.VectorParts.Num()<4)return;
    Model=Id;Drive=Action;Lamps[0]=Lamp;
    F.Badge->SetRelativeLocation({0,-3.15,0});
    bool Complete=F.Weapon->GetNumSections()>0&&F.ReloadMag->GetNumSections()>0&&Action->GetNumSections()>0;
    const FString Prefix(Enamel::Model(Id));
    auto Skin=[&](int I,const TCHAR* Name,bool Rocket=false)
    {
        auto* Mesh=F.VectorParts[I].Get();
        Lamps[1+I]=Rocket?Brassline::Projectile(Mesh):FFluxVectorRig::Load(Mesh,Prefix+Name,Finish);
        Mesh->SetRelativeTransform(FTransform::Identity);
        Bound[I]=Visible[I]=Mesh->GetNumSections()>0;
        Complete&=Bound[I];
    };
    switch(Id)
    {
        case Brassline::Bobbin: Skin(0,TEXT("_spindle"));Skin(1,TEXT("_shuttle"));break;
        case Brassline::Ratchet:
            Skin(0,TEXT("_pump"));Skin(1,TEXT("_cam"));
            StopAngle=PreviousAngle=F.Brass.Slug(F.P->Equipped)?180.f:0.f;
            break;
        case Brassline::Accord: Skin(0,TEXT("_belt"));Skin(1,TEXT("_cover"));Skin(2,TEXT("_roller"));break;
        case Brassline::Shrike: Skin(0,TEXT("_fin_l"));Skin(1,TEXT("_fin_r"));Skin(2,TEXT("_rocket"),true);break;
        default:break;
    }
    Skin(3,TEXT("_trigger"));
    if(!Complete)
    {
        UE_LOG(LogTemp,Warning,TEXT("Incomplete Brassline mechanism for %s. Showing fixed receiver."),*Prefix);
        for(auto& P:F.VectorParts)P->SetVisibility(false);
        Action->ClearAllMeshSections();
        F.ReloadMag->ClearAllMeshSections();
        FFluxVectorRig::Load(F.Weapon.Get(),Prefix+TEXT("_preview"),Finish);
        *this=FBrasslineRig{};
        return;
    }
    Pose(F,0,0);
    Pull(F,0);
}
void FBrasslineRig::Restore(AField& F)const
{
    if(!Active())return;
    for(int32 I=0;I<F.VectorParts.Num();++I)
    {
        const bool Show=I<4&&Visible[I]&&F.Weapon->IsVisible();
        if(F.VectorParts[I]->IsVisible()!=Show)F.VectorParts[I]->SetVisibility(Show);
    }
}
void FBrasslineRig::Pull(AField& F,float Finger)const
{
    if(Active()&&Bound[3])F.VectorParts[3]->SetRelativeTransform(BrassMotion::Trigger(Finger));
}
void FBrasslineRig::Shot(AField& F,int32 NewMode)
{
    if(!Active())return;
    Mode=FMath::Clamp(NewMode,0,5);
    constexpr float Caps[]={.12f,.14f,.4f,.4f,.116f,.34f};
    Travel=FMath::Clamp(.95f*F.P->IntervalFor(F.P->Equipped),.048f,Caps[Mode]);
    PreviousAngle=FMath::Fmod(StopAngle,360.f);
    StopAngle=PreviousAngle+(Model==Brassline::Bobbin?90.f:Model==Brassline::Ratchet?180.f:60.f);
    Fresh=true;Age=0;
}
void FBrasslineRig::Pose(AField& F,float R,float Delta)
{
    using namespace Brassline;
    if(!Active()||!Drive.IsValid())return;
    if(!Fresh)Age=FMath::Min(1.f,Age+FMath::Max(Delta,0.f));
    Fresh=false;
    const auto& B=F.Brass;
    const float Phase=FMath::Clamp(Age/Travel,0.f,1.f);
    const float Angle=FMath::Lerp(PreviousAngle,StopAngle,FMath::SmoothStep(.07f,Model==Ratchet?.84f:.76f,Phase));
    const auto P=BrassMotion::Solve(Model,Phase,Angle,R,B.Fuse(),F.Ammo>0,F.ReloadMag->IsVisible());
    Stroke=P.Slide;Cradle=P.Cradle;
    Drive->SetRelativeLocation(FVector(Stroke,0,0));
    if(Model==Accord)Visible[0]=P.Feed&&Bound[0];
    if(Model==Shrike)Visible[2]=P.Round&&Bound[2];
    for(int I=0;I<3;++I)if(Visible[I])F.VectorParts[I]->SetRelativeTransform(P.Parts[I]);
    Restore(F);
    // Edge-trigger mechanical foley once per action even when a frame skips a key.
    const auto Sound=[&](int Id){if(Delta>0.f&&!F.Menu&&!F.Dead)FluxSound(F.GetWorld(),Id);};
    if(LastReload<.105f&&R>=.105f&&(Model==Accord||Model==Shrike))Sound(Model==Accord?332:334);
    if(LastReload<.69f&&R>=.69f)
    {
        constexpr int Clasp[]={330,331,333,335};
        Sound(Clasp[Model-Bobbin]);
    }
    LastReload=R;
    const bool Hot=Model==Bobbin?B.BobbinFollow():Model==Ratchet?B.Slug(F.P->Equipped):
                   Model==Accord?B.Harmony()>=.99f:B.AirReady();
    const float Gain=Model==Accord?B.Harmony()*.5f+.5f*B.Rotor():Model==Shrike?B.Fuse():Hot?1.f:0.f;
    const int32 Index=FMath::Clamp(FMath::RoundToInt(3.f+4.f*Gain+(1.f-Phase)*4.f),3,13);
    const int32 Code=Index+(Hot?32:0);
    if(Stage==Code)return;
    Stage=Code;
    const auto Dye=FMath::Lerp(BrassMotion::Hue(Model),FLinearColor::White,Hot?.44f:0.f);
    for(const auto& Lamp:Lamps)
        if(auto* M=Lamp.Get())M->SetVectorParameterValue(TEXT("Color"),Dye*(.675f*Index));
}
void FBrasslineRig::ReloadPose(AField& F,float Dip)const
{
    if(!Active()||Dip<=0.f)return;
    FVector P=F.Weapon->GetRelativeLocation();
    FRotator R=F.Weapon->GetRelativeRotation();
    // In camera space the magazine clears the status rail on the right and
    // the left hand can exchange the feed without hiding the central reticle.
    P.Z-=6.3*Dip;
    R.Pitch-=7.*Dip;R.Yaw+=9.*Dip;R.Roll-=5.*Dip;
    F.Weapon->SetRelativeLocationAndRotation(P,R);
}
namespace Brassline
{
FVector Tip(AField& F)
{
    const int M=F.P->Gun().Model;
    constexpr double Exit[]={73.,66.,76.,34.};
    return F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition({Exit[FMath::Clamp(M-Bobbin,0,3)],0,2.5}));
}
UMaterialInstanceDynamic* Projectile(UProceduralMeshComponent* Part)
{
    if(!Part)return nullptr;
    UMaterialInstanceDynamic* Glow=FFluxVectorRig::Load(Part,TEXT("shrike_rocket"),-1);
    if(Glow)Glow->SetVectorParameterValue(TEXT("Color"),BrassMotion::Hue(Shrike)*5.f);
    return Glow;
}
void Flash(AField& F,int ShotMode)
{
    const int M=F.P->Gun().Model;
    if(!Handles(M)||ShotMode<0||ShotMode>5)return;
    F.BrassView.Shot(F,ShotMode);
    const FVector Eye=F.Eye->GetComponentLocation(),Start=Tip(F);
    const double Gap=FVector::DistSquared(Eye,Start);
    if(Gap<256.||Gap>285.*285.)return;
    FCollisionQueryParams Params(NAME_None,false,&F);
    if(F.GetWorld()->LineTraceTestByChannel(Eye,Start,ECC_Visibility,Params))return;
    const auto Tint=BrassMotion::Hue(M);
    constexpr float Life[]={.033f,.041f,.061f,.054f,.029f,.049f};
    constexpr int Rays[]={3,3,8,4,2,5};
    constexpr int HueIndex[]={5,5,0,0,1,0};
    constexpr float Size[]={11,13,17,16,9,13};
    F.FlashLight->SetWorldLocation(Start);
    F.FlashLight->SetLightColor(Tint);
    F.Energy=Life[ShotMode];
    F.FlashLight->SetIntensity(F.Energy*24500.f*FluxOutput::Lamp(F.OutputCab.Applied.Flash));
    F.Flare(Start,Tint,Size[ShotMode],Life[ShotMode],M==Accord?1:2,1.18f);
    const auto Orientation=F.Weapon->GetComponentQuat();
    const FVector D=Orientation.GetAxisX(),Right=Orientation.GetAxisY();
    const int Paint=HueIndex[ShotMode],N=Rays[ShotMode];
    for(int I=0;I<N&&F.Sparks.Num()<228;++I)
    {
        const FVector Out=Right.RotateAngleAxis(I*360./N+F.BrassView.StopAngle,D);
        const FVector Edge=Start+Out*1.8;
        if(M==Bobbin)
        {
            const FVector Mid=Start+D*12.+Out.RotateAngleAxis(ShotMode?-58.:58.,D)*6.;
            F.TraceLight(Edge,Mid,Paint,.55f,.045f);
            F.TraceLight(Mid,Start+D*25.+Out*.9,Paint,.74f,.05f);
        }
        else if(M==Ratchet&&ShotMode==2)
        {
            F.Particle(Edge,Out*(112.+18.*I)+D*307.,FVector(7,1.3,1.3),.092f,true);
        }
        else if(M==Shrike)
        {
            const FVector Tail=Out*7.+D*5.;
            F.TraceLight(Edge,Start+Tail,Paint,.9f,.065f);
            F.Particle(Start+Tail,Out*91.+D*89.,FVector(5,1,1),.115f,true);
        }
        else
        {
            F.TraceLight(Edge,Start+D*(M==Accord?13.:31.)+Out*(M==Accord?4.:7.),Paint,.96f,.052f);
        }
    }
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBrasslineRigSweep,"Flux.Brassline.Motions",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FBrasslineRigSweep::RunTest(const FString&)
{
    using namespace Brassline;
    using namespace BrassMotion;
    int Cases=0;
    for(int M=Bobbin;M<=Shrike;++M)
    {
        if(!FBrasslineRig::IsEmitter(M,Primary(M))||FBrasslineRig::IsEmitter(M,{206,222,231})||
           FBrasslineRig::IsEmitter(M,{195,129,64}))return TestTrue(TEXT("paint separation"),false);
        for(int Step=0;Step<=105;++Step)
        for(int Load=0;Load<=20;++Load)
        for(int Cycle=0;Cycle<5;++Cycle)
        {
            const float U=Step*.01f,T=Load*.05f,Power=Cycle*.25f;
            const bool Loaded=Cycle!=0,Magazine=Load!=9;
            const auto P=Solve(M,U,Step*23.f,T,Power,Loaded,Magazine);
            ++Cases;
            if(P.Slide>.0001f||P.Slide< -6.101f)return TestTrue(TEXT("action remains on rails"),false);
            for(const auto& A:P.Parts)
                if(A.ContainsNaN()||!A.GetRotation().IsNormalized()||!A.GetScale3D().Equals(FVector::OneVector,.00001))
                    return TestTrue(TEXT("proper unit transform"),false);
            auto Fixed=[&](int Part,FVector At){return P.Parts[Part].TransformPosition(At).Equals(At,.001);};
            const FVector Pin(2.5,0,.5);
            if(!Trigger(Power).TransformPosition(Pin).Equals(Pin,.0001))return TestTrue(TEXT("trigger hinge"),false);
            if(M==Bobbin&&(!Fixed(0,{48,0,2.5})||P.Parts[1].GetTranslation().X< -4.8001))
                return TestTrue(TEXT("spindle pivot and shuttle stroke"),false);
            if(M==Ratchet&&(!Fixed(1,{49,0,2.5})||P.Cradle< -6.401f||P.Cradle>.001f||
                !P.Parts[0].GetTranslation().Equals(FVector(P.Cradle,0,0),.00001)))
                return TestTrue(TEXT("switch cam pivot and hand contact"),false);
            if(M==Accord&&(!Fixed(1,{20.25,0,5})||!Fixed(2,{12.25,-5,1})||P.Feed!=Magazine))
                return TestTrue(TEXT("feed cover and roller"),false);
            if(M==Shrike&&(!Fixed(0,{18,-3,2.5})||!Fixed(1,{18,3,2.5})||
              (P.Round&&(!Loaded||U<.85f||(T>0&&T<=.77f)))))
                return TestTrue(TEXT("folding vane pivots and round handoff"),false);
        }
    }
    TestTrue(TEXT("rocket lamp"),FBrasslineRig::IsEmitter(Shrike,FColor(255,41,81)));
    TestFalse(TEXT("no rocket lamp elsewhere"),FBrasslineRig::IsEmitter(Ratchet,FColor(255,41,81)));
    TestTrue(TEXT("chambered at rest"),Solve(Shrike,1,0,0,0,true,true).Round);
    TestTrue(TEXT("full pump stroke"),Solve(Ratchet,.45f,0,0,0,true,true).Cradle< -6.399f);
    TestEqual(TEXT("covered pose combinations"),Cases,44520);
    return !HasAnyErrors();
}
#endif

