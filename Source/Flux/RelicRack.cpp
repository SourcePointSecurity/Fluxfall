#include "Relics.h"
#include "HighcourtRules.h"
#include "Field.h"
#include "Campaign.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StrongObjectPtr.h"

const TCHAR* FFluxRelics::Name(int Id)
{
 static const TCHAR* const Names[]={
  TEXT("Empty socket"),TEXT("Aegis coil"),TEXT("Storm engine"),TEXT("Phase drive"),TEXT("Echo chamber"),
  TEXT("Phoenix cell"),TEXT("Blood capacitor"),TEXT("Furnace heart"),TEXT("Wing clasp"),TEXT("Last hammer"),
  TEXT("Glass pupil"),TEXT("Twin corona"),TEXT("Shell shard"),TEXT("Star wheel"),TEXT("Final chime"),TEXT("Amber seed")
 };
 static_assert(UE_ARRAY_COUNT(Names)==FluxRelic::Slots);
 return Names[FluxRelic::Valid(Id)?Id:0];
}
FString FFluxRelics::Summary(const UFluxSave& P)
{
 return P.Relic?FString::Printf(TEXT("%s   /   R%d"),Name(P.Relic),P.RelicRank(P.Relic)):FString(Name(0));
}
FString FFluxRelics::Short(int Id)
{
 static const TCHAR* const Text[]={
  TEXT("Boss wins unlock relics"),TEXT("Heal grants a shield"),TEXT("Every fourth hit arcs"),
  TEXT("Dash twice as often + blast"),TEXT("Nova repeats after 1s"),TEXT("One revive per sector"),
  TEXT("Kills heal and cut reload"),TEXT("Rapid hits ignite foes"),TEXT("Air kills fuel mana and dash"),
  TEXT("Deep reload boosts damage"),TEXT("Crit streaks refresh magic"),TEXT("Spell pairs boost gunfire"),
  TEXT("Shield break stuns a crowd"),TEXT("Dash sweeps away bolts"),TEXT("Timed hits refresh spells"),TEXT("Cast, then return to bloom")
 };
 static_assert(UE_ARRAY_COUNT(Text)==FluxRelic::Slots);
 return Text[FluxRelic::Valid(Id)?Id:0];
}

void FFluxRelics::Open(AField& F)
{
 if(!F.P||!F.Menu||F.Tree||F.HeroPage||F.Chart||F.Wait>0)return;
 Active=true;Confirm=Grafting=false;Notice.Reset();
 Row=FluxRelic::Valid(F.P->Relic)?F.P->Relic:FluxRelic::Valid(F.P->RelicFocus)?F.P->RelicFocus:1;
 F.Vector.PinReady=false;F.Vector.PageHeld=0;F.PadFeel.Sprinting=false;F.BlockTrigger=true;
}

