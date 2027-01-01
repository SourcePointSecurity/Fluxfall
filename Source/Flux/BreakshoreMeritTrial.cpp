#include "BreakshorePosts.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxStationGoals,"Flux.Breakshore.StationGoals",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxStationGoals::RunTest(const FString&)
{
    namespace B=BreakshorePosts;
    for(int Wave=1;Wave<=450;++Wave){
        Tempest::FDraft D;
        D.SelectedTier=Wave%5+1;
        D.Sparks=Wave%3==0?Tempest::SparkLimit-1:0;
        Tempest::Begin(D,{300,Wave,false});
        B::FMerit G;
        const auto Card=B::ECard(Wave%3);
        if(G.Offer(D,Wave,300,false)||G.Offer(D,Wave,29,true)||!G.Start(Card,D,Wave,300,true))
            return TestTrue(TEXT("A regular veteran attempt only"),false);
        if(G.Hit(false,1.f))return TestTrue(TEXT("No weak point, safe opening or dash"),false);
        G.Dash();
        for(int Hit=0;Hit<G.Required();++Hit)G.Hit(true,2.f);
        if(!G.Banked()||G.Hit(true,2.f)||G.Start(Card,D,Wave,300,true))
            return TestTrue(TEXT("Single goal per district even across surges"),false);
        if(Wave%7==0)D.Suspended=true;
        const int Bounty=Tempest::Clear(D,{300,Wave,false}),Before=D.Sparks;
        auto Credit=[&](int Amount){return Tempest::Grant(D,Amount);};
        G.Settle(D,Wave,Bounty,true,Credit);
        G.Settle(D,Wave,Bounty,true,Credit);
        const int Due=!D.Suspended&&Before<Tempest::SparkLimit?1:0;
        if(D.Sparks!=Before+Due||G.Added!=Due||Tempest::Clear(D,{300,Wave,false}))
            return TestTrue(TEXT("Suspended, capped and repeated receipts"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "ShotCredit.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace BreakshoreMeritLab
{
using namespace BreakshorePosts;
struct FReceiptRun
{
    TWeakObjectPtr<AField> Owner;
    int Case=0,Phase=0,Frame=0,Checks=0,Seat=0,Controls=0,Reports=0,Goals=0,Payouts=0,Caps=0,Forfeits=0,Retries=0;
    int Balance=0,Gun=-1;
    FKey Down;
    float Timer=0.f;
    bool Done=false,Favorite=false;
    void Next(int To){Phase=To;Frame=0;}
    void Advance(){++Case;Next(0);}
};

static bool Snapshot(UFluxSave& P)
{
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(&P,Bytes))return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!Copy||Copy->Wave!=P.Wave||Copy->SaveRevision()||Copy->SwarmPaidWave!=P.SwarmPaidWave)return false;
    const auto Original=P.TempestDraft();
    if(Copy->TempestDraft().Sparks!=Original.Sparks||Copy->TempestDraft().PaidWave!=Original.PaidWave)return false;
    Copy->BeginTempest(false);
    return !Copy->CloseTempest(false)&&Copy->TempestDraft().Sparks==Original.Sparks;
}

static bool Prepare(AField& F,FReceiptRun& T)
{
    const int Mode=T.Case<3?T.Case:0;
    const auto Card=ECard(Mode);
    FOrder Deal;
    int Seed=757;
    for(;Seed<1000;++Seed){
        Deal.Deal(uint32(Seed),1,Mode,0);
        if(Deal.Type[0]==Card||Deal.Type[1]==Card)break;
    }
    if(Seed==1000)return false;
    T.Seat=Deal.Type[0]==Card?0:1;
    F.P=NewObject<UFluxSave>(GetTransientPackage());
    auto& P=*F.P;
    P.ProfileSlot=INDEX_NONE;P.JourneyId=Mode;P.Level=60;P.Wave=1;P.PetSlot=0;
    F.Seed=P.CampaignSeed=Seed;
    if(!P.ApplyTempest(0,Tempest::EAction::Schedule,1,false).Allowed())return false;
    F.Menu=F.Chart=false;F.Ready=true;
    F.Sector();F.Wait=.5f;
    if(F.ChallengeTier!=1||!F.FieldPosts.Pending||F.FieldPosts.Merit.Attempted()||
       F.AfterAction.Room!=1||F.AfterAction.Ready)return false;
    F.Trek.Pending=false;
    for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
    F.Bots.Reset();F.ClearHazards();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
    F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=99;F.Spawn=999;F.Anomaly=0;
    F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Bind=F.Fire=F.Swap=F.Reload=0;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Nav.Update(FVector::ZeroVector);F.FieldPosts.Quiet=true;
    return true;
}

static void Step(AField& F,int Count,bool Aim)
{
    TGuardValue<float> Live(F.Wait,0.f);
    auto* Move=F.GetCharacterMovement();
    Move->SetMovementMode(MOVE_Walking);
    for(int I=0;I<Count;++I)F.FieldPosts.Step(F,1.f/60.f,Aim,false);
    Move->DisableMovement();
}

static bool Place(AField& F,APlayerController& PC,int Seat)
{
    auto& Posts=F.FieldPosts;
    const auto& Site=Posts.Site[Seat];
    const auto Stand=Site.Approach()+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.);
    F.SetActorLocation(Stand,false,nullptr,ETeleportType::TeleportPhysics);
    PC.SetControlRotation((Site.Emblem()-F.Eye->GetComponentLocation()).Rotation());
    F.GetCharacterMovement()->StopMovementImmediately();
    return Posts.Focus(F)==Seat;
}

// The fixture supplies one regular enemy and chooses contact locations. The
// shared trigger bookkeeping, mitigation and resulting HP loss are live.
static bool Actions(AField& F)
{
    TGuardValue<float> Live(F.Wait,0.f);
    auto& P=*F.P;
    auto& Posts=F.FieldPosts;
    auto& G=Posts.Merit;
    F.AddBot(1);
    if(F.Bots.Num()!=1||!G.Active())return false;
    auto& Target=F.Bots[0];
    Target.HP=Target.Max=1000.f;
    const auto S=P.Skills();
    auto Shoot=[&](FFluxShotCredit& Shot,bool Crit,bool Damage){
        const auto Scale=Shot.Multiplier(F,Target,P.Equipped,Crit,1.f,880.f,F.Ammo,S);
        F.Damage(0,Damage?.2f*Scale:0.f,Crit);
    };
    F.SinceHit=.2f;
    FFluxShotCredit Miss;
    Shoot(Miss,false,true);
    if(G.Count||!G.Active())return false;
    F.SinceHit=4;
    G.Dash();
    FFluxShotCredit Ward;
    Shoot(Ward,true,false);
    F.Damage(0,.25f,true);
    if(G.Count||!G.Active())return false;
    for(int I=0;I<G.Required();++I){
        FFluxShotCredit Shot;
        const bool Crit=G.Kind==ECard::Spotter;
        Shoot(Shot,Crit,true);
        Shoot(Shot,Crit,true);
        if(!Shot.MeritUsed||G.Count!=I+1)return false;
    }
    if(!G.Banked()||G.Added||!Posts.Hint(F).Contains(TEXT("CLEAR")))return false;
    F.Damage(0,100000.f,false);
    P.AwardMastery(250);
    return F.Bots.IsEmpty()&&P.Kills>0;
}

static bool Contains(const FSectorReport& R,const TCHAR* Kind,const TCHAR* Text)
{
    return R.Lists[FSectorReport::Summary].ContainsByPredicate([&](const FSectorReport::FLine& L){
        return L.Kind==Kind&&L.Name.Contains(Text);
    });
}
}

// Three staged districts exercise the actual simulation clear. The next
// cases put the wallet exactly at a boundary after normal loot has settled.
// No production code reads a command-line switch for scoring or payment.
void FluxMeritTrial(AField& F,float Previous)
{
    namespace Lab=BreakshoreMeritLab;
    static Lab::FReceiptRun T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Done)return;
    const TCHAR* Command=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    const int N=T.Case;
    auto Require=[&](bool Value,const TCHAR* What){
        ++T.Checks;
        if(Value)return true;
        T.Done=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("MeritTrial FAIL case=%d step=%d frame=%d checks=%d goal=%d hits=%d clear=%d timer=%.3f reading=%d tab=%d row=%d reason=%s"),
            N,T.Phase,T.Frame,T.Checks,int(F.FieldPosts.Merit.State),F.FieldPosts.Merit.Count,
            int(F.Clear),F.Wait,int(F.AfterAction.Reading),F.AfterAction.Tab,F.AfterAction.Row,What);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Require(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&F.P&&PC&&
                F.Eye&&F.GetWorld()&&F.GetCharacterMovement()&&F.Clock<90.f&&!F.SaveFail&&!F.TrialFail&&
                F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&
                FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen")),
                TEXT("isolated trial")))return;
    const bool Shots=FParse::Param(Command,TEXT("FluxShots"));
    if(F.Clock<.4f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(N==7){
        if(!Require(T.Reports==3&&T.Goals==3&&T.Payouts==3&&T.Caps==2&&T.Forfeits==1&&T.Retries==1&&T.Controls==2,
                    TEXT("all scenarios complete")))return;
        T.Done=true;
        UE_LOG(LogTemp,Display,TEXT("MeritTrial complete PASS modes=3 goals=%d reports=%d payouts=%d caps=%d forfeits=%d retries=%d controls=%d writes=0 checks=%d elapsed=%.3f"),
            T.Goals,T.Reports,T.Payouts,T.Caps,T.Forfeits,T.Retries,T.Controls,T.Checks,F.Clock);
        FPlatformMisc::RequestExit(false);return;
    }
    if(!T.Phase){
        if(!Require(Lab::Prepare(F,T),TEXT("fresh veteran district")))return;
        T.Next(1);return;
    }
    if(!Require(F.P->ProfileSlot==INDEX_NONE,TEXT("no profile slot")))return;
    auto& P=*F.P;
    auto& Posts=F.FieldPosts;
    auto& G=Posts.Merit;
    auto& R=F.AfterAction;
    const int Frame=++T.Frame;
    auto Snap=[&](const TCHAR* Label){
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Merit%d%s.png"),N,Label),false,false);
    };
    auto Key=[&](const FKey& Button,bool Down){
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Button,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(T.Down.IsValid()){Key(T.Down,false);T.Down=FKey();}
    auto Pulse=[&](const FKey& Button){Key(Button,true);T.Down=Button;};
    if(T.Phase==1){
        F.Wait=.5f;
        if(Frame<5)return;
        Lab::Step(F,1,false);
        if(!Posts.Live&&Posts.Pending&&Frame<180)return;
        if(!Require(Posts.Live&&Posts.Offer(F)&&int(Posts.Order.Type[T.Seat])==(N<3?N:0)&&
                    Lab::Place(F,*PC,T.Seat),TEXT("live chart offer and sight line")))return;
        F.Menu=F.Chart=N<3;
        if(N<3)Snap(TEXT("Goals"));
        T.Next(2);return;
    }
    if(T.Phase==2){
        F.Wait=.5f;
        F.Menu=F.Chart=false;
        Lab::Step(F,1,false);
        Lab::Step(F,110,true);
        Lab::Step(F,55,false);
        if(!Require(Posts.Decision.State==Lab::EStep::Spent&&G.Active()&&G.Left>12&&
                    Posts.Hint(F).Contains(TEXT("0/")),TEXT("deliberate claim and goal status")))return;
        if(N<3)Snap(TEXT("Prompt"));
        T.Next(3);return;
    }
    if(T.Phase==3){
        if(!Require(Lab::Actions(F),TEXT("positive direct damage, each trigger counts once")))return;
        if(N<3)++T.Goals;
        if(N==2){
            for(int Surge=0;Surge<2;++Surge){
                F.Swarm.Clock.BeginRest();Lab::Step(F,1,false);
                R.Finish(F);
                if(!Require(!R.Ready&&!R.Visible(F)&&G.Banked()&&F.Swarm.Clock.Advance(6.6f),
                            TEXT("no report or payment during resupply")))return;
                F.Nav.Update(F.GetActorLocation());Lab::Step(F,64,false);
                if(!Require(G.Banked()&&!Posts.Offer(F)&&!G.Added&&Posts.Surge==Surge+1,
                            TEXT("surge changes keep a single pending claim")))return;
            }
            F.Swarm.Clock.Finale=true;
        }
        if(N==1&&!Require(P.ApplyTempest(0,Tempest::EAction::Schedule,2,false).Allowed(),
                           TEXT("queue future tier")))return;
        if(N==5){
            if(!Require(P.ApplyTempest(0,Tempest::EAction::LowerNow,0,false).Allowed(),TEXT("lower difficulty")))return;
            F.RetuneChallenge(0);Lab::Step(F,1,false);
            if(!Require(G.State==Lab::EMerit::Forfeit,TEXT("lowered bonus cancelled")))return;
        }
        T.Balance=P.TempestDraft().Sparks;
        F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        F.Left=0;F.Spawn=999;F.BossPending=false;
        F.Wait=0;
        if(N==6){
            F.HP=0;F.LastImpact.Lethal=true;F.LastImpact.Kind=ImpactCue::EKind::Fall;
            F.Simulate(1.f/60.f);
            if(!Require(F.Dead&&!R.Ready&&!G.Added&&P.Wave==1&&P.TempestDraft().Sparks==T.Balance,
                        TEXT("knockout cannot pay")))return;
            Snap(TEXT("Retry"));T.Next(8);return;
        }
        if(!N)Key(EKeys::Gamepad_FaceButton_Top,true);
        if(N==3||N==4){
            P.Advance();
            const int Space=N==3?2:0;
            P.GrantStudySparks(Tempest::SparkLimit-Space-P.TempestDraft().Sparks);
            F.Clear=true;F.Wait=2.6f;
            F.FinalBounty=P.CloseTempest(false);
            Posts.Settle(F);R.Finish(F);
        }else F.Simulate(1.f/60.f);
        if(!Require(R.Ready&&R.Visible(F)&&!R.Reading&&R.Room==1&&R.Duration==2.6f&&
                    P.Wave==2&&P.TempestDraft().PaidWave==1&&F.Clear&&!F.Dead,
                    TEXT("successful clear opens report at unmodified duration")))return;
        const int Credited=P.TempestDraft().Sparks;
        Posts.Settle(F);
        if(!Require(P.TempestDraft().Sparks==Credited&&!P.CloseTempest(false)&&Lab::Snapshot(P),
                    TEXT("re-entry and memory round trip do not pay twice")))return;
        T.Balance=Credited;
        if(N<3){
            if(!Require(G.Added==1&&F.FinalBounty==3&&Credited>=4&&
                        Lab::Contains(R,TEXT("STATION"),TEXT("+1 Spark"))&&Lab::Contains(R,TEXT("BOUNTY"),TEXT("+3"))&&
                        (N==1?Lab::Contains(R,TEXT("NEXT"),TEXT("Tier 2")):
                            Lab::Contains(R,TEXT("AVAILABLE"),TEXT("Tier 2")))&&
                        (N!=1||!Lab::Contains(R,TEXT("AVAILABLE"),TEXT("Tier")))&&
                        (N!=2||(Lab::Contains(R,TEXT("SWARM"),TEXT("alloy"))&&
                          F.Swarm.Gift==Endless::Pay(1,false)&&P.SwarmBest==1&&P.SwarmPaidWave==1)),
                        TEXT("actual credits, queue and swarm award")))return;
            ++T.Reports;++T.Payouts;
        }else if(N<=4){
            if(!Require(G.Added==0&&F.FinalBounty==(N==3?2:0)&&Credited==Tempest::SparkLimit&&
                        Lab::Contains(R,TEXT("WALLET"),TEXT("full"))&&Lab::Contains(R,TEXT("STATION"),TEXT("+0")),
                        TEXT("limited room after normal bounty")))return;
            ++T.Caps;
        }else{
            if(!Require(!G.Added&&!F.FinalBounty&&P.TempestDraft().Suspended&&
                        Lab::Contains(R,TEXT("TEMPEST"),TEXT("suspended")),TEXT("forfeit explained")))return;
            ++T.Forfeits;
        }
        UE_LOG(LogTemp,Display,TEXT("MeritTrial receipt case=%d mode=%d bounty=%d extra=%d balance=%d lines=%d training=%d"),
            N,P.JourneyId,F.FinalBounty,G.Added,Credited,R.Lists[0].Num(),R.Lists[2].Num());
        Snap(TEXT("Report"));T.Next(4);return;
    }
    if(T.Phase==4){
        if(N==1){
            if(F.Clear){
                if(!Require(!R.Reading&&Frame<170&&F.Wait<=2.6f,TEXT("automatic timer")))return;
                return;
            }
            if(!Require(Frame>=150&&Frame<=170&&P.Wave==2&&F.ChallengeTier==2&&!R.Ready,
                        TEXT("next district and scheduled tier")))return;
            T.Advance();return;
        }
        if(N>2){if(Frame>=3)T.Advance();return;}
        if(!N&&Frame==17&&!Require(!R.Released&&!R.Reading,TEXT("held weapon swap cannot pause")))return;
        if(!N&&Frame==18)Key(EKeys::Gamepad_FaceButton_Top,false);
        if(Frame==28){
            if(!Require(R.Released&&!R.Reading&&F.Wait>0,TEXT("released input gate")))return;
            Pulse(N?EKeys::V:EKeys::Gamepad_FaceButton_Top);
            T.Next(5);
        }
        return;
    }
    if(T.Phase==5){
        if(Frame<6)return;
        if(Frame==6)T.Timer=F.Wait;
        if(!Require(R.Reading&&F.Wait==T.Timer&&Frame<160&&!R.Lists[FSectorReport::Study].IsEmpty()&&
                    P.TempestDraft().Sparks==T.Balance,TEXT("paused report and stable wallet")))return;
        if(Frame%6)return;
        if(R.Tab!=FSectorReport::Study){
            Pulse(N?EKeys::E:EKeys::Gamepad_RightShoulder);return;
        }
        const auto& Rows=R.Lists[FSectorReport::Study];
        if(!Require(Rows.IsValidIndex(R.Row),TEXT("select training row")))return;
        const int Gun=Rows[R.Row].Gun;
        if(Gun<0){Pulse(N?EKeys::Down:EKeys::Gamepad_DPad_Down);return;}
        if(!Require(P.Owned.Contains(Gun)&&P.Rolls.IsValidIndex(Gun),TEXT("training weapon is owned")))return;
        T.Gun=Gun;T.Favorite=P.Rolls[Gun].Favorite;
        Pulse(N?EKeys::F:EKeys::Gamepad_FaceButton_Left);
        T.Next(6);return;
    }
    if(T.Phase==6){
        if(Frame<7)return;
        if(!Require(R.Reading&&R.Tab==FSectorReport::Study&&F.Wait==T.Timer&&
                    P.Rolls.IsValidIndex(T.Gun)&&T.Favorite!=P.Rolls[T.Gun].Favorite&&
                    P.TempestDraft().Sparks==T.Balance,TEXT("favorite without another award")))return;
        if(Frame==7)Snap(TEXT("Training"));
        if(Frame==13){
            Pulse(N?EKeys::V:EKeys::Gamepad_FaceButton_Top);
            T.Next(7);
        }
        return;
    }
    if(T.Phase==7){
        if(Frame<11)return;
        if(!Require(!R.Reading&&F.Wait>0&&F.Wait<T.Timer&&P.Wave==2&&P.TempestDraft().Sparks==T.Balance,
                    TEXT("resume the existing timer")))return;
        Pulse(N?EKeys::Enter:EKeys::Gamepad_FaceButton_Bottom);
        T.Next(9);return;
    }
    if(T.Phase==8){
        if(Frame==3)F.Wait=.001f;
        if(Frame<9)return;
        if(!Require(!F.Dead&&!F.Clear&&P.Wave==1&&!G.Attempted()&&!R.Ready&&
                    P.TempestDraft().Sparks==T.Balance,TEXT("fresh goal after retry, no reward carried")))return;
        ++T.Retries;T.Advance();return;
    }
    if(T.Phase==9){
        if(Frame<7)return;
        if(!Require(!F.Clear&&!F.Dead&&!R.Ready&&!G.Attempted()&&P.Wave==2&&
                    P.TempestDraft().Sparks==T.Balance&&(N==0||F.Swarm.District==2),
                    TEXT("skip advances once and clears goal")))return;
        ++T.Controls;T.Advance();
    }
}
#endif
