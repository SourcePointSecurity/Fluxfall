#include "Field.h"
#include "Loadout.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutRecallTest,"Flux.Loadout.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLoadoutRecallTest::RunTest(const FString& Parameters)
{
 using R=FLoadoutRules;
 auto Bytes=[](UFluxSave* Profile){
  TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(Profile,Data);return Data;
 };
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=781;P->Wave=41;
 P->Presets.Reset();P->Normalize();
 TestTrue(TEXT("Missing legacy array becomes four empty slots"),P->Presets.Num()==4&&P->Presets[3].Version==0&&P->Presets[3].Label==3);
 FString Why;
 const auto Starter=R::Capture(*P,0);
 TestTrue(TEXT("Level-one choices preview"),R::Preview(*P,Starter,Why)!=nullptr);
 P->Level=110;P->Shards=9;P->BossKills=6;P->Relic=4;
 P->Hero=8;P->Spec=2;P->Owned.AddUnique(152);P->Equipped=152;
 P->GunXP[152]=1900;
 auto& Initial=P->Rolls[152];
 Initial.Quality=3;Initial.Primary=0;Initial.Secondary=2;Initial.FirstValue=12;Initial.SecondValue=10;
 Initial.LearnedTraits=Tempest::Bit(1);Initial.ActiveTrait=1;
 P->Spellbooks[2].CatalystMask=3;P->Spellbooks[2].ActiveCatalyst=1;P->Spellbooks[2].HuntSteps=4;
 P->RitualSlot=2;P->EquipSpell(0,2);P->EquipSpell(1,3);
 TestTrue(TEXT("Fixture has legal allocations"),Crew::Learn(P,0)&&Crew::Learn(P,2)&&Crew::Select(P,5)
   &&P->Learn(1)&&P->Learn(16)&&P->Learn(32)&&P->Learn(45)&&P->SpellLearn(2,0)&&P->SpellLearn(3,1));
 P->Presets[0]=Starter;
 P->Presets[1]=R::Capture(*P,7);
 P->Presets[2]=P->Presets[1];P->Presets[2].Ranks.Reset();
 P->Presets[3]=P->Presets[1];P->Presets[3].Version=999;
 P->Presets.Add(Starter);
 const auto Image=Bytes(P);
 auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Image));
 if(!TestNotNull(TEXT("In-memory serialization"),Restored))return false;
 Restored->Normalize();P=Restored;
 TestTrue(TEXT("Corrupt entries retain overwrite protection"),P->Presets.Num()==4&&P->Presets[2].Version<0&&P->Presets[3].Version<0);
 const auto Slot=P->Presets[1];
 TestTrue(TEXT("Complete stable roundtrip"),Slot.Label==7&&R::Same(Slot,R::Capture(*P,0)));
 TestTrue(TEXT("Starter recall preserves advanced unlocks"),R::Commit(*P,Starter,Why)&&P->Hero==0&&P->Spec==0&&P->Equipped==0
  &&P->Rank(1)==0&&P->ArtRank(152,0)==1&&P->SpellRank(2,0)==1&&P->RitualOwned(2));
 P->Learn(2);Crew::Learn(P,1);P->SpellLearn(0,0);
 P->AwardSpellXP(2,150);P->Rolls[152].Quality=5;P->Rolls[152].Favorite=true;P->Rolls[152].ActiveTrait=-1;
 P->Rolls[152].LearnedTraits|=Tempest::Bit(4);P->Rolls[152].Refinement=5;
 P->GunXP[152]+=101;P->XP=207;P->Alloy=319;P->Sparks=22;P->Contracts=17;P->RoutesWon=11;P->Revision=527;
 P->Requests.Pending=153;P->TempestPaid=41;P->EliteRewardWave=41;P->Owned.AddUnique(182);
 P->Kills=1907;P->StyleBits=53;P->Skins[152]=2;
 const auto Prior=Bytes(P);
 TestTrue(TEXT("Preview is read only"),R::Preview(*P,Slot,Why)!=nullptr&&Prior==Bytes(P));
 TestTrue(TEXT("Recall succeeds against improved gear"),R::Commit(*P,Slot,Why)&&R::Same(Slot,R::Capture(*P,7)));
 TestTrue(TEXT("Slot restores target choices"),P->Hero==8&&P->Spec==2&&P->Relic==4&&P->RitualSlot==2&&Crew::Choice(P,2)==2
  &&P->Rank(1)&&P->Rank(16)&&P->Rank(32)&&P->Rank(45)&&P->Catalyst(2)==1&&P->SpellRank(3,1)&&P->Rolls[152].ActiveTrait==1);
 TestTrue(TEXT("Inactive allocations stay learned"),P->SkillRanks[2]==1&&P->HeroRanks[1]==1&&P->SpellRank(0,0)==1);
 TestTrue(TEXT("Loot, progression and campaign stamps retained"),P->Owned.Contains(182)&&P->GunXP[152]==2001&&P->Rolls[152].Favorite
  &&P->Rolls[152].Quality==5&&P->Rolls[152].Refinement==5&&(P->Rolls[152].LearnedTraits&Tempest::Bit(4))
  &&P->Kills==1907&&P->Level==110&&P->XP==207&&P->Alloy==319&&P->Sparks==22&&P->Shards==9&&P->Contracts==17
  &&P->Wave==41&&P->EliteRewardWave==41&&P->RoutesWon==11&&P->TempestPaid==41&&P->Revision==527
  &&P->Requests.Pending==153&&P->Spellbooks[2].Experience==150&&P->StyleBits==53&&P->Skins[152]==2);
 const auto Stable=Bytes(P);
 bool Repeated=true;
 for(int I=0;I<10;++I)Repeated&=R::Commit(*P,Slot,Why);
 TestTrue(TEXT("Repeated identical commits leave every serialized field unchanged"),Repeated&&Stable==Bytes(P));
 auto Reject=[&](FFluxPreset B,const TCHAR* Case){
  const auto Original=Bytes(P);Why.Reset();
  TestTrue(Case,!R::Commit(*P,B,Why)&&!Why.IsEmpty()&&Original==Bytes(P));
 };
 auto Bad=Slot;Bad.Gun=223;Reject(Bad,TEXT("Missing gun"));
 Bad=Slot;Bad.CoreA=4;Reject(Bad,TEXT("Locked catalyst"));
 Bad=Slot;Bad.Focus=3;Reject(Bad,TEXT("Locked legendary focus"));
 Bad=Slot;Bad.Second=Bad.First;Reject(Bad,TEXT("Duplicate school"));
 Bad=Slot;Bad.Trait=7;Reject(Bad,TEXT("Unresearched trait"));
 Bad=Slot;Bad.Trait=0;Reject(Bad,TEXT("Primary cannot become secondary"));
 Bad=Slot;Bad.Trait=MAX_int32;Reject(Bad,TEXT("Malformed trait ID"));
 Bad=Slot;Bad.Hero=99;Reject(Bad,TEXT("Malformed operator"));
 Bad=Slot;Bad.Ranks[R::Doctrine]=4;Reject(Bad,TEXT("Malformed doctrine"));
 Bad=Slot;Bad.Ranks[R::Art+9]=1;Reject(Bad,TEXT("Art prerequisite"));
 Bad=Slot;Bad.Ranks[R::Base+3]=1;Reject(Bad,TEXT("Tree prerequisite"));
 Bad=Slot;Bad.Ranks[R::BookB+8]=1;Reject(Bad,TEXT("Last slot invalid after successful earlier allocations"));
 Bad=Slot;Bad.Ranks[R::Talents+4]=255;Reject(Bad,TEXT("Malformed operator rank"));
 Bad=Slot;Bad.Ranks[R::Talents]=0;Reject(Bad,TEXT("Missing operator prerequisite"));
 Bad=Slot;Bad.Ranks.SetNum(1);Reject(Bad,TEXT("Truncation"));
 P->BossKills=0;Reject(Slot,TEXT("No relic credit"));P->BossKills=6;
 P->Shards=8;Reject(Slot,TEXT("Ninth shard needed for advanced choice"));P->Shards=9;
 P->GunXP[152]=0;Reject(Slot,TEXT("No weapon points"));P->GunXP[152]=2001;
 P->Level=1;Reject(Slot,TEXT("No doctrine or ascension points"));
 Bad=Starter;Bad.Ranks[R::Base]=Bad.Ranks[R::Base+1]=1;Reject(Bad,TEXT("Overspent base tree"));
 Bad=Starter;Bad.Ranks[R::BookA]=Bad.Ranks[R::BookA+1]=1;Reject(Bad,TEXT("Overspent first spell"));
 P->Shards=0;Bad=Starter;Bad.Ranks[R::Talents]=Bad.Ranks[R::Talents+1]=1;Reject(Bad,TEXT("Overspent operator"));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutRosterTest,"Flux.Loadout.Roster",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLoadoutRosterTest::RunTest(const FString& Parameters)
{
 using R=FLoadoutRules;
 auto* P=NewObject<UFluxSave>();P->Level=360;P->Shards=9;
 FString Why;
 for(int H=0;H<Crew::Count;++H){
  for(int S=0;S<3;++S){
   P->Hero=H;P->Spec=S;
   const int Id=((H*3+S)*17+1)%P->GunCount();
   P->Owned.AddUnique(Id);P->Equip(Id);P->GunXP[Id]=22000;
   for(int I=0;I<6;++I)Crew::Learn(P,I);
   for(int I=0;I<3;++I)Crew::Select(P,I*2+S%2);
   for(int I=0;I<60;++I)P->Learn(I);
   P->EquipSpell(0,(H+S)%4);P->EquipSpell(1,(H+S+1)%4);
   const auto Slot=R::Capture(*P,H%R::Labels);
   Crew::Reset(P);P->Respec(0);P->Respec(15);P->Respec(30);P->Respec(45);
   P->Hero=(H+1)%Crew::Count;P->Spec=(S+1)%3;P->Equip(0);
   TestTrue(TEXT("Operator/spec crossover with valid ranks"),R::Commit(*P,Slot,Why)&&R::Same(Slot,R::Capture(*P,0)));
  }
 }
 return true;
}
#endif

