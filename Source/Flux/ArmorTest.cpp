#include "Field.h"
#include "Armor.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArmorProfileTest,"Flux.Armor.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArmorProfileTest::RunTest(const FString& Parameters)
{
 using namespace UndertowPlate;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=42;
 P->PlateStock.Reset();P->Plate=5;P->Lining=4;P->PlateOrder=10;P->PlatePhase=-5;P->PlateWave=99;
 P->Normalize();
 TestTrue(TEXT("Default Reef is owned but not worn"),P->PlateRank(Reef)==1&&!P->PlateRank(Skiff)&&
  P->PlateStock.Num()==Count&&P->Plate<0&&P->Lining==0&&P->PlateOrder<0&&!P->PlatePhase&&!P->PlateWave);
 const auto Before=P->PlateStock;
 P->PlateOrder=Ballast;P->PlatePhase=2;
 TestTrue(TEXT("A practice clear has no rewards or consumption"),P->ClaimPlate(true).Item<0&&Before==P->PlateStock&&
  !P->PlateWave&&P->PlatePhase==2);
 const auto Find=P->ClaimPlate(false);
 TestTrue(TEXT("Due order grants the requested item"),Find.Focused&&Find.Item==Ballast&&P->PlateRank(Ballast)==1&&
  P->PlatePhase==0&&P->PlateWave==42&&P->FitPlate(Ballast,0));
 TestTrue(TEXT("Same sector cannot pay twice"),P->ClaimPlate(false).Item<0&&P->PlateStock[Ballast]==1&&P->PlatePhase==0);
 auto& N=P->PlateStock[Ballast];
 P->Alloy=200;const FQuote First{Ballast,N,Price(N,P->Level)};
 TestTrue(TEXT("Quote bound to the selected item"),!P->BuyPlate(Skiff,First)&&P->Alloy==200);
 TestTrue(TEXT("One purchase per quote"),P->BuyPlate(Ballast,First)&&!P->BuyPlate(Ballast,First)&&P->Alloy==183&&N==2);
 TestTrue(TEXT("Level and lining locks"),!Price(N,1)&&!P->FitPlate(Ballast,1)&&!P->FitPlate(Skiff,0));
 P->Level=3;
 const FQuote Second{Ballast,N,Price(N,P->Level)};
 TestTrue(TEXT("Alternate lining requires rank three"),P->BuyPlate(Ballast,Second)&&P->FitPlate(Ballast,2)&&N==4&&P->Alloy==143);
 P->Presets[0]=FLoadoutRules::Capture(*P,2);
 P->Presets[1]=P->Presets[0];P->Presets[1].PlateId=Legacy;P->Presets[1].PlateStyle=0;
 P->FitPlate(-1,0);P->Presets[2]=FLoadoutRules::Capture(*P,1);
 P->Presets[3]=P->Presets[0];P->Presets[3].PlateStyle=99;
 P->PlateStock[Lantern]=18;P->FitPlate(Lantern,1);
 P->Owned.AddUnique(216);P->GunXP[216]=900;P->Rolls[216].Favorite=true;P->Rolls[216].TemperHits=77;
 TArray<uint8> Data;
 UGameplayStatics::SaveGameToMemory(P,Data);
 auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("In-memory plate profile"),Restored))return false;
 Restored->Normalize();P=Restored;
 TestTrue(TEXT("Load preserves deposits, order, stock, armor and old rewards"),P->PlateWave==42&&P->PlatePhase==0&&
  P->PlateOrder==Ballast&&P->Plate==Lantern&&P->Lining==1&&P->PlateStock[Lantern]==18&&
  P->Alloy==143&&P->PlateRank(Ballast)==3&&P->ClaimPlate(false).Item<0&&P->Rolls[216].Favorite&&
  P->GunXP[216]==900&&P->Rolls[216].TemperHits==77);
 FString Why;
 TestTrue(TEXT("Malformed lining keeps overwrite protection"),P->Presets[3].Version<0);
 TestTrue(TEXT("Old build keeps live armor"),FLoadoutRules::Commit(*P,P->Presets[1],Why)&&P->Plate==Lantern&&P->Lining==1);
 TestTrue(TEXT("Unarmored preset explicitly removes armor"),FLoadoutRules::Commit(*P,P->Presets[2],Why)&&P->Plate<0&&P->Lining==0);
 P->Level=300;P->PlateStock[Ballast]=26;
 TestTrue(TEXT("Preset equips current enhanced rank"),FLoadoutRules::Commit(*P,P->Presets[0],Why)&&P->Plate==Ballast&&
  P->Lining==2&&P->PlateRank(Ballast)==8&&P->PlateStock[Ballast]==26&&P->Alloy==143);
 auto Unavailable=P->Presets[0];Unavailable.PlateId=Skiff;Unavailable.Spec=2;
 TestTrue(TEXT("Unavailable build rejects before commit"),!FLoadoutRules::Commit(*P,Unavailable,Why)&&!Why.IsEmpty()&&
  P->Spec==0&&P->Plate==Ballast&&P->Lining==2);
 P->PlateStock={-10,MAX_int32,1,1,0,0,99};P->Lining=2;P->PlateOrder=Skiff;P->Normalize();
 TestTrue(TEXT("Clipped data never creates an impossible lining"),P->PlateStock.Num()==Count&&P->PlateStock[Reef]==1&&
  P->PlateRank(Skiff)==8&&P->PlateStock[Skiff]==40&&P->PlateOrder<0&&P->Plate==Ballast&&P->Lining==0);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArmorEffectsTest,"Flux.Armor.Effects",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArmorEffectsTest::RunTest(const FString& Parameters)
{
 // Shared portable effects begin.
 using namespace UndertowPlate;
 const FContact Hit{EEvent::Impact,100,100,30,false};
 const FContact Spell{EEvent::Spell,100,100};
 const FContact Dash{EEvent::Dash,100,100};
 auto Nearly=[](float A,float B){return A-B<.0001f&&B-A<.0001f;};
 FState T;
 auto S=Build(Reef,0,1);
 TestTrue(TEXT("Chip damage leaves Reef ready"),T.React(S,{EEvent::Impact,100,100,9})==0&&!T.Serial);
 TestTrue(TEXT("First qualifying heavy hit"),Nearly(T.React(S,Hit),14.4f)&&T.Serial==1&&T.Cool==7&&T.Life==0);
 TestTrue(TEXT("Single hit only"),T.React(S,Hit)==0&&T.Serial==1);
 T.Change();S=Build(Skiff,1,6);T.React(S,Dash);
 TestTrue(TEXT("Gear swap cannot bypass recovery"),T.Speed()==1&&T.Cool==7&&T.Serial==1);
 T.Step(S,7.1f,0,0,true,100);T.React(S,Dash);
 TestTrue(TEXT("Dash triggers movement and mitigation"),Nearly(T.Speed(),1.21f)&&Nearly(T.React(S,Hit),4.8f)&&T.Life==3.5f);
 T.Change();TestTrue(TEXT("Effects end on change"),T.Speed()==1&&T.Cool==5);
 T={};S=Build(Lantern,0,1);T.React(S,Spell);
 TestTrue(TEXT("Spell creates limited reserve"),Nearly(T.Reserve,10)&&Nearly(T.React(S,{EEvent::Impact,100,100,6}),6)&&Nearly(T.Reserve,4));
 T.React(S,Spell);
 TestTrue(TEXT("A second spell cannot stack"),T.Serial==1&&Nearly(T.React(S,Hit),4)&&T.Reserve==0&&T.Life==0);
 T={};S=Build(Lantern,1,8);T.React(S,Spell);T.Step(S,.1f,.9f,0,true,50);
 TestTrue(TEXT("Max health shrink trims but growth never tops up"),Nearly(T.Reserve,6));
 T.Step(S,.1f,.9f,0,true,100);TestTrue(TEXT("Guard cannot be refilled via returning build"),Nearly(T.Reserve,6));
 for(int Hz:{30,60,120,144}){
  T={};S=Build(Ballast,0,1);
  for(int I=0;I<Hz/2;++I)T.Step(S,1.f/Hz,1,0,true,100);
  TestTrue(TEXT("Aim requires committed stance"),T.React(S,Hit)==0&&T.Serial==0);
  for(int I=0;I<Hz/2;++I)T.Step(S,1.f/Hz,1,0,true,100);
  TestTrue(TEXT("Stance intercept"),Nearly(T.React(S,Hit),8.1f)&&T.Serial==1);
  T.Step(S,.01f,1,66,true,100);
  TestTrue(TEXT("Movement ends protection before next impact"),T.Life==0&&T.Cool>5&&T.React(S,Hit)==0);
 }
 T={};S=Build(Ballast,1,3);T.Step(S,.5f,1,345,false,100);
 TestTrue(TEXT("Airborne cannot brace"),T.Braced==0);
 T.Step(S,.5f,1,345,true,100);TestTrue(TEXT("Gimbal allows walking"),T.React(S,Hit)>0);
 T={};S=Build(Tideslip,0,1);
 TestTrue(TEXT("Tideslip ignores safe hits"),!T.React(S,Hit)&&!T.Serial);
 TestTrue(TEXT("Shield break without HP damage grants escape"),!T.React(S,{EEvent::Impact,100,100,0,true})&&Nearly(T.Speed(),1.2f));
 T={};TestTrue(TEXT("Low health trigger catches threatening hit"),Nearly(T.React(S,{EEvent::Impact,70,100,30}),7.8f));
 T={};S=Build(Foundry,0,1);
 T.React(S,{EEvent::Reload,80,100,0,false,5,10});T.React(S,{EEvent::Reload,79,100,0,false,4,10});
 TestTrue(TEXT("Partial or healthy reload grants nothing"),!T.Serial);
 T.React(S,{EEvent::Reload,79,100,0,false,5,10});
 TestTrue(TEXT("Completed reload banks a single reserve"),Nearly(T.Reserve,13)&&T.Serial==1);
 T.Step(S,8.1f,0,0,true,100);TestTrue(TEXT("Reserve expires"),!T.Life&&!T.Reserve&&T.Cool>0);
 for(int Id=0;Id<Count;++Id)for(int R=1;R<=Cap;++R)for(int L=0;L<3;++L){
  const auto K=Build(Id,L,R);
  TestTrue(TEXT("Lining rank gate"),K.Equipped()==(R>=StyleRank||L==0));
  if(!K.Equipped())continue;
  FState Unit;
  Unit.Step(K,2,1,0,true,100);
  Unit.React(K,Dash);Unit.React(K,Spell);Unit.React(K,{EEvent::Reload,55,100,0,false,10,10});
  for(EEvent E:{EEvent::Critical,EEvent::Takedown,EEvent::Assist})Unit.React(K,{E,55,100});
   const float Reduced=Unit.React(K,{EEvent::Impact,55,100,80,true,0,10});
  TestTrue(TEXT("All legal builds work, leave risk and incur one cooldown"),Reduced>0&&Reduced<80&&Unit.Serial==1&&Unit.Cool>=5&&Unit.Speed()<=1.29f);
 }
 // Shared portable effects end.
 return true;
}
#endif

