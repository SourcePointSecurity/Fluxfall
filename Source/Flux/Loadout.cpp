#include "Loadout.h"
#include "SpellEvolutionRules.h"
#include "SpellVerseRules.h"
#include "GunLegacyRules.h"
#include "Wake.h"
#include "Field.h"
#include "Hero.h"
#include "FluxGlassHUD.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectGlobals.h"

const TCHAR* FLoadoutRules::Name(int32 Label)
{
 static const TCHAR* Names[]={TEXT("Patrol"),TEXT("Boss hunt"),TEXT("Storm"),TEXT("Rescue"),
  TEXT("Scout"),TEXT("Marksman"),TEXT("Vanguard"),TEXT("Control"),
  TEXT("Pack leader"),TEXT("Breach"),TEXT("Speed"),TEXT("Experiment")};
 static_assert(UE_ARRAY_COUNT(Names)==Labels);
 return Names[Label>=0&&Label<Labels?Label:0];
}

bool FLoadoutRules::Valid(const FFluxPreset& B)
{
 return B.Version==Version&&B.Label>=0&&B.Label<Labels&&B.Ranks.Num()==Entries&&
  (B.Outfit.IsEmpty()||FluxAttire::ValidKit(B.Outfit.GetData(),B.Outfit.Num()))&&
  (B.PathCode==INDEX_NONE||SlipPaths::Legal(B.PathCode))&&
  (B.BenchCode==INDEX_NONE||BenchRules::Shape(B.BenchCode))&&
  (B.LegacyWord==INDEX_NONE||GunLegacy::Valid(B.LegacyWord))&&
  (B.CraftWord==INDEX_NONE||FluxFieldcraft::Shape(B.CraftWord))&&
  ((B.CallingId==INDEX_NONE&&B.CallingCode==INDEX_NONE&&(B.CallingFocus==INDEX_NONE||B.CallingFocus==0))||
   (FluxClasses::Valid(B.CallingId)&&FluxClasses::Base(B.CallingId)==B.Spec&&
    FluxClasses::Legal(B.CallingCode,FluxClasses::Budget)&&
    (B.CallingFocus==INDEX_NONE||FluxClasses::CleanFocus(B.CallingCode,B.CallingFocus)==B.CallingFocus)))&&
  ((B.EdgeId==INDEX_NONE&&B.EdgeCode==INDEX_NONE)||(EdgeLaw::Valid(B.EdgeId)&&EdgeLaw::Legal(B.EdgeCode)))&&
  (B.EdgeRoute==INDEX_NONE||(EdgeLaw::Valid(B.EdgeId)&&EdgeArts::Valid(B.EdgeRoute)))&&
  (B.LensCode==INDEX_NONE||Lens::Legal(B.LensCode))&&
  (B.WakeCode==INDEX_NONE||Wakecraft::Valid(B.WakeCode))&&
  (B.LoomCode==INDEX_NONE||SpellLoom::Valid(B.LoomCode))&&
  (B.InlayCode==INDEX_NONE||CrewPairings::Canonical(B.InlayCode))&&
  (B.MoonCode==INDEX_NONE||MoonBond::Choice(B.MoonCode))&&
  Crew::Valid(B.Hero)&&B.Spec>=0&&B.Spec<3&&B.Gun>=0&&B.Gun<UFluxSave::GunCount()&&
  ((B.PlateId==UndertowPlate::Legacy&&B.PlateStyle==0)||
   UndertowPlate::CanFit(B.PlateId,B.PlateStyle,UndertowPlate::Cap))&&
  B.PrismCode>=INDEX_NONE&&B.PrismCode<=24&&
  (B.Scion==INDEX_NONE||B.Scion==0||(FluxRelic::Valid(B.Relic)&&FluxRelic::Valid(B.Scion)&&B.Relic!=B.Scion))&&
  B.Relic>=0&&B.Relic<=FluxRelic::Count&&(B.Trait==INDEX_NONE||Tempest::ValidTrait(B.Trait))&&
  B.Focus>=INDEX_NONE&&B.Focus<UFluxSave::SchoolCount&&B.First>=0&&B.First<UFluxSave::SchoolCount&&B.Second>=0&&B.Second<UFluxSave::SchoolCount&&B.First!=B.Second&&
  (B.EvolveA==INDEX_NONE||SpellEvo::Legal(B.EvolveA))&&
  (B.EvolveB==INDEX_NONE||SpellEvo::Legal(B.EvolveB))&&
  (B.VerseA==INDEX_NONE||FluxVerses::Valid(B.VerseA))&&
  (B.VerseB==INDEX_NONE||FluxVerses::Valid(B.VerseB))&&
  B.CoreA>=0&&B.CoreA<UFluxSave::CatalystCount&&B.CoreB>=0&&B.CoreB<UFluxSave::CatalystCount;
}

