#include "SpellLoom.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "GameFramework/PlayerController.h"

const TCHAR* FSpellLoom::Piece(int Row,int Col)
{
 static const TCHAR* const Names[3][3]={
  {TEXT("Mooring"),TEXT("Backline"),TEXT("Far point")},
  {TEXT("Hip fire"),TEXT("Sighted"),TEXT("Double tap")},
  {TEXT("Riptide"),TEXT("Feed belt"),TEXT("Light cut")}
 };
 return Row>=0&&Row<3&&Col>=0&&Col<3?Names[Row][Col]:TEXT("None");
}
FString FSpellLoom::Name(int Code)
{
 if(!Code||!SpellLoom::Valid(Code))return TEXT("None");
 return FString::Printf(TEXT("%s  /  %s  /  %s"),Piece(0,SpellLoom::Piece(Code,0)),Piece(1,SpellLoom::Piece(Code,1)),Piece(2,SpellLoom::Piece(Code,2)));
}
void FSpellLoom::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 if((!F.Trek.Mode(F)&&!F.Proof.Exercise.Isolated(F))||Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
    Tap(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)){
  Board.Active=false;Note.Reset();return;
 }
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up));
 if(DX||DY){Board.Move(DX,DY);Note.Reset();return;}
 if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)){Board.Match();Note.Reset();return;}
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){
  Board.Draft=0;Note=TEXT("Press A or Enter to remove the equipped set.");return;
 }
 if(!Accept&&!PC.WasInputKeyJustPressed(EKeys::Enter))return;
 if(!SpellLoom::Owned(*F.P,Board.Draft)){
  Note=FString::Printf(TEXT("Preview only. Keep wins needed    %d / %d    or change the locked pieces."),SpellLoom::Keeps(*F.P),SpellLoom::Required(Board.Draft));
  return;
 }
 if(SpellLoom::Worn(*F.P)==Board.Draft){Note=TEXT("Already equipped.");return;}
 F.P->LoomCode=Board.Draft;Change(F);
 Board.Active=false;
 if(F.Proof.Exercise.Isolated(F)){
  FluxSoundAtGain(F.GetWorld(),573,.54f);return;
 }
 // Recreate comparisons without changing the selected loadout label.
 const int Tag=F.Builds.Tag;
 F.Builds.Refresh(F);F.Builds.Tag=Tag;
 F.Builds.Notice=Board.Draft?FString(TEXT("Spell Loom equipped    /    "))+Name(Board.Draft):TEXT("Spell Loom unequipped.");
 F.Store();FluxSoundAtGain(F.GetWorld(),573,.63f);
}

