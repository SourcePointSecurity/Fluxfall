#include "GuardianHeart.h"
#include "Field.h"
#include "IsleRun.h"
#include "Type.h"
#include "AudioFX.h"
#include "ImageUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StrongObjectPtr.h"

namespace GuardianHeart
{
 UTexture2D* Seal(int Id)
 {
  static TStrongObjectPtr<UTexture2D> Pictures[Beasts];
  static bool Tried[Beasts]={};
  if(!Valid(Id))return nullptr;
  if(!Tried[Id]){
   Tried[Id]=true;
   const auto Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("GuardianHeart%d.png"),Id);
   if(FPaths::FileExists(Path))Pictures[Id].Reset(FImageUtils::ImportFileAsTexture2D(Path));
  }
  return Pictures[Id].Get();
 }
 void FMenu::Show(const UFluxSave& P)
 {
  *this=FMenu{};
  Open=true;
  const int Code=P.Isles.Heart;
  if(Code&&Allowed(P.Isles.Tokens,Code)){Pick=Beast(Code);Mend=Healing(Code);}
  else for(int I=0;I<Beasts;++I)if(Marks(P.Isles.Tokens,I)>0){Pick=I;break;}
 }
 void FMenu::Select(int Id)
 {
  if(!Valid(Id))return;
  Pick=Id;Timer=0;
 }
 bool FMenu::Read(AField& F,APlayerController& PC,float Dt)
 {
  if(!Open||!F.P)return false;
  Timer+=Dt;
  auto& Book=F.P->Isles;
  auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
  const auto& M=F.Pointer;
  if(!Rearmed){
   if(M.Pressed||PC.IsInputKeyDown(EKeys::LeftMouseButton))return true;
   for(const auto& K:{EKeys::Gamepad_RightThumbstick,EKeys::R,EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter,
    EKeys::Gamepad_FaceButton_Left,EKeys::X,EKeys::Gamepad_FaceButton_Right,EKeys::Escape})if(PC.IsInputKeyDown(K))return true;
   Rearmed=true;return true;
  }
  const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||M.Hit(934,622,275,58);
  const bool Clear=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::X)||M.Hit(608,622,307,58);
  const bool Use=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||PC.WasInputKeyJustPressed(EKeys::SpaceBar)||M.Hit(64,622,525,58);
  if(Back||Clear||Use){
   const int Chosen=Clear?0:Form(Pick,Mend);
   if(!Back){
    if(Clear&&Use)return true;
    if(!Allowed(Book.Tokens,Chosen)||F.P->ReadOnly()){FluxSoundAtGain(F.GetWorld(),1438,.5f);return true;}
    if(Book.Heart!=Chosen){
     Book.Heart=Chosen;F.IsleRun.Heart.Bind(F);F.Store();
     FluxSoundAtGain(F.GetWorld(),Chosen?1537+Pick:13,.57f);
    }
   }
   F.IsleRun.Neutral=false;F.IsleRun.Held=0;
   F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
   Open=false;return true;
  }
  const int Change=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-
   int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
  if(Change){Select((Pick+Beasts+Change)%Beasts);FluxSoundAtGain(F.GetWorld(),13,.38f);return true;}
  for(int I=0;I<Beasts;++I)if(M.Hit(64+387*I,113,370,205)){Select(I);return true;}
  if(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||Tap(EKeys::Gamepad_FaceButton_Top,EKeys::V)){
   Mend=!Mend;Timer=0;return true;
  }
  for(int I=0;I<2;++I)if(M.Hit(64,348+108*I,336,98)){Mend=I!=0;Timer=0;return true;}
  return true;
 }
 void FMenu::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
 {
  if(!Open||!F.P||!Valid(Pick))return;
  const auto& P=*F.P;
  const auto& M=F.Pointer;
  const int Earned=Marks(P.Isles.Tokens,Pick),Tier=Level(Earned);
  const int Code=Form(Pick,Mend),K=Code-1;
  const bool Can=Allowed(P.Isles.Tokens,Code);
  const FLinearColor Ink(.003f,.009f,.019f),Navy(.011f,.025f,.042f),Blue(.020f,.054f,.081f),Sky(.083f,.24f,.31f),
    Gold(1,.652f,.183f),White(.927f,.98f,1),Muted(.52f,.699f,.801f),Rust(.87f,.335f,.181f);
  const FLinearColor Hue[]={FLinearColor(.166f,.937f,.783f),FLinearColor(1.f,.43f,.213f),FLinearColor(.274f,.71f,1)};
  const auto Accent=Hue[Pick];
  const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),X=(C.SizeX-1280*U)*.5f,Y=(C.SizeY-720*U)*.5f;
  auto Box=[&](float A,float B,float W,float H,FLinearColor Color){Hud.DrawRect(Color,X+A*U,Y+B*U,W*U,H*U);};
  auto Label=[&](const FString& Str,float A,float B,float H,FLinearColor Color,bool Mid=false){
   FluxText(&C,Str,X+A*U,Y+B*U,U*H,Color,Mid);
  };
  Hud.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
  Box(0,0,1280,4,Gold);
  Label(TEXT("BRASS ISLES      /      PVE EXPEDITION"),64,19,15,Gold);
  Label(TEXT("Guardian Hearts"),62,41,44,White);
  Label(TEXT("Left / Right    Choose a guardian"),883,33,18,White);
  Label(TEXT("Up / Down    Choose a power"),883,64,17,Muted);
  for(int I=0;I<Beasts;++I){
   const float L=64+I*387;
   const bool Selected=I==Pick;
   const bool Worn=Beast(P.Isles.Heart)==I;
   const int Credit=Marks(P.Isles.Tokens,I),Band=Level(Credit),Goal=Next(Credit);
   Box(L,113,370,205,Selected?Blue:M.Over(L,113,370,205)?Sky:Navy);
   Box(L,113,370,Selected?4.f:1.f,Selected?Hue[I]:Sky);
   if(auto* Texture=Seal(I)){
    const float Bob=F.Tune[6]>.5f&&Selected?2.45f*FMath::Sin(3*Timer):0;
    Hud.DrawTexture(Texture,X+(L+9)*U,Y+(144+Bob)*U,142*U,142*U,0,0,1,1);
   }
   Label(ANSI_TO_TCHAR(BrassIsles::Names[I]),L+166,138,16,Hue[I]);
   Label(ANSI_TO_TCHAR(Names[I]),L+166,166,22,White);
   Label(Band?FString::Printf(TEXT("Rank %d    /    %d marks"),Band,Credit):FString(TEXT("Win a hunt to earn")),L+166,207,16,Muted);
   for(int J=0;J<4;++J)Box(L+166+J*46,237,40,4,J<Band?Hue[I]:Sky);
   Label(Worn?TEXT("EQUIPPED"):!Goal?TEXT("MASTERED"):!Band?TEXT("LOCKED"):*FString::Printf(TEXT("%d to next rank"),Goal-Credit),L+166,263,16,Worn?Gold:Hue[I]);
  }
  for(int I=0;I<2;++I){
   const float Top=348+108*I;
   const bool Selected=Mend==bool(I),Owned=Tier>I;
   const int Id=Pick*2+I;
   Box(64,Top,336,98,Selected?Accent:M.Over(64,Top,336,98)?Sky:Blue);
   const auto Type=Selected?Ink:Owned?White:Muted;
   Label(I?TEXT("HEAL     /     RANK 2"):TEXT("NOVA     /     RANK 1"),83,Top+17,15,Type);
   Label(ANSI_TO_TCHAR(Ability[Id]),82,Top+42,27,Type);
   if(Id+1==P.Isles.Heart)Label(TEXT("ON"),344,Top+17,16,Selected?Ink:Gold);
  }
  Label(TEXT("One power at a time. Free to switch."),65,575,17,Muted);
  Box(422,348,786,255,Navy);
  Box(422,348,4,255,Accent);
  const TCHAR* Key=Mend?TEXT("LB / E    Heal"):P.Edges.Layout!=2?TEXT("RB / F    Nova"):P.QuickEnabled?TEXT("LT + R3 / F    Nova"):TEXT("R3 / F    Nova");
  Label(Key,448,365,17,Accent);
  Label(ANSI_TO_TCHAR(Effect[K]),446,392,22,White);
  Label(ANSI_TO_TCHAR(Control[K]),447,427,17,Muted);
  Box(445,460,739,1,Sky);
  for(int I=0;I<2;++I){
   const float Top=474+I*36;
   const bool Unlocked=Tier>=3+I;
   Label(FString::Printf(TEXT("R%d    /    %d marks"),3+I,Step[2+I]),447,Top,16,Unlocked?Accent:Muted);
   Label(ANSI_TO_TCHAR(I?Crown[K]:Upgrade[K]),639,Top-1,18,Unlocked?White:Muted);
  }
  Label(TEXT("Earn 2 marks per victory, 1 per break and 1 for taking no health damage."),447,565,16,Gold);
  auto Button=[&](float A,float W,const FString& S,bool Hot,bool Enabled){
   const auto Color=Hot&&Enabled?Accent:M.Over(A,622,W,58)?Sky:Blue;
   Box(A,622,W,58,Color);
   Label(S,A+W*.5f,639,19,Hot&&Enabled?Ink:Enabled?White:Muted,true);
  };
  Button(64,525,P.ReadOnly()?TEXT("Read only"):Can?P.Isles.Heart==Code?TEXT("A / Enter    Keep equipped"):TEXT("A / Enter    Equip power"):
    Mend?TEXT("Unlock at 8 marks"):TEXT("Defeat this guardian to unlock"),true,Can&&!P.ReadOnly());
  Button(608,307,TEXT("X    Unequip"),false,P.Isles.Heart!=0&&!P.ReadOnly());
  Button(934,275,TEXT("B / Esc    Back"),false,true);
  Label(F.SaveFail?TEXT("Save failed. Check free space before leaving."):TEXT("Hearts work in regular Expedition districts, including the Keep."),640,692,15,F.SaveFail?Rust:Muted,true);
 }
}