void FLoadoutRules::Repair(UFluxSave& P)
{
 P.Presets.SetNum(Slots);
 for(int32 I=0;I<Slots;++I){
  auto& B=P.Presets[I];
  if(B.PathCode!=INDEX_NONE&&!SlipPaths::Legal(B.PathCode))B.PathCode=INDEX_NONE;
  if(B.LensCode!=INDEX_NONE&&!Lens::Legal(B.LensCode))B.LensCode=INDEX_NONE;
  if(B.EdgeRoute!=INDEX_NONE&&(!EdgeLaw::Valid(B.EdgeId)||!EdgeArts::Valid(B.EdgeRoute)))B.EdgeRoute=INDEX_NONE;
  if(!MoonBond::Choice(B.MoonCode))B.MoonCode=INDEX_NONE;
  if(P.JourneyId!=1||!Wakecraft::Valid(B.WakeCode))B.WakeCode=INDEX_NONE;
  if(P.JourneyId!=1||!SpellLoom::Valid(B.LoomCode))B.LoomCode=INDEX_NONE;
  if(P.JourneyId!=1||!CrewPairings::Canonical(B.InlayCode))B.InlayCode=INDEX_NONE;
  if(Valid(B))continue;
  // Preserve a broken slot as occupied. Accidental overwrite protection
  // should work even if a catalog ID is missing or the version is wrong.
  const bool Broken=B.Version!=0||!B.Ranks.IsEmpty();
  B=FFluxPreset{};B.Label=I;B.Version=Broken?INDEX_NONE:0;
 }
}

FFluxPreset FLoadoutRules::Capture(const UFluxSave& P,int32 Label)
{
 FFluxPreset B;
 B.Version=Version;B.Label=Label;B.Hero=P.Hero;B.Spec=P.Spec;B.Gun=P.Equipped;
 B.PrismCode=P.PrismKit(B.Gun);
 B.Trait=P.Roll(B.Gun).ActiveTrait;B.Relic=P.Relic;B.Scion=P.Scion;B.Focus=P.RitualSlot;
 B.First=P.SpellSlot(0);B.Second=P.SpellSlot(1);
 B.CoreA=P.Catalyst(B.First);B.CoreB=P.Catalyst(B.Second);
 B.EvolveA=P.EvolutionCode(B.First);B.EvolveB=P.EvolutionCode(B.Second);
 B.VerseA=P.VerseChoice(B.First);B.VerseB=P.VerseChoice(B.Second);
 B.PlateId=P.Plate;B.PlateStyle=P.Lining;
 P.Attire.Export(B.Outfit);
 B.PathCode=FOperatorPaths::Read(P,P.Hero);
 B.CallingId=P.Calling();B.CallingCode=P.CallingBuild();B.CallingFocus=P.CallingFocus();
 B.LensCode=P.LensCode(P.Spec);
 B.BenchCode=P.Bench.Get(B.Gun);
 B.LegacyWord=P.LegacyCode(B.Gun);
 B.CraftWord=P.FieldStudy.Word(P.Bench.Loan);
 B.EdgeId=P.Edges.Worn();B.EdgeCode=P.Edges.Skill(EdgeLaw::Family(B.EdgeId));
 B.EdgeRoute=P.Edges.ArtChoice(EdgeLaw::Family(B.EdgeId));
 B.MoonCode=P.Bond().Code;
 if(P.JourneyId==1)B.WakeCode=Wakecraft::Worn(P);
 if(P.JourneyId==1)B.LoomCode=SpellLoom::Worn(P);
 if(P.JourneyId==1&&P.InlayFits.IsValidIndex(P.Hero))B.InlayCode=Filigree::Kit(P);
 B.Ranks.SetNumZeroed(Entries);
 for(int I=0;I<6;++I)B.Ranks[Talents+I]=Crew::Rank(&P,I);
 for(int I=0;I<3;++I)B.Ranks[Choices+I]=Crew::Choice(&P,I);
 for(int I=0;I<15;++I){
  B.Ranks[Base+I]=P.Rank(I);B.Ranks[Advanced+I]=P.Rank(I+15);
  B.Ranks[Art+I]=P.ArtRank(B.Gun,I);
 }
 for(int I=0;I<5;++I)B.Ranks[Doctrine+I]=P.DoctrinePick(I);
 for(int I=0;I<9;++I){
  B.Ranks[BookA+I]=P.SpellRank(B.First,I);
  B.Ranks[BookB+I]=P.SpellRank(B.Second,I);
 }
 return B;
}

