#include "Progress.h"

Sounding::FLog UFluxSave::SurveyLog()const
{
 Sounding::FLog Log{SurveyWave,SurveyMask,SurveyPaid};
 Log.Repair(Wave);
 return Log;
}
void UFluxSave::RepairSurvey()
{
 const auto Log=SurveyLog();
 SurveyWave=Log.Sector;SurveyMask=Log.Mask;SurveyPaid=Log.Paid;
}
bool UFluxSave::SurveyScan(int Sector,int Index,bool Practice)
{
 if(Practice||!TempestCampaign||Wave!=Sector||TempestWave!=Wave||TempestPaid>=Wave)return false;
 auto Log=SurveyLog();
 if(!Log.Record(Wave,Index))return false;
 SurveyWave=Log.Sector;SurveyMask=Log.Mask;SurveyPaid=Log.Paid;
 return true;
}
Sounding::FOffer UFluxSave::SurveyOffer(int Kind)const
{
 const auto Log=SurveyLog();
 if(!Log.Open(Wave)||!Sounding::Valid(Kind))return {};
 Sounding::FOffer Draft{Wave,Log.Mask,Kind,Equipped,-1,0,MAX_int32};
 if(Kind==Sounding::Alloy){Draft.Before=Alloy;return Draft;}
 if(Equipped<0||Equipped>=GunCount()||!Owned.Contains(Equipped)||!Rolls.IsValidIndex(Equipped)||!GunXP.IsValidIndex(Equipped))return {};
 if(Kind==Sounding::Mastery){Draft.Before=GunXP[Equipped];return Draft;}
 const auto& R=Rolls[Equipped];
 const bool Second=Kind==Sounding::Secondary;
 Draft.Ceiling=Sounding::Cap(R.Quality,Level);
 Draft.Stat=Second?R.EffectiveSecondary():R.Primary;
 Draft.Before=Second?R.SecondValue:R.FirstValue;
 if(Second&&(R.Quality<2||Draft.Stat==R.Primary))Draft.Ceiling=0;
 return Draft;
}
bool UFluxSave::SurveyGrant(const Sounding::FOffer& Asked,bool Practice)
{
 if(Practice||!TempestCampaign||TempestWave!=Wave||TempestPaid>=Wave)return false;
 auto Log=SurveyLog();
 // Rebuild the complete quote. The caller cannot submit a custom magnitude,
 // stale gun, prior scan count or different version of a trait.
 if(!Log.Commit(Wave,Asked,SurveyOffer(Asked.Kind)))return false;
 switch(Asked.Kind){
  case Sounding::Primary: Rolls[Equipped].FirstValue=Asked.After();break;
  case Sounding::Secondary: Rolls[Equipped].SecondValue=Asked.After();break;
  case Sounding::Mastery: GunXP[Equipped]=Asked.After();break;
  case Sounding::Alloy: Alloy=Asked.After();break;
  default:return false;
 }
 SurveyPaid=Log.Paid;
 return true;
}
