#include "ServiceRig.h"
#include "Field.h"
#include "Finish.h"
#include "AudioFX.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ServiceMotion
{
    static FTransform Pivot(const FRotator& R,const FVector& At,const FVector& Offset=FVector::ZeroVector)
    {
        const FQuat Turn=R.Quaternion();
        return FTransform(Turn,Offset+At-Turn.RotateVector(At));
    }
    struct FPlay
    {
        float Slide=0,Pump=0;
        bool Shell=false;
        FTransform Extra[2]={FTransform::Identity,FTransform::Identity};
    };
    static FPlay Sample(int32 Family,int32 N,float Position,float T)
    {
        FPlay Play;
        const float R=FMath::Clamp(Position,0.f,1.f);
        const float Rack=FMath::Sin(PI*FMath::Clamp((T-.65f)*4.f,0.f,1.f));
        if(Family==2)
        {
            const float Pull=FMath::SmoothStep(.20f,.57f,R)*(1.f-FMath::SmoothStep(.61f,1.f,R));
            const float Bolt=FMath::SmoothStep(.16f,.36f,R)*(1.f-FMath::SmoothStep(.73f,.96f,R));
            Play.Pump=-8.8f*FMath::Max(Pull,Rack);
            Play.Slide=-6.4f*FMath::Max(Bolt,Rack);
            Play.Extra[0].SetTranslation(FVector(Play.Pump,0,0));
            const double E=FMath::Clamp((double(R)-.369)/.5,0.,1.);
            const double A=FMath::Max(0.,(E-.24)/.76);
            Play.Shell=N>0&&R>=.369f&&E<1.;
            Play.Extra[1]=Pivot(FRotator(35.*A,115.*A*A,0),{11,0,2.5},{0,25.*E,11.*A-8.*A*A});
        }
        else
        {
            const float Bolt=1.f-FMath::SmoothStep(.08f,.98f,R);
            Play.Slide=-(Family==3?5.2f:3.2f)*FMath::Max(Bolt,Rack);
            if(Family==3)
            {
                const double Spin=FMath::SmoothStep(.075,.92,double(R));
                Play.Extra[0].SetTranslation({0,R>=1?0.:-1.55*Spin,0});
                const double Phase=N>0?((N-1)%6)+Spin:0.;
                Play.Extra[1]=Pivot(FRotator(0,0,60.*Phase),{12,5,2.5});
            }
            else
            {
                const float Tuck=FMath::SmoothStep(.20f,.35f,T)*(1.f-FMath::SmoothStep(.48f,.63f,T));
                Play.Extra[0]=Pivot(FRotator(FMath::Max(6.f*Bolt,55.f*Tuck),0,0),{20,0,-1.5});
            }
        }
        return Play;
    }
    static void Tone(AField& F,int32 Clip,float Gain)
    {
        FluxWorldSound(F.GetWorld(),Clip,F.Weapon->GetComponentLocation(),Gain,840.f);
    }
}

void FServiceRig::Bind(AField& F,int32 FamilyId,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Signal)
{
    *this=FServiceRig{};
    if(!Enamel::ServiceReady(FamilyId))return;
    if(!Action||F.VectorParts.Num()<2)return;
    const FString Key(Enamel::ServiceKey(FamilyId));
    Model=FamilyId;Drive=Action;Indicator=Signal;
    F.Badge->SetRelativeLocation({0,-3.15,0});
    bool Complete=Action->GetNumSections()&&F.Weapon->GetNumSections()&&F.ReloadMag->GetNumSections();
    auto Load=[&](int32 Slot,const TCHAR* Suffix,int32 Style){
        auto* Part=F.VectorParts[Slot].Get();
        FFluxVectorRig::Load(Part,Key+Suffix,Style);
        Visible[Slot]=Part->GetNumSections()>0;
        Complete&=Visible[Slot];
    };
    if(FamilyId==2){Load(0,TEXT("_pump"),Finish);Load(1,TEXT("_shell"),-1);}
    if(FamilyId==3){Load(0,TEXT("_belt"),Finish);Load(1,TEXT("_roller"),Finish);}
    if(FamilyId==4)Load(0,TEXT("_grip"),Finish);
    if(!Complete)
    {
        UE_LOG(LogTemp,Warning,TEXT("Service assembly fallback %s"),*Key);
        for(auto& Part:F.VectorParts)Part->SetVisibility(false);
        Action->ClearAllMeshSections();F.ReloadMag->ClearAllMeshSections();
        FFluxVectorRig::Load(F.Weapon.Get(),Key+TEXT("_preview"),Finish);
        *this=FServiceRig{};
        return;
    }
    Step(F,0,0);
    Restore(F);
}

void FServiceRig::Restore(AField& F)const
{
    if(!Active())return;
    for(int32 I=0;I<2;++I)
    {
        auto* Part=F.VectorParts[I].Get();
        const bool Display=Visible[I]&&F.Weapon->IsVisible();
        if(Part->IsVisible()!=Display)Part->SetVisibility(Display);
    }
}