bool FLoadoutRules::Same(const FFluxPreset& A,const FFluxPreset& B)
{
 return A.Version==B.Version&&A.Hero==B.Hero&&A.Spec==B.Spec&&A.Gun==B.Gun&&
  (A.PrismCode==INDEX_NONE||B.PrismCode==INDEX_NONE||A.PrismCode==B.PrismCode)&&
  (A.PathCode==INDEX_NONE||B.PathCode==INDEX_NONE||A.PathCode==B.PathCode)&&
  (A.BenchCode==INDEX_NONE||B.BenchCode==INDEX_NONE||A.BenchCode==B.BenchCode)&&
  (A.LegacyWord==INDEX_NONE||B.LegacyWord==INDEX_NONE||A.LegacyWord==B.LegacyWord)&&
  (A.CraftWord==INDEX_NONE||B.CraftWord==INDEX_NONE||A.CraftWord==B.CraftWord)&&
  ((A.CallingId==INDEX_NONE?A.Spec:A.CallingId)==(B.CallingId==INDEX_NONE?B.Spec:B.CallingId))&&
  (A.CallingCode==INDEX_NONE||B.CallingCode==INDEX_NONE||A.CallingCode==B.CallingCode)&&
  (A.CallingId==INDEX_NONE||B.CallingId==INDEX_NONE||A.CallingFocus==INDEX_NONE||B.CallingFocus==INDEX_NONE||A.CallingFocus==B.CallingFocus)&&
  (A.EdgeId==INDEX_NONE||B.EdgeId==INDEX_NONE||(A.EdgeId==B.EdgeId&&A.EdgeCode==B.EdgeCode))&&
  (A.EdgeRoute==INDEX_NONE||B.EdgeRoute==INDEX_NONE||A.EdgeRoute==B.EdgeRoute)&&
  (A.LensCode==INDEX_NONE||B.LensCode==INDEX_NONE||A.LensCode==B.LensCode)&&
  (A.WakeCode==INDEX_NONE||B.WakeCode==INDEX_NONE||A.WakeCode==B.WakeCode)&&
  (A.LoomCode==INDEX_NONE||B.LoomCode==INDEX_NONE||A.LoomCode==B.LoomCode)&&
  (A.InlayCode==INDEX_NONE||B.InlayCode==INDEX_NONE||A.InlayCode==B.InlayCode)&&
  (A.MoonCode==INDEX_NONE||B.MoonCode==INDEX_NONE||A.MoonCode==B.MoonCode)&&
  (A.Outfit.IsEmpty()||B.Outfit.IsEmpty()||A.Outfit==B.Outfit)&&
  (A.PlateId==UndertowPlate::Legacy||B.PlateId==UndertowPlate::Legacy||
   (A.PlateId==B.PlateId&&A.PlateStyle==B.PlateStyle))&&
  (A.Scion==INDEX_NONE||B.Scion==INDEX_NONE||A.Scion==B.Scion)&&
  A.Trait==B.Trait&&A.Relic==B.Relic&&A.Focus==B.Focus&&A.First==B.First&&A.Second==B.Second&&
  (A.EvolveA==INDEX_NONE||B.EvolveA==INDEX_NONE||A.EvolveA==B.EvolveA)&&
  (A.EvolveB==INDEX_NONE||B.EvolveB==INDEX_NONE||A.EvolveB==B.EvolveB)&&
  (A.VerseA==INDEX_NONE||B.VerseA==INDEX_NONE||A.VerseA==B.VerseA)&&
  (A.VerseB==INDEX_NONE||B.VerseB==INDEX_NONE||A.VerseB==B.VerseB)&&
  A.CoreA==B.CoreA&&A.CoreB==B.CoreB&&A.Ranks==B.Ranks;
}

