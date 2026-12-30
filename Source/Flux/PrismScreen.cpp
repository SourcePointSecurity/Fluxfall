#include "PrismForge.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Type.h"
#include "UObject/StrongObjectPtr.h"

namespace PrismMenu
{
 static int Move(int Row,int X,int Y){
  const int Col=Row>=9?Row-9:(Row-1)/4;
  const int Line=Row>=9?4:(Row-1)%4;
  const int Next=X?1-Col:Col;
  const int N=(Line+5+Y)%5;
  return N==4?9+Next:N+1+Next*4;
 }
 static FLinearColor Color(int Id){
  const unsigned Hex=Prism::Tint(Id);
  return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex),255));
 }
 static UTexture2D* Art(int Id){
  static TStrongObjectPtr<UTexture2D> Cache[9];
  static bool Tried[9]={};
  if(!Prism::Valid(Id))return nullptr;
  if(!Tried[Id]){
   Tried[Id]=true;
   const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Prism%d.png"),Id);
   if(FPaths::FileExists(Path))Cache[Id].Reset(FImageUtils::ImportFileAsTexture2D(Path));
  }
  return Cache[Id].Get();
 }
 static FString Title(int Kit){
  if(Kit<0)return TEXT("Empty");
  if(!Kit)return TEXT("Standard");
  return FString(Prism::Name(Prism::Part(Kit,0)))+TEXT("   +   ")+Prism::Name(Prism::Part(Kit,1));
 }
 struct FGuide {const TCHAR* Label;const TCHAR* How;const TCHAR* Benefit;const TCHAR* Detail;};
 static FGuide Explain(int Id){
  switch(Id){
   case 1:return {TEXT("Plant"),TEXT("Aim for 0.42s at 0.8 m/s or slower."),TEXT("38% tighter spread while braced."),TEXT("13% wider until you settle. Stop before firing.")};
   case 2:return {TEXT("Strafe"),TEXT("Hip fire while strafing at 1.65 m/s or faster."),TEXT("31% tighter spread while strafing."),TEXT("9% wider otherwise. Keep circling your target.")};
   case 3:return {TEXT("Snap aim"),TEXT("Fire within 0.46s of raising your sights."),TEXT("36% tighter spread during the window."),TEXT("12% wider otherwise. Raise again after 1.25s.")};
   case 4:return {TEXT("First shot"),TEXT("Hold fire for 1.10s before your shot."),TEXT("46% tighter spread on that shot."),TEXT("8% wider on follow-ups. Try a slow weapon.")};
   case 5:return {TEXT("Focus fire"),TEXT("Hit one enemy 3 times. Stay within 1.85s per hit."),TEXT("Third hit pulses for up to +18%."),TEXT("Changing targets restarts the count.")};
   case 6:return {TEXT("Alternate"),TEXT("Switch enemies between hits within 1.85s."),TEXT("New target takes up to +11%."),TEXT("Alternate between two enemies to keep it going.")};
   case 7:return {TEXT("Spell weave"),TEXT("Cast a spell. Fire up to 3 shots in the next 4s."),TEXT("Each charged shot deals up to +14%."),TEXT("Misses spend a charge. Casting refreshes to 3.")};
   default:return {TEXT("Pace shots"),TEXT("Wait 0.25s beyond the base shot interval."),TEXT("A rested shot deals up to +10%."),TEXT("Open with a strong shot, then fire in rhythm.")};
  }
 }
}

