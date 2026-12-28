#include "SpellPairs.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellPairsTest,"Flux.Launch.SpellPairs",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxSpellPairsTest::RunTest(const FString& Parameters)
{
 using namespace SpellPairs;
 auto* P=NewObject<UFluxSave>();
 int Checked=0;
 for(int Spec:{0,2}){
  P->Spec=Spec;
  if(Spec==2){
   for(int I=0;I<4*UFluxSave::SchoolCount;++I)P->RollTome(true);
   for(int I=0;I<UFluxSave::SchoolCount;++I){P->AwardSpellXP(I,1540);P->SpellLearn(I,2);}
  }
  for(int L=0;L<UFluxSave::SchoolCount;++L)for(int R=0;R<UFluxSave::SchoolCount;++R){
   if(L==R)continue;
   for(int K=0;K<UFluxSave::SchoolCount;++K)for(int Side:{0,1}){
    P->EquipSpell(0,L);P->EquipSpell(1,R);
    const auto Item=Project(L,R,K,Side,P->Spell(L).Cost,P->Spell(R).Cost,P->Spell(K).Cost);
    if(P->SpellSlot(0)!=L||P->SpellSlot(1)!=R||!Item.Rule)
     return TestTrue(TEXT("Reading the preview preserves both bindings"),false);
    const bool Changed=P->EquipSpell(Side,K);
    const int A=P->SpellSlot(0),B=P->SpellSlot(1);
    const auto Expected=!Changed?EBind::Keep:K==(Side?L:R)?EBind::Swap:EBind::Replace;
    if(Item.Change!=Expected||A!=Item.Left||B!=Item.Right||Item.Rule!=ArcPair::Rule(A,B)||
       !FMath::IsNearlyEqual(Item.Cost,P->Spell(A).Cost+P->Spell(B).Cost))
     return TestTrue(TEXT("Preview matches the real binding, rule and combined mana cost"),false);
    ++Checked;
   }
  }
 }
 constexpr int N=UFluxSave::SchoolCount;
 TestEqual(TEXT("All distinct pairs, replacement schools, two actions and two builds"),Checked,N*(N-1)*N*2*2);
 const auto Tail=Project(0,1,N-1,1,0,0,0);
 TestTrue(TEXT("Last school is available in the right slot"),Tail.Rule&&Tail.Left==0&&Tail.Right==N-1);
 TestTrue(TEXT("No fabricated effect for an invalid binding"),
  !Project(-1,0,1,0,0,0,0).Rule&&!Project(0,0,1,0,0,0,0).Rule&&
  !Project(0,1,N,1,0,0,0).Rule&&!Project(0,1,-1,0,0,0,0).Rule&&!Project(0,1,2,2,0,0,0).Rule);
 TestTrue(TEXT("Blocked wave and returning blades get different guidance"),
  FString(CastHint(4,false,false))!=CastHint(4,true,false)&&
  FString(CastHint(5,false,false))!=CastHint(5,false,true));
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace SpellPairs
{
 static TWeakObjectPtr<AField> ReferenceView;
 bool Before(const AField& F){return ReferenceView.Get()==&F&&F.Test&&F.TrialMode;}
}

void FluxPairLensTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static int Shots;
 static bool Done;
 if(Previous<=0||Owner.Get()!=&F){
  Owner=&F;Shots=0;Done=false;SpellPairs::ReferenceView.Reset();
 }
 if(Done)return;
 const float T=F.Clock;
 const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;SpellPairs::ReferenceView.Reset();F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("PairLens complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("PairLens complete PASS views=%d"),Shots);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>10||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPairLens"))||
    (Pictures&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto* P=F.P.Get();
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("PairLens OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PairLens FAIL %s t=%.2f school=%d node=%d slot=%d/%d"),Label,T,F.School,F.Node,P->SpellSlot(0),P->SpellSlot(1));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Pictures||F.TrialFail)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Previous capture finished"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Shots;
 };
 auto Pair=[&](int L,int R){return P->SpellSlot(0)==L&&P->SpellSlot(1)==R;};
 if(At(.11f)){
  F.Ready=true;P->CampaignSeed=F.Seed=757;P->Spec=0;F.Sector();
  F.Spawn=999;F.Evade=90;F.Tune[5]=0;
  FLoadoutRules::Repair(*P);P->Presets[0]=FLoadoutRules::Capture(*P,0);
  Check(Pair(0,1)&&FLoadoutRules::Valid(P->Presets[0]),TEXT("Starter spells and saved build"));
 }
 const bool Chord=T>.25f&&T<.62f;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,Chord?1.f:0.f,FMath::Max(.001f,T-Previous),1,FPlatformTime::Cycles64()));
 const auto B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 Key(.43f,EKeys::Gamepad_DPad_Up);
 Key(.75f,Y);Key(.96f,Y);
 if(At(1.17f)){
  Check(F.Menu&&F.Tree&&F.School==2&&F.Node==60&&Pair(0,1),TEXT("LT plus up then two schools, no auto-equip"));
  SpellPairs::ReferenceView=&F;
  Snap(TEXT("PairLensBefore"));
 }
 if(At(1.48f))SpellPairs::ReferenceView.Reset();
 if(At(1.67f)){
  Check(!SpellPairs::Before(F)&&Pair(0,1)&&F.School==2,TEXT("Comparison is read-only"));
  Snap(TEXT("PairLensCompare"));
  F.Magic.Cooldown[2]=2.3f;
 }
 Key(1.95f,EKeys::Gamepad_LeftTrigger);
 if(At(2.14f)){
  Check(Pair(2,1)&&FMath::IsNearlyEqual(F.Magic.Cooldown[2],2.3f),TEXT("Bind left keeps fire and school timer"));
  Snap(TEXT("PairLensSwap"));
 }
 Key(2.42f,EKeys::Gamepad_RightTrigger);
 Key(2.63f,EKeys::Gamepad_RightTrigger);
 if(At(2.83f))Check(Pair(1,2)&&FMath::IsNearlyEqual(F.Magic.Cooldown[2],2.3f),TEXT("Swap then unchanged bind keeps both timers"));
 Key(3.01f,B);Key(3.22f,B);
 if(At(3.4f)){
  Check(!F.Tree&&!F.Menu&&Pair(1,2),TEXT("Back through armory to combat"));
  P->Spec=2;P->Level=80;
  for(int I=0;I<4*UFluxSave::SchoolCount;++I)P->RollTome(true);
  P->AwardSpellXP(5,1540);
  for(int I:{0,1,2,3,4,5,4,7})P->SpellLearn(5,I);
 }
 Key(3.58f,EKeys::G);Key(3.8f,EKeys::C);Key(4.0f,EKeys::C);Key(4.2f,EKeys::C);
 Key(4.4f,EKeys::U);Key(4.6f,EKeys::C);Key(4.8f,EKeys::Up);Key(5.f,EKeys::Right);
 if(At(5.19f)){
  Check(F.Menu&&F.Tree&&F.School==5&&F.Node==67&&P->Spell(5).Mode==2&&Pair(4,2),TEXT("Keyboard Crown comparison with learned branch"));
  Snap(TEXT("PairLensCrown"));
 }
 Key(5.47f,EKeys::P);
 if(At(5.66f))Check(Pair(4,5)&&F.Magic.Mana==F.Magic.MaxMana,TEXT("Right bind spends no mana"));
 Key(5.83f,EKeys::Escape);Key(6.04f,EKeys::H);Key(6.25f,EKeys::Gamepad_Special_Left);
 if(At(6.45f)){
  Check(F.HeroPage&&F.Builds.Active&&F.LoadoutPreview&&F.LoadoutPreview->SpellSlot(0)==0&&
   F.LoadoutPreview->SpellSlot(1)==1&&Pair(4,5),TEXT("Saved and active pair descriptions are independent"));
  Snap(TEXT("PairLensBuild"));
 }
 Key(6.8f,B);
 if(At(7.09f)){
  Check(!F.Builds.Active&&F.HeroPage&&Pair(4,5),TEXT("Backing out keeps the active pair"));
  Stop(!Pictures||Shots==5);
 }
}
#endif
