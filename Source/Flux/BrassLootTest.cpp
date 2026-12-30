#include "ArsenalBook.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "LootUI.h"
#include "Finish.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBrassArsenal,"Flux.Brassline.Arsenal",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBrassArsenal::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=41;P->Level=970;
 for(int I=2;I<336;++I)P->Owned.Add(I);
 P->Equip(335);P->FocusGun=335;P->FocusProgress=2;
 P->GunXP[335]=94000;P->Rolls[335].Favorite=true;P->Rolls[335].TemperHits=360;P->Rolls[335].Refract=true;
 P->WeaponRanks.SetNum(336*15);P->Rolls.SetNum(336);P->GunXP.SetNum(336);P->Skins.SetNum(336);
 P->Normalize();
 if(!TestTrue(TEXT("Vanguard inventory preserved"),P->GunCount()==1120&&P->WeaponRanks.Num()==16800&&P->Rolls.Num()==1120&&
  P->Equipped==335&&P->GunXP[335]==94000&&P->Roll(335).Favorite&&P->Roll(335).Refract&&P->FocusGun==335&&
  P->FocusProgress==2&&P->Owned.Num()==336&&!P->BrassBank&&!P->BrassPaid))return false;
 const TCHAR* Art[]={TEXT("bobbin"),TEXT("ratchet"),TEXT("accord"),TEXT("shrike")};
 int LastLevel=0;
 for(int I=336;I<400;++I){
  const auto& G=P->Gun(I);const int F=BrassBook::Family(I);
  if(!TestTrue(TEXT("Family tier and mesh identity"),G.Model==43+F&&FString(Enamel::Model(G.Model))==Art[F]&&
   (I%16?G.Unlock>LastLevel:G.Unlock==2+F*2)&&G.Pellets==(F==1?8:1)&&G.Mag>0&&G.Interval>0&&P->CanTemper(I)))return false;
  LastLevel=G.Unlock;
  P->Owned.Add(I);P->Equip(I);
  for(int K=15;K<=16;++K){
   const int Mk=P->TierLevel(K);P->GunXP[I]=10*(Mk-1)*(Mk+6)-1;
   TestEqual(TEXT("Threshold minus one"),P->SignatureTier(I),K-1);P->AwardMastery(1);
   TestEqual(TEXT("Threshold"),P->SignatureTier(I),K);
  }
  P->Rolls[I].TemperHits=359;
  TestFalse(TEXT("No switching early"),P->SwapTemper(I));
  P->Rolls[I].TemperHits=360;
  TestTrue(TEXT("Switch on and back"),P->SwapTemper(I)&&P->Offense().Refract&&P->SwapTemper(I)&&!P->Offense().Refract);
  int Hits=360,Ammo=2;float Mana=0,Gate=0;
  KilnGrowth::FContact C{I,I,5,true,true,true,true,true,1,true,false};
  KilnGrowth::FShot Volley;
  for(int J=0;J<12;++J)Volley.Resolve(C,Hits,Mana,100,Gate,nullptr,&Ammo,3);
  TestTrue(TEXT("Single award"),Volley.Paid&&Ammo==3&&Gate==2.25f&&!Mana);
  KilnGrowth::FShot Other;
  C.Time=3;Other.Resolve(C,Hits,Mana,100,Gate,nullptr,&Ammo,3);
  TestTrue(TEXT("Full mag keeps the gate open"),!Other.Paid&&Gate==2.25f);
 }
 TestEqual(TEXT("Last Brassline unlock"),LastLevel,968);
 for(int Sort=0;Sort<5;++Sort)for(int Group=34;Group<=38;++Group){
  TSet<int> All;
  int Cursor=MoveLoot(P,-1,Sort,Group,0),Start=Cursor;
  do{
   if(!P->Owned.IsValidIndex(Cursor))return false;
   const int I=P->Owned[Cursor];
   if(!BrassBook::Gun(I)||All.Contains(I)||(Group>34&&P->Gun(I).Model!=Group+8))return false;
   All.Add(I);
   Cursor=MoveLoot(P,Cursor,Sort,Group,1);
  }while(Cursor!=Start);
  TestEqual(TEXT("Complete filtered list"),All.Num(),Group==34?64:16);
 }
 auto* Q=NewObject<UFluxSave>();
 Q->Wave=2;Q->Level=2;Q->Owned.Add(336);Q->Equip(336);
 for(int I=0;I<7;++I)Q->BrassDown(336,false);
 TestEqual(TEXT("No practice drill"),Q->Drill.Counts[0],0);
 for(int I=0;I<7;++I)Q->BrassDown(336,true);
 TestTrue(TEXT("One banked chance until level gate"),Q->BrassPaid==2&&Q->BrassBank==1&&Q->BrassReceipt==337&&Q->Owned.Num()==3);
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(Q,Data))return false;
 auto* Copy=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Copy)return false;
 Copy->Normalize();
 TestTrue(TEXT("Serializable progress only"),Copy->BrassPaid==2&&Copy->BrassBank==1&&!Copy->Drill.Counts[0]);
 Copy->Level=15;
 TestTrue(TEXT("Single earned delivery"),Copy->BrassDown(-1,true)==337&&Copy->Owned.Num()==4&&Copy->Roll(337).Primary==5&&
  !Copy->BrassBank&&Copy->BrassPaid==2&&Copy->BrassDown(-1,true)<0&&!Copy->LootSerial);
 for(int I=0;I<8;++I)Copy->BrassDown(336,true);
 TestTrue(TEXT("Reload protected"),!Copy->BrassBank&&Copy->Owned.Num()==4);
 Copy->BrassPaid=700;Copy->BrassBank=14;Copy->Normalize();
 TestTrue(TEXT("Unrepresented families cannot mint cards"),Copy->BrassPaid==2&&!Copy->BrassBank);
 return true;
}
#endif
