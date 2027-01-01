#include "Field.h"
#include "Campaign.h"
#include "Highcourt.h"
#include "SummitPlan.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#if !UE_BUILD_SHIPPING
// Cross the entrance, reward and reload boundaries in the real world. The
// separate Highcourt trial tests all three combat phases, cover and counters.
void FluxPeakFaces(AField& F)
{
    namespace H=Highcourt;
    namespace SR=SummitRules;
    struct FSeries{
        int Round=0,Phase=0,Views=0,Checks=0,Pass=0,Frame=0,Banked=0,Medals=0,Reloads=0,Targets=0;
        int Pick=-1,Before=0,Base=0,Receipts=0;
        bool Done=false;
        SR::FOrder Signed;
    };
    static FSeries R;
    if(R.Done)return;
    auto Complete=[&](bool OK){
        F.TrialFail|=!OK;R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("PeakFaces complete %s duels=%d tickets=%d reloads=%d paid=%d medals=%d previews=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Round,R.Targets,R.Reloads,R.Banked,R.Medals,R.Views,R.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Require=[&](bool OK,const TCHAR* Detail){
        ++R.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("PeakFaces FAIL %s round=%d phase=%d frame=%d signed=%d defeated=%d paid=%d left=%d bots=%d"),
                Detail,R.Round,R.Phase,R.Frame,int(F.Summit.Active()),int(F.Summit.Defeated),int(F.Summit.Paid),F.Left,F.Bots.Num());
            Complete(false);
        }
        return OK;
    };
    if(!Require(F.P&&F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.SaveFail&&!F.TrialFail&&
        F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&F.Clock<61.f&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
        FParse::Param(FCommandLine::Get(),TEXT("NoGamepad")),TEXT("transient sandbox")))return;
    if(F.Clock<.2f||FScreenshotRequest::IsScreenshotRequested())return;
    auto& P=*F.P;auto& S=F.Summit;
    if(R.Round>=12){
        Complete(R.Banked==12&&R.Targets==12&&R.Reloads==12&&R.Views==12&&R.Medals==9&&H::Medals(P)==9);
        return;
    }
    const int Site=R.Round%3,Face=R.Round/3,Threat=FMath::Min(2,Face),Id=H::Summit(Site,Face);
    ++R.Frame;
    if(!Require(R.Frame<95,TEXT("duel settles promptly")))return;
    if(R.Phase==0){
        F.Ready=true;F.Dead=F.Clear=F.Menu=F.Chart=false;F.Wait=0;
        P.JourneyId=1;P.Wave=37;P.Level=160;P.CampaignSeed=F.Seed=947;
        P.CacheWave=0;P.EliteRewardWave=0;P.PeakCrest=0;
        SR::Repair(P);P.PeakWins[Site]=3;
        R.Pick=INDEX_NONE;
        for(int G=Arsenal::First+9*R.Round;G<Arsenal::End;++G)
            if(SR::Available(P,Site,G)){R.Pick=G;break;}
        if(!Require(R.Pick>=Arsenal::First&&SR::Open(P,Site,Threat,R.Pick),TEXT("Atelier target and valid ticket")))return;
        P.HighcourtTicket=Id+1;
        R.Signed=SR::Read(P);
        ++R.Targets;
        F.Sector();
        if(!Require(S.Active()&&S.Order.Match(P)&&H::Select(F)==Id&&F.BossType==33+Site&&F.HasBoss&&SummitPlan::Venue(F.GetWorld())==Site,
            TEXT("duel loaded in correct arena")))return;
        F.Evade=24.f;F.Spawn=99;R.Phase=1;R.Frame=0;
        return;
    }
    if(R.Phase==1){
        if(R.Frame<5)return;
        if(!Require(F.Bots.Num()>0&&F.Bots[0].Boss()&&F.Bots[0].Type==33+Site&&
            (Id<0?!F.Bots[0].Diadem:(F.Bots[0].Diadem&&F.Bots[0].Diadem->Run.Id==Id))&&
            H::Name(F.Bots[0])==H::Name(F),TEXT("announced face appears")))return;
        auto* PC=Cast<APlayerController>(F.GetController());
        if(!Require(PC!=nullptr,TEXT("controller")))return;
        PC->SetControlRotation((F.Bots[0].At(175)-F.GetActorLocation()).Rotation());
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Peak%02d_%d.png"),Site,Face),false,false);
        ++R.Views;R.Phase=2;R.Frame=0;return;
    }
    if(R.Phase==2){
        if(R.Frame<3)return;
        if(F.Bots[0].Diadem)F.Bots[0].Diadem->Run.Counters=1;
        F.Left=12;
        for(int N=F.Bots.Num()-1;N>=0;--N){
            if(!F.Bots.IsValidIndex(N))continue;
            F.Bots[N].HP=1;F.Damage(N,1000000.f,true);
        }
        R.Phase=3;R.Frame=0;return;
    }
    if(R.Phase==3){
        if(R.Frame<3)return;
        if(!Require(!F.Bots.Num()&&S.Defeated&&!S.Paid&&!F.Clear&&S.HighcourtDefeat==Id&&
            H::Medals(P)==R.Medals&&S.Order.Match(P)&&F.Left>0,TEXT("withhold rewards until escort falls")))return;
        R.Base=SR::Offer(P,Site,Threat,R.Pick,S.Seals.Count()).Metal;
        R.Before=P.Alloy;F.Left=0;R.Phase=4;R.Frame=0;return;
    }
    if(!S.Paid)return;
    const int Reward=R.Base+(Id>=0?192:0);
    const auto* Log=P.Findings.At(0);
    R.Medals+=int(Id>=0);
    UE_LOG(LogTemp,Display,TEXT("PeakFaces paid zone=%d risk=%d id=%d entitled=%d delta=%d weapon=%d recorded=%d alloy=%d source=%d medals=%d wins=%d"),
        Site,Threat,Id,Reward,P.Alloy-R.Before,R.Pick,Log?Log->Id:-1,Log?Log->Alloy:-1,Log?int(Log->Source):-1,
        H::Medals(P),SR::Wins(P,Site));
    if(!Require(P.PeakAt==0&&P.HighcourtTicket==0&&F.Clear&&P.Owned.Contains(R.Pick)&&P.Alloy>=R.Before+Reward&&
        Log&&Log->Source==VaultTrail::ESource::Summit&&Log->Alloy==Reward&&Log->Id==R.Pick&&
        H::Medals(P)==R.Medals&&SR::Wins(P,Site)==4,TEXT("entitlement, gun and exact history")))return;
    const int Paid=P.Alloy;S.Finish(F);
    if(!Require(P.Alloy==Paid,TEXT("repeat settlement is inert")))return;
    ++R.Banked;
    TArray<uint8> Bytes;
    if(!Require(UGameplayStatics::SaveGameToMemory(F.P.Get(),Bytes),TEXT("capture in memory")))return;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!Require(Copy!=nullptr,TEXT("restore")))return;
    SR::Repair(*Copy);
    SR::FPrize Duplicate;
    if(!Require(!FSummit::Settle(*Copy,R.Signed,0,Duplicate,-1,Id,true)&&Copy->Alloy==Paid&&Copy->Owned.Contains(R.Pick)&&
        H::Medals(*Copy)==R.Medals&&!Copy->HighcourtTicket,TEXT("no replay across reload")))return;
    ++R.Reloads;++R.Round;R.Phase=R.Frame=0;
}
#endif
