#include "VaultDesk.h"
#include "ArmoryPointer.h"
#include "AudioFX.h"
#include "Field.h"
#include "LootUI.h"
#include "Type.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"

namespace FluxArmory
{
 bool Matches(const UFluxSave* P,int32 Id,int32 Filter);
 const TCHAR* FilterName(int32 Index);
}
namespace VaultTrail
{
 static const TCHAR* SourceName(ESource Type)
 {
  switch(Type){
  case ESource::Foe:return TEXT("Enemy");
  case ESource::Elite:return TEXT("Elite");
  case ESource::Warden:return TEXT("Warden");
  case ESource::Cache:return TEXT("Cache");
  case ESource::Sector:return TEXT("Clear");
  case ESource::Chapter:return TEXT("Chapter");
  case ESource::Dungeon:return TEXT("Dungeon");
  case ESource::Relay:return TEXT("Relay");
  case ESource::Hunt:return TEXT("Hunt");
  case ESource::Hold:return TEXT("Foundry");
  case ESource::Case:return TEXT("Strongbox");
  case ESource::Drill:return TEXT("Drill");
  case ESource::Keep:return TEXT("Keep");
  case ESource::Summit:return TEXT("Summit");
  case ESource::Rank:return TEXT("Journey rank");
  case ESource::Lighthouse:return TEXT("Last Signal");
  case ESource::Estuary:return TEXT("Hanging Estuary");
  case ESource::Theatre:return TEXT("Flooded Theatre");
  case ESource::Passage:return TEXT("Passages");
  case ESource::Redoubt:return TEXT("Redoubt");
  case ESource::Confluence:return TEXT("Confluence");
  case ESource::MoonCourt:return TEXT("Moon Court");
  case ESource::Suncrest:return TEXT("Moonsail bonus");
  case ESource::Furnaceback:return TEXT("Furnaceback");
  case ESource::Rayvolt:return TEXT("Rayvolt");
  case ESource::Masks:return TEXT("Two Masks");
  case ESource::Sliprace:return TEXT("Sliprace");
  default:return TEXT("Supply");
  }
 }
 static int Count(const UFluxSave* P,int Index)
 {
  int N=0;
  for(int Id:P->Owned)if(FluxArmory::Matches(P,Id,Index))++N;
  return N;
 }
}
void FVaultDesk::Reset(){*this=FVaultDesk{};}
void FVaultDesk::Restore(AField& F)
{
 if(F.Practice||F.Proof.Active||!F.P)return;
 if(Remembered>0&&Remembered<LootGroupCount()&&VaultTrail::Count(F.P,Remembered)){
  F.LootFilter=Remembered;
  F.Cursor=MoveLoot(F.P,F.Cursor,F.LootSort,F.LootFilter,0);
 }else Remembered=0;
}
bool FVaultDesk::Handle(AField& F,APlayerController& PC,float Dt,bool Accept)
{
 const bool Allowed=F.Menu&&F.Ready&&F.P&&!F.Practice&&!F.Proof.Active&&!F.Tree&&!F.Chart&&!F.HeroPage&&
   !F.Settings&&F.StyleView<0&&F.ForgeRow<0&&F.Wait<=0&&!F.Clear&&!F.Dead&&!F.Quick.Active&&
   !F.Workshop.Active&&!F.Prism.Active&&!F.RequestMenu.Active&&!F.Vault.Active&&
   !F.Builds.Active&&!F.Ward.Active&&!F.Paths.Active&&!F.Technique.Board;
 if(!Allowed){Medal=0;Active=false;Gesture.Sign=0;Lens={};return false;}
 auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 const bool Left=PC.IsInputKeyDown(EKeys::Gamepad_DPad_Left)||PC.IsInputKeyDown(EKeys::Left);
 const bool Right=PC.IsInputKeyDown(EKeys::Gamepad_DPad_Right)||PC.IsInputKeyDown(EKeys::Right);
 auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)||
    PC.WasInputKeyJustPressed(EKeys::I)||(Active&&(Hit(Medal?975:1036,638,Medal?255:194,46)||
    PC.WasInputKeyJustPressed(EKeys::RightMouseButton)));
 const int N=F.P->Findings.Count;
 if(!Active){
  if(Back||Accept){Gesture.Sign=0;return false;}
  const bool Newest=FluxShelf::Hit(F.Pointer,FluxShelf::EKey::Recent);
  const bool Direct=Newest||FluxShelf::Hit(F.Pointer,FluxShelf::EKey::Grid)||Tap(EKeys::Home,EKeys::End);
  const int Side=Gesture.Sign;
  const bool Open=Gesture.Step(Left,Right,Dt);
  if(!Direct&&!Open)return false;
  if(Open){
   F.LootFilter=Gesture.Original;
   F.Cursor=Gesture.Cursor;
  }
  Gesture.Sign=0;
  Active=true;Timeline=Direct?(Newest||PC.WasInputKeyJustPressed(EKeys::End)):Side<0;
  Medal=0;Honors=Heirloom::Inspect(*F.P);
  Cell=FMath::Clamp(F.LootFilter,0,LootGroupCount()-1);Selection=0;
  // The campaign is paused. Cache the owned counts until the next opening.
  Counts[VaultTrail::Recent]=N;
  for(int I=0;I<VaultTrail::Recent;++I)Counts[I]=VaultTrail::Count(F.P,I);
  WaitRelease=Left||Right;
  F.Vector.PinReady=false;F.Vector.PageHeld=0;
  return true;
 }
 F.Vector.PinReady=false;F.Vector.PageHeld=0;
 if(!Medal&&Lens.Open)return Lens.Handle(F,PC);
 if(Back){if(Medal)Medal=0;else Active=false;return true;}
 if(WaitRelease){WaitRelease=Left||Right;return true;}
 const int X=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int Y=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))
             -int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 if(!Medal&&((!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder))||
   PC.WasInputKeyJustPressed(EKeys::L)||Hit(955,36,277,32))){
  Lens.Start(F);return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::G)||(!Medal&&Hit(719,69,226,52))){
  if(Medal)Medal=0;
  else{Medal=Honors.Validate(F.P->WornHonor);if(!Medal)Medal=1;}
  return true;
 }
 if(Medal){
  if(F.Pointer.Pressed){
   for(int I=0;I<Heirloom::Count;++I)
    if(Hit(48+193*(I%Heirloom::Columns),134+157*(I/Heirloom::Columns),185,148)){
     Medal=I+1;return true;
    }
   Accept=Hit(470,639,385,43);
  }
  if(X||Y)Medal=Heirloom::Move(Medal,X,Y);
  else if((Accept||PC.WasInputKeyJustPressed(EKeys::Enter))&&Honors.Toggle(Medal,F.P->WornHonor)){
   FluxSoundAtGain(F.GetWorld(),13,.42f);F.Store();
  }
  return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Hit(949,68,277,55)){Timeline=!Timeline;return true;}
 if(!Timeline){
  const int Shift=int(Tap(EKeys::Gamepad_RightTrigger,EKeys::PageDown)||Hit(193,639,137,43))-
   int(Tap(EKeys::Gamepad_LeftTrigger,EKeys::PageUp)||Hit(46,639,136,43));
  if(Shift){Cell=VaultTrail::Turn(Cell,Shift);return true;}
 }
 if(F.Pointer.Pressed){
  Accept=Hit(599,638,368,46);
  if(Timeline){
   const int First=Selection/8*8;
   for(int I=First;I<FMath::Min(First+8,N);++I)
    if(Hit(49,134+(I-First)*55,497,49)){
     if(Selection!=I){Selection=I;return true;}
     Accept=true;break;
    }
   if(N>8&&(Hit(46,639,136,43)||Hit(193,639,137,43))){
    const int Direction=Hit(46,639,136,43)?-1:1;
    Selection=FMath::Min(N-1,VaultTrail::Wrap(Selection/8+Direction,(N+7)/8)*8+Selection%8);
    return true;
   }
  }else{
   for(int I=0;I<VaultTrail::Cells;++I){
    if(VaultTrail::Page(I)!=VaultTrail::Page(Cell))continue;
    const int Index=VaultTrail::Local(I);
    if(Hit(49+(Index%6)*198,128+(Index/6)*41,192,37)){
     Cell=I;
     Accept=true;break;
    }
   }
  }
 }
 if(Tap(EKeys::Home,EKeys::End)){Timeline=PC.WasInputKeyJustPressed(EKeys::End);return true;}
 if(X||Y){
  if(Timeline){
   // Preserve the row on full pages. The final partial page ends at its last drop.
   if(Y)Selection=VaultTrail::Wrap(Selection+Y,N);
   else if(N>8)Selection=FMath::Min(N-1,VaultTrail::Wrap(Selection/8+X,(N+7)/8)*8+Selection%8);
  }
  else Cell=VaultTrail::Move(Cell,X,Y);
  return true;
 }
 if(!Accept&&!PC.WasInputKeyJustPressed(EKeys::Enter))return true;
 if(Timeline){
  const auto* Line=F.P->Findings.At(Selection);
  if(!Line)return true;
  const int I=F.P->Owned.IndexOfByKey(Line->Id);
  if(I<0)return true;
  F.LootFilter=0;F.Cursor=I;
 }else{
  if(Cell==VaultTrail::Recent){Timeline=true;return true;}
  if(Cell>=LootGroupCount()||!VaultTrail::Count(F.P,Cell))return true;
  Remembered=F.LootFilter=Cell;
  F.Cursor=MoveLoot(F.P,F.Cursor,F.LootSort,F.LootFilter,0);
 }
 Active=false;
 return true;
}

