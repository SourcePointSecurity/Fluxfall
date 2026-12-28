#include "Field.h"
#include "Gunplay.h"
#include "Finish.h"
#include "StudioMotion.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStudioGunplay,"Flux.Studio.Gunplay",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FStudioGunplay::RunTest(const FString& Parameters)
{
    int32 Families=0;
    for(int32 M=0;M<57;++M){
        if(!Gunplay::Detachable(M))continue;
        ++Families;
        for(int32 Rate:{20,30,60,90,120,144,240}){
            double Last=-1.;
            for(int32 I=0;I<=Rate;++I){
                const double D=double(I)/Rate;
                const double Register=D+Gunplay::Brace(D)*(1.-D);
                if(Register<Last||Register>1.000001)return false;
                Last=Register;
                auto A=Gunplay::Feed(M,D,true),B=Gunplay::Feed(M,D,false);
                if(D==0.||D==1.){
                    if(A.X!=B.X||A.Y!=B.Y||A.Z!=B.Z||A.Pitch!=B.Pitch||A.Yaw!=B.Yaw||A.Roll!=B.Roll)return false;
                }
                if(D<=((M==1||M==52||M==54)?.13:.25)){
                    if(A.Y!=0.||A.Pitch!=0.||A.Yaw!=0.||A.Roll!=0.)return false;
                    if(FMath::Abs(A.X+((M==1||M==52||M==54)?.17632698:0.)*A.Z)>.001)return false;
                }
            }
        }
    }
    TestEqual(TEXT("Detachable magazines"),Families,22);
    auto Rest=Gunplay::Correction(0.,false,3.,.25,1.,3.);
    auto Hold=Gunplay::Correction(1.,false,0.,.25,1.,3.);
    TestTrue(TEXT("Hip pose unchanged"),Rest.Y==0.&&Rest.Z==0.&&Rest.Yaw==0.&&Rest.Roll==0.);
    TestTrue(TEXT("Cancel incidental full-sight motion"),Hold.Z==-.25&&Hold.Yaw==1.&&Hold.Roll==-3.);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxGunplayTrial(AField& F,float Previous)
{
    struct FPass{
        int32 Model=0,Views=0,Contacts=0,Total=0;
        bool Init=false,Aimed=false,Fired=false,Pulled=false,Inserted=false,Racked=false,Empty=false,Last=false;
        float Start=0.f,Peak=0.f;
        double Sight=0.,Worst=0.;
    };
    static FPass S;
    if(Previous<=0.f)S=FPass{};
    const float T=F.Clock,Dt=T-Previous;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Classic=Gunplay::Classic();
    auto Fail=[&](const TCHAR* Why){
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Gunplay FAIL %s t=%.3f gun=%d aim=%.3f ammo=%d reload=%.3f drift=%.3f travel=%.2f views=%d"),
            Why,T,S.Model,F.Aim,F.Ammo,F.Reload,S.Sight,S.Peak,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
        Fail(TEXT("disposable offscreen profile only"));return;
    }
    if(T>12.f){Fail(TEXT("timeout"));return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    F.Ready=true;F.Spawn=999;F.BossPending=F.HasBoss=false;F.Left=99;
    if(!S.Init){
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        F.P->Equipped=S.Model;F.Equip();F.FillMag();
        F.Fire=F.Cast=F.Swap=F.Reload=F.Kick=F.Aim=F.Bank=F.BankSpeed=0;
        F.Tune[6]=1;F.Drift=FVector2D::ZeroVector;
        PC->SetControlRotation(FRotator::ZeroRotator);
        S.Start=T;S.Init=true;
        if(!F.Weapon->GetNumSections()||F.P->Gun().Model!=S.Model){Fail(TEXT("receiver"));return;}
        if(S.Model==1&&(F.ReloadMag->GetNumSections()>0)!=(!Classic&&Enamel::HeroReady(1))){Fail(TEXT("Courier cassette binding"));return;}
    }
    const float U=T-S.Start;
    const bool Feed=!Classic&&F.ReloadMag->GetNumSections()>0;
    auto Due=[&](float At){return Previous<S.Start+At&&T>=S.Start+At;};
    auto Snap=[&](const TCHAR* Label){
        if(!Shots)return;
        const FString Name=FString(Classic?TEXT("OldGunplay"):TEXT("Gunplay"))+(S.Model?TEXT("P9"):TEXT("AR"))+Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++S.Views;
    };
    auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Dt,1,FPlatformTime::Cycles64()));};
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>=.36f&&U<1.25f?1.f:0.f);
    Axis(EKeys::Gamepad_RightX,U>=.39f&&U<.84f?.65f:0.f);
    Axis(EKeys::Gamepad_RightTriggerAxis,U>=1.f&&(S.Model==1?(!S.Empty&&F.Ammo>0):U<1.09f)?1.f:0.f);
    if(!S.Model&&(Due(1.54f)||Due(1.65f)))
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Left,Due(1.54f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(Due(.395f))Snap(TEXT("Lift"));
    if(Due(.77f)){
        S.Sight=FMath::Abs(F.Weapon->GetRelativeRotation().Yaw);
        if(F.Aim<.98f||FMath::Abs(F.Drift.X)<.08||(!Classic&&S.Sight>.025)){Fail(TEXT("tracking under stick input"));return;}
        S.Aimed=true;Snap(TEXT("Track"));
    }
    if(!S.Fired&&F.Ammo<F.P->Magazine()){
        if(!S.Aimed||U<.99f){Fail(TEXT("early shot"));return;}
        S.Fired=true;if(!S.Model)Snap(TEXT("Kick"));
    }
    if(S.Model==1&&!S.Empty&&F.Ammo==0){
        S.Empty=true;Snap(TEXT("Kick"));
    }
    if(F.Reload>0){
        const float Cycle=1-F.Reload/F.P->ReloadTime();
        if(S.Model==1&&S.Empty&&!S.Last){
            const float Lift=38.f-float(F.Weapon->GetRelativeLocation().X);
            const auto* Action=Cast<UProceduralMeshComponent>(F.GetDefaultSubobjectByName(TEXT("Action")));
            if(Enamel::HeroReady(1)&&(!Action||FMath::Abs(Action->GetRelativeLocation().X+3.16)>.005)){
                Fail(TEXT("empty slide must stay open"));return;
            }
            if(!Classic&&!StudioMotion::Legacy()&&(Lift<.1f||Lift>3.76f)){Fail(TEXT("second impulse on empty"));return;}
            UE_LOG(LogTemp,Display,TEXT("Gunplay last-round stock %.3f at reload start"),Lift);
            S.Last=true;
        }
        const double Travel=F.ReloadMag->GetRelativeLocation().Size();
        S.Peak=FMath::Max(S.Peak,float(Travel));
        if(Cycle>.235f&&Cycle<.69f){
            const auto State=F.Hands.DebugState(F);
            if(!State.Valid||(!F.ReloadMag->IsVisible()&&Feed)){Fail(TEXT("missing hand or magazine"));return;}
            if(Feed||S.Model==0){
                ++S.Contacts;S.Worst=FMath::Max(S.Worst,double(State.ContactError));
                if(State.ContactError>.02){Fail(TEXT("grasp drift"));return;}
            }
        }
        if(!S.Pulled&&Cycle>=.226f){Snap(TEXT("Pull"));S.Pulled=true;}
        if(!S.Inserted&&Cycle>=.61f){Snap(TEXT("Seat"));S.Inserted=true;}
        if(!S.Racked&&Cycle>=.78f){Snap(TEXT("Rack"));S.Racked=true;}
    }
    if(!S.Racked||F.Reload>0||U<1.94f+F.P->ReloadTime())return;
    if((S.Model==1&&!S.Last)||!S.Fired||!S.Pulled||!S.Inserted||F.Ammo!=F.P->Magazine()||F.Aim>.01f||
       !F.ReloadMag->GetRelativeTransform().Equals(FTransform::Identity,.001)||
       (Feed&&(S.Contacts<3||S.Peak<25.f))){Fail(TEXT("rest, refill or travel"));return;}
    UE_LOG(LogTemp,Display,TEXT("Gunplay model=%d trigger=1 ads=1 refill=%d sightYaw=%.4f contacts=%d maxDelta=%.5f pull=%.2f"),
        S.Model,F.Ammo,S.Sight,S.Contacts,S.Worst,S.Peak);
    if(!S.Model){
        const int32 Views=S.Views,Count=S.Contacts;
        S=FPass{};S.Model=1;S.Views=Views;S.Total=Count;
        return;
    }
    if(Enamel::HeroReady(1)){
        const auto* Action=Cast<UProceduralMeshComponent>(F.GetDefaultSubobjectByName(TEXT("Action")));
        if(!Action||!Action->GetRelativeLocation().IsNearlyZero(.025)){Fail(TEXT("slide return"));return;}
    }
    if(Shots&&S.Views!=12){Fail(TEXT("capture count"));return;}
    UE_LOG(LogTemp,Display,TEXT("Gunplay complete PASS classic=%d grips=%d views=%d"),int32(Classic),S.Total+S.Contacts,S.Views);
    FPlatformMisc::RequestExit(false);
}
#endif