void FFluxRelics::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!Active||!F.Menu||!F.P||!FluxRelic::Valid(Row)){Active=Confirm=false;return;}
 auto& P=*F.P;
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
  Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||PC.WasInputKeyJustPressed(EKeys::I);
 if(Back){
  if(Confirm){Confirm=false;return;}
  Active=false;F.BlockTrigger=true;F.PadFeel.Exit(F,PC);return;
 }
 if(Confirm&&F.Practice){
  Choose(F,PC,Accept);return;
 }
 if(Press(EKeys::Gamepad_RightThumbstick,EKeys::H)||PC.WasInputKeyJustPressed(EKeys::MiddleMouseButton)){
  Grafting=!Grafting;Confirm=false;Notice.Reset();return;
 }
 const bool Prev=Press(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Press(EKeys::Gamepad_DPad_Left,EKeys::Left);
 const bool Flip=Press(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Press(EKeys::Gamepad_RightShoulder,EKeys::E)||
   Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Press(EKeys::Gamepad_DPad_Right,EKeys::Right);
 const bool Down=Press(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown);
 const bool Up=Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp);
 if(Flip||Down||Up){
  Confirm=false;Notice.Reset();Row=Flip?FluxRelic::Page(Row,Prev?-1:1):FluxRelic::Advance(Row,int(Down)-int(Up));
  return;
 }
 const bool Target=Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 if(Press(EKeys::Gamepad_LeftThumbstick,EKeys::V)){
  // L3 is a Tool shortcut elsewhere. The field routes only to this modal.
  if(F.Proof.Active||Confirm||Grafting||Accept||Target||!Tidepool::Core(Row))return;
  if(!P.ToggleTide(Row)){
   Notice=Row==FluxRelic::Echo?TEXT("Break a glowing coil and defeat the Kraken in campaign."):
    TEXT("Break a glowing jaw and defeat the Hydra in campaign.");
   return;
  }
  if(P.Relic==Row)Switch();
  Notice=P.TideActive(Row)?(P.Relic==Row?TEXT("Alternate active. Other builds using this core follow."):
   TEXT("Alternate selected. Equip this core to use it.")):TEXT("Classic restored for all builds using this core.");
  if(!F.Practice)F.Store();
  FluxSound(F.GetWorld(),281);return;
 }
 if(F.Proof.Active||(!Target&&!Accept))return;
 if(Grafting&&Accept&&!Target&&!Confirm){
  if(!P.Relic){Notice=TEXT("R3 / H to equip a core, then add a different relic.");return;}
  if(P.Relic==Row){Notice=TEXT("A graft must come from a different relic.");return;}
  if(P.RelicRank(Row)<2){Notice=TEXT("Collect two copies to graft. Y / C targets a bonus.");return;}
  if(!P.ScionFit(P.Scion==Row?0:Row)){Notice=TEXT("Graft unavailable. Check rank and equipped core.");return;}
  Switch();
  Notice=P.Scion?FString(TEXT("Grafted    /    "))+Name(P.Scion):FString(TEXT("Graft removed. Both relics keep their ranks."));
  if(!F.Practice)F.Store();
  FluxSound(F.GetWorld(),156);return;
 }
 if(F.Practice&&(Target||Confirm)){
  if(!F.Story||F.Story==F.P||!F.HasBoss||!F.Ready||F.Wait>0){Notice=TEXT("Choose a boss from a live Gauntlet.");Confirm=false;return;}
  Notice.Reset();
  Study(F);
  return;
 }
 if(Target){
  if(P.RelicCopies(Row)>=FluxRelic::Copies){Notice=TEXT("Maximum rank. Target another relic.");return;}
  P.RelicFocus=Row==P.RelicFocus?0:Row;
  Notice=P.RelicFocus?FString::Printf(TEXT("%s reserved for your next bonus."),Name(Row)):TEXT("Automatic catch-up restored.");
  F.Store();FluxSound(F.GetWorld(),101);return;
 }
 if(!P.FitRelic(P.Relic==Row?0:Row)){Notice=TEXT("Defeat its boss or select it for your next bonus.");return;}
 Switch();
 Notice=P.Relic?FString(TEXT("Equipped     /     "))+Summary(P):FString(TEXT("Socket cleared. All ranks are kept."));
 if(!F.Practice)F.Store();
 FluxSound(F.GetWorld(),101);
}