// -FluxTrial -FluxLoadout [-FluxShots]. Only AField's disposable trial profile.
void AField::LoadoutTest(float Previous)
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
  if(Good){UE_LOG(LogTemp,Display,TEXT("Loadout OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Loadout FAILED %s t=%.2f hero=%d gun=%d menu=%d crew=%d active=%d row=%d reason=%s %s"),
    What,Clock,P->Hero,P->Equipped,int32(Menu),int32(HeroPage),int32(Builds.Active),Builds.Row,*Builds.Problem,*Builds.Notice);
  }
 };
 auto Capture=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 const bool Holding=Clock>=4.65f&&Clock<6.42f;
 Axis(EKeys::Gamepad_RightTriggerAxis,Holding?.85f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,Holding?.93f:0.f);
 Axis(EKeys::Gamepad_RightX,Holding?.8f:0.f);
 if(Tap(.08f)){
  P=NewObject<UFluxSave>();P->Level=80;P->CampaignSeed=757;P->Hero=8;P->Spec=2;P->Shards=9;P->BossKills=4;P->Relic=2;
  P->Owned.AddUnique(152);P->Equipped=152;P->GunXP[152]=2900;P->Alloy=420;P->Contracts=17;
  auto& Gear=P->Rolls[152];Gear.Quality=3;Gear.Primary=0;Gear.Secondary=2;Gear.FirstValue=12;Gear.SecondValue=11;
  Gear.LearnedTraits=Tempest::Bit(1);Gear.ActiveTrait=1;
  P->EquipSpell(0,2);P->EquipSpell(1,3);
  Check(Crew::Learn(P,0)&&Crew::Learn(P,2)&&Crew::Select(P,1)&&Crew::Select(P,4)&&
   P->Learn(0)&&P->Learn(2)&&P->Learn(15)&&P->Learn(32)&&P->Learn(45)&&
   P->SpellLearn(2,0)&&P->SpellLearn(3,2),TEXT("legal advanced campaign fixture"));
  Seed=P->CampaignSeed;Sector();Spawn=999;
 }
 Button(.27f,EKeys::Gamepad_FaceButton_Bottom);
 Button(.47f,EKeys::Gamepad_DPad_Left);
 Button(.66f,EKeys::Gamepad_Special_Left);
 Button(.86f,EKeys::Gamepad_DPad_Right);
 Button(1.05f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(1.24f)){
  Check(Ready&&Menu&&HeroPage&&Builds.Active&&LoadoutPreview&&P->Presets[0].Hero==8&&P->Presets[0].Label==1&&
   P->Presets[0].Version==1&&P->Presets[0].Gun==152,TEXT("View inside Crew saves a named slot without leaving campaign"));
 }
 Button(1.40f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(1.58f)){
  Check(Menu&&HeroPage&&!Builds.Active&&!LoadoutPreview,TEXT("Back returns to Crew and releases preview"));
  Crew::Reset(P);Crew::ClearChoice(P,0);Crew::ClearChoice(P,2);
  for(int I:{0,15,30,45})P->Respec(I);
  P->SpellReset(2);P->SpellReset(3);
  P->Hero=1;P->Spec=1;P->Relic=0;P->Equip(0);P->EquipSpell(0,0);P->EquipSpell(1,1);
  P->Rolls[152].ActiveTrait=-1;P->Rolls[152].Quality=4;P->Rolls[152].Favorite=true;P->GunXP[152]+=101;
  Crew::Learn(P,0);P->Learn(1);P->SpellLearn(1,0);
  Equip();Swap=0;Kick=0;BadgeSwap();
  Mags.Add(152,1);Ammo=3;Mags.Add(0,Ammo);
  HP=.375f*P->MaxHP();HeroCD=.5f*Crew::Cooldown(P);
  Heal=4*P->Cooldown();Pulse=3*P->Cooldown();DashCD=1.65f;
  Shield=13;Magic.Mana=37;Magic.Cooldown[2]=4.8f;Magic.Duration[2]=9;
  Magic.Cooldown[0]=2.25f;Magic.Duration[0]=5;Revived=true;
 }
 Button(1.80f,EKeys::BackSpace);
 Button(1.98f,EKeys::Down);
 Button(2.15f,EKeys::R);
 Button(2.33f,EKeys::Right);
 Button(2.50f,EKeys::C);
 Button(2.70f,EKeys::Up);
 if(Tap(2.93f)){
  Check(Builds.Active&&Builds.Row==0&&P->Presets[1].Label==2&&P->Presets[1].Hero==1&&P->Presets[0].Hero==8&&
   LoadoutPreview&&LoadoutPreview->Hero==8&&LoadoutPreview->Rolls[152].Quality==4&&P->Hero==1,TEXT("keyboard saves and renames independently, preview uses latest loot"));
  Capture(TEXT("LoadoutCompare"));
 }
 Button(3.10f,EKeys::Gamepad_RightShoulder);
 if(Tap(3.27f)){Check(Builds.Page==1&&Builds.Changes.Num()>=9,TEXT("destination skills compared across inactive allocations"));Capture(TEXT("LoadoutRanks"));}
 Button(3.44f,EKeys::Gamepad_LeftShoulder);
 Button(3.63f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(3.80f)){Check(Builds.Confirm&&P->Presets[0].Hero==8,TEXT("overwrite requires separate confirmation"));Capture(TEXT("LoadoutReplace"));}
 Button(3.98f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(4.14f)){
  Check(Builds.Active&&!Builds.Confirm&&P->Presets[0].Hero==8,TEXT("cancel never writes or exits twice"));
  auto Probe=[&](float& State,const TCHAR* What){
   const float Old=State;State=.25f;FString MessageText;
   Check(!FLoadoutRules::Apply(*this,P->Presets[0],MessageText)&&!MessageText.IsEmpty()&&P->Hero==1&&Ammo==3&&State==.25f,What);
   State=Old;
  };
  Probe(Reload,TEXT("reload cannot be canceled by recall"));
  Probe(Fire,TEXT("outstanding fire delay protected"));
  Probe(Magic.StormTime,TEXT("active storm prevents recall"));
  Probe(Magic.WolfTime,TEXT("active companion prevents recall"));
  Probe(Echo,TEXT("delayed nova prevents recall"));
  PowerTime=2;
 }
 Button(4.33f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(4.52f)){
  Check(Builds.Active&&Builds.Notice.Contains(TEXT("power"))&&P->Hero==1&&PowerTime==2,TEXT("blocked action gives a specific live reason"));
  Capture(TEXT("LoadoutBlocked"));
 }
 if(Tap(4.68f)){
  PowerTime=0;Aim=1;Eye->SetFieldOfView(70);PC->SetControlRotation(FRotator(0,14,0));
  Stick=FVector2D(.7,.2);CrewMenu.Advanced=true;HeroNode=4;
 }
 Button(4.90f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(5.11f)){
  Check(Menu&&HeroPage&&!Builds.Active&&!LoadoutPreview&&HeroNode==0&&!CrewMenu.Advanced&&Cursor==P->Owned.IndexOfByKey(152)
   &&P->Hero==8&&P->Spec==2&&P->Equipped==152&&P->SpellSlot(0)==2&&P->SpellSlot(1)==3&&P->Rank(32),TEXT("apply returns to correct operator, weapon and schools"));
  Check(FMath::IsNearlyEqual(HP/P->MaxHP(),.375f)&&FMath::IsNearlyEqual(HeroCD/Crew::Cooldown(P),.5f)
   &&FMath::IsNearlyEqual(Heal/P->Cooldown(),4.f,.001f)&&FMath::IsNearlyEqual(Pulse/P->Cooldown(),3.f,.001f)
   &&DashCD==1.65f&&Shield==13&&Revived,TEXT("health fraction, ability debt, shields and revive preserved"));
  Check(Magic.Cooldown[2]==4.8f&&Magic.Duration[2]==9&&Magic.Cooldown[0]==2.25f&&Magic.Duration[0]==5&&Magic.Mana==37,
   TEXT("cooldowns stay with their schools, mana unchanged"));
  Check(Ammo==1&&Mags.FindRef(0)==3&&P->Alloy==420&&P->Contracts==17&&P->GunXP[152]==3001&&P->Rolls[152].Favorite&&
   P->Rolls[152].Quality==4&&P->Rolls[152].ActiveTrait==1,TEXT("gun magazines, pins, upgrades and career records intact"));
  Check(BlockTrigger&&PadFeel.BlockLeft&&PadFeel.BlockLook&&Aim==0&&Eye->FieldOfView==94&&Stick.IsNearlyZero()&&!Firing,
   TEXT("camera reset and held triggers gated"));
  Capture(TEXT("LoadoutCrew"));
 }
 Button(5.35f,EKeys::Gamepad_FaceButton_Right);
 Button(5.58f,EKeys::Gamepad_FaceButton_Right);
 Button(5.86f,EKeys::Gamepad_LeftShoulder);
 if(Tap(6.28f)){
  Check(!Menu&&!HeroPage&&!Firing&&Ammo==1&&Aim==0&&PadFeel.BlockLook&&FMath::Abs(GetControlRotation().Yaw-14.)<.1&&
   Magic.Mana<50&&Magic.Cooldown[2]>3&&BlockTrigger,TEXT("held stick, trigger and chord cannot fire or turn after resume"));
 }
 if(Tap(6.65f)){Check(!BlockTrigger&&!PadFeel.BlockLeft&&!PadFeel.BlockLook,TEXT("release re-arms controls"));}
 Button(6.76f,EKeys::J);
 Button(6.95f,EKeys::BackSpace);
 Button(7.14f,EKeys::Down);
 Button(7.32f,EKeys::Enter);
 if(Tap(7.52f)){
  Check(!Builds.Active&&HeroPage&&P->Hero==1&&P->Spec==1&&P->Equipped==0&&Ammo==3&&Mags.FindRef(152)==1&&
   Magic.Cooldown[2]>2&&Magic.Cooldown[0]>0&&Magic.Mana<60,TEXT("keyboard restores second slot without ammo or spell refill"));
 }
 Button(7.63f,EKeys::Gamepad_FaceButton_Top);
 Button(7.81f,EKeys::Gamepad_Special_Left);
 Button(8.01f,EKeys::Gamepad_FaceButton_Left);
 Button(8.20f,EKeys::Gamepad_DPad_Up);Button(8.20f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(8.36f)){Check(Builds.Active&&!Builds.Confirm&&Builds.Row==0&&P->Presets[1].Hero==1&&P->Hero==2,TEXT("navigation cancels a same-frame confirmation"));}
 Button(8.42f,EKeys::Gamepad_DPad_Down);
 Button(8.62f,EKeys::Gamepad_FaceButton_Left);
 Button(8.82f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(9.f)){Check(Builds.Active&&!Builds.Confirm&&P->Presets[1].Hero==2&&P->Presets[0].Hero==8,TEXT("confirmed replacement touches one slot"));}
 Button(9.05f,EKeys::Escape);
 Button(9.25f,EKeys::Tab);
 if(Tap(9.56f)){
  Check(!Builds.Active&&!LoadoutPreview&&!HeroPage&&Menu&&Ready,TEXT("keyboard exit returns through Crew to armory"));
  UE_LOG(LogTemp,Display,TEXT("Loadout complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
