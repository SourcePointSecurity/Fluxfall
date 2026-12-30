#include "Armor.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StrongObjectPtr.h"

void FFluxArmor::Open(AField& F)
{
 if(!F.P||!F.Menu||!F.HeroPage||F.Builds.Active)return;
 F.Inlay.Entry={};
 Active=true;Row=F.P->Plate>=0?F.P->Plate:0;Style=F.P->Lining;Offer={};Notice.Reset();
 F.Vector.PinReady=false;F.Vector.PageHeld=0;F.PadFeel.Sprinting=false;F.BlockTrigger=true;
}

void FFluxArmor::Input(AField& F,APlayerController& PC,bool Accept,float Dt)
{
 using namespace UndertowPlate;
 if(!F.P||!F.Menu||!F.HeroPage||!Active||!Valid(Row)){Shop.Leave(F,&PC);F.Inlay.Close(F);if(F.Deck.Fitting)F.Deck.Hide(F,true);Active=false;Offer={};return;}
 if(Shop.Active){Shop.Input(F,PC,Accept,Dt);return;}
 if(!Offer.Open()&&!F.Inlay.Active&&!F.Deck.Fitting&&
    (PC.WasInputKeyJustPressed(EKeys::G)||(!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger))||
     F.Pointer.Hit(624,31,319,58))){
  Shop.Open(F);return;
 }
 if(F.Inlay.Input(F,PC,Accept,Dt))return;
 if(F.Deck.Look(F,PC,Dt))return;
 auto& P=*F.P;
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const auto& Mouse=F.Pointer;
 const bool Confirm=Offer.Open();
 const bool ClickOK=Confirm?Mouse.Hit(837,570,193,61):Mouse.Hit(40,650,342,46);
 if((Confirm?Mouse.Hit(1039,570,194,61):Mouse.Hit(1070,650,171,46))||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||
    Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_LeftThumbstick,EKeys::O)||
    Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){
  if(Offer.Open()){Offer={};Notice.Reset();return;}
  Active=false;F.BlockTrigger=true;F.PadFeel.Exit(F,PC);return;
 }
 if(Mouse.Pressed&&Confirm&&!ClickOK)return;
 if(Mouse.Pressed&&!Confirm){
  for(int I=0;I<Count;++I)if(Mouse.Hit(40+(I%2)*244,143+(I/2)*82,232,76)){
   Row=I;Style=Row==P.Plate?P.Lining:0;Notice.Reset();return;
  }
  for(int I=0;I<3;++I)if(Mouse.Hit(562+222*I,359,211,39)){
   Notice.Reset();
   if(I==0||P.PlateRank(Row)>=StyleRank)Style=I;
   else Notice=TEXT("Rank 3 unlocks both other linings.");
   return;
  }
 }
 const int Scroll=Confirm?0:int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int L=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(DX||DY||L||Scroll){
  Offer={};Notice.Reset();
  if(DX||DY||Scroll){
   Row=Scroll?(Row+Count+Scroll)%Count:DY?(Row+2*DY+Count)%Count:(Row^1);
   Style=Row==P.Plate?P.Lining:0;
  }else if(P.PlateRank(Row)>=StyleRank)Style=(Style+3+L)%3;
  else Notice=TEXT("Reinforce this armor to rank 3 for two alternate linings.");
  return;
 }
 if(!P.PlateStock.IsValidIndex(Row))return;
 const bool Order=(!Confirm&&Mouse.Hit(398,650,321,46))||Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 const bool Craft=(!Confirm&&(Mouse.Hit(740,650,307,46)||Mouse.Hit(932,462,296,46)))||Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool OK=ClickOK||(!Mouse.Pressed&&(Accept||PC.WasInputKeyJustPressed(EKeys::Enter)));
 if(!OK&&!Order&&!Craft)return;
 if(F.Proof.Active){Notice=TEXT("Range comparison only. Armor effects are off here.");Offer={};return;}
 auto Save=[&](int Id){
  if(!F.Practice)F.Store();
  FluxSound(F.GetWorld(),Id);
  if(F.SaveFail)Notice=TEXT("Save failed. Stay in this session and retry before exiting.");
 };
 if(F.Practice&&(Order||Craft||Offer.Open())){Notice=TEXT("Campaign only. You can try on armor here.");Offer={};return;}
 const int Pieces=P.PlateStock[Row],R=P.PlateRank(Row);
 if(Offer.Open()){
  if(!OK||Order||Craft)return;
  const auto Bid=Offer;Offer={};
  if(!P.BuyPlate(Row,Bid)){Notice=TEXT("Offer changed. No Alloy spent. Please review again.");return;}
  Notice=FString::Printf(TEXT("%s rank %d    /    %d Alloy spent%s"),Name(Row),P.PlateRank(Row),Bid.Cost,
   R==2?TEXT("    /    Linings unlocked"):R==0?TEXT("    /    Ready to equip"):TEXT(""));
  Save(91);return;
 }
 if(Order){
  if(Pieces>=Need[Cap]){Notice=TEXT("Fully supplied. Choose another order.");return;}
  P.PlateOrder=P.PlateOrder==Row?INDEX_NONE:Row;
  Notice=P.PlateOrder<0?TEXT("Order cleared. The next delivery uses normal drops."):
   FString::Printf(TEXT("%s guaranteed in %d sector clear%s."),Name(Row),3-P.PlatePhase,P.PlatePhase==2?TEXT(""):TEXT("s"));
  Save(13);return;
 }
 if(Craft){
  const int Cost=Price(Pieces,P.Level);
  if(R>=Cap){Notice=TEXT("Fully reinforced. No further upgrades required.");return;}
  if(!Cost){Notice=FString::Printf(TEXT("Rank %d opens at level %d. All parts are kept."),R+1,Gate[R+1]);return;}
  if(P.Alloy<Cost){Notice=FString::Printf(TEXT("Need %d more Alloy. Sector drops also count."),Cost-P.Alloy);return;}
  Offer={Row,Pieces,Cost};Notice.Reset();return;
 }
 // Style selection is a preview. Only A changes the equipped item.
 const bool Remove=P.Plate==Row&&P.Lining==Style;
 if(!P.FitPlate(Remove?INDEX_NONE:Row,Remove?0:Style)){
  Notice=TEXT("Find the first part on a clear, place an order or craft it here.");return;
 }
 Change();
 if(Remove)Style=0;
 Notice=Remove?TEXT("Armor removed. Your upgrades are permanent."):FString(TEXT("Equipped     /     "))+Summary(P);
 Save(88);
}