namespace CarillonRack
{
 UTexture2D* Image(int Id)
 {
  static TStrongObjectPtr<UTexture2D> Art[FluxRelic::Slots];
  static bool Tried[FluxRelic::Slots]={};
  if(!FluxRelic::Valid(Id))return nullptr;
  if(!Tried[Id]){
   Tried[Id]=true;
   const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Relic%d.png"),Id);
   if(FPaths::FileExists(Path))Art[Id].Reset(FImageUtils::ImportFileAsTexture2D(Path));
  }
  return Art[Id].Get();
 }
 static const TCHAR* Boss(int Id){return FluxRun::Name(FluxRelic::Source(Id));}
 // The preview and the active effect use the same graft plan.
 static const TCHAR* Action(int Id){
  using namespace FluxRelic;
  switch(Id){
   case Aegis:return TEXT("Heal, even at full HP.");
   case Storm:return TEXT("Hit with four shots. Each volley counts once.");
   case Phase:case Wheel:return TEXT("Dash while this relic is ready.");
   case Echo:return TEXT("Use your nova.");
   case Phoenix:return TEXT("Revive or use heal below half HP.");
   case Blood:return TEXT("Defeat any enemy.");
   case Furnace:return TEXT("Ignite a non-boss with four gun hits.");
   case Wing:return TEXT("Get a kill while airborne.");
   case Hammer:return TEXT("Finish a half-magazine or deeper reload.");
   case Glass:return TEXT("Trigger the three-critical-hit streak.");
   case Corona:return TEXT("Trigger the two-school spell sequence.");
   case Shell:return TEXT("Survive a shield break.");
   case Chime:return TEXT("Connect during the timed Chime window.");
   case Amber:return TEXT("Stand in the seed circle when it blooms.");
   default:return TEXT("Equip a core first. R3 / H switches views.");
  }
 }
 static FString Gift(int Id,float N){
  using namespace FluxRelic;
  switch(Id){
   case Aegis:return FString::Printf(TEXT("Raise shield to %.0f%% of maximum HP."),N);
   case Storm:return FString::Printf(TEXT("Clear 2 nearby visible bolts within %.1f m."),N);
   case Phase:return FString::Printf(TEXT("Dash recovers %.1fs sooner."),N);
   case Echo:return FString::Printf(TEXT("Nova recovers %.1fs sooner."),N);
   case Phoenix:return FString::Printf(TEXT("Recover %.0f%% of missing HP."),N);
   case Blood:return FString::Printf(TEXT("Next kill within 6s heals %.0f%% of max HP."),N);
   case Furnace:return FString::Printf(TEXT("Ignite the nearest visible foe for %.1fs."),N);
   case Wing:return FString::Printf(TEXT("Gain 18%% movement speed for %.1fs."),N);
   case Hammer:return FString::Printf(TEXT("Top up a partial magazine by %.0f%%."),N);
   case Glass:return FString::Printf(TEXT("Longest spell cooldown drops %.1fs."),N);
   case Corona:return FString::Printf(TEXT("+%.0f mana, doubled if both spells are cooling."),N);
   case Shell:return FString::Printf(TEXT("Stun visible foes within 5.5 m for %.1fs."),N);
   case Wheel:return FString::Printf(TEXT("Break binds and evade for %.2fs."),N);
   case Chime:return FString::Printf(TEXT("Operator power recovers %.1fs sooner."),N);
   case Amber:return FString::Printf(TEXT("Return in 1.6s for %.0f mana + 3.5%% HP."),N);
   default:return {};
  }
 }
 static const TCHAR* Detail(int Id){
  using namespace FluxRelic;
  switch(Id){
   case Aegis:return TEXT("A stronger shield stays in place.");
   case Storm:return TEXT("Has no effect on beams or ground hazards.");
   case Blood:return TEXT("The triggering kill cannot claim the heal.");
   case Furnace:return TEXT("Non-boss within 9 m. Keeps stronger burns.");
   case Wing:return TEXT("Extends shorter haste. Speed never stacks.");
   case Hammer:return TEXT("Requires rounds left. Does not trigger a reload.");
   case Shell:return TEXT("Bosses are immune to these roots.");
   case Amber:return TEXT("Be within 3 m of the seed as it blooms.");
   case Wheel:return TEXT("Extends evasion to 0.6s. Keeps longer windows.");
   case Phoenix:return TEXT("Recovers more when wounded. Cannot revive.");
   case Corona:return TEXT("Both equipped spells must be recovering for double.");
   default:return TEXT("Leaves the final 0.35s of a cooldown intact.");
  }
 }

 struct FInfo{FString How,Gain,Note;};
 static FInfo Info(FluxRelic::FLaw S)
 {
  using namespace FluxRelic;
  switch(S.Id){
   case Aegis:return {TEXT("Use your heal, even at full HP."),
    FString::Printf(TEXT("Shield floor    %d HP + %.0f%% of max HP"),S.Extra,S.Amount*100),TEXT("Keeps a stronger shield. Does not stack.")};
   case Storm:return {TEXT("Connect every fourth gun hit. Pellets count."),
    FString::Printf(TEXT("Arc for %.0f%% weapon damage within 6.5 m"),100*S.Amount),TEXT("Hits visible neighbors. Arcs never chain again.")};
   case Phase:return {TEXT("Dash to leave a nova at your position."),
    FString::Printf(TEXT("Dash every %.1fs   /   %.0f%% nova damage"),S.Span,S.Amount*100),TEXT("Use close to a pack, then slip away.")};
   case Echo:return {TEXT("Use your nova. Its origin stays marked."),
    FString::Printf(TEXT("Repeat after %.0fs for %.0f%% nova damage"),S.Span,S.Amount*100),TEXT("Fight around the original impact site.")};
   case Phoenix:return {TEXT("Survive one lethal hit each sector."),
    FString::Printf(TEXT("Revive at %.0f%% HP   /   evade %.1fs"),S.Amount*100,S.Span),TEXT("Re-equipping never grants a second revive.")};
   case Blood:return {TEXT("Defeat an enemy while wounded or reloading."),
    FString::Printf(TEXT("Restore %.1f%% HP   /   cut reload by %.2fs"),S.Amount*100,S.Span),TEXT("Any kill counts, including spells.")};
   case Furnace:return {TEXT("Land 4 gun hits on non-bosses, gaps up to 1.65s."),
    FString::Printf(TEXT("Burn for %.0f%% heat per tick for %.2fs"),S.Amount*100,S.Span),TEXT("One count per shot. Stronger burns stay.")};
   case Wing:return {TEXT("Defeat an enemy while airborne."),
    FString::Printf(TEXT("Restore %d mana   /   cut dash delay by %.1fs"),S.Extra,S.Amount),TEXT("Time a jump with a delayed kill.")};
   case Hammer:return {TEXT("Reload at least half a magazine."),
    FString::Printf(TEXT("+%.0f%% damage for %.1fs on that weapon"),S.Amount*100,S.Span),TEXT("Time a deep reload before a boss opening.")};
   case Glass:return {TEXT("Land 3 gun crits, gaps up to 4s."),
    FString::Printf(TEXT("Cut longest spell cooldown by %.2fs"),S.Amount),TEXT("Multiple pellets count once per shot.")};
   case Corona:return {TEXT("Cast two different spells within 6s."),
    FString::Printf(TEXT("+%.1f%% gun damage for %.0fs"),S.Amount*100,S.Span),TEXT("All weapons benefit. Swap freely.")};
   case Shell:return {TEXT("Survive a hit that breaks your shield."),
    FString::Printf(TEXT("Stun nearby enemies for %.2fs within %.1f m"),S.Span,S.Amount),TEXT("Visible non-bosses only. Bring a shield source.")};
   case Wheel:return {TEXT("Dash to start 3 sweeps at 0.5, 1.5 and 2.5s."),
    FString::Printf(TEXT("Each clears a visible hostile bolt within %.1f m"),S.Amount),TEXT("Prioritizes the nearest bolt. Avoid floor hazards.")};
   case Amber:return {TEXT("Cast a spell. Return within 3 m after 1.6s."),
    FString::Printf(TEXT("Shield floor %.0f%% max HP   /   %.2fs root"),S.Amount,S.Span),TEXT("Stuns visible non-bosses within 5.5 m.")};
   case Chime:return {TEXT("Cast, then land a gun hit 1.5 to 3 seconds later."),
    FString::Printf(TEXT("Cut remaining spell time by %.0f%%   /   +%d mana"),100*S.Amount,S.Extra),TEXT("Hit on CHIME. First cast sets the timing.")};
   default:return {};
  }
 }
}

