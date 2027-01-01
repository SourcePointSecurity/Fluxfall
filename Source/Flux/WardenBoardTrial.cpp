#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Highcourt.h"
#include "HighcourtArt.h"
#include "SummitCombat.h"
#include "Campaign.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// Exercise the entry chord and all 72 real starts with a throwaway kit.
// The filming switch records the same arena and the same live attack code.
void FluxWardenBoard(AField& F)
{
    namespace H=Highcourt;
    struct FDeskProof{
        int First=0,Take=H::Encounters,N=0,State=0,Frames=0,Verified=0,Seen=0,Retried=0,Views=0,Checks=0,Crowns=0,Paint=0;
        int Hero=0,Blade=-1,Core=0,Item=-1;
        TArray<uint8> Original;
        TWeakObjectPtr<UFluxSave> Owner;
        bool Done=false;
        float Since=0;
    };
    static FDeskProof R;
    if(R.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Film=FReel::Filming(),Only=FParse::Param(Args,TEXT("WardDry")),Photos=!Film&&FParse::Param(Args,TEXT("FluxShots"));
    auto& V=F.Vault;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto End=[&](bool Pass){
        F.TrialFail|=!Pass;R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("WardenBoard complete %s first=%d duels=%d summits=%d effects=%d retries=%d films=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.First,R.Verified,R.Crowns,R.Paint,R.Retried,R.Seen,R.Views,R.Checks,
            R.Owner.IsValid()?int(R.Owner->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){
        ++R.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("WardenBoard FAILED %s at=%d state=%d frame=%d active=%d confirm=%d row=%d family=%d face=%d target=%d mobs=%d t=%.2f"),
                Why,R.N,R.State,R.Frames,int(V.Active),int(V.Confirm),V.Row,V.Dossier,V.Visage,F.BossType,F.Bots.Num(),F.Clock);
            End(false);
        }
        return OK;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.GetWorld()&&F.P&&!F.SaveFail&&!F.TrialFail&&
        !F.Proof.Active&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&F.Clock<340.f&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("isolated offscreen trial")))return;
    if(F.Clock<.25f||(Photos&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto Image=[](UFluxSave* P){
        TArray<uint8> Data;
        if(P)UGameplayStatics::SaveGameToMemory(P,Data);
        return Data;
    };
    auto Tap=[&](FKey K){
        if(R.Frames==1||R.Frames==3)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                R.Frames==1?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        return R.Frames>=6;
    };
    auto Next=[&](int Phase){R.Frames=0;R.State=Phase;};
    auto Photo=[&](const TCHAR* Name){
        ++R.Views;
        if(Photos)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Warden%02d_%s.png"),R.N,Name),false,false);
    };
    ++R.Frames;
    if(!R.State){
        FParse::Value(Args,TEXT("FluxFirst="),R.First);
        R.Take=H::Encounters-R.First;FParse::Value(Args,TEXT("FluxTake="),R.Take);
        R.N=R.First;R.Owner=F.P;R.Original=Image(F.P);
        if(!Check(R.First>=0&&R.First<H::Encounters&&R.Take>0&&R.Take<=H::Encounters-R.First&&R.Original.Num()&&!F.Practice&&!F.Ready,
            TEXT("clean title and requested range")))return;
        Next(1);return;
    }
    if(R.State==1){
        if(!Tap(EKeys::Gamepad_FaceButton_Top))return;
        if(!Check(F.Practice&&F.Menu&&F.Tree&&F.Story==R.Owner.Get()&&F.P!=F.Story,TEXT("title to gauntlet")))return;
        F.P->PetSlot=0;R.Hero=F.P->Hero;R.Core=F.P->Relic;R.Blade=F.P->Edges.Worn();R.Item=F.P->Equipped;
        Next(2);return;
    }
    if(R.State==2){if(Tap(EKeys::Gamepad_FaceButton_Right))Next(3);return;}
    if(R.State==3){if(Tap(EKeys::Gamepad_FaceButton_Left))Next(4);return;}
    if(R.State==4){
        if(!Tap(EKeys::Gamepad_FaceButton_Top))return;
        if(!Check(V.Active&&V.Confirm&&V.TrialType<0&&V.Visage==0&&H::Original[V.Dossier]==FluxRelic::Source(V.Row),
            TEXT("B X Y opens the warden board without starting a fight")))return;
        V.Dossier=0;Next(5);return;
    }
    if(R.State==5){
        if(!Tap(EKeys::Gamepad_DPad_Left))return;
        if(!Check(V.Visage==3&&V.Dossier==0,TEXT("wrap forms backwards")))return;
        Next(6);return;
    }
    if(R.State==6){
        if(!Tap(EKeys::Gamepad_LeftShoulder))return;
        if(!Check(V.Visage==3&&V.Dossier==12,TEXT("wrap page backwards")))return;
        Next(7);return;
    }
    if(R.State==7){
        if(!Tap(EKeys::Gamepad_DPad_Up))return;
        if(!Check(V.Dossier==11,TEXT("move between pages")))return;
        Next(8);return;
    }
    if(R.State==8){
        if(!Tap(EKeys::C))return;
        if(!Check(V.Verse==1&&V.Visage==3&&V.Confirm,TEXT("second health phase preview")))return;
        Next(9);return;
    }
    if(R.State==9){
        if(!Tap(EKeys::Gamepad_FaceButton_Right))return;
        if(!Check(V.Active&&!V.Confirm&&V.TrialType<0&&F.P->Relic==R.Core,TEXT("cancel without equipping or committing")))return;
        Next(10);return;
    }
    if(R.N>=R.First+R.Take){
        F.P->Wave=FluxRun::NextBoss(F.Seed,F.P->Wave+1);F.Sector();
        if(!Check(V.TrialType<0&&V.TrialFace==0&&H::Select(F)<0,TEXT("new wave clears practice overrides")))return;
        F.ReturnHome();
        if(!Check(!F.Story&&!F.Practice&&F.P==R.Owner.Get()&&R.Original==Image(F.P),TEXT("byte exact return to original profile")))return;
        const int Expected=Only?0:R.Take;
        End(R.Verified==R.Take&&R.Seen==Expected);return;
    }
    // Preserve the installed footage numbering and append the new drills.
    const int Family=R.N<54?R.N/3:R.N-54,Form=R.N<54?R.N%3:3,Host=H::Original[Family],Id=H::Ticket(Host,Form);
    const FName Key(*FString::Printf(TEXT("warden%02d"),R.N));
    auto Matches=[&](){
        if(F.Menu||V.Active||!F.Practice||!F.P||F.Story!=R.Owner.Get()||F.P->Hero!=R.Hero||F.P->Relic!=R.Core||
            F.P->Equipped!=R.Item||F.P->Edges.Worn()!=R.Blade||V.TrialFace!=Form||V.TrialType!=Host||
            F.BossType!=Host||H::Select(F)!=Id||F.Bots.Num()<1||F.Bots[0].Type!=Host)return false;
        auto& B=F.Bots[0];
        return B.Principal()&&bool(B.Diadem)==bool(Form)&&(!Form||(B.Diadem->Rig&&B.Diadem->Rig->Bound()&&
            B.Diadem->Run.Id==Id))&&bool(B.CrownFight)==(Family>=15)&&(!B.CrownFight||B.CrownFight->Beat.Level==FMath::Min(Form,2));
    };
    if(R.State==10){
        F.Menu=true;F.Tree=false;
        if(!V.Active)V.Open(F);
        V.Study(F);
        if(!Check(V.Confirm&&V.Active,TEXT("reopened after duel")))return;
        V.Dossier=Family;V.Visage=Form;V.Verse=(Family+Form)%3;
        Next(11);return;
    }
    if(R.State==11){
        if(R.Frames<4)return;
        if(!Film&&!Only){
            if(!Check(F.Reel.Playing==Key&&F.Reel.Frame>=0&&F.Reel.Count()==48&&F.Reel.Cue>=0&&F.Reel.Surface.IsValid(),
                TEXT("native display decoded the matching action")))return;
            ++R.Seen;
        }
        if(!Film&&(R.N==R.First||R.N==2||R.N==21||R.N==34||R.N==45||R.N==49||R.N==53||
            R.N==54||R.N==62||R.N==71))Photo(TEXT("Card"));
        if(!Film&&!Only&&(R.N==R.First||R.N==54)){Next(12);return;}
        Next(14);return;
    }
    if(R.State==12){
        if(!Tap(EKeys::Gamepad_RightThumbstick))return;
        if(!Check(F.Reel.Active&&F.Reel.Chosen==Key&&V.Confirm,TEXT("full-screen replay from selected card")))return;
        Photo(TEXT("Theatre"));Next(13);return;
    }
    if(R.State==13){
        if(!Tap(EKeys::Gamepad_FaceButton_Right))return;
        if(!Check(!F.Reel.Active&&V.Confirm&&V.Active,TEXT("same board after replay")))return;
        Next(14);return;
    }
    if(R.State==14){
        if(!Tap((R.N%2)?EKeys::Enter:EKeys::Gamepad_FaceButton_Bottom))return;
        if(!Check(Matches(),TEXT("selected warden, art and threat with unchanged kit")))return;
        ++R.Verified;
        if(Form)++R.Paint;
        if(Family>=15)++R.Crowns;
        if(!Film){
            F.Sector();
            if(!Check(Matches(),TEXT("same-wave retry rebinds boss and all parts")))return;
            ++R.Retried;
            if(Form){
                auto& B=F.Bots[0];
                B.Diadem->Run.Counters=3;H::Award(F,B,true);
                if(!Check(!F.P->HighcourtLedger&&!F.P->HighcourtStars&&!F.P->HighcourtTicket,TEXT("loan medal cannot pay")))return;
            }
            if(!Check(Image(F.Story)==R.Original,TEXT("campaign stays unchanged throughout")))return;
            ++R.N;Next(10);return;
        }
        auto& B=F.Bots[0];
        F.Left=99;F.Spawn=999;F.HP=100000.f;F.Evade=F.Hurt=F.ToastTime=F.Fire=0.f;
        B.HP=B.Max=400000.f;
        F.Nav.Update(FVector::ZeroVector);
        const FVector Here(0,0,98);bool Lane=false;
        double Radius=Family>=15?685.:(Host==6||Host==26||Host==11?641.:515.);
        for(int J=0;J<32&&!Lane;++J){
            const FVector Forward=FRotator(0,(Family%4)*90.+J*11.25,0).Vector();
            for(double Gap:{Radius,Radius+160.,Radius+310.}){
                const FVector To=Forward*Gap;
                if(!F.Nav.Walkable(To)||!F.Nav.Connected(To)||F.GetWorld()->LineTraceTestByChannel(Here,To+Here,
                    ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
                B.Prev=B.Pos=F.Nav.OnFloor(To);
                Lane=true;break;
            }
        }
        if(!Check(Lane,TEXT("clear filming lane")))return;
        F.SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);
        F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
        B.Actor->SetActorLocation(B.At(85));
        B.Turn=(Here-B.Pos).Rotation().Yaw;B.Stun=B.Wind=B.Dash=B.Strike=0;
        B.Attack=Form?9.f:.34f;
        if(B.CrownFight)B.CrownFight->Beat.Set(SummitDuel::EPlay::Roam,Form?8.f:.26f);
        if(Form)B.Diadem->Run.Left=.33f;
        PC->SetControlRotation((B.At(B.CrownFight?178:117)-Here).Rotation());
        R.Since=F.Clock;Next(15);return;
    }
    const float Age=F.Clock-R.Since;
    if(!Check(Matches()&&!F.Dead&&F.Bots[0].HP>0&&Age<4.4f,TEXT("uninterrupted arena take")))return;
    auto& B=F.Bots[0];
    const FRotator View=(B.At(B.CrownFight?182:121)-F.Eye->GetComponentLocation()).Rotation();
    PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),View,1.f/60,12.f));
    FReel::Capture(F,Key,Age-.1f,48,16,Form?B.Diadem->Run.Live():Age>.68f);
    if(Age<3.23f)return;
    if(!Check(!Form||B.Diadem->Run.Turns>0,TEXT("real signature emerged in film")))return;
    ++R.Seen;++R.N;Next(10);
}
#endif
