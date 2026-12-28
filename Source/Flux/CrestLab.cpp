#include "WardenCrest.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWardenCrestCheck,"Flux.Expedition.CrestCollection",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FWardenCrestCheck::RunTest(const FString&)
{
 using namespace WardenCrest;
 int Checks=0,Stores=0;
 for(int Old=0;Old<=Mask;++Old){
  if(Clean(Old)!=Old)continue;
  for(int Lane:{1,2})for(int Seals=0;Seals<=7;++Seals)for(int Style=0;Style<12;++Style){
   const int Earned=Win(Lane,Seals,(Style&1)!=0,(Style&2)!=0,Style/4);
   const auto R=Quote(Old,Earned),Again=Quote(R.After,Earned);
   if((Old&R.After)!=Old||R.Gain!=Count(R.After)-Count(Old)||Again.Gain||Again.Finish||
      // The second route can add five new marks at once, plus completion.
      R.Training<0||R.Training>950||R.Metal<0||R.Metal>75||R.Sparks<0||R.Sparks>4||
      (R.Finish&&R.Repeat)||(((Earned&32)!=0)!=((Style&2)&&Style/4==1))){AddError(TEXT("Warden crest invariant 1 failed"));return false;}
   if(R.Repeat!=(Old==63&&Seals==7&&bool(Style&2))){AddError(TEXT("Warden crest invariant 2 failed"));return false;}
   ++Checks;
  }
 }
 if(!TestTrue(TEXT("Finishing five marks at once"),Quote(1,62).Training==950&&Quote(2,61).Training==950)){AddError(TEXT("Warden crest invariant 3 failed"));return false;}
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->Wave=4;P->TrekLane=1;P->TrekHall=1;
 Repair(*P);
 if(!TestTrue(TEXT("No retroactive claims"),Learned(*P)==0&&!Collect(*P,1,0,true,true,1).Gain)){AddError(TEXT("Warden crest invariant 4 failed"));return false;}
 int Hall=0;
 for(int Id=1;Id<=Rows;++Id){
  for(int Mode=0;Mode<3;++Mode){
   ++Hall;
   P->Wave=Hall*4;P->TrekPaid=P->TrekHall=Hall;P->TrekSeals=7;
   P->TrekLane=Mode?2:1;
   const int Before=P->GunXP[0];
   if(Collect(*P,0,0,true,true,1).Gain||Collect(*P,Id,MAX_int32,true,true,1).Gain||P->CrestThrough==Hall){AddError(TEXT("Warden crest invariant 5 failed"));return false;}
   const auto R=Collect(*P,Id,0,true,true,1);
   if(R.Gain!=(Mode==0?5:Mode==1?1:0)||R.Training!=(Mode==0?350:Mode==1?670:250)||
     R.Finish!=(Mode==1)||R.Repeat!=(Mode==2)||P->GunXP[0]!=Before+R.Training||
     P->CrestThrough!=Hall||Read(*P,Id)!=R.After){AddError(TEXT("Warden crest invariant 6 failed"));return false;}
   TArray<uint8> Bytes;
   if(!UGameplayStatics::SaveGameToMemory(P,Bytes)){AddError(TEXT("Warden crest invariant 7 failed"));return false;}
   P=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
   if(!P){AddError(TEXT("Warden crest invariant 8 failed"));return false;}
   Repair(*P);
   const auto Repeat=Collect(*P,Id,0,true,true,1);
   if(Read(*P,Id)!=R.After||Repeat.Training||Repeat.Metal||Repeat.Sparks||P->GunXP[0]!=Before+R.Training){AddError(TEXT("Warden crest invariant 9 failed"));return false;}
   ++Stores;
  }
 }
 if(!TestEqual(TEXT("Complete collection"),Learned(*P),Total)){AddError(TEXT("Warden crest invariant 10 failed"));return false;}
 P->TrekPaid=P->TrekHall=++Hall;P->Wave=Hall*4;
 P->GunXP[0]=MAX_int32-1;
 if(!TestTrue(TEXT("Bounded mastery"),Collect(*P,1,0,true,true,1).Training==1&&P->GunXP[0]==MAX_int32)){AddError(TEXT("Warden crest invariant 11 failed"));return false;}
 P->WardenCrests={255,32,2,49};P->CrestThrough=99999;Repair(*P);
 if(Learned(*P)!=4||Read(*P,4)!=49||Read(*P,1)||P->CrestThrough>Hall){AddError(TEXT("Warden crest invariant 12 failed"));return false;}
 for(int Mode:{0,2}){
  P->JourneyId=Mode;Repair(*P);
  if(Learned(*P)||P->CrestThrough||P->WardenCrests.Num()||Collect(*P,1,0,true,true,1).Gain){AddError(TEXT("Warden crest invariant 13 failed"));return false;}
 }
 UE_LOG(LogTemp,Display,TEXT("WardenCrest PASS checks=%d roundtrips=%d marks=%d"),Checks,Stores,Total);
 return true;
}
#endif