namespace UndertowRack
{
 static UTexture2D* Image(int Id)
 {
  static TStrongObjectPtr<UTexture2D> Art[UndertowPlate::Count];
  static bool Tried[UndertowPlate::Count]={};
  if(!UndertowPlate::Valid(Id))return nullptr;
  if(!Tried[Id]){
   Tried[Id]=true;
   const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Plate%d.png"),Id+1);
   if(FPaths::FileExists(Path))Art[Id].Reset(FImageUtils::ImportFileAsTexture2D(Path));
  }
  return Art[Id].Get();
 }

 struct FTip {FString Trigger,Effect,Use;};
 static FTip Explain(const UndertowPlate::FStats& S)
 {
  using namespace UndertowPlate;
  switch(S.Id){
   case Reef:return {
    FString::Printf(TEXT("A hit threatens %d%% of max HP after shields."),S.Edge),
    FString::Printf(TEXT("Block %d%% of that hit."),S.Cut),
    TEXT("Use against single heavy attacks.")};
   case Skiff:return {
    TEXT("Dash to activate."),
    FString::Printf(TEXT("+%d%% speed and %d%% less damage for %.1fs."),S.Pace,S.Cut,S.Life),
    TEXT("Cross open ground after your dodge ends.")};
   case Lantern:return {
    TEXT("Cast either equipped spell."),
    FString::Printf(TEXT("Guard for %d%% of max HP for %.1fs."),S.Reserve,S.Life),
    TEXT("Cast before pushing into a crowd.")};
   case Ballast:return {
    FString::Printf(TEXT("Aim %s for %.2fs on foot."),S.Style==1?TEXT("at walking speed"):TEXT("while still"),S.Brace),
    FString::Printf(TEXT("When hit, take %d%% less damage for %.1fs."),S.Cut,S.Life),
    TEXT("Leaving your stance ends protection.")};
   case Tideslip:return {
    FString::Printf(TEXT("Shield breaks or a hit threatens %d%% HP or less."),S.Edge),
    FString::Printf(TEXT("%d%% less damage and +%d%% speed for %.1fs."),S.Cut,S.Pace,S.Life),
    TEXT("Turn a broken defense into an escape.")};
   case Foundry:return {
    FString::Printf(TEXT("Refill at least %d%% of a mag below %d%% HP."),S.Spent,S.Edge),
    FString::Printf(TEXT("Guard for %d%% of max HP for %.1fs."),S.Reserve,S.Life),
    TEXT("Finish the reload to bank a defense.")};
   case Harrier:return {
    TEXT("Land a direct gun critical hit."),
    FString::Printf(TEXT("Guard for %d%% of max HP for %.1fs."),S.Reserve,S.Life),
    TEXT("Aim for a lit eye before a boss releases.")};
   case Accord:return {
    TEXT("Your active pet assists in combat."),
    FString::Printf(TEXT("%d%% less damage and +%d%% speed for %.1fs."),S.Cut,S.Pace,S.Life),
    TEXT("Call a pet from Skills. Echoes do not count.")};
   case Cinder:return {
    TEXT("Defeat a regular enemy or district boss."),
    FString::Printf(TEXT("%d%% less damage and +%d%% speed for %.1fs."),S.Cut,S.Pace,S.Life),
    TEXT("Take out a weaker enemy before a push.")};
   case Orbit:return {
    S.Edge?FString::Printf(TEXT("Take a hit at %d%% magazine or less."),S.Edge):TEXT("Take a hit with an empty magazine."),
    FString::Printf(TEXT("%d%% less damage and +%d%% speed for %.1fs."),S.Cut,S.Pace,S.Life),
    TEXT("The first hit counts. Reload under cover.")};
   default:return {};
  }
 }
}