void FSpellLoom::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 if(!F.P)return;
 const auto& P=*F.P;
 const int Keeps=SpellLoom::Keeps(P),Worn=SpellLoom::Worn(P),Draft=Board.Draft;
 const int Full=SpellLoom::Whole(Draft);
 const int Required=SpellLoom::Required(Draft);
 const bool Ready=Required<=Keeps;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float Left=(C.SizeX-1280.f*U)*.5f,Top=(C.SizeY-720.f*U)*.5f;
 const FLinearColor Deep(.003f,.009f,.019f),Card(.013f,.031f,.057f),Shade(.007f,.019f,.034f);
 const FLinearColor White(.94f,.99f,1),Mid(.51f,.68f,.80f),Line(.077f,.145f,.203f);
 const FLinearColor Accent[3]={{.17f,.94f,.79f},{1.f,.60f,.18f},{.75f,.57f,1.f}};
 const FLinearColor Mint=Accent[0],Gold=Accent[1];
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){Hud.DrawRect(Color,Left+X*U,Top+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Color){FluxText(&C,S,Left+X*U,Top+Y*U,Size*U,Color);};
 auto Center=[&](const FString& S,float X,float Y,float Size,FLinearColor Color){
  FluxText(&C,S,Left+X*U,Top+Y*U,Size*U,Color,true);
 };
 Box(0,0,1280,720,Deep);
 Text(TEXT("Spell Loom"),42,23,39,White);
 Text(F.Proof.Exercise.Isolated(F)?TEXT("REHEARSAL    /    SESSION ONLY"):TEXT("EXPEDITION    /    LOADOUTS"),311,26,16,Mint);
 Text(FString(TEXT("Worn     "))+Name(Worn),311,50,18,Mid);
 Text(FString::Printf(TEXT("%d / 9   PIECES"),SpellLoom::Count(Keeps)),976,25,19,White);
 Text(Keeps<4?FString::Printf(TEXT("Next unlock   /   Keep %d"),Keeps+1):FString(TEXT("All three sets collected")),976,51,16,Mid);
 Box(42,84,1196,1,Line);
 Text(TEXT("HOW TO PLAY"),45,111,17,Mint);
 Text(TEXT("Deal spell damage."),45,142,18,White);
 Text(TEXT("Within 7s, land"),45,169,18,White);
 Text(TEXT("the listed shot."),45,193,18,White);
 Text(TEXT("6s cooldown"),45,221,16,Mid);
 static TStrongObjectPtr<UTexture2D> Pics[3];
 static bool Checked[3]={};
 static const TCHAR* const Family[]={TEXT("TIDEBREAK"),TEXT("CARTRIDGE"),TEXT("GLASS STAR")};
 static const TCHAR* const Bonus[]={TEXT("3 m radius"),TEXT("+6 mana"),TEXT("2nd cut at 50%")};
 static const TCHAR* const Order[]={TEXT("01   ANCHOR"),TEXT("02   SHOT"),TEXT("03   EFFECT")};
 static const TCHAR* const Purpose[]={TEXT("Line starts here"),TEXT("Line ends on hit"),TEXT("Along the line")};
 const int Damage=SpellLoom::Cut(P.Level);
 const FString Info[3][3]={
  {TEXT("Where the spell hit"),TEXT("Where you cast"),TEXT("Up to 4 m past the spell hit")},
  {TEXT("Fire without using sights"),TEXT("Hit while aiming down sights"),TEXT("Hit with two separate shots")},
  {TEXT("Stun 3 regular foes for 0.65s"),
   FString::Printf(TEXT("Refill up to %d in the magazine"),SpellLoom::Rounds(P.Magazine())),
   FString::Printf(TEXT("%d damage, seeks a bystander"),Damage)}
 };
 for(int I=0;I<3;++I){
  const float Y=254+I*80;
  if(I==Board.Row){Box(42,Y,4,72,Mint);Box(46,Y,175,72,Card);}
  Text(Order[I],56,Y+12,19,I==Board.Row?Mint:White);
  Text(Purpose[I],56,Y+41,17,Mid);
 }
 for(int K=0;K<3;++K){
  const float X=233+338*K;
  const auto Tint=Accent[K];
  auto& Icon=Pics[K];
  if(!Checked[K]){
   Checked[K]=true;
   Icon.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Loom%d.png"),K+1)));
  }
  Box(X,96,329,150,Shade);
  if(Icon.IsValid())Hud.DrawTexture(Icon.Get(),Left+(X+12)*U,Top+96*U,305*U,117*U,0,0,1,1);
  else Center(Family[K],X+164,133,26,Tint);
  Box(X,212,329,34,Full==K?Tint:Card);
  Text(Family[K],X+12,220,16,Full==K?Deep:Tint);
  Text(Bonus[K],X+178,220,16,Full==K?Deep:White);
  for(int I=0;I<3;++I){
   const int Need=SpellLoom::Need(I,K);
   const bool Selected=K==SpellLoom::Piece(Draft?Draft:1,I);
   const bool Focus=I==Board.Row&&Selected;
   const bool Missing=Need>Keeps;
   const float Y=254+I*80;
   Box(X,Y,329,72,Focus?White:Selected&&Draft?Tint:Line);
   Box(X+(Focus?3:1),Y+(Focus?3:1),Focus?323:327,Focus?66:70,Selected&&Draft? (Focus?Tint:FLinearColor(.04f,.09f,.13f)):Shade);
   const auto Face=Focus&&Draft?Deep:Selected&&Draft?Tint:White;
   Text(Piece(I,K),X+14,Y+10,21,Face);
   if(Missing)Text(FString::Printf(TEXT("KEEPS  %d/%d"),Keeps,Need),X+216,Y+13,16,Focus&&Draft?Deep:Gold);
   else if(Selected&&Draft)Text(TEXT("PICKED"),X+238,Y+13,16,Face);
   Text(Info[I][K],X+14,Y+40,16,Focus&&Draft?Deep:Mid);
  }
 }
 Box(42,500,1196,110,Card);Box(42,500,5,110,Ready?Mint:Gold);
 Text(Draft?Name(Draft):FString(TEXT("Remove Spell Loom")),61,512,22,White);
 Text(!Ready?TEXT("LOCKED"):Draft==Worn?TEXT("WORN"):TEXT("PREVIEW"),1086,514,17,Ready?Mint:Gold);
 FString Detail=TEXT("No effects. Press left or right to preview pieces.");
 if(Draft){
  if(Full==0)Detail=TEXT("TIDEBREAK   /   Wider stun lane   /   3 m radius instead of 1.6 m   /   Needs a clear path");
  else if(Full==1)Detail=TEXT("CARTRIDGE   /   Restore up to 6 mana when you refill the magazine   /   Needs a clear path");
  else if(Full==2)Detail=TEXT("GLASS STAR   /   Cut a second enemy for half damage   /   1.6 m radius   /   Needs a clear path");
  else Detail=SpellLoom::Piece(Draft,2)==1?TEXT("Mix   /   Match a full column for a bonus   /   Needs a clear path and an unfilled magazine"):
    TEXT("Mix   /   Match a full column for a bonus   /   1.6 m radius   /   Needs a clear path");
 }
 Text(Detail,61,547,18,Full<0?Mid:Accent[Full]);
 const FString Call=!Note.IsEmpty()?Note:!Ready?FString::Printf(TEXT("Required keep wins    %d    /    Preview any piece freely."),Required):
   F.Proof.Exercise.Isolated(F)?TEXT("Try your unlocked pieces here. Leaving the range restores your original set."):
   TEXT("A line connects your anchor to the gun hit. Equipping clears a primed line. Save builds in Loadouts.");
 Text(Call,61,577,17,!Ready?Gold:White);
 Text(TEXT("D-pad / Arrows   Pick"),45,634,18,White);
 Text(TEXT("Y / C   Match set"),315,634,18,White);
 Text(TEXT("X / R   Clear"),540,634,18,Mid);
 Text(TEXT("A / Enter   Equip"),745,634,18,Ready?Mint:Mid);
 Text(TEXT("B / Esc   Cancel"),1049,634,18,White);
 Text(TEXT("One piece from each row    /    Keep wins count across all Expedition chapters    /    Free changes"),45,677,16,Mid);
}
