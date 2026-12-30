#include "SpellVerse.h"
#if FLUX_SPELL_VERSES && WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Loadout.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace FluxVerses::Profile
{
 // Generate an actual earlier tagged archive. Choosing the original
 // cast explicitly in a modern preset has different recall semantics.
 struct FBefore final:public FObjectAndNameAsStringProxyArchive {
  mutable unsigned Missing=0;
  explicit FBefore(FArchive& Bytes):FObjectAndNameAsStringProxyArchive(Bytes,false){}
  virtual bool ShouldSkipProperty(const FProperty* Property)const override{
   if(Property){
    const auto Key=Property->GetFName();
    if(Key==TEXT("Incantation")){Missing|=1;return true;}
    if(Key==TEXT("VerseA")){Missing|=2;return true;}
    if(Key==TEXT("VerseB")){Missing|=4;return true;}
   }
   return FObjectAndNameAsStringProxyArchive::ShouldSkipProperty(Property);
  }
 };
 static UFluxSave* Earlier(UFluxSave* P){
  TArray<uint8> Bytes;
  {
   FMemoryWriter Writer(Bytes,true);
   FBefore Tags(Writer);
   P->Serialize(Tags);
   if(Tags.IsError()||Tags.Missing!=7)return nullptr;
  }
  auto* Result=NewObject<UFluxSave>();
  FMemoryReader Reader(Bytes,true);
  FObjectAndNameAsStringProxyArchive Tags(Reader,false);
  Result->Serialize(Tags);
  return Tags.IsError()||Reader.Tell()!=Bytes.Num()?nullptr:Result;
 }
 static TArray<uint8> Image(UFluxSave* P){
  TArray<uint8> Bytes;
  if(P)UGameplayStatics::SaveGameToMemory(P,Bytes);
  return Bytes;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpellVerseProfile,"Flux.Spells.VerseProfile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSpellVerseProfile::RunTest(const FString&)
{
 namespace V=FluxVerses;
 using V::Profile::Image;
 using Kits=FLoadoutRules;
 static_assert(Kits::Entries==77&&Kits::Version==1&&V::Schools==UFluxSave::SchoolCount);
 auto* P=NewObject<UFluxSave>();
 P->Wave=4;P->CampaignSeed=1921;P->Normalize();
 const auto Fresh=Kits::Capture(*P,1);
 if(!TestTrue(TEXT("Isolated eight-school profile starts on the original casts"),
    P->GetOuter()==GetTransientPackage()&&!P->SaveRevision()&&!P->ReadOnly()&&P->Spellbooks.Num()==8&&
    P->Presets.Num()==4&&!Fresh.VerseA&&!Fresh.VerseB&&FFluxSpellRecord{}.Incantation==0&&
    FFluxPreset{}.VerseA==INDEX_NONE&&FFluxPreset{}.VerseB==INDEX_NONE))return false;
 const auto Pristine=Image(P);
 if(!TestTrue(TEXT("Bad IDs, negative forms and unearned choices are atomic"),
   !Pristine.IsEmpty()&&!P->SetVerse(-1,0)&&!P->SetVerse(8,0)&&!P->SetVerse(1,-1)&&!P->SetVerse(0,3)&&
   !P->SetVerse(7,1)&&!P->SetVerse(4,2)&&!P->VerseMK(-1)&&!P->VerseChoice(999)&&Image(P)==Pristine))return false;
 int Paths[V::Schools]{};
 for(int Id=0;Id<V::Schools;++Id){
  auto& Book=P->Spellbooks[Id];
  if(!TestTrue(TEXT("Every original spell remains selectable"),P->SetVerse(Id,0)&&P->VerseChoice(Id)==0))return false;
  P->SpellReset(Id);
  if(!TestTrue(TEXT("Primary training remains available"),P->SpellLearn(Id,Id%3)))return false;
  const auto Ranks=Book.Ranks;
  for(int Gate:V::Gates){
   P->AwardSpellXP(Id,V::XP(Gate)-Book.Experience-1);
   TestTrue(TEXT("Native XP one point short"),P->VerseMK(Id)==Gate-1&&P->SpellMK(Id)==Gate-1&&
    P->SpellProgress(Id)+1==P->SpellNeed(Id));
   if(Gate==4)TestFalse(TEXT("MK 3 cannot activate an incantation"),P->SetVerse(Id,1));
   if(Gate==9)TestFalse(TEXT("MK 8 cannot activate the alternate pattern"),P->SetVerse(Id,2));
   P->AwardSpellXP(Id,1);
   const int Choice=Gate==4?1:2;
   if(!TestTrue(TEXT("School and verse thresholds are identical"),P->SpellMK(Id)==Gate&&P->SpellProgress(Id)==0&&
    P->SpellCareerXP(Id)==V::XP(Gate)&&P->VerseMK(Id)==Gate&&P->SetVerse(Id,Choice)&&P->VerseChoice(Id)==Choice))return false;
   const auto Rule=V::Plan(*P,Id,Choice,P->VerseMK(Id));
   TestTrue(TEXT("Native stats produce the intended tier"),
    Rule.Ready()&&Rule.Plus()==(Gate>=16)&&Rule.Full()==(Gate>=24));
  }
  Paths[Id]=SpellEvo::Place(0,0,Id%2,1);
  if(!TestTrue(TEXT("An evolution still spends its own points"),P->SetEvolution(Id,Paths[Id])))return false;
  const auto Total=P->SpellPoints(Id);
  const auto School=P->Spell(Id);
  for(int Choice=0;Choice<V::Kinds;++Choice){
   TestTrue(TEXT("Select either pattern and the original without spending XP"),
    P->SetVerse(Id,Choice)&&P->VerseChoice(Id)==Choice&&P->SpellCareerXP(Id)==V::XP(24)&&
    P->SpellPoints(Id)==Total&&Ranks==Book.Ranks&&P->EvolutionCode(Id)==Paths[Id]);
   const auto Now=P->Spell(Id);
   TestTrue(TEXT("Preserve catalysts, payment and cooldown"),Now.Cost==School.Cost&&Now.Cooldown==School.Cooldown&&
    Now.Damage==School.Damage&&Now.Count==School.Count&&Now.Mode==School.Mode);
   if(Choice){
    TestTrue(TEXT("Display alternate name and contact forecast"),
      V::Label(*P,Id)==ANSI_TO_TCHAR(V::Page(Id).Name)&&!V::Forecast(*P,Id).IsEmpty());
    for(int N=0;N<9;++N)TestFalse(TEXT("Alternate skill mapping has a label"),V::Perk(*P,Id,N).IsEmpty());
   }
  }
  if(!TestTrue(TEXT("Respec the original skill ranks independently"),P->SpellReset(Id)&&P->SpellPoints(Id)==12&&
     P->VerseChoice(Id)==2&&P->EvolutionCode(Id)==Paths[Id]&&P->SpellLearn(Id,Id%3)))return false;
  P->SetVerse(Id,1+Id%2);
 }
 P->EquipSpell(0,1);P->EquipSpell(1,6);
 const auto Saved=Kits::Capture(*P,1);
 if(!TestTrue(TEXT("One choice per bound school"),Saved.VerseA==2&&Saved.VerseB==1&&Kits::Valid(Saved)))return false;
 P->Presets[1]=Saved;
 const auto Bytes=Image(P);
 auto* FreshLoad=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Load full modern profile from memory"),FreshLoad))return false;
 FreshLoad->Normalize();
 auto* Earlier=V::Profile::Earlier(P);
 if(!TestNotNull(TEXT("Read older tagged archive omitting both preset tags and the school choice"),Earlier))return false;
 Earlier->Normalize();
 for(int Id=0;Id<V::Schools;++Id){
  TestTrue(TEXT("All saved schools pass modern recovery"),FreshLoad->VerseChoice(Id)==1+Id%2&&
   FreshLoad->Spellbooks[Id].Ranks==P->Spellbooks[Id].Ranks&&FreshLoad->EvolutionCode(Id)==Paths[Id]&&
   FreshLoad->SpellCareerXP(Id)==V::XP(24));
  TestTrue(TEXT("Older saves retain school stats and receive no new choices"),
   !Earlier->VerseChoice(Id)&&Earlier->Spellbooks[Id].Ranks==P->Spellbooks[Id].Ranks&&
   Earlier->EvolutionCode(Id)==Paths[Id]&&Earlier->SpellCareerXP(Id)==V::XP(24));
 }
 FString Reason;
 if(!TestTrue(TEXT("An earlier preset leaves both verse selections alone"),
    Earlier->Presets[1].VerseA==INDEX_NONE&&Earlier->Presets[1].VerseB==INDEX_NONE&&
    Earlier->SetVerse(1,2)&&Earlier->SetVerse(6,1)&&Kits::Commit(*Earlier,Earlier->Presets[1],Reason)&&
    Earlier->VerseChoice(1)==2&&Earlier->VerseChoice(6)==1))return false;
 FreshLoad->SetVerse(1,0);FreshLoad->SetVerse(6,0);
 const auto Original=Kits::Capture(*FreshLoad,1);
 TestTrue(TEXT("Comparison includes both hands"),Kits::Same(Saved,FreshLoad->Presets[1])&&
   !Kits::Same(Original,Saved)&&!Original.VerseA&&!Original.VerseB);
 const auto Prior=Image(FreshLoad);
 const auto* Projected=Kits::Preview(*FreshLoad,Saved,Reason);
 if(!TestTrue(TEXT("Only the draft changes in preview"),Projected&&Projected->VerseChoice(1)==2&&
   Projected->VerseChoice(6)==1&&Prior==Image(FreshLoad)))return false;
 if(!TestTrue(TEXT("Recall restores the selected pair only"),Kits::Commit(*FreshLoad,Saved,Reason)&&
   FreshLoad->VerseChoice(1)==2&&FreshLoad->VerseChoice(6)==1&&FreshLoad->VerseChoice(7)==2))return false;
 TestTrue(TEXT("Explicit original casts clear modern preset choices"),
   Kits::Commit(*FreshLoad,Original,Reason)&&!FreshLoad->VerseChoice(1)&&!FreshLoad->VerseChoice(6));
 auto Bad=Saved;Bad.VerseB=7;
 const auto Stable=Image(FreshLoad);
 TestTrue(TEXT("Corrupt preset cannot partly replace a build"),!Kits::Valid(Bad)&&
    !Kits::Commit(*FreshLoad,Bad,Reason)&&!Reason.IsEmpty()&&Image(FreshLoad)==Stable);
 FreshLoad->Spellbooks[6].Experience=V::XP(4)-1;
 const auto Locked=Image(FreshLoad);
 if(!TestTrue(TEXT("Affordable first hand and locked second hand fail atomically"),
    !Kits::Commit(*FreshLoad,Saved,Reason)&&Reason.Contains(TEXT("verse"))&&Image(FreshLoad)==Locked))return false;
 FreshLoad->SessionLocked=true;
 TestFalse(TEXT("Protected slot cannot change verse"),FreshLoad->SetVerse(3,1));
 FreshLoad->SessionLocked=false;
 FreshLoad->Spellbooks[2].Incantation=INT_MAX;FreshLoad->Spellbooks[3].Incantation=-1;
 FreshLoad->Spellbooks[4].Incantation=2;FreshLoad->Spellbooks[4].Experience=V::XP(9)-1;
 FreshLoad->Spellbooks[6].Incantation=1;
 FreshLoad->NormalizeSpells();
 TestTrue(TEXT("Sanitize invalid choices and discard unavailable ranks"),
    !FreshLoad->Spellbooks[2].Incantation&&!FreshLoad->Spellbooks[3].Incantation&&
    FreshLoad->Spellbooks[4].Incantation==1&&!FreshLoad->Spellbooks[6].Incantation);
 FreshLoad->Bench.Loan=true;
 const int Low=FreshLoad->SpellCareerXP(6);
 TestTrue(TEXT("Loan enables both routes and all behavior gates without granting XP"),
   FreshLoad->VerseMK(6)==24&&FreshLoad->SetVerse(6,2)&&FreshLoad->SpellMK(6)==3&&
   FreshLoad->SpellCareerXP(6)==Low&&V::Plan(*FreshLoad,6,2,FreshLoad->VerseMK(6)).Full());
 FreshLoad->Bench.Loan=false;FreshLoad->NormalizeSpells();
 TestTrue(TEXT("Training-only route is removed on return"),!FreshLoad->VerseChoice(6)&&
    !FreshLoad->Spellbooks[6].Incantation&&FreshLoad->SpellCareerXP(6)==Low);
 FreshLoad->Spellbooks.SetNum(4);FreshLoad->NormalizeSpells();
 TestTrue(TEXT("Pre-expansion books grow to eight schools without fabricating incantations"),
    FreshLoad->Spellbooks.Num()==8&&!FreshLoad->VerseChoice(4)&&!FreshLoad->VerseChoice(7));
 return true;
}
#endif
