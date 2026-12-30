#include "Progress.h"
#include "QuickRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxQuickSlots,"Flux.Ironwork.Quickdraw.Slots",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxQuickSlots::RunTest(const FString&)
{
 UFluxSave* P=NewObject<UFluxSave>();
 TestTrue(TEXT("Off on new profiles"),!P->QuickEnabled&&P->QuickSlots.Num()==6&&P->QuickId(0)<0);
 P->QuickSlots.Reset();P->RepairQuick();
 TestTrue(TEXT("Legacy inventory is not silently bound"),P->Owned.Num()==2&&!P->QuickEnabled&&P->QuickId(5)<0);
 P->QuickSlots={0,1,0,999,2,-7,0};P->QuickEnabled=true;P->RepairQuick();
 TestTrue(TEXT("Keep first legal copy in the same position"),P->QuickEnabled&&P->QuickSlots==TArray<int32>({0,1,-1,-1,-1,-1}));
 TestFalse(TEXT("No granting unowned gun"),P->QuickAssign(1,2));
 TestTrue(TEXT("Exchanging two slots is lossless"),P->QuickAssign(1,0)&&P->QuickId(0)==1&&P->QuickId(1)==0);
 TestTrue(TEXT("Clearing final slot returns Crew shortcut"),P->QuickAssign(1,-1)&&P->QuickEnabled&&P->QuickAssign(0,-1)&&!P->QuickEnabled);
 TestTrue(TEXT("No copies on starter fill"),P->QuickFill(1)==2&&P->QuickId(0)==1&&P->QuickFill(1)==0);
 for(int Id=2;Id<P->GunCount();Id++)P->Owned.Add(Id);
 P->Rolls[271].Favorite=true;P->Rolls[144].Favorite=true;
 TestTrue(TEXT("Pinned requests then other roles"),P->QuickFill(18)==4&&P->QuickId(0)==1&&P->QuickId(1)==0&&
  P->QuickId(2)+P->QuickId(3)==271+144&&P->QuickSlots.Contains(271));
 P->QuickEnabled=true;P->Equipped=0;P->Cycle(1);
 TestEqual(TEXT("Favorite press still cycles to first pin"),P->Equipped,144);
 P->Cycle(1);TestEqual(TEXT("Second pin unchanged"),P->Equipped,271);
 for(int Id=0;Id<P->GunCount();Id++){
  P->QuickAssign(Id%6,Id);
  if(P->QuickId(Id%6)!=Id)return false;
  for(int I=0;I<6;I++)if(P->QuickSlots.IndexOfByKey(P->QuickId(I))!=I)return false;
 }
 const auto Before=P->QuickSlots;
 P->GunXP[271]=155;P->Shards=9;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 UFluxSave* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Q)return false;
 Q->RepairQuick();
 TestTrue(TEXT("Round trip keeps inventory, XP, pins, operator and six bindings"),Q->QuickEnabled&&Q->QuickSlots==Before&&Q->Owned==P->Owned&&
  Q->GunXP[271]==155&&Q->Roll(271).Favorite&&Q->Shards==9&&Q->Equipped==271);
 Q->QuickSlots={-1,Q->GunCount()+1};Q->RepairQuick();
 TestTrue(TEXT("Corrupt empty config disarms shortcut"),!Q->QuickEnabled&&Q->QuickId(-1)<0&&Q->QuickId(6)<0);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxQuickPointer,"Flux.Ironwork.Quickdraw.Pointer",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxQuickPointer::RunTest(const FString&)
{
 using namespace QuickRules;
 for(int I=0;I<6;I++){
  const double Rad=I*60./Degrees,X=std::sin(Rad),Y=std::cos(Rad);
  FPointer Pad;
  TestEqual(TEXT("Held on entry cannot navigate"),Pad.Stick(X,Y),-1);
  Pad.Stick(0,0);
  TestEqual(TEXT("Drift ignored"),Pad.Stick(X*.4,Y*.4),-1);
  TestEqual(TEXT("Clockwise slot"),Pad.Stick(X,Y),I);
  Pad.Digital();TestEqual(TEXT("Stored stick cannot overwrite digital focus"),Pad.Stick(X,Y),-1);
  TestEqual(TEXT("Mouse shares clockwise slot"),Pad.Motion(X*90,Y*90),I);
 }
 FPointer J;
 J.Stick(0,0);J.Stick(0,1);
 TestEqual(TEXT("Hysteresis keeps focus"),J.Stick(.56,.84),0);
 TestEqual(TEXT("Clear rotation crosses edge"),J.Stick(.61,.78),1);
 TestTrue(TEXT("Digital wrap"),Step(5,1)==0&&Step(0,-1)==5);
 TestTrue(TEXT("Nominal base cone"),FMath::IsNearlyEqual(Diameter(45,10),20.,.0001));
 TestTrue(TEXT("Recalling does not clear active cooldown"),FMath::IsNearlyEqual(Ratio(Ratio(3,1,.7f),.7f,1),3.f));
 return true;
}
#endif
