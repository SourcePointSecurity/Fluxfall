#include "Field.h"
#include "Honors.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHonorsTest,"Flux.Heirloom.Honors",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHonorsTest::RunTest(const FString&)
{
 auto* Chest=NewObject<UFluxSave>();
 Chest->CampaignSeed=757;Chest->Wave=3;Chest->Level=60;Chest->Normalize();Chest->BeginTempest(false);
 if(!TestTrue(TEXT("Strongbox available"),Chest->PrepareCase(false)))return false;
 const auto Offer=Chest->CaseOffer(0);
 TestTrue(TEXT("Preview and practice never credit"),!Chest->CollectCase(Offer,true)&&!Heirloom::Inspect(*Chest).CanWear(3));
 TestTrue(TEXT("One claim earns a permanent badge"),Chest->CollectCase(Offer,false)&&!Chest->CollectCase(Offer,false));
 ++Chest->Wave;Chest->Normalize();
 TestTrue(TEXT("New sector keeps paid strongbox"),Heirloom::Inspect(*Chest).CanWear(3));
 auto* P=NewObject<UFluxSave>();
 P->Owned={0,1,1,1,-1,1400};
 auto First=Heirloom::Inspect(*P);
 int Choice=0;
 TestTrue(TEXT("Duplicate and invalid IDs add no progress"),First.Have[0]==2&&!First.Toggle(1,Choice));
 P->Normalize();
 P->CampaignSeed=757;P->Wave=P->CacheWave=7;P->CacheMask=0;
 P->RollLoot(true,VaultTrail::ESource::Elite);
 TestFalse(TEXT("Elite roll is not a chest"),Heirloom::Inspect(*P).CanWear(2));
 P->CacheMask=1;P->RollLoot(true,VaultTrail::ESource::Cache);
 TestTrue(TEXT("One paid cache"),Heirloom::Inspect(*P).CanWear(2));
 P->WornHonor=2;P->CacheMask=0;P->Normalize();
 TestTrue(TEXT("Persistent cache stamp"),P->WornHonor==2);
 P->HonorClaims=0;P->CaseSector=P->Wave;P->CaseFind=100000;
 P->Normalize();P->Normalize();
 TestFalse(TEXT("Invalid offer stays ineligible on repeated normalization"),Heirloom::Inspect(*P).CanWear(3));
 P->HonorClaims=0;P->CacheMask=4;P->CaseSector=P->Wave;P->CaseFind=GalleryCase::Claimed;
 P->WornHonor=3;P->Normalize();
 TestTrue(TEXT("Migrate current legacy chest evidence"),P->WornHonor==3&&P->HonorClaims==7);
 P->WornHonor=12;P->Normalize();
 TestEqual(TEXT("Discard unearned selection"),P->WornHonor,0);
 P->WornHonor=MAX_int32;P->Normalize();
 TestEqual(TEXT("Discard unknown selection"),P->WornHonor,0);
 for(int I=0;I<P->GunCount();++I)P->Owned.AddUnique(I);
 P->GunXP[0]=104940;
 for(int I=0;I<6;++I)P->AwardSpellXP(I,280);
 P->BossKills=6;P->SigilKnown=15;
 const auto All=Heirloom::Inspect(*P);
 TestTrue(TEXT("Complete collection"),All.Earned==12&&All.Next==0&&All.Have[8]==168);
 for(int I=1;I<=12;++I){
  TestTrue(TEXT("Wear"),All.Toggle(I,Choice)&&Choice==I);
  TestTrue(TEXT("Remove"),All.Toggle(I,Choice)&&Choice==0);
 }
 P->WornHonor=12;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Copy)return false;
 Copy->Normalize();Copy->Normalize();
 TestTrue(TEXT("Worn ID survives GVAS and catalog repair"),Copy->WornHonor==12&&Copy->HonorClaims==7&&
  Copy->Owned==P->Owned&&Copy->GunXP==P->GunXP&&Copy->LootSerial==P->LootSerial);
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxHonorsTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static int Shots,Gold,Rolls;
 static bool Stop;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Stop=false;Shots=0;}
 if(Stop)return;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto End=[&](bool Good){
  Stop=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Honors complete FAIL t=%.2f"),F.Clock);}
  else{UE_LOG(LogTemp,Display,TEXT("Honors complete PASS shots=%d"),Shots);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||F.Story||F.Practice||F.Proof.Active||F.Clock>9||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxHonors"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){End(false);return;}
 auto& P=*F.P;auto& V=F.ArmoryDesk;
 auto At=[&](float T){return Previous<T&&F.Clock>=T;};
 auto Key=[&](float T,FKey K,float Span=.075f){
  if(At(T)||At(T+Span))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
   At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Pass,const TCHAR* What){
  if(Pass){UE_LOG(LogTemp,Display,TEXT("Honors OK %s"),What);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Honors failed %s t=%.2f selected=%d worn=%d"),What,F.Clock,V.Medal,P.WornHonor);}
 };
 auto Snap=[&](const TCHAR* File){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(File)+TEXT(".png")),false,false);
  ++Shots;
 };
 if(At(.12f)){
  F.Ready=F.Menu=true;F.Tree=F.Chart=F.HeroPage=false;F.Spawn=999;F.Left=12;F.BossPending=false;
  F.Cursor=F.LootFilter=F.LootSort=0;V.Reset();P.Owned={0,1,2};P.Equipped=P.WornHonor=P.HonorClaims=0;
  Gold=P.Alloy;Rolls=P.LootSerial;
  F.Practice=true;Check(!V.Handle(F,*PC,0,false)&&!V.Active,TEXT("Practice isolated"));F.Practice=false;
  F.Proof.Active=true;Check(!V.Handle(F,*PC,0,false)&&!V.Active,TEXT("Range isolated"));F.Proof.Active=false;
 }
 Key(.3f,EKeys::Gamepad_DPad_Right,.72f);
 Key(1.18f,EKeys::Gamepad_FaceButton_Top);
 Key(1.39f,EKeys::Gamepad_DPad_Right);Key(1.39f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.59f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.76f)){Check(V.Active&&V.Medal==2&&!P.WornHonor,TEXT("Navigation beats accept and locked stays locked"));Snap(TEXT("HonorsGoals"));}
 Key(1.95f,EKeys::Gamepad_DPad_Left);
 Key(2.16f,EKeys::Gamepad_FaceButton_Bottom,.45f);
 if(At(2.73f))Check(P.WornHonor==1&&V.Medal==1,TEXT("Hold equips once"));
 Key(2.88f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.02f))Check(V.Active&&!V.Medal&&!V.Timeline,TEXT("Original collection tab"));
 Key(3.17f,EKeys::Escape);
 if(At(3.35f)){Check(!V.Active&&F.Menu&&!P.Equipped,TEXT("Armory intact"));Snap(TEXT("HonorsArmory"));}
 if(At(3.59f)){
  for(int I=0;I<P.GunCount();++I)P.Owned.AddUnique(I);
  P.GunXP[0]=104940;P.BossKills=6;P.SigilKnown=15;P.HonorClaims=7;
  for(int I=0;I<6;++I)P.AwardSpellXP(I,280);
 }
 Key(3.78f,EKeys::End);Key(3.97f,EKeys::G);Key(4.16f,EKeys::Enter);
 if(At(4.33f))Check(V.Timeline&&V.Medal==1&&!P.WornHonor,TEXT("Keyboard removes"));
 Key(4.51f,EKeys::Up);Key(4.71f,EKeys::Left);Key(4.91f,EKeys::Enter);
 if(At(5.12f)){Check(V.Medal==12&&P.WornHonor==12&&V.Honors.Earned==12,TEXT("Wrap and equip complete catalog"));Snap(TEXT("HonorsCollection"));}
 Key(5.35f,EKeys::Escape);Key(5.35f,EKeys::Enter);
 if(At(5.57f)){
  Check(V.Active&&V.Timeline&&!V.Medal&&P.WornHonor==12&&P.Alloy==Gold&&P.LootSerial==Rolls&&!P.Equipped,TEXT("Back wins and no resource changes"));
  End(!Gallery||Shots==3);
 }
}
#endif