void FPrismForge::Open(AField& F,int32 Id)
{
 if(!F.Menu||F.ForgeRow<0||!F.P||!F.P->PrismKits.IsValidIndex(Id)||!F.P->Owned.Contains(Id))return;
 Gun=Id;Active=true;Confirm=-1;Favorite=0;Note.Reset();
 Row=F.P->PrismPart(Id,0);
 if(!Row)Row=F.P->PrismPart(Id,1);
 if(!Row)Row=Prism::Valid(F.P->PrismTarget)?F.P->PrismTarget:1;
 F.Vector.PageHeld=0;F.Vector.PinReady=false;F.BlockTrigger=true;
}
void FPrismForge::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!Active||!F.Menu||F.ForgeRow<0||!F.P||!F.P->PrismKits.IsValidIndex(Gun)||
    !F.P->Owned.IsValidIndex(F.Cursor)||F.P->Owned[F.Cursor]!=Gun||Row<1||Row>10){Active=false;return;}
 auto Press=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 if(Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
    Press(EKeys::Gamepad_RightShoulder,EKeys::K)||Press(EKeys::Gamepad_LeftThumbstick,EKeys::T)){
  if(Confirm>=0){Confirm=-1;Note.Reset();return;}
  Active=false;F.BlockTrigger=true;F.PadFeel.Exit(F,PC);return;
 }
 const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 if(DX||DY){
  Row=PrismMenu::Move(Row,DX,DY);Confirm=-1;Note.Reset();
  if(Row>=9)Favorite=Row-9;
  return;
 }
 const bool Track=Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 const bool Save=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 if(int(Track)+int(Save)+int(Accept)!=1)return;
 auto& P=*F.P;
 auto& Kit=P.PrismKits[Gun];
 const bool SessionOnly=F.Proof.Active||F.Practice;
 auto Record=[&](){
  if(!SessionOnly){F.Store();if(F.SaveFail)Note=TEXT("Could not save to disk. Retry before leaving.");}
  FluxSound(F.GetWorld(),143);
 };
 if(Track){
  Confirm=-1;
  if(SessionOnly){Note=TEXT("Discovery orders are available in the campaign.");return;}
  if(Row>8||(P.PrismMask&Prism::Bit(Row))){Note=TEXT("Highlight a missing part first.");return;}
  P.PrismTarget=P.PrismTarget==Row?0:Row;
  Note=P.PrismTarget?TEXT("Guaranteed on the next eligible sector boss."):TEXT("Target cleared. Drops still favor missing parts.");
  Record();return;
 }
 if(Save&&Row<=8){Row=9+Favorite;Note=TEXT("Choose A or B. Press X / R to store your fitted pair.");return;}
 int32& Slot=Favorite?Kit.B:Kit.A;
 if(Save){
  if(Slot==Kit.Kit){Note=TEXT("This favorite already matches your gun.");Confirm=-1;return;}
  if(Slot>=0&&Confirm!=Row){Confirm=Row;Note=TEXT("Replace this favorite? X / R again to confirm. B / Esc cancels.");return;}
  Slot=Kit.Kit;Confirm=-1;Note=TEXT("Favorite saved for this weapon.");Record();return;
 }
 if(Confirm>=0){Confirm=-1;Note.Reset();return;}
 const int Code=Row>8?Slot:Prism::Swap(Kit.Kit,Row);
 if(Code<0){Note=TEXT("Empty favorite. X / R stores the fitted pair.");return;}
 if(!Prism::Available(P.PrismMask,Code)){Note=TEXT("Discover this part first. Y / C targets a boss drop.");return;}
 if(Code==Kit.Kit){Note=TEXT("This pair is already fitted.");return;}
 if(F.Proof.Active&&(F.Proof.Current.Started||F.Proof.Pending)){Note=TEXT("Reset your timed run before changing parts.");return;}
 if(!P.PrismFit(Gun,Code)){Note=TEXT("Unavailable. Open the Forge again.");return;}
 if(P.Equipped==Gun){Changed();F.RefreshSkin();}
 Note=FString(TEXT("Fitted    /    "))+PrismMenu::Title(Code);
 Record();
}

