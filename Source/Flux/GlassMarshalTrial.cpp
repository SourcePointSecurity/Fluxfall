#include "GlassMarshal.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "StormWarden.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGlassMarshal,"Flux.Arena.GlassMarshal",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGlassMarshal::RunTest(const FString&)
{
    using namespace GlassMarshal;
    using namespace ConvoyGiants;
    for(int Sector=1;Sector<=4096;++Sector){
        if(Survey(0,Sector)||Survey(2,Sector)||Survey(1,Sector)!=(Sector%4==3))
            return TestTrue(TEXT("One Expedition room per Keep"),false);
        if(!Survey(1,Sector))continue;
        if(Appointment(1,Sector)>=0||!Seat(4,4,FluxSiege::Squad(Sector,4)))
            return TestTrue(TEXT("Leave the convoys alone"),false);
        for(int Lane:{1,2})for(int Mask=0;Mask<4;++Mask){
            FVisit V;
            V.Sector=Sector;V.Mode=1;V.Kind=EKind::Marshal;V.Lane=Lane;V.Mask=Mask;
            if(V.Improved()!=(Mask==3)||V.Claim(Sector,1,true,true))return TestTrue(TEXT("Requires completed fight"),false);
            V.Down=true;
            if(V.Claim(Sector,1,false,true)||V.Claim(Sector,2,true,true)||V.Claim(Sector+4,1,true,true))
                return TestTrue(TEXT("Visit stamp"),false);
            FVisit Trial=V;
            if(Trial.Claim(Sector,1,true,false)||Trial.Claim(Sector,1,true,true)||
               !V.Claim(Sector,1,true,true)||V.Claim(Sector,1,true,true))
                return TestTrue(TEXT("No replay payout"),false);
            const int Grant=Lane==1?(Mask==3?27:18):(Mask==3?52:34);
            const int XP=Lane==1?(Mask==3?155:95):(Mask==3?245:160);
            if(V.Grant()!=Grant||V.Study()!=XP)return TestTrue(TEXT("Contract counters"),false);
        }
    }
    TestTrue(TEXT("Alignment includes the rim"),Aligned(114.*114.,-42.)&&
             !Aligned(115.*115.,0.)&&!Aligned(0.,43.));
    for(int Lane:{1,2}){
        FSurvey S;
        S.Begin(Lane,0);
        TestTrue(TEXT("Signed first program"),S.Floor()==(Lane==1)&&S.Lens()==(Lane==2));
        S.Begin(Lane,1);
        TestTrue(TEXT("Alternating program"),S.Floor()==(Lane==2)&&S.Lens()==(Lane==1));
        S.Begin(Lane,2);
        TestTrue(TEXT("Lens shut until second mark"),!S.Impact(.09f,true,true)&&!S.Ready(.60f)&&S.Ready(.85f));
        TestTrue(TEXT("One folded mark"),S.Capture(true,true)&&!S.Capture(true,true)&&S.Credit()==1);
        auto Partial=S;
        TestTrue(TEXT("Priming speeds the cut"),!Partial.Impact(.030f,false,false)&&S.Impact(.030f,false,true)&&
                 !S.Impact(.030f,true,true)&&S.Credit()==3);
        TestTrue(TEXT("All builds can interrupt"),Partial.Impact(.017f,false,false));
        S.Begin(Lane,2);
        TestTrue(TEXT("Occlusion"),!S.Capture(false,true)&&!S.Folded&&S.Credit()==0);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxGlassMarshalTrial(AField& F,float Previous)
{
    using namespace GlassMarshal;
    using ConvoyGiants::EKind;
    struct FTest
    {
        TWeakObjectPtr<AField> Owner;
        int Lane=1,Phase=0,Stage=0,Views=0,Folds=0,Cuts=0,Split=0,Ammo=0,Boss=0;
        float Start=0;
        FVector Rest=FVector::ZeroVector;
        bool Done=false;
    };
    static FTest T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTest{};T.Owner=&F;}
    if(T.Done)return;
    auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("GlassMarshal complete FAIL lane=%d stage=%d phase=%d step=%s clock=%.2f"),
               T.Lane,T.Stage,T.Phase,Why,F.Clock);
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    if(!F.Test||!F.TrialMode||!PC||!P||F.Automation||F.Practice||F.Proof.Active||
       P->GetOuter()!=GetTransientPackage()||!F.GetWorld()||F.Clock>90.f||F.TrialFail||F.SaveFail||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile"));return;}
    auto Shot=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto File=FString::Printf(TEXT("Marshal_%d_%d_%s.png"),T.Lane,T.Stage,Name);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        }
        ++T.Views;
    };
    auto Next=[&](int Phase){T.Phase=Phase;T.Start=F.Clock;};
    auto Axis=[&](float Forward,float Trigger){
        for(const FKey& Key:{EKeys::Gamepad_LeftY,EKeys::Gamepad_RightTriggerAxis}){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                         Key,Key==EKeys::Gamepad_LeftY?Forward:Trigger,F.Clock-Previous,1,FPlatformTime::Cycles64()));
        }
    };
    const bool Discovery=T.Lane==1;
    if(T.Phase==0){
        if(T.Lane>2){
            if(T.Views!=8||T.Cuts!=3||T.Folds!=3||T.Split!=1){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("GlassMarshal complete PASS contracts=2 stages=6 parts=36 samples=12 views=8 folds=3 cuts=3 split=1 replayPay=0"));
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->JourneyId=1;P->Wave=3;P->PetSlot=0;P->CampaignSeed=F.Seed=757;
        P->CacheWave=P->TrekPaid=0;P->TrekSeals=3;P->TrekLane=T.Lane;P->TrekHall=1;P->TrekGun=Discovery?1:0;
        P->Equipped=0;P->Owned={0,1};
        F.Ready=true;F.Wait=0;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();
        if(!F.Opening.Siege.Enabled||!F.BossPending||F.Trek.Pending||F.HasBoss||!Driftbound::Signed(*P)){
            Fail(TEXT("use -FluxTrial -FluxSiege"));return;
        }
        T.Boss=F.BossType;
        F.Opening.Active=false;F.Anomaly=0;F.Spawn=999;F.Evade=20;
        F.Nav.Update(FVector::ZeroVector);
        for(auto& C:F.Bots){StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();}
        F.Bots.Reset();
        auto& Siege=F.Opening.Siege;
        Siege.Round=4;
        Siege.Count=F.Left=FluxSiege::Squad(P->Wave,4);
        int Keep=INDEX_NONE;
        for(int I=0;I<Siege.Count;++I){
            F.AddBot();
            if(F.Left!=Siege.Count-I-1||F.Bots.Num()!=I+1){Fail(TEXT("spawn accounting"));return;}
            auto& C=F.Bots.Last();
            if(C.Giant){
                if(Keep!=INDEX_NONE||C.Boss()||C.Giant->Drive.Kind!=EKind::Marshal||C.Variant||C.Shell||
                   C.Patrol.Kind||C.Caravan.Kind||C.Court.Kind||C.Chorus||C.Pursuit.Kind||C.Pack.Natural||
                   !Seat(4,I,Siege.Count)){Fail(TEXT("wrong appointment"));return;}
                Keep=I;
            }
            if(Keep!=INDEX_NONE&&I>=Keep+4)break;
        }
        if(Keep==INDEX_NONE||F.Opening.Giants.Lane!=T.Lane||F.Opening.Giants.SignedGun!=P->TrekGun){
            Fail(TEXT("missing contract"));return;
        }
        for(int I=0;I<F.Bots.Num();++I)if(I!=Keep){
            auto& C=F.Bots[I];StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();
        }
        F.Bots.Swap(0,Keep);F.Bots.SetNum(1);F.Left=18;
        auto& B=F.Bots[0];
        for(int J=0;J<Parts+Plates;++J){
            const auto* M=B.Giant->Part[J].Get();
            if(!M||!M->GetNumSections()||!M->IsRegistered()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision){
                Fail(TEXT("mesh component"));return;
            }
        }
        if(Wildhunt::SampleCount(B)!=Samples||!Sample(B,3).Critical){Fail(TEXT("lit target"));return;}
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(935,0,0));B.Door={};
        B.Attack=.19f;B.Stun=B.Wind=B.Strike=B.Flash=0;B.HP=B.Max;
        F.Anim(B,0.f,0.f);
        T.Rest=B.Actor->GetActorTransform().InverseTransformPosition(Wildhunt::Aim(B));
        F.SinceHit=10.f;F.Swap=F.Reload=F.Fire=F.Kick=0;F.SavePending=false;P->PetSlot=0;
        PC->SetControlRotation(FRotator(-3,0,0));T.Stage=0;
        Next(1);return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Giant||!F.BossPending||T.Boss!=F.BossType||F.Left!=18||
       F.Pursuers.Active()||F.Pursuers.Warning()){
        UE_LOG(LogTemp,Display,TEXT("Marshal count=%d left=%d boss=%d expected=%d pending=%d pursuit=%d"),
            F.Bots.Num(),F.Left,F.BossType,T.Boss,int(F.BossPending),F.Pursuers.State);
        Fail(TEXT("actor or Warden lost"));return;
    }
    auto& B=F.Bots[0];auto& R=*B.Giant;auto& D=R.Drive;auto& S=R.Survey;
    const auto Aim=Wildhunt::Aim(B);
    const float Time=F.Clock-T.Start;
    F.Evade=20;F.Spawn=999;P->PetSlot=0;
    if(Time>8.f){Fail(TEXT("timeout"));return;}
    if(T.Phase==1){
        if(!D.Live||B.Wind>B.WindMax-.33f)return;
        const auto Local=B.Actor->GetActorTransform().InverseTransformPosition(Aim);
        if(D.WindPhase!=T.Stage||S.Program!=Program(T.Lane,T.Stage,T.Stage)||
           (T.Stage==0&&FVector::Dist(Local,T.Rest)<8)||B.WindMax<Warning(S.Program,T.Stage)||
           S.Floor()!=R.Lanes[0].Present){Fail(TEXT("wind and moving critical"));return;}
        if(S.Floor()){
            if(S.Locks!=1||S.ShutterOpen()){Fail(TEXT("premature mark"));return;}
            if(T.Stage!=2)Shot(TEXT("First"));
            Next(2);
        }else{
            T.Ammo=F.Ammo;F.ConfirmCrit=0;Shot(TEXT("Lens"));Next(3);
        }
        return;
    }
    if(T.Phase==2){
        const bool Walk=T.Stage==2&&Discovery;
        if(S.Locks<2){
            if(S.Phase==1)PC->SetControlRotation(FRotator(-45,0,0));
            if(Walk)Axis(1,0);
            return;
        }
        Axis(0,0);F.GetCharacterMovement()->StopMovementImmediately();
        if(!D.Live||S.Folded==Walk||S.Folded!=R.Lanes[2].Present||
           R.Lanes[0].Present!=Walk||R.Lanes[1].Present!=Walk||!D.Mask){
            UE_LOG(LogTemp,Display,TEXT("Marshal fold=%d walk=%d marks=%d%d%d dist=%.2f credit=%d"),
                int(S.Folded),int(Walk),int(R.Lanes[0].Present),int(R.Lanes[1].Present),int(R.Lanes[2].Present),
                FVector::Dist2D(R.Lanes[0].Floor,R.Lanes[1].Floor),D.Mask);
            Fail(TEXT("paired survey"));return;
        }
        if(S.Folded)++T.Folds;else ++T.Split;
        Shot(Walk?TEXT("Split"):TEXT("Fold"));
        if(S.ShutterOpen()&&!Walk){T.Ammo=F.Ammo;F.ConfirmCrit=0;Next(3);}
        else Next(4);
        return;
    }
    if(T.Phase==3){
        PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
        F.Aim=1;
        if(Time<.10f)return;
        if(!S.Cut&&Time<.64f){Axis(0,1);return;}
        Axis(0,0);F.Aim=0;
        if(!S.Cut||F.ConfirmCrit<=0||F.Ammo>=T.Ammo||!(D.Mask&CutCredit)||D.Live!=S.Floor()||
           (!D.Live&&(B.Wind>0||D.Exposed<=0||B.WarningVoice.IsValid()))){
            UE_LOG(LogTemp,Display,TEXT("Marshal critical crit=%.2f ammo=%d initial=%d cut=%d mask=%d zones=%d wind=%.2f exposed=%.2f"),
                F.ConfirmCrit,F.Ammo,T.Ammo,int(S.Cut),D.Mask,R.Zones,B.Wind,D.Exposed);
            Fail(TEXT("trigger and lens"));return;
        }
        ++T.Cuts;Next(4);return;
    }
    if(T.Phase==4){
        Axis(0,0);
        if(D.Live||Time<.25f)return;
        const bool Free=T.Stage==2&&Discovery;
        const int Zones=T.Stage==0?(Discovery?1:0):T.Stage==1?1:Discovery?3:2;
        if(R.Zones!=Zones||S.Volleys!=int(Free)||S.Shots!=(Free?3:0)||(D.Exposed>0)==Free||
           D.Mask!=F.Opening.Giants.Mask||(T.Stage>0&&D.Mask!=3)){
            UE_LOG(LogTemp,Display,TEXT("Marshal zones=%d expected=%d volleys=%d shots=%d exposed=%.2f credit=%d"),
               R.Zones,Zones,S.Volleys,S.Shots,D.Exposed,D.Mask);
            Fail(TEXT("release pattern"));return;
        }
        for(int I=0;I<Plates;++I)if(R.Part[Parts+I]->IsVisible()){Fail(TEXT("lingering mark"));return;}
        if(!Free){
            const float Before=B.HP;
            F.Damage(0,10.f);
            if(!FMath::IsNearlyEqual(Before-B.HP,10.f*Increased,.1f)){Fail(TEXT("open damage"));return;}
        }
        Next(5);return;
    }
    if(T.Phase==5){
        if(Time<.35f)return;
        if(T.Stage<2){
            ++T.Stage;
            const float HP=T.Stage==1?.56f:.26f;
            B.HP=B.Max*HP;B.Stun=B.Disrupt=B.Attack=B.Wind=B.WindMax=0;B.Door={};
            B.Pos=B.Prev=F.Nav.OnFloor(FVector(935,0,0));
            D.Advance(3.f,HP);F.Anim(B,0.f,0.f);
            PC->SetControlRotation(FRotator(-3,0,0));F.Fire=F.Kick=0;
            ConvoyGiants::Begin(F,B);Next(1);return;
        }
        F.Damage(0,1.e8f,true);
        auto& V=F.Opening.Giants;
        if(!V.Down||!V.Improved()||V.Mask!=3||!F.BossPending||!F.Bots.IsEmpty()){Fail(TEXT("Warden latch"));return;}
        ConvoyGiants::Payout(F);
        if(V.Settled){Fail(TEXT("early settlement"));return;}
        F.Left=0;F.Clear=true;F.BossPending=false;F.Opening.Siege.Round=F.Opening.Siege.Total;
        ConvoyGiants::Payout(F);ConvoyGiants::Payout(F);
        if(!V.Settled||V.Metal||V.XP||V.OtherXP){Fail(TEXT("trial award"));return;}
        F.Clear=false;F.BossPending=true;F.Left=18;F.Spawn=999;
        ++T.Lane;Next(0);return;
    }
}
#endif
