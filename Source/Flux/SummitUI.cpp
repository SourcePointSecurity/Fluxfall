#include "Summit.h"
#include "Field.h"
#include "Highcourt.h"
#include "Type.h"
#include "SummitPlan.h"
#include "Engine/Canvas.h"

namespace SummitDesk
{
 static const TCHAR* Names[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
 static const TCHAR* Foes[]={TEXT("The Nacre"),TEXT("The Anvil"),TEXT("The Weaver")};
 static const TCHAR* Crests[]={TEXT("Pearlsight"),TEXT("Furnace"),TEXT("Starcoil")};
 static const TCHAR* Powers[]={
  TEXT("Aim down sights. A hit from 12 m or more trims the longest spell cooldown by 2s."),
  TEXT("Hit within 7 m for a shield worth 8% of max health. Caps at 25%."),
  TEXT("Land a gun hit within 4s of a spell to restore up to 16 mana.")};
 static const TCHAR* Pools[]={TEXT("Precision and shards"),TEXT("Heavy and scatter"),TEXT("Burst and energy")};
 static const TCHAR* Grades[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary"),
  TEXT("Mythic"),TEXT("Astral"),TEXT("Eclipse"),TEXT("Zenith"),TEXT("Polaris"),TEXT("Aurum"),TEXT("Aurora")};
 static const TCHAR* Rank[]={TEXT("Ascent"),TEXT("Rival"),TEXT("Apex")};
 static const TCHAR* Thanks[]={TEXT("Pearlsight   /   Spell trim"),TEXT("Furnace   /   Shield"),TEXT("Starcoil   /   Mana")};
}

FString FSummit::Title()const
{
 if(Pair.Active())return FString::Printf(TEXT("TANDEM    /    %s"),SummitDesk::Rank[Order.Threat]);
 return FString::Printf(TEXT("SUMMIT    /    %s"),SummitDesk::Rank[Order.Threat]);
}

FString FSummit::Aim(const AField& F)const
{
 return FString::Printf(TEXT("%s   /   %s or higher"),F.P->Gun(Order.Weapon).Name,
  SummitDesk::Grades[Pair.Active()?Pair.Grade():SummitRules::Grade(Order.Zone,Order.Threat,Order.Stars,Seals.Count())]);
}

FVector FSummit::Site(int I)const
{
 return SummitPlan::Seal(Order.Zone,I);
}

FString FSummit::Brief(const AField& F)const
{
 if(F.Dead)return TEXT("Retry Summit");
 if(Pair.Active()&&!F.Clear)return Pair.Brief(F);
 if(F.Clear)return Paid?TEXT("Summit won"):TEXT("Returning");
 if(Seals.Mask==7)return TEXT("All seals   +1 step");
 if(Seals.Site>=0)return FString::Printf(TEXT("Stand here   %.1fs"),FMath::Max(.1f,.8f-Seals.Time));
 const FVector P=F.GetActorLocation();
 FVector Delta=FVector::ZeroVector;
 for(int I=0;I<3;++I){
  if(Seals.Lit(I))continue;
  const FVector D=Site(I)-P;
  if(Delta.IsNearlyZero()||D.SizeSquared2D()<Delta.SizeSquared2D())Delta=D;
 }
 const auto Local=FRotator(0,F.GetControlRotation().Yaw,0).UnrotateVector(Delta);
 const TCHAR* Label=FMath::Abs(Local.Y)>FMath::Abs(Local.X)?(Local.Y<0?TEXT("left"):TEXT("right")):
  Local.X<0?TEXT("behind"):TEXT("ahead");
 return FString::Printf(TEXT("Seal %s   %d m"),Label,FMath::CeilToInt(float(Delta.Size2D()*.01)));
}

bool FSummit::Feedback(const AField& F)const
{
 return Notify>F.Age&&F.P->PeakCrest>0&&F.P->PeakCrest<=3;
}

FString FSummit::Hint(const AField& F)const
{
 if(Pair.Active())return Pair.Hint();
 if(Feedback(F))return SummitDesk::Thanks[F.P->PeakCrest-1];
 if(Seals.Mask==7)return TEXT("All seals banked");
 return FString::Printf(TEXT("%d/3   Optional seals"),Seals.Count());
}

FString FSummit::Outcome()const
{
 if(!Paid)return TEXT("No award. Returning to junction");
 if(Pair.Active())return Pair.Outcome();
 const int Clears=Order.Prior+int(Order.Prior<MAX_int32);
 FString Perk;
 if(Clears==1)Perk=FString::Printf(TEXT("%s unlocked   /   Equip on Summit board"),SummitDesk::Crests[Order.Zone]);
 else if(Clears==3||Clears==6)Perk=FString::Printf(TEXT("%s   /   Now every %ds"),SummitDesk::Crests[Order.Zone],SummitRules::CrestDelay(Clears));
 else if(Loot.Duplicate)Perk=TEXT("Duplicate   /   Spell study");
 else Perk=TEXT("New weapon   /   Added to armory");
 return FString::Printf(TEXT("%s    /    Polaris %d/6"),*Perk,Loot.Stars);
}

FString FSummit::Promise()const
{
 if(Pair.Active())return Pair.Promise();
 const int Gain=SummitRules::Earn(Order.Threat,Seals.Count());
 if(Order.Stars+Gain>=6)return TEXT("Win   /   Polaris guaranteed");
 return FString::Printf(TEXT("Polaris   %d/6    +%d on win"),Order.Stars,Gain);
}

void FSummit::Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const
{
 if(Pair.Review){Pair.Board(Hud,F,Canvas);return;}
 const auto& P=*F.P;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ice(.35f,.92f,1.f),Gold(1.f,.63f,.25f),Lime(.53f,.99f,.66f),Violet(.78f,.61f,1.f);
 const FLinearColor Pale(.93f,.97f,1),Grey(.53f,.67f,.81f),Dark(.006f,.012f,.023f),
  Base(.014f,.029f,.049f),Edge(.056f,.105f,.16f),Focus(.025f,.057f,.09f);
 const FLinearColor Hues[]={Ice,Gold,Violet};
 const auto Color=Hues[Row];
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Ink){
  Hud.DrawRect(Ink,L+X*U,T+Y*U,W*U,H*U);
 };
 auto Label=[&](const FString& S,float X,float Y,float Height,FLinearColor Ink,bool Center=false){
  FluxText(&Canvas,S,L+X*U,T+Y*U,Height*U,Ink,Center);
 };
 Hud.DrawRect(FLinearColor(.001f,.004f,.011f,.96f),0,0,float(Canvas.SizeX),float(Canvas.SizeY));
 Label(TEXT("PVE EXPEDITION     /     OPTIONAL DETOUR"),64,24,17,Color);
 Label(TEXT("Summit"),61,42,43,Pale);
 Box(280,35,605,54,Focus);Box(280,35,4,54,Color);
 Label(TEXT("L3 / T    Tandem    /    Bring two machine allies"),300,40,19,Color);
 Label(TEXT("Available after one win here. Retry on defeat."),300,66,16,Grey);
 Label(FString::Printf(TEXT("CH %d   /   KEEP %d"),Driftbound::Trip(P.Wave),Driftbound::Leg(P.Wave)+1),1075,37,21,Pale,true);
 Label(FString::Printf(TEXT("LV %d"),P.Level),1075,65,17,Color,true);

