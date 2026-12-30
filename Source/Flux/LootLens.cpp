#include "LootLens.h"
#include "Field.h"
#include "EdgeFight.h"

namespace FluxLootLens
{
 bool Improved(const Drop& Item){
  return !Item.Fresh&&(Item.NewGrade>Item.Grade||Item.NextA>Item.A||Item.NextB>Item.B);
 }
 bool Ordinary(const Drop& Item){
  return Item.Source==VaultTrail::ESource::Foe&&!Item.Ordered;
 }
 FEvent Classify(const UFluxSave& P,const Drop& Item){
  const int Id=Item.Id;
  if(Id<0||Id>=P.GunCount())return {false,false,false,false,false,false,false,-1};
  return {Item.Fresh,!Item.Fresh&&Item.NewGrade>Item.Grade,!Item.Fresh&&(Item.NextA>Item.A||Item.NextB>Item.B),
   Id==P.Isles.Pin||Id==P.FocusGun,
   FluxMastery::Gun(P.Calling(),P.Gun(Id).Model),Id==P.Equipped||P.Roll(Id).Favorite,Item.Ordered,Item.NewGrade};
 }
 FMatch Check(const UFluxSave& P,FPolicy Plan,const Drop& Item){
  return Judge(Plan,Classify(P,Item),Ordinary(Item),Item.Training>0);
 }
 int Subject(const UFluxSave& P,int Route){
  if(Route==Firearm)return P.Equipped;
  if(Route==Edge)return P.Edges.Worn();
  if(Route==One||Route==Two)return P.SpellSlot(Route-One);
  return INDEX_NONE;
 }
 FString Recipient(const UFluxSave& P,int Route,int Id){
  if(Route==Firearm&&Id>=0&&Id<P.GunCount())return P.Gun(Id).Name;
  if(Route==Edge&&EdgeLaw::Valid(Id))return EdgeText::Family(EdgeLaw::Family(Id));
  if((Route==One||Route==Two)&&Id>=0&&Id<P.SchoolCount)return P.SpellName(Id);
  return TEXT("Off");
 }
 const TCHAR* Reason(int Which){
  static const TCHAR* const Label[]={TEXT("First copy"),TEXT("Rarity up"),TEXT("Trait up"),TEXT("Watchlist"),
   TEXT("Class fit"),TEXT("Equipped or starred"),TEXT("Requested"),TEXT("Rarity floor")};
  return Which>=0&&Which<Filters?Label[Which]:TEXT("Standard");
 }
 const TCHAR* ModeLabel(int Mode){
  return Mode==Quiet?TEXT("Quiet"):Mode==Priority?TEXT("Highlight"):TEXT("Classic");
 }
 const TCHAR* RouteLabel(int Route){
  static const TCHAR* const Names[]={TEXT("Off"),TEXT("Held gun"),TEXT("Melee family"),TEXT("Left spell"),TEXT("Right spell")};
  return Names[Fix(Route,Two)];
 }
 void Share(UFluxSave& P,Drop& Item){
  auto& S=P.Priorities;
  if(!Ordinary(Item)||Item.Fresh||P.ReadOnly()||P.Bench.Loan||Item.Id<0||Item.Id>=P.GunCount()||
   !P.Rolls.IsValidIndex(Item.Id)||!P.Owned.Contains(Item.Id)||Item.RollNo<=0||Item.RollNo<=S.LastCredit||
   Item.RollNo!=P.Roll(Item.Id).Serial)return;
  const FTransfer Award=Preview(S.Read(),S.Credit,true,false,Improved(Item));
  if(!Award.Value)return;
  const int Route=Award.Route;
  const int To=Subject(P,Route);
  int Extra=0;
  if(Route==Firearm&&P.GunXP.IsValidIndex(To)&&P.Owned.Contains(To)){
   Extra=Bounded(P.GunXP[To],Award.XP,MAX_int32);
   P.GunXP[To]+=Extra;
  }else if(Route==Edge&&EdgeLaw::Valid(To)&&P.Edges.Owned(To)){
   const int Which=EdgeLaw::Family(To);
   const int Former=P.Edges.Marks(Which);
   if(Award.XP>0)P.Edges.Gain(To,Award.XP);
   Extra=FMath::Clamp(P.Edges.Marks(Which)-Former,0,Award.XP);
  }else if((Route==One||Route==Two)&&To>=0&&To<P.SchoolCount){
   const int Former=P.SpellCareerXP(To);
   if(Award.XP>0)P.AwardSpellXP(To,Award.XP);
   Extra=FMath::Clamp(P.SpellCareerXP(To)-Former,0,Award.XP);
  }
  S.Credit=Retained(Award,Extra>0);
  S.LastCredit=Item.RollNo;
  if(Extra>0&&S.Awards<MAX_int32)++S.Awards;
  Item.Subject=To;Item.Teacher=Route;Item.Training=Extra;
  Item.Steps=Extra||!Award.Due()?Award.Value:S.Credit-Award.Prior;
  Item.After=S.Credit;
 }
 FString Detail(const UFluxSave& P,const Drop& Item){
  if(Item.Training>0)return FString::Printf(TEXT("+%d XP  %s    /    %d of 4"),Item.Training,*Recipient(P,Item.Teacher,Item.Subject),Item.After);
  if(Item.Teacher!=Off&&!Item.Steps)return TEXT("Training full   /   Choose a new item in Vault");
  if(Item.Teacher!=Off)return FString::Printf(TEXT("%s    /    %d of 4    /    +%d Alloy"),RouteLabel(Item.Teacher),Item.After,Item.Alloy);
  return P.DropDetail(Item.Id);
 }
 FToast Receipt(const UFluxSave& P,int Id){
  FToast Out;
  const auto* Item=P.Findings.At(0);
  if(!Item||Id!=Item->Id||!P.Rolls.IsValidIndex(Id)||Item->RollNo<=0||Item->RollNo!=P.Roll(Id).Serial)return Out;
  const auto Plan=P.Priorities.Read();
  Out.Match=Check(P,Plan,*Item);
  Out.Applies=Out.Match.Active()||Item->Teacher!=Off||(!Item->Fresh&&!Improved(*Item)&&!Item->Ordered);
  if(!Out.Applies||Out.Match.Quieted)return Out;
  const TCHAR* Tag=Item->Ordered?TEXT("REQUEST"):Item->Fresh?TEXT("NEW"):Improved(*Item)?TEXT("UPGRADE"):TEXT("REPEAT");
  if(Out.Match.Active()){
   if(Out.Match.Label==Marked)Tag=TEXT("WATCH");
   else if(Out.Match.Label==Affinity)Tag=TEXT("CLASS");
   else if(Out.Match.Label==Patron)Tag=TEXT("KIT");
  }
  Out.Title=FString::Printf(TEXT("%s%s  /  %s  /  %s"),Out.Match.Active()?TEXT("* "):TEXT(""),Tag,P.RarityName(Id),P.Gun(Id).Name);
  Out.Color=Out.Match.Active()?FLinearColor(.36f,1.f,.83f):P.LootColor(Id);
  Out.Line=Detail(P,*Item);
  return Out;
 }
}