void FFluxRelics::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 if(!HUD||!Canvas||!F.P||!FluxRelic::Valid(Row))return;
 if(F.Practice&&Confirm){Roster(HUD,F,Canvas);return;}
 const auto& P=*F.P;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.019f),Card(.009f,.025f,.044f),Line(.044f,.098f,.13f),
  Pale(.89f,.96f,1),Ice(.19f,.95f,.9f),Grey(.49f,.65f,.76f),Gold(1,.66f,.23f),Blue(.043f,.148f,.176f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){HUD->DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);};
 auto Icon=[&](int Id,float X,float Y,float Side){
  if(auto* T=CarillonRack::Image(Id))HUD->DrawTexture(T,X0+X*U,Y0+Y*U,Side*U,Side*U,0,0,1,1);
  else {
   Box(X+Side*.14f,Y+Side*.14f,Side*.72f,Side*.72f,Line);
   Box(X+Side*.18f,Y+Side*.18f,Side*.64f,Side*.64f,Card);
   Text(FString::Printf(TEXT("%02d"),Id),X+Side*.5f,Y+Side*.305f,Side*.32f,Ice,true);
  }
 };
 const int Base=Cultivar::Base(Row);
 const bool Loan=F.Practice&&!F.Proof.Active;
 const int Copies=P.RelicCopies(Row),Grade=P.RelicRank(Row);
 const bool Max=Grade==FluxRelic::Cap;
 const auto Law=FluxRelic::Rule(Row,FMath::Max(1,Grade));
 const auto Info=CarillonRack::Info(Law);
 int Seen=0,Full=0;
 for(int Id=1;Id<=FluxRelic::Count;++Id){Seen+=int(P.RelicCopies(Id)>0);Full+=int(P.RelicRank(Id)==FluxRelic::Cap);}
 const bool Complete=Full==FluxRelic::Count;
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 Box(43,34,7,50,Gold);
 Text(Grafting?TEXT("GRAFTS"):TEXT("BOSS RELICS"),67,29,39,Pale);
 Text(FString::Printf(TEXT("%02d / 15     %s"),Seen,Loan?TEXT("LOANED"):TEXT("FOUND")),325,48,18,Ice);
 Text(F.Proof.Active?TEXT("PROOFROOM    /    VIEW ONLY"):Loan?TEXT("GAUNTLET    /    UNSAVED"):TEXT("CAMPAIGN    /    CORE + GRAFT"),522,34,16,Grey);
 Text(FString(TEXT("Equipped    /    "))+Summary(P),522,57,21,Pale);
 Text(FString::Printf(TEXT("PAGE   %d  /  3"),1+(Base-1)/5),1117,48,18,Gold);
 for(int I=0;I<Cultivar::PageSize;++I){
  const int Id=Base+I,R=P.RelicRank(Id);
  const float Y=107.f+I*77.f;
  const bool Selected=Id==Row;
  Box(43,Y,457,66,Selected?Blue:Card);
  if(Selected)Box(43,Y,5,66,Ice);
  Icon(Id,54,Y+7,52);
  Text(Name(Id),120,Y+8,22,Selected?Pale:R?Pale:Grey);
  Text(CarillonRack::Boss(Id),120,Y+37,15,Selected?Ice:Grey);
  Text(R?FString::Printf(TEXT("R%d"),R):TEXT("LOCKED"),450,Y+11,16,R?Ice:Grey,true);
  if(Id==P.Relic||Id==P.RelicFocus||Id==P.Scion){
   Text(Id==P.Relic&&Id==P.RelicFocus?TEXT("WORN + TARGET"):Id==P.Relic?TEXT("WORN"):Id==P.Scion?(Id==P.RelicFocus?TEXT("GRAFT + TARGET"):TEXT("GRAFT")):TEXT("TARGET"),415,Y+37,15,Gold,true);
  }
 }
 Box(43,495,457,104,Card);
 Text(Grafting?TEXT("R3 / H   Back to cores"):TEXT("R3 / H   Graft a second relic"),59,504,21,Ice);
 Text(FString(TEXT("Graft    /    "))+(P.Scion?Name(P.Scion):TEXT("None    /    Rank 2 required")),59,536,18,Pale);
 const bool TidePage=Tidepool::Core(Row)&&!Grafting&&!Confirm;
 if(TidePage&&!F.Proof.Active)Text(P.TideMarks(Row)?TEXT("L3 / V     Switch mode   /   All builds"):TEXT("Break a lit target and win to unlock"),59,567,16,Gold);
 else Text(TEXT("Mouse wheel   Select      Middle click   Switch"),59,567,16,Grey);
 Box(522,107,714,492,Card);
 Box(522,107,714,3,Gold);
 Box(546,131,166,166,Ink);
 Icon(Row,551,136,156);
 Text(CarillonRack::Boss(Row),741,131,18,Gold);
 Text(Name(Row),739,158,35,Pale);
 Text(Grade?FString::Printf(TEXT("Rank   %d / 6"),Grade):TEXT("Locked   /   Rank 1 preview"),741,212,19,Ice);
 Text(Max?TEXT("Fully upgraded"):FString::Printf(TEXT("%d of %d copies for rank %d"),Copies,FluxRelic::Goal[Grade+1],Grade+1),741,243,17,Grey);
 const int From=FluxRelic::Goal[Grade],To=FluxRelic::Goal[FMath::Min(Grade+1,int(FluxRelic::Cap))];
 Box(741,279,457,5,Line);Box(741,279,457*(Max?1.f:float(Copies-From)/(To-From)),5,Ice);
 if(Grafting&&!Confirm){
  const int Primary=P.Relic&&P.Relic!=Row?P.Relic:Row==1?2:1;
  const auto Effect=Cultivar::Plan(Primary,FMath::Max(1,P.RelicRank(P.Relic)),Row,FMath::Max(2,Grade));
  Text(CarillonRack::Action(P.Relic),549,311,20,Pale);
  Text(CarillonRack::Gift(Row,Effect.Amount),549,344,21,Ice);
  Text(CarillonRack::Detail(Row),549,377,17,Grey);
  Box(550,412,657,1,Line);
  if(P.Relic&&P.Relic!=Row){
   Text(FString::Printf(TEXT("%s   /   %.1fs shared recovery   /   Up to %d per minute"),
    Grade<2?TEXT("R2 preview"):TEXT("Graft"),Effect.Lock,Cultivar::PerMinute(Effect)),549,428,19,Gold);
   Text(TEXT("The core sets the trigger and recovery. Switching keeps the timer."),549,461,17,Grey);
  }else{
   Text(P.Relic?TEXT("Choose a relic other than your core."):TEXT("First equip a core on the Boss Relics page."),549,428,19,Gold);
   Text(TEXT("The selected relic previews its graft at rank 2 or higher."),549,461,17,Grey);
  }
  if(!Max&&Grade>=2){
   const auto Next=Cultivar::Plan(Primary,FMath::Max(1,P.RelicRank(P.Relic)),Row,Grade+1);
   Text(FString::Printf(TEXT("R%d    /    %s"),Grade+1,*CarillonRack::Gift(Row,Next.Amount)),549,493,18,Pale);
  }else Text(Max?TEXT("Maximum graft power. Equip a higher core for faster recovery."):
   TEXT("Grafts unlock at rank 2. Both relics keep all their copies."),549,493,18,Pale);
  Text(Loan?TEXT("Test all grafts here. No campaign rewards or changes."):Complete?TEXT("All cores and grafts at maximum rank."):
   P.RelicFocus?FString::Printf(TEXT("Bonus in %d boss wins    /    %s"),4-P.RelicMeter,Name(P.RelicFocus)):
   TEXT("Y / C targets one bonus copy every fourth campaign boss."),549,525,17,Grey);
 }else if(TidePage){
  const int Depth=P.TideMarks(Row),Next=Tidepool::Next(Depth);
  const bool IsWave=Row==FluxRelic::Echo,Alt=P.TideActive(Row);
  const TCHAR* Mode=IsWave?TEXT("RIPTIDE"):TEXT("THREEFOLD");
  const auto Tint=IsWave?Ice:Gold;
  const float Span=Tidepool::Window(Row,Depth);
  const FString BaseEffect=IsWave?
   FString::Printf(TEXT("Nova repeats here after 1s for %.0f%% damage."),Law.Amount*100):
   FString::Printf(TEXT("Kills restore %.1f%% HP and cut reload by %.2fs."),Law.Amount*100,Law.Span);
  Box(549,313,657,49,!Alt?Blue:Ink);
  if(!Alt)Box(549,313,4,49,Tint);
  Text(Alt?TEXT("Classic"):TEXT("Classic   *"),565,326,18,!Alt?Tint:Grey);
  Text(BaseEffect,701,326,17,!Alt?Pale:Grey);
  Box(549,370,657,88,Alt?Blue:Ink);
  if(Alt)Box(549,370,4,88,Tint);
  Text(FString::Printf(TEXT("%s%s"),Mode,Alt?TEXT("  *"):TEXT("")),565,380,17,Tint);
  Text(IsWave?FString::Printf(TEXT("Use Nova, then land a gun hit in %.1fs."),Span):
    FString::Printf(TEXT("Cast a spell, then hit with 3 shots in %.1fs."),Span),701,380,17,Pale);
  Text(IsWave?FString::Printf(TEXT("Burst at the hit for %.1f%% of Nova. Miss the window and lose it."),100*Law.Amount*Tidepool::Ripple):
    TEXT("Heal once. Reload within 3s for the cut. No kill bonus. 8s lock."),565,416,16,Grey);
  const FString Progress=Loan?FString(TEXT("Practice   /   full mastery   /   no rewards")):
    !Depth?(IsWave?FString(TEXT("Locked   /   Break a glowing coil and win.")):FString(TEXT("Locked   /   Break a glowing jaw and win."))):
    Next?FString::Printf(TEXT("%d / 6 marks    /    Window +0.5s at %d marks"),Depth,Next):FString(TEXT("6 / 6 marks    /    Maximum window"));
  Text(Progress,549,471,19,Tint);
  Text(Loan?TEXT("Y / C selects this boss for your practice fight."):
   Depth<6?TEXT("Campaign win   /   One break +1 mark   /   Full interrupt +2 total"):
   TEXT("Mode selection is free. Rank and graft progress stay yours."),549,504,16,Grey);
  if(!Loan)Text(FString::Printf(TEXT("Bonus in %d boss wins    /    %s"),4-P.RelicMeter,P.RelicFocus?Name(P.RelicFocus):TEXT("Lowest collection first")),549,530,16,Pale);
 }else{
 Text(Info.How,549,316,21,Pale);
 Text(Info.Gain,549,349,22,Ice);
 Text(Info.Note,549,385,17,Grey);
 if(Law.Recovery>0)Text(FString::Printf(TEXT("%.1fs recovery"),Law.Recovery),1061,385,17,Gold);
 Box(550,423,657,1,Line);
 Text(Grade&&!Max?FString::Printf(TEXT("Rank %d     /     %s"),Grade+1,*CarillonRack::Info(FluxRelic::Rule(Row,Grade+1)).Gain):
  Complete?TEXT("All 15 relics are at maximum rank."):Max?TEXT("Extra copies go to your lowest-ranked relics."):TEXT("Unlock the first rank with a single copy."),549,442,17,Gold);
 if(Loan){
  Text(Confirm?FString::Printf(TEXT("Restart now against %s?"),CarillonRack::Boss(Row)):
   FString::Printf(TEXT("Try all %d Warden encounters."),Highcourt::Encounters),549,492,21,Confirm?Gold:Pale);
  Text(Confirm?TEXT("Current fight resets. Your campaign stays unchanged."):TEXT("Your kit is on loan. Practice grants no campaign rewards."),549,525,17,Grey);
 }else if(Complete){
  Text(TEXT("Collection complete"),549,492,21,Ice);
  Text(TEXT("Bosses still award weapons, magic gear and other loot."),549,525,17,Grey);
 }else{
  const int Left=4-P.RelicMeter;
  Text(FString::Printf(TEXT("Bonus in %d boss win%s    /    %s"),Left,Left==1?TEXT(""):TEXT("s"),P.RelicFocus?Name(P.RelicFocus):TEXT("Lowest collection first")),549,492,21,Pale);
  Text(TEXT("Source boss +1   /   Warden +2 instead   /   One award per sector"),549,525,17,Grey);
 }
 }
 if(F.SaveFail&&!F.Practice)Text(TEXT("Save failed. Check disk space before leaving."),549,561,17,Gold);
 else if(!Notice.IsEmpty())Text(Notice,549,561,17,Ice);
 else if(TidePage)Text(F.Proof.Active?TEXT("View only. Choose a mode in the campaign or Gauntlet."):
  P.TideMarks(Row)?TEXT("L3 / V   Switch behavior   /   Core only   /   Graft unchanged"):
  TEXT("Practice both modes in the Gauntlet."),549,561,17,Ice);
 else if(Grafting&&!Confirm)Text(TEXT("A graft adds only its listed effect. The core keeps its full power."),549,561,17,Ice);
 else if(!Loan&&!Complete)Text(P.BossKills<6?TEXT("The first six wardens also unlock a classic relic each."):TEXT("Target any rank, even locked. Change freely until the bonus lands."),549,561,17,Ice);
 Box(43,624,1193,1,Line);
 Text(TEXT("UP / DOWN    Select"),44,653,17,Pale);
 Text(TEXT("LB RB / Q E    Page"),254,653,17,Pale);
 if(!F.Proof.Active){
  Text(Confirm?TEXT("A / ENTER    Restart"):Grafting?(P.Scion==Row?TEXT("A / ENTER   Remove"):TEXT("A / ENTER   Graft")):P.Relic==Row?TEXT("A / ENTER    Remove"):Grade?TEXT("A / ENTER    Equip"):TEXT("A / ENTER    Locked"),471,653,17,Ice);
  if(!Confirm)Text(Loan?TEXT("Y / C    72 bosses"):P.RelicFocus==Row?TEXT("Y / C    Clear target"):Max?TEXT("Max rank"):TEXT("Y / C    Target bonus"),721,653,17,Gold);
 }
 Text(Confirm?TEXT("B / ESC    Cancel"):TEXT("B / ESC    Armory"),1053,653,17,Pale);
}

