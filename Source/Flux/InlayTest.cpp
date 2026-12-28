#include "Inlay.h"
#include "Progress.h"
#include "CrewRules.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxInlayTest,"Flux.Filigree.Sets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxInlayTest::RunTest(const FString& Parameters)
{
 using namespace Filigree;
 auto Copy=[&](UFluxSave* A)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(A,Data))return nullptr;
  UFluxSave* B=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(B)B->Normalize();
  return B;
 };
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->Wave=1;P->CampaignSeed=757;P->Normalize();
 TestTrue(TEXT("An unsigned route is a preview only"),!P->InlayBag&&P->InlayFits.Num()==Crew::Count&&!Kit(*P));
 const auto Stock=P->PlateStock;
 const int Money=P->Alloy;
 int Pairs=0,FullSets=0,Kits=0;
 for(int Code=0;Code<4096;++Code){
  if(Code!=Restore(Code,Full))continue;
  ++Kits;
  int Two=0,Four=0;
  for(int S=0;S<Sets;++S){Two+=Tier(Code,S)==2;Four+=Tier(Code,S)==4;}
  if(Two>2||Four>1||(Two&&Four))return false;
  Pairs+=Two==2;FullSets+=Four;
  for(int Item=0;Item<Pieces;++Item){
   const int NextCode=Toggle(Code,Item);
   if(NextCode!=Restore(NextCode,Full))return false;
   for(int K=0;K<Slots;++K)if(K!=Socket(Item)&&At(Code,K)!=At(NextCode,K))return false;
  }
 }
 TestTrue(TEXT("Every legal fit includes exactly 90 two-pair arrangements and six full choices"),Kits==2401&&Pairs==90&&FullSets==6);
 for(int Seed=1;Seed<=256;++Seed){
  int Bag=0,Code=0;
  for(int K=0;K<Pieces;++K){
   const int Id=Next(Bag,-1,Seed);
   if(!Valid(Id)||Has(Bag,Id))return false;
   Bag|=Bit(Id);Code=Toggle(Code,Id);
   if(K==1&&Tier(Code,Group(Id))!=2)return false;
   if(K==3){
    int Matches=0;
    for(int S=0;S<Sets;++S)Matches+=Tier(Code,S)==2;
    if(Matches!=2)return false;
   }
  }
  if(Bag!=Full||Next(Bag,0,Seed)!=INDEX_NONE)return false;
 }
 P->InlayPin=22;
 TestTrue(TEXT("A target cannot be worn before it drops"),!FChange{}.Set(*P,22));
 P=Copy(P);
 if(!TestNotNull(TEXT("In-memory target before first victory"),P))return false;
 TestTrue(TEXT("Pin survives"),P->InlayPin==22&&!P->InlayBag);
 P->Wave=2;TestTrue(TEXT("Receipt pays once"),Repair(*P,Crew::Count)==1&&Repair(*P,Crew::Count)==0&&Has(P->InlayBag,22)&&P->InlayPin==23);
 P->Wave=3;TestTrue(TEXT("Room two gives no piece"),!Repair(*P,Crew::Count));
 P->Wave=4;TestTrue(TEXT("A paid exact choice honors a different pin after settlement"),
  Repair(*P,Crew::Count,4)==1&&Has(P->InlayBag,4)&&P->InlayPin==23&&Repair(*P,Crew::Count,5)==0);
 P->Wave=5;P->TrekPaid=1;
 TestTrue(TEXT("Repeated choice redirects to the normal missing pool"),Repair(*P,Crew::Count,4)==1&&Has(P->InlayBag,23));
 FChange Swap;
 TestTrue(TEXT("Fit and undo"),Swap.Set(*P,22)&&Swap.Set(*P,23)&&Tier(Kit(*P),Gale)==2&&Swap.Undo(*P)&&!Tier(Kit(*P),Gale)&&Swap.Undo(*P));
 P->Hero=Crew::Cairn;
 TestTrue(TEXT("A previous operator's undo is never applied"),!Kit(*P)&&!Swap.Undo(*P));
 P->Wave=33;P->TrekPaid=8;
 TestTrue(TEXT("Historical balance catches up exactly"),Repair(*P,Crew::Count)==21&&P->InlayBag==Full&&P->InlayPin==-1);
 for(int I=0;I<4;++I)if(!Swap.Set(*P,4+I))return false;
 P->Presets[0]=FLoadoutRules::Capture(*P,1);
 P->Hero=0;
 const auto Snapshot=P->InlayFits;
 const auto Guns=P->Owned;
 P=Copy(P);if(!TestNotNull(TEXT("Profile reload"),P))return false;
 TestTrue(TEXT("Capped collection, per-operator choices, currency, plate and guns survive"),
   P->InlayFits==Snapshot&&P->InlayBag==Full&&Tier(Kit(*P),Gale)==2&&P->Alloy==Money&&P->PlateStock==Stock&&P->Owned==Guns);
 FString Why;
 TestTrue(TEXT("Build recall uses the operator's current armor set"),
  FLoadoutRules::Commit(*P,P->Presets[0],Why)&&P->Hero==Crew::Cairn&&Tier(Kit(*P),Kiln)==4&&P->InlayFits==Snapshot);
 P->InlayFits={-1,4096,4095};P->InlayFits.SetNumZeroed(Crew::Count*3);P->InlayPin=MAX_int32;
 P->Normalize();
 TestTrue(TEXT("Repair strips invalid fields and the pin on a complete collection"),
  P->InlayFits.Num()==Crew::Count&&!P->InlayFits[0]&&!P->InlayFits[1]&&!P->InlayFits[2]&&P->InlayPin<0);
 P->InlayFits.Reset();P->InlayBag=0;P->InlayRecent=INDEX_NONE;P->Wave=9;P->TrekPaid=2;
 P->Normalize();
 TestTrue(TEXT("Legacy absent arrays collect two cleared keeps without auto-equipping"),
  Size(P->InlayBag)==6&&!Kit(*P)&&P->InlayFits.Num()==Crew::Count);
 const int Bag=P->InlayBag;
 P=Copy(P);
 if(!TestNotNull(TEXT("Repaired roundtrip"),P))return false;
 TestTrue(TEXT("Reload, retry and arbitrary extra store calls give nothing"),Bag==P->InlayBag&&!Repair(*P,Crew::Count));
 for(int J:{0,2}){
  auto* Q=NewObject<UFluxSave>();Q->JourneyId=J;Q->CampaignSeed=757;Q->Wave=100;Q->Normalize();
  TestTrue(TEXT("Campaign and Swarm stay untouched"),!Q->InlayBag&&!Q->InlayFits.Num()&&!Repair(*Q,Crew::Count)&&!Kit(*Q));
 }
 FTrigger Open;
 TestTrue(TEXT("A held trigger must release before opening"),!Open.Rising(1,true,true)&&!Open.Rising(.14f,false,true)&&Open.Rising(.8f,false,true)&&!Open.Rising(.9f,false,true));
 FPointer Cursor;Cursor.Start(0);
 TestTrue(TEXT("No held-stick carryover, no diagonals"),!Cursor.Move(0,0,1,0)&&!Cursor.Move(0,0,0,0)&&Cursor.Move(0,0,1,1)&&!Cursor.AtId);
 for(int S=0;S<Sets;++S){
  int FullCode=0;
  for(int K=0;K<Slots;++K)FullCode=Put(FullCode,K,S*Slots+K);
  FBeat Beat;Beat.Bind(1,FullCode,0);Beat.Step(.51f,1);
  const uint32 Early=Beat.Ticket();
  Beat.Reload(14,30);
  if(Beat.Forge>0)return false;
  Beat.Reload(15,30);Beat.Wound(20);
  const auto Run=Beat.Dash(25,100);
  const auto First=Beat.Cast(7,2,0),Second=Beat.Cast(3,16,5);
  const auto One=Beat.Contact(Beat.Ticket(),true,true,7,15,30,2);
  const auto Two=Beat.Contact(Beat.Ticket(),true,true,7,15,30,2);
  TestTrue(TEXT("Timed ability only activates its matching specialty"),
    One.Lock==(S==Quay?4:0)&&One.Cinders==(S==Kiln?4:0)&&
    First.Mana==0&&Second.Mana==(S==Loom?8:0)&&Second.Cool==(S==Loom?1.8f:0)&&
    Two.Power==(S==Choir?1.6f:0)&&Two.Hush==(S==Choir?3:0)&&
    Run.Heal==(S==Reef?6.f:0.f)&&Run.Guard==(S==Reef?8.f:0.f)&&
    One.Ammo==(S==Gale?5:0)&&One.ReturnDash==(S==Gale));
  TestFalse(TEXT("Recovery applies"),Beat.Armed(S));
  Beat.Bind(2,0,1);Beat.Bind(1,FullCode,0);
  TestTrue(TEXT("Refitting keeps recovery and invalidates delayed hits"),!Beat.Armed(S)&&Beat.Ticket()!=Early);
  Beat.Step(Rest(S)+.02f,0);TestTrue(TEXT("Recovery releases after real play"),Beat.Armed(S));
 }
 return true;
}
#endif