 const int Wins=SummitRules::Wins(P,Row),Bank=SummitRules::Stars(P,Row);
 const bool Available=SummitRules::Unlocked(P.Wave,Row);
 const bool Ready=SummitRules::CanEnter(P,Row,Risk,Pick);
 for(int I=0;I<3;++I){
  const float X=62+I*389.f;
  const bool Focused=Row==I,Unlocked=SummitRules::Unlocked(P.Wave,I);
  const auto Ink=Hues[I];
  Box(X,104,377,116,Focused?Ink:Edge);Box(X+2,106,373,112,Focused?Focus:Base);
  if(Focused)Box(X,104,377,4,Ink);
  const int Clears=SummitRules::Wins(P,I);
  Label(FString::Printf(TEXT("%02d    %s"),I+1,Focused?TEXT("SELECTED"):Unlocked?TEXT("OPEN"):TEXT("LOCKED")),X+19,119,16,Ink);
  Label(SummitDesk::Names[I],X+18,143,26,Pale);
  Label(Unlocked?FString::Printf(TEXT("%d wins    /    Polaris %d of 6"),Clears,SummitRules::Stars(P,I)):
   FString::Printf(TEXT("Finish chapter %d"),I+1),X+19,181,17,Unlocked?Grey:Gold);
  if(P.PeakCrest==I+1)Label(TEXT("WORN"),X+321,120,16,Lime,true);
  // Each crest reads by silhouette. Keep the same stroke at all screen sizes.
  const float CX=X+322,CY=161;
  auto Stroke=[&](float A,float B,float D,float E){
   Hud.DrawLine(L+(CX+A)*U,T+(CY+B)*U,L+(CX+D)*U,T+(CY+E)*U,Ink,2.6f*U);
  };
  if(I==0){
   // A pearl framed by the outer shell.
   for(float S:{-1.f,1.f}){
    Stroke(0,-14,S*17,-11);Stroke(S*17,-11,S*21,-3);
    Stroke(S*21,-3,S*7,14);Stroke(S*7,14,0,14);
    Stroke(0,-6,S*6,1);Stroke(S*6,1,0,8);
   }
  }else if(I==1){
   // Anvil and rising sparks.
   Stroke(-21,-5,21,-5);Stroke(-10,2,10,2);Stroke(-15,14,15,14);
   for(float S:{-1.f,1.f}){
    Stroke(S*21,-5,S*7,3);Stroke(S*7,3,S*14,14);Stroke(S*7,-10,S*11,-16);
   }
   Stroke(0,-10,0,-18);
  }else{
   // Two crossing constellations.
   for(float S:{-1.f,1.f}){
    Stroke(0,-17,S*6,0);Stroke(S*6,0,0,17);
    Stroke(S*22,0,0,-6);Stroke(S*22,0,0,6);
   }
  }
 }

