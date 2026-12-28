#include "WeaponPatterns.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "GameFramework/PlayerController.h"

void FWeaponPatterns::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Tap=[&](FKey P,FKey K){return PC.WasInputKeyJustPressed(P)||PC.WasInputKeyJustPressed(K);};
 if(!F.Menu||F.ForgeRow<0||!F.Trek.Mode(F)||!F.P->Owned.IsValidIndex(F.Cursor)||F.P->Owned[F.Cursor]!=Board.Id||
    Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_RightThumbstick,EKeys::G)||
    Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)||Tap(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){
  Board={};Note.Reset();return;
 }
 if(Tap(EKeys::Gamepad_LeftShoulder,EKeys::E)||PC.WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder)){
  Board.Page();Note.Reset();return;
 }
 const bool Next=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||Tap(EKeys::Gamepad_DPad_Right,EKeys::Right);
 const bool Prev=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||Tap(EKeys::Gamepad_DPad_Left,EKeys::Left);
 const int Stick=Board.Axis(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
 if(Next||Prev||Stick){Board.Move(Next||Prev?int(Next)-int(Prev):Stick);Note.Reset();return;}
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){Board.Choice=0;Note.Reset();return;}
 if(!Accept&&!PC.WasInputKeyJustPressed(EKeys::Enter))return;
 auto& P=*F.P;
 if(P.ReadOnly()){Note=TEXT("Save unavailable. You can still preview every pattern.");return;}
 if(!PatternLaw::Print(P,Board.Id,Board.Choice)){
  Note=PatternLaw::Worn(P,Board.Id)==Board.Choice?TEXT("Already selected."):Board.Cores?
   TEXT("Locked. Interrupt and defeat a marked elite from Sector 5 onward."):TEXT("Locked. Gain the missing family points below.");return;
 }
 if(P.Equipped==Board.Id)Equip(F);
 F.Store();
 Note=F.SaveFail?TEXT("Changed for this session. Save failed."):Board.Choice?
  FString::Printf(TEXT("%s printed. Original traits intact."),Name(Board.Choice)):FString(TEXT("Removed. All patterns stay available."));
 FluxSoundAtGain(F.GetWorld(),CaravanLaw::Signature(Board.Choice)?779:17,.59f);
}

namespace PatternBench
{
static const TCHAR* Family(int Model)
{
 static const TCHAR* const Names[]={
  TEXT("Rifle"),TEXT("Pistol"),TEXT("Shotgun"),TEXT("LMG"),TEXT("SMG"),TEXT("Sniper"),TEXT("AK"),TEXT("Revolver"),
  TEXT("Scatter"),TEXT("Coil"),TEXT("Rotary"),TEXT("Vector"),TEXT("Pulse"),TEXT("Lance"),TEXT("Hammer"),TEXT("Fang"),
  TEXT("Cannon"),TEXT("Prism"),TEXT("Vortex"),TEXT("Breaker"),TEXT("Needle"),TEXT("Cyclone"),TEXT("Bullpup"),TEXT("Breach"),
  TEXT("Ion"),TEXT("Harpoon"),TEXT("Recurve"),TEXT("Rampart"),TEXT("Dynamo"),TEXT("Skipper"),TEXT("Cadence"),TEXT("Bellows"),
  TEXT("Cleaver"),TEXT("Trident"),TEXT("Pitch"),TEXT("Duet"),TEXT("Hailstone"),TEXT("Shiver"),TEXT("Diadem"),TEXT("Sundog"),
  TEXT("Chasm"),TEXT("Bellvine"),TEXT("Krait"),TEXT("Bobbin"),TEXT("Ratchet"),TEXT("Accord"),TEXT("Shrike"),TEXT("Fanlight"),
  TEXT("Tapper"),TEXT("Stoker"),TEXT("Longspur"),TEXT("Cicada"),TEXT("Tine")};
 return Model>=0&&Model<int(UE_ARRAY_COUNT(Names))?Names[Model]:TEXT("Weapon");
}
static bool Plate(AFluxHUD& H,int Die,float X,float Y,float Width)
{
 static TStrongObjectPtr<UTexture2D> Pics[3];
 static bool Loaded[3]={};
 auto& Icon=Pics[Die-1];
 if(!Loaded[Die-1]){
  Loaded[Die-1]=true;
  Icon.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Pattern%d.png"),Die)));
 }
 if(!Icon.IsValid())return false;
 H.DrawTexture(Icon.Get(),X,Y,Width,Width,0,0,1,1);
 return true;
}
}

