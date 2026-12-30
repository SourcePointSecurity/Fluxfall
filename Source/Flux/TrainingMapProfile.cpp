#include "TrainingMap.h"
#if FLUX_TRAINING_MAP && WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Hero.h"
#include "TalentDeck.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace FluxTraining::Audit
{
 struct FUnpinnedArchive final:public FObjectAndNameAsStringProxyArchive {
  mutable bool Omitted=false;
  explicit FUnpinnedArchive(FArchive& Bytes):FObjectAndNameAsStringProxyArchive(Bytes,false){}
  virtual bool ShouldSkipProperty(const FProperty* Field)const override{
   if(Field&&Field->GetFName()==TEXT("TrainingGoal")){Omitted=true;return true;}
   return FObjectAndNameAsStringProxyArchive::ShouldSkipProperty(Field);
  }
 };
 static UFluxSave* OldProfile(UFluxSave& P){
  TArray<uint8> Bytes;
  {
   FMemoryWriter Writer(Bytes,true);
   FUnpinnedArchive Tags(Writer);
   P.Serialize(Tags);
   if(Tags.IsError()||!Tags.Omitted)return nullptr;
  }
  auto* Result=NewObject<UFluxSave>();
  FMemoryReader Reader(Bytes,true);
  FObjectAndNameAsStringProxyArchive Tags(Reader,false);
  Result->Serialize(Tags);
  return Tags.IsError()||Reader.Tell()!=Bytes.Num()?nullptr:Result;
 }
 static TArray<uint8> Memory(UFluxSave* P){
  TArray<uint8> Data;
  if(P)UGameplayStatics::SaveGameToMemory(P,Data);
  return Data;
 }
 static bool Described(const UFluxSave& P,const FRow& R){
  return !Label(R).IsEmpty()&&!Subject(P,R).IsEmpty()&&!Allowance(R).IsEmpty()&&
    !Destination(R).IsEmpty()&&!GoalText(R).IsEmpty()&&!Needed(R).IsEmpty()&&
    !Role(P,R).IsEmpty()&&!Earn(P,R).IsEmpty()&&!Link(P,R).IsEmpty();
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingMapProfile,"Flux.Builds.TrainingMapProfile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FTrainingMapProfile::RunTest(const FString&)
{
 using namespace FluxTraining;
 using B=EBoard;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=13685;P->Normalize();
 FTrainingMap Map;
 const int Guns=P->GunCount();
 int Cases=0;
 auto Check=[&](bool Good,const TCHAR* Detail,int Id=0,int Stage=0){
  ++Cases;
  if(!Good)AddError(FString::Printf(TEXT("Training Map %s   subject=%d   stage=%d   case=%d"),Detail,Id,Stage,Cases));
  return Good;
 };
 if(!Check(P->GetOuter()==GetTransientPackage()&&!P->SaveRevision()&&!P->ReadOnly()&&
     P->TrainingGoal==FIntVector::ZeroValue&&Guns>2,TEXT("transient blank profile")))return false;
 const auto Before=Audit::Memory(P);
 Map.Gather(*P);
 if(!Check(Map.Count==KitRows&&Map.PinRow<0&&Map.Order.Count>=Visible&&Map.Ready>0&&
    Map.Order.Page==EPage::Start,TEXT("new player checklist")))return false;
 constexpr B Intro[]={B::Calling,B::Core,B::GunBoard,B::School,B::School,B::Blade};
 for(int I=0;I<Visible;++I){
  const auto& R=Map.Rows[Map.Order.Items[I]];
  if(!Check(R.Board()==Intro[I]&&R.Spendable(),TEXT("immediate first six investments"),I))return false;
 }
 for(int I=0;I<Map.Count;++I)if(!Check(Audit::Described(*P,Map.Rows[I]),TEXT("all guides"),I))return false;
 Map.Gather(*P,EPage::Spend);
 if(!Check(Map.Order.Count==Map.Ready&&Map.Order.Row()>=0,TEXT("only spendable rows")))return false;
 Map.Gather(*P,EPage::Milestones);
 if(!Check(Map.Order.Count==KitRows&&Map.Count==KitRows&&Audit::Memory(P)==Before&&!Before.IsEmpty(),
    TEXT("inspection leaves the complete save byte-identical")))return false;
 const int First=P->SpellSlot(0),Second=P->SpellSlot(1);
 for(B Board:{B::School,B::SchoolBoard,B::Evolution,B::Verse})
  if(!Check(First!=Second&&Map.Find(Board,First)>=0&&Map.Find(Board,Second)>=0,
     TEXT("both school slots"),int(Board)))return false;

 // Use a genuine tagged profile with the property omitted, then exercise
 // the current SaveGame interface entirely in memory. No platform slots.
 const FGoal Pin{B::Legacy,1,GunLegacy::FirstMK};
 P->TrainingGoal=SaveKey(Pin);
 P->GunXP[1]=GunLegacy::FloorXP(Pin.Target)-1;
 auto* Older=Audit::OldProfile(*P);
 if(!Check(Older!=nullptr,TEXT("write older profile")))return false;
 Older->Normalize();
 if(!Check(Older->TrainingGoal==FIntVector::ZeroValue&&Older->Owned==P->Owned&&Older->GunXP==P->GunXP&&
    Older->ClassTraining==P->ClassTraining&&Older->WeaponTraining==P->WeaponTraining&&
    Older->SpellTraining==P->SpellTraining&&Older->Edges.XP==P->Edges.XP,TEXT("older profile migration")))return false;
 auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Audit::Memory(P)));
 if(!Check(Restored!=nullptr,TEXT("memory round trip")))return false;
 Restored->Normalize();
 Map.Gather(*Restored);
 if(!Check(Goal(*Restored).Exact(Pin)&&Map.Count==MaxRows&&Map.PinRow>=0&&
    Map.Order.Row()==Map.PinRow&&!Map.Rows[Map.PinRow].Reading.Active&&Map.Rows[Map.PinRow].Bar.Gap()==1&&
    Destination(Map.Rows[Map.PinRow])==TEXT("Armory"),TEXT("pin follows the inactive gun")))return false;
 Restored->Equipped=1;
 ++Restored->GunXP[1];
 Map.Gather(*Restored);
 if(!Check(Map.PinRow>=0&&Map.Count==KitRows&&Map.Rows[Map.PinRow].Bar.Ready()&&
    Map.Rows[Map.PinRow].Reading.Active&&Restored->SaveRevision()==0,TEXT("completed pin retained")))return false;
 Restored->SessionLocked=true;Map.Gather(*Restored);
 if(!Check(Map.Kit.Locked&&Map.PinRow>=0&&Goal(*Restored).Exact(Pin),TEXT("protected profile inspection")))return false;
 Restored->SessionLocked=false;Restored->Bench.Loan=true;Map.Gather(*Restored);
 if(!Check(Map.PinRow<0&&Map.Kit.Loan&&Goal(*Restored).Exact(Pin),TEXT("loan cannot complete a campaign pin")))return false;
 Restored->Bench.Loan=false;
 const FGoal Bad[]={{B::Empty,0,8},{B::Legacy,Guns,8},{B::Legacy,2,8},{B::Legacy,1,9},{B::School,0,1},
    {B::Technique,0,34},{B::Blade,EdgeLaw::Families,2},{B::Pet,0,2},{B::Armor,-1,2},
    {B::School,SpellEvo::Schools,3},{B::Calling,FluxClasses::Count,3},{B::Fieldcraft,0,INT_MAX}};
 for(const auto& Key:Bad){
  Restored->TrainingGoal=SaveKey(Key);
  Restored->Normalize();
  if(!Check(Restored->TrainingGoal==FIntVector::ZeroValue&&Restored->GunXP[1]==GunLegacy::FloorXP(Pin.Target),
     TEXT("invalid identity or gate discarded without altering XP"),Key.Id,Key.Target))return false;
 }

 P->TrainingGoal=FIntVector::ZeroValue;
 // Check the portable progression tables against the actual native
 // budgets at both sides of every operator-level and weapon threshold.
 for(int L=1;L<=Lens::Thresholds[Lens::Rows-1]+1;++L){
  P->Level=L;P->XP=P->NextXP()-1;
  const int OldCore=P->Points(0),OldAsc=P->Points(15),OldDoctrine=P->Points(30);
  const auto Core=Read(*P,B::Core,P->Spec,{}),Asc=Read(*P,B::Ascension,P->Spec,{}),Doctrine=Read(*P,B::Doctrine,P->Spec,{});
  if(!Check(Core.Reading.Free==OldCore&&Asc.Reading.Free==OldAsc&&Doctrine.Reading.Free==OldDoctrine,
     TEXT("live point balances"),P->Spec,L))return false;
  P->Level=L+1;P->XP=0;
  if(!Check((Core.Bar.Gap()==1)==(P->Points(0)>OldCore)&&
      (Asc.Bar.Gap()==1)==(P->Points(15)>OldAsc)&&(Doctrine.Bar.Gap()==1)==(P->Points(30)>OldDoctrine),
      TEXT("operator XP cutoff"),P->Spec,L))return false;
 }
 for(int Id=0;Id<Guns;++Id)P->Owned.AddUnique(Id);
 for(int Id=0;Id<Guns;++Id){
  P->Equipped=Id;P->GunXP[Id]=GunLegacy::FloorXP(2+Id%75)-1;
  for(B Board:{B::Gun,B::GunBoard,B::Gunsmith,B::Legacy}){
   const auto R=Read(*P,Board,Id,{});
   if(!Check(R.Reading.Active&&R.Reading.Rank==P->GunLevel(Id)&&R.Bar.Key.Id==Id&&
      Audit::Described(*P,R),TEXT("dynamic catalog"),Id,int(Board)))return false;
  }
 }
 for(int Q=0;Q<=UFluxSave::MaxRarity;++Q){
  const int Id=Guns-1;
  P->Rolls[Id].Quality=Q;
  for(int MK=2;MK<=GunLegacy::TopMK;++MK){
   P->GunXP[Id]=GunLegacy::FloorXP(MK)-1;
   const auto Art=Read(*P,B::Gun,Id,{}),Fittings=Read(*P,B::Gunsmith,Id,{});
   const int Allowed=P->ArtBudget(Id),Fits=P->Bench.Capacity(*P,Id);
   ++P->GunXP[Id];
   if(!Check(Art.Reading.Free==Allowed&&Art.Reading.Rank==MK-1&&P->GunLevel(Id)==MK&&
      (Art.Bar.Gap()==1)==(P->ArtBudget(Id)>Allowed)&&(Fittings.Bar.Gap()==1)==(P->Bench.Capacity(*P,Id)>Fits),
      TEXT("gun XP or fitting cutoff"),Q,MK))return false;
  }
 }
 for(int Id=0;Id<P->SchoolCount;++Id){
  P->EquipSpell(1,Id);
  for(int MK=2;MK<=30;++MK){
   auto& XP=P->Spellbooks[Id].Experience;
   XP=Threshold(EMeasure::SpellMK,MK)-1;
   const auto Book=Read(*P,B::School,Id,{}),Evo=Read(*P,B::Evolution,Id,{}),Verse=Read(*P,B::Verse,Id,{});
   const int Prior=P->SpellPoints(Id);
   P->AwardSpellXP(Id,1);
   if(!Check(Book.Reading.Active&&Book.Reading.Free==Prior&&Book.Reading.Rank==MK-1&&P->SpellMK(Id)==MK&&
      (Book.Bar.Gap()==1)==(P->SpellPoints(Id)>Prior)&&
      (Evo.Bar.Gap()==1)==(SpellEvo::Budget(MK)>SpellEvo::Budget(MK-1))&&
      (Verse.Bar.Gap()==1)==(FluxVerses::Tier(MK)>FluxVerses::Tier(MK-1)),
      TEXT("school and alternate form cutoffs"),Id,MK))return false;
  }
  if(!Check(P->SetVerse(Id,2)&&Audit::Described(*P,Read(*P,B::Verse,Id,{}))&&
     FCStringAnsi::Strcmp(SpellHint(Id,1),SpellHint(Id,2))!=0,TEXT("distinct alternate guidance"),Id))return false;
 }
 const FGoal SpellPin{B::Verse,P->SpellSlot(1),FluxVerses::Change};
 P->TrainingGoal=SaveKey(SpellPin);
 P->EquipSpell(0,SpellPin.Id);
 Map.Gather(*P);
 if(!Check(Map.PinRow>=0&&Map.Count==KitRows&&P->SpellSlot(0)==SpellPin.Id&&Map.Rows[Map.PinRow].Bar.Ready(),
    TEXT("moving a spell to slot A retains its target")))return false;
 P->TrainingGoal=FIntVector::ZeroValue;
 P->Edges.Stock.Init(1,EdgeLaw::Count);
 for(int Item=0;Item<EdgeLaw::Count;++Item){
  const int Family=EdgeLaw::Family(Item);
  P->Edges.Equipped=Item;P->Edges.XP[Family]=EdgeLaw::Ranks[2]-1;
  const auto Blade=Read(*P,B::Blade,Family,{}),Arts=Read(*P,B::BladeArt,Family,{});
  if(!Check(Blade.Reading.Active&&Blade.Reading.Free==2&&Blade.Bar.Gap()==1&&Arts.Bar.Gap()==1&&
     Audit::Described(*P,Blade)&&Audit::Described(*P,Arts),TEXT("whole-family melee XP"),Item,Family))return false;
 }
 P->Level=11;P->XP=100;
 for(int Id=0;Id<UndertowPlate::Count;++Id){
  P->PlateStock[Id]=6;
  if(!Check(P->FitPlate(Id,0),TEXT("fit armor"),Id))return false;
  const auto R=Read(*P,B::Armor,Id,{});
  if(!Check(R.Reading.Rank==3&&R.Bar.Key.Target==4&&R.Bar.LevelGap==580&&!R.Bar.Gap()&&!R.Bar.Complete(),
     TEXT("parts and operator level checked together"),Id))return false;
 }
 for(int Id=0;Id<FluxClasses::Count;++Id){
  if(!Check(P->ChooseCalling(Id,0),TEXT("valid class"),Id))return false;
  P->Vocation.Experience[Id]=FluxMastery::Target(3)-1;
  const auto R=Read(*P,B::Calling,Id,{});
  if(!Check(R.Reading.Active&&R.Bar.Gap()==1&&R.Reading.Free==P->ClassPoints(Id)&&Audit::Described(*P,R),
     TEXT("each class owns its skill and XP"),Id))return false;
 }
 for(int Id=0;Id<Crew::Count;++Id){
  P->Hero=Id;P->Shards=6;
  if(!Check(Read(*P,B::Hero,Id,{}).Reading.Free==Crew::Points(P)&&Read(*P,B::HeroFork,Id,{}).Reading.Free==2&&
     Read(*P,B::PowerPath,Id,{}).Reading.Free==1,TEXT("operator points and dependent choices"),Id))return false;
 }
 for(int Id=1;Id<=FieldPet::Count;++Id){
  P->PetSlot=Id;
  const auto R=Read(*P,B::Pet,Id,{});
  if(!Check(R.Reading.Free==1&&Audit::Described(*P,R),TEXT("bond starting point"),Id))return false;
 }
 if(!Check(!P->SaveRevision()&&!Restored->SaveRevision()&&!Older->SaveRevision(),TEXT("no platform saves")))return false;
 AddInfo(FString::Printf(TEXT("Training Map native parity %d cases, %d boards, %d guns, %d melee items, %d schools"),
   Cases,Boards,Guns,EdgeLaw::Count,P->SchoolCount));
 return true;
}
#endif