 Box(62,234,484,264,Base);Box(558,234,659,264,Base);
 const int Foe=Highcourt::Summit(Row,Face());
 Label(Foe>=0?Highcourt::Title(Foe):FString(SummitDesk::Foes[Row]),82,246,Foe>=0?24:26,Pale);
 Label(FString::Printf(TEXT("RIVAL   %d / 4"),Face()+1),448,254,16,Color,true);
 for(int I=0;I<4;++I){
  const bool Selected=I==Face();
  const float X=82+I*112.f;
  Box(X,289,106,37,Selected?Color:Edge);
  Label(I==3?TEXT("Apex II"):SummitDesk::Rank[I],X+53,297,16,Selected?Dark:Pale,true);
 }
 Label(FString::Printf(TEXT("Boss HP +%d%%   /   Up to %d guards   /   Tempest %d"),SummitRules::Extra(Row,Risk),SummitRules::Adds(Row,Risk),F.ChallengeTier),82,337,17,Grey);
 if(!Available)Label(FString::Printf(TEXT("Locked until you finish chapter %d"),Row+1),82,369,19,Gold);
 else if(Risk>SummitRules::Rank(Wins))
  Label(FString::Printf(TEXT("Need %d %s here   /   %d earned"),SummitRules::Need(Risk),Risk==1?TEXT("win"):TEXT("wins"),Wins),82,369,19,Gold);
 else if(!Ready)Label(TEXT("No eligible reward yet"),82,369,19,Gold);
 else Label(Foe>=0?FString(TEXT("Counter   /   "))+Highcourt::Counter(Foe):FString(TEXT("Ready   /   Standard attack patterns")),82,369,18,Lime);
 Box(82,405,442,2,Edge);
 Label(TEXT("Optional    /    Stand on each seal for 0.8s"),82,417,17,Pale);
 Label(TEXT("Each adds 15 XP and 15 Alloy on victory."),82,443,17,Grey);
 Label(TEXT("All three add one extra Polaris step."),82,468,17,Color);

