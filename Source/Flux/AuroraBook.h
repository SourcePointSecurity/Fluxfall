#pragma once

// Stable IDs. The three dungeon weapons remain normal, fully customizable
// catalogue entries, with a stricter first-acquisition rule in Expedition.
namespace AuroraBook
{
 constexpr int First=400, Variants=8, Models=6, End=First+Variants*Models;
 constexpr int Fanlight=47,Tapper=48,Stoker=49,Longspur=50,Cicada=51,Tine=52;
 constexpr int Sunspoke=407,Counterflow=423,Lockwing=439;
 constexpr int Vaults=3,OtherMastery=100;
 constexpr bool Handles(int Model){return Model>=Fanlight&&Model<=Tine;}
 constexpr bool Gun(int Id){return Id>=First&&Id<End;}
 constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
 constexpr int Zone(int Id){return Id==Sunspoke?0:Id==Counterflow?1:Id==Lockwing?2:-1;}
 constexpr int Weapon(int Z){return Z==0?Sunspoke:Z==1?Counterflow:Z==2?Lockwing:-1;}
 // A first clear can happen with a starter operator. The weapon is
 // permanently unlocked on receipt and grows into its full late-game power.
 constexpr float Attunement(int Journey,int Id,int Level){
  if(Journey!=1||Zone(Id)<0||Level>=120)return 1.f;
  return .68f+.32f*(Level>1?float(Level-1)/119.f:0.f);
 }
 constexpr int Preview(int Id,int Model){return Zone(Id)>=0?100+Zone(Id):Model;}
 constexpr bool Eligible(int Journey,int Id,bool Owned,int Level,int Gate){
  return Owned||(Level>=Gate&&(Journey!=1||Zone(Id)<0));
 }
 #if defined(TEXT)
 inline const TCHAR* Site(int Z){
  return Z==0?TEXT("Heliograph Spire"):Z==1?TEXT("Cinder Bore"):Z==2?TEXT("Dawn Locks"):TEXT("");
 }
 inline const TCHAR* Perk(int Z,bool Ascended){
  if(Z==0)return Ascended?TEXT("Solar Lens"):TEXT("Afterglow");
  if(Z==1)return Ascended?TEXT("Recuperator"):TEXT("Reverse Coil");
  if(Z==2)return Ascended?TEXT("Escort"):TEXT("Airburst");
  return TEXT("");
 }
 inline const TCHAR* Effect(int Z,bool Ascended){
  if(Z==0)return Ascended?TEXT("Echo also hits the original target."):TEXT("Critical hits send a second split.");
  if(Z==1)return Ascended?TEXT("Surge hits restore up to 8 mana."):TEXT("Amber release banks a second pulse.");
  if(Z==2)return Ascended?TEXT("A flak hit grants a 4% shield."):TEXT("Tracking lock fires a flak burst.");
  return TEXT("");
 }
 #endif
}