UFluxSave* FLoadoutRules::Preview(const UFluxSave& P,const FFluxPreset& B,FString& Reason)
{
 Reason.Reset();
 auto Fail=[&](const FString& Text)->UFluxSave*{Reason=Text;return nullptr;};
 if(!B.Version)return Fail(TEXT("Empty slot. Save your current build here."));
 if(!Valid(B))return Fail(TEXT("This slot is damaged or incompatible. Replace it with a new build."));
 if(!P.Owned.Contains(B.Gun))return Fail(TEXT("This weapon is missing from your armory."));
 if(B.Relic&&!P.RelicRank(B.Relic))return Fail(TEXT("Collect this boss relic before applying."));
 if(B.Focus>=0&&!P.RitualOwned(B.Focus))return Fail(TEXT("Unlock this focus at the ritual shelf first."));
 if(!P.CatalystOwned(B.First,B.CoreA)||!P.CatalystOwned(B.Second,B.CoreB))
  return Fail(TEXT("One of these catalysts is missing from your spellbook."));
 if(!P.Rolls.IsValidIndex(B.Gun)||!P.GunXP.IsValidIndex(B.Gun)||
    P.SkillRanks.Num()!=45||P.AdvancedRanks.Num()!=45||P.Doctrines.Num()!=15||
    P.WeaponRanks.Num()!=15*UFluxSave::GunCount()||P.EquippedSpells.Num()!=2||
    P.HeroRanks.Num()!=Crew::RankSlots||P.HeroChoices.Num()!=Crew::ChoiceSlots||
    P.Spellbooks.Num()!=UFluxSave::SchoolCount||P.Spellbooks[B.First].Ranks.Num()!=9||P.Spellbooks[B.Second].Ranks.Num()!=9)
  return Fail(TEXT("Incomplete progression data. Reload the campaign before applying."));
 const auto& Gear=P.Rolls[B.Gun];
 if(B.Trait!=INDEX_NONE&&!(Tempest::Bit(B.Trait)&Gear.LearnedTraits&Tempest::Options(Gear.TempestGear())))
  return Fail(TEXT("This Workshop trait is unavailable on the current roll. Save a new build."));
 // Replay on a clone of the live profile. Only free purchases are allowed.
 // Reject the entire build on a failed purchase, never refund on the player.
 UFluxSave* Draft=DuplicateObject<UFluxSave>(&P,GetTransientPackage());
 if(!Draft)return Fail(TEXT("The preview could not be created. Reopen Loadouts."));
 if(B.BenchCode!=INDEX_NONE&&!Draft->Bench.Fit(*Draft,B.Gun,B.BenchCode))return Fail(TEXT("Gunsmith parts or weapon points missing."));
 if(B.CraftWord!=INDEX_NONE&&!Draft->FieldStudy.Choose(B.CraftWord,Draft->Bench.Loan))
  return Fail(TEXT("This setup needs more Fieldcraft training."));
 if(B.LegacyWord!=INDEX_NONE&&!Draft->SetLegacy(B.Gun,B.LegacyWord))
  return Fail(FString::Printf(TEXT("Gun Legacy needs weapon MK %d."),GunLegacy::Need(B.LegacyWord)));
 if(!Draft->Edges.Recall(B.EdgeId,B.EdgeCode,B.EdgeRoute))return Fail(TEXT("Melee weapon or technique points missing."));
 if(B.LoomCode!=INDEX_NONE){
  if(!SpellLoom::Owned(P,B.LoomCode))
   return Fail(FString::Printf(TEXT("Spell Loom needs %d keep wins."),SpellLoom::Required(B.LoomCode)));
  Draft->LoomCode=B.LoomCode;
 }
 if(B.WakeCode!=INDEX_NONE){
  if(P.JourneyId!=1||!Wakecraft::Learned(P,B.WakeCode))
   return Fail(FString(TEXT("Learn the wake at a keep first.    /    "))+FWake::Name(B.WakeCode));
  Draft->WakeWorn=B.WakeCode;
 }
 if(B.MoonCode!=INDEX_NONE&&!Draft->SelectWolf(B.MoonCode/3,B.MoonCode%3))
  return Fail(FCompanionMenu::Lock(P,B.MoonCode/3,B.MoonCode%3));
 Draft->Hero=B.Hero;Draft->Spec=B.Spec;Draft->Equipped=B.Gun;
 const int32 RoleId=B.CallingId==INDEX_NONE?B.Spec:B.CallingId;
 if(!Draft->ChooseCalling(RoleId,B.CallingCode==INDEX_NONE?P.Vocation.Code(RoleId):B.CallingCode,
   B.CallingId==INDEX_NONE?INDEX_NONE:B.CallingFocus))
  return Fail(TEXT("This class requires more training points."));
 if(B.InlayCode!=INDEX_NONE){
  if(!CrewPairings::Available(P,B.Hero,B.InlayCode))
   return Fail(TEXT("Collect the missing Atelier pieces before applying this fit."));
  Draft->InlayFits[B.Hero]=B.InlayCode;
 }
 if(B.LensCode!=INDEX_NONE){
  if(Lens::Clean(B.LensCode,P.Level)!=B.LensCode)return Fail(TEXT("Reach the required level for this Lens technique."));
  Draft->TechniqueCodes.SetNumZeroed(Lens::Specs);Draft->TechniqueCodes[B.Spec]=B.LensCode;
 }
 if(B.PathCode!=INDEX_NONE){
  if(SlipPaths::Clean(B.PathCode,P.Level)!=B.PathCode)return Fail(TEXT("Reach the required level for the saved operator path."));
  Draft->HeroPaths.SetNumZeroed(Crew::Count);Draft->HeroPaths[B.Hero]=B.PathCode;
 }
 if(!Draft->Attire.Apply(B.Outfit))return Fail(TEXT("Earn these armor pieces and their skill points before applying this build."));
 if(B.PlateId!=UndertowPlate::Legacy&&!Draft->FitPlate(B.PlateId,B.PlateStyle))
  return Fail(TEXT("Earn this armor and its lining before applying the build."));
 if(B.PrismCode!=INDEX_NONE&&!Draft->PrismFit(B.Gun,B.PrismCode))
  return Fail(TEXT("A Prismforge part is missing. Collect it or save a different fit."));
 if(B.Scion>0&&!Cultivar::Compatible(B.Relic,B.Scion,P.RelicRank(B.Scion)))
  return Fail(TEXT("Reach rank 2 on the graft before applying this build."));
 Draft->Scion=B.Scion==INDEX_NONE?(Cultivar::Compatible(B.Relic,P.Scion,P.RelicRank(P.Scion))?P.Scion:0):B.Scion;
 Draft->Relic=B.Relic;Draft->RitualSlot=B.Focus;Draft->Rolls[B.Gun].ActiveTrait=B.Trait;
 Crew::Reset(Draft);
 for(int I=0;I<6;++I){
  if(B.Ranks[Talents+I]>2)return Fail(TEXT("Invalid operator rank in this slot."));
  for(int N=0;N<B.Ranks[Talents+I];++N)
   if(!Crew::Learn(Draft,I))return Fail(TEXT("This operator needs more shards or a talent prerequisite."));
 }
 for(int I=0;I<3;++I){
  const int Pick=B.Ranks[Choices+I];
  Draft->HeroChoices[B.Hero*3+I]=0;
  if(Pick>2||(Pick&&!Crew::Select(Draft,I*2+Pick-1)))return Fail(TEXT("This advanced choice is invalid or needs more shards."));
 }
 for(int I:{0,15,30,45})Draft->Respec(I);
 for(int I=0;I<5;++I){
  const int Pick=B.Ranks[Doctrine+I];
  if(Pick>3||(Pick&&!Draft->Learn(30+3*I+Pick-1)))return Fail(TEXT("A doctrine in this slot is invalid or locked by level."));
 }
 for(int Page:{0,15,45}){
  const int Offset=Page==0?int(Base):Page==15?int(Advanced):int(Art);
  for(int I=0;I<15;++I){
   if(B.Ranks[Offset+I]>Draft->MaxRank(Page+I))return Fail(TEXT("A skill exceeds its maximum rank. Replace this slot."));
   for(int N=0;N<B.Ranks[Offset+I];++N){
    if(!Draft->Learn(Page+I)){
     return Fail(FString(Draft->Node(Page+I).Name)+TEXT("  /  ")+Draft->Requirement(Page+I));
    }
   }
  }
 }
 for(int I=0;I<2;++I){
  const int School=I?B.Second:B.First;
  Draft->EquippedSpells[I]=School;
  Draft->Spellbooks[School].ActiveCatalyst=I?B.CoreB:B.CoreA;
  const int Incantation=I?B.VerseB:B.VerseA;
  if(Incantation!=INDEX_NONE&&!Draft->SetVerse(School,Incantation))
   return Fail(FString::Printf(TEXT("%s verse needs MK %d."),P.SpellName(School),FluxVerses::Need(Incantation)));
  const int Evolution=I?B.EvolveB:B.EvolveA;
  if(Evolution!=INDEX_NONE&&!Draft->SetEvolution(School,Evolution))
   return Fail(FString::Printf(TEXT("%s evolution needs MK %d."),P.SpellName(School),SpellEvo::Required(Evolution)));
  Draft->SpellReset(School);
  for(int N=0;N<9;++N){
   const int Rank=B.Ranks[(I?BookB:BookA)+N];
   if(Rank>UFluxSave::SpellMax(N))return Fail(TEXT("A spell rank is invalid. Replace this slot."));
   for(int J=0;J<Rank;++J){
    if(!Draft->SpellLearn(School,N))
     return Fail(FString(UFluxSave::SpellName(School))+TEXT("  /  ")+Draft->SpellRequirement(School,N));
   }
  }
 }
 if(!Same(B,Capture(*Draft,B.Label)))return Fail(TEXT("This slot no longer matches the current progression rules."));
 return Draft;
}

