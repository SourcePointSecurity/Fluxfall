#include "SectorReport.h"
#include "KeepReceipt.h"
#include "ConvoyGiants.h"
#include "SaltVow.h"
#include "Engine/Texture2D.h"
#include "CrewPanel.h"

namespace FluxPageInk
{
 const FLinearColor Background(.003f,.008f,.017f),Slate(.010f,.026f,.045f),Indigo(.019f,.047f,.073f),
   Line(.043f,.112f,.158f),Gold(1,.643f,.203f),Sea(.17f,.917f,.803f),Paper(.92f,.97f,1.f),
   Soft(.53f,.711f,.81f),Alert(1.f,.32f,.23f),Selected(.027f,.113f,.157f);
}

void FSectorReport::Collect(AField& F)
{
 using namespace FluxPageInk;
 auto& Lines=Lists[Summary];
 auto Add=[&](FString Kind,FString Value,FLinearColor Mark){
  if(Value.IsEmpty())return;
  for(const auto& Prior:Lines)if(Prior.Name==Value)return;
  Lines.Add(FLine{MoveTemp(Kind),MoveTemp(Value),{},{},Mark});
 };
 Add(TEXT("TARGET"),F.IsleRun.Receipt,Gold);
 Add(TEXT("HEART"),F.IsleRun.Inscription,Sea);
 Add(TEXT("CROWNFALL"),F.Trek.Crown.Receipt,Gold);
 if(FSwarmRun::Active(F)){
  const auto& Swarm=F.Swarm;
  Add(TEXT("SWARM"),FString::Printf(TEXT("+%d alloy    /    Supplies %d of 2    /    Best district %d"),
   Swarm.Gift,Swarm.Claims,F.P->SwarmBest),Gold);
 }
 if(F.P&&F.P->JourneyId>=0&&F.P->JourneyId<3){
  const auto D=F.P->TempestDraft();
  const int Level=F.P->Level,Unlocked=Tempest::Highest(Level);
  if(D.ActiveWave==Room&&D.PaidWave==Room){
   const int Due=Tempest::Rules(D.Tier).Bounty;
   if(D.Suspended)Add(TEXT("TEMPEST"),TEXT("Tier reduced    /    Clear bonuses suspended this district"),Gold);
   else if(Due>F.FinalBounty&&D.Sparks>=Tempest::SparkLimit)
    Add(TEXT("WALLET"),FString::Printf(TEXT("Wallet full    /    %d of %d bounty Sparks fit"),F.FinalBounty,Due),Gold);
   if(F.FinalBounty>0)
    Add(TEXT("BOUNTY"),FString::Printf(TEXT("Tier %d    /    +%d sparks"),F.ChallengeTier,F.FinalBounty),Gold);
   Add(TEXT("STATION"),F.FieldPosts.MeritReceipt(),F.FieldPosts.Merit.Added?Gold:Sea);
   if(D.SelectedTier!=D.Tier||D.Suspended){
    if(D.SelectedTier>0)
     Add(TEXT("NEXT"),FString::Printf(TEXT("Tier %d    /    Clear for up to %d Sparks"),D.SelectedTier,
       Tempest::Rules(D.SelectedTier).Bounty),Sea);
    else Add(TEXT("NEXT"),TEXT("Standard difficulty    /    Choose a tier in the Workshop"),Sea);
   }
   if(Unlocked>Tempest::Highest(StartLevel))
    Add(TEXT("UNLOCKED"),FString::Printf(TEXT("Tier %d    /    Armory > RT / P to schedule"),Unlocked),Gold);
   else if(D.Tier>0&&D.SelectedTier==D.Tier&&!D.Suspended&&Unlocked>D.Tier&&D.Sparks<Tempest::SparkLimit)
    Add(TEXT("AVAILABLE"),FString::Printf(TEXT("Tier %d    /    Up to %d Sparks    /    Armory > RT / P"),
      Unlocked,Tempest::Rules(Unlocked).Bounty),Soft);
   else if(!D.Suspended&&D.SelectedTier==D.Tier&&Unlocked<Tempest::TierCount&&
           (D.Tier>0||Level>=Tempest::Rules(Unlocked+1).Level-3))
    Add(TEXT("TEMPEST"),FString::Printf(TEXT("Tier %d at level %d    /    Armory > RT / P"),Unlocked+1,
      Tempest::Rules(Unlocked+1).Level),Soft);
  }
 }
 if(F.P)Add(TEXT("MANTLES"),F.Ward.Kit.Relay.Earned(VictoryMantles::Ledger(*F.P)),Gold);
 Add(TEXT("PINNED"),PinnedGoal,Gold);
 if(F.Opening.Giants.Settled)Add(TEXT("CONVOY"),ConvoyGiants::Receipt(F.Opening.Giants),Sea);
 if(F.Opening.Vow.Settled)Add(TEXT("SALT VOW"),SaltVow::Receipt(F.Opening.Vow),Gold);
 FluxKeepReport::Common(F,Add);
 if(F.Trek.Mode(F)&&F.Trek.Arch.Award>0)
  Add(TEXT("GATES"),FString::Printf(TEXT("%d / 3 gates     +%d Gunsmith springs"),F.Trek.Arch.Run.Count(),F.Trek.Arch.Award),Gold);
 if(F.Trek.Mode(F)&&F.HasBoss&&!F.Trek.Receipt.IsEmpty()){
  const bool Loom=F.Trek.Room>=4&&F.Trek.Room<=16&&F.Trek.Room==4*SpellLoom::Keeps(*F.P);
  if(Loom)Add(TEXT("SPELL LOOM"),FString::Printf(TEXT("%d / 9 pieces     Menu / M  >  LT / L  >  Loadouts  >  R3 / G"),SpellLoom::Count(SpellLoom::Keeps(*F.P))),Sea);
  Add(TEXT("BOSS RELICS"),TEXT("Menu / Tab   >   Armory   >   X / R"),Soft);
  Add(TEXT("ROUTE ATLAS"),TEXT("Menu / M at the next junction"),Soft);
 }
 if(Lines.IsEmpty()){
  if(!Lists[Finds].IsEmpty()){
   const auto& Best=Lists[Finds][0];Add(Best.Kind,Best.Name+TEXT("    /    ")+Best.Result,Best.Ink);
  }
  if(!Lists[Study].IsEmpty()){
   const auto& Best=Lists[Study][0];Add(Best.Kind,Best.Name+TEXT("    /    ")+Best.Result+TEXT("    /    ")+Best.Detail,Best.Ink);
  }
 }
 if(Lines.IsEmpty())Add(TEXT("CHECKPOINT"),TEXT("District secured. Your loadout carries forward."),Sea);
}