void FFluxArmor::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas) const
{
 using namespace UndertowPlate;
 if(!HUD||!Canvas||!F.P||!F.P->PlateStock.IsValidIndex(Row)||!Valid(Row))return;
 if(Shop.Active){Shop.Draw(*HUD,F,*Canvas);return;}
 if(F.Inlay.Active){F.Inlay.Draw(*HUD,F,*Canvas);return;}
 const auto& P=*F.P;
 const int32 Pieces=P.PlateStock[Row],R=P.PlateRank(Row),Cost=Price(Pieces,P.Level);
 FStats Selected=Build(Row,Style,FMath::Max(R,1));
 FluxTalent::Armor(P,Selected);
 const auto Info=UndertowRack::Explain(Selected);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.019f),Card(.013f,.029f,.051f),Tile(.029f,.066f,.094f),Line(.09f,.17f,.23f);
 const FLinearColor White(.96f,.99f,1),Muted(.56f,.72f,.82f),Gold(1,.66f,.23f),Mint(.16f,.95f,.81f),Accent=Tint(Row);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){HUD->DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 auto Art=[&](int I,float X,float Y,float Side){
  if(auto* T=UndertowRack::Image(I))HUD->DrawTexture(T,X0+X*U,Y0+Y*U,Side*U,Side*U,0,0,1,1);
  else{
   Box(X+Side*.19f,Y+Side*.17f,Side*.62f,Side*.54f,Tint(I));Box(X+Side*.31f,Y+Side*.64f,Side*.38f,Side*.19f,Tint(I));
   Text(FString::Printf(TEXT("%02d"),I+1),X+Side*.5f,Y+Side*.32f,Side*.28f,Ink,true);
  }
 };
 if(F.Deck.Fitting){
  const bool Match=F.Deck.PlateMatch&&Valid(P.Plate);
  const int32 Display=Match?P.Plate:Row;
  const int32 VisibleRank=P.PlateRank(Display),VisibleStyle=Match?P.Lining:Style;
  const auto PlateColor=Tint(Display);
  const auto Acting=Match?Stats(P):Selected;
  const auto Detail=UndertowRack::Explain(Acting);
  const float Margin=X0/U,Top=Y0/U;
  Box(-Margin,-Top,451+Margin,720+2*Top,Ink);
  Box(451,-Top,829+Margin,83+Top,Card);
  Box(451,616,829+Margin,104+Top,Card);
  Box(36,45,68,5,PlateColor);
  Text(TEXT("ARMOR    /    FITTING ROOM"),36,66,17,PlateColor);
  Text(Name(Display),33,103,53,White);
  Text(VisibleRank?FString::Printf(TEXT("RANK  %02d    /    %s"),VisibleRank,StyleName(Display,VisibleStyle)):TEXT("PREVIEW   /   RANK 1"),36,180,19,PlateColor);
  Box(36,231,374,1,Line);
  Text(TEXT("TRIGGER"),36,251,15,Muted);
  Text(Detail.Trigger,36,277,16,White);
  Text(TEXT("EFFECT"),36,324,15,Muted);
  Text(Detail.Effect,36,350,16,White);
  Text(FString::Printf(TEXT("%.1f s    /    Recovery"),Acting.Delay),36,381,16,PlateColor);
  Box(36,439,374,1,Line);
  if(F.Deck.Dressed)F.Deck.Wardrobe.Draw(*HUD,F,*Canvas);
  else{
   Text(TEXT("GEAR NOTES"),36,462,15,Muted);
   Text(Detail.Use,36,490,16,White);
   Text(TEXT("Y  /  C    Preview operator outfits"),36,534,17,Mint);
   Text(TEXT("Trying a plate keeps your armor unchanged."),36,566,15,Muted);
  }
  Text(TEXT("RS   /   ARROWS   /   DRAG     Turn and tilt"),36,629,16,White);
  Text(TEXT("B   /   ESC     Back to armor"),36,666,18,PlateColor);
  Text(F.Deck.Dressed?TEXT("WORN PREVIEW"):Match?TEXT("EQUIPPED"):TEXT("PLATE DETAIL"),488,30,20,Match?Gold:White);
  Box(714,20,163,44,F.Deck.PlateZoom||F.Pointer.Over(714,20,163,44)?Line:Tile);
  Text(F.Deck.PlateZoom?TEXT("X / Z   Fit"):TEXT("X / Z   Zoom"),796,32,17,White,true);
  if(!F.Deck.Dressed&&Valid(P.Plate)){
   Box(889,20,211,44,Match||F.Pointer.Over(889,20,211,44)?Line:Tile);
   Text(Match?TEXT("LT / U   Preview"):TEXT("LT / U   Equipped"),994,32,17,Gold,true);
  }
  Text(FString::Printf(TEXT("%02d    /    %02d"),Display+1,Count),1182,32,19,PlateColor,true);
  for(int J=0;J<Count;++J)
   Box(490+J*39,651,31,6,J==Display?PlateColor:(!F.Deck.Dressed&&F.Pointer.Over(488+J*39,635,38,46))?Muted:Line);
  Text(F.Deck.Dressed?TEXT("LB / RB   or   Q / E     Browse outfits"):TEXT("LB / RB   or   Q / E     Browse armor"),490,671,15,Muted);
  Text(F.Deck.Dressed?TEXT("Y   /   C     Inspect plate"):TEXT("Y   /   C     Try on & outfits"),910,645,22,White);
  for(int J=0;J<4;++J){
   const float X=J&1?1246:485,Y=J&2?584:114;
   Box(X-(J&1?21:0),Y,22,2,PlateColor);
   Box(X,Y-(J&2?21:0),2,22,PlateColor);
  }
  return;
 }
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 Box(39,26,49,4,Mint);
 Text(TEXT("Armor"),37,37,43,White);
 Text(F.Proof.Active?TEXT("RANGE   /   PREVIEW"):F.Practice?TEXT("PRACTICE   /   UNSAVED"):F.Trek.Mode(F)?TEXT("CREW   /   EXPEDITION"):TEXT("CREW   /   CAMPAIGN"),205,56,16,Mint);
 Box(624,31,319,58,F.Pointer.Over(624,31,319,58)?Line:Tile);Box(624,86,319,3,Gold);
 Text(TEXT("RT / G    Armor shop"),644,36,20,Gold);
 Text(FString::Printf(TEXT("3D fitting     /     %d of 24 equipped"),P.Attire.Current.Worn),645,62,15,White);
 Text(FString(TEXT("SET  /  "))+(Valid(P.Plate)?Name(P.Plate):TEXT("None")),447,54,15,Tint(P.Plate));
 Text(FString::Printf(TEXT("LV %d     /     %d ALLOY"),P.Level,P.Alloy),1112,53,18,Gold,true);
 if(F.Trek.Mode(F)){
  Text(TEXT("R3 / I    Inspect & outfits"),40,106,16,Muted);
  Box(291,97,225,37,Tile);Box(291,97,4,37,Gold);
  Text(FString::Printf(TEXT("LT / L    Atelier    %d / 24"),Filigree::Size(P.InlayBag)),404,105,17,Gold,true);
 }else Text(TEXT("R3 / I    Inspect & outfits      D-pad or wheel    Select"),40,106,17,Muted);
 for(int I=0;I<Count;++I){
  const float X=40+(I%2)*244,Y=143+(I/2)*82;
  const int N=P.PlateRank(I);
  const bool Focus=Row==I,Worn=P.Plate==I,Seek=P.PlateOrder==I;
  const auto Hue=Tint(I);
  const bool Hover=!Offer.Open()&&F.Pointer.Over(X,Y,232,76);
  Box(X,Y,232,76,Focus?Hue:Hover?Tile:Card);
  if(Focus)Box(X+3,Y+3,226,70,Tile);
  Art(I,X+3,Y+1,73);
  Text(Name(I),X+78,Y+6,21,Focus?White:Hue);
  Text(N?FString::Printf(TEXT("Rank %d"),N):FString(TEXT("Unbuilt")),X+79,Y+33,16,Muted);
  if(Worn||Seek)Text(Worn?TEXT("WORN"):TEXT("ORDER"),X+157,Y+33,14,Worn?Mint:Gold);
  if(Seek&&Worn)Box(X+207,Y+39,13,6,Gold);
  for(int K=0;K<Cap;++K)Box(X+79+14*K,Y+58,11,5,K<N?Hue:Line);
 }
 Box(539,105,702,437,Card);Box(539,105,702,3,Accent);
 Text(Name(Row),561,128,36,White);
 Text(R?FString::Printf(TEXT("RANK %d     /     %.1fs RECOVERY"),R,Selected.Delay):
   FString::Printf(TEXT("RANK 1 PREVIEW     /     %.0fs RECOVERY"),Selected.Delay),562,179,17,Accent);
 Text(Info.Trigger,562,215,20,White);Text(Info.Effect,562,245,20,Accent);
 Text(Info.Use,562,278,17,Muted);
 Art(Row,1055,124,170);
 Box(562,311,655,1,Line);
 Text(R>=StyleRank?TEXT("LB  RB   /   Q  E      Preview lining"):TEXT("LININGS    /    Unlock at rank 3"),562,326,17,Muted);
 for(int I=0;I<3;++I){
  const bool Pick=I==Style;
  Box(562+222*I,359,211,39,Pick?Accent:Tile);
  Text(StyleName(Row,I),667+222*I,368,19,Pick?Ink:I&&R<StyleRank?Muted:White,true);
 }
 if(R<Cap){
  const int Goal=Need[R+1];
  Text(FString::Printf(TEXT("%d / %d parts    /    %s %d"),Pieces,Goal,R?TEXT("Next rank"):TEXT("Build rank"),R+1),562,418,19,White);
  Box(562,451,652,6,Line);Box(562,451,652*FMath::Min(1.f,float(Pieces)/Goal),6,Accent);
  auto Next=Build(Row,Style,R+1);
  FluxTalent::Armor(P,Next);
  FString Gain;
  if(!R)Gain=TEXT("First part grants ownership.");
  else if(Next.Reserve)Gain=FString::Printf(TEXT("Guard   %d%%  >  %d%%"),Selected.Reserve,Next.Reserve);
  else if(Next.Pace>Selected.Pace)Gain=FString::Printf(TEXT("Block   %d%%  >  %d%%      Speed +1%%"),Selected.Cut,Next.Cut);
  else Gain=FString::Printf(TEXT("Block   %d%%  >  %d%%"),Selected.Cut,Next.Cut);
  Text(Gain,562,475,18,Accent);
  Text(Cost?FString::Printf(TEXT("X / R    %s  %d Alloy"),R?TEXT("Upgrade"):TEXT("Craft"),Cost):
   FString::Printf(TEXT("Opens at level %d"),Gate[R+1]),944,475,18,Gold);
  if(!Cost)Text(TEXT("Parts carry forward."),944,502,16,Muted);
  else if(R==2)Text(TEXT("Unlocks both linings"),562,502,16,Muted);
 }else Text(TEXT("Fully reinforced    /    All linings unlocked"),562,453,21,Accent);
 Box(40,566,1201,69,Offer.Open()?Gold:Tile);
 if(Offer.Open()){
  Text(FString::Printf(TEXT("Spend %d Alloy on %s rank %d?     %d  >  %d remaining"),Offer.Cost,Name(Row),R+1,P.Alloy,P.Alloy-Offer.Cost),60,587,23,Ink);
  Box(837,570,193,61,Ink);Box(1039,570,194,61,Ink);
  Text(TEXT("A / ENTER   Confirm"),933,589,17,Gold,true);
  Text(TEXT("B / ESC   Cancel"),1136,589,17,White,true);
 }else{
  Text(FString::Printf(TEXT("ORDER   /   %s     %d clear%s"),Name(P.PlateOrder),3-P.PlatePhase,P.PlatePhase==2?TEXT(""):TEXT("s")),58,579,17,Gold);
  Text(TEXT("One part per clear. Two every fifth."),58,605,16,Muted);
  FString Hint=Notice;
  if(Hint.IsEmpty())Hint=F.Proof.Active?TEXT("Range preview only. Armor effects are off here."):
   F.Practice?TEXT("Practice gear stays here. Craft and order in the campaign."):
   R?TEXT("Switching cancels active effects. Recovery time carries over."):
     TEXT("Choose an order for a guaranteed delivery or craft it now.");
  Text(Hint,529,588,18,White);
 }
 if(!Offer.Open()){
  Box(40,650,342,46,F.Pointer.Over(40,650,342,46)?Tile:Card);
  Box(1070,650,171,46,F.Pointer.Over(1070,650,171,46)?Tile:Card);
  Text(F.Proof.Active?TEXT("PREVIEW ONLY"):P.Plate==Row&&P.Lining==Style?TEXT("A / ENTER    Remove"):
    !R?TEXT("A / ENTER    Inspect"):P.Plate==Row?TEXT("A / ENTER    Apply lining"):TEXT("A / ENTER    Equip"),56,663,18,Mint);
  if(!F.Practice&&!F.Proof.Active){
   Box(398,650,321,46,F.Pointer.Over(398,650,321,46)?Tile:Card);
   Box(740,650,307,46,F.Pointer.Over(740,650,307,46)?Tile:Card);
   Text(P.PlateOrder==Row?TEXT("Y / C    Cancel order"):TEXT("Y / C    Place order"),411,663,18,White);
   Text(R?TEXT("X / R    Reinforce"):TEXT("X / R    Craft"),754,663,18,White);
  }
  Text(TEXT("B / ESC    Crew"),1090,663,18,White);
 }
}

