#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Gunplay.h"
#include "StudioMotion.h"
#include "UnrealClient.h"

// Separate from the original art-gallery checks. Actual trigger, aim and
// reload edges on a disposable range loan, one gun from every receiver.
void FluxShoulderTrial(AField& F,float Before)
{
    struct FVisit {
        TWeakObjectPtr<AField> Field;
        int32 Gun=0,Checks=0,Frames=0,Contacts=0,Returns=0,Wheels=0,Sights=0,Strokes=0;
        int32 StartingAmmo=0,StartingReports=0,StartingCases=0;
        float Start=0;
        bool Open=false,Stopped=false,Spent=false,Fired=false,Grip=false,Released=false,Registered=false;
    };
    static FVisit T;
    if(Before<=0||T.Field.Get()!=&F){T={};T.Field=&F;}
    if(T.Stopped)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Rig=F.RivetFX;
    const float Time=F.Clock;
    auto End=[&](bool Good){
        T.Stopped=true;F.TrialFail|=!Good;
        UE_LOG(LogTemp,Display,TEXT("Shoulder complete %s checks=%d families=%d live=%d sights=%d reloads=%d wheels=%d contacts=%d cases=%d peak=%d views=%d"),
            Good?TEXT("PASS"):TEXT("FAIL"),T.Checks,T.Gun,T.Strokes,T.Sights,T.Returns,T.Wheels,T.Contacts,Rig.Launches,Rig.Peak,T.Frames);
        FPlatformMisc::RequestExit(false);
    };
    auto Require=[&](bool Good,const TCHAR* Why){
        ++T.Checks;
        if(!Good){
            UE_LOG(LogTemp,Error,TEXT("Shoulder FAIL %s family=%d at %.3f local %.3f ammo=%d reports=%d reload=%.3f aim=%.3f launches=%d motion=%d active=%d"),
                Why,T.Gun,Time,Time-T.Start,F.Ammo,Rig.Reports-T.StartingReports,F.Reload,F.Aim,Rig.Launches-T.StartingCases,
                Rig.Support().Active(),F.Proof.Active);
            End(false);
        }
        return Good;
    };
    if(!Require(PC&&F.P&&F.Test&&F.TrialMode&&!F.Automation&&!F.TrialFail&&!F.SaveFail&&!F.P->SaveRevision()&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&
        !FRivetAction::Classic()&&!Gunplay::Classic()&&!StudioMotion::Legacy()&&Time<1.6f*Rivet::Families,TEXT("isolated trial")))return;
    if(Time<.23f)return;
    if(!T.Open){
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        T.Open=true;
        F.Tune[6]=1.f;F.P->QuickEnabled=false;
        if(!Require(F.Proof.Active&&F.P!=F.Story&&F.P->Bench.Loan,TEXT("separate loan")))return;
    }
    constexpr int32 Count=Rivet::Families;
    constexpr int32 Retained=[](){
        int32 N=0;
        for(const auto& Port:Rivet::Ports)if(Port.Feed==Rivet::EFeed::Hold)++N;
        return N;
    }();
    // A cylinder holds its rounds for the manual reload. Keep this separate
    // from the four direct magazine checks and the six shore optics.
    static_assert(Retained==19);
    const int32 M=T.Gun;
    if(M>=Count){
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(!Require(T.Strokes==Count&&T.Returns==Retained+4&&T.Wheels==Retained&&T.Sights==18&&T.Contacts>100&&
           Rig.Peak<=Rivet::PoolSize&&Rig.Bounces>0&&T.Frames==27+Retained,TEXT("measured every receiver")))return;
        End(true);return;
    }
    auto Snap=[&](const TCHAR* Beat){
        ++T.Frames;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Shoulder%02d%s.png"),M,Beat),false,false);
    };
    if(!T.Start){
        int32 Id=0;
        while(Id<F.P->GunCount()&&F.P->Gun(Id).Model!=M)++Id;
        if(!Require(Id<F.P->GunCount()&&F.P->Equip(Id),TEXT("range firearm available")))return;
        F.Equip();F.FillMag();
        F.Fire=F.Cast=F.Swap=F.Kick=F.Aim=F.Reload=F.Rebound=F.Bank=F.BankSpeed=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=F.P->Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator::ZeroRotator);
        T.Start=Time;T.StartingAmmo=F.Ammo;T.StartingReports=Rig.Reports;T.StartingCases=Rig.Launches;
        T.Spent=T.Fired=T.Grip=T.Released=T.Registered=false;
        if(!Require(Rig.Replaces(M)&&!Rig.Support().Active()&&F.Weapon->GetNumSections()>0,TEXT("clean presentation on swap")))return;
    }
    const float U=Time-T.Start;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Beat){return Before-T.Start<Beat&&U>=Beat;};
    auto Axis=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Time-Before,1,FPlatformTime::Cycles64()));
    };
    const bool Wheel=Rivet::Ports[M].Feed==Rivet::EFeed::Hold;
    const bool Reload=Wheel||M==0||M==1||M==22||M==51;
    const bool Lens=M==5||M==9||M==13||M==33||M==50||M==59||
                    M==67||M==71||M==85||M==99||M==117||M==132||
                    M==134||M==138||M==148||M==151||M==157||M==167;
    const float TriggerEnd=M==40?.53f:M==28?.42f:.305f;
    Axis(EKeys::Gamepad_RightTriggerAxis,U>=.115f&&U<TriggerEnd);
    Axis(EKeys::Gamepad_LeftTriggerAxis,Lens&&U>.345f&&U<.92f);
    if(Reload&&(At(.49f)||At(.58f))){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Left,
            At(.49f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    }
    if(!Require(U<5.2f&&F.P->Gun().Model==M&&F.Weapon->IsVisible()&&!F.Weapon->GetRelativeTransform().ContainsNaN()&&
        Rig.Live()<=Rivet::PoolSize,TEXT("finite assembly and settled weapon")))return;
    if(!T.Fired&&Rig.Reports>T.StartingReports&&F.Ammo<T.StartingAmmo){
        T.Fired=true;
        if(!Require(Rig.Support().Active()&&Rig.Support().FireElbow>0,TEXT("presentation follows the physical shot")))return;
        ++T.Strokes;
        if(M==0||M==1||M==3||M==5||M==7||M==10||M==28||M==35||M==49||M==54||M==58||M==60)
            Snap(TEXT("Kick"));
    }
    if(Lens&&!T.Registered&&U>.52f&&F.Aim>=.97f){
        if(!Require(!Rig.Support().Active(),TEXT("no added receiver pose at aligned ADS")))return;
        T.Registered=true;++T.Sights;
        if(M==5||M==33||M==59||M==67||M==85||M==132||M>=134)Snap(TEXT("Hold"));
    }
    if(Wheel&&U<.45f&&Rig.Launches!=T.StartingCases){
        Require(false,TEXT("retained brass escaped before reload"));return;
    }
    if(Reload&&F.Reload>0){
        T.Spent=true;
        const float Phase=1-F.Reload/F.P->ReloadTime();
        if(Phase>.23f&&Phase<.675f){
            const auto Report=F.Hands.DebugState(F);
            if(!Require(Report.Valid&&Report.ContactError<.02&&Rig.Support().Active(),TEXT("support wrist follows the magazine")))return;
            ++T.Contacts;
            if(!T.Grip){
                T.Grip=true;
                if(M==1||M==22||M==51)Snap(TEXT("Pull"));
            }
        }
        if(Wheel&&!T.Released&&Rig.Launches>T.StartingCases){
            if(!Require(Phase>=.33f,TEXT("wheel extraction during turnover")))return;
            ++T.Wheels;T.Released=true;Snap(TEXT("Extract"));
        }
    }
    if(U<(Lens?1.06f:M==40?.86f:M==2?.91f:.645f))return;
    if(Reload){
        if(!T.Spent||F.Reload>0)return;
        if(!Require(T.Grip&&F.Ammo==F.P->Magazine()&&(!Wheel||T.Released)&&
            F.ReloadMag->GetRelativeTransform().Equals(FTransform::Identity,.01),TEXT("reload returns to its socket")))return;
        ++T.Returns;
    }
    if(!Require(T.Fired&&(!Lens||T.Registered)&&(!Rivet::Gas(M)||Rig.Launches==T.StartingCases),
        TEXT("actual fire, lens and thermal extraction behavior")))return;
    ++T.Gun;T.Start=0;
}
#endif

