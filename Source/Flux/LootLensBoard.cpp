#include "LootLens.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace FluxLootLens
{
 namespace Shelf
 {
  using Button=GunLegacy::FBox2;
  static constexpr Button RowBox(int Index){return {50,136+42.f*Index,508,39};}
  static constexpr Button Apply{641,622,317,50},Exit{969,622,261,50},Action{50,622,274,50},Show{335,622,295,50};
  static constexpr Button Revert{1004,66,226,42},Previous{952,360,120,33},Next{1081,360,143,33};
  static constexpr Button Lose{321,387,309,53},Stay{650,387,309,53};
  static constexpr int Rows=4;
  struct FFeed
  {
   int Indices[VaultTrail::Limit]{};
   int Found=0,Matched=0,Hidden=0;
   FFeed(const UFluxSave& P,FPolicy Plan,bool Only){
    for(int I=0;I<FMath::Min(VaultTrail::Limit,P.Findings.Count);++I){
     const auto* Entry=P.Findings.At(I);
     if(!Entry||Entry->Id<0||Entry->Id>=P.GunCount())continue;
     const auto Decision=Check(P,Plan,*Entry);
     if(Decision.Active())++Matched;
     if(Decision.Quieted)++Hidden;
     if(!Only||Decision.Active())Indices[Found++]=I;
    }
   }
   int Pages()const{return FMath::Max(1,(Found+Rows-1)/Rows);}
  };
  static const TCHAR* Label(int I){
   return I==0?TEXT("Drop notices"):I==1?TEXT("Cross-training"):I==2?TEXT("Rarity floor"):
    I==3+Threshold?TEXT("At or above floor"):Reason(I-3);
  }
  static const TCHAR* Note(int I,FPolicy Plan){
   switch(I){
    case 0:
     return Plan.Mode==Classic?TEXT("Usual drop notices. Highlights are off."):Plan.Mode==Quiet?
      TEXT("Skip only plain, unmatched enemy repeats."):TEXT("A star marks finds that match any rule.");
    case 1:return TEXT("XP goes to the item in this slot at payout.");
    case 2:return Plan.Has(Threshold)?TEXT("Highlights the selected grade or better."):TEXT("Turn on the final rule to use this grade.");
    case 3+Discovery:return TEXT("The first copy of a weapon stays yours.");
    case 3+Quality:return TEXT("A repeat gun moved up in rarity.");
    case 3+Affix:return TEXT("A repeat improved either trait value.");
    case 3+Marked:return TEXT("A pinned Isles goal or the Forge focus.");
    case 3+Affinity:return TEXT("A weapon suited to your current class.");
    case 3+Patron:return TEXT("Your held gun or an Armory favorite.");
    case 3+Ordered:return TEXT("A specific order you placed was filled.");
    default:return TEXT("Matches based on rarity after the drop.");
   }
  }
  static FString Progress(const UFluxSave& P,int Route,int Id){
   if(Route==Firearm&&P.GunXP.IsValidIndex(Id)){
    const int Left=P.GunNextXP(Id)-P.GunXP[Id];
    return Left<=0?FString(TEXT("Full")):FString::Printf(TEXT("MK %d     /     %d XP to next"),P.GunLevel(Id),Left);
   }
   if(Route==Edge&&EdgeLaw::Valid(Id)){
    const int XP=P.Edges.Marks(EdgeLaw::Family(Id)),N=EdgeLaw::Points(XP);
    return N==EdgeLaw::LastRank?FString(TEXT("All skill points earned")):
     FString::Printf(TEXT("Rank %d     /     %d XP to next"),N,EdgeLaw::Ranks[N]-XP);
   }
   if((Route==One||Route==Two)&&Id>=0&&Id<P.SchoolCount)
    return FString::Printf(TEXT("MK %d     /     %d XP to next"),P.SpellMK(Id),P.SpellNeed(Id)-P.SpellProgress(Id));
   return TEXT("Choose a slot to start");
  }
 }
 void FBoard::Start(AField& F){
  *this=FBoard{};
  if(!F.P||F.Proof.Active||F.Practice)return;
  Open=true;Owner=F.P.Get();Draft=Original=F.P->Priorities.Read();
  FluxSound(F.GetWorld(),13);
 }
 bool FBoard::Handle(AField& F,APlayerController& PC){
  if(!Open)return false;
  if(!F.P||F.P.Get()!=Owner.Get()||!F.P->Priorities.Read().Same(Original)||F.Practice||F.Proof.Active){
   *this=FBoard{};return true;
  }
  auto& P=*F.P;
  const auto& M=F.Pointer;
  auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
  auto Held=[&](FKey K){return PC.IsInputKeyDown(K);};
  if(F.Rejoin.BlockPad){Pad=false;Move={};}
  else if(!Held(EKeys::Gamepad_DPad_Up)&&!Held(EKeys::Gamepad_DPad_Down)&&!Held(EKeys::Gamepad_DPad_Left)&&!Held(EKeys::Gamepad_DPad_Right)&&
    !Held(EKeys::Gamepad_FaceButton_Bottom)&&!Held(EKeys::Gamepad_FaceButton_Left)&&!Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::Gamepad_FaceButton_Right)&&
    !Held(EKeys::Gamepad_LeftShoulder)&&!Held(EKeys::Gamepad_RightShoulder)&&!Held(EKeys::Gamepad_Special_Right))Pad=true;
  auto Button=[&](FKey K){return Pad&&Tap(K);};
  auto Close=[&](){*this=FBoard{};FluxSound(F.GetWorld(),13);};
  const bool Back=Tap(EKeys::Escape)||Tap(EKeys::Tab)||Tap(EKeys::I)||Tap(EKeys::RightMouseButton)||
    Button(EKeys::Gamepad_Special_Right)||Button(EKeys::Gamepad_FaceButton_Right);
  const bool Accept=Tap(EKeys::SpaceBar)||Tap(EKeys::Enter)||Button(EKeys::Gamepad_FaceButton_Bottom);
  if(!Neutral){
   Neutral=!Held(EKeys::SpaceBar)&&!Held(EKeys::Enter)&&!Held(EKeys::Escape)&&!Held(EKeys::Tab)&&!Held(EKeys::F);
   return true;
  }
  if(Ask){
   if(Back||Shelf::Stay.Click(M)){Ask=false;Neutral=false;Pad=false;return true;}
   if(Accept||Shelf::Lose.Click(M))Close();
   return true;
  }
  if(Back||Shelf::Exit.Click(M)){
   if(!Dirty()){Close();return true;}
   Ask=true;Neutral=false;Pad=false;Move={};return true;
  }
  const int Step=Move.Flick(F.PadFeel.MoveRaw.X,F.PadFeel.MoveRaw.Y,!Pad);
  const int DX=int(Tap(EKeys::Right)||Step==1||Button(EKeys::Gamepad_DPad_Right))-int(Tap(EKeys::Left)||Step==-1||Button(EKeys::Gamepad_DPad_Left));
  const int DY=int(Tap(EKeys::Down)||Step==-2||Button(EKeys::Gamepad_DPad_Down)||Tap(EKeys::MouseScrollDown))-int(Tap(EKeys::Up)||Step==2||Button(EKeys::Gamepad_DPad_Up)||Tap(EKeys::MouseScrollUp));
  const int Page=int(Tap(EKeys::E)||Button(EKeys::Gamepad_RightShoulder)||Shelf::Next.Click(M))-int(Tap(EKeys::Q)||Button(EKeys::Gamepad_LeftShoulder)||Shelf::Previous.Click(M));
  if(Page){Offset=Shift(Offset+Page,Shelf::FFeed(P,Draft,OnlyMatches).Pages());return true;}
  if(Button(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||Shelf::Show.Click(M)){
   OnlyMatches=!OnlyMatches;Offset=0;return true;
  }
  if(DY){Row=Shift(Row+DY,Rules);FluxSound(F.GetWorld(),13);return true;}
  if(Button(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::F)||Shelf::Apply.Click(M)){
   if(!Dirty())Status=TEXT("No changes to apply.");
   else if(P.ReadOnly()||!P.Priorities.Write(Draft))Status=TEXT("Read only.");
   else{
    Original=Draft;F.Store();
    Status=F.SaveFail?TEXT("Session only. Save failed."):TEXT("Saved to this character.");
    FluxSound(F.GetWorld(),6);
   }
   Until=F.Clock+2.6f;return true;
  }
  const bool Undo=Tap(EKeys::Home)||Button(EKeys::Gamepad_RightThumbstick)||Shelf::Revert.Click(M);
  if(Undo){Draft=Original;Offset=0;Until=0;return true;}
  if(P.ReadOnly())return true;
  int ShiftBy=DX?DX:Accept||Shelf::Action.Click(M)?1:0;
  if(M.Pressed)for(int I=0;I<Rules;++I)if(Shelf::RowBox(I).Click(M)){
   if(M.X<317&&Row!=I){Row=I;return true;}
   Row=I;ShiftBy=M.X<372&&M.X>=317?-1:1;break;
  }
  if(ShiftBy){
   Draft.Set(Row,ShiftBy);
   Offset=0;Until=0;FluxSound(F.GetWorld(),13);
  }
  return true;
 }
 void FBoard::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const{
  if(!Open||!F.P||!Draft.Sane())return;
  const auto& P=*F.P;
  const auto& M=F.Pointer;
  const auto& S=P.Priorities;
  const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
  const float X=(C.SizeX-U*1280)*.5f,Y=(C.SizeY-U*720)*.5f;
  const FLinearColor Ink(.004f,.009f,.017f),Dark(.009f,.022f,.038f),Tile(.017f,.044f,.069f),Strip(.024f,.075f,.106f),
    Muted(.085f,.172f,.222f),Fog(.52f,.68f,.77f),White(.94f,.986f,1),Mint(.19f,.98f,.82f),Gold(1,.69f,.238f);
  auto Fill=[&](float A,float B,float W,float Height,FLinearColor Color){
   H.DrawRect(Color,X+A*U,Y+B*U,W*U,Height*U);
  };
  auto Word=[&](const FString& Text,float A,float B,float W,float Size,FLinearColor Color,bool Center=false){
   const float Pixel=FMath::Min(Size,W*Size/FMath::Max(1.f,FluxTextWidth(Text,Size)));
   FluxText(&C,Text,X+(A+(Center?.5f*W:0.f))*U,Y+(B+.48f*(Size-Pixel))*U,Pixel*U,Color,Center);
  };
  auto Action=[&](Shelf::Button Box,const FString& Caption,FLinearColor FG,FLinearColor BG){
   const bool Hot=Box.Hot(M);
   Fill(Box.X,Box.Y,Box.W,Box.H,Hot?White:BG);
   Word(Caption,Box.X+9,Box.Y+Box.H*.5f-11,Box.W-18,18,Hot?Ink:FG,true);
  };
  H.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
  Fill(0,0,1280,720,Dark);
  Fill(50,39,1180,2,Mint);
  Word(TEXT("VAULT   /   LOOT PRIORITIES"),50,68,476,32,White);
  Word(F.Clock<Until?Status:P.ReadOnly()?FString(TEXT("Read only")):Dirty()?FString(TEXT("Changes pending")):FString(TEXT("Current settings")),567,75,400,20,Dirty()?Gold:Mint,true);
  Action(Shelf::Revert,TEXT("R3 / Home   Undo"),Fog,Tile);
  for(int I=0;I<Rules;++I){
   const auto Box=Shelf::RowBox(I);
   const bool Active=Row==I,Hot=Box.Hot(M),Set=I<3||Draft.Has(I-3);
   const FLinearColor Type=Active||Hot?Ink:Set?Mint:Fog;
   Fill(Box.X,Box.Y,Box.W,Box.H,Active?Mint:Hot?White:I<3?Strip:Tile);
   Word(Shelf::Label(I),Box.X+13,Box.Y+7,238,20,Active||Hot?Ink:White);
   const TCHAR* Value=I==0?ModeLabel(Draft.Mode):I==1?RouteLabel(Draft.Study):I==2?P.GradeText(Draft.Floor):Set?TEXT("On"):TEXT("Off");
   Word(Value,Box.X+305,Box.Y+7,160,19,Type,true);
   Word(TEXT("<"),Box.X+274,Box.Y+7,24,19,Type,true);
   Word(TEXT(">"),Box.X+465,Box.Y+7,24,19,Type,true);
  }
  const int Id=Subject(P,Draft.Study);
  const int Credit=Fix(S.Credit,Complete-1);
  Fill(578,136,652,209,Tile);
  Word(TEXT("CROSS-TRAINING"),597,150,216,18,Gold);
  Word(FString::Printf(TEXT("%d PAID"),S.Awards),1037,150,174,16,Fog,true);
  Word(Draft.Study==Off?FString(TEXT("Keep standard rewards")):Recipient(P,Draft.Study,Id),597,181,385,25,White);
  Word(Draft.Study?FString::Printf(TEXT("+%d XP"),ClearPrice(Draft.Study)):FString(TEXT("Off")),1000,181,207,23,Draft.Study?Mint:Fog,true);
  Word(Shelf::Progress(P,Draft.Study,Id),597,216,366,17,Fog);
  Word(FString::Printf(TEXT("%d / 4  CREDITS"),Credit),997,216,211,17,Gold,true);
  for(int I=0;I<Complete;++I)Fill(598+155*I,249,147,7,I<Credit?Gold:Muted);
  Word(Draft.Study?TEXT("Each repeat gun from an ordinary enemy gives 1 credit."):TEXT("Turn on cross-training to use repeat enemy drops."),597,267,615,18,White);
  Word(TEXT("Earn 2 for unchanged traits and rarity. At 4, gain XP."),597,300,615,18,Fog);
  const Shelf::FFeed Feed(P,Draft,OnlyMatches);
  const int Page=FMath::Clamp(Offset,0,Feed.Pages()-1);
  Word(FString::Printf(TEXT("PREVIEW   %d MATCHED   /   %d QUIET"),Feed.Matched,Feed.Hidden),579,366,368,17,Mint);
  Action(Shelf::Previous,TEXT("LB / Q   Prev"),Fog,Tile);Action(Shelf::Next,TEXT("RB / E    Next"),Fog,Tile);
  for(int I=0;I<Shelf::Rows;++I){
   const float B=403+I*40;
   Fill(578,B,652,38,I%2?Tile:Strip);
   if(Page*Shelf::Rows+I>=Feed.Found)continue;
   const auto* Item=P.Findings.At(Feed.Indices[Page*Shelf::Rows+I]);
   const auto Match=Check(P,Draft,*Item);
   const auto Hue=P.GradeColor(Item->NewGrade);
   Fill(578,B,6,38,Hue);
   Word(P.Gun(Item->Id).Name,597,B+7,269,19,White);
   Word(P.GradeText(Item->NewGrade),880,B+8,120,17,Hue);
   Word(Match.Active()?Reason(Match.Label):Match.Quieted?TEXT("Quiet"):TEXT("Usual"),999,B+7,217,17,Match.Active()?Mint:Fog,true);
  }
  if(!Feed.Found){
   Word(OnlyMatches?TEXT("No matches. Try other rules."):TEXT("No gun receipts this session."),592,464,625,22,Fog,true);
  }
  Word(Shelf::Note(Row,Draft),581,576,647,19,Gold);
  Action(Shelf::Action,TEXT("A / Enter    Change"),White,Strip);
  Action(Shelf::Show,OnlyMatches?TEXT("X / R    Show all"):TEXT("X / R    Matches only"),White,Strip);
  Action(Shelf::Apply,TEXT("Y / F    Apply"),Dirty()?Ink:Fog,Dirty()?Mint:Tile);
  Action(Shelf::Exit,TEXT("B / Esc    Back"),White,Strip);
  Word(TEXT("D-pad / arrows    Move and change       /       Rules affect notices only. You keep every weapon."),50,687,1180,16,Fog,true);
  if(!Ask)return;
  H.DrawRect(FLinearColor(0,0,0,.8f),0,0,C.SizeX,C.SizeY);
  Fill(295,252,690,219,Tile);
  Word(TEXT("Discard your changes?"),315,284,650,30,White,true);
  Word(TEXT("The current settings will stay in effect."),315,337,650,20,Fog,true);
  Action(Shelf::Lose,TEXT("A / Enter    Discard"),White,Dark);
  Action(Shelf::Stay,TEXT("B / Esc    Keep editing"),Ink,Mint);
 }
}
