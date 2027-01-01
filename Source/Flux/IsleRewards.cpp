#include "IsleRun.h"
#include "Field.h"
#include "SoundingRules.h"
#include "EdgeFight.h"

int32 UFluxSave::IsleTome(int32 School,int32 Grade,int32 Gain)
{
 // Chart drops never consume the ordinary tome stream, elite cycle or pity.
 // Keep equipped and even unbound catalysts exactly as the operator left them.
 if(!Spellbooks.IsValidIndex(School)||Grade<1||Grade>3||Gain<1)return 0;
 FFluxSpellRecord& Record=Spellbooks[School];
 Record.Grade=FMath::Max(Grade,Record.Grade);
 Record.BookRank+=FMath::Min(MAX_int32-Record.BookRank,1<<(Grade-1));
 int Next=Grade==3?4:1;
 while(Next<3&&CatalystOwned(School,Next))++Next;
 Record.CatalystMask|=1<<Next;
 const int Previous=Record.Experience;
 AwardSpellXP(School,Gain);
 return Record.Experience-Previous;
}

namespace BrassIsles
{
 static_assert(FluxAttire::Cuts==20&&UFluxSave::SchoolCount==8&&EdgeLaw::Families==30);
 bool Ready(const UFluxSave& P,int Track,int Target)
 {
  if(Target<0||Track<Gun||Track>Book)return false;
  if(Track==Gun)return P.CanFind(Target)&&P.GunXP.IsValidIndex(Target)&&P.Rolls.IsValidIndex(Target);
  if(Target>=(Track==Steel?EdgeLaw::Families:Track==Coat?FluxAttire::Cuts:8))return false;
  if(Track==Coat)return P.Attire.Ready();
  if(Track==Steel)return P.Edges.Stock.Num()==EdgeLaw::Count&&P.Edges.XP.Num()==EdgeLaw::Families;
  return P.SpellMK(Target)>0;
 }

 int Pick(const UFluxSave& P,int Track,int Target,int Chart)
 {
  if(!Valid(Chart)||!Ready(P,Track,Target))return -1;
  if(Track==Steel){
   int Best=-1,Priority=-1;
   for(int I=0;I<EdgeLaw::Variants;++I){
    const int Id=Target*EdgeLaw::Variants+I;
    if(EdgeLaw::Lock(Id)>P.Level)continue;
    const int Score=(P.Edges.Owned(Id)?0:1000)+(11-P.Edges.Copies(Id))*16+I;
    if(Score>Priority){Priority=Score;Best=Id;}
   }
   return Best;
  }
  if(Track==Coat){
   int Best=-1,Cost=MAX_int32;
   const int Shift=int(Driftbound::Mix(unsigned(P.CampaignSeed)^Salt^unsigned(Chart))%16u);
   for(int I=0;I<FluxAttire::Count/FluxAttire::Cuts;++I){
    const int Id=FluxAttire::Member(Target,(Shift+I)%16);
    const int Score=(1+P.Attire.Tier(Id))*4096+P.Attire.Experience(Id);
    if(Score<Cost){Cost=Score;Best=Id;}
   }
   return Best;
  }
  return Target;
 }

 FString TargetName(const UFluxSave& P,int Track,int Target)
 {
  if(!Ready(P,Track,Target))return TEXT("Unavailable");
  if(Track==Gun)return P.Gun(Target).Name;
  if(Track==Coat)return ANSI_TO_TCHAR(FluxAttire::Sets[Target]);
  if(Track==Steel)return EdgeText::Family(Target);
  return P.SpellName(Target);
 }

 FString ItemName(const UFluxSave& P,int Track,int Id)
 {
  if(Track==Coat&&FluxAttire::Valid(Id)){
   if(FluxAttire::Ring(Id))return FString(ANSI_TO_TCHAR(FluxAttire::BandNames[FluxAttire::CutOf(Id)]))+TEXT(" ring");
   return FString(ANSI_TO_TCHAR(FluxAttire::Sets[FluxAttire::Set(Id)]))+TEXT(" ")+ANSI_TO_TCHAR(FluxAttire::Location[FluxAttire::SlotOf(Id)]);
  }
  if(Track==Steel&&EdgeLaw::Valid(Id))return EdgeText::Name(Id);
  return TargetName(P,Track,Id);
 }

