#include "ArsenalBook.h"
#include "GunLegacySwitch.h"
#if FLUX_GUN_LEGACY && WITH_DEV_AUTOMATION_TESTS
#include "GunLegacy.h"
#include "ArchipelagoBook.h"
#include "Loadout.h"
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace GunLegacy::Audit
{
 // Deliberately omit the new property tags while writing the old-format
 // fixture. A serialized value of zero has different preset semantics.
 struct FEarlierWriter final : public FObjectAndNameAsStringProxyArchive {
  mutable bool OmittedTable=false,OmittedPreset=false;
  explicit FEarlierWriter(FArchive& Bytes):FObjectAndNameAsStringProxyArchive(Bytes,false){}
  virtual bool ShouldSkipProperty(const FProperty* Property)const override{
   if(Property&&Property->GetFName()==TEXT("MasteryPaths")){OmittedTable=true;return true;}
   if(Property&&Property->GetFName()==TEXT("LegacyWord")){OmittedPreset=true;return true;}
   return FObjectAndNameAsStringProxyArchive::ShouldSkipProperty(Property);
  }
 };
 static UFluxSave* Earlier(UFluxSave* P){
  TArray<uint8> Bytes;
  {
   FMemoryWriter Sink(Bytes,true);
   FEarlierWriter Out(Sink);
   P->Serialize(Out);
   if(Out.IsError()||!Out.OmittedTable||!Out.OmittedPreset)return nullptr;
  }
  auto* Old=NewObject<UFluxSave>();
  FMemoryReader Input(Bytes,true);
  FObjectAndNameAsStringProxyArchive In(Input,false);
  Old->Serialize(In);
  if(In.IsError()||Input.Tell()!=Bytes.Num())return nullptr;
  return Old;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGunLegacyProfile,"Flux.Guns.LegacyProfile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FGunLegacyProfile::RunTest(const FString&)
{
 namespace L=GunLegacy;
 using Kits=FLoadoutRules;
 static_assert(Kits::Entries==77&&Kits::Version==1);
 auto Image=[](UFluxSave* Save){
  TArray<uint8> Data;
  UGameplayStatics::SaveGameToMemory(Save,Data);return Data;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=812;P->Wave=4;P->Normalize();
 const int Total=P->GunCount();
 if(!TestTrue(TEXT("New transient profile, full catalog and no saved progress"),
    P->GetOuter()==GetTransientPackage()&&!P->ReadOnly()&&!P->SaveRevision()&&
    Total>=Arsenal::End&&P->MasteryPaths.Num()==Total&&P->GunXP.Num()==Total&&P->Presets.Num()==4))return false;
 const auto Original=Kits::Capture(*P,1);
 TestTrue(TEXT("All stock guns and the old preset keep original behavior"),
    FFluxPreset{}.LegacyWord==INDEX_NONE&&Original.LegacyWord==0&&P->LegacyCode(-1)==0&&
    !P->LegacyMK(Total)&&P->LegacyMK(0)==1&&P->MasteryPaths.FindByPredicate([](uint8 N){return N!=0;})==nullptr);
 const auto Unchanged=Image(P);
 TestTrue(TEXT("Reject negative, invalid, locked and unowned selections atomically"),
    !P->SetLegacy(-1,0)&&!P->SetLegacy(Total,0)&&!P->SetLegacy(1,1)&&!P->SetLegacy(0,-1)&&
    !P->SetLegacy(2,0)&&!P->SetLegacy(0,INT_MAX)&&!P->SetLegacy(0,4)&&Image(P)==Unchanged);
 for(int MK:L::Gates){
  P->GunXP[0]=L::FloorXP(MK)-1;
  TestTrue(TEXT("Last XP before each mastery gate"),
   P->LegacyMK(0)==MK-1&&P->GunNextXP(0)==P->GunXP[0]+1&&L::Next(P->LegacyMK(0))==MK);
  ++P->GunXP[0];
  TestTrue(TEXT("Native level and choice unlock at the same XP"),
   P->GunLevel(0)==MK&&P->LegacyMK(0)==MK&&P->SetLegacy(0,1));
  TestEqual(TEXT("Alternate opener threshold"),P->SetLegacy(0,5),MK>=20);
  TestEqual(TEXT("Alternate finish threshold"),P->SetLegacy(0,9),MK>=45);
 }
 if(!TestTrue(TEXT("Weapon Arts still usable"),P->Learn(45)&&P->SetLegacy(0,15)))return false;
 P->Presets[1]=Kits::Capture(*P,1);
 auto* Old=L::Audit::Earlier(P);
 if(!TestNotNull(TEXT("Load tagged profile with both new fields omitted"),Old))return false;
 Old->Normalize();
 TestTrue(TEXT("Old gun XP, skill points, attachment state and legacy preset survive"),
    Old->GunXP==P->GunXP&&Old->WeaponRanks==P->WeaponRanks&&Old->Bench.Get(0)==P->Bench.Get(0)&&
    Old->Presets[1].LegacyWord==INDEX_NONE&&Kits::Valid(Old->Presets[1])&&
    !Old->LegacyCode(0)&&!Old->LegacyCode(1)&&Old->MasteryPaths.Num()==Total);
 FString Reason;
 TestTrue(TEXT("Recalling an actual older preset preserves a newer choice"),
    Old->SetLegacy(0,14)&&Kits::Commit(*Old,Old->Presets[1],Reason)&&Old->LegacyCode(0)==14);
 Old->MasteryPaths.Reset();
 Old->GunXP.SetNum(Archipelago::First);Old->Rolls.SetNum(Archipelago::First);
 Old->Owned.Add(Archipelago::First);
 Old->Normalize();
 TestTrue(TEXT("Old catalog grows without silently licensing a late weapon"),
    Old->GunXP.Num()==Total&&Old->GunXP[0]==L::FloorXP(80)&&Old->LegacyCode(0)==0&&
    Old->MasteryPaths.Num()==Total&&!Old->Owned.Contains(Archipelago::First)&&!Old->LegacyCode(Archipelago::First));
 Old->GunXP[2]=L::FloorXP(80);
 Old->MasteryPaths[2]=15;Old->Normalize();
 TestTrue(TEXT("Latent choices cannot follow an unowned drop"),!Old->MasteryPaths[2]&&!Old->SetLegacy(2,15));
 Old->SessionLocked=true;
 TestFalse(TEXT("Protected profiles reject Legacy writes"),Old->SetLegacy(0,1));
 Old->SessionLocked=false;

 for(int Id=0;Id<Total;++Id){
  P->Owned.AddUnique(Id);
  P->GunXP[Id]=L::FloorXP(80)+Id*71;
 }
 P->Normalize();
 if(!TestTrue(TEXT("One slot for every real gun"),P->Owned.Num()==Total&&P->MasteryPaths.Num()==Total))return false;
 TSet<int> Models;
 const auto XP=P->GunXP;
 const auto Arts=P->WeaponRanks;
 const auto Parts=P->Bench.Assembled;
 int Choices=0;
 for(int Id=0;Id<Total;++Id){
  const auto& Item=P->Gun(Id);
  Models.Add(Item.Model);
  P->SetLegacy(Id,0);
  const int Art=P->ArtPoints(Id),Magazine=P->MagazineFor(Id);
  const auto Direct=P->DamageFor(Id),Cadence=P->IntervalFor(Id),DPS=P->DPSFor(Id),Load=P->ReloadFor(Id);
  for(int Code=1;Code<=L::MaxWord;++Code)if(L::Valid(Code)){
   const bool Changed=P->SetLegacy(Id,Code);
   const auto Kit=L::Build(*P,Id,Code,P->LegacyMK(Id));
   if(!Changed||P->LegacyCode(Id)!=Code||!Kit.Ready()||Kit.Model!=Item.Model||Kit.Capacity!=Magazine||
      Kit.Period!=Cadence||P->ReloadFor(Id)!=Load||P->ArtPoints(Id)!=Art||P->GunLevel(Id)<80||
      !(Direct>0&&DPS>0&&Cadence>0&&Magazine>0)||
      !FMath::IsNearlyEqual(P->DamageFor(Id)/Direct,L::Direct(Code),.00001f)||
      !FMath::IsNearlyEqual(P->DPSFor(Id)/DPS,L::Direct(Code),.00001f)){
    AddError(FString::Printf(TEXT("Legacy coverage failed at gun %d model %d word %d"),Id,Item.Model,Code));
    return false;
   }
   ++Choices;
  }
  if(!P->SetLegacy(Id,0)||P->DamageFor(Id)!=Direct||P->DPSFor(Id)!=DPS){
   AddError(FString::Printf(TEXT("Gun %d did not return to stock values"),Id));return false;
  }
  P->SetLegacy(Id,1+Id%3+4*((Id/3)%4));
 }
 if(!TestTrue(TEXT("All catalog families, builds and XP above MK 80"),
    Choices==Total*12&&Models.Num()>=Arsenal::ModelCount&&P->LegacyMK(Total-1)>80))return false;
 for(int Model=0;Model<Arsenal::ModelCount;++Model)
  if(!TestTrue(TEXT("Every existing model has an active gun"),Models.Contains(Model)))return false;
 TestTrue(TEXT("No training, weapon XP or attachment cost"),XP==P->GunXP&&Arts==P->WeaponRanks&&Parts==P->Bench.Assembled);
 P->SetLegacy(0,15);
 const auto Saved=Kits::Capture(*P,0);
 P->Presets[0]=Saved;
 const auto Paths=P->MasteryPaths;
 const auto Archive=Image(P);
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Archive));
 if(!TestNotNull(TEXT("Gun Legacy in-memory SaveGame round trip"),Q))return false;
 Q->Normalize();
 if(!TestTrue(TEXT("Whole gun ledger and bound loadout survive"),
   Paths==Q->MasteryPaths&&Q->GunXP==XP&&Q->WeaponRanks==Arts&&Q->Bench.Assembled==Parts&&
   Saved.LegacyWord==15&&Q->Presets[0].LegacyWord==15&&Kits::Same(Saved,Q->Presets[0])))return false;
 Q->SetLegacy(0,0);
 const auto Stock=Kits::Capture(*Q,0);
 const auto Prior=Image(Q);
 auto* Preview=Kits::Preview(*Q,Saved,Reason);
 if(!TestTrue(TEXT("Preview copy, compare and state isolation"),
   !Kits::Same(Saved,Stock)&&Preview&&Preview->LegacyCode(0)==15&&!Q->LegacyCode(0)&&Image(Q)==Prior))return false;
 if(!TestTrue(TEXT("Recall the selected path only"),
   Kits::Commit(*Q,Saved,Reason)&&Q->MasteryPaths==Paths&&Q->GunXP==XP&&Q->WeaponRanks==Arts))return false;
 TestTrue(TEXT("A modern explicit original clears the path"),Kits::Commit(*Q,Stock,Reason)&&!Q->LegacyCode(0));
 Q->GunXP[0]=L::FloorXP(44);const auto Low=Image(Q);
 TestTrue(TEXT("No partial recall when finish is still locked"),
   !Kits::Commit(*Q,Saved,Reason)&&Reason.Contains(TEXT("MK 45"))&&Image(Q)==Low);
 for(int Broken:{-2,4,8,12,16,12345}){
  auto Corrupt=Saved;Corrupt.LegacyWord=Broken;
  TestTrue(TEXT("Corrupt loadout leaves progression intact"),
   !Kits::Valid(Corrupt)&&!Kits::Commit(*Q,Corrupt,Reason)&&Image(Q)==Low);
 }
 Q->MasteryPaths[0]=15;Q->MasteryPaths[1]=255;Q->MasteryPaths[2]=4;
 Q->GunXP[3]=L::FloorXP(19);Q->MasteryPaths[3]=13;
 Q->GunXP[4]=-9;Q->MasteryPaths[4]=1;Q->MasteryPaths.Add(1);Q->Normalize();
 TestTrue(TEXT("Salvage legal rows only, trim extra data, keep neighbors"),
   Q->MasteryPaths.Num()==Total&&Q->LegacyCode(0)==7&&!Q->LegacyCode(1)&&!Q->LegacyCode(2)&&
   Q->LegacyCode(3)==1&&Q->LegacyCode(4)==0&&Q->GunXP[4]==0&&Q->LegacyCode(5)==Paths[5]);
 Q->MasteryPaths.SetNum(6);Q->Normalize();
 TestTrue(TEXT("Extend short ledger with neutral rows"),
    Q->MasteryPaths.Num()==Total&&Q->LegacyCode(5)==Paths[5]&&!Q->LegacyCode(6)&&!Q->LegacyCode(Total-1));
 const auto Reference=Image(Q);
 auto* Loan=DuplicateObject<UFluxSave>(Q,GetTransientPackage());
 Loan->Bench.Range();
 TestTrue(TEXT("Practice bench opens all paths without manufacturing XP"),
    Loan->LegacyMK(4)==80&&Loan->GunLevel(4)==1&&Loan->SetLegacy(4,15)&&Loan->LegacyCode(4)==15&&
    Loan->GunXP==Q->GunXP&&Image(Q)==Reference&&!Q->LegacyCode(4)&&!Q->Bench.Loan);
 Loan->Bench.Loan=false;Loan->RepairGunLegacies();
 TestTrue(TEXT("Rank gate returns outside loan"),Loan->LegacyMK(4)==1&&!Loan->MasteryPaths[4]);
 AddInfo(FString::Printf(TEXT("Gun Legacy %d firearms, %d families, %d fits, tag-free migration and in-memory recall"),
    Total,Models.Num(),Choices));
 return true;
}
#endif
