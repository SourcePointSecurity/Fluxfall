#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "CaravanLoot.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Development-only replay. The hunt fixture checks the actual enemy interrupt.
// This fixture supplies three successive paid stamps on the transient journey,
// then uses controller input for route signing, fitting and all combat actions.
void FluxArsenalTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<UProceduralMeshComponent> Old;
        int Checks=0,Views=0;
        unsigned Ticket=0;
        bool Done=false;
    };
    static FRun R;
    if(Previous<=0||R.Owner.Get()!=&F){R={};R.Owner=&F;R.Profile=F.P.Get();}
    if(R.Done)return;
    const float T=F.Clock;
    auto End=[&](bool Pass)
    {
        R.Done=true;
        if(Pass&&!F.TrialFail)
        {
            UE_LOG(LogTemp,Display,TEXT("Arsenal complete PASS checks=%d views=%d"),R.Checks,R.Views);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Arsenal complete FAIL t=%.3f checks=%d"),T,R.Checks);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Test||!F.TrialMode||F.TrialFail||!F.P||R.Profile.Get()!=F.P.Get()||F.Practice||F.Story||
       F.Proof.Active||T>20||!FParse::Param(FCommandLine::Get(),TEXT("FluxArsenal"))||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
    auto& P=*F.P;
    auto& W=F.Patterns;
    auto& A=W.Arsenal;
    auto Check=[&](bool Pass,const TCHAR* Label)
    {
        ++R.Checks;
        if(!Pass)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Arsenal FAIL %s at %.3f equipped=%d choice=%d core=%d load=%d releases=%d hits=%d pulses=%d aim=%.2f ammo=%d reload=%.2f"),
                Label,T,P.Equipped,W.Board.Choice,W.Press.Die,A.Drive.Load,A.Releases,A.Hits,A.Beats,F.Aim,F.Ammo,F.Reload);
        }
    };
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Snap=[&](const TCHAR* Label)
    {
        if(!Shots)return;
        if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture overlap"));return;}
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Arsenal%s.png"),Label),false,false);
        ++R.Views;
    };
    auto At=[&](float Threshold){return Previous<Threshold&&T>=Threshold;};
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    auto Key=[&](float When,FKey K)
    {
        if(At(When)||At(When+.073f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Pull=[&](FKey K,bool Held)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Held?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Open=[&](float When)
    {
        Key(When,EKeys::Gamepad_Special_Right);
        Key(When+.21f,EKeys::Gamepad_LeftThumbstick);
        Key(When+.42f,EKeys::Gamepad_RightThumbstick);
    };
    auto Fit=[&](float When)
    {
        Key(When,EKeys::Gamepad_FaceButton_Bottom);
        for(int J=1;J<=3;++J)Key(When+J*.21f,EKeys::Gamepad_FaceButton_Right);
    };
    auto Range=[&](int32 Die,bool Reset)
    {
        Check(!F.Menu&&!W.Board.Active&&W.Press.Die==Die&&PatternLaw::Worn(P,0)==Die,TEXT("controller fit"));
        if(Reset)
        {
            Check(W.Press.Lock>0,TEXT("refit keeps remaining cooldown"));
            F.Sector();F.Spawn=99;
            Check(W.Press.Lock==0&&!A.Releases,TEXT("room reset"));
        }
        FVector Direction(1,0,0);
        const FVector Eye=F.Eye->GetComponentLocation();
        for(int I=0;I<12;++I)
        {
            const auto Trial=FRotator(0,I*30.,0).Vector();
            if(!F.GetWorld()->LineTraceTestByChannel(Eye,Eye+Trial*970.,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
            {Direction=Trial;break;}
        }
        F.AddBot(0);F.AddBot(1);
        if(F.Bots.Num()<2){Check(false,TEXT("live targets"));return;}
        for(int I=0;I<F.Bots.Num();++I)
        {
            auto& B=F.Bots[I];
            B.Pos=B.Prev=F.Nav.OnFloor(F.GetActorLocation()+Direction*(610.+235.*I));
            B.HP=B.Max=100000;B.Stun=30;B.Attack=50;B.Wind=B.Dash=0;
            F.Anim(B,.016f,0);
        }
        Check(F.Trek.Mode(F)&&!F.Trek.Choosing(F)&&F.Ready&&!F.Dead&&P.Equipped==0,TEXT("signed live Expedition"));
        if(Reset)
        {
            bool Used=false;
            W.Hit(F,F.Bots[0],R.Ticket,0,Used,0,605,false);
            Check(!Used&&!A.Drive.Load&&!A.Drive.Window,TEXT("old weapon ticket rejected"));
        }
        R.Ticket=W.Press.Ticket();
    };
    auto Rig=[&](int32 Count)
    {
        int32 Bound=0;
        for(const auto& Part:A.Rig.Pieces)if(Part.IsValid()&&Part->GetNumSections()>0)++Bound;
        Check(A.Rig.Type==W.Press.Die&&Bound==Count&&!A.Rig.Lamps.IsEmpty(),TEXT("animated components and signal materials"));
        R.Old=A.Rig.Pieces[0];
    };
    if(At(.09f))
    {
        F.Ready=true;P.JourneyId=1;P.TrekHall=P.TrekPaid=0;P.Equipped=0;
        P.CaravanCores=0;P.CaravanPaid=0;
        const int32 Alloy=P.Alloy;
        for(int32 I=0;I<3;++I)
        {
            P.Wave=5+I;
            const auto* Wanted=CaravanLoot::Preview(F,1);
            P.CaravanPaid=P.Wave;
            const auto Text=CaravanLoot::Claim(F,1);
            Check(Wanted&&Text.Contains(Wanted)&&Text.Len()<=34,TEXT("reward matches preview"));
            Check(!CaravanLoot::Preview(F,1)&&CaravanLoot::Claim(F,1).IsEmpty(),TEXT("duplicate payment inert"));
        }
        Check(CaravanLaw::Discoveries(P.CaravanCores)==3&&!PatternLaw::Worn(P,0)&&Alloy==P.Alloy,TEXT("set complete without auto-fit"));
        F.Sector();
    }
    F.Spawn=99;
    Key(.31f,EKeys::Gamepad_FaceButton_Bottom);
    Open(.59f);
    Key(1.22f,EKeys::Gamepad_LeftShoulder);
    if(At(1.39f))
    {
        Check(W.Board.Active&&W.Board.Cores&&W.Board.Choice==4&&!W.Press.Die,TEXT("preview only"));
        Snap(TEXT("Giltspike"));
    }
    Fit(1.52f);
    if(At(2.39f))Range(4,false);
    if(At(3.55f)){Check(A.Drive.Armed&&!A.Releases,TEXT("held aim charges"));Rig(7);Snap(TEXT("Braced"));}
    if(At(3.90f))Snap(TEXT("Lane"));
    if(At(4.40f))Check(A.Releases==1&&A.Hits==2&&A.StrikeCount==2&&F.Ammo<P.Magazine(),TEXT("one rail shot pierces the line"));
    Open(4.53f);
    Key(5.16f,EKeys::Gamepad_DPad_Down);
    if(At(5.32f))Snap(TEXT("Murmur"));
    Fit(5.44f);
    if(At(6.29f))
    {
        Check(!R.Old.IsValid(),TEXT("prior mount released"));
        Range(5,true);
    }
    if(At(7.72f)){Check(A.Drive.Load==3&&A.Releases==0,TEXT("hip fire stores three marks"));Rig(8);Snap(TEXT("Stored"));}
    if(At(8.34f))Snap(TEXT("Flight"));
    if(At(9.08f))Check(A.Sent==3&&A.Releases==1&&A.Hits==3&&!A.Drive.Load,TEXT("aim sends three darts"));
    Open(9.23f);
    Key(9.86f,EKeys::Gamepad_DPad_Down);
    if(At(10.02f))Snap(TEXT("Cinderwell"));
    Fit(10.14f);
    if(At(11.01f))Range(6,true);
    if(At(12.16f)){Check(A.Drive.Window>0&&!A.Beats,TEXT("impact held for reload"));Rig(6);}
    Key(12.29f,EKeys::Gamepad_FaceButton_Left);
    if(At(12.57f))Snap(TEXT("Furnace"));
    if(At(14.12f))Check(A.Releases==1&&A.Beats==3&&A.Hits>=3,TEXT("manual reload, three damage beats"));
    Open(14.26f);
    Key(14.89f,EKeys::Gamepad_FaceButton_Left);
    if(At(15.06f))
    {
        Check(W.Board.Cores&&W.Board.Choice==0&&W.Press.Die==6,TEXT("X previews removal only"));
        Snap(TEXT("Remove"));
    }
    Key(15.20f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(15.42f))
    {
        Check(!W.Press.Die&&!A.Rig.Type&&!R.Old.IsValid()&&W.Press.Lock>0&&P.Equipped==0&&
              !PatternLaw::Worn(P,0)&&CaravanLaw::Total(P.CaravanCores)==3,TEXT("free removal preserves collection and timer"));
        End(!Shots||R.Views==9);
        return;
    }
    const bool Rail=T>=2.61f&&T<4.17f;
    const bool Hip=T>=6.79f&&T<7.82f;
    const bool Send=T>=8.04f&&T<8.95f;
    const bool Seed=T>=11.44f&&T<12.01f;
    if((Rail||Hip||Send||Seed)&&F.Bots.Num()>=2)
        PC->SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
    Pull(EKeys::Gamepad_LeftTriggerAxis,Rail||Send);
    Pull(EKeys::Gamepad_RightTriggerAxis,(Rail&&T>=3.76f&&T<4.04f)||Hip||Seed);
}
#endif
