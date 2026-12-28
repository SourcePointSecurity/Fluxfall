#include "Field.h"
#include "FieldOrders.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace OrderTrial
{
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Wall;
        float SavedTime=0,SavedAge=0;
        FVector SavedPosition=FVector::ZeroVector;
        int32 Kills=0,Casts=0,Views=0;
        bool Done=false;
    };
}
#endif

// -FluxTrial -FluxLongreach [-FluxShots -RenderOffscreen]. Only the staged,
// synthetic actors below use known positions. The live encounter drives every
// tell, attack, retreat, visibility test, animation and controller action.
void FluxLongreachTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace FieldOrders;
    static OrderTrial::FRun Run;
    if(Previous<=0||Run.Owner.Get()!=&F){Run=OrderTrial::FRun{};Run.Owner=&F;}
    if(Run.Done)return;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Solo=FParse::Param(FCommandLine::Get(),TEXT("SoloOrders"));
    auto RemoveWall=[&](){
        if(AActor* Wall=Run.Wall.Get())Wall->Destroy();
        Run.Wall.Reset();
    };
    auto Stop=[&](bool OK){
        RemoveWall();Run.Done=true;
        F.TrialFail|=!OK;
        if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Longreach complete FAIL t=%.3f"),F.Clock);}
        else{UE_LOG(LogTemp,Display,TEXT("Longreach complete PASS views=%d solo=%d"),Run.Views,Solo?1:0);}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||F.Practice||F.Proof.Active||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxLongreach"))||
       (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){
        Stop(false);return;
    }
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC){Stop(false);return;}
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const float T=F.Clock;
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto Press=[&](float When,FKey Key){
        if(At(When)||At(When+.075f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,bool On){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool OK,const TCHAR* Label){
        if(OK){UE_LOG(LogTemp,Display,TEXT("Longreach OK %s"),Label);}
        else{
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Longreach FAILED %s at %.3f calls=%d phase=%d count=%d launches=%d"),Label,
              T,F.Orders.Calls,int32(F.Orders.State.Phase),F.Orders.State.Count,F.Orders.Starts);
        }
    };
    auto Shot=[&](const TCHAR* Name){
        if(!Shots)return;
        if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("previous screenshot completed"));return;}
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++Run.Views;
    };
    auto& O=F.Orders;
    auto Stage=[&](int32 Wave,bool Screen){
        RemoveWall();
        F.P->Wave=Wave;F.P->CacheWave=0;F.P->Equip(0);
        F.Sector();F.Ready=true;F.Anomaly=0;F.ToastTime=0;F.BossPending=false;
        F.Spawn=100;F.SinceHit=6;F.Evade=45;F.HP=F.P->MaxHP();
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        F.AddBot(1);F.AddBot(Screen?2:1);F.AddBot(Screen?4:9);
        F.Left=9;
        for(int32 I=0;I<F.Bots.Num();++I){
            auto& B=F.Bots[I];
            B.Flash=B.Attack=B.Wind=B.Stun=B.Dash=0;B.HP=B.Max=100000;
            B.Pos=B.Prev=F.Nav.OnFloor(FVector(I==0?985:I==1?1330:1470,I==0?0:I==1?183:-205,0));
            B.Actor->SetActorLocation(B.At(85));
        }
        PC->SetControlRotation(FRotator(-3.8f,0,0));
        Run.Kills=F.P->Kills;Run.Casts=F.Magic.Casts[0];
        // Shorten only the wait for the first recruitment scan. The warning,
        // pressure, attack windows and cooldown intervals use campaign rules.
        O.State.Probe=0;
    };
    if(At(.14f))Stage(10,false);
    if(Solo){
        if(At(1.1f)){Check(!O.Enabled&&!O.Calls&&!O.Moves,TEXT("SoloOrders retains stock encounters"));Stop(!F.TrialFail);}
        return;
    }
    if(F.TrialFail||T>25){Stop(false);return;}
    if(At(.48f)){
        Check(O.Enabled&&O.State.Calling()&&O.State.Play==EPlay::Crossfire&&O.State.Count==3&&
              F.Bots.Num()==3&&O.Slot(F.Bots[0])==0&&F.Left==9&&F.Spawn>100,
              TEXT("campaign forms three existing agents and delays reinforcements"));
    }
    if(At(.95f)){
        Check(!O.Starts&&O.Moves>0,TEXT("group fans out before attacks"));
        Shot(TEXT("OrderCrossfire"));
    }
    Press(1.14f,EKeys::Gamepad_Special_Right);
    if(At(1.36f)){
        Check(F.Menu&&O.State.Calling()&&F.Bots.Num()==3,TEXT("armory interrupts call safely"));
        if(F.Bots.Num()<3)return;
        Run.SavedTime=O.State.Time;Run.SavedAge=F.Age;Run.SavedPosition=F.Bots[1].Pos;
    }
    if(At(1.68f))Check(F.Menu&&O.State.Time==Run.SavedTime&&F.Age==Run.SavedAge&&
        F.Bots.Num()==3&&F.Bots[1].Pos.Equals(Run.SavedPosition,.01),TEXT("menu freezes order, actors and attack clocks"));
    Press(1.76f,EKeys::Gamepad_FaceButton_Right);
    if(At(1.99f)){
        Check(!F.Menu&&F.Bots.Num()==3,TEXT("return to live order"));
        if(F.Bots.IsEmpty())return;
        F.Bots[0].HP=1;F.Magic.Mana=12;
        PC->SetControlRotation((F.Bots[0].At(110)-F.Eye->GetComponentLocation()).Rotation());
    }
    Axis(EKeys::Gamepad_RightTriggerAxis,T>2.13f&&T<2.21f);
    Axis(EKeys::Gamepad_LeftTriggerAxis,T>6.10f&&T<6.64f);
    if(At(2.51f)){
        Check(O.State.Result==EResult::Leader&&O.Breaks==1&&O.Award==18&&F.Magic.Mana>=30&&
              F.P->Kills==Run.Kills+1&&F.Bots.Num()==2&&F.Left==9,TEXT("controller kill pays once with unchanged kill count"));
        Check(F.Bots.Num()==2&&O.Slot(F.Bots[0])>0&&F.Bots[0].Attack>0&&F.Bots[0].Stun<=0,
              TEXT("retreat tracks swapped actor without fake stun"));
        Shot(TEXT("OrderRout"));
    }
    if(At(3.99f)){
        Check(!O.State.Assigned()&&O.Breaks==1,TEXT("formation released on schedule"));
        Stage(10,true);
    }
    if(At(5.65f)){
        Check(O.State.Play==EPlay::Screen&&O.Moves>0&&!O.Starts,TEXT("front agents screen a live shooter"));
        Shot(TEXT("OrderScreen"));
    }
    Press(6.34f,EKeys::Gamepad_LeftShoulder);
    if(At(6.75f)){
        Check(F.Magic.Casts[0]==Run.Casts+1&&O.State.Result==EResult::Shock&&O.Breaks==1&&O.Award>0&&
              F.P->Kills==Run.Kills&&F.Bots.Num()==3,TEXT("LT plus LB interrupts the officer without a kill"));
        Shot(TEXT("OrderShock"));
    }
    if(At(8.16f))Stage(10,false);
    // Open a real obstruction after a locked windup, before the first release.
    if(T>11.49f&&T<12.13f&&!Run.Wall.IsValid()&&O.Starts==1&&F.Bots.Num()==3&&F.Bots[0].OrderWind){
        auto* Stand=F.GetWorld()->SpawnActor<AActor>();
        if(!Stand){Stop(false);return;}
        auto* Box=NewObject<UBoxComponent>(Stand);
        Stand->SetRootComponent(Box);
        Box->SetBoxExtent(FVector(12,640,223));Box->SetWorldLocation(FVector(435,0,194));
        Box->SetCanEverAffectNavigation(false);Box->SetGenerateOverlapEvents(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->RegisterComponent();Run.Wall=Stand;
    }
    if(At(12.35f))Check(Run.Wall.IsValid()&&O.Denied==1&&F.Bolts.IsEmpty()&&!O.Breaks,
        TEXT("moving obstruction vetoes a committed shot"));
    if(At(12.84f)){
        Check(O.State.Result==EResult::Hidden&&O.Breaks==1&&!O.Award&&F.P->Kills==Run.Kills,
              TEXT("sustained cover breaks command without exceeding full mana"));
        RemoveWall();
    }
    if(At(13.51f))Stage(9,false);
    if(At(14.55f)){
        Check(O.State.Play==EPlay::Relay&&O.State.Calling()&&O.Moves>0,TEXT("profile and sector select cover relay"));
        Shot(TEXT("OrderRelay"));
    }
    if(At(17.31f)){
        Check(O.State.Phase==EPhase::Move&&O.Starts<=1,TEXT("relay takes one turn at a time"));
        Shot(TEXT("OrderContact"));
    }
    if(At(19.36f))Check(O.Starts>=1&&O.Starts<=3&&!O.Denied&&F.Bots.Num()==3&&
        F.Bots[0].Pattern>0&&F.P->Kills==Run.Kills,TEXT("formation attacks via ordinary sight and pressure arbitration"));
    if(At(20.06f)){
        Stage(4,false);
        Check(!O.Enabled&&!O.State.Assigned()&&!O.Breaks,TEXT("novice sectors reset and exclude squads"));
    }
    if(T>=20.49f&&(!Shots||!FScreenshotRequest::IsScreenshotRequested())){
        Check(!O.Calls&&(!Shots||Run.Views==6),TEXT("complete visual and starter checks"));
        Stop(!F.TrialFail);
    }
#endif
}
