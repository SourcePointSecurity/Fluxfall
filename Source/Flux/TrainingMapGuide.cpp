#include "TrainingMap.h"
#if FLUX_TRAINING_MAP
#include "Field.h"
#include "Hero.h"
#include "PetTraits.h"
#include "LootLensRules.h"
#include "VocationTalents.h"

namespace FluxTraining
{
 static FString Words(const char* Value){return FString(ANSI_TO_TCHAR(Value));}
 static bool Missing(const FRow& R){
  return (R.Board()==EBoard::Pet&&!FieldPet::Valid(R.Bar.Key.Id))||
         (R.Board()==EBoard::Armor&&!UndertowPlate::Valid(R.Bar.Key.Id));
 }
 const char* SpellHint(int Id,int Form){
  constexpr const char* Alt[]={
   "The kite seeks another nearby foe.","Sweep a broad cone at close range.",
   "The first patch breaks first.","The wolf stays at the aim point.",
   "Sweep foes away with a wider rope.","The warning leads a moving foe.",
   "Blooms stay where each bud lands.","Aim sideways to steer the rays."
  };
  static_assert(UE_ARRAY_COUNT(Alt)==FluxVerses::Schools);
  return Form==2&&FluxVerses::School(Id)?Alt[Id]:FluxVerses::Page(Id).Focus;
 }
 FString Subject(const UFluxSave& P,const FRow& R){
  const int Id=R.Bar.Key.Id;
  switch(Owner(R.Board())){
   case ESubject::Calling:return Words(FluxClasses::Roster[Id].Name);
   case ESubject::Spec:return FluxTalent::Name(FluxTalent::Specialization,Id);
   case ESubject::Hero:return Crew::Name(Id);
   case ESubject::Pet:return FieldPet::Valid(Id)?Words(FieldPet::Card(Id).Name):FString(TEXT("Choose a companion"));
   case ESubject::Gun:return P.Gun(Id).Name;
   case ESubject::Spell:{
    FString Title=P.SpellName(Id);
    if(R.Board()==EBoard::Verse||R.Board()==EBoard::School)
     if(P.VerseChoice(Id))Title+=TEXT("  /  ")+FluxVerses::Label(P,Id);
    return Title;
   }
   case ESubject::Blade:
    return R.Reading.Active?FString::Printf(TEXT("%s  /  %s"),EdgeText::Family(Id),EdgeText::Name(P.Edges.Worn())):
     FString(EdgeText::Family(Id));
   case ESubject::Armor:return FluxTalent::Name(FluxTalent::Plate,Id);
   case ESubject::Craft:return Words(FluxFieldcraft::Names[Id]);
   default:return {};
  }
 }
 FString Label(const FRow& R){
  switch(R.Board()){
   case EBoard::Calling:return TEXT("Class tree");
   case EBoard::Core:return TEXT("Core skills");
   case EBoard::Hero:return TEXT("Operator skills");
   case EBoard::Pet:return TEXT("Pet bond");
   case EBoard::Gun:return TEXT("Weapon arts");
   case EBoard::School:return TEXT("Spellbook");
   case EBoard::Blade:return TEXT("Melee skills");
   case EBoard::Armor:return TEXT("Armor board");
   case EBoard::Legacy:return TEXT("Gun Legacy");
   case EBoard::Verse:return TEXT("Spell Verses");
   case EBoard::Evolution:return TEXT("Evolutions");
   case EBoard::BladeArt:return TEXT("Melee techniques");
   case EBoard::Fieldcraft:return TEXT("Fieldcraft");
   case EBoard::Ascension:return TEXT("Ascension");
   case EBoard::Doctrine:return TEXT("Doctrines");
   case EBoard::HeroFork:return TEXT("Operator choices");
   case EBoard::PowerPath:return TEXT("Power paths");
   case EBoard::Technique:return TEXT("Lens techniques");
   case EBoard::Specialty:return TEXT("Specialization board");
   case EBoard::HeroBoard:return TEXT("Operator board");
   case EBoard::GunBoard:return TEXT("Firearm board");
   case EBoard::SchoolBoard:return TEXT("School board");
   case EBoard::Gunsmith:return TEXT("Gunsmith");
   default:return {};
  }
 }
 FString Rank(const FRow& R,int Value){
  switch(Measure(R.Board())){
   case EMeasure::ClassXP:return FString::Printf(TEXT("Class rank %d"),Value);
   case EMeasure::Level:return FString::Printf(TEXT("Level %d"),Value);
   case EMeasure::Shards:return FString::Printf(TEXT("%d shard%s"),Value,Value==1?TEXT(""):TEXT("s"));
   case EMeasure::Bond:return FString::Printf(TEXT("Bond %d"),Value);
   case EMeasure::GunMK:case EMeasure::SpellMK:return FString::Printf(TEXT("MK %d"),Value);
   case EMeasure::BladeXP:return FString::Printf(TEXT("Family rank %d"),Value);
   case EMeasure::ArmorRank:return FString::Printf(TEXT("Armor rank %d"),Value);
   case EMeasure::Lessons:return FString::Printf(TEXT("%d mark%s"),Value,Value==1?TEXT(""):TEXT("s"));
   default:return {};
  }
 }
 FString Allowance(const FRow& R){
  if(Missing(R))return TEXT("Choose gear");
  if(!R.Reading.Active)return TEXT("Off kit");
  if(!R.Spendable())return Rank(R,R.Reading.Rank);
  const auto B=R.Board();
  const bool Choice=B==EBoard::PowerPath||B==EBoard::Doctrine||B==EBoard::HeroFork||B==EBoard::Technique;
  return FString::Printf(TEXT("%d %s%s"),R.Reading.Free,Choice?TEXT("choice"):TEXT("point"),R.Reading.Free==1?TEXT(""):TEXT("s"));
 }
 FString GoalText(const FRow& R){
  if(Missing(R))return R.Board()==EBoard::Pet?TEXT("Call your first pet"):TEXT("Wear a suit");
  if(R.Reading.Loan)return TEXT("Loan training");
  const int Target=R.Bar.Key.Target;
  if(!Target)return TEXT("All rank gates open");
  FString Award;
  switch(R.Board()){
   case EBoard::Calling:{
    const bool Echo=FluxClasses::EchoPoints(Target)>FluxClasses::EchoPoints(Target-1);
    const bool Skill=FluxMastery::Budget(R.Reading.Level,Target)>FluxMastery::Budget(R.Reading.Level,Target-1);
    Award=Skill?(Echo?TEXT("mastery + class point"):TEXT("class point")):Echo?TEXT("mastery point"):TEXT("class milestone");
    break;
   }
   case EBoard::Legacy:
    Award=Target==GunLegacy::FirstMK?TEXT("choose a path"):Target==GunLegacy::ChoiceMK?TEXT("alternate trigger"):
      Target==GunLegacy::TwinMK?TEXT("signature choice"):TEXT("path upgrade");break;
   case EBoard::Verse:
    Award=Target==FluxVerses::Unlock?Words(FluxVerses::Page(R.Bar.Key.Id).Name):
          Target==FluxVerses::Change?Words(FluxVerses::Option(R.Bar.Key.Id,2)):
          FString(Target==FluxVerses::Expert?TEXT("expert effect"):TEXT("master effect"));break;
   case EBoard::Gunsmith:
    Award=BenchRules::Capacity(Target,R.Reading.Quality)>BenchRules::Capacity(Target-1,R.Reading.Quality)?
      TEXT("fitting point"):TEXT("fitting review");break;
   case EBoard::Fieldcraft:Award=Words(FluxFieldcraft::Row[FluxFieldcraft::Tier(Target)-1]);break;
   case EBoard::BladeArt:Award=TEXT("technique choice");break;
   case EBoard::PowerPath:Award=Target==Powers[0]?TEXT("opening and action"):Target==Powers[1]?TEXT("style"):TEXT("finish");break;
   case EBoard::Technique:
    Award=Target==Lens::Thresholds[0]?TEXT("charge sequence"):Target==Lens::Thresholds[1]?TEXT("release"):
      Target==Lens::Thresholds[2]?TEXT("sustain"):TEXT("capstone");break;
   case EBoard::Doctrine:case EBoard::HeroFork:Award=TEXT("choice row");break;
   case EBoard::Armor:Award=Target<=2?TEXT("two training points"):TEXT("armor training");break;
   case EBoard::Evolution:Award=TEXT("evolution point");break;
   default:Award=TEXT("training point");break;
  }
  return Rank(R,Target)+TEXT("   /   ")+Award;
 }
 FString Needed(const FRow& R){
  const auto& B=R.Bar;
  if(Missing(R))return R.Board()==EBoard::Pet?TEXT("Every pet starts with one point."):TEXT("Visit the armor rack to inspect your collection.");
  if(R.Reading.Loan)return TEXT("The range lends these unlocks for the session.");
  if(!B.Key.Target)return TEXT("Revisit your choices at any time.");
  if(B.Ready())return TEXT("Goal reached. Clear the pin to track the next milestone.");
  if(Measure(R.Board())==EMeasure::ArmorRank){
   const FString Stock=B.Gap()?FString::Printf(TEXT("%d more part%s"),B.Gap(),B.Gap()==1?TEXT(""):TEXT("s")):FString(TEXT("Parts ready"));
   return Stock+(B.LevelGap?FString::Printf(TEXT("   /   %d XP to level %d"),B.LevelGap,B.Gate):FString(TEXT("   /   Level ready")));
  }
  const TCHAR* Units=TEXT("XP");
  switch(Measure(R.Board())){
   case EMeasure::ClassXP:Units=TEXT("class XP");break;
   case EMeasure::Level:Units=TEXT("level XP");break;
   case EMeasure::Bond:Units=TEXT("bond XP");break;
   case EMeasure::SpellMK:Units=TEXT("school XP");break;
   case EMeasure::GunMK:Units=TEXT("weapon XP");break;
   case EMeasure::BladeXP:Units=TEXT("family XP");break;
   case EMeasure::Shards:Units=B.Gap()==1?TEXT("shard"):TEXT("shards");break;
   case EMeasure::Lessons:Units=B.Gap()==1?TEXT("mark"):TEXT("marks");break;
   default:break;
  }
  return FString::Printf(TEXT("%d %s to go"),B.Gap(),Units);
 }
 FString Role(const UFluxSave& P,const FRow& R){
  const int Id=R.Bar.Key.Id;
  switch(R.Board()){
   case EBoard::Calling:{
    const auto& C=FluxClasses::Roster[Id];
    return Words(C.Power)+TEXT("   /   ")+Words(C.Summary);
   }
   case EBoard::Core:
    return R.Reading.Active?FString::Printf(TEXT("Try %s for %s. Follow that column to its capstone."),P.Node(0).Name,P.Node(0).Effect):
      FString(TEXT("Your three foundations keep separate core skills. Switching class keeps the ranks you learned."));
   case EBoard::Hero:return FString::Printf(TEXT("Improve %s. The first talent, %s, cuts recovery by two seconds per rank."),Crew::Power(Id),Crew::Talent(Id,0));
   case EBoard::Pet:return Missing(R)?TEXT("Choose Faro for protection, Nori for healing or Tock to attack groups."):Words(FieldPet::Card(Id).About);
   case EBoard::Gun:return TEXT("Train a path for this exact gun. Check the side branch required by your chosen capstone.");
   case EBoard::School:
    return FString::Printf(TEXT("Try %s first. Spend three points above row two and seven above a capstone."),P.SpellNode(Id,0).Name);
   case EBoard::Blade:return TEXT("Training carries to every weapon in this family. Rank a skill twice to open its next step.");
   case EBoard::Armor:return Missing(R)?TEXT("Collect matching pieces. Choose a suit at the armor rack to unlock its training board."):
     TEXT("Fit upgrades to this armor model. Collect matching parts to raise its rank.");
   case EBoard::Legacy:
    return P.LegacyCode(Id)?FString::Printf(TEXT("%s   /   %s. Preview another path before applying it."),
      ANSI_TO_TCHAR(GunLegacy::Name(P.LegacyCode(Id))),ANSI_TO_TCHAR(GunLegacy::Action(P.LegacyCode(Id)))):
      FString(TEXT("Choose a handling, timed shot or spell combo path. Each trades a little direct damage for its effect."));
   case EBoard::Verse:return Words(FluxVerses::Page(Id).Summary);
   case EBoard::Evolution:return TEXT("Choose how this spell starts, then how it changes your next cast. Preview either fork before applying.");
   case EBoard::BladeArt:{
    const auto& Move=EdgeArts::Design(EdgeArts::Style(Id,P.Edges.ArtChoice(Id)));
    return Words(Move.Name)+TEXT("   /   ")+Words(Move.Shape)+TEXT(" ")+Words(Move.Benefit);
   }
   case EBoard::Fieldcraft:return TEXT("This optional reload branch prepares a follow-up. Tap reload a second time inside the timing band.");
   case EBoard::Ascension:return TEXT("Advanced skills use a separate pool. The first point arrives at level 25, then every two levels.");
   case EBoard::Doctrine:return TEXT("Choose one effect for each open row. Swapping a doctrine is free.");
   case EBoard::HeroFork:return TEXT("Choose one of two modifiers per open row. Your basic operator ranks stay intact.");
   case EBoard::PowerPath:return TEXT("Pick an opening to unlock the action row, then choose a style and finish as you level.");
   case EBoard::Technique:return TEXT("Choose the first row to activate a charge sequence. Clearing it keeps your later choices.");
   case EBoard::Specialty:return TEXT("This extra board follows your foundation. Several playable classes may share it.");
   case EBoard::HeroBoard:return TEXT("Each operator has an independent board built from the same collection of boss shards.");
   case EBoard::GunBoard:return FString::Printf(TEXT("Try %s. %s Use Apply to keep your preview."),
     *FluxTalent::Title(FluxTalent::Weapon,Id,0),*FluxTalent::Description(FluxTalent::Weapon,Id,0));
   case EBoard::SchoolBoard:return TEXT("Improve one school's passive bonuses. Keep these ranks when you equip an alternate spell.");
   case EBoard::Gunsmith:return FString::Printf(TEXT("%d of %d fitting points in use. Rotate the weapon and preview a part before fitting it."),
    BenchRules::Spend(P.Bench.Get(Id)),P.Bench.Capacity(P,Id));
   default:return {};
  }
 }
 FString Earn(const UFluxSave& P,const FRow& R){
  const int Id=R.Bar.Key.Id;
  if(!R.Reading.Active){
   switch(Owner(R.Board())){
    case ESubject::Calling:return TEXT("Switch back to this class to continue its training.");
    case ESubject::Spec:return TEXT("Select a class with this foundation to use its points.");
    case ESubject::Hero:return TEXT("Select this operator at the crew screen to use these unlocks.");
    case ESubject::Pet:return TEXT("Call this pet back to earn full bond XP. Resting pets gain a little XP up to bond 4.");
    case ESubject::Gun:return TEXT("Equip this exact gun in the Armory to continue its training.");
    case ESubject::Spell:return TEXT("Assign this school to either spell slot in the Spellbook to train it again.");
    case ESubject::Blade:return TEXT("Equip a weapon from this family in the melee locker to continue training.");
    case ESubject::Armor:return TEXT("Select this model in the armor rack. Parts and level requirements both count.");
    default:break;
   }
  }
  switch(Measure(R.Board())){
   case EMeasure::ClassXP:return TEXT("Earn 5 XP per takedown, 10 for an elite and 55 for a Warden. Add 2 during your signature.");
   case EMeasure::Level:return TEXT("Each takedown earns 20 level XP. Your level carries across all classes.");
   case EMeasure::Shards:return TEXT("Beat new bosses for shards. Training one operator leaves the others' points available.");
   case EMeasure::Bond:return TEXT("Fight with your pet to grow its bond. Every bond rank grants one point for this pet.");
   case EMeasure::GunMK:
    if(R.Bar.Gap()>0)return FString::Printf(TEXT("Each gun takedown adds 20 XP. %d more with this weapon would reach the goal."),(R.Bar.Gap()+19)/20);
    return TEXT("Each gun takedown earns 20 weapon XP. Other guns keep their own ranks and choices.");
   case EMeasure::SpellMK:{
    const bool Left=P.SpellSlot(0)==Id;
    const TCHAR* Keys=Left?TEXT("LT + LB or 1"):TEXT("LT + RB or 2");
    if(R.Bar.Gap()>0)return FString::Printf(TEXT("%s   /   %d more paid casts at 20 XP each would reach the goal."),Keys,(R.Bar.Gap()+19)/20);
    return FString::Printf(TEXT("Cast with %s. Your school keeps its XP when you swap slots or choose another Verse."),Keys);
   }
   case EMeasure::BladeXP:return TEXT("Finish enemies with melee. Earn 3 family XP for a regular takedown or 12 for a first boss kill.");
   case EMeasure::ArmorRank:return TEXT("Order matching parts at the rack. Check both the part count and the operator level requirement.");
   case EMeasure::Lessons:return Words(FluxFieldcraft::Payoff[Id])+TEXT(" during a primed window. Earn marks only for your equipped reload branch.");
   default:return {};
  }
 }
 FString Link(const UFluxSave& P,const FRow& R){
  const auto B=R.Board();
  const int Id=R.Bar.Key.Id;
  if(!R.Reading.Active)return TEXT("The pin follows this item through loadout changes. Opening a menu never equips it.");
  if(B==EBoard::Calling){
   const auto Tree=P.CallingBuild();
   if(!FluxClasses::Spent(Tree))
    return FString::Printf(TEXT("Learn %s on the %s path. Hold Y and tap LB, or press 4, to cast it."),
      ANSI_TO_TCHAR(FluxTalents::Node(Id,0).Name),ANSI_TO_TCHAR(FluxTalents::Branch(Id,0)));
   const int Bank=Floor(FluxClasses::EchoPoints(P.ClassRank())-FluxClasses::Used(Tree));
   if(Bank)return FString::Printf(TEXT("%d mastery available. Train row 5 and an apex before extending a path."),Bank);
   const int Step=FluxClasses::Points(P.ClassLevel());
   if(Step<FluxClasses::Budget&&P.ClassPoints()<FluxClasses::Budget)
    return FString::Printf(TEXT("LT + Y or 3 uses your signature. Level %d also grants a class point."),FluxClasses::Levels[Step]);
   return TEXT("Hold Y and tap LB, X or RB for trained paths. On keyboard use 4, 5 or 6.");
  }
  if(B==EBoard::Technique){
   const int Code=P.LensCode(Id);
   const int Route=Lens::Pick(Code,0)?Code:Lens::Set(Code,0,1);
   constexpr const TCHAR* Actions[]={TEXT("hit"),TEXT("reload"),TEXT("evade"),TEXT("spell"),TEXT("ready")};
   return FString::Printf(TEXT("%s   /   %s, %s, %s. Release with %s."),FTechnique::Choice(Id,0,Lens::Pick(Route,0)),
     Actions[Lens::Need(Id,Route,0)],Actions[Lens::Need(Id,Route,1)],Actions[Lens::Need(Id,Route,2)],
     Id==FluxClasses::Medic?TEXT("Heal (LB / E)"):TEXT("Nova (RB / F)"));
  }
  if(B==EBoard::Verse&&P.VerseChoice(Id))
   return Words(FluxVerses::Option(Id,P.VerseChoice(Id)))+TEXT("   /   ")+Words(SpellHint(Id,P.VerseChoice(Id)));
  if(B==EBoard::BladeArt){
   const auto& Other=EdgeArts::Design(EdgeArts::Style(Id,P.Edges.ArtChoice(Id)^1));
   return TEXT("Other technique   /   ")+Words(Other.Name)+TEXT(". ")+Words(Other.Shape);
  }
  if(B==EBoard::Pet)return TEXT("Cast a class power. Land a gunshot or melee hit within four seconds to call a Wild Duet.");
  if(B==EBoard::Armor)return TEXT("Use the Armor rack in Crew & Gear to change suits. A new lining opens at rank 3.");
  if(B==EBoard::Fieldcraft){
   if(!P.FieldStudy.Active)return TEXT("The original reload is active. Equip a Fieldcraft option to start earning marks.");
   return P.FieldStudy.Active==Id+1?TEXT("This branch is active. The practice range lets you rehearse without risk."):
    TEXT("Another branch is active. Switching keeps all the marks you already earned.");
  }
  if(B==EBoard::Hero||B==EBoard::HeroFork||B==EBoard::PowerPath)
    return TEXT("Use your operator power with D-pad down or Z. Your class signature has its own cooldown.");
  int Study=FluxLootLens::Off;
  if(Owner(B)==ESubject::Gun)Study=FluxLootLens::Firearm;
  if(Owner(B)==ESubject::Blade)Study=FluxLootLens::Edge;
  if(Owner(B)==ESubject::Spell)Study=P.SpellSlot(0)==Id?FluxLootLens::One:FluxLootLens::Two;
  if(Study!=FluxLootLens::Off){
   if(P.Priorities.Read().Study==Study)
    return FString::Printf(TEXT("Cross-training   %d / %d credits. Repeat enemy gun drops can add %d XP here."),
      P.Priorities.Credit,FluxLootLens::Complete,FluxLootLens::ClearPrice(Study));
   return FString::Printf(TEXT("Armory > Recent > LB / L. Cross-train for %d XP per %d credits from repeat gun drops."),
     FluxLootLens::ClearPrice(Study),FluxLootLens::Complete);
  }
  return TEXT("Open the board to inspect skills. Nothing is purchased, reset or equipped from this map.");
 }
 FString Destination(const FRow& R){
  if(!R.Reading.Active){
   switch(Owner(R.Board())){
    case ESubject::Calling:case ESubject::Spec:return TEXT("Classes");
    case ESubject::Hero:return TEXT("Operators");
    case ESubject::Gun:return TEXT("Armory");
    case ESubject::Blade:return TEXT("Melee locker");
    case ESubject::Armor:return TEXT("Armor rack");
    case ESubject::Spell:return TEXT("Spellbook");
    case ESubject::Pet:return TEXT("Pets");
    default:break;
   }
  }
  if(R.Board()==EBoard::Pet)return TEXT("Pets");
  if(R.Board()==EBoard::Armor&&Missing(R))return TEXT("Armor rack");
  return Label(R);
 }
}
#endif
