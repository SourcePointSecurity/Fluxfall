#include "Blindside.h"

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Tactics.h"
#include "JourneyRules.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// -FluxTrial -FluxBlindside -NoGamepad -RenderOffscreen [-FluxShots]
// Only a transient trial profile can enter. The normal encounter and input
// ticks handle all starts, windups, movement and damage after staging a group.
void FluxBlindsideTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        FVector Origin=FVector::ZeroVector,Lock=FVector::ZeroVector;
        float Since=0;
        int Stage=0,Checks=0,Views=0;
        bool Done=false;
    };
    static FRun S;
    if(Previous<=0||S.Owner.Get()!=&F){S={};S.Owner=&F;S.Profile=F.P.Get();}
    if(S.Done)return;
    auto Check=[&](bool OK,const TCHAR* Reason){
        ++S.Checks;
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Blindside FAIL %s stage=%d elapsed=%.3f"),Reason,S.Stage,F.Clock-S.Since);
    };
    auto End=[&](){
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Blindside complete %s checks=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||!F.P||F.Story||F.Practice||F.Proof.Active||!PC||F.Dead||F.Clock>12||
       S.Profile.Get()!=F.P.Get()||F.P->GetOuter()!=GetTransientPackage()||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
        Check(false,TEXT("requires a live disposable offscreen trial"));End();return;
    }
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Snap=[&](const TCHAR* Name){
        if(!Gallery)return;
        if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("overlapping captures"));return;}
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++S.Views;
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float Value){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Cross=[&](float At){return Previous-S.Since<At&&F.Clock-S.Since>=At;};
    auto Tap=[&](float At,FKey K){
        if(Cross(At)||Cross(At+.085f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Cross(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Begin=[&](int Stage){
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.ResetFX();F.Squad.Reset();
        F.Left=8;F.Spawn=99;F.Anomaly=0;
        F.Evade=F.DashCD=F.Bind=F.Swap=F.Kick=F.Roll=F.Hurt=0;
        F.HP=F.P->MaxHP();F.SinceHit=4;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Origin+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        F.Nav.Update(F.GetActorLocation());
        S.Stage=Stage;S.Since=F.Clock;
    };
    auto Add=[&](int Type,double X,double Y,float Delay=0.f){
        F.AddBot(Type);
        auto& B=F.Bots.Last();
        B.Pos=B.Prev=S.Origin+FVector(X,Y,0);
        B.Attack=Delay;B.Variant=0;
        F.Anim(B,.016f,0);
    };
    if(!S.Stage){
        if(Cross(.12f)){
            F.P->JourneyId=FluxJourney::Expedition;
            F.Ready=true;F.Sector();
            Check(F.Trek.Choosing(F)&&!F.HasBoss,TEXT("fresh Expedition fork"));
        }
        Tap(.46f,EKeys::Gamepad_FaceButton_Bottom);
        if(F.Clock<.81f)return;
        Check(F.Trek.Mode(F)&&!F.Trek.Pending&&!F.Menu,TEXT("controller entered Expedition"));
        auto Clear=[&](FVector O){
            for(int X:{-550,0,550,870})for(int Y:{-540,0,540}){
                const FVector P=O+FVector(X,Y,0);
                if(!F.Nav.Walkable(P)||FMath::Abs(F.Nav.OnFloor(P).Z)>1.)return false;
            }
            if(F.GetWorld()->OverlapBlockingTestByChannel(O+FVector(125,0,155),FQuat::Identity,ECC_Pawn,
               FCollisionShape::MakeBox(FVector(788,650,145)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            S.Origin=O;return true;
        };
        bool Found=Clear(FVector::ZeroVector);
        for(int N=0;!Found&&N<900;++N)Found=Clear(FVector(512*(N%30-15),512*(N/30-15),0));
        Check(Found,TEXT("open ground"));
        if(F.TrialFail){End();return;}
        Begin(1);Add(0,-100,-74);Add(4,-438,215);Add(1,870,0,20);
    }
    F.ToastTime=0;
    const float T=F.Clock-S.Since;
    const int Need=S.Stage==1?3:S.Stage==3?1:2;
    if(F.Bots.Num()!=Need){Check(false,TEXT("fixed population"));End();return;}
    float Move=0,Turn=0;
    if(S.Stage==1){
        if(Cross(.16f)){
            const auto& A=F.Bots[0];const auto& B=F.Bots[1];
            Check(A.RearTell&&A.Wind>0&&A.WindMax==.56f&&B.Wind<=0&&B.Readiness>0,
                  TEXT("first rear rush owns one warning"));
            Snap(TEXT("BlindsideApproach"));
        }
        if(T>.16f&&T<.76f)Move=1;
        if(Cross(.77f)){
            Check(F.Bots[0].Pattern==1&&F.Bots[1].RearTell&&F.Bots[1].Wind>0&&F.SinceHit>3,
                  TEXT("sidestep escapes and releases the waiting attacker"));
            Check(FVector::Dist2D(F.GetActorLocation(),S.Origin)>155.,TEXT("controller moved"));
        }
        if(T>.90f){
            Begin(2);Add(4,-483,-198);Add(1,870,0,20);
            F.OutputCab.Applied.Compact=1;F.OutputCab.Applied.Flash=0;F.Tune[6]=0;
        }
    }else if(S.Stage==2){
        if(Cross(.22f)){
            const auto& B=F.Bots[0];S.Lock=B.Lock;
            Check(B.RearTell&&B.Wind>0&&B.WindMax==.75f,TEXT("quiet assassin warning"));
            Snap(TEXT("BlindsideQuiet"));
        }
        if(Cross(.49f))Snap(TEXT("BlindsideClosing"));
        if(T>.51f&&T<.81f)Move=1;
        Tap(.56f,EKeys::Gamepad_FaceButton_Right);
        if(T>1.19f){
            const auto& B=F.Bots[0];
            Check(F.DashCD>0&&B.Pattern==1&&B.Lock.Equals(S.Lock,.1)&&F.SinceHit>3,
                  TEXT("stick and B escape a fixed dash path"));
            Begin(3);Add(4,-192,470);
            F.OutputCab.Applied.Compact=0;F.OutputCab.Applied.Flash=100;F.Tune[6]=1;
        }
    }else if(S.Stage==3){
        if(Cross(.12f))S.Lock=F.Bots[0].Lock;
        if(T>.12f&&T<.58f)Turn=1;
        if(Cross(.62f)){
            const auto& B=F.Bots[0];
            const double Dot=(B.Pos-F.GetActorLocation()).GetSafeNormal2D()|F.GetControlRotation().Vector();
            Check(Dot>.52&&B.RearTell&&B.Wind>0&&B.Wind<.24f&&B.WindMax==.75f&&B.Lock.Equals(S.Lock,.1)&&
                Blindside::Progress(B.RearTell,Dot,B.Wind,B.WindMax,B.Stun)<0,
                TEXT("right stick reveals attacker without restarting or retargeting"));
            Snap(TEXT("BlindsideTurn"));
        }
        if(T>.70f){Begin(4);Add(0,95,-76);Add(0,95,76);}
    }else if(S.Stage==4){
        if(Cross(.17f)){
            for(const auto& B:F.Bots)Check(!B.RearTell&&B.Wind>0&&B.WindMax==FluxTactics::Warning(0),
                TEXT("front pair keeps simultaneous stock pressure"));
        }
        if(T>.24f){Begin(5);Add(0,-96,-74);Add(0,-96,74);}
    }else if(S.Stage==5){
        if(Cross(.14f)){
            Check(F.Bots[0].RearTell&&F.Bots[1].Wind<=0,TEXT("first in tie wins"));
            auto& A=F.Bots[0];A.Stun=2;A.Dash=A.Wind=0;
            F.Bots.Swap(0,1);
        }
        if(Cross(.29f))Check(F.Bots[0].RearTell&&F.Bots[0].Wind>0&&F.Bots[1].Wind<=0,
            TEXT("cancelled turn freed immediately across array reorder"));
        if(T>.97f){
            Check(F.SinceHit<.40f&&F.Bots[0].Pattern==1,TEXT("ignored threat still hits"));
            Begin(6);Add(1,870,0,20);Add(1,830,76,20);
            F.Evade=1.25f;
        }
    }else if(S.Stage==6){
        Tap(.05f,EKeys::Gamepad_FaceButton_Right);
        if(Cross(.18f)){
            Check(F.DashCD>0&&F.Evade>1.f&&F.Evade<1.14f,TEXT("B preserves remaining Last Stand grace without stacking"));
            F.SinceHit=4;F.TakeHit(10000,true);
            Check(!F.Dead&&F.HP==F.P->MaxHP(),TEXT("grace protects the whole dash"));
        }
        if(T>1.33f){
            Check(F.Evade<=0&&F.DashCD>0,TEXT("dash cannot extend Last Stand"));
            Check(!Gallery||S.Views==4,TEXT("four distinct capture requests"));
            End();return;
        }
    }
    Axis(EKeys::Gamepad_LeftX,Move);
    Axis(EKeys::Gamepad_RightX,Turn);
    if(F.TrialFail)End();
}
#endif