// -FluxTrial -FluxArmor [-FluxShots]. Exercise the actual player inputs,
// fitting room, callbacks and the sector-clear transaction on disposable data.
void AField::ArmorTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.072f)){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Armor OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Armor FAILED %s t=%.2f menu=%d crew=%d row=%d plate=%d lining=%d cool=%.2f %s"),
    What,Clock,int32(Menu),int32(HeroPage),Ward.Row,P->Plate,P->Lining,Ward.Cool,*Ward.Notice);
  }
 };
 auto Capture=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 auto Quiet=[&](){
  Spawn=999;
  for(auto& B:Bots){B.Stun=99;B.Attack=99;}
 };
 if(Tap(.08f)){
  P=NewObject<UFluxSave>();P->CampaignSeed=Seed=757;P->Alloy=410;P->Level=12;
  P->PlateStock={6,2,4,6,0,4};P->RepairArmor();Sector();Quiet();
 }
 const bool Hold=Clock>=5.35f&&Clock<6.68f;
 const bool Watch=Clock>=3.48f&&Clock<3.61f;
 const bool ReleaseRight=Clock>=5.45f&&Clock<5.58f;
 Axis(EKeys::Gamepad_RightTriggerAxis,Hold&&!ReleaseRight?.85f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,Watch||Hold||(Clock>=6.97f&&Clock<7.83f)||(Clock>=9.47f&&Clock<10.79f)?.95f:0.f);
 Axis(EKeys::Gamepad_RightX,Hold?.75f:0.f);
 Button(.27f,EKeys::Gamepad_FaceButton_Bottom);
 Button(.47f,EKeys::Gamepad_DPad_Left);
 Button(.66f,EKeys::Gamepad_LeftThumbstick);
 Button(.85f,EKeys::Gamepad_DPad_Right);
 Button(1.04f,EKeys::Gamepad_FaceButton_Top);
 Button(1.23f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(1.39f)){
  Check(Ready&&Menu&&HeroPage&&Ward.Active&&Ward.Row==1&&Ward.Offer.Cost==40&&P->Alloy==410&&
   P->PlateOrder==1&&P->Plate<0&&!Builds.Active&&!Settings,TEXT("Crew opens armor and quotes before spending"));
  Capture(TEXT("ArmorQuote"));
 }
 Button(1.55f,EKeys::Gamepad_DPad_Down);Button(1.55f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.70f)){
  Check(!Ward.Offer.Open()&&Ward.Row==3&&P->Alloy==410&&P->Plate<0,TEXT("navigation cancels even with same-frame confirmation"));
 }
 Button(1.79f,EKeys::Gamepad_DPad_Up);
 Button(1.96f,EKeys::Gamepad_FaceButton_Left);
 Button(2.13f,EKeys::Gamepad_FaceButton_Bottom);
 Button(2.31f,EKeys::Gamepad_RightShoulder);
 Button(2.49f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(2.64f)){
  Check(P->Alloy==370&&P->Plate==1&&P->PlateRank(1)==3&&P->Lining==1&&!CrewMenu.Advanced,
   TEXT("one upgrade, lining and equip with no talent input leak"));
  Capture(TEXT("ArmorSkiff"));
 }
 Button(2.77f,EKeys::Gamepad_LeftThumbstick);
 Button(2.95f,EKeys::Gamepad_Special_Left);
 Button(3.13f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(3.28f)){
  Check(Builds.Active&&!Ward.Active&&P->Presets[0].PlateId==1&&P->Presets[0].PlateStyle==1,TEXT("worn armor included in build"));
 }
 Button(3.36f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(3.58f)){
  Check(HeroPage&&Reel.Active&&Reel.Chosen==FReel::Hero(P->Hero)&&!Builds.Active&&P->Lining==1,
   TEXT("solo LT in Crew still previews the equipped operator"));
 }
 Button(3.63f,EKeys::BackSpace);
 if(Tap(3.73f))Check(HeroPage&&!Reel.Active&&!Builds.Active,TEXT("closing the reel does not open loadouts"));
 Button(3.77f,EKeys::Gamepad_FaceButton_Right);
 Button(3.91f,EKeys::Gamepad_FaceButton_Right);
 Button(4.05f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(4.19f)){
  Check(!Menu&&!HeroPage&&Ward.Serial==1&&Ward.Life>3&&Ward.Speed()>1.15f&&DashCD>0,TEXT("real evade activates Skiff"));
  Capture(TEXT("ArmorDash"));
 }
 Button(4.45f,EKeys::J);
 Button(4.62f,EKeys::O);
 Button(4.79f,EKeys::E);
 Button(4.96f,EKeys::Enter);
 if(Tap(5.10f)){
  Check(Menu&&HeroPage&&Ward.Active&&!Settings&&P->Lining==2&&Ward.Cool>4&&Ward.Life==0&&Ward.Speed()==1&&
   Heal<=0&&P->Alloy==370,TEXT("keyboard lining swap cancels activity without resetting shared recovery"));
 }
 Button(5.21f,EKeys::O);
 if(Tap(5.43f)||Tap(5.55f)){
  Check(HeroPage&&!Ward.Active&&!Reel.Active&&!Paths.Active&&!Builds.Active&&P->Lining==2,
   ReleaseRight?TEXT("releasing RT first cannot convert a held LT into a preview"):TEXT("combat chord stays in Crew"));
 }
 Button(5.62f,EKeys::BackSpace);
 if(Tap(5.73f)){
  Check(Builds.Active&&LoadoutPreview&&LoadoutPreview->Lining==1&&P->Lining==2,TEXT("read-only armor comparison"));
  Capture(TEXT("ArmorCompare"));
 }
 Button(5.82f,EKeys::Enter);
 if(Tap(5.94f)){
  Check(!Builds.Active&&P->Lining==1&&P->Plate==1&&Ward.Cool>4&&Ward.Serial==1&&P->Alloy==370,
   TEXT("current armor rank recalled without gain or timer reset"));
 }
 Button(6.01f,EKeys::Escape);
 Button(6.19f,EKeys::Escape);
 if(Tap(6.49f)){
  Check(!Menu&&!Settings&&!Firing&&BlockTrigger&&Ammo==P->Magazine()&&PadFeel.BlockLeft&&PadFeel.BlockLook,
   TEXT("held triggers and look stay gated on resume"));
 }
 if(Tap(6.88f)){
  Check(!PadFeel.BlockLeft&&!PadFeel.BlockRight&&!BlockTrigger,TEXT("release restores input"));
  P->FitPlate(2,2);Sector();Quiet();Magic.Mana=0;
 }
 Button(7.10f,EKeys::Gamepad_RightShoulder);
 if(Tap(7.26f)){
  Check(!Ward.Serial&&Ward.Reserve==0&&Magic.Cooldown[1]<=0,TEXT("failed spell does not count"));
  Magic.Mana=100;
 }
 Button(7.45f,EKeys::Gamepad_RightShoulder);
 if(Tap(7.64f)){
  Check(Ward.Serial==1&&Ward.Reserve>0&&Magic.Cooldown[1]>0,TEXT("successful fireball casts a Lantern guard"));
  Capture(TEXT("ArmorLantern"));
 }
 if(Tap(7.96f)){
  HP=P->MaxHP();SinceHit=1;Shield=10;
  const float Banked=Ward.Reserve;
  TakeHit(4);
  Check(Shield>0&&HP==P->MaxHP()&&Banked==Ward.Reserve,TEXT("shield takes precedence over reserve"));
  SinceHit=1;TakeHit(12);
  Check(Shield==0&&HP==P->MaxHP()&&Ward.Reserve<Banked&&Ward.Reserve>0,TEXT("only unshielded spill consumes guard"));
 }
 if(Tap(8.26f)){
  P->PlateStock[4]=6;P->FitPlate(4,0);Sector();Quiet();Shield=5;SinceHit=1;TakeHit(10);
  Check(!Shield&&Ward.Speed()>1&&Ward.Life==3&&Ward.LastBlock>0,TEXT("Tideslip responds to actual shield break"));
 }
 if(Tap(8.65f)){
  P->FitPlate(0,0);Sector();Quiet();SinceHit=1;
  TakeHit(30);
  const float Protected=P->MaxHP()-HP;
  SinceHit=1;TakeHit(30);
  Check(Ward.Serial==1&&Protected>0&&P->MaxHP()-HP>Protected*2&&Ward.Cool==7,
   TEXT("Reef mitigates only the first heavy strike"));
 }
 if(Tap(9.16f)){P->FitPlate(3,0);Sector();Quiet();}
 if(Tap(10.54f)){
  SinceHit=1;TakeHit(20);
  Check(Ward.Life>0&&Ward.LastBlock>0&&Ward.Cool==6,TEXT("physical standing aim braces Ballast"));
  Capture(TEXT("ArmorBrace"));
 }
 if(Tap(11.04f)){
  Check(!Ward.Life&&Ward.Cool>0,TEXT("lowering sights ends Ballast"));
  P->FitPlate(5,0);Sector();Quiet();HP=.62f*P->MaxHP();Ammo=1;
 }
 Button(11.21f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(11.38f)){
  Check(Reload>0&&!Ward.Serial&&!Ward.Reserve,TEXT("Foundry waits for actual reload completion"));
  Reload=.12f;
 }
 if(Tap(11.69f)){
  Check(Ammo==P->Magazine()&&Ward.Reserve>0&&Ward.Serial==1,TEXT("deep wounded reload activates Foundry once"));
 }
 if(Tap(11.98f)){
  P->PlatePhase=2;P->PlateOrder=4;P->PlateStock[4]=0;
  BossPending=false;Left=0;
  for(int I=Bots.Num()-1;I>=0;--I)Damage(I,100000);
 }
 if(Tap(12.30f)){
  Check(Clear&&Wait>0&&P->Wave==2&&P->PlateWave==1&&P->PlatePhase==0&&P->PlateStock[4]==1&&
   !Ward.Receipt.IsEmpty(),TEXT("live clearance delivers the designated item once"));
  Capture(TEXT("ArmorDelivery"));
 }
 if(Tap(12.78f)){
  Check(P->PlateStock[4]==1&&P->Plate==5&&P->Presets[0].PlateId==1,TEXT("clear wait preserves reward and build"));
  UE_LOG(LogTemp,Display,TEXT("Armor complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
