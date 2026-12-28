#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Finish.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxServiceTrial(AField& F,float Last)
{
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        float Since=0;
        int32 M=2,Views=0,Ammo=0,Swaps=0;
        bool Started=false,Signal=false,Open=false,Loading=false,Grip=false,Done=false;
    };
    static FStudy Run;
    if(Run.Owner.Get()!=&F||Last<=0){Run=FStudy{};Run.Owner=&F;}
    if(Run.Done)return;
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers"));
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    const float T=F.Clock;
    auto Check=[&](bool OK,const TCHAR* What)
    {
        if(OK)return;
        UE_LOG(LogTemp,Error,TEXT("Service FAIL %s model=%d t=%.3f ammo=%d reload=%.3f fire=%.3f"),
            What,Run.M,T,F.Ammo,F.Reload,F.Fire);
        F.TrialFail=true;
    };
    auto Stop=[&](){
        Run.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Service complete %s legacy=%d models=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int32(Old),Run.Swaps,Run.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto Axis=[&](FKey K,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Down?1.f:0.f,T-Last,1,FPlatformTime::Cycles64()));
    };
    if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||T>26)
    {Check(false,TEXT("isolated trial setup"));Stop();return;}
    if(T<.22f)return;
    if(!Run.Started)
    {
        F.Proof.Enter(F,true);
        F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        F.P->StyleBits=4095;F.P->PrismMask=255;F.P->PrismRepair();
        Run.Started=true;
    }
    if(F.TrialFail){Stop();return;}
    if(Run.M>4)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(!F.P->Owned.Contains(0))F.P->Owned.Add(0);
        F.P->Equip(0);F.Equip();
        Check(!F.Service.Active()&&F.Service.Fold().Equals(FTransform::Identity)&&!F.Service.Ejecting()&&
              !F.VectorParts[0]->IsVisible()&&!F.VectorParts[1]->IsVisible(),TEXT("receiver cleanup"));
        Check(Run.Views==15&&Run.Swaps==3,TEXT("completed all shots"));
        Stop();return;
    }
    const int M=Run.M;
    const TCHAR* Names[]={TEXT("Reed"),TEXT("Ox"),TEXT("Kite")};
    auto Snapshot=[&](const TCHAR* S)
    {
        ++Run.Views;
        if(!Gallery)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("previous view pending"));
        const FString Label=FString(Old?TEXT("ServiceOld"):TEXT("Service"))+Names[M-2]+S+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Label,false,false);
    };
    if(Run.Since<=0.f)
    {
        int Id=0;
        while(Id<F.P->GunCount()&&F.P->Gun(Id).Model!=M)++Id;
        if(Id>=F.P->GunCount()){Check(false,TEXT("missing gun"));Stop();return;}
        F.P->Owned.AddUnique(Id);
        F.P->Skins[Id]=M==2?0:M==3?4:3;
        Check(F.P->Equip(Id),TEXT("unable to equip"));
        F.Equip();F.FillMag();F.Swap=F.Kick=F.Cast=F.Fire=F.Reload=0;
        F.BlockTrigger=false;F.Aim=F.ToastTime=0;
        F.Cursor=F.P->Owned.IndexOfByKey(Id);
        Run.Since=T;Run.Ammo=F.Ammo;Run.Open=Run.Loading=Run.Grip=Run.Signal=false;
        PC->SetControlRotation(FRotator(0,0,0));
    }
    const float U=T-Run.Since;
    auto At=[&](float Start){return Last-Run.Since<Start&&U>=Start;};
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>.55f&&U<1.12f);
    Axis(EKeys::Gamepad_RightTriggerAxis,U>1.42f&&U<(M==2?1.51f:1.76f));
    if(At(2.17f)||At(2.26f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_FaceButton_Left,
        At(2.17f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    Check(F.Service.Active()!=Old&&F.Weapon->GetNumSections()>0,TEXT("receiver selection"));
    if(!Old)
    {
        Check(F.Service.Light()&&F.Service.Family()==M,TEXT("family indicator"));
        Check(F.VectorParts[0]->GetNumSections()>0&&F.VectorParts[0]->IsVisible(),TEXT("motion part missing"));
        Run.Open|=M==2?F.Service.Ejecting():M==3?F.VectorParts[0]->GetRelativeLocation().Y<-.01:
            F.Service.Fold().Rotator().Pitch>1.;
    }
    if(At(.46f))Snapshot(TEXT("Hip"));
    if(At(.99f)){Check(F.Aim>.94f,TEXT("aim"));Snapshot(TEXT("Sight"));}
    if(At(M==2?1.67f:1.53f)){Check(F.Ammo<Run.Ammo,TEXT("fire input"));Snapshot(TEXT("Shot"));}
    if(F.Reload>0)
    {
        Run.Loading=true;
        const float Fraction=1.f-F.Reload/F.P->ReloadTime();
        if(Fraction>.29f&&!Run.Signal){Run.Signal=true;Snapshot(TEXT("Drop"));}
        if(Fraction>.56f&&!Run.Grip){Run.Grip=true;Snapshot(TEXT("Feed"));}
    }
    else if(U>2.75f)
    {
        Check(Run.Loading&&Run.Signal&&Run.Grip&&F.Ammo==F.P->Magazine(),TEXT("reload incomplete"));
        Check(Old||(Run.Open&&F.Service.Shots()>0&&!F.Service.Ejecting()),TEXT("mechanism motion"));
        if(F.TrialFail){Stop();return;}
        ++Run.Swaps;++Run.M;Run.Since=0;
    }
}
#endif