bool FSectorReport::Draw(AFluxHUD& Hud,AField& F,UCanvas& C)const
{
 if(!Visible(F))return false;
 using namespace FluxPageInk;
 const UFluxSave& P=*F.P;
 const float S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 if(S<=0)return false;
 const float X=(C.SizeX-1280*S)*.5f,Y=(C.SizeY-720*S)*.5f;
 auto Box=[&](float A,float B,float W,float H,FLinearColor Color){
  Hud.DrawRect(Color,X+A*S,Y+B*S,W*S,H*S);
 };
 static TWeakObjectPtr<UFont> Face;
 if(!Face.IsValid())Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
 UFont* Font=Face.IsValid()?Face.Get():GEngine->GetLargeFont();
 auto Word=[&](const FString& Str,float A,float B,float Size,float Width,FLinearColor Color,bool Middle=false){
  if(Str.IsEmpty())return;
  const float Scale=Size/FMath::Max(1.f,Font->GetMaxCharHeight());
  int32 W=0,H=0;
  UCanvas::ClippedStrLen(Font,Scale,Scale,W,H,FStringView(Str));
  const float Fit=Size*FMath::Min(1.f,Width/FMath::Max(1.f,float(W)));
  FluxText(&C,Str,X+(A+(Middle?Width*.5f:0.f))*S,Y+(B+(Size-Fit)*.5f)*S,Fit*S,Color,Middle);
 };
 const bool Isle=F.IsleRun.Active(),Trek=F.Trek.Mode(F),Keep=Trek&&F.HasBoss;
 const auto& Mouse=F.Pointer;
 const auto& Data=Lists[Tab];
 const FLine* SelectedLine=Data.IsValidIndex(Row)?&Data[Row]:nullptr;
 const int Id=SelectedLine?SelectedLine->Gun:-1;
 const bool AllowPin=Reading&&Id>=0&&P.Rolls.IsValidIndex(Id)&&P.Owned.Contains(Id)&&!P.ReadOnly();
 const bool Pinned=AllowPin&&P.Rolls[Id].Favorite;
 const int Rank=BrassIsles::Rank(P.Isles.Captures);
 const int Next=BrassIsles::Milestone(Rank);
 Hud.DrawRect(FLinearColor(.0015f,.006f,.013f,.69f),0,0,C.SizeX,C.SizeY);
 Box(74,42,1132,636,Background);
 Box(74,42,1132,4,Sea);Box(74,42,335,4,Gold);
 Box(74,46,1132,99,Slate);
 const bool Horde=FSwarmRun::Active(F);
 Word(FString::Printf(TEXT("%s     /     %s  %02d"),Horde?TEXT("ENDLESS  SWARM"):Trek?TEXT("PVE  EXPEDITION"):TEXT("CAMPAIGN"),
  Trek||Horde?TEXT("DISTRICT"):TEXT("SECTOR"),Room),102,61,16,515,Sea);
 Word(Horde?(F.Opening.Siege.Enabled?TEXT("Nine waves cleared"):TEXT("Three surges cleared")):Isle?TEXT("Guardian defeated"):Keep?(F.Trek.Plan.Start==10?TEXT("Chapter complete"):TEXT("Keep secured")):TEXT("Sector secured"),99,81,43,517,Paper);
 const int Kills=FMath::Max(0,P.Kills-StartKills),Alloy=P.Alloy-StartAlloy;
 auto Number=[&](int I,const FString& Value,const FString& Label,FLinearColor Hue){
  const float A=628.f+142*I;
  Box(A-13,67,1,55,Line);
  Word(Value,A,62,29,122,Hue);Word(Label,A,102,14,122,Soft);
 };
 Number(0,FString::FromInt(Kills),TEXT("DEFEATS"),Paper);
 Number(1,FString::Printf(TEXT("+%d"),TotalXP),TEXT("OPERATOR XP"),Sea);
 Number(2,FString::Printf(TEXT("%+d"),Alloy),TEXT("NET ALLOY"),Gold);
 Number(3,FString::FromInt(New),TEXT("NEW ITEMS"),Paper);
 Box(100,164,298,397,Slate);
 Box(100,164,298,3,Isle?Gold:Sea);
 if(UTexture2D* Pic=Isle?BrassIsles::Desk::Portrait(F.IsleRun.Kind()):Crew::Picture(P.Hero)){
  if(Isle)Hud.DrawTexture(Pic,X+101*S,Y+167*S,296*S,227*S,0,.061f,1,.876f);
  else Hud.DrawTexture(Pic,X+150*S,Y+167*S,198*S,227*S,0,0,1,1);
 }
 if(Isle){
  Box(110,178,137,28,Background);
  Word(FString::Printf(TEXT("%d / 3 BREAKS"),F.IsleRun.Breaks),119,183,15,119,Gold,true);
 }
 Box(100,394,298,57,Indigo);
 Word(Isle?F.IsleRun.Boss():P.CallingName(),115,399,22,271,Paper);
 Word(Isle?F.District:FString::Printf(TEXT("Class rank %d    /    %s"),P.ClassRank(),P.SpecName()),116,427,15,267,Isle?Gold:Sea);
 Word(FString::Printf(TEXT("LEVEL %d"),P.Level),116,467,17,116,Paper);
 Word(P.Level>StartLevel?TEXT("LEVEL UP"):FString::Printf(TEXT("%d / %d XP"),P.XP,P.NextXP()),253,468,16,131,P.Level>StartLevel?Gold:Soft);
 Box(116,495,265,6,Line);
 Box(116,495,265*FMath::Clamp(float(P.XP)/FMath::Max(1,P.NextXP()),0.f,1.f),6,Sea);
 const FString Goal=Isle?FString::Printf(TEXT("Isles %d    /    %s"),Rank+1,Rank>StartRank?TEXT("Rank up"):Next?
  *FString::Printf(TEXT("%d to next rank"),Next-P.Isles.Captures):TEXT("Top payout")):
   FString::Printf(TEXT("%d upgrades     /     %d alloy"),Upgrades,P.Alloy);
 Word(Goal,116,518,17,265,Isle?Gold:Paper);
 const TCHAR* Titles[]={TEXT("Rewards"),TEXT("Equipment"),TEXT("Training")};
 for(int J=0;J<Pages;++J){
  const float L=421+252*J;
  const bool Hover=Mouse.Over(L,164,245,42);
  Box(L,164,245,42,J==Tab?Sea:Hover?Selected:Indigo);
  Word(FString::Printf(TEXT("%s    %02d"),Titles[J],Lists[J].Num()),L+8,174,19,229,J==Tab?Background:Paper,true);
 }
 const int First=(Row/Rows)*Rows;
 if(Data.IsEmpty()){
  Word(Tab==Study?TEXT("No new training XP this round."):TEXT("No item changes this round."),440,303,22,700,Paper,true);
  Word(TEXT("Equipped items and previous progress carry forward."),440,341,17,700,Soft,true);
 }
 for(int J=0;J<Rows&&Data.IsValidIndex(First+J);++J){
  const auto& Item=Data[First+J];const float Top=216+J*49;
  const bool Current=Reading&&Row==First+J,Hover=Reading&&Mouse.Over(421,Top,749,47);
  Box(421,Top,749,47,Current?Selected:Hover||J%2==0?Indigo:Slate);
  Box(421,Top+5,Current?6:3,37,Current?Sea:Item.Ink);
  if(Tab==Summary){
   Word(Item.Kind,438,Top+14,15,133,Item.Ink);
   Word(Item.Name,581,Top+12,18,576,First+J==0?Item.Ink:Paper);
  }else{
   const bool Star=Item.Gun>=0&&P.Rolls.IsValidIndex(Item.Gun)&&P.Rolls[Item.Gun].Favorite;
   Word(Item.Kind,436,Top+14,15,112,Item.Ink);
   Word(Item.Name,550,Top+11,19,188,Paper);
   Word(Item.Result,745,Top+13,17,103,Item.Ink);
   Word(Item.Detail,856,Top+14,16,284,Paper);
   if(Star)Word(TEXT("*"),1145,Top+11,25,17,Gold);
  }
 }
 const bool Warn=F.SaveFail||P.ReadOnly();
 if(Warn)Word(P.ReadOnly()?TEXT("Read only. Progress will be lost on exit."):TEXT("Save failed. Check free space before leaving."),423,528,17,596,Alert);
 else if(Reading)Word(TEXT("LB / RB   Q / E    Tabs       Up / Down    Select       LT / RT    Page"),425,528,16,595,Soft);
 else if(Isle)Word(TEXT("Equip at your next contract    /    Brass Isles   >   R3 / R"),425,527,17,590,Sea);
 else Word(Horde?TEXT("Next    /    Swarm continues in a new district"):Keep?TEXT("Next    /    Contract board"):Trek?TEXT("Next    /    Expedition continues"):TEXT("Next    /    New sector"),425,527,18,590,Soft);
 if(Reading&&Data.Num()>1){
  const TCHAR* Dir[]={TEXT("Up"),TEXT("Down")};
  for(int I=0;I<2;++I){
   const float A=1031+73*I;
   Box(A,517,65,42,Mouse.Over(A,517,65,42)?Selected:Indigo);
   Word(Dir[I],A+3,528,16,59,Paper,true);
  }
 }
 Box(100,579,1077,1,Line);
 auto Button=[&](float A,float W,const FString& Name,FLinearColor Hue,bool Filled){
  const bool Bright=Filled||Mouse.Over(A,600,W,49);
  Box(A,600,W,49,Bright?Hue:Indigo);
  Word(Name,A+10,613,19,W-20,Bright?Background:Hue,true);
 };
 Button(100,298,Reading?TEXT("Y / V    Resume timer"):TEXT("Y / V    Review loot"),Sea,true);
 if(AllowPin)Button(421,263,Pinned?TEXT("X / F    Unfavorite"):TEXT("X / F    Favorite gun"),Gold,false);
 if(Reading){
  Word(Data.Num()?FString::Printf(TEXT("%02d / %02d     Paused"),Row+1,Data.Num()):FString(TEXT("Paused")),710,614,17,229,Gold,true);
 }else{
  Word(FString::Printf(TEXT("Continuing in %.1f s"),F.Wait),423,602,16,495,Soft);
  Box(423,632,499,5,Indigo);
  Box(423,632,499*FMath::Clamp(F.Wait/FMath::Max(.1f,Duration),0.f,1.f),5,Gold);
 }
 Button(964,213,TEXT("A / Enter    Next"),Sea,false);
 return true;
}