bool FLoadoutRules::Commit(UFluxSave& P,const FFluxPreset& B,FString& Reason)
{
 // Recompute the preview on acceptance. Never commit the cached display
 // object, which may predate loot, a profile swap or a budget change.
 const UFluxSave* D=Preview(P,B,Reason);
 if(!D)return false;
 P.Hero=B.Hero;P.Spec=B.Spec;P.Equipped=B.Gun;
 P.Vocation=D->Vocation;
 P.Plate=D->Plate;P.Lining=D->Lining;
 P.Attire=D->Attire;
 if(B.BenchCode!=INDEX_NONE)P.Bench.Fit(P,B.Gun,B.BenchCode);
 if(B.LegacyWord!=INDEX_NONE)P.SetLegacy(B.Gun,B.LegacyWord);
 if(B.CraftWord!=INDEX_NONE)P.FieldStudy.Choose(B.CraftWord,P.Bench.Loan);
 if(B.EdgeId!=INDEX_NONE)P.Edges.Recall(B.EdgeId,B.EdgeCode,B.EdgeRoute);
 if(B.WakeCode!=INDEX_NONE)P.WakeWorn=D->WakeWorn;
 if(B.LoomCode!=INDEX_NONE)P.LoomCode=D->LoomCode;
 if(B.InlayCode!=INDEX_NONE)P.InlayFits[B.Hero]=D->InlayFits[B.Hero];
 if(B.MoonCode!=INDEX_NONE)P.MoonChoice=D->MoonChoice;
 if(B.LensCode!=INDEX_NONE){P.TechniqueCodes.SetNumZeroed(Lens::Specs);P.TechniqueCodes[B.Spec]=B.LensCode;}
 if(B.PathCode!=INDEX_NONE){
  P.HeroPaths.SetNumZeroed(Crew::Count);P.HeroPaths[B.Hero]=B.PathCode;
 }
 if(P.Relic!=B.Relic||P.Scion!=D->Scion)P.RelicChosen=true;
 P.Scion=D->Scion;
 if(B.PrismCode!=INDEX_NONE)P.PrismKits[B.Gun].Kit=B.PrismCode;
 P.Relic=B.Relic;P.RitualSlot=B.Focus;P.Rolls[B.Gun].ActiveTrait=B.Trait;
 for(int I=0;I<6;++I){const int K=B.Hero*6+I;P.HeroRanks[K]=D->HeroRanks[K];}
 for(int I=0;I<3;++I){const int K=B.Hero*3+I;P.HeroChoices[K]=D->HeroChoices[K];}
 for(int I=0;I<15;++I){
  const int K=B.Spec*15+I,A=B.Gun*15+I;
  P.SkillRanks[K]=D->SkillRanks[K];P.AdvancedRanks[K]=D->AdvancedRanks[K];
  P.WeaponRanks[A]=D->WeaponRanks[A];
 }
 for(int I=0;I<5;++I){const int K=B.Spec*5+I;P.Doctrines[K]=D->Doctrines[K];}
 for(int I=0;I<2;++I){
  const int K=D->SpellSlot(I);P.EquippedSpells[I]=K;
  P.Spellbooks[K].ActiveCatalyst=D->Spellbooks[K].ActiveCatalyst;
  P.Spellbooks[K].Evolution=D->Spellbooks[K].Evolution;
  P.Spellbooks[K].Incantation=D->Spellbooks[K].Incantation;
  P.Spellbooks[K].Ranks=D->Spellbooks[K].Ranks;
 }
 return true;
}