void FFluxArmor::Status(AFluxHUD* HUD,const AField& F,UCanvas* Canvas) const
{
 if(!F.P||F.Proof.Active||!HUD||!Canvas||F.Wait>0||F.Dead||F.Clear)return;
 Kit.Draw(*HUD,F,*Canvas);
 const int I=F.P->Plate;
 if(!UndertowPlate::Valid(I))return;
 const auto S=Stats(*F.P);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float Y=Canvas->SizeY/U-((F.PowerTime>0||F.Mobility.Launch)?259.f:229.f);
 const auto Color=Tint(I);
 const float Pulse=Flash/.46f;
 const FLinearColor Dark(.003f+.048f*Pulse,.011f+.075f*Pulse,.023f+.095f*Pulse,.92f);
 HUD->DrawRect(Dark,30*U,Y*U,310*U,34*U);
 if(auto* T=UndertowRack::Image(I))HUD->DrawTexture(T,34*U,(Y+1)*U,31*U,31*U,0,0,1,1);
 FluxText(Canvas,Name(I),71*U,(Y+6)*U,17*U,Color);
 FString State;
 if(Flash>0&&LastBlock>0)State=FString::Printf(TEXT("Blocked %.0f"),LastBlock);
 else if(Reserve>0)State=FString::Printf(TEXT("Guard %.0f    %.1fs"),Reserve,Life);
 else if(Life>0)State=FString::Printf(TEXT("Active    %.1fs"),Life);
 else if(Cool>0)State=FString::Printf(TEXT("Ready in %.1fs"),Cool);
 else if(I==UndertowPlate::Ballast)State=Braced>=S.Brace?TEXT("Braced"):TEXT("Aim to brace");
 else State=TEXT("Ready");
 FluxText(Canvas,State,171*U,(Y+6)*U,17*U,FLinearColor(.92f,.98f,1));
 const float Ratio=Life>0?Life/Current.Life:Cool>0?1-Cool/S.Delay:
  I==UndertowPlate::Ballast?Braced/S.Brace:1;
 HUD->DrawRect(Color,30*U,(Y+31)*U,310*U*FMath::Clamp(Ratio,0.f,1.f),3*U);
 // A local health-bar accent doubles as the mitigation signal at low audio
 // volumes. No full-screen flash or camera motion is added.
 if(Flash>0)HUD->DrawRect(Color,30*U,(Canvas->SizeY-116*U),5*U,88*U*Pulse);
}
