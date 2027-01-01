#include "Progress.h"

bool UFluxSave::CanFind(int32 Id)const
{
 if(Id<0||Id>=GunCount())return false;
 return AuroraBook::Eligible(JourneyId,Id,false,Level,Gun(Id).Unlock)||Owned.Contains(Id);
}

int32 UFluxSave::DungeonStage(int32 Zone)const
{
 const int32 Id=AuroraBook::Weapon(Zone);
 if(Id<0||!Owned.Contains(Id))return 0;
 if(JourneyId!=1)return GunLevel(Id)>=AuroraBook::OtherMastery?2:1;
 return (DungeonAscended&(1<<Zone))!=0?2:1;
}

void UFluxSave::RepairDungeons()
{
 // Old badges survive expansion. Never grant one from repeats or a stale selection.
 const bool Old=Rolls.Num()==400&&GunXP.Num()==400;
 const bool Prior=Rolls.Num()==448&&GunXP.Num()==448;
 const bool After=Rolls.Num()==480&&GunXP.Num()==480;
 const bool Tide=Rolls.Num()==Archipelago::First&&GunXP.Num()==Archipelago::First;
 const bool Reef=Rolls.Num()==Arsenal::First&&GunXP.Num()==Arsenal::First;
 const bool Atelier=Rolls.Num()==Arsenal::Tide&&GunXP.Num()==Arsenal::Tide;
 if(OriginalAwards||Old||Prior||After||Tide||Reef||Atelier){
  bool Seen[Arsenal::TideModel]{};
  int AtelierModels=0,AtelierGuns=0;
  int FirstModels=0,Models=0,FirstGuns=0,Guns=0,AllGuns=0,AllModels=0,TideGuns=0,TideModels=0,ReefModels=0,ReefGuns=0;
  for(const int Id:Owned)if(Id>=0&&Id<Arsenal::Tide){
   ++AtelierGuns;ReefGuns+=int(Id<Arsenal::First);TideGuns+=int(Id<Archipelago::First);AllGuns+=int(Id<480);Guns+=int(Id<448);FirstGuns+=int(Id<400);
   const int M=Gun(Id).Model;
   if(M>=0&&M<Arsenal::TideModel&&!Seen[M]){++AtelierModels;ReefModels+=int(M<Arsenal::FirstModel);TideModels+=int(M<Archipelago::Fulmar);AllModels+=int(M<57);Models+=int(M<53);FirstModels+=int(Id<400);Seen[M]=true;}
  }
  const int Available=(FirstModels==47?1:0)|(FirstGuns==400?2:0)|(Models==53?4:0)|(Guns==448?8:0)|(AllModels==57?16:0)|(AllGuns==480?32:0)|
       (TideModels==61?64:0)|(TideGuns==512?128:0)|(ReefModels==Arsenal::FirstModel?256:0)|(ReefGuns==Arsenal::First?512:0)|
       (AtelierModels==Arsenal::TideModel?1024:0)|(AtelierGuns==Arsenal::Tide?2048:0);
  // Never infer the easier, older thresholds from a newer save.
  const int Legacy=OriginalAwards>=0&&OriginalAwards<=4095?OriginalAwards:0;
  OriginalAwards=Available&(Old?3:Prior?((Legacy&3)|12):After?((Legacy&15)|48):Tide?((Legacy&63)|192):Reef?((Legacy&255)|768):Atelier?((Legacy&1023)|3072):Legacy);
 }
 if(JourneyId!=1)return;
 DungeonReceipts.SetNumZeroed(AuroraBook::Vaults);
 DungeonAscended&=7;
 for(int Z=0;Z<AuroraBook::Vaults;++Z){
  if(DungeonReceipts[Z]<0)DungeonReceipts[Z]=0;
  if(DungeonReceipts[Z]<2||!Owned.Contains(AuroraBook::Weapon(Z)))DungeonAscended&=~(1<<Z);
 }
}

int32 UFluxSave::DungeonPay(int32 Zone,int32 WinCounter,bool Excellence)
{
 const int Id=AuroraBook::Weapon(Zone);
 if(JourneyId!=1||WinCounter<=0||Id<0||Id>=GunCount()||!GunXP.IsValidIndex(Id)||!Rolls.IsValidIndex(Id))return INDEX_NONE;
 RepairDungeons();
 int32& Paid=DungeonReceipts[Zone];
 if(Paid==MAX_int32||WinCounter!=Paid+1)return INDEX_NONE;
 const bool Repeat=Owned.Contains(Id);
 if(Repeat&&Paid>0&&Excellence)DungeonAscended|=1<<Zone;
 Paid=WinCounter;
 if(!Repeat)Owned.Add(Id);
 auto& R=Rolls[Id];
 const int Grade=R.Quality,A=R.FirstValue,B=R.SecondValue;
 // Escalate this item only. No secondary random roll, reroll or loss of a
 // researched stat, temper, attachment, paint, mastery tier or personal pin.
 const int Floor=Paid>=6?11:Paid>=3?10:Paid>=2?9:6+Zone;
 R.Quality=FMath::Max(Grade,Floor);
 if(!A&&!B){
  constexpr int Primary[]={5,1,3},Secondary[]={4,7,0};
  R.Primary=Primary[Zone];R.Secondary=Secondary[Zone];
 }
 const int Cap=Sounding::Cap(R.Quality,Level);
 auto Raise=[&](int V){return FMath::Max(V,FMath::Min(Cap,FMath::Max(V+3,3+2*R.Quality)));};
 R.FirstValue=Raise(A);R.SecondValue=Raise(B);
 R.ItemLevel=FMath::Max(Level,FMath::Min(100000000,R.ItemLevel+int(Repeat)));
 const int Old=GunXP[Id],Stock=Alloy;
 const int Grant=FMath::Max(240,(20*GunLevel(Id)+60)*(Excellence?3:2));
 GunXP[Id]+=FMath::Min(MAX_int32-Old,Grant);
 GrantAlloy(Repeat?180:90);
 Findings.Push({Id,Wave,VaultTrail::ESource::Dungeon,!Repeat,false,Grade,R.Quality,A,B,R.FirstValue,R.SecondValue,
  R.Primary,R.EffectiveSecondary(),GunXP[Id]-Old,Alloy-Stock,0});
 return Id;
}