FString FLoadoutRules::Blocked(const AField& F)
{
 if(!F.P||!F.Ready||F.Wait>0||F.Dead||F.Clear||F.HP<=0)
  return TEXT("Resume in a live sector before applying.");
 if(F.Proof.Active&&(F.Proof.Current.Started||F.Proof.Pending))
  return TEXT("Reset your timed range run before applying.");
 if(F.Slip.Traveling()||F.Mobility.Launch||F.Mobility.Airborne)return TEXT("Land before changing builds.");
 if(F.Calling.Active()||F.Arts.Active())return TEXT("Let your class power finish before applying.");
 if(F.PowerTime>0||F.Mobility.Deployed()||F.LastCast>0)return TEXT("Resume play until your operator power ends.");
 if(F.Magic.WolfTime>0||F.Magic.ActiveWolves())return TEXT("Resume play until Spirit Wolf expires.");
 if(F.Magic.StormTime>0)return TEXT("Resume play until Ice Storm ends.");
 if(F.Magic.ActiveFireballs()||F.Magic.PendingHits()||F.Cast>0||F.Echo>0)
  return TEXT("Resume play until your spell or delayed strike finishes.");
 if((F.Brass.InFlight()||F.Aurora.InFlight())||F.Atelier.InFlight()||F.Lode.InFlight()||F.Glass.InFlight()||F.Glass.Charging()||F.Kiln.InFlight()||F.Vector.Rounds.Num()||F.LineOps.Grenades.Num()||F.LineOps.Cables.Num())
  return TEXT("Resume play until the last projectile or tether resolves.");
 if(F.Reload>0)return TEXT("Finish reloading before applying.");
 if(F.Swap>0||F.Fire>0||F.Vector.Charging||F.LineOps.Burst>0)return TEXT("Resume play to finish the weapon action.");
 if(F.Evade>0)return TEXT("Finish your dash before applying.");
 return {};
}

