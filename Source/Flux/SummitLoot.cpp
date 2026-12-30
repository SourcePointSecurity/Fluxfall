#include "Summit.h"
#include "Highcourt.h"
#include "Progress.h"
#include "SoundingRules.h"

bool FSummit::Settle(UFluxSave& P,const SummitRules::FOrder& Attempt,int32 Marks,SummitRules::FPrize& Receipt,int32 TeamGold,int32 Diadem,bool Medal)
{
 // Validate the entire ticket before the first change. The ticket is consumed
 // in the same profile as the results, in one ordinary Continuity checkpoint.
 const int Z=Attempt.Zone,Id=Attempt.Weapon;
 if(!TandemRun::Authorized(P,Attempt,Marks,TeamGold)||!P.PeakWins.IsValidIndex(Z)||!P.PeakStars.IsValidIndex(Z)||
    !P.GunXP.IsValidIndex(Id)||!P.Rolls.IsValidIndex(Id))return false;
 Receipt=SummitRules::Offer(P,Z,Attempt.Threat,Id,Marks);
 TandemRun::Record(P,Attempt,TeamGold,Receipt);
 SummitRules::Close(P);
 P.PeakStars[Z]=Receipt.Stars;
 if(P.PeakWins[Z]<MAX_int32)++P.PeakWins[Z];
 if(!Receipt.Duplicate)P.Owned.Add(Id);
 auto& R=P.Rolls[Id];
 const int Old=R.Quality,A=R.FirstValue,B=R.SecondValue;
 R.Quality=FMath::Max(R.Quality,Receipt.Grade);
 if(!A&&!B){
  const unsigned Key=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*0xbb384c63u);
  R.Primary=int(Key%8u);
  R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
 }
 R.ItemLevel=FMath::Max(P.Level,FMath::Min(100000000,R.ItemLevel+int(Receipt.Duplicate)));
 // Upgrade in place. Never replace research, sockets, signatures or pins.
 const int Minimum=3+2*R.Quality,Limit=Sounding::Cap(R.Quality,P.Level);
 auto Lift=[&](int Value){return FMath::Max(Value,FMath::Min(Limit,FMath::Max(Minimum,Value+1+Marks)));};
 R.FirstValue=Lift(A);R.SecondValue=Lift(B);
 P.GunXP[Id]+=Receipt.WeaponXP;
 P.GrantAlloy(Receipt.Metal);
 // Sign and consume the first-clear bonus in the same payout. Both the
 // victory card and Recent now use this exact receipt, even on a replay.
 if(Highcourt::Peak(Diadem)&&Diadem==Highcourt::Summit(Z,Attempt.Threat)&&P.HighcourtTicket==Diadem+1&&
    !P.Bench.Loan&&!P.ReadOnly())Receipt.Metal+=Highcourt::Collect(P,Diadem,Medal);
 P.HighcourtTicket=0;
 P.XP+=Receipt.OperatorXP;
 while(P.XP>=P.NextXP()){
  P.XP-=P.NextXP();if(P.Level<100000000)++P.Level;
 }
 if(Receipt.Duplicate){
  P.AwardSpellXP(P.SpellSlot(0),100);
  P.AwardSpellXP(P.SpellSlot(1),100);
 }
 P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Summit,!Receipt.Duplicate,false,Old,R.Quality,A,B,
  R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Receipt.WeaponXP,Receipt.Metal,0});
 return true;
}