void FPrismForge::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 if(!HUD||!Canvas||!F.P||!F.P->PrismKits.IsValidIndex(Gun)||Row<1||Row>10)return;
 const auto& P=*F.P;
 const auto& Kit=P.PrismKits[Gun];
 const int Id=Row<=8?Row:0;
 const int Preview=Id?Prism::Swap(Kit.Kit,Id):Row==9?Kit.A:Kit.B;
 const bool Known=(P.PrismMask&Prism::Bit(Id))!=0;
 const bool Fitted=Id&&Prism::Part(Kit.Kit,Id>4)==Id;
 const bool Trial=F.Practice||F.Proof.Active;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.017f),Card(.011f,.029f,.05f),Tile(.027f,.058f,.094f);
 const FLinearColor White(.94f,.98f,1),Muted(.55f,.73f,.83f),Gold(1,.68f,.24f),Mint(.12f,.94f,.79f);
 const auto Accent=Id?PrismMenu::Color(Id):Gold;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Image=[&](int I,float X,float Y,float Size){
  if(!I)return;
  if(auto* T=PrismMenu::Art(I))HUD->DrawTexture(T,X0+X*U,Y0+Y*U,Size*U,Size*U,0,0,1,1);
  else Text(FString::Printf(TEXT("%02d"),I),X+Size*.5f,Y+Size*.25f,Size*.4f,PrismMenu::Color(I),true);
 };
 Box(24,22,1232,676,Ink);
 Box(24,22,1232,3,Accent);
 Text(TEXT("PRISMFORGE"),49,42,38,White);
 Text(P.Gun(Gun).Name,360,49,26,Mint);
 Text(Trial?TEXT("SESSION ONLY"):FString::Printf(TEXT("COLLECTION     %d / 8"),int(FPlatformMath::CountBits64(uint32(P.PrismMask&255)))),837,55,17,Muted);
 Text(TEXT("B / ESC    Back"),1080,55,18,White);
 Text(TEXT("01     RAIL    /    SPREAD"),50,105,18,Mint);
 Text(TEXT("02     COUPLER    /    PULSE"),358,105,18,Mint);
 for(int J=1;J<=10;++J){
  const int Col=J>8?J-9:(J-1)/4;
  const float X=49.f+308.f*Col,Y=139.f+(J>8?4:(J-1)%4)*91.f;
  const bool On=J==Row;
  const auto Hue=J>8?Gold:PrismMenu::Color(J);
  if(On)Box(X-3,Y-3,297,86,Hue);
  Box(X,Y,291,80,On?Tile:Card);
  if(J>8){
   Text(J==9?TEXT("FAVORITE   A"):TEXT("FAVORITE   B"),X+15,Y+10,16,Gold);
   Text(PrismMenu::Title(J==9?Kit.A:Kit.B),X+15,Y+38,21,White);
   continue;
  }
  const bool Fit=Prism::Part(Kit.Kit,Col)==J;
  const bool Unlocked=(P.PrismMask&Prism::Bit(J))!=0;
  const bool Pinned=P.PrismTarget==J;
  Image(J,X+6,Y+4,72);
  Text(Prism::Name(J),X+86,Y+9,23,White);
  Text(PrismMenu::Explain(J).Label,X+86,Y+43,17,Muted);
  Text(Fit?TEXT("FIT"):Pinned?TEXT("PIN"):Unlocked?TEXT("OWN"):TEXT("FIND"),X+247,Y+16,15,Fit?Mint:Pinned?Gold:Muted,true);
  if(P.PrismGold(J))Text(TEXT("GOLD"),X+247,Y+44,15,Gold,true);
 }
 Box(673,102,558,482,Card);
 Box(673,102,558,3,Accent);
 if(Id){
  const auto Guide=PrismMenu::Explain(Id);
  Image(Id,1080,111,131);
  Text(FString(Prism::Name(Id)).ToUpper(),696,122,33,Accent);
  Text(Guide.Label,697,172,21,White);
  Text(Fitted?TEXT("FITTED    /    A removes"):Known?TEXT("OWNED    /    Free to fit"):
       P.PrismTarget==Id?TEXT("TARGETED    /    Guaranteed"):TEXT("MISSING    /    Y targets"),697,208,17,Muted);
  Text(Id==8?FString::Printf(TEXT("Leave %.2fs between shots on this gun."),Prism::Next(P.IntervalFor(Gun))):FString(Guide.How),696,253,20,White);
  Text(Guide.Benefit,696,285,21,Accent);
  Text(Guide.Detail,696,318,18,Muted);
 }else{
  Text(FString(TEXT("FAVORITE   "))+(Row==9?TEXT("A"):TEXT("B")),696,124,32,Gold);
  Image(Prism::Part(Preview,0),960,116,110);Image(Prism::Part(Preview,1),1080,116,110);
  Text(PrismMenu::Title(Preview),696,179,21,White);
  Text(TEXT("X / R    Store the fitted pair for this weapon."),696,249,20,White);
  Text(TEXT("A / Enter    Recall both parts at once."),696,283,20,White);
  Text(TEXT("Your other weapons and mastery stay untouched."),696,320,18,Muted);
 }
 Box(692,363,520,109,Tile);
 Text(TEXT("FITTED"),708,372,16,Muted);
 Text(Id?(Fitted?TEXT("ON REMOVE"):TEXT("ON FIT")):TEXT("ON RECALL"),962,372,16,Accent);
 Text(PrismMenu::Title(Kit.Kit),708,397,20,White);
 Text(PrismMenu::Title(Preview),962,397,20,White);
 auto Metric=[&](int Code){
  if(Code<0)return FString(TEXT("No saved pair"));
  const int Rail=Prism::Part(Code,0),Core=Prism::Part(Code,1);
  return FString::Printf(TEXT("%.2f deg   /   +%d%%"),P.SpreadFor(Gun)*Prism::RailScale(Rail,true),Prism::Pulse(Core));
 };
 Text(Metric(Kit.Kit),708,427,19,Mint);
 Text(Metric(Preview),962,427,19,Mint);
 Text(TEXT("Ready cone before aim   /   Peak direct pulse"),696,480,17,Muted);
 Text(TEXT("Pulses use up to 2x base damage. No splash bonus."),696,504,17,Muted);
 if(Known&&P.PrismMastery.IsValidIndex(Id-1)&&!Trial){
  const auto& M=P.PrismMastery[Id-1];
  const int N=M.Sector==P.Wave?M.Earned:0;
  Text(P.PrismGold(Id)?TEXT("Gold trim earned"):FString::Printf(TEXT("Gold   %d/24   /   %s   %d/3 this sector"),M.Total,Id<=4?TEXT("Active hits"):TEXT("Pulses"),N),696,542,18,Gold);
 }else Text(Trial?TEXT("Trial kit only. No discoveries or trim progress."):TEXT("One new part per sector boss from sector 8."),696,540,18,Gold);
 const FString Help=Trial?TEXT("Try both sockets here. Your campaign setup stays untouched."):
   P.PrismTarget?FString::Printf(TEXT("Next eligible sector boss    /    %s guaranteed. Y on it clears the order."),Prism::Name(P.PrismTarget)):
   TEXT("Equip one rail and one coupler. Find missing parts on sector bosses from sector 8.");
 Text(Note.IsEmpty()?Help:Note,50,603,20,Note.IsEmpty()?White:Gold);
 Box(48,639,1183,1,Tile);
 Text(TEXT("D-PAD / ARROWS    Browse"),50,656,17,Muted);
 Text(Id?(Fitted?TEXT("A / ENTER    Remove"):TEXT("A / ENTER    Fit")):TEXT("A / ENTER    Recall"),333,656,18,Mint);
 Text(Id?TEXT("X / R    Favorites"):TEXT("X / R    Store pair"),604,656,18,White);
 Text(Id&&!Known&&!Trial?TEXT("Y / C    Target drop"):TEXT("RB / K    Return to Forge"),881,656,18,Muted);
}
