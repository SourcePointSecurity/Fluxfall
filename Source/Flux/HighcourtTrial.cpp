#include "Highcourt.h"
#include "BreakshoreCounter.h"
#include "Field.h"
#include "Campaign.h"
#include "Continuity.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "HighcourtArt.h"
#include "Engine/Texture2D.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHighcourtRoster,"Flux.Highcourt.Roster",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHighcourtRoster::RunTest(const FString&)
{
    namespace H=Highcourt;
    TSet<FString> Names;
    for(int Type:FluxRun::BossOrder)Names.Add(FluxRun::Name(Type));
    for(int Type:{33,34,35})Names.Add(FluxRun::Name(Type));
    for(int Id=0;Id<H::Count;Id++)Names.Add(H::Title(Id).ToUpper());
    if(!TestEqual(TEXT("All regular and Summit encounters have distinct names"),Names.Num(),H::Encounters))return false;
    for(int Seed=1;Seed<=120;++Seed){
        int Seen[H::Count]{};
        int Prior=INDEX_NONE;
        for(int W=1;W<=766;++W){
            const int Host=FluxRun::FieldWarden(Seed,W);
            const int Id=H::Identity(Host,Seed,W);
            if(Host==Prior)return TestTrue(TEXT("No consecutive encounter reuses a chassis"),false);
            Prior=Host;
            if(Id<0)continue;
            if(!H::Valid(Id)||H::Cards[Id].Host!=Host)return TestTrue(TEXT("Crossed host table"),false);
            Seen[Id]++;
        }
        for(int N:Seen)if(N<2)return TestTrue(TEXT("All 54 additions recur under live field schedules"),false);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWardenCoach,"Flux.Highcourt.CounterPrompts",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWardenCoach::RunTest(const FString&)
{
    namespace H=Highcourt;
    using Method=H::EBreak;
    int Kinds=0,Tests=0,DashFoes=0;
    for(int Id=0;Id<H::Count;++Id){
        const auto Answer=H::Cards[Id].Answer;
        Kinds|=1<<int(Answer);
        DashFoes+=int(Answer==Method::Veil);
        for(int Phase=0;Phase<3;++Phase){
            H::FClock S;
            S.Start(Id);S.Pass=Phase;
            auto Line=[&](double Radial=0,double Along=0,double Across=0,bool Inside=false,float CD=0,float Invulnerable=0){
                return H::LiveReply(S,Radial,Along,Across,Inside,CD,Invulnerable);
            };
            if(!TestTrue(TEXT("Quiet between telegraphs"),Line().IsEmpty()))return false;
            S.Set(H::EStep::Paint,H::Tell(Id,Phase));
            if(!TestTrue(TEXT("Action on every live telegraph"),!Line().IsEmpty()&&Line().Len()<=24))return false;
            bool Good=false;
            switch(Answer){
                case Method::Veil:
                    S.Left=.90f;Good=Line()==TEXT("WAIT FOR B / CTRL")&&
                        Line(0,0,0,false,1.1f).Contains(TEXT("COVER"));
                    S.Left=.22f;
                    Good=Good&&Line()==TEXT("DODGE NOW  B / CTRL")&&
                         Line(0,0,0,false,.13f).Contains(TEXT("CHARGING"))&&
                         Line(0,0,0,false,.5f,.15f)==TEXT("DODGE ACTIVE")&&
                         S.Advance(.016f,Phase,true,false,true,false,true,0)==H::ESignal::Break;
                    break;
                case Method::Move:
                    Good=Line(302.).Contains(TEXT("1.5 m"))&&Line(451.).Contains(TEXT("0.1 m"))&&
                         S.Advance(.016f,Phase,true,false,false,false,false,452.*452.)==H::ESignal::Break;
                    break;
                case Method::Rush:
                    Good=Line(115.,-115.).Contains(TEXT("2.0 m"))&&Line(115.,115.).Contains(TEXT("4.3 m"))&&
                         S.Advance(.016f,Phase,true,false,false,false,false,315.*315.,-315.)==H::ESignal::Break;
                    break;
                case Method::Flank:
                    Good=Line(95.,0,95.).Contains(TEXT("2.5 m"))&&Line(95.,0,95.)==Line(95.,0,-95.)&&
                         S.Advance(.016f,Phase,true,false,false,false,false,345.*345.,0,345.)==H::ESignal::Break;
                    break;
                case Method::Retreat:
                    Good=Line(85.,85.).Contains(TEXT("3.0 m"))&&Line(85.,-85.).Contains(TEXT("4.7 m"))&&
                         S.Advance(.016f,Phase,true,false,false,false,false,385.*385.,385.)==H::ESignal::Break;
                    break;
                case Method::Settle:
                    Good=Line(190.,0,0,true)==TEXT("LEAVE THE MARK")&&
                        Line(113.).Contains(TEXT("0.4 m"))&&Line(190.).Contains(TEXT("STAND STILL"));
                    S.Advance(.18f,Phase,true,false,false,false,false,190.*190.);
                    Good=Good&&Line(190.).Contains(TEXT("0.2 s"))&&
                         S.Advance(.15f,Phase,true,false,false,false,false,190.*190.)==H::ESignal::Break;
                    break;
                case Method::Return:
                    Good=Line(73.).Contains(TEXT("2.0 m"));
                    S.Advance(.08f,Phase,true,false,false,false,false,273.*273.);
                    Good=Good&&Line(322.).Contains(TEXT("RETURN  2.0 m"))&&
                         S.Advance(.02f,Phase,true,false,false,false,false,122.*122.)==H::ESignal::Break;
                    break;
                case Method::Grit:
                    S.Wound(1,100,false);Good=!Line().Contains(TEXT("  0%"));
                    S.Wound(9,100,false);Good=Good&&Line()==TEXT("COUNTER READY");
                    break;
                case Method::Pierce:
                    Good=Line()==TEXT("LAND A CRITICAL HIT");
                    S.Wound(1,100,true);Good=Good&&Line()==TEXT("COUNTER READY");
                    break;
                case Method::Cadence:
                    Good=Line()==TEXT("HIT ONCE NOW");
                    S.Wound(1,100,false);Good=Good&&Line()==TEXT("WAIT FOR HALF");
                    S.Left=S.Length*.46f;Good=Good&&Line()==TEXT("HIT AGAIN NOW");
                    S.Wound(1,100,false);Good=Good&&Line()==TEXT("COUNTER READY");
                    break;
            }
            if(!TestTrue(*FString::Printf(TEXT("Counter prompt for Warden %d phase %d"),Id,Phase),Good))return false;
            ++Tests;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WardenCoach PASS encounterPhases=%d lateDodge=%d actions=%d"),Tests,DashFoes,Kinds);
    return TestTrue(TEXT("Ten actions, all rival phases"),Tests==162&&Kinds==1023&&DashFoes==9);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHighcourtReceipts,"Flux.Highcourt.MedalLedger",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHighcourtReceipts::RunTest(const FString&)
{
    namespace H=Highcourt;
    for(int Mode=0;Mode<3;++Mode){
        auto* P=NewObject<UFluxSave>();
        P->JourneyId=Mode;P->Alloy=17;P->HighcourtTicket=36;
        int Paid=17;
        if(!TestTrue(TEXT("Reject non-existent awards"),!H::Collect(*P,-1,true)&&!H::Collect(*P,H::Count,true)))return false;
        for(int Key=0;Key<H::Count;Key+=2){
            Paid+=H::Collect(*P,Key,false);
            if(H::Collect(*P,Key,false)!=0)return TestTrue(TEXT("Duplicate kill"),false);
        }
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
        auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!TestTrue(TEXT("Re-open all original kills"),Q&&Q->JourneyId==Mode&&Q->HighcourtTicket==36&&
            Q->HighcourtLedger==P->HighcourtLedger&&Q->Alloy==Paid&&!H::Medals(*Q)))return false;
        int Final=17;
        for(int Key=H::Count-1;Key>=0;--Key){
            Paid+=H::Collect(*Q,Key,true);Final+=H::Trophy(Key,true);
            if(H::Collect(*Q,Key,true)!=0||H::Collect(*Q,Key,false)!=0)return TestTrue(TEXT("No repeat payout"),false);
        }
        if(!UGameplayStatics::SaveGameToMemory(Q,Bytes))return false;
        auto* R=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!TestTrue(TEXT("Maximum medal and no double payment"),R&&R->Alloy==Final&&Paid==Final&&
            H::Medals(*R)==H::Count&&R->HighcourtLedger==R->HighcourtStars))return false;
    }
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignedHighcourt,"Flux.Highcourt.SignedSummit",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignedHighcourt::RunTest(const FString&)
{
    namespace H=Highcourt;
    namespace SR=SummitRules;
    struct FPeakMedia final : FFluxStorage {
        TArray<uint8> Slots[2];
        int32 Journey()const override{return 1;}
        EFluxRead Read(int32 Index,TArray<uint8>& Out) override {
            Out=Slots[Index];
            return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        bool Write(int32 Index,const TArray<uint8>& In) override {
            Slots[Index]=In;
            return true;
        }
    };
    for(int Region=0;Region<3;++Region)for(int Variant=0;Variant<H::Variants;++Variant){
        const int Level=FMath::Min(Variant,2);
        FPeakMedia Media;
        auto Reload=[&Media](UFluxSave* Save){
            if(!FFluxContinuity::Store(*Save,Media))return static_cast<UFluxSave*>(nullptr);
            auto* Copy=FFluxContinuity::Load(Media);
            return Copy&&!Copy->ReadOnly()&&Copy->SaveRevision()==Save->SaveRevision()?Copy:nullptr;
        };
        auto* P=FFluxContinuity::Load(Media);
        if(!P||P->ReadOnly())return false;
        P->Wave=37;P->Level=160;P->CampaignSeed=241+Region;
        SR::Repair(*P);
        P->PeakWins[Region]=3;
        const int Face=H::Summit(Region,Variant);
        const int Mark=Face+1;
        int Pick=INDEX_NONE;
        for(int Id=Arsenal::First;Id<Arsenal::End;++Id){
            if(SR::Available(*P,Region,Id)){Pick=Id;break;}
        }
        if(!TestTrue(TEXT("New gear in each Summit zone and threat"),Pick>=Arsenal::First))return false;
        // A legacy attempt without a stamp, a stale stamp, first clear,
        // medal on a later run and a fully paid replay.
        for(int Lap=0;Lap<5;++Lap){
            if(!TestTrue(TEXT("Valid unsigned junction"),SR::Open(*P,Region,Level,Pick)))return false;
            const int Stamp=Lap==0?0:Lap==1?31+((Region+1)%3):Mark;
            P->HighcourtTicket=Stamp;
            P=Reload(P);
            if(!TestTrue(TEXT("Reload preserves the exact locked challenge"),P&&SR::Active(*P)&&P->HighcourtTicket==Stamp))return false;
            const auto Entry=SR::Read(*P);
            const auto Base=SR::Offer(*P,Region,Level,Pick,Lap%4);
            SR::FPrize Prize;
            const int Previous=P->Alloy;
            const bool Star=Lap>=3||Lap<2;
            const int Extra=!H::Valid(Face)?0:Lap==2?H::Allowance(Face):Lap==3?H::Trophy(Face,true)-H::Allowance(Face):0;
            if(!TestTrue(TEXT("Invalid seal count consumes nothing"),
                !FSummit::Settle(*P,Entry,4,Prize,-1,Face,Star)&&P->Alloy==Previous&&P->HighcourtTicket==Stamp&&Entry.Match(*P)))return false;
            if(!TestTrue(TEXT("Exact receipt covers a new gun, duplicate or skill bonus"),
                FSummit::Settle(*P,Entry,Lap%4,Prize,-1,Face,Star)&&!SR::Active(*P)&&!P->HighcourtTicket&&
                P->Owned.Contains(Pick)&&P->Alloy==Previous+Prize.Metal&&Prize.Metal==Base.Metal+Extra&&
                P->Findings.At(0)&&P->Findings.At(0)->Id==Pick&&P->Findings.At(0)->Alloy==Prize.Metal))return false;
            P=Reload(P);
            if(!TestTrue(TEXT("Replayed receipt rejected after reopening the save"),
                P&&!FSummit::Settle(*P,Entry,Lap%4,Prize,-1,Face,Star)&&P->Alloy==Previous+Base.Metal+Extra&&
                H::Medals(*P)==int(Lap>=3&&H::Valid(Face))&&!P->HighcourtTicket))return false;
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace HighcourtQA
{
struct FProof
{
    TWeakObjectPtr<AField> Owner;
    int I=0,Stage=0,Frames=0,Checks=0,Warnings=0,Blocked=0,Inside=0,Motion=0,Views=0,Opened=0,Victories=0;
    int Plans=0,Phases=0,Pieces=0,Armor=0,Clocked=0;
    bool Over=false;
    FVector Here=FVector::ZeroVector;
    FTransform Part[HighcourtArt::FRig::Capacity];
    TWeakObjectPtr<AActor> Cage;
    int Folded=0,Sampled=0,Before=0,Finished=0;
};
static void Floor(AField& F,FHostile& B,FProof& R)
{
    const auto U=FVector(0,0,98);
    F.Nav.Update(FVector::ZeroVector);
    bool Ok=false;
    for(int J=0;J<32&&!Ok;++J){
        auto A=FRotator(0,11.25*J,0).Vector();
        for(double Gap:{1350.,970.,735.,504.}){
            const FVector End=A*Gap;
            if(!F.Nav.Walkable(End)||!F.Nav.Connected(End)||F.GetWorld()->LineTraceTestByChannel(U,End+U,
                ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            R.Here=U;
            B.Prev=B.Pos=F.Nav.OnFloor(End);
            Ok=true;break;
        }
    }
    if(!Ok)return;
    B.Actor->SetActorLocation(B.At(85));
    B.Turn=(R.Here-B.Pos).Rotation().Yaw;
    F.SetActorLocation(R.Here,false,nullptr,ETeleportType::TeleportPhysics);
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    Cast<APlayerController>(F.GetController())->SetControlRotation((B.At(119)-R.Here).Rotation());
    F.Eye->SetFieldOfView(78);
}
}

void FluxHighcourtTrial(AField& F,float Previous)
{
    namespace H=Highcourt;
    static HighcourtQA::FProof R;
    if(Previous<=0||R.Owner.Get()!=&F){R={};R.Owner=&F;}
    if(R.Over)return;
    const auto* Args=FCommandLine::Get();
    const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
    const int I=R.I;
    auto End=[&](bool Good){
        F.TrialFail|=!Good;R.Over=true;
        UE_LOG(LogTemp,Display,TEXT("Highcourt complete %s foes=%d signatures=%d guards=%d impacts=%d counters=%d wins=%d phases=%d panels=%d armor=%d pieces=%d moving=%d live=%d views=%d folds=%d probes=%d finishes=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.I,R.Warnings,R.Blocked,R.Inside,R.Opened,
            R.Victories,R.Phases,R.Plans,R.Armor,R.Pieces,R.Motion,R.Clocked,R.Views,R.Folded,R.Sampled,R.Finished,R.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Why){
        ++R.Checks;
        if(!Good){
            UE_LOG(LogTemp,Error,TEXT("Highcourt FAIL %s index=%d stage=%d frame=%d wave=%d host=%d t=%.2f bots=%d"),
                  Why,I,R.Stage,R.Frames,F.P?F.P->Wave:-1,F.BossType,F.Clock,F.Bots.Num());
            End(false);
        }
        return Good;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        F.GetWorld()&&F.GetController()&&FParse::Param(Args,TEXT("NoGamepad"))&&
        FParse::Param(Args,TEXT("RenderOffscreen"))&&F.Clock<190.f,TEXT("isolated campaign")))return;
    if(F.Clock<.22f||(Photos&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto& P=*F.P;
    auto Photograph=[&](const TCHAR* Contact){
        ++R.Views;
        if(Photos)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Highcourt%02d_%s.png"),I,Contact),false,false);
    };
    if(I==H::Count){
        End(R.Warnings==H::Count&&R.Victories==H::Count&&R.Opened==H::Count&&R.Inside==H::Count&&R.Blocked==H::Count&&
            R.Phases==3*H::Count&&R.Plans==H::Count&&R.Views==2*H::Count&&R.Clocked==9&&H::Medals(P)==H::Count&&
            R.Folded==H::Count&&R.Motion==H::Count&&R.Pieces==1231&&R.Armor==H::Count&&R.Finished==H::Count);
        return;
    }
    const int Type=H::Cards[I].Host;
    if(!R.Stage){
        F.Ready=true;F.Menu=F.Chart=F.Dead=F.Clear=false;
        F.Wait=0;P.JourneyId=0;P.PetSlot=0;P.Level=160;
        P.CampaignSeed=F.Seed=873+I*97;P.CacheWave=0;P.EliteRewardWave=0;
        int W=1;
        for(;W<1280;++W){
            if(FluxRun::FieldWarden(F.Seed,W)!=Type)continue;
            if(H::Identity(Type,F.Seed,W)==I)break;
        }
        if(!Check(W<1280,TEXT("card offered")))return;
        P.Wave=W;F.Sector();
        if(!Check(F.BossType==Type&&H::Select(F)==I&&H::Name(F)==H::Title(I).ToUpper(),
            TEXT("announced face and matching saved schedule")))return;
        P.RainfrontWave=0;
        if(!Check(H::Select(F)<0,TEXT("legacy route keeps original boss")))return;
        P.RainfrontWave=W;
        P.BreakshoreWave=0;
        if(!Check(H::Select(F)==H::PriorIdentity(Type,F.Seed,W),TEXT("pinned Rainfront route keeps its exact challenger")))return;
        P.BreakshoreWave=W;
        for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=false;F.Left=99;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.AddBot(Type);F.Left=99;F.HP=10000000.f;F.Shield=F.Evade=F.Hurt=F.ToastTime=F.Fire=0.f;
        F.SinceHit=10;
        if(!Check(F.Bots.Num()==1&&F.Bots[0].Diadem&&F.Bots[0].Diadem->Run.Id==I&&
            H::Name(F.Bots[0])==H::Name(F)&&F.Bots[0].Principal(),TEXT("real boss actor and deck")))return;
        auto& B=F.Bots[0];
        HighcourtQA::Floor(F,B,R);
        B.Attack=9;B.Stun=B.Wind=B.Dash=B.Strike=0;
        if(B.CrownFight)B.CrownFight->Beat.Set(SummitDuel::EPlay::Roam,8.f);
        B.Diadem->Run.Left=.18f;
        UE_LOG(LogTemp,Display,TEXT("Highcourt ready id=%d title=%s type=%d wave=%d parts=%d"),I,*H::Title(I),Type,W,B.Diadem->Parts);
        R.Stage=1;R.Frames=0;return;
    }
    ++R.Frames;
    if(!Check(F.Bots.Num()==1&&F.Bots[0].HP>0&&F.Bots[0].Diadem&&F.Bots[0].Diadem->Run.Id==I&&R.Frames<760,
        TEXT("live challenger")))return;
    auto& B=F.Bots[0];auto& Ht=*B.Diadem;auto& S=Ht.Run;
    if(R.Stage==1){
        if(!S.Live()){
            if(R.Frames>46){
                UE_LOG(LogTemp,Display,TEXT("Highcourt withheld t=%.3f wind=%.2f stun=%.2f exposure=%.2f shots=%d body=%d"),S.Left,B.Wind,B.Stun,B.Exposure,Ht.Draws,int(B.CrownFight.IsValid()));
                Check(false,TEXT("first attack starts in the normal encounter loop"));
            }
            return;
        }
        if(!Check(Ht.Paint.IsValid()&&Ht.Ink.IsValid()&&Ht.Bed.IsValid()&&
            Ht.Paint->IsVisible()&&Ht.Paint->GetNumSections()==2&&Ht.Paint->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
            Ht.Inside(F.GetActorLocation())&&!Ht.Inside(Ht.Aim+FVector(0,0,182))&&H::Exclusive(B)&&
            H::Instruction(B).Contains(H::Counter(I))&&H::Coach(B,F).Contains(H::Call(S.Call)),TEXT("guarded physical footprint, pose and prompt")))return;
        ++R.Plans;
        for(int J=0;J<Ht.Mark.Size;++J){
            const auto& Q=Ht.Mark.Stroke[J];
            if(!Check(Ht.Inside(Ht.Aim+Ht.Forward*Q.A+Ht.Side*Q.B+FVector(0,0,95)),
                TEXT("each painted danger line is live")))return;
        }
        if(!Check(Ht.Rig&&Ht.Parts>0&&Ht.Rig->Bound()&&Ht.Rig->Id==I&&Ht.Rig->Triangles>0&&Ht.Rig->Sections>0,
            TEXT("artist meshes and luminescent joins")))return;
        if(!Check(H::Rival(I)==(Ht.Rig->OverlayTriangles>0),TEXT("articulated rival armature and native chassis")))return;
        ++R.Armor;R.Pieces+=Ht.Parts;
        if(!Check(Ht.Rig->Finished,TEXT("the correct armor finish is bound on the first warning")))return;
        ++R.Finished;
        for(int J=0;J<Ht.Parts;++J){
            auto* Link=Ht.Rig->Mesh[J].Get();
            if(!Check(Link&&Link->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&Link->GetNumSections()>0,
                TEXT("ornaments leave the host's hit regions intact")))return;
            R.Part[J]=Link->GetRelativeTransform();
        }
        ++R.Warnings;R.Stage=2;R.Frames=0;
        return;
    }
    if(R.Stage==2){
        if(!Check(S.Live()&&Ht.Paint.IsValid()&&FVector::DistSquared2D(Ht.Aim,Ht.Paint->GetComponentLocation())<.01,
            TEXT("the warning remains at the original position")))return;
        if(R.Frames==6){
            Photograph(TEXT("Chassis"));
            return;
        }
        if(R.Frames==14){
            auto* PC=Cast<APlayerController>(F.GetController());
            PC->SetControlRotation(FRotator(-41.,(B.Pos-F.GetActorLocation()).Rotation().Yaw,0.));
            return;
        }
        if(R.Frames<19)return;
        bool Posed=false;
        for(int J=H::Rival(I)?Ht.Parts-6:0;J<Ht.Parts;++J)
            if(auto* Link=Ht.Rig->Mesh[J].Get())Posed|=!R.Part[J].Equals(Link->GetRelativeTransform(),.0001f);
        if(!Check(Ht.Rig->Bound()&&Posed&&Ht.Rig->Queries>4,
            TEXT("living assembly before contact")))return;
        ++R.Motion;
        if(H::Rival(I)){
            const auto& Stamp=Ht.Paint->GetComponentTransform();
            const auto& Stroke=Ht.Mark.Stroke[0];
            const auto Point=Stamp.TransformPosition(FVector(Stroke.A,Stroke.B,61.));
            if(!Check(Ht.Inside(Point)&&(!FMath::IsNearlyEqual(Stamp.GetScale3D().X,1.,.001)||
               FMath::Abs(FRotator::NormalizeAxis(Stamp.Rotator().Yaw-Ht.Forward.Rotation().Yaw))>.05),
               TEXT("animated attack and live footprint agree")))return;
        }
        Photograph(TEXT("Trace"));R.Stage=3;R.Frames=0;
        return;
    }
    if(R.Stage==3){
        if(R.Frames<3)return;
        // Place a real blocker between the original muzzle and the victim
        // AFTER the tell. No damage should tunnel through the new cover.
        auto* Wall=F.GetWorld()->SpawnActor<AActor>();
        auto* Panel=NewObject<UBoxComponent>(Wall);
        Wall->SetRootComponent(Panel);
        Panel->SetBoxExtent(FVector(74.,74.,290.));
        Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
        Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Panel->RegisterComponent();
        Wall->SetActorLocation((Ht.Origin+F.GetActorLocation())*.5);
        const float Before=F.HP;
        S.Left=.01f;
        H::Advance(F,B,.02f);
        const bool Shielded=F.HP==Before&&!Ht.Impacts&&!S.Live()&&(Ht.Obstructed==1||S.Open());
        Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(!Check(Shielded,TEXT("wall protects player after mark")))return;
        // A second kind of obstruction folds only the decorative armor.
        // Keep the native solver running at its normal per-frame budget.
        Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
        Panel->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Panel->SetBoxExtent(FVector(713,713,704));
        Wall->SetActorLocation(B.Actor->GetActorLocation());
        Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        R.Cage=Wall;R.Before=Ht.Rig->Queries;
        ++R.Blocked;R.Stage=8;R.Frames=0;
        return;
    }
    if(R.Stage==8){
        if(!Check(R.Cage.IsValid(),TEXT("valid fold test fixture")))return;
        R.Cage->SetActorLocation(B.Actor->GetActorLocation());
        if(R.Frames<39)return;
        const auto& Rig=*Ht.Rig;
        int Sides=0;
        for(int J=0;J<4;++J)Sides+=int(Rig.Goal[J]>.9f&&Rig.Cover[J]>.68f);
        if(!Check(Rig.Stock.IsValid()&&Rig.Die.IsValid()&&Rig.Stock->GetSizeX()==4096&&Rig.Stock->GetSizeY()==4096&&
            Rig.Die->GetSizeX()==2048&&Rig.Die->GetSizeY()==2048,TEXT("loaded 4K armor texture and 2K matching element")))return;
        const int Steps=Rig.Queries-R.Before;
        if(Sides!=4||Steps<4||Steps>8)
            UE_LOG(LogTemp,Display,TEXT("Highcourt cover sectors=%d probes=%d count=%d"),Sides,Steps,Rig.Folds);
        R.Cage->SetActorEnableCollision(false);
        R.Cage->Destroy();
        if(!Check(Sides==4&&Steps>=4&&Steps<=8,TEXT("all four panels yield to pawn blockers at a bounded query rate")))return;
        ++R.Folded;R.Sampled+=Steps;
        R.Stage=4;R.Frames=0;
        return;
    }
    auto Arm=[&](int Pass){
        B.Wind=B.Dash=B.Stun=B.Strike=B.Exposure=0;
        if(B.CrownFight)B.CrownFight->Beat.Set(SummitDuel::EPlay::Roam,8.f);
        B.HP=B.Max*(Pass==0?.96f:Pass==1?.61f:.29f);
        B.Enraged=Pass>1;
        B.Attack=20;
        S.Start(I);S.Left=0;Ht.Flash=0;
        H::Advance(F,B,.01f);
        return S.Live()&&S.Pass==Pass&&Ht.Inside(F.GetActorLocation())&&S.Call==H::Cards[I].Song[Pass];
    };
    if(R.Stage==4){
        F.SinceHit=10;
        F.Shield=F.Evade=0;
        if(!Check(Arm(0),TEXT("first phase")))return;
        ++R.Phases;
        if(I%6){
            while(S.Live())H::Advance(F,B,.035f);
        }
        R.Stage=5;R.Frames=0;
        return;
    }
    if(R.Stage==5){
        if(S.Live())return;
        if(!Check(S.Hurts==1&&Ht.Impacts==1,TEXT("unblocked hostile damage once per figure")))return;
        if(!(I%6))++R.Clocked;
        ++R.Inside;
        if(!Check(Arm(1),TEXT("half-health phase and changed cast")))return;
        S.Left=.01f;F.Evade=.15f;
        const float HP=F.HP;
        H::Advance(F,B,.02f);F.Evade=0;
        if(!Check(!S.Live()&&!S.Hurts&&F.HP==HP,TEXT("evade during execution")))return;
        ++R.Phases;
        if(!Check(Arm(2),TEXT("low health finisher")))return;
        ++R.Phases;
        using Method=H::EBreak;
        const FVector Original=F.GetActorLocation();
        switch(H::Cards[I].Answer){
            case Method::Grit:H::Strike(B,B.Max*.06f,false);break;
            case Method::Pierce:H::Strike(B,120.f,true);break;
            case Method::Move:F.SetActorLocation(Original+Ht.Side*484.,false,nullptr,ETeleportType::TeleportPhysics);break;
            case Method::Veil:S.Left=.22f;F.Evade=.15f;break;
            case Method::Flank:F.SetActorLocation(Original+Ht.Side*372.,false,nullptr,ETeleportType::TeleportPhysics);break;
            case Method::Rush:F.SetActorLocation(Original-Ht.Forward*340.,false,nullptr,ETeleportType::TeleportPhysics);break;
            case Method::Retreat:F.SetActorLocation(Original+Ht.Forward*421.,false,nullptr,ETeleportType::TeleportPhysics);break;
            case Method::Cadence:
                H::Strike(B,13.f,false);S.Left=S.Length*.38f;H::Strike(B,17.f,false);
                break;
            case Method::Settle:{
                const auto Stop=Breakshore::Demonstrate(I,S.Pass,S.Turns,1.,Ht.Mark);
                S.Left=S.Length*.39f;
                F.SetActorLocation(Original+Ht.Forward*Stop.X+Ht.Side*Stop.Y,false,nullptr,ETeleportType::TeleportPhysics);
                F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                F.GetCharacterMovement()->StopMovementImmediately();
                for(int N=0;N<6&&S.Live();++N)H::Advance(F,B,.07f);
                break;
            }
            case Method::Return:
                F.SetActorLocation(Original+Ht.Side*304.,false,nullptr,ETeleportType::TeleportPhysics);
                H::Advance(F,B,.02f);
                F.SetActorLocation(Original,false,nullptr,ETeleportType::TeleportPhysics);
                break;
        }
        H::Advance(F,B,.02f);
        F.SetActorLocation(Original,false,nullptr,ETeleportType::TeleportPhysics);F.Evade=0;
        if(!Check(S.Open()&&S.Medal()&&S.Counters==1&&H::Meter(B)>0&&H::Instruction(B).Contains(TEXT("25%")),
                TEXT("role-specific response creates an exposure and a medal")))return;
        ++R.Opened;R.Stage=6;R.Frames=0;
        return;
    }
    if(R.Stage==6){
        if(R.Frames<4)return;
        // Native kill and payment path. Avoid short-circuiting existing
        // health gates. No profile is read from or written to disk.
        const auto Panel=Ht.Paint;
        for(int J=0;J<8&&F.Bots.Num()&&F.Bots[0].Diadem;++J){
            B.HP=FMath::Min(B.HP,1.f);
            F.Damage(0,1.e9f,true);
        }
        const int64 Bit=int64(1)<<I;
        if(!Check(!Panel.IsValid()&&(!F.Bots.Num()||!F.Bots[0].Diadem)&&
            (P.HighcourtLedger&Bit)&&(P.HighcourtStars&Bit)&&!H::Collect(P,I,true),
            TEXT("death retires warning, medal and first-clear reward cannot repeat")))return;
        ++R.Victories;++R.I;R.Stage=R.Frames=0;
    }
}
#endif
