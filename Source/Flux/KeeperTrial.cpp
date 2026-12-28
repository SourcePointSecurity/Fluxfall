#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "BeaconBook.h"
#include "KeeperMotion.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

void FluxBeaconArtTrial(AField& F,float Previous)
{
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        int32 Frame=0,Views=0,Checks=0,Ammo=0,Base=0,Bench=0;
        float Start=0;
        FTransform Rest;
        bool Initialized=false,Closed=false,Moving=false,Exchange=false;
    };
    static FStudy S;
    if(S.Owner.Get()!=&F||Previous<=0.f){S=FStudy{};S.Owner=&F;}
    if(S.Closed)return;
    const float Time=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto Test=[&](bool Pass,const TCHAR* Reason)
    {
        ++S.Checks;
        if(Pass||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("BeaconArt FAIL %s frame=%d time=%.3f"),Reason,S.Frame,Time);
    };
    auto Finish=[&]()
    {
        S.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("BeaconArt complete %s checks=%d views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    Test(F.Test&&F.TrialMode&&PC&&F.P&&Time<36.f&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("requires offscreen trial"));
    if(F.TrialFail){Finish();return;}
    if(Time<.24f)return;
    if(!S.Initialized)
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
    }
    // Enter installs a temporary loan profile. Use it for the equipped and displayed weapons.
    auto& P=*F.P;
    if(!S.Initialized)
    {
        Test(F.Proof.Active&&F.P!=F.Story,TEXT("isolated loan profile"));
        P.JourneyId=1;P.BeaconIssued=7;P.BeaconActive=0;
        for(int J=0;J<3;++J)P.Owned.AddUnique(BeaconBook::Id(J));
        S.Initialized=true;
    }
    if(S.Frame==3)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        P.Owned.AddUnique(0);P.Equip(0);F.Equip();
        Test(!F.AuroraView.Active()&&!F.AuroraView.Instrument,TEXT("cleared after ordinary equip"));
        Test(S.Views==15,TEXT("view count"));
        Finish();return;
    }
    const int32 Id=BeaconBook::Id(S.Frame);
    const int32 M=KeeperMotion::Family(Id);
    auto Count=[](UProceduralMeshComponent* Mesh)
    {
        int32 N=0;
        for(int32 I=0;I<Mesh->GetNumSections();++I)
            if(const auto* Section=Mesh->GetProcMeshSection(I))N+=Section->ProcIndexBuffer.Num();
        return N;
    };
    if(!S.Start)
    {
        P.BeaconActive=0;
        Test(P.Equip(Id)&&P.Gun().Model==M&&P.Equipped==Id&&BeaconBook::Has(P,S.Frame),TEXT("catalogue family"));
        if(F.TrialFail){Finish();return;}
        F.Equip();F.FillMag();F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator(0,0,0));
        S.Ammo=F.Ammo;S.Base=Count(F.Weapon.Get());
        F.VectorView.Preview(F,M,0,Id);
        S.Bench=Count(F.DisplayGun.Get());
        Test(S.Base>0&&S.Bench>0&&!F.AuroraView.Instrument&&!F.AuroraView.Bound[4],TEXT("stock receiver"));
        S.Moving=S.Exchange=false;S.Start=Time;
    }
    const float U=Time-S.Start;
    auto At=[&](float T){return Previous-S.Start<T&&U>=T;};
    auto Snap=[&](const TCHAR* Pose)
    {
        ++S.Views;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        Test(!FScreenshotRequest::IsScreenshotRequested(),TEXT("non-overlapping views"));
        const FString File=FString::Printf(TEXT("Beacon%s%d%s.png"),FOpticMount::Classic()?TEXT("Iron"):TEXT("Art"),Id,Pose);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    if(At(.25f))Snap(TEXT("Stock"));
    if(At(.44f))
    {
        P.BeaconActive=7;F.RefreshSkin();
        F.VectorView.Preview(F,M,0,Id);
        Test(F.AuroraView.Active()&&F.AuroraView.Instrument&&F.AuroraView.Bound[4]&&
             F.AuroraView.Lamps[5].IsValid()&&Count(F.Weapon.Get())>S.Base&&Count(F.DisplayGun.Get())>S.Bench,
             TEXT("worn rig, signal and bench geometry"));
    }
    if(F.TrialFail){Finish();return;}
    if(At(.73f))
    {
        S.Rest=F.VectorParts[4]->GetRelativeTransform();
        Test(F.VectorParts[4]->IsVisible(),TEXT("moving instrument visible"));
        Snap(TEXT("Fitted"));
    }
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool On)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>.82f&&U<1.73f);
    Axis(EKeys::Gamepad_RightTriggerAxis,U>2.1f&&U<2.32f);
    if(At(1.48f))
    {
        Test(F.Aim>.89f&&F.Sights.Ready()!=FOpticMount::Classic(),TEXT("aim mode"));
        if(F.Sights.Ready())
        {
            const auto Aim=F.Eye->GetComponentTransform().InverseTransformPosition(F.Sights.Center());
            Test(Aim.X>1.&&FMath::Sqrt(Aim.Y*Aim.Y+Aim.Z*Aim.Z)<.65,TEXT("optic alignment"));
        }
        Snap(TEXT("Aim"));
    }
    if(!S.Moving&&U>2.1f&&U<3.03f&&F.Ammo<S.Ammo&&
        !F.VectorParts[4]->GetRelativeTransform().Equals(S.Rest,.045f))
    {
        S.Moving=true;
        Snap(TEXT("Cycle"));
    }
    if(At(3.4f)||At(3.49f))
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Left,At(3.4f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(F.Reload>0)
    {
        if(!S.Exchange&&1-F.Reload/P.ReloadTime()>.38f){S.Exchange=true;Snap(TEXT("Exchange"));}
    }
    else if(U>3.88f)
    {
        Test(S.Moving&&S.Exchange&&F.Ammo==P.Magazine(),TEXT("shot, instrument and magazine"));
        P.BeaconActive=0;F.RefreshSkin();
        Test(!F.AuroraView.Instrument&&!F.AuroraView.Bound[4]&&!F.VectorParts[4]->IsVisible()&&Count(F.Weapon.Get())==S.Base,TEXT("restore stock"));
        if(F.TrialFail){Finish();return;}
        S.Start=0;++S.Frame;
    }
}
#endif
