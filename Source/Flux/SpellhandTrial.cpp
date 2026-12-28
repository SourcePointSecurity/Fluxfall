#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxSpellhand -NoGamepad -RenderOffscreen [-FluxShots] [-ClassicSpellhand]
// Start in a disposable profile. Exercise both real shoulder inputs, then
// isolate the gesture renderer from unlocks, hit rolls and resource budgets.
void FluxSpellhandTrial(AField& F,float Previous)
{
    using Hand=FFluxHandRig;
    struct FVisit
    {
        TWeakObjectPtr<AField> Owner;
        int32 Checks=0,Views=0;
        bool Done=false;
    };
    static FVisit Visit;
    if(Visit.Owner.Get()!=&F||Previous<=0){Visit={};Visit.Owner=&F;}
    if(Visit.Done)return;
    const auto* Cmd=FCommandLine::Get();
    const bool Classic=Spellhand::Classic();
    const float Now=F.Clock;
    auto End=[&](const TCHAR* Why)
    {
        Visit.Done=true;
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxSpellhand FAIL %s t=%.3f views=%d loads=%d"),
                   Why,Now,Visit.Views,F.Hands.Shuttle.Loads());
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxSpellhand complete PASS classic=%d checks=%d views=%d loads=%d"),
                    int32(Classic),Visit.Checks,Visit.Views,F.Hands.Shuttle.Loads());
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!F.P||!PC||
       F.P->GetOuter()!=GetTransientPackage()||F.TrialFail||F.SaveFail||Now>14||
       !FParse::Param(Cmd,TEXT("RenderOffscreen"))||!FParse::Param(Cmd,TEXT("NoGamepad")))
    {End(TEXT("needs disposable offscreen trial, fixed time and -NoGamepad"));return;}
    auto& H=F.Hands;
    auto& D=H.Shuttle;
    auto& P=*F.P;
    auto At=[&](float T){return Previous<T&&Now>=T;};
    auto Check=[&](bool OK,const TCHAR* Why){++Visit.Checks;if(!OK)End(Why);return OK;};
    auto Visible=[&]()
    {
        int32 N=0;
        for(int32 I=0;I<Spellhand::Pieces;++I)
            if(const auto* C=D.Part(I);C&&C->IsVisible())++N;
        return N;
    };
    F.Ready=true;F.Spawn=999;F.Left=18;F.HP=P.MaxHP();F.BossPending=false;F.ToastTime=0;
    if(At(.05f))
    {
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        PC->SetControlRotation(FRotator(-5,0,0));
        P.Level=150;P.Spec=0;P.JourneyId=0;
        F.Cast=.24f;F.Swap=F.Reload=F.Aim=0;
        H.Cue(Hand::Cup,Spellhand::Mend);H.DebugPose(F,0,F.Cast,0);
        if(!Check(!D.Loads()&&!Visible(),TEXT("campaign exclusion")))return;
        P.JourneyId=1;
        P.PeakWins.SetNumZeroed(3);P.Tandem.Won.SetNumZeroed(3);P.Tandem.Best.SetNumZeroed(3);
        for(int32 I=0;I<3;++I){P.PeakWins[I]=4;P.Tandem.Won[I]=1;P.Tandem.Best[I]=12;}
        F.Cast=0;F.Pulse=F.Heal=0;
        H.Reset(F);
    }
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    struct FCase {int32 Style,Intent,Model; const TCHAR* Label;};
    static const FCase Cases[]={
        {0,9,0,TEXT("Pulse")},{1,8,1,TEXT("Heal")},{2,10,14,TEXT("Hero")},
        {1,0,35,TEXT("Bolt")},{0,1,2,TEXT("Fire")},{2,2,3,TEXT("Ice")},
        {2,3,4,TEXT("Wolf")},{0,4,26,TEXT("Tide")},{1,5,28,TEXT("Moon")},
        {1,6,41,TEXT("Seed")},{2,7,49,TEXT("Sun")},
        {0,8,0,TEXT("QuietGunner")},{1,8,0,TEXT("QuietMedic")},{2,8,0,TEXT("QuietArcanist")},
        {0,1,52,TEXT("Aimed")}
    };
    constexpr int32 Count=UE_ARRAY_COUNT(Cases);
    for(int32 I=0;I<Count;++I)
    {
        const float Begin=.25f+.77f*I;
        if(Now<Begin||Previous>Begin+.75f)continue;
        const auto& C=Cases[I];
        if(At(Begin))
        {
            int32 Id=0;
            while(Id<P.GunCount()&&P.Gun(Id).Model!=C.Model)++Id;
            if(!Check(Id<P.GunCount(),TEXT("receiver present")))return;
            P.Owned.AddUnique(Id);P.Equipped=Id;
            P.Hero=P.Spec=C.Style;P.PeakCrest=C.Style+1;
            F.Aim=F.Reload=F.Swap=F.Cast=F.Kick=0;
            F.Tune[6]=(I>=11&&I<=13)?0.f:1.f;
            F.Equip();F.FillMag();F.Swap=0;
            H.Reset(F);
        }
        if(I==Count-1)
        {
            const bool Held=Now<Begin+.5f;
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,
                Held?1.f:0.f,Now-Previous,1,FPlatformTime::Cycles64()));
        }
        if(I<2)
        {
            const bool Down=At(Begin+.15f);
            if(Down||At(Begin+.21f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,
                I?EKeys::Gamepad_LeftShoulder:EKeys::Gamepad_RightShoulder,
                Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        }
        else if(At(Begin+.15f))
        {
            const int32 S=C.Intent;
            F.Cast=.4f;
            H.Cue((S==0||S==5||S==7||S==8)?Hand::Cup:
                  (S==1||S==2)?Hand::Point:Hand::CastOpen,S);
            if(S<Spellhand::Mend)F.Magic.ArcShow.Begin(S,I%2!=0);
        }
        if(At(Begin+.312f))
        {
            if(!Check(D.Intent()==C.Intent&&F.Cast>0,TEXT("accepted gesture channel"))||
               !Check(Visible()==(Classic?0:4),TEXT("four parts only during cast")))return;
            if(!Classic)
            {
                const int32 Built=D.Loads();
                for(int32 J=0;J<4;++J)
                {
                    const auto* Part=D.Part(J);
                    if(!Check(Part&&Part->GetAttachParent()==F.Weapon.Get()&&
                       Part->GetNumSections()==(J==Spellhand::Thread?1:3)&&
                       Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                       !Part->GetComponentTransform().ContainsNaN(),TEXT("asset and transform")))return;
                }
                H.DebugPose(F,0,F.Cast,0);
                if(!Check(Built==D.Loads(),TEXT("repeat sample reuses pool")))return;
            }
            ++Visit.Views;
            if(FParse::Param(Cmd,TEXT("FluxShots")))
            {
                if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("capture queue")))return;
                const FString Name=FString::Printf(TEXT("Spellhand%s%02d%s.png"),
                        Classic?TEXT("Classic"):TEXT("New"),I,C.Label);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
            }
        }
        if(At(Begin+.635f)&&!Check(!Visible()&&D.Intent()==INDEX_NONE,TEXT("back to grip")))return;
    }
    if(At(12.1f))
    {
        F.Cast=.24f;
        H.Cue(Hand::Point,Spellhand::Operator);
        const float LastFov=F.Eye->FieldOfView;
        F.Eye->SetFieldOfView(37);
        H.DebugPose(F,0,F.Cast,0);
        if(!Check(!Visible(),TEXT("deep zoom exemption")))return;
        F.Eye->SetFieldOfView(94);
        H.DebugPose(F,0,F.Cast,0);
        if(!Check(Visible()==(Classic?0:4),TEXT("resume after zoom")))return;
        H.RestoreVisibility(F);
        if(!Check(!Visible(),TEXT("no stale pieces after recursive visibility")))return;
        F.Reload=.2f;H.Move(F,.4f,.01f);
        if(!Check(!Visible()&&D.Intent()==INDEX_NONE,TEXT("magazine takes precedence")))return;
        F.Reload=F.Cast=0;
        F.Eye->SetFieldOfView(LastFov);
        H.Reset(F);
        if(!Check(Visit.Views==Count&&!Visible()&&D.Loads()<=(Classic?0:3*Count+1),TEXT("bounded pool")))return;
        End(nullptr);
    }
}
#endif
