#include "PursuitLoot.h"
#include "Field.h"
#include "BossBrands.h"

namespace PursuitLoot
{
namespace
{
 struct FWin
 {
  int Id=INDEX_NONE,Tier=0,Alloy=0,Mastery=0,XP=0,Sparks=0;
  bool New=false,Full=false,Promotion=false;
 };
 bool Pay(UFluxSave& P,int Kind,int Breaks,FWin& Win,bool Storm=false,bool Relay=false,int Grounds=0)
 {
  if(!HuntBrand::Valid(Kind)||Breaks<0||P.Wave<2||P.PursuitWave>=P.Wave||
     P.ReadOnly()||P.JourneyId<0||P.JourneyId>2||(P.JourneyId==1&&!Driftbound::Signed(P)))return false;
  if(Storm&&P.Wave<(P.JourneyId==1?10:17))return false;
  if(Grounds<0||(Relay&&(!Storm||P.Wave<17||P.JourneyId!=1)))return false;
  if(P.HuntRanks.Num()!=2||P.HuntFitted.Num()!=P.GunCount()||
     !P.GunXP.IsValidIndex(P.Equipped)||!P.Owned.Contains(P.Equipped))return false;
  const int OldLevel=P.Level,OldAlloy=P.Alloy,OldXP=P.GunXP[P.Equipped];
  FWin W;
  const auto Route=Kind==1?VaultTrail::ESource::Furnaceback:VaultTrail::ESource::Rayvolt;
  W.Full=FBossBrands::Tier(P,Kind)==3;
  const auto Gift=HuntBrand::Reward(P.Wave,Breaks,W.Full,Storm,Relay,Grounds);
  W.Id=P.RollLoot(true,Route,Gift.Minimum);
  if(W.Id<0)return false;
  P.PursuitWave=P.Wave;
  W.Tier=P.HuntRanks[Kind-1]=FMath::Min(3,FBossBrands::Tier(P,Kind)+1);
  const auto* Entry=P.Findings.At(0);
  W.New=Entry&&Entry->Id==W.Id&&Entry->Fresh;
  // A new weapon carries the trophy. An upgraded duplicate always respects
  // the build its owner selected, including an intentionally empty socket.
  if(W.New)P.HuntFitted[W.Id]=uint8(Kind);
  W.XP=Gift.XP;P.XP+=W.XP;
  if(P.XP>=P.NextXP()){
   P.XP-=P.NextXP();
   P.Level=FMath::Min(100000000,P.Level+1);
  }
  P.GrantAlloy(Gift.Alloy);
  W.Sparks=P.GrantStudySparks(Gift.Sparks)+(Entry?Entry->Sparks:0);
  P.AwardMastery(Gift.Mastery);
  W.Alloy=P.Alloy-OldAlloy;
  W.Mastery=P.GunXP[P.Equipped]-OldXP;W.Promotion=P.Level>OldLevel;
  Win=W;
  return true;
 }
}
void Claim(AField& F,int32 Species,int32 Breaks,FVector At)
{
 if(!F.P||!F.Ready||F.HP<=0||F.Dead||F.Clear||F.Wait>0||F.Practice||
    F.Proof.Active||F.Proof.Leaving||F.Story||F.Showcase||F.HasBoss||!F.BossPending||
    !FBossPact::Eligible(F)||At.ContainsNaN()||!F.Pursuers.Victory||F.Pursuers.Kind!=Species||
    F.Pursuers.Wave!=F.P->Wave||F.Pursuers.FinalBreaks!=Breaks)return;
 auto& P=*F.P;
 if(P.JourneyId==1&&(!F.Trek.Mode(F)||F.Trek.Pending||F.Trek.Room!=P.Wave))return;
 if(P.JourneyId==2&&(!F.Swarm.Active(F)||F.Swarm.District!=P.Wave||F.Swarm.Clock.Rest||F.Swarm.Clock.Surge!=1))return;
 FWin W;
 const bool Storm=F.Pursuers.Stormfront;
 const bool Relay=F.Pursuers.Convergence;
 const int Grounds=Relay?F.Pursuers.Grounds:0;
 if(!Pay(P,Species,Breaks,W,Storm,Relay,Grounds))return;
 const bool Chain=Relay&&HuntBrand::Precision(Breaks,Grounds);
 const int Bond=F.Pets.Credit(F,true,Storm,Relay,Chain);
 F.Brands.Bind(F);
 F.Prize(W.Id,At);
 F.ToastTime=FMath::Max(3.25f,F.ToastTime);
 F.Brands.Notice=FString::Printf(TEXT("%s    /    %s  %d    /    %s"),
    Relay?(Chain?TEXT("Convergence   /   Precision"):TEXT("Convergence")):
    Storm?(Breaks>0?TEXT("Stormfront   /   Weak point"):TEXT("Stormfront")):Breaks>0?TEXT("Weak point bonus"):TEXT("Hunt won"),
    FBossBrands::Name(Species),W.Tier,
    W.New?TEXT("Fitted"):W.Full?TEXT("Mastered"):TEXT("Forge > RT / P"));
 F.Brands.Detail=FString::Printf(TEXT("+%d alloy     +%d XP     +%d mastery     +%d sparks%s"),
    W.Alloy,W.XP,W.Mastery,W.Sparks,W.Promotion?TEXT("     Level up"):TEXT(""));
 if(Storm)
 {
  F.Brands.Detail=FString::Printf(TEXT("+%d alloy   +%d XP   +%d mastery   +%d sparks"),W.Alloy,W.XP,W.Mastery,W.Sparks);
  if(Bond>0)F.Brands.Detail+=FString::Printf(TEXT("   +%d bond"),Bond);
  if(W.Promotion)F.Brands.Detail+=TEXT("   Level up");
 }
 F.Brands.NoticeUntil=F.Age+(Storm?5.0f:4.1f);
 // The stamp, trophy and new roll share one commit, before the next attack.
 F.Store();
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Continuity.h"
namespace PursuitLoot
{
struct FHuntBank final:FFluxStorage
{
 int32 Mode=0;
 TArray<uint8> Data[2];
 int32 Journey()const override{return Mode;}
 EFluxRead Read(int32 Id,TArray<uint8>& Bytes)override{
  if(Id<0||Id>1)return EFluxRead::Unreadable;
  Bytes=Data[Id];return Bytes.Num()?EFluxRead::Present:EFluxRead::Missing;
 }
 bool Write(int32 Id,const TArray<uint8>& Bytes)override{
  if(Id<0||Id>1)return false;
  Data[Id]=Bytes;return true;
 }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHuntPurseTest,"Flux.Hunts.Permanent",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FHuntPurseTest::RunTest(const FString&)
{
 int Paid=0,New=0,Duplicate=0,Mastered=0,Bonus=0,Rolls=0;
 constexpr int Stages[]={2,3,5,6,9,10,13,14,17,18,49,50,129,130};
 for(int Mode=0;Mode<3;++Mode)for(int Full=0;Full<=1;++Full){
  FHuntBank File;File.Mode=Mode;
  auto* P=FFluxContinuity::Load(File);
  if(!P||P->ReadOnly()||P->JourneyId!=Mode)return false;
  P->CampaignSeed=757+Mode+Full*30;
  P->Level=Full?800:16;
  P->HuntFitted.Empty();P->HuntRanks.Empty();
  if(!FFluxContinuity::Store(*P,File))return false;
  P=FFluxContinuity::Load(File);if(!P)return false;
  if(!TestTrue(TEXT("1.0 default repair"),P->HuntRanks.Num()==2&&P->HuntFitted.Num()==P->GunCount()&&
    !P->HuntRanks[0]&&!P->HuntRanks[1]&&!P->PursuitWave))return false;
  if(Full){
   P->Level=1200; // Hold every level-gated item before testing duplicate compensation.
   for(int I=0;I<P->GunCount();++I)if(P->CanFind(I))P->Owned.AddUnique(I);
  }
  FWin Invalid;
  if(Pay(*P,1,1,Invalid))return false;
  for(int Step=0;Step<int(UE_ARRAY_COUNT(Stages));++Step){
   const int Kind=1+Step%2,Wave=Stages[Step],Breaks=(Step+Mode)%4;
   P->Wave=Wave;
   if(Mode==1&&!Driftbound::Signed(*P)){
    if(Pay(*P,Kind,Breaks,Invalid)||!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
   }
   const int OldWorker=P->Equipped;
   const int OldKills=P->Kills,OldBoss=P->BossKills,OldWave=P->EliteRewardWave;
   const int OldSeals=P->TrekSeals,OldSwarm=P->SwarmPaidWave;
   const int OldTier=FBossBrands::Tier(*P,Kind);
   P->XP=P->NextXP()-6;
   const int Level=P->Level;
   if(Step==13){P->Alloy=MAX_int32-9;P->GunXP[P->Equipped]=MAX_int32-6;}
   if(Full&&Step>1)for(int Id:P->Owned)P->HuntFitted[Id]=uint8(3-Kind);
   const auto OldSockets=P->HuntFitted;
   if(Pay(*P,0,1,Invalid)||Pay(*P,3,1,Invalid)||Pay(*P,Kind,-1,Invalid))return false;
   FWin W;
   if(!TestTrue(TEXT("earned once"),Pay(*P,Kind,Breaks,W)))return false;
   const auto* R=P->Findings.At(0);
   const int Minimum=HuntBrand::Grade(Wave,Breaks);
   const auto Key=Kind==1?VaultTrail::ESource::Furnaceback:VaultTrail::ESource::Rayvolt;
   const auto Expected=HuntBrand::Reward(Wave,Breaks,OldTier==3);
   if(!TestTrue(TEXT("inventory and XP"),R&&W.Id>=0&&P->Owned.Contains(W.Id)&&W.Tier==FMath::Min(OldTier+1,3)&&
    W.Full==(OldTier==3)&&P->PursuitWave==Wave&&R->Source==Key&&R->Id==W.Id&&W.New==R->Fresh&&
    P->Rarity(W.Id)==R->NewGrade&&R->NewGrade>=Minimum&&W.XP==Expected.XP&&W.Promotion&&
    P->Level==Level+1&&P->XP==Expected.XP-6&&W.Alloy>=0&&W.Mastery>=0&&W.Sparks>=0&&
    P->HuntFitted[W.Id]==(W.New?Kind:OldSockets[W.Id])))return false;
   if(!TestTrue(TEXT("no stolen objectives"),P->Kills==OldKills&&P->BossKills==OldBoss&&P->Wave==Wave&&
    P->EliteRewardWave==OldWave&&P->SwarmPaidWave==OldSwarm&&P->TrekSeals==OldSeals&&
    P->Equipped==OldWorker))return false;
   const int OldMoney=P->Alloy;
   const auto Ranks=P->HuntRanks;
   const auto Sockets=P->HuntFitted;
   if(Pay(*P,3-Kind,Breaks,Invalid)||P->Alloy!=OldMoney)return false;
   if(!FFluxContinuity::Store(*P,File))return false;
   P=FFluxContinuity::Load(File);
   if(!TestTrue(TEXT("resume without second payment"),P&&P->JourneyId==Mode&&P->PursuitWave==Wave&&
      P->HuntRanks==Ranks&&P->HuntFitted==Sockets&&P->Rarity(W.Id)>=Minimum&&!Pay(*P,Kind,Breaks,Invalid)))return false;
   ++Paid;
   if(W.New)++New;else ++Duplicate;
   Mastered+=W.Full;Bonus+=Breaks>0;
  }
  P->HuntFitted[0]=250;P->HuntRanks[0]=-1;P->HuntRanks[1]=9;P->HuntFitted[1]=1;
  if(!FFluxContinuity::Store(*P,File))return false;
  P=FFluxContinuity::Load(File);if(!P)return false;
  if(P->HuntFitted[0]||P->HuntFitted[1]||P->HuntRanks[0]!=0||P->HuntRanks[1]!=3)return false;
  // Every weapon accepts either earned brand. The weapons and grades remain intact.
  P->HuntRanks[0]=3;
  for(int Id=0;Id<P->GunCount();++Id){
   for(int K=1;K<=2;++K){
    P->HuntFitted[Id]=uint8(K);
    if(FBossBrands::Worn(*P,Id)!=K)return false;
    ++Rolls;
   }
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Hunt loot times=%d new=%d copies=%d maxed=%d breaks=%d sockets=%d"),Paid,New,Duplicate,Mastered,Bonus,Rolls);
 return TestTrue(TEXT("all branches"),Paid==84&&New>0&&Duplicate>=40&&Mastered==48&&Bonus>=60&&Rolls==UFluxSave::GunCount()*12);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStormPrizeTest,"Flux.Hunts.StormfrontPayouts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FStormPrizeTest::RunTest(const FString&)
{
 int Wins=0,Maximum=0,GoodPet=0,Drills=0;
 for(int Wave:{2,9,10,16,17,48,128,99999})for(int Rank:{0,1,2,3})for(int Cut=0;Cut<=7;Cut++)
 {
  const auto A=HuntBrand::Reward(Wave,Cut,Rank==3);
  const auto B=HuntBrand::Reward(Wave,Cut,Rank==3,true);
  const int Delta=Wave>=10?1:0;
  if(B.Minimum!=A.Minimum+Delta||B.Minimum>7||B.Alloy!=A.Alloy+60*Delta||
     B.XP!=A.XP+48*Delta||B.Mastery!=A.Mastery+150*Delta||B.Sparks!=A.Sparks+2*Delta)return false;
  ++Drills;
 }
 for(int Mode=0;Mode<3;++Mode)for(int Partner=0;Partner<=FieldPet::Count;++Partner)
 {
  FHuntBank File;File.Mode=Mode;
  auto* P=FFluxContinuity::Load(File);
  if(!P||P->JourneyId!=Mode||P->ReadOnly())return false;
  P->CampaignSeed=757+Partner+Mode*8;
  P->Level=18;P->PetSlot=Partner;
  FieldPet::Repair(*P);
  P->Wave=Mode==1?9:16;
  if(Mode==1&&!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
  FWin W;
  if(Pay(*P,1,1,W,true))return false;
  for(int Stage=0;Stage<6;++Stage)
  {
   const int Wave=Stage==0?(Mode==1?10:17):Stage==1?21:Stage==2?49:Stage==3?51:Stage==4?129:131;
   P->Wave=Wave;
   const int Kind=Stage%2+1;
   const int Cuts=Stage==0?0:Stage;
   if(Mode==1&&!Driftbound::Signed(*P)&&!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
   const int Learned=FBossBrands::Tier(*P,Kind);
   const auto Bonus=HuntBrand::Reward(Wave,Cuts,Learned==3,true);
   const auto OldRank=P->Level;
   P->XP=0;
   if(!Pay(*P,Kind,Cuts,W,true)||P->Level!=OldRank||P->XP!=Bonus.XP||
      W.Mastery<Bonus.Mastery||W.Alloy<Bonus.Alloy||W.Sparks<Bonus.Sparks||
      P->Rarity(W.Id)<Bonus.Minimum||!P->Owned.Contains(W.Id)||P->PursuitWave!=Wave)return false;
   const auto Award=FieldPet::Credit(*P,true,true);
   if(Partner)
   {
    if(Award.Gain!=64||Award.Id!=Partner||FieldPet::XP(*P,Partner)!=(Stage+1)*64)return false;
    for(int I=1;I<=FieldPet::Count;++I)
     if(I!=Partner&&FieldPet::XP(*P,I)!=(Stage+1)*8)return false;
    ++GoodPet;
   }else if(Award.Gain||Award.Promotion())return false;
   if(Bonus.Minimum==7)++Maximum;
   const int Actual=P->Rarity(W.Id);
   const auto Before=P->PetXP;
   if(!FFluxContinuity::Store(*P,File))return false;
   P=FFluxContinuity::Load(File);
   if(!P||P->PetXP!=Before||P->PursuitWave!=Wave||P->Rarity(W.Id)!=Actual||
      Pay(*P,Kind,Cuts,W,true)||Pay(*P,Kind,Cuts,W,false))return false;
   ++Wins;
  }
  // A resting partner stops at bond four. A maxed active partner stays capped.
  P->PetSlot=1;
  P->PetXP[0]=FieldPet::MaxXP-12;P->PetXP[1]=FieldPet::Threshold(4)-1;
  if(FieldPet::Credit(*P,true,true).Gain!=12||FieldPet::Credit(*P,true,true).Gain||
     P->PetXP[0]!=FieldPet::MaxXP||P->PetXP[1]!=FieldPet::Threshold(4))return false;
 }
 UE_LOG(LogTemp,Display,TEXT("Stormfront payouts wins=%d pets=%d eclipse=%d curves=%d"),Wins,GoodPet,Maximum,Drills);
 constexpr int Modes=3,Choices=FieldPet::Count+1;
 return TestTrue(TEXT("Stormfront rewards for solo and each partner in all three modes"),
  Wins==Modes*Choices*6&&GoodPet==Modes*FieldPet::Count*6&&Maximum==Modes*Choices*2&&Drills==256);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRelayPrizeTest,"Flux.Hunts.ConvergencePayouts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FRelayPrizeTest::RunTest(const FString&)
{
 int Wins=0,Top=0,Precision=0,Pet=0;
 for(int Player=0;Player<=FieldPet::Count;++Player)
 for(int Pattern=0;Pattern<4;++Pattern)
 {
  FHuntBank File;File.Mode=1;
  auto* P=FFluxContinuity::Load(File);
  if(!P||P->ReadOnly()||P->JourneyId!=1)return false;
  P->CampaignSeed=757+2*Player;
  P->Level=29;
  P->PetSlot=Player;FieldPet::Repair(*P);
  P->Wave=16;
  if(!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
  FWin W;
  if(Pay(*P,1,1,W,true,true,1))return false;
  const int Cut=Pattern==1?0:Pattern==0?1:3;
  const int Hit=Pattern==1?2:Pattern==0?0:Pattern-1;
  const bool Chain=Pattern>0;
  int Trial=0;
  for(int Wave:{18,37,58,77,98,117,139,157})
  {
   P->Wave=Wave;
   if(!Driftbound::Signed(*P)&&!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
   const int K=Trial%2+1;
   const auto Plain=HuntBrand::Reward(Wave,Cut,FBossBrands::Tier(*P,K)==3,true);
   const int Floor=Plain.Minimum+int(Chain);
   const int OldRank=P->Level;
   P->XP=P->NextXP()-10;
   if(Pay(*P,K,Cut,W,false,true,Hit)||Pay(*P,K,Cut,W,true,true,-1))return false;
   if(!Pay(*P,K,Cut,W,true,true,Hit)||W.Id<0||W.XP!=Plain.XP+(Chain?28:20)||
     P->Level!=OldRank+1||!W.Promotion||P->XP!=W.XP-10||P->Rarity(W.Id)<Floor||
     W.Sparks<Plain.Sparks+(Chain?3:2)||W.Alloy<Plain.Alloy+(Chain?120:80)||
     W.Mastery<Plain.Mastery+(Chain?330:210))return false;
   const auto Up=FieldPet::Credit(*P,true,true,true,Chain);
   if(Up.Gain!=(Player?(Chain?96:88):0))return false;
   const auto Bonds=P->PetXP;
   const int N=P->Roll(W.Id).Serial;
   if(!FFluxContinuity::Store(*P,File))return false;
   P=FFluxContinuity::Load(File);
   if(!P||P->PetXP!=Bonds||P->PursuitWave!=Wave||P->Rarity(W.Id)<Floor||
      Pay(*P,K,Cut,W,true,true,Hit)||Pay(*P,3-K,Cut,W,true)||P->Roll(W.Id).Serial!=N)return false;
   ++Trial;++Wins;Top+=int(Floor==8);Precision+=int(Chain);Pet+=int(Player!=0);
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Convergence pay wins=%d precision=%d zenith=%d pets=%d"),Wins,Precision,Top,Pet);
 constexpr int Choices=FieldPet::Count+1;
 return TestTrue(TEXT("Four encounter patterns per partner and solo"),
  Wins==32*Choices&&Precision==24*Choices&&Top==4*Choices&&Pet==32*FieldPet::Count);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHuntMechanicsTest,"Flux.Hunts.Meters",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FHuntMechanicsTest::RunTest(const FString&)
{
 int Runs=0;
 for(const int Hz:{20,30,60,90,120,144,240})for(int Tier=1;Tier<=3;++Tier)
 for(int K=1;K<=2;++K)for(int Mask=0;Mask<16;++Mask){
  HuntBrand::FMeter M;M.Fit(K,Tier);
  const float Dt=1.f/Hz;
  for(int J=0;J<4;++J){
   const bool Hit=M.Hit(J*Dt,true,J!=0,(Mask&(1<<J))!=0);
   if(!Hit)continue;
   if(!TestTrue(TEXT("input gap"),J>=1&&!M.Charge&&M.Lock>1))return false;
   break;
  }
  const float Timeout=M.Lock;
  if(!TestTrue(TEXT("triggered"),Timeout>1&&M.Active(.3f)==(K==1)))return false;
  M.Fit(3-K,Tier);
  if(M.Active(.3f)||M.Lock!=Timeout||M.Hit(.5f,true,false,true)||M.Charge)return false;
  if(M.Hit(Timeout,true,false,false)||M.Charge!=1)return false;
  M.Step(Timeout+3.21f);
  if(M.Charge)return false;
  M.Fit(1,Tier);
  if(M.Hit(11,false,false,true)||M.Hit(12,false,true,true)||!M.Hit(13,true,true,true))return false;
  M.Fit(2,Tier);
  if(M.Hit(17,false,false,false)||M.Hit(18,false,true,false)||!M.Hit(19,true,true,false))return false;
  ++Runs;
 }
 int Windows=0;
 for(int Wave=1;Wave<=1024;++Wave)for(int Strong=0;Strong<2;++Strong){
  const bool Warden=Strong!=0;
  const int Rounds=BossPact::Windows(Wave,Warden);
  const int Need=BossPact::Crits(Wave,Warden);
  if(BossPact::Extra(Wave,Warden)<1.17f||BossPact::Extra(Wave,Warden)>1.951f||
     BossPact::Delay(Wave,Warden)<1.65f||BossPact::Delay(Wave,Warden)>2.36f)return false;
  if(Wave>1&&BossPact::Extra(Wave,Warden)<BossPact::Extra(Wave-1,Warden))return false;
  if(BossPact::Storm(757,Wave,0)==BossPact::Storm(757,Wave,1))return false;
  for(int Dirty=-1;Dirty<Rounds;++Dirty){
   BossPact::FScore S;S.Goal=Rounds;
   for(int I=0;I<Rounds;++I){
    S.Start(Need);S.Start(Need);
    if(S.Placed!=I+1||S.Clean())return false;
    S.Tagged=Dirty==I;
    for(int C=1;C<=Need;++C)if(S.Hit()!=(!S.Tagged&&C==Need))return false;
    S.End(true);S.End(false);
   }
   if(S.Clean()!=(Rounds>0&&Dirty<0)||S.Resolved!=Rounds)return false;
   ++Windows;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Brand meters runs=%d and pact paths=%d"),Runs,Windows);
 return TestEqual(TEXT("all frame rates"),Runs,672);
}
}
#endif
