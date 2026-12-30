#include "TrainingMap.h"
#if FLUX_TRAINING_MAP
#include "Field.h"
#include "Hero.h"
#include "PathRules.h"
#include "PetTraits.h"

namespace FluxTraining
{
 static_assert(CoreCap==UFluxSave::Budget&&SpellEvo::Schools==UFluxSave::SchoolCount);
 static_assert(SlipPaths::Need[0]==Powers[0]&&SlipPaths::Need[1]==Powers[1]&&SlipPaths::Need[2]==Powers[2]);
 FGoal Goal(const UFluxSave& P)
 {
  const auto& Pin=P.TrainingGoal;
  const FGoal Key{EBoard(Pin.X),Pin.Y,Pin.Z};
  if(!Key.Valid(P.GunCount()))return {};
  if(Owner(Key.Board)==ESubject::Gun&&!P.Owned.Contains(Key.Id))return {};
  return Key;
 }
 FIntVector SaveKey(FGoal Value){return {int(Value.Board),Value.Id,Value.Target};}
 bool CanPin(const AField& F)
 {
  return F.P&&F.Ready&&!F.P->ReadOnly()&&!F.P->Bench.Loan&&!F.Proof.Active&&!F.Proof.Leaving&&
   !F.Practice&&F.P->ProfileSlot!=INDEX_NONE;
 }
 FKit FKit::Of(const UFluxSave& P)
 {
  return {P.JourneyId,P.ProfileSlot,P.CampaignSeed,P.Calling(),P.Spec,P.Hero,P.PetSlot,
   P.Equipped,P.Edges.Worn(),P.Plate,P.SpellSlot(0),P.SpellSlot(1),P.Bench.Loan,P.ReadOnly(),Goal(P)};
 }
 bool FKit::Same(const FKit& Other)const
 {
  return Journey==Other.Journey&&Slot==Other.Slot&&Seed==Other.Seed&&ClassId==Other.ClassId&&
    Base==Other.Base&&Hero==Other.Hero&&Pet==Other.Pet&&Gun==Other.Gun&&Blade==Other.Blade&&
    Plate==Other.Plate&&Left==Other.Left&&Right==Other.Right&&Loan==Other.Loan&&
    Locked==Other.Locked&&Pin.Exact(Other.Pin);
 }
 static bool Active(const UFluxSave& P,EBoard B,int Id)
 {
  switch(Owner(B)){
   case ESubject::Calling:return P.Calling()==Id;
   case ESubject::Spec:return P.Spec==Id;
   case ESubject::Hero:return P.Hero==Id;
   case ESubject::Pet:return P.PetSlot==Id;
   case ESubject::Gun:return P.Equipped==Id;
   case ESubject::Spell:return P.SpellSlot(0)==Id||P.SpellSlot(1)==Id;
   case ESubject::Blade:return EdgeLaw::Family(P.Edges.Worn())==Id;
   case ESubject::Armor:return P.Plate==Id;
   case ESubject::Craft:return true;
   default:return false;
  }
 }
 static int ClassAvailable(const UFluxSave& P,int Id)
 {
  const auto Tree=P.Vocation.Code(Id);
  const int Base=Floor(P.ClassPoints(Id)-FluxClasses::Spent(Tree));
  const int Extra=Floor(FluxClasses::EchoPoints(P.ClassRank(Id))-FluxClasses::Used(Tree));
  // Banked mastery only becomes usable on a path with row 5 and an apex.
  int Room=0;
  for(int C=0;Extra>0&&C<FluxClasses::Cols;++C)
   if(FluxClasses::Gate(Tree,C))Room+=Floor(FluxClasses::Steps-FluxClasses::Depth(Tree,C));
  return Base+Limit(Extra,0,Room);
 }
 static int Spare(const UFluxSave& P,EBoard B,int Id)
 {
  if(Talent(B)>=0)return FluxTalent::Free(P,Talent(B),Id);
  switch(B){
   case EBoard::Calling:return ClassAvailable(P,Id);
   case EBoard::Core:return P.Points(0);
   case EBoard::Ascension:return P.Points(15);
   case EBoard::Doctrine:return P.Points(30);
   case EBoard::Hero:return Crew::Points(&P);
   case EBoard::HeroFork:{
    int Free=0;
    for(int I=0;I<Crew::Rows;++I)Free+=int(P.Shards>=Crew::Requires(I)&&!Crew::Choice(&P,I));
    return Free;
   }
   case EBoard::PowerPath:{
    const int Bits=P.HeroPaths.IsValidIndex(Id)?SlipPaths::Clean(P.HeroPaths[Id],P.Level):0;
    int Free=0;
    // The action row is always paired with a trained opening.
    for(int I=0;I<SlipPaths::ActionRow;++I)Free+=int(SlipPaths::Open(Bits,I*2,P.Level)&&!SlipPaths::Pick(Bits,I));
    return Free;
   }
   case EBoard::Technique:{
    const int Code=P.LensCode(Id);
    int Free=0;
    for(int I=0;I<Lens::Rows;++I)
     Free+=int(P.Level>=Lens::Thresholds[I]&&(!I||Lens::Pick(Code,0))&&!Lens::Pick(Code,I));
    return Free;
   }
   case EBoard::Pet:return FieldPet::Level(FieldPet::XP(P,Id))-FieldPet::Spent(FieldPet::Code(P,Id));
   case EBoard::Blade:return EdgeLaw::Points(P.Edges.Marks(Id))-EdgeLaw::Spent(P.Edges.Skill(Id));
   case EBoard::Gun:return P.ArtPoints(Id);
   case EBoard::School:return P.SpellPoints(Id);
   case EBoard::Evolution:return SpellEvo::Budget(P.EvolutionMK(Id))-SpellEvo::Spent(P.EvolutionCode(Id));
   // Free fittings, elective abilities and reversible switches have no
   // spendable skill budget. They stay in Milestones even after the last gate.
   default:return 0;
  }
 }
 FRow Read(const UFluxSave& P,EBoard Board,int Id,FGoal Pin)
 {
  FReading R;
  R.Active=Active(P,Board,Id);
  R.Level=P.Level;R.LevelXP=P.XP;
  if(!SubjectOK(Board,Id,P.GunCount()))return {R,{{Board,Id,0}}};
  switch(Measure(Board)){
   case EMeasure::ClassXP:R.Rank=P.ClassRank(Id);R.XP=P.Vocation.XP(Id);R.Loan=P.Bench.Loan;break;
   case EMeasure::Level:R.Rank=P.Level;R.XP=P.XP;break;
   case EMeasure::Shards:R.Rank=P.Shards;break;
   case EMeasure::Bond:R.XP=FieldPet::XP(P,Id);R.Rank=FieldPet::Level(R.XP);break;
   case EMeasure::GunMK:
    R.Rank=Board==EBoard::Legacy?P.LegacyMK(Id):P.GunLevel(Id);
    R.XP=P.GunXP.IsValidIndex(Id)?P.GunXP[Id]:0;
    R.Quality=P.Rarity(Id);
    R.Loan=P.Bench.Loan&&(Board==EBoard::Legacy||Board==EBoard::Gunsmith);break;
   case EMeasure::SpellMK:
    R.Rank=Board==EBoard::Verse?P.VerseMK(Id):Board==EBoard::Evolution?P.EvolutionMK(Id):P.SpellMK(Id);
    R.XP=P.SpellCareerXP(Id);R.Loan=P.Bench.Loan&&(Board==EBoard::Verse||Board==EBoard::Evolution);break;
   case EMeasure::BladeXP:R.XP=P.Edges.Marks(Id);R.Rank=EdgeLaw::Points(R.XP);break;
   case EMeasure::ArmorRank:
    R.XP=P.PlateStock.IsValidIndex(Id)?UndertowPlate::Clean(P.PlateStock[Id]):0;R.Rank=P.PlateRank(Id);break;
   case EMeasure::Lessons:R.Rank=P.FieldStudy.Marks(Id,P.Bench.Loan);R.Loan=P.Bench.Loan;break;
   default:break;
  }
  R.Free=R.Active?Floor(Spare(P,Board,Id)):0;
  return {R,Progress(Board,Id,R,Pin)};
 }
}