 FString Claim(UFluxSave& P,int Chart,int Breaks,bool Clean)
 {
  auto& Log=P.Isles;
  if(!CanPay(P,Chart)||P.Level<1||!Ready(P,Log.Track,Log.Target))return {};
  const int Mode=Log.Track,Id=Pick(P,Mode,Log.Target,Chart);
  if(Id<0)return {};
  const int OldRank=Rank(Log.Captures);
  const int Interrupts=FMath::Clamp(Breaks,0,3);
  // Pay on a full room clear, including escorts. The kill itself is never
  // enough. This latch, every item change and the sector advance save together.
  Log.PaidWave=P.Wave;
  Log.Tokens=GuardianHeart::Accrue(Log.Tokens,King(Chart),Interrupts,Clean);
  Log.Flawless=FMath::Clamp(Log.Flawless,0,Log.Captures)+int(Clean);
  Log.Seen=(Log.Seen&4095)|(1<<Chart);
  Log.Captures=FMath::Clamp(Log.Captures,0,MAX_int32-1)+1;
  Log.Breaks=FMath::Clamp(Log.Breaks,0,MAX_int32-Interrupts)+Interrupts;
  const int StepUp=Rank(Log.Captures),XP=Talent(Mode,StepUp);
  const int Old=P.Alloy;
  P.GrantAlloy(Metal(StepUp,Interrupts)+(StepUp>OldRank?40:0));
  const int Paid=P.Alloy-Old;
  int Training=0;
  FString Reward=ItemName(P,Mode,Id);
  if(Mode==Gun){
   auto& R=P.Rolls[Id];
   const bool New=!P.Owned.Contains(Id);
   const int Grade=R.Quality,A=R.FirstValue,B=R.SecondValue;
   if(New){
    P.Owned.Add(Id);
    if(!A&&!B){
     const unsigned Draw=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*0x68790b9u^Salt);
     R.Primary=int(Draw%8u);
     R.Secondary=(R.Primary+1+int((Draw>>9)%7u))%8;
    }
   }
   R.Quality=FMath::Max(Grade,Driftbound::Grade(P.Level,P.Gun(Id).Unlock,Interrupts>=2?3:0));
   R.ItemLevel=FMath::Max(R.ItemLevel,P.Level);
   const int Floor=3+2*R.Quality,Ceiling=Sounding::Cap(R.Quality,P.Level);
   auto Advance=[&](int Before){
    return Before>=Ceiling?Before:FMath::Min(Ceiling,FMath::Max(Before+1+StepUp,Floor));
   };
   R.FirstValue=Advance(A);R.SecondValue=Advance(B);
   Training=FMath::Min(XP,MAX_int32-P.GunXP[Id]);
   P.GunXP[Id]+=Training;
   P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Keep,New,false,Grade,R.Quality,A,B,R.FirstValue,R.SecondValue,
    R.Primary,R.EffectiveSecondary(),Training,Paid,0});
   Reward=FString(P.RarityName(Id))+TEXT(" ")+Reward;
  }else if(Mode==Coat){
   auto& A=P.Attire;
   const int Grade=FMath::Max(A.Tier(Id),FMath::Min(FluxAttire::LevelCap(P.Level),2+(StepUp>=2)+(StepUp>=4)+(Interrupts>=2)));
   A.Stock[Id]=uint8(Grade+1);
   Training=FMath::Max(0,FMath::Min(XP,FluxAttire::XP[FluxAttire::MaxLevel-1]-A.Experience(Id)));
   A.Earned[Id]+=Training;
   A.Update();
   Reward=FString(ANSI_TO_TCHAR(FluxAttire::Grade[Grade]))+TEXT(" ")+Reward;
  }else if(Mode==Steel){
   auto& A=P.Edges;
   const int Before=A.Marks(Log.Target);
   A.Stock[Id]=FMath::Min(11,A.Stock[Id]+1);
   A.Gain(Id,XP);
   Training=A.Marks(Log.Target)-Before;
  }else{
   const int Grade=Log.Captures%6==0||Interrupts==3?3:StepUp>=1||Interrupts?2:1;
   Training=P.IsleTome(Id,Grade,XP);
   Reward=(Grade==3?TEXT("Legendary "):Grade==2?TEXT("Epic "):TEXT("Rare "))+Reward+TEXT(" tome");
  }
  return FString::Printf(TEXT("ISLES  %d   /   %s   /   +%d XP    +%d Alloy%s"),StepUp+1,*Reward,Training,Paid,
   StepUp>OldRank?TEXT("   /   RANK UP"):TEXT(""));
 }

 void FRun::Finish(AField& F)
 {
  if(!Active()||!Engaged||!Defeated||!F.Clear||F.Dead||F.HP<=0||F.Vigil.Active||!F.Trek.Mode(F))return;
  const int K=Kind();
  const int Before=GuardianHeart::Marks(F.P->Isles.Tokens,K);
  const FString Won=Claim(*F.P,Chart,Breaks,Hits==0);
  if(Won.IsEmpty())return;
  Receipt=Won;
  const int After=GuardianHeart::Marks(F.P->Isles.Tokens,K);
  const int Grade=GuardianHeart::Level(After);
  const bool Promoted=GuardianHeart::Level(Before)<Grade;
  const FString Name=ANSI_TO_TCHAR(GuardianHeart::Names[K]);
  Inscription=FString::Printf(TEXT("%s    R%d    /    %d marks%s%s"),*Name,Grade,After,
    Hits==0?TEXT("    /    Unhurt"):TEXT(""),Promoted?(Before?TEXT("    /    RANK UP"):TEXT("    /    NEW")):TEXT(""));
  F.Wait=FMath::Max(F.Wait,4.2f);
 }
}