void FFluxRelics::Status(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 if(!HUD||!Canvas||!F.P||F.Proof.Active)return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float W=Canvas->SizeX/U,H=Canvas->SizeY/U;
 const FLinearColor Dark(.004f,.013f,.025f,.96f),Ice(.31f,.96f,.91f),Gold(1,.74f,.31f);
 if(F.Age<ReceiptUntil&&!Receipt.IsEmpty()){
  const float PayoutX=FMath::Min(W*.5f,W-684.f);
  HUD->DrawRect(Dark,(PayoutX-284)*U,28*U,568*U,53*U);
  HUD->DrawRect(Gold,(PayoutX-284)*U,28*U,3*U,53*U);
  FluxText(Canvas,Receipt,PayoutX*U,31*U,(Receipt.Len()>55?15:17)*U,Ice,true);
  FluxText(Canvas,Destination.IsEmpty()?FString(TEXT("MENU / TAB    Armory     >     X / R    Boss relics")):Destination,PayoutX*U,54*U,15*U,Gold,true);
 }
 if(F.Dead||F.Clear||F.Wait>0)return;
 const auto L=F.P->RelicLaw();
 const float At=F.Age;
 if(Garden.Seed||At<ShowGrowth||F.P->Scion){
  FString Line;
  if(Garden.Seed){
   const bool Home=FVector::Dist2D(F.GetActorLocation(),Soil)<=300&&FMath::Abs(F.GetActorLocation().Z-Soil.Z)<=150;
   Line=FString::Printf(TEXT("%s  /  3 m    %.1fs"),Home?TEXT("Hold seed"):TEXT("Return to seed"),FMath::Max(0.f,Garden.BloomAt-At));
  }else if(At<ShowGrowth)Line=Growth;
  else if(F.P->Scion){
   if(Garden.HealUntil>At)Line=FString::Printf(TEXT("Kill to heal    /    %.1fs"),Garden.HealUntil-At);
   else if(At<Garden.Next)Line=FString::Printf(TEXT("%s  /  %.1fs"),Name(F.P->Scion),Garden.Next-At);
   else if(L.Id==FluxRelic::Storm)Line=FString::Printf(TEXT("Graft   /   %d of 4 shots"),Garden.Contacts);
   else Line=FString(TEXT("Ready   /   "))+Name(F.P->Scion);
  }
  if(!Line.IsEmpty()){
   HUD->DrawRect(Dark,(W-342)*U,(H-257)*U,312*U,31*U);
   FluxText(Canvas,Line,(W-332)*U,(H-252)*U,16*U,Gold);
  }
 }
 if(Tidepool::Core(L.Id)){
  const bool Blood=L.Id==FluxRelic::Blood;
  const bool ActiveMode=F.P->TideActive(L.Id);
  FString Hint;
  if(Blood&&ActiveMode&&Tide.Trim>0&&At<Tide.BankUntil)
   Hint=FString::Printf(TEXT("Pulse   /   Reload in %.1fs"),Tide.BankUntil-At);
  else if(Blood&&At<Tide.NextBlood&&(!ActiveMode||At>=ShowTide))
   Hint=FString::Printf(TEXT("Blood recovery    %.1fs"),Tide.NextBlood-At);
  else if(ActiveMode){
   if(Tide.Open(L.Id,At))Hint=Blood?FString::Printf(TEXT("Threefold    %d/3 shots    %.1fs"),Tide.Hits,Tide.End-At):
    FString::Printf(TEXT("Riptide    Hit now    %.1fs"),Tide.End-At);
   else if(At<ShowTide)Hint=Blood?TEXT("Threefold    Blood pulse"):TEXT("Riptide    Remote burst");
   else if(Blood&&At>=Tide.NextBlood&&F.Magic.Mana>0)Hint=TEXT("Threefold    Spell + 3 shots");
   else if(!Blood&&F.Pulse<=0)Hint=TEXT("Riptide    Nova + hit");
  }
  if(!Hint.IsEmpty()){
   HUD->DrawRect(Dark,(W-342)*U,(H-222)*U,312*U,31*U);
   FluxText(Canvas,Hint,(W-332)*U,(H-217)*U,16*U,Blood?Gold:Ice);
  }
  return;
 }
 if(L.Id<FluxRelic::Furnace)return;
 FString State;
 const float T=F.Age;
 const bool OnBeat=L.Id==FluxRelic::Chime&&Primed&&T<=Until&&T>=Last+FluxRelic::Beat;
 if(OnBeat)State=FString::Printf(TEXT("CHIME   /   Hit now   %.1fs"),Until-T);
 else if(L.Id==FluxRelic::Chime&&Primed&&T<Until)State=FString::Printf(TEXT("Hit in %.1fs"),Last+FluxRelic::Beat-T);
 else if(Boost>0&&T<Until&&L.Id==FluxRelic::Hammer&&F.P->Equipped!=OwnerGun)State=FString::Printf(TEXT("Swap back  %.1fs"),Until-T);
 else if(Boost>0&&T<Until)State=FString::Printf(TEXT("+%.1f%%   %.1fs"),100*Boost,Until-T);
 else if(L.Id==FluxRelic::Wheel&&T<Until&&Remaining>0)State=FString::Printf(TEXT("%d sweeps"),Remaining);
 else if(T<Ready)State=FString::Printf(TEXT("Ready in %.1fs"),Ready-T);
 else if((L.Id==FluxRelic::Glass||L.Id==FluxRelic::Furnace)&&Stack>0&&T-Last<=L.Span)State=FString::Printf(TEXT("%d / %d    %.1fs"),Stack,L.Extra,L.Span-(T-Last));
 else if(L.Id==FluxRelic::Corona&&School>=0&&T-Last<=L.Extra)State=FString::Printf(TEXT("Pair in %.1fs"),L.Extra-(T-Last));
 else if(L.Id==FluxRelic::Amber)State=TEXT("Cast to plant");
 else if(L.Id==FluxRelic::Chime)State=TEXT("Cast to prime");
 else return;
 const float X=W-342,Y=H-222;
 HUD->DrawRect(Dark,X*U,Y*U,312*U,31*U);
 FluxText(Canvas,OnBeat?FString():FString(Name(L.Id)),(X+10)*U,(Y+5)*U,16*U,Ice);
 FluxText(Canvas,State,(X+(OnBeat?50:158))*U,(Y+5)*U,16*U,Gold);
}