void FWeaponPatterns::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 if(Board.Cores){FCaravanArsenal::Draw(H,F,C);return;}
 const auto& P=*F.P;
 const int Id=Board.Id,K=Board.Choice;
 const auto Pages=PatternLaw::Study(P,Id);
 if(!Pages.Finds||K<0||K>3)return;
 const int Now=PatternLaw::Worn(P,Id),MK=P.GunLevel(Id);
 const bool Gold=MK>=PatternLaw::Master,Allowed=Pages.Allows(K);
 const auto& G=P.Gun(Id);
 const int Grip=PatternLaw::Hand(G.Model);
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float X0=(C.SizeX-1280.f*U)*.5f,Y0=(C.SizeY-720.f*U)*.5f;
 const FLinearColor Deep(.003f,.008f,.016f),Panel(.013f,.027f,.05f),Shade(.007f,.016f,.031f);
 const FLinearColor White(.94f,.99f,1),Grey(.5f,.65f,.79f),Line(.032f,.079f,.124f),Mint(.22f,.94f,.77f);
 const FLinearColor Key=K?Ink(K):Grey;
 auto Rect=[&](float X,float Y,float W,float Height,FLinearColor Color){H.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,Height*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(&C,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 auto Die=[&](int Index,float X,float Y,float D){
  if(PatternBench::Plate(H,Index,X0+X*U,Y0+Y*U,D*U))return;
  const auto Tint=Ink(Index);
  auto Rule=[&](int A,int B,int E,int J){
   H.DrawLine(X0+(X+D*A*.01f)*U,Y0+(Y+D*B*.01f)*U,X0+(X+D*E*.01f)*U,Y0+(Y+D*J*.01f)*U,Tint,D*.026f*U);
  };
  Rule(50,6,94,50);Rule(94,50,50,94);Rule(50,94,6,50);Rule(6,50,50,6);
  if(Index==1){Rule(26,55,47,35);Rule(47,35,55,65);Rule(55,65,73,45);Rule(57,45,73,45);Rule(73,45,73,59);}
  if(Index==2){Rule(50,24,50,54);Rule(40,42,50,54);Rule(60,42,50,54);Rule(30,49,50,69);Rule(50,69,70,49);}
  if(Index==3){Rule(29,61,47,30);Rule(43,67,61,36);Rule(57,70,75,39);}
 };
 Rect(0,0,1280,720,Deep);
 Text(TEXT("Weapon patterns"),42,21,38,White);
 Text(TEXT("EXPEDITION     /     WEAPON FORGE"),428,22,16,Mint);
 Text(TEXT("One per gun.    LB / RB or E    Hunt cores"),428,46,19,Grey);
 Text(FString(TEXT("Fitted     /     "))+Name(Now),1114,34,20,Now?Ink(Now):Grey,true);
 Rect(42,84,1196,1,Line);
 Text(G.Name,46,99,26,White);
 Text(FString::Printf(TEXT("MK %d"),MK),352,105,18,Gold?Mint:Grey);
 Text(FString::Printf(TEXT("%s family    /    %d %s"),PatternBench::Family(G.Model),Pages.Total(),Pages.Total()==1?TEXT("point"):TEXT("points")),489,104,20,White);
 for(int I=0;I<8;++I)Rect(889+I*44,109,36,10,I<Pages.Total()?Mint:Line);

 const TCHAR* Purpose[]={TEXT(""),TEXT("Arc between enemies"),TEXT("Stop a bolt"),TEXT("Move to recover")};
 for(int I=1;I<=3;++I){
  const float Y=148+(I-1)*128;
  const bool Chosen=K==I;
  const auto Tint=Ink(I);
  Rect(42,Y,389,117,Chosen?Line:Panel);
  if(Chosen){Rect(42,Y,5,117,Tint);Rect(425,Y,6,117,Tint);}
  Die(I,54,Y+8,100);
  Text(Name(I),168,Y+13,25,Chosen?White:Tint);
  Text(Purpose[I],168,Y+47,17,Grey);
  const FString Line2=I==Now?FString(TEXT("FITTED")):Pages.Allows(I)?FString(TEXT("READY")):
   FString::Printf(TEXT("LOCKED    %d / %d"),Pages.Total(),PatternLaw::Need(I));
  Text(Line2,168,Y+79,16,Pages.Allows(I)?Mint:White);
 }
 Rect(450,148,788,373,Panel);
 Rect(450,148,788,3,Key);
 Text(!K?TEXT("REMOVE PATTERN"):K==Now?TEXT("CURRENT PATTERN"):Allowed?TEXT("PREVIEW"):TEXT("LOCKED PREVIEW"),478,170,16,Key);
 Text(K?Name(K):TEXT("Bare weapon"),476,195,34,White);
 if(K)Die(K,1026,163,179);
 const float DPS=P.DPSFor(Id);
 const FString A=K==1?TEXT("First hit marks a foe. Fill the meter to strike it."):
  K==2?TEXT("Block the next hostile bolt within 4 seconds."):
  K==3?TEXT("Move 2.4 m from the ring within 5 seconds."):
       TEXT("Remove the fitted effect and its charge.");
 const FString B=K==1?FString::Printf(TEXT("The arc hits your mark within 16 m for %.0f damage."),PatternLaw::Arc(DPS,Gold)):
  K==2?TEXT("The ward follows you. Beams still hit."):
  K==3?FString::Printf(TEXT("Gain %d mana and cut %.1fs off dash recovery."),PatternLaw::Mana(Gold),PatternLaw::Dash(Gold)):
       FString(TEXT("You keep every unlock, perk and upgrade."));
 const TCHAR* D=K==1?TEXT("Clear paths only. Seek another foe within 6 m,"):
  K==2?TEXT("Dodges and spell counters preserve your ward."):
  K==3?TEXT("Walk, sprint or dash in any direction."):
       TEXT("You can always print another pattern for free.");
 Text(A,478,247,19,White);Text(B,478,274,19,White);Text(D,478,301,17,Grey);
 if(K==1)Text(TEXT("then the last foe at half damage if alone."),478,324,17,Grey);
 Rect(478,351,730,1,Line);
 const TCHAR* Extra[]={TEXT("+1 on repeat hits to the same foe"),TEXT("+1 while moving at 1 m/s or more"),
  TEXT("+1 within 8 m"),TEXT("+1 when aiming down sights"),TEXT("+1 at 12 m or on a technique"),TEXT("+1 from the hip")};
 if(K){
  const FString Upgrade=K==1?FString::Printf(TEXT("Arc at current stats   %.0f  to  %.0f"),PatternLaw::Arc(DPS,false),PatternLaw::Arc(DPS,true)):
   K==2?FString(TEXT("Block adds 5% of max HP as shield, up to 20%")):FString(TEXT("12 to 18 mana    /    1.3s to 2s off dash"));
  Text(Gold?TEXT("MK 9   ACTIVE"):TEXT("AT MK 9"),478,365,17,Gold?Mint:Key);
  Text(Upgrade,663,363,19,White);
  Text(FString::Printf(TEXT("Charge    %d needed    /    +1 per direct hit    /    %s"),PatternLaw::Capacity(Grip),Extra[Grip]),478,411,18,White);
  Text(TEXT("One hit per shot counts. Switching guns clears charge and effects."),478,446,17,Grey);
  Text(TEXT("8s shared cooldown after triggering. Changing patterns keeps the timer."),478,474,17,Grey);
 }else{
  Text(FString(TEXT("Currently fitted    /    "))+Name(Now),478,373,20,White);
  Text(TEXT("Removing a pattern keeps its cooldown."),478,413,18,Grey);
  Text(TEXT("Select a pattern with the stick, D-pad or arrows to return."),478,451,18,Grey);
 }
 Rect(42,539,1196,80,Shade);
 Text(TEXT("Family points"),62,549,20,Mint);
 Text(FString::Printf(TEXT("Guns %d    MK %d    Keeps %d/2    Dungeons %d/1    Theatre %d/3"),
   Pages.Finds,Pages.Ranks,Pages.Keeps,Pages.Delves,Pages.House),291,549,18,White);
 Text(TEXT("+1 per different gun and MK gained in this family. Your first two keeps and first dungeon add points to all families."),62,583,17,Grey);
 Text(!Note.IsEmpty()?Note:!Allowed?FString::Printf(TEXT("Earn %d more %s to unlock %s."),PatternLaw::Need(K)-Pages.Total(),PatternLaw::Need(K)-Pages.Total()==1?TEXT("point"):TEXT("points"),Name(K)):
  K==Now?FString(TEXT("Already fitted.")):FString::Printf(TEXT("Change    /    %s   to   %s"),Name(Now),Name(K)),45,635,18,White);
 Text(TEXT("D-pad / Arrows    Browse"),45,670,17,Grey);
 Text(TEXT("X / R    Preview removal"),394,670,17,Grey);
 Text(!Allowed?TEXT("Locked"):K==Now?TEXT("Fitted"):K?TEXT("A / Enter    Print"):TEXT("A / Enter    Remove"),749,670,18,Allowed&&K!=Now?Mint:Grey);
 Text(TEXT("B / Esc    Forge"),1068,670,17,White);
}
