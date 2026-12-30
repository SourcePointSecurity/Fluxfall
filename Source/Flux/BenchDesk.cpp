#include "BenchDesk.h"
#include "BenchGuide.h"
#include "Field.h"
#include "FluxGlassHUD.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace BenchText
{
 const TCHAR* Slot(int Id){
  static const TCHAR* Labels[]={TEXT("Muzzle"),TEXT("Barrel"),TEXT("Foregrip"),TEXT("Magazine"),
   TEXT("Stock"),TEXT("Laser"),TEXT("Sight"),TEXT("Receiver"),TEXT("Ammunition"),TEXT("Power cell"),
   TEXT("Trigger"),TEXT("Sling"),TEXT("Buffer spring"),TEXT("Sensor"),TEXT("Throw lever"),
   TEXT("Reticle"),TEXT("Lens tint"),TEXT("Charm")};
  static_assert(UE_ARRAY_COUNT(Labels)==BenchRules::Sockets);
  return Labels[FMath::Clamp(Id,0,int(BenchRules::Sockets)-1)];
 }
 const TCHAR* Grade(int Tier){
  static const TCHAR* Titles[]={TEXT("Undiscovered"),TEXT("Standard"),TEXT("Refined"),TEXT("Rare"),TEXT("Epic"),TEXT("Legend"),TEXT("Astral")};
  return Titles[FMath::Clamp(Tier,0,6)];
 }
 FLinearColor Color(int Tier){
  return Tier<=0?FLinearColor(.28f,.39f,.45f):EdgeText::Color(FMath::Clamp(Tier-1,0,5)*2);
 }
 const TCHAR* Axis(BenchRules::EAxis Id){
  static const TCHAR* Labels[]={TEXT("power"),TEXT("fire rate"),TEXT("reload speed"),TEXT("precision"),
   TEXT("ADS speed"),TEXT("stability"),TEXT("capacity"),TEXT("move speed")};
  return Labels[int(Id)];
 }
 const TCHAR* Event(BenchRules::EEvent Effect){
  static const TCHAR* Details[]={
   TEXT("Fits every receiver in this profile."),
   TEXT("Dampens the report and muzzle flash."),
   TEXT("Reduces the muzzle lamp by 86%."),
   TEXT("Ignites on impact. Hot targets take +10%."),
   TEXT("+18% damage inside 8 m."),
   TEXT("+18% damage beyond 18 m."),
   TEXT("Contact siphons 4 mana."),
   TEXT("A critical hit grants 6% shield."),
   TEXT("Contact cuts 0.8 s from pet recovery."),
   TEXT("Chills regular targets. +10% vs stunned."),
   TEXT("Restore 4% HP when below half health."),
   TEXT("First hit exposes the target to arc damage."),
   TEXT("Contact cuts spell timers by 0.3 s."),
   TEXT("Precision hits cause +16% damage."),
   TEXT("+20% damage below 35% enemy HP."),
   TEXT("+12% damage while stationary."),
   TEXT("+18% damage against bosses."),
   TEXT("+15% damage on the last third of a mag."),
   TEXT("+22% damage vs chilled or burning foes."),
   TEXT("+24% damage after a melee hit."),
   TEXT("+9% damage with the opening round."),
   TEXT("+9% on aimed hits past 12 m."),
   TEXT("+11% for 1.2 s after evading."),
   TEXT("+9% when you fire in midair."),
   TEXT("+10% for 1.4 s on landing."),
   TEXT("Reload half a mag for 4% shield. 6 s rest."),
   TEXT("+12% against a winding attack."),
   TEXT("+11% against marked or flying targets."),
   TEXT("+9% on hip hits inside 9 m."),
   TEXT("Arc crits cut evade wait by 0.6 s.")
  };
  static_assert(UE_ARRAY_COUNT(Details)==BenchRules::Events);
  return Details[int(Effect)];
 }
 FString Name(int SlotId,int Item){
  if(SlotId==BenchRules::Charm)return Token(Item);
  if(!Item)return TEXT("Factory");
  if(!BenchRules::Valid(SlotId,Item))return TEXT("Unavailable");
  if(SlotId==BenchRules::Reticle)return FluxGlass::Reticle(Item);
  if(SlotId==BenchRules::Tint)return FluxGlass::Tint(Item);
  if(SlotId==BenchRules::Optic)return FluxGlass::Name(Item);
  return ANSI_TO_TCHAR(BenchRules::Guide[SlotId][Item-1].Name);
 }
}