 Label(FString::Printf(TEXT("%s    /    Own or meet gun level"),SummitDesk::Pools[Row]),580,248,17,Color);
 Label(FString::Printf(TEXT("%d / %d"),int(Pick>=0)+Index,Offers.Num()),1156,248,16,Grey,true);
 if(Pick>=0){
  const auto Prize=SummitRules::Offer(P,Row,Risk,Pick,0);
  Label(P.Gun(Pick).Name,579,276,27,Pale);
  const bool Pin=P.Owned.Contains(Pick)&&P.Roll(Pick).Favorite;
  Label(AuroraBook::Zone(Pick)>=0?FString(Pin?TEXT("PIN / DUNGEON"):TEXT("DUNGEON")):FString::Printf(TEXT("%sLV %d"),Pin?TEXT("PIN    /    "):TEXT(""),P.Gun(Pick).Unlock),1121,281,18,Pin?Gold:Grey,true);
  const auto Floor=SummitDesk::Grades[Prize.Floor];
  Label(Prize.Duplicate?FString::Printf(TEXT("%s  >  %s     /     %s floor     /     MK %d"),P.RarityName(Pick),SummitDesk::Grades[Prize.Grade],Floor,P.GunLevel(Pick)):
   FString::Printf(TEXT("New weapon     /     %s guaranteed"),Floor),580,317,18,Prize.Grade==9?Ice:Gold);
  Label(FString::Printf(TEXT("+%d gun XP      +%d Alloy      +%d XP"),Prize.WeaponXP,Prize.Metal,Prize.OperatorXP),580,346,18,Pale);
  Label(Prize.Duplicate?TEXT("Includes repeat bonus. Both equipped spells gain up to 100 XP."):
   TEXT("Gear stays yours. Finding it early adds the repeat bonus."),580,373,16,Grey);
 }
 const int Earned=SummitRules::Earn(Risk,0),Due=SummitRules::Due(Bank,Risk);
 for(int I=0;I<6;++I){
  const float X=580+I*103.f;
  Box(X,409,96,10,I<Bank?Pale:I<Bank+Earned?Color:Edge);
  if(I>=Bank&&I<Bank+Earned)Box(X+2,411,92,6,Base);
 }
 const FString Forecast=Due==1?TEXT("Guaranteed next win"):FString::Printf(TEXT("Within %d wins"),Due);
 Label(FString::Printf(TEXT("Polaris   %d / 6     +%d per win     /     %s"),Bank,Earned,*Forecast),580,433,18,Pale);
 Label(TEXT("At six, earn Polaris or keep better. Extra steps carry over."),580,464,17,Grey);

 Box(62,510,1155,81,Focus);Box(62,510,5,81,Color);
 Label(FString::Printf(TEXT("%s    /    %s"),SummitDesk::Crests[Row],!Wins?TEXT("Win here to unlock"):P.PeakCrest==Row+1?TEXT("Worn"):TEXT("Available")),82,518,19,Color);
 Label(SummitDesk::Powers[Row],82,552,17,Pale);
 const int Cool=SummitRules::CrestDelay(Wins);
 Label(FString::Printf(TEXT("Every %ds    /    Expedition only"),Cool),1000,521,18,Grey,true);
 Label(Wins>=6?TEXT("Crest mastered"):FString::Printf(TEXT("%ds at %d wins"),Cool-2,Wins<3?3:6),1000,550,17,Grey,true);
 if(F.SaveFail)Label(TEXT("Save failed. Check disk space before leaving."),640,598,17,Gold,true);
 else if(Warn>0)Label(Help,640,598,17,Gold,true);
 else if(TandemRun::Clears(P,Row))
  Label(TandemRun::Best(P,Row)==12?TEXT("Wear this crest to display your perfected gauntlet trophy."):
    TEXT("Wear the crest for a gauntlet trophy. Earn three gold links on Apex for its perfected finish."),640,598,17,Ice,true);
 Label(TEXT("Left / Right    District        Up / Down    Rival        LB / RB  or  Q / E    Target        Y / F    Next pin"),640,631,18,Grey,true);
 Label(FString::Printf(TEXT("A / Enter    %s             X / R    %s              B / Esc    Back to route"),
  Ready?TEXT("Deploy"):TEXT("Requirements"),P.PeakCrest==Row+1?TEXT("Remove crest"):TEXT("Wear crest")),640,664,20,Color,true);
}
