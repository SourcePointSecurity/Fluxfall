#include "ArsenalBook.h"
#include "Field.h"
#if !UE_BUILD_SHIPPING && defined(FLUX_ARCHIPELAGO_CATALOG)
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Offscreen-only. Use the same transient loan, player controller events,
// live aim, receiver, hit accounting and reload choreography as a range visit.
void FluxArchipelagoTrial(AField& F,float Before)
{
    struct FTrial
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Parked;
        int Family=0,Checks=0,Views=0,StartAmmo=0,Shots=0,Techniques=0,Triggers=0;
        int FirstDrops=0,FirstXP=0,FirstOwned=0;
        bool Began=false,Closed=false,Stroke=false,Triggered=false,Connected=false;
        bool Magazine=false,Seated=false,Pressure=false,Switched=false;
        float Start=0;
    };
    static FTrial S;
    if(S.Owner.Get()!=&F||Before<=0.f){S=FTrial{};S.Owner=&F;}
    if(S.Closed)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const float Time=F.Clock;
    const int M=Archipelago::Fulmar+S.Family;
    const int Id=Archipelago::First+S.Family*Archipelago::Variants+4;
    auto& Attack=F.Afterstorm;
    auto& Rig=F.AfterstormView;
    auto Check=[&](bool OK,const TCHAR* Why){
        ++S.Checks;
        if(OK||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Archipelago failure %s model=%d time=%.3f shots=%d contacts=%d techniques=%d passes=%d units=%d bank=%d ammo=%d"),
            Why,M,Time-S.Start,Attack.Shots,Attack.Contacts,Attack.Tech,Attack.Passes,Attack.Reef.Units,Attack.Reef.SteamLeft,F.Ammo);
    };
    auto Finish=[&](){
        S.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("Archipelago complete %s models=%d views=%d shots=%d techniques=%d checks=%d"),
               F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Family,S.Views,S.Shots,S.Techniques,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    Check(F.Test&&F.TrialMode&&PC&&F.P&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Time<53.f,
          TEXT("offscreen test world required"));
    if(F.TrialFail){Finish();return;}
    if(Time<.24f)return;
    if(!F.Proof.Active){
        Check(!S.Parked.IsValid()&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision(),
              TEXT("clean disposable start"));
        if(F.TrialFail){Finish();return;}
        S.Parked=F.P.Get();
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=2;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
        Check(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.P->Bench.Loan&&
              F.P->GunCount()==Arsenal::End&&F.P->Owned.Num()==Arsenal::End,
              TEXT("full practice collection"));
        if(F.TrialFail){Finish();return;}
        S.FirstOwned=F.P->Owned.Num();
        S.FirstDrops=F.P->Findings.Count;
        F.P->PrismMask=255;F.P->PrismRepair();
    }
    if(S.Family>=Archipelago::Models){
        if(FScreenshotRequest::IsScreenshotRequested())return;
        F.P->Equip(0);F.Equip();
        Check(!Rig.Active()&&!Attack.Anchor.IsValid()&&!Attack.Reef.Primed&&Attack.Reef.SteamLeft==0,
              TEXT("switch releases action and heat"));
        Check(S.Views==24&&S.Shots>0&&S.Techniques>=6&&F.P->Findings.Count==S.FirstDrops&&
              F.P->Owned.Num()==S.FirstOwned&&!F.P->SaveRevision()&&S.Parked.Get()==F.Story.Get()&&
              F.Story&&!F.Story->SaveRevision(),TEXT("six complete loadouts, isolated practice"));
        Finish();return;
    }
    auto& P=*F.P;
    const bool Rail=M==Archipelago::Polestar||M==Archipelago::Shearwater;
    const bool Split=M==Archipelago::Cutwater;
    const bool Vent=M==Archipelago::Helmsman;
    const bool Change=M==Archipelago::Catspaw;
    if(!S.Began){
        Check(P.Gun(Id).Model==M&&P.Owned.Contains(Id)&&P.GunLevel(Id)==3,TEXT("mastery loan and weapon ID"));
        P.Skins[Id]=S.Family%2?S.Family+1:0;
        int64 Fit=0;
        Fit=BenchRules::Set(Fit,BenchRules::ThrowLever,S.Family+1);
        Fit=BenchRules::Set(Fit,BenchRules::Reticle,S.Family+1);
        Fit=BenchRules::Set(Fit,BenchRules::Tint,7-S.Family);
        Fit=BenchRules::Set(Fit,BenchRules::Charm,S.Family+1);
        Check(P.Bench.Fit(P,Id,Fit)&&P.Bench.Record(P,Id,2,Fit)&&P.Bench.Get(Id)==Fit,
              TEXT("functional hardware, reticle, tint and charm"));
        if(S.Family%2)Check(P.PrismFit(Id,Prism::Pair(1+S.Family%4,5+S.Family%4)),TEXT("compatible optic"));
        Check(P.Equip(Id),TEXT("select gun"));
        if(F.TrialFail){Finish();return;}
        F.Proof.Setup.Lane=Rail?2:3;
        F.Proof.Setup.Distance=Split?0:1;
        F.Proof.Restart(F);F.Equip();F.FillMag();
        F.Swap=F.Aim=F.Reload=F.Fire=F.Cast=F.Kick=F.Rebound=F.ToastTime=0;
        F.BlockTrigger=false;F.Cursor=P.Owned.IndexOfByKey(Id);
        S.FirstXP=P.GunXP[Id];S.StartAmmo=F.Ammo;
        S.Start=Time;S.Began=true;S.Triggers=0;
        S.Stroke=S.Triggered=S.Connected=S.Magazine=S.Seated=S.Pressure=S.Switched=false;
        Check(F.Bots.Num()==3&&Rig.Active()&&Rig.Model==M&&Rig.Drive.IsValid()&&
              Attack.Gun==Id&&!Attack.Anchor.IsValid()&&!Attack.Reef.Primed&&
              !Attack.Reef.SteamLeft&&P.Bench.Pattern(Id,2)==Fit,TEXT("live receiver assembly"));
        if(F.TrialFail){Finish();return;}
    }
    const float T=Time-S.Start;
    auto Due=[&](float At){return Before-S.Start<At&&T>=At;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Time-Before,1,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](FKey Key,float At){
        if(Due(At)||Due(At+.09f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Snap=[&](const TCHAR* Moment){
        ++S.Views;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("separate capture"));
        const auto File=FString::Printf(TEXT("Archipelago%02d%s.png"),M,Moment);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    // The sidearm must switch live actors. The rail lane puts three different
    // plates in a single ray. Re-center the target, never synthesize a contact.
    const int Target=Change&&T>.977f?2:1;
    if(F.Bots.IsValidIndex(Target)){
        const auto Mark=F.Bots[Target].At(121.f)-F.Eye->GetComponentLocation();
        PC->SetControlRotation(Mark.Rotation());
    }
    const bool Early=(Change||Split||M==Archipelago::Shearwater)&&T>.39f&&T<.62f;
    const bool Main=Vent?((T>.402f&&T<1.481f)||(T>1.931f&&T<3.015f)):T>1.694f&&T<2.989f;
    Axis(EKeys::Gamepad_LeftTriggerAxis,T>.772f&&T<3.112f);
    Axis(EKeys::Gamepad_RightTriggerAxis,Early||Main);
    Tap(EKeys::Gamepad_LeftThumbstick,1.187f);Tap(EKeys::Gamepad_FaceButton_Left,3.37f);
    if(Due(.295f)){
        Check(Rig.Lamps[0].IsValid()&&F.Hands.DebugState(F).Valid&&!Rig.Tip(F).ContainsNaN(),TEXT("emitter, grip and muzzle"));
        for(int I=0;I<6;++I){
            const auto* Part=F.VectorParts[I].Get();
            Check(Part&&Part->GetNumSections()>0&&Part->GetAttachParent()==F.Weapon.Get(),TEXT("assembled part"));
        }
        Snap(TEXT("Receiver"));
    }
    if(Due(1.552f)){
        Check(F.Aim>.98f&&F.Optic.Ring.High&&F.Sights.Ready(),TEXT("sight and zoom"));
        if(Change)Check(Attack.Reef.Primed&&Attack.Anchor.IsValid(),TEXT("live actor marker"));
        if(Split)Check(Attack.Reef.Change(Id,F.Aim),TEXT("fan to slug"));
        if(M==Archipelago::Polestar)Check(Attack.Reef.Primed&&Attack.Shots==0,TEXT("charge on trigger rest"));
        Snap(TEXT("Sight"));
    }
    if(T>.34f&&T<3.286f){
        const auto Hand=F.Hands.DebugState(F);
        if(Hand.TriggerYaw<-1.f&&FMath::Abs(F.VectorParts[3]->GetRelativeRotation().Pitch-1.2*Hand.TriggerYaw)<.08)
            S.Triggered=true;
        if(Rig.Drive.IsValid()&&Rig.Drive->GetRelativeLocation().X<-.07)S.Stroke=true;
        if(Vent&&Attack.Reef.SteamLeft>0)S.Pressure=true;
        if(Change&&F.Bots.IsValidIndex(2)&&Attack.Anchor.Get()==F.Bots[2].Actor)S.Switched=true;
        if(!S.Connected&&Attack.Tech>0&&T>1.76f){S.Connected=true;Snap(TEXT("Technique"));}
    }
    if(Due(3.235f)){
        Check(Attack.Shots>0&&F.Ammo==S.StartAmmo-Attack.Shots&&Attack.Contacts>0&&Attack.Tech>0&&
              F.Proof.Current.Shots==Attack.Shots&&F.Proof.Current.Hits>0&&
              F.Proof.Current.Hits<=Attack.Shots&&F.Proof.Current.Damage>0,TEXT("one round per pull, live technique and contact log"));
        if(Rail)Check(Attack.Passes>=2,TEXT("three distinct contacts downrange"));
        if(Change)Check(S.Switched,TEXT("transferred to side plate"));
        if(Vent)Check(S.Pressure,TEXT("lift trigger to vent"));
        S.Triggers=Attack.Shots;
    }
    if(F.Reload>0){
        const float R=1.f-F.Reload/P.ReloadTime();
        if(R>.427f&&!S.Magazine){
            S.Magazine=true;Snap(TEXT("Reload"));
            Check(!Attack.Anchor.IsValid()&&!Attack.Reef.Primed&&Attack.Reef.SteamLeft==0,TEXT("reload releases transient state"));
        }
        if(R>.66f&&!S.Seated){
            Check(F.Hands.DebugState(F).ContactError<.01,TEXT("hand seated on magazine"));
            S.Seated=true;
        }
    }else if(T>3.77f){
        Check(S.Magazine&&S.Seated&&S.Stroke&&S.Triggered&&S.Connected&&F.Ammo==P.Magazine()&&S.Triggers==Attack.Shots,
              TEXT("trigger travel, slide, full reload and no phantom shots"));
        Check(P.GunXP[Id]==S.FirstXP&&P.Findings.Count==S.FirstDrops&&!P.SaveRevision(),TEXT("no range progression"));
        UE_LOG(LogTemp,Display,TEXT("Archipelago range model=%d id=%d shots=%d contacts=%d techniques=%d passes=%d"),
            M,Id,Attack.Shots,Attack.Contacts,Attack.Tech,Attack.Passes);
        S.Shots+=Attack.Shots;S.Techniques+=Attack.Tech;
        ++S.Family;S.Began=false;
    }
}
#endif