bool FLoadoutRules::Apply(AField& F,const FFluxPreset& B,FString& Reason)
{
 Reason=Blocked(F);
 if(!Reason.IsEmpty())return false;
 UFluxSave& P=*F.P;
 if(Same(B,Capture(P,0))){Reason=TEXT("This build is already equipped.");return false;}
 const float Fraction=FMath::Clamp(F.HP/P.MaxHP(),0.f,1.f);
 const float Ability=P.Cooldown(),Power=Crew::Cooldown(&P);
 const int32 Old=P.Equipped,PreviousPlate=P.Plate,PreviousLining=P.Lining;
 const int PreviousKit=P.PrismKit(Old);
 const auto PreviousLens=FluxGlass::Read(F);
 const int BeforeRelic=P.Relic,BeforeScion=P.Scion;
 const int BeforeWake=Wakecraft::Worn(P);
 if(!Commit(P,B,Reason))return false;
 F.Calling.Bind(F);F.Arts.Bind(F);
 if(Wakecraft::Worn(P)!=BeforeWake)F.Trek.Wake.Window.Cancel();
 F.Loom.Change(F);
 F.Inlay.Bind(F);
 F.Insignia.Changed();
 F.Technique.Change(F);
 if(P.Relic!=BeforeRelic||P.Scion!=BeforeScion)F.Vault.Switch();
 if(PreviousPlate!=P.Plate||PreviousLining!=P.Lining)F.Ward.Change();
 // Transfer outstanding cooldown fractions once. School timers, mana, dash,
 // shields and revival flags stay on the live actor, even on a slot swap.
 const float Ratio=P.Cooldown()/FMath::Max(Ability,.01f);
 if(F.Heal>0)F.Heal*=Ratio;
 if(F.Pulse>0)F.Pulse*=Ratio;
 if(F.HeroCD>0)F.HeroCD*=Crew::Cooldown(&P)/FMath::Max(Power,.01f);
 F.HP=Fraction*P.MaxHP();
 F.Mags.Add(Old,F.Ammo);
 if(Old!=P.Equipped)F.Equip();
 else if(PreviousKit!=P.PrismKit(Old)){F.Prism.Changed();F.RefreshSkin();}
 else {
  const auto NewLens=FluxGlass::Read(F);
  if(PreviousLens.Profile!=NewLens.Profile||PreviousLens.Ink!=NewLens.Ink)F.RefreshSkin();
 }
 F.Ammo=FMath::Clamp(F.Ammo,0,P.Magazine());F.Mags.Add(P.Equipped,F.Ammo);
 F.Paths.Cancel();
 F.Mobility.Reset(F);F.ActiveCrew=Crew::FCast{};
 F.BadgeSwap();F.WearFocus();F.CrewMenu.Reset();
 F.HeroNode=F.Node=F.LootFilter=0;F.Cursor=P.Owned.IndexOfByKey(P.Equipped);F.School=P.SpellSlot(0);
 F.Stick=F.Drift=FVector2D::ZeroVector;F.Aim=0;F.Eye->SetFieldOfView(94);
 F.Firing=F.SpellAim=F.PadFeel.Sprinting=false;
 F.BlockTrigger=true;F.Vector.PinReady=false;F.Vector.PageHeld=0;
 if(auto* PC=Cast<APlayerController>(F.GetController()))F.PadFeel.Exit(F,*PC);
 if(!F.Practice)F.Store();
 return true;
}