void FBenchDesk::Enter(AField& F,APlayerController& PC,int GunId,bool Shelf)
{
 auto& Save=*F.P;
 if(!Save.Owned.Contains(GunId)||!Save.Bench.Assembled.IsValidIndex(GunId))return;
 Card.Active=false;Active=F.Menu=true;Armory=Shelf;Plans=false;Ideas=false;Idea=0;Prompt=EPrompt::None;
 Showroom=FBenchShowroom{};
 Gun=GunId;Draft=Save.Bench.Get(Gun);
 Slot=BenchRules::Optic;Item=BenchRules::Read(Draft,Slot);Page=0;Notice.Reset();
 F.Blades.Buffered=F.Blades.ChainTime=F.Blades.DashTime=F.Blades.Length=0;
 F.Blades.Repeating=false;F.Firing=false;
 F.GetCharacterMovement()->StopMovementImmediately();F.FlashLight->SetIntensity(0);
 F.PadFeel.Exit(F,PC);F.Quick.Fence(F,PC);
 const FString Filename=FPaths::ProjectContentDir()/TEXT("Portraits/Fittings.png");
 if(FPaths::FileExists(Filename))Atlas.Reset(FImageUtils::ImportFileAsTexture2D(Filename));
 const FString Charms=FPaths::ProjectContentDir()/TEXT("Portraits/Trinkets.png");
 if(FPaths::FileExists(Charms))Tokens.Reset(FImageUtils::ImportFileAsTexture2D(Charms));
 const FString Hardware=FPaths::ProjectContentDir()/TEXT("Portraits/BenchExpansion.png");
 if(FPaths::FileExists(Hardware))Mechanisms.Reset(FImageUtils::ImportFileAsTexture2D(Hardware));
 Trial.Reset(DuplicateObject<UFluxSave>(&Save,GetTransientPackage()));
 Refresh(F);Showroom.Sync(F);
 FluxSoundAtGain(F.GetWorld(),1138,.47f);
}
void FBenchDesk::End(AField& F,APlayerController& PC)
{
 if(Studio.Active)Studio.End(F);
 Showroom.Pause(F);
 Card.Active=false;Active=false;F.Menu=Armory;F.KitBag.Active=false;
 F.PadFeel.Exit(F,PC);F.Quick.Fence(F,PC);F.PadFeel.TriggerHeld=false;F.BlockTrigger=true;
 F.Firing=false;F.Optic.Equip(F.P->Gun().Model);Atlas.Reset();Tokens.Reset();Mechanisms.Reset();Trial.Reset();
 FluxSoundAtGain(F.GetWorld(),959,.46f);
}
void FBenchDesk::Refresh(AField& F)
{
 const auto& B=F.P->Bench;
 Proposal=Ideas?BenchGuide::Suggest(*F.P,Gun,Idea,Draft):Plans?B.Pattern(Gun,Page):BenchRules::Set(Draft,Slot,Item);
 if(Proposal<0)Proposal=Draft;
 if(!Trial.IsValid())return;
 auto& Bank=Trial->Bench;
 // Practice mastery and the current active power are transient. A straight
 // DuplicateObject preview otherwise loses the range affinity and shows a
 // damage loss even with no change to a single part. Never save this copy.
 Bank.Loan=B.Loan;Trial->Vocation.PoweredId=F.P->Vocation.PoweredId;
 Bank.Collection=B.Collection;Bank.Charms=B.Charms;
 if(Item&&!Plans&&!Ideas&&Slot<BenchRules::Functional&&!B.Tier(Slot,Item))Bank.Collection[BenchRules::Index(Slot,Item)]=BenchRules::GradeFloor(Item);
 Bank.Assembled[Gun]=Proposal;
 if(Showroom.Stage.Active)Showroom.Sync(F);
}
void FBenchDesk::Apply(AField& F,int64 Code)
{
 auto& Save=*F.P;
 auto& B=Save.Bench;
 const bool Live=Gun==Save.Equipped;
 const auto Before=FluxGlass::Read(F);
 const int OldCap=Save.MagazineFor(Gun);
 const float OldLoad=Save.ReloadFor(Gun),OldRate=Save.IntervalFor(Gun);
 if(!B.Fit(Save,Gun,Code)){Notice=TEXT("Cannot install. Check the budget and highlighted parts.");return;}
 const int Max=Save.MagazineFor(Gun);
 if(Live){
  // Rebuild the complete receiver once so the iron cut runs on intact
  // sections. Equipping again would cancel reload and start a new swap.
  const auto After=FluxGlass::Read(F);
  if(After.Profile!=Before.Profile||After.Ink!=Before.Ink){Showroom.Pause(F);F.RefreshSkin();}
  F.Ammo=FMath::Min(F.Ammo,Max);F.Mags.Add(Gun,F.Ammo);
  if(F.Reload>0&&OldLoad>0)F.Reload*=Save.ReloadFor(Gun)/OldLoad;
  if(F.Fire>0&&OldRate>0)F.Fire*=Save.IntervalFor(Gun)/OldRate;
 }else if(int* Stowed=F.Mags.Find(Gun))*Stowed=FMath::Min(*Stowed,Max);
 Draft=Code;
 F.Store();Refresh(F);if(!Showroom.Stage.Active)Showroom.Sync(F);
 Notice=F.SaveFail?TEXT("Save failed. Keep this slot open and try again."):
  F.Proof.Active?TEXT("Test fit installed. Start fresh at the range desk."):
  Max>OldCap?TEXT("Installed. Reload to fill the larger magazine."):TEXT("Installed on this gun. Other builds are unchanged.");
 FluxSoundAtGain(F.GetWorld(),1140,.55f);
}
void FBenchDesk::Ask(AField& F,EPrompt Action)
{
 auto& Save=*F.P;
 auto& B=Save.Bench;
 Prompt=Action;
 switch(Action){
 case EPrompt::Purchase:{
  const int Tier=B.Tier(Slot,Item),Price=B.Price(Slot,Item);
  const int Target=Tier?Tier+1:Slot==BenchRules::Charm?Keepsakes::Base(Item):BenchRules::GradeFloor(Item);
  const int Need=B.Need(Slot,Item);
  if(!Price||Save.Level<Need||Price>B.Spares){
   Prompt=EPrompt::None;
   Notice=!Price?FString(TEXT("No upgrade available for this part.")):Save.Level<Need?
    FString::Printf(TEXT("Operator level %d needed for this craft."),Need):
    FString::Printf(TEXT("Collect %d more springs. Every part pickup grants some."),Price-B.Spares);
   FluxSoundAtGain(F.GetWorld(),1139,.44f);return;
  }
  Notice=FString::Printf(TEXT("Spend %d springs for %s %s?"),Price,BenchText::Grade(Target),*BenchText::Name(Slot,Item));
  break;
 }
 case EPrompt::Replace:Notice=FString::Printf(TEXT("Replace the draft with %s? Your saved designs will stay."),BenchGuide::Role(Idea));break;
 case EPrompt::Clear:Notice=TEXT("Clear every socket in your draft? Installed parts stay until you apply.");break;
 case EPrompt::Discard:Notice=TEXT("Leave without installing your draft?");break;
 case EPrompt::Write:Notice=FString::Printf(TEXT("Replace design %d for this gun?"),Page+1);break;
 case EPrompt::Restore:Notice=TEXT("Replace the current draft with this design?");break;
 case EPrompt::Switch:Notice=TEXT("Discard the draft and open the Kit Bag?");break;
 default:Prompt=EPrompt::None;break;
 }
 FluxSoundAtGain(F.GetWorld(),1138,.44f);
}
void FBenchDesk::Confirm(AField& F,APlayerController& PC)
{
 const auto Action=Prompt;
 Prompt=EPrompt::None;Notice.Reset();
 auto& B=F.P->Bench;
 const int Max=F.P->MagazineFor(Gun);
 const float Delay=F.P->ReloadFor(Gun),Cadence=F.P->IntervalFor(Gun);
 switch(Action){
  case EPrompt::Purchase:
   if(B.Craft(F.P->Level,Slot,Item)){
    if(F.P->Equipped==Gun){
     if(F.Reload>0&&Delay>0)F.Reload*=F.P->ReloadFor(Gun)/Delay;
     if(F.Fire>0&&Cadence>0)F.Fire*=F.P->IntervalFor(Gun)/Cadence;
    }
    Notice=Max<F.P->MagazineFor(Gun)?TEXT("Upgraded. Reload to use the increased capacity."):
     TEXT("Crafted for your entire collection. Press A to add this part to your draft.");
    F.Store();FluxSoundAtGain(F.GetWorld(),1127,.55f);
   }else Notice=TEXT("Part unavailable. Nothing spent.");
   break;
  case EPrompt::Replace:
   if(B.CanFit(*F.P,Gun,Proposal)){
    Draft=Proposal;Ideas=false;Item=BenchRules::Read(Draft,Slot);
    Notice=TEXT("Suggested parts in draft. Adjust any socket or press X / F to install.");
    FluxSoundAtGain(F.GetWorld(),1138,.5f);
   }
   break;
  case EPrompt::Clear:Draft=0;Item=0;Ideas=false;break;
  case EPrompt::Discard:End(F,PC);return;
  case EPrompt::Switch:Draft=B.Get(Gun);Refresh(F);Showroom.Pause(F);F.KitBag.Open(F,PC);return;
  case EPrompt::Write:
   if(B.Record(*F.P,Gun,Page,Draft)){F.Store();Notice=TEXT("Design saved to this weapon.");}
   else Notice=TEXT("Resolve the draft before saving.");
   break;
  case EPrompt::Restore:
   if(B.Pattern(Gun,Page)>=0){
    Draft=B.Pattern(Gun,Page);Plans=false;Item=BenchRules::Read(Draft,Slot);
    Notice=TEXT("Draft loaded. Press X / F to install.");
   }
   break;
  default:break;
 }
 Refresh(F);
}
void FBenchDesk::Input(AField& F,APlayerController& PC,bool Accept,bool TrackButton)
{
 if(Card.Active){Card.Input(*this,F,PC,Accept,TrackButton);return;}
 if(Studio.Active){Studio.Input(F,PC,Accept,TrackButton);if(!Studio.Active)Showroom.Sync(F);return;}
 const auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 const auto Press=[&](FKey Pad,FKey Key,int X,int W){return Tap(Pad,Key)||Hit(X,633,W,48);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||PC.WasInputKeyJustPressed(EKeys::Tab)||Hit(1097,30,134,40);
 const bool Act=Accept||Hit(808,633,196,48);
 auto& B=F.P->Bench;
 const bool Dirty=Draft!=B.Get(Gun);
 if(Prompt!=EPrompt::None){
  if(Back){Notice.Reset();Prompt=EPrompt::None;}
  else if(Act)Confirm(F,PC);
  return;
 }
 if(!Plans&&!Ideas&&Showroom.Input(F,PC,Accept))return;
 if(Tap(EKeys::Gamepad_Special_Right,EKeys::I)||Hit(67,55,190,28)){
  Studio.Enter(F);return;
 }
 if(Back){
  if(Plans||Ideas){Plans=Ideas=false;Refresh(F);Notice.Reset();return;}
  if(Dirty)Ask(F,EPrompt::Discard);else End(F,PC);return;
 }
 if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::K,48,164)){
  if(Dirty)Ask(F,EPrompt::Switch);else{Showroom.Pause(F);F.KitBag.Open(F,PC);}return;
 }
 if(Press(EKeys::Gamepad_LeftThumbstick,EKeys::P,220,174)){
  Ideas=false;Plans=!Plans;Notice.Reset();Refresh(F);return;
 }
 if(Press(EKeys::Gamepad_Special_Left,EKeys::V,625,175)){
  Plans=false;Ideas=!Ideas;Notice.Reset();Refresh(F);return;
 }
 int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int Shoulder=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const int Wheel=int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 auto Move=[&](){Notice.Reset();Refresh(F);FluxSoundAtGain(F.GetWorld(),959,.28f);};
 if(Ideas){
  constexpr int N=BenchGuide::Roles;
  for(int I=0;I<N;I++)if(Hit(324,138+54*I,366,50)){Idea=I;Move();return;}
  if(DX||DY||Shoulder||Wheel){Idea=(Idea+DX+DY+Shoulder+Wheel+N*2)%N;Move();return;}
  if(Act){
   if(Proposal==Draft)Notice=TEXT("This build already matches your draft. B / Esc returns to Parts.");
   else if(Dirty)Ask(F,EPrompt::Replace);
   else{Prompt=EPrompt::Replace;Confirm(F,PC);}
  }else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::Delete,1012,219))Ask(F,EPrompt::Clear);
  return;
 }
 if(Plans){
  if(Press(EKeys::Gamepad_RightThumbstick,EKeys::R,402,215)){Card.Open(Draft);return;}
  for(int I=0;I<3;I++)if(Hit(324,142+133*I,366,124)){Page=I;Move();return;}
  if(DX||DY||Shoulder||Wheel){Page=(Page+DX+DY+Shoulder+Wheel+6)%3;Move();return;}
  if(Act){
   if(B.Pattern(Gun,Page)<0)Notice=TEXT("This design is empty. Save the draft here first.");
   else if(Dirty)Ask(F,EPrompt::Restore);
   else{Prompt=EPrompt::Restore;Confirm(F,PC);}
  }else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::F,1012,219)){
   if(B.Pattern(Gun,Page)>=0)Ask(F,EPrompt::Write);else{Prompt=EPrompt::Write;Confirm(F,PC);}
  }
  return;
 }
 for(int S=0;S<BenchRules::Sockets;++S)if(Hit(48,138+BenchRules::CardPitch*S,263,BenchRules::CardHeight)){
  Slot=S;Item=BenchRules::Read(Draft,Slot);Move();return;
 }
 for(int I=0;I<=8;I++){
  const auto Pane=BenchLayout::Part(I);
  if(Showroom.Stage.Active?Hit(Pane.X,Pane.Y,Pane.W,Pane.H):Hit(324,138+48*I,366,44)){Item=I;Move();return;}
 }
 if(F.Pointer.X>311)DX+=Wheel;else DY+=Wheel;
 if(DY||DX||Shoulder){
  if(DY||Shoulder){
   Slot=(Slot+DY+Shoulder*3+2*BenchRules::Sockets)%BenchRules::Sockets;
   Item=BenchRules::Read(Draft,Slot);
  }else Item=(Item+DX+9)%9;
  Move();return;
 }
 if(Press(EKeys::Gamepad_RightThumbstick,EKeys::R,402,215)){
  if(BenchRules::Collectible(Slot,Item))Ask(F,EPrompt::Purchase);
  else Notice=TEXT("Factory settings and reticle options are free.");
  return;
 }
 if(PC.WasInputKeyJustPressed(EKeys::Delete)){Ask(F,EPrompt::Clear);return;}
 const auto& Pin=BenchLayout::Track;
 if(TrackButton||PC.WasInputKeyJustPressed(EKeys::T)||(Showroom.Stage.Active?Hit(Pin.X,Pin.Y,Pin.W,Pin.H):Hit(648,30,160,41))){
  if(B.Loan)Notice=TEXT("Range parts are already max tier. Track drops in a live slot.");
  else if(!BenchRules::Collectible(Slot,Item))Notice=TEXT("Select a part to track its next upgrade.");
  else if(B.Track(Slot,Item)){
   F.Store();
   Notice=F.SaveFail?TEXT("Save failed. Keep this slot open and try again."):B.Tracked<0?TEXT("Stopped tracking this part."):
    F.P->Level<B.TrackLevel()?FString::Printf(TEXT("Tracked. Progress starts at operator level %d."),B.TrackLevel()):
    FString::Printf(TEXT("Tracked. Next tier within %d part drops or on a boss win."),B.Goal());
   FluxSoundAtGain(F.GetWorld(),1138,.44f);
  }else Notice=TEXT("Already Astral. Select a lower-tier part to track.");
  return;
 }
 if(Act){TogglePart(F);return;}
 if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::F,1012,219)){
  if(!Dirty){Notice=TEXT("No draft changes. Press A to add a highlighted part.");return;}
  Apply(F,Draft);
 }
}

void FBenchDesk::TogglePart(AField& F)
{
 auto& B=F.P->Bench;
  if(Item>0&&!B.Tier(Slot,Item)){Notice=TEXT("Find this part or craft it with R3 / R.");return;}
  if(Proposal==Draft){
   if(Item){Draft=BenchRules::Set(Draft,Slot,0);Item=0;Notice=TEXT("Removed from draft.");}
   else Notice=TEXT("This socket already uses factory hardware.");
  }else{
   const int Excess=BenchRules::Spend(Proposal)-B.Capacity(*F.P,Gun);
   if(Excess>0){Notice=FString::Printf(TEXT("%d more point%s needed. Free up a slot or raise weapon mastery."),Excess,Excess==1?TEXT(""):TEXT("s"));return;}
   Draft=Proposal;Notice=TEXT("Added to draft. Press X / F to install.");
  }
  Refresh(F);FluxSoundAtGain(F.GetWorld(),1138,.45f);return;
}