void FVaultDesk::Draw(AFluxHUD& H,AField& F,UCanvas& Canvas)const
{
 if(!Active||!F.P)return;
 const auto& P=*F.P;
 if(Lens.Open){Lens.Draw(H,F,Canvas);return;}
 if(Medal){Heirloom::Draw(H,Canvas,Honors,Medal,P.WornHonor);return;}
 const auto& Log=P.Findings;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX/U-1280)*.5f,T=(Canvas.SizeY/U-720)*.5f;
 const FLinearColor Dark(.004f,.01f,.021f),Panel(.012f,.028f,.05f),Edge(.055f,.117f,.15f),
   White(.92f,.97f,1),Mint(.13f,.96f,.8f),Grey(.53f,.7f,.81f),Gold(1,.67f,.22f),ActiveRow(.024f,.16f,.17f);
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
  H.DrawRect(Color,(L+X)*U,(T+Y)*U,W*U,Height*U);
 };
 auto Label=[&](FString S,float X,float Y,float Size,FLinearColor Ink,bool Center=false){
  FluxText(&Canvas,S,(L+X)*U,(T+Y)*U,Size*U,Ink,Center);
 };
 H.DrawRect(Dark,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(42,30,1196,4,Mint);
 Label(TEXT("ARMORY    /    VAULT"),52,50,16,Mint);
 const bool On=F.Pointer.Over(955,36,277,32);
 Box(955,36,277,32,On?White:ActiveRow);
 Label(TEXT("LB  /  L      Loot priorities"),1093,43,17,On?Dark:Mint,true);
 Label(Timeline?TEXT("Recent weapons"):TEXT("Browse collection"),50,76,34,White);
 Label(FString::Printf(TEXT("%d / %d   OWNED"),P.Owned.Num(),P.GunCount()),524,85,18,Grey);
 if(Honors.Validate(P.WornHonor))Heirloom::Badge(H,P.WornHonor,(L+472)*U,(T+87)*U,23*U);
 Label(FString::Printf(TEXT("Y / G   Insignia    %d / %d"),Honors.Earned,Heirloom::Count),738,84,16,Mint);
 Label(Timeline?TEXT("X / R    Collection"):TEXT("X / R    Recent weapons"),966,82,19,Gold);
 if(!Timeline){
  for(int I=0;I<VaultTrail::Cells;++I){
   if(VaultTrail::Page(I)!=VaultTrail::Page(Cell))continue;
   const int Position=VaultTrail::Local(I);
   const float X=49+(Position%6)*198,Y=128+(Position/6)*41;
   const bool Here=I==Cell,History=I==VaultTrail::Recent;
   const FString Name=History?FString(TEXT("Recent weapons")):FString(FluxArmory::FilterName(I));
   const bool House=I>=Arsenal::HouseFilter&&I<Arsenal::Filter;
   const FLinearColor Hue=Here?Mint:History||House?Gold:Counts[I]?White:Grey;
   Box(X,Y,192,37,Here||F.Pointer.Over(X,Y,192,37)?ActiveRow:Panel);
   if(Here)Box(X,Y,5,37,Mint);
   if(I==F.LootFilter)Box(X+8,Y+33,177,2,Gold);
   Label(Name,X+9,Y+10,Name.Len()>15?15:16,Hue);
   Label(FString::FromInt(Counts[I]),X+171,Y+10,Counts[I]>=1000?13:15,Hue,true);
  }
  if(VaultTrail::Page(Cell)){
   const bool House=Cell<Arsenal::Filter;
   const int Row=House?Arsenal::HouseStart[Cell-Arsenal::HouseFilter]:Cell-Arsenal::Filter;
   const int Model=Row+Arsenal::FirstModel,Id=Arsenal::FirstIn(Row);
   const auto& Plan=Arsenal::Design(Model);
   const auto& Word=Arsenal::Label(Model);
   const int First=Arsenal::HouseStart[Plan.House],Size=Arsenal::HouseStart[Plan.House+1]-First;
   const auto End=First+Size==Arsenal::Models?Arsenal::End:Arsenal::FirstIn(First+Size);
   const int Goal=House?End-Arsenal::FirstIn(First):Arsenal::Variants(Row);
   Box(49,391,1182,181,Panel);
   FluxArmory::Preview(&Canvas,Model,nullptr,FVector2D((L+272)*U,(T+472)*U),U);
   Label(Word.Name,272,543,16,Mint,true);
   Label(FString::Printf(TEXT("%s    /    %d of %d owned"),FluxArmory::FilterName(Plan.House+Arsenal::HouseFilter),Counts[Cell],Goal),511,406,18,Gold);
   if(House){
    Label(FString::Printf(TEXT("%d weapon families"),Size),511,442,28,White);
    Label(TEXT("Choose a gold heading to browse its entire collection."),511,487,18,Grey);
    Label(TEXT("Choose a family to compare individual weapons."),511,521,18,Grey);
   }else{
    Label(FString::Printf(TEXT("%s    /    %s"),Word.Name,Word.Flight),511,442,28,White);
    Label(FString::Printf(TEXT("%s     >     %s"),Word.Idle,Word.Ready),511,487,18,Mint);
    Label(FString::Printf(TEXT("First drop   LV %d     /     %d rounds     /     %d ms"),P.Gun(Id).Unlock,P.Gun(Id).Mag,Plan.Period),511,521,18,Grey);
   }
  }
  Label(Cell==VaultTrail::Recent?TEXT("Open the last 24 discoveries and upgrades this session."):
   Cell>=Arsenal::Filter?Arsenal::Effect(Arsenal::FirstIn(Cell-Arsenal::Filter)):
   Cell>=Arsenal::HouseFilter?TEXT("Visit the Armory or earn loot to add weapons to this collection."):
   Cell>=59?Archipelago::Effect(Archipelago::First+(Cell-59)*Archipelago::Variants):
   Cell==58?TEXT("Find weapons with temper ranks left to earn. Land a family technique to train them."):
   Cell>=53?TEXT("Build an arc, hit a marked foe again, hold aim for an ice lance or land pellets to prime a salvo."):
   Cell==52?TEXT("Guns fitted with Kilnheart or Stormwake. Visit Forge, then RT / P to change a brand."):
   Cell>=47?TEXT("Strafe to wind Mainspring, fan Turnstile, pierce a line with Crosstie or aim to rotate Palisade."):
   Cell==46?TEXT("Expedition dungeons unlock Sunspoke, Counterflow and Lockwing. Other modes start at LV 690."):
   Counts[Cell]?TEXT("Gold underline marks the current filter. Choose All classes to reset."):
   TEXT("No matches yet. Select another group."),52,592,19,Counts[Cell]?Grey:Gold);
 }else if(const auto* Row=Log.At(Selection)){
  const int First=Selection/8*8;
  for(int I=First;I<FMath::Min(First+8,Log.Count);++I){
   const auto& E=*Log.At(I);
   const int Y=134+(I-First)*55;
   Box(49,Y,497,49,I==Selection||F.Pointer.Over(49,Y,497,49)?ActiveRow:Panel);
   if(I==Selection)Box(49,Y,5,49,Mint);
   Label(FString::Printf(TEXT("%02d"),I+1),62,Y+15,16,Grey);
   Label(P.Gun(E.Id).Name,106,Y+13,18,I==Selection?White:Grey);
   const auto Match=FluxLootLens::Check(P,P.Priorities.Read(),E);
   const TCHAR* Text=E.Fresh?TEXT("NEW"):FluxLootLens::Improved(E)?TEXT("UPGRADE"):TEXT("REPEAT");
   Label(Text,470,Y+15,15,E.Fresh?Gold:Mint,true);
   if(Match.Active())Label(TEXT("*"),530,Y+13,19,Gold,true);
  }
  const int Id=Row->Id;
  Box(562,134,669,434,Panel);Box(562,134,669,3,Mint);
  Label(FString::Printf(TEXT("SECTOR %d    /    %s%s"),Row->Sector,VaultTrail::SourceName(Row->Source),Row->Ordered?TEXT("    /    Request"):TEXT("")),589,156,18,Gold);
  Label(P.Gun(Id).Name,588,193,30,White);
  Label(TEXT("AT PICKUP    /    THEN  >  RECEIVED"),589,246,15,Grey);
  Label(Row->Fresh?FString::Printf(TEXT("New weapon    /    %s   %d of %d"),UFluxSave::GradeText(Row->NewGrade),Row->NewGrade+1,UFluxSave::MaxRarity+1):
   FString::Printf(TEXT("Grade %d > %d    /    +%d mastery XP"),Row->Grade+1,Row->NewGrade+1,Row->XP),589,271,19,White);
  auto Trait=[&](int Stat,int Before,int After,int Y){
   if(!After)return;
   const auto Details=UFluxSave::FormatAffix(Stat,After);
   Label(Row->Fresh?Details:FString::Printf(TEXT("%s    >    %s"),Before?*UFluxSave::FormatAffix(Stat,Before):TEXT("Unlocked"),*Details),589,Y,17,Mint);
  };
  Trait(Row->Primary,Row->A,Row->NextA,305);
  Trait(Row->Secondary,Row->B,Row->NextB,334);
  if(Row->Alloy||Row->Sparks)Label(FString::Printf(TEXT("+%d alloy       +%d Sparks"),Row->Alloy,Row->Sparks),589,372,17,Grey);
  if(Row->Teacher>0){
   const auto Note=Row->Training?FluxLootLens::Detail(P,*Row):
    FString::Printf(TEXT("Training   /   +%d   /   %d of 4"),Row->Steps,Row->After);
   Label(Note,845,373,FMath::Min(17.f,354.f*17.f/FMath::Max(1.f,FluxTextWidth(Note,17))),Gold);
  }
  Box(589,411,611,1,Edge);
  Label(FString::Printf(TEXT("NOW    /    %s    /    MK %d"),P.RarityName(Id),P.GunLevel(Id)),589,433,18,P.LootColor(Id));
  Label(FString::Printf(TEXT("Base cycle DPS    %.0f    /    %s  %.0f"),P.DPSFor(Id),P.Gun(P.Equipped).Name,P.DPSFor(P.Equipped)),589,468,18,White);
  Label(FString::Printf(TEXT("Magazine    %d     /     Reload    %.2fs"),P.MagazineFor(Id),P.ReloadFor(Id)),589,509,18,Grey);
  Label(FString::Printf(TEXT("%d / %d    Newest first    /    Last 24 weapon drops this session"),Selection+1,Log.Count),52,592,18,Grey);
 }else{
  Box(49,134,1182,434,Panel);
  Label(TEXT("No weapon drops yet"),640,276,29,White,true);
  Label(TEXT("Open a cache or defeat enemies. Your next weapon will appear here."),640,338,20,Grey,true);
 }
 Box(49,635,1182,2,Edge);
 if(!Timeline){
  Box(46,639,136,43,F.Pointer.Over(46,639,136,43)?ActiveRow:Panel);
  Box(193,639,137,43,F.Pointer.Over(193,639,137,43)?ActiveRow:Panel);
  Label(TEXT("<   Previous"),114,653,16,White,true);
  Label(TEXT("Next   >"),261,653,16,White,true);
  Label(FString::Printf(TEXT("LT / RT   PgUp / PgDn    %d / %d"),VaultTrail::Page(Cell)+1,VaultTrail::Pages),345,654,15,Grey);
 }else if(Log.Count>8){
  Label(TEXT("<   Previous"),52,654,17,White);
  Label(TEXT("Next   >"),206,654,17,White);
  Label(TEXT("D-pad L / R   Page    |    Wheel   Browse"),305,655,15,Grey);
 }else Label(TEXT("UP / DOWN    Browse       LEFT / RIGHT    Page"),52,654,17,White);
 Label(Timeline?TEXT("A / ENTER    Inspect in armory"):TEXT("A / ENTER    Choose filter"),612,654,17,Mint);
 Label(TEXT("B / ESC    Back"),1046,654,17,White);
}