void FServiceRig::Shot(AField& F,float Delay)
{
    if(!Active())return;
    ++CycleCount;
    Seconds=0;Fresh=true;
    Duration=Model==2?FMath::Clamp(.94f*Delay,.095f,.38f):FMath::Clamp(.93f*Delay,.032f,.131f);
    if(Model==3&&CycleCount%3==1)ServiceMotion::Tone(F,162,.26f);
}

void FServiceRig::Step(AField& F,float T,float Dt)
{
    if(!Active()||!Drive.IsValid())return;
    const float Was=Seconds;
    if(!Fresh)Seconds=FMath::Min(Seconds+Dt,1.f);
    Fresh=false;
    const float R=Seconds/Duration;
    const auto Play=ServiceMotion::Sample(Model,CycleCount,R,T);
    auto Cross=[&](float At){return Was<At*Duration&&Seconds>=At*Duration;};
    if(Model==2&&Cross(.17f))ServiceMotion::Tone(F,160,.54f);
    if(Model==2&&Cross(.89f))ServiceMotion::Tone(F,166,.27f);
    if(Model==3&&CycleCount%4==2&&Cross(.81f))ServiceMotion::Tone(F,167,.18f);
    if(Model==4&&LastT<.23f&&T>=.23f)ServiceMotion::Tone(F,164,.42f);
    if(LastT<.64f&&T>=.64f)ServiceMotion::Tone(F,Model==2?161:Model==3?163:165,.57f);
    LastT=T;
    Drive->SetRelativeLocation({Play.Slide,0,0});
    PumpX=Play.Pump;
    F.VectorParts[0]->SetRelativeTransform(Play.Extra[0]);
    if(Model==4)Grip=Play.Extra[0];
    else
    {
        F.VectorParts[1]->SetRelativeTransform(Play.Extra[1]);
        Visible[1]=Model==2?Play.Shell:true;
    }
    Restore(F);
    if(!Indicator.IsValid())return;
    const int32 Stage=FMath::Clamp(FMath::RoundToInt(9.f-Seconds*112.f),0,9);
    if(Stage!=Glow)
    {
        Glow=Stage;
        const FColor Palette[]={FColor(255,61,34),FColor(74,191,255),FColor(49,249,230)};
        const auto Rest=FLinearColor::FromSRGBColor(Palette[Model-2]);
        const FLinearColor Color=FMath::Lerp(Rest,FLinearColor::White,Stage/11.f)*(2.37f+Stage*.43f);
        Indicator->SetVectorParameterValue(TEXT("Color"),Color);
    }
}

void FServiceRig::ReloadPose(AField& F,float Dip)const
{
    if(!Active()||Dip<=0)return;
    const bool PumpGun=Model==2;
    FRotator Pose=F.Weapon->GetRelativeRotation();
    FVector Position=F.Weapon->GetRelativeLocation();
    // Offset from the raised reload shared with the rest of the arsenal.
    Position.Z-=(PumpGun?6.5:6.3)*Dip;
    Pose.Pitch-=(PumpGun?6.:7.)*Dip;
    Pose.Yaw+=(PumpGun?10.:9.)*Dip;
    Pose.Roll-=(PumpGun?14.:5.)*Dip;
    F.Weapon->SetRelativeLocationAndRotation(Position,Pose);
}


#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxServiceAnimation,"Flux.Ironwork.Service",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxServiceAnimation::RunTest(const FString& Parameters)
{
    using namespace ServiceMotion;
    for(int32 M=2;M<5;++M)
    {
        const TCHAR* Asset=FFluxVectorRig::Asset(M);
        if(!TestTrue(TEXT("Full set selected"),Enamel::ServiceReady(M)&&FString(Asset)==Enamel::ServiceKey(M)))return false;
        for(int32 I=0;I<=240;++I)
        {
            const float R=I/240.f;
            const auto Motion=Sample(M,7,R,0.f);
            const auto Reload=Sample(M,7,1.f,R);
            if(Motion.Extra[0].ContainsNaN()||Motion.Extra[1].ContainsNaN()||
               Motion.Slide>1.e-5f||Motion.Slide < -6.401f||Motion.Pump>1.e-5f||Motion.Pump < -8.801f||
               Reload.Shell||Reload.Slide>1.e-5f)return false;
            if(M==2)
            {
                const FVector Shell=Motion.Extra[1].TransformPosition({11,0,2.5});
                if(!FMath::IsNearlyEqual(Shell.X,11.,.001)||Shell.Y<-.001||Shell.Y>25.001||
                   (Motion.Shell&&Shell.Y<6.&&Shell.Z>2.501))return false;
            }
            if(M==3&&!Motion.Extra[1].TransformPosition({12,5,2.5}).Equals({12,5,2.5},.0001))return false;
            if(M==4&&!Reload.Extra[0].TransformPosition({20,0,-1.5}).Equals({20,0,-1.5},.0001))return false;
        }
    }
    const auto Press=Sample(2,1,.6f,0);
    const auto Folded=Sample(4,1,1,.42f);
    TestTrue(TEXT("Rear stop and free cartridge"),Press.Pump < -8.7f&&Press.Slide < -6.3f&&Press.Shell);
    TestTrue(TEXT("Grip tucks on reload"),FMath::IsNearlyEqual(Folded.Extra[0].Rotator().Pitch,55.,.001));
    return !HasAnyErrors();
}
#endif

