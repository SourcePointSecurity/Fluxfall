#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVanguardSigilTest,"Flux.Vanguard.Sigils",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FVanguardSigilTest::RunTest(const FString&)
{
 using namespace VanguardInk;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;
 P->Spellbooks[1].CatalystMask=511;
 P->Spellbooks[1].ActiveCatalyst=8;
 P->Normalize();
 TestTrue(TEXT("Legacy masks cannot grant sigils"),P->Spellbooks[1].CatalystMask==31&&!P->Catalyst(1)&&!P->SigilShelf().Known);
 TestTrue(TEXT("Forged catalyst bits cannot bypass the legendary tome"),!P->CatalystOwned(1,4));
 for(int I=1;I<=4;++I)TestTrue(TEXT("Ordinary tome cycle"),P->CycleCatalyst(1)&&P->Catalyst(1)==I%4);
 P->Spellbooks[1].Grade=3;P->Normalize();
 for(int I=1;I<=5;++I)TestTrue(TEXT("Complete legendary cycle"),P->CycleCatalyst(1)&&P->Catalyst(1)==I%5);
 TestTrue(TEXT("No premature credit"),!P->EarnSigil(1,true,true)&&!P->SetSigil(1,1));
 P->Wave=6;
 TestTrue(TEXT("No practice claim"),!P->EarnSigil(1,true,false)&&!P->SigilWave);
 TestTrue(TEXT("Collection"),P->EarnSigil(2,false,true)==1&&!P->EarnSigil(1,true,true));
 TestTrue(TEXT("Not etched on same sector"),!P->EarnSigil(2,true,true)&&!P->SigilShelf().Fine(2));
 const auto Before=P->Spell(0);
 TestTrue(TEXT("Freely equip on eligible school"),P->SetSigil(0,2)&&!P->SetSigil(0,2)&&P->Catalyst(0)==6);
 TestTrue(TEXT("No passive damage, cooldown, mana bonus"),P->Spell(0).Damage==Before.Damage&&P->Spell(0).Cost==Before.Cost&&
  P->Spell(0).Cooldown==Before.Cooldown);
 for(int I=0;I<160;++I)P->RollTome(true);
 TestEqual(TEXT("First school tome respects sigil"),P->Catalyst(0),6);
 P->Wave=9;
 TestEqual(TEXT("Interrupt grants etched"),P->EarnSigil(1,true,true),2);
 P->Wave=17;
 TestEqual(TEXT("Second appointment upgrades"),P->EarnSigil(2,false,true),2);
 TestTrue(TEXT("One per school"),P->SetSigil(1,1)&&P->Catalyst(1)==5&&P->Catalyst(0)==6);
 P->Presets[0]=FLoadoutRules::Capture(*P,0);
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Write temporary profile image"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Copy=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Read temporary profile image"),Copy))return false;
 Copy->Normalize();
 TestTrue(TEXT("No retry payment after restore"),Copy->SigilWave==17&&Copy->SigilEtched==3&&!Copy->EarnSigil(4,true,true));
 TestTrue(TEXT("Reversible"),Copy->SetSigil(0,0)&&!Copy->Catalyst(0)&&Copy->CatalystOwned(0,6));
 FString Reason;
 TestTrue(TEXT("Restore both catalysts"),FLoadoutRules::Commit(*Copy,Copy->Presets[0],Reason)&&Copy->Catalyst(0)==6&&Copy->Catalyst(1)==5);
 auto Fake=Copy->Presets[0];Fake.CoreA=8;
 TestTrue(TEXT("No equipment injection"),!FLoadoutRules::Commit(*Copy,Fake,Reason)&&!Reason.IsEmpty()&&Copy->Catalyst(0)==6);
 Copy->SigilKnown=16;Copy->SigilEtched=15;Copy->SigilWave=400;Copy->Normalize();
 TestTrue(TEXT("Fail closed on invalid ownership"),!Copy->SigilKnown&&!Copy->SigilEtched&&Copy->SigilWave==17&&!Copy->Catalyst(0));
 for(int Kind=1;Kind<=4;++Kind){
  Primer D;auto Ticket=D.CastPaid(Catalyst(Kind),0,true);
  TestTrue(TEXT("One ticket"),D.Arm(Ticket,1)&&!D.Arm(Ticket,2));
  Shot S{D.Release(1,true),2,400,true,true,true,false,false,true,true,true,true};
  bool Used=false;
  TestTrue(TEXT("First positive contact"),D.Resolve(S,Used)>0);
  TestTrue(TEXT("Multi-pellet trigger cannot repeat"),!D.Resolve(S,Used));
  auto NewTicket=D.CastPaid(Catalyst(Kind),1,false);D.Reset();
  TestFalse(TEXT("Reset invalidates summon"),D.Arm(NewTicket,2));
 }
 return true;
}
#endif