void FTrainingMap::Repair(UFluxSave& P)
{
 P.TrainingGoal=FluxTraining::SaveKey(FluxTraining::Goal(P));
}
int FTrainingMap::Find(FluxTraining::EBoard Board,int Subject)const
{
 for(int I=0;I<Count;++I)if(Rows[I].Board()==Board&&Rows[I].Bar.Key.Id==Subject)return I;
 return -1;
}
void FTrainingMap::Gather(const UFluxSave& P,FluxTraining::EPage Page,FluxTraining::FGoal Stay)
{
 using namespace FluxTraining;
 Kit=FKit::Of(P);Ready=Count=0;PinRow=-1;
 // Loan loadouts may be copies of a campaign. Never turn a borrowed high
 // rank into a false "goal reached" for the owner's original profile.
 const auto Pin=Kit.Loan?FGoal{}:Kit.Pin;
 auto Add=[&](EBoard B,int Id){
  if(Count>=MaxRows||Find(B,Id)>=0)return;
  Rows[Count]=Read(P,B,Id,Pin);
  if(Rows[Count].Bar.Tracked)PinRow=Count;
  Ready+=int(Rows[Count].Spendable());++Count;
 };
 for(int I=1;I<int(EBoard::End);++I){
  const auto B=EBoard(I);
  switch(Owner(B)){
   case ESubject::Calling:Add(B,Kit.ClassId);break;
   case ESubject::Spec:Add(B,Kit.Base);break;
   case ESubject::Hero:Add(B,Kit.Hero);break;
   case ESubject::Pet:Add(B,Kit.Pet);break;
   case ESubject::Gun:Add(B,Kit.Gun);break;
   case ESubject::Spell:Add(B,Kit.Left);Add(B,Kit.Right);break;
   case ESubject::Blade:Add(B,EdgeLaw::Family(Kit.Blade));break;
   case ESubject::Armor:Add(B,Kit.Plate);break;
   case ESubject::Craft:for(int J=0;J<FluxFieldcraft::Schools;++J)Add(B,J);break;
   default:break;
  }
 }
 if(Pin.Valid(P.GunCount()))Add(Pin.Board,Pin.Id);
 Order.Build(Page,Rows,Count,Find(Stay.Board,Stay.Id));
}
#endif
