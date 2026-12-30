#include "Salvage.h"
#include "SalvageRules.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

#include "LootUI.h"
#include "AuroraRender.h"

namespace FluxRequestUI
{
 const TCHAR* Family(int32 Model)
 {
  static constexpr const TCHAR* Names[]={TEXT("ASSAULT RIFLE"),TEXT("PISTOL"),TEXT("SHOTGUN"),TEXT("LIGHT MG"),
   TEXT("SMG"),TEXT("MARKSMAN"),TEXT("HEAVY RIFLE"),TEXT("REVOLVER"),TEXT("DRUM SHOTGUN"),TEXT("RAILGUN"),
   TEXT("ROTARY MG"),TEXT("VECTOR SMG"),TEXT("PULSE RIFLE"),TEXT("LANCE RIFLE"),TEXT("HEAVY SHOTGUN"),
   TEXT("COMPACT SMG"),TEXT("AUTOCANNON"),TEXT("PRISM RIFLE"),TEXT("VORTEX RIFLE"),TEXT("BREAKER"),
   TEXT("NEEDLE RIFLE"),TEXT("CYCLONE MG"),TEXT("BURST RIFLE"),TEXT("LAUNCHER"),TEXT("ION BEAM"),
   TEXT("HARPOON"),TEXT("CROSSBOW"),TEXT("SLUG SHOTGUN"),TEXT("CHARGE COIL"),TEXT("BANK DISC"),
   TEXT("CADENCE PISTOL"),TEXT("BELLOWS LMG"),TEXT("CLEAVER TWIN"),TEXT("TRIDENT BURST"),TEXT("PITCH LAUNCHER"),
   TEXT("DUET PAIR"),TEXT("HAILSTONE CANNON"),TEXT("SHIVER BLADES"),TEXT("DIADEM STAFF"),   TEXT("SUNDOG CARBINE"),TEXT("CHASM TWIN"),TEXT("BELLVINE CASTER"),TEXT("KRAIT LMG"),
   TEXT("BOBBIN RIFLE"),TEXT("RATCHET DRUM"),TEXT("ACCORD LMG"),TEXT("SHRIKE PISTOL"),
   TEXT("FANLIGHT BOW"),TEXT("TAPPER PUMP"),TEXT("STOKER TORCH"),TEXT("LONGSPUR RIFLE"),TEXT("CICADA BELT"),TEXT("TINE PISTOL"),
   TEXT("MAINSPRING"),TEXT("TURNSTILE"),TEXT("CROSSTIE"),TEXT("PALISADE"),TEXT("GANNET"),TEXT("KILLICK"),TEXT("SNOWLINE"),
   TEXT("THRESHER"),TEXT("FULMAR"),TEXT("CATSPAW"),TEXT("POLESTAR"),TEXT("CUTWATER"),TEXT("HELMSMAN"),TEXT("SHEARWATER")};
  static_assert(UE_ARRAY_COUNT(Names)==Arsenal::FirstModel,"Keep Elite Request family labels aligned with the catalog.");
  if(Arsenal::Handles(Model))return Arsenal::Label(Model).Name;
  return Model>=0&&Model<int32(UE_ARRAY_COUNT(Names))?Names[Model]:TEXT("FIREARM");
 }
 FString Technique(int32 Id)
 {
  const int32 Model=UFluxSave::Gun(Id).Model;
  if(Model>=22)return UFluxSave::WeaponBehavior(Id);
  switch(Model){
   case 1:case 7:return TEXT("Quick reloads between precise shots");
   case 2:case 8:case 14:case 19:return TEXT("Close in so every pellet connects");
   case 3:case 10:case 16:case 21:return TEXT("Hold a lane. Reload between waves");
   case 4:case 11:case 15:return TEXT("Circle targets at close range");
   case 5:case 9:case 13:case 20:return TEXT("Aim for weak points from cover");
   case 6:return TEXT("Aim down sights for tighter groups");
   default:return TEXT("Aim down sights for tighter groups");
  }
 }
 static FString Number(float Value)
 {
  if(Value>=1000000.f)return FString::Printf(TEXT("%.1fM"),Value/1000000.f);
  if(Value>=10000.f)return FString::Printf(TEXT("%.1fk"),Value/1000.f);
  return FString::Printf(TEXT("%.0f"),Value);
 }
}

void FSalvageScreen::Open(AField& F)
{
 if(F.Practice||F.Proof.Active||!F.Menu||!F.P||F.P->Requests.Cards.Num()!=3||!F.P->Requests.Enabled)return;
 Finder={};
 auto* P=F.P.Get();
 const auto& Book=P->Requests;
 Active=true;ConfirmReady=false;Notice.Reset();Row=0;F.Vector.PinReady=false;F.Vector.PageHeld=0;
 // One transient copy for all three independent gun IDs. Never roll loot,
 // consume focus or mutate the player's gear while browsing a card.
 auto* Estimate=DuplicateObject<UFluxSave>(P,GetTransientPackage());
 for(int32 I=0;I<3;++I){
  const int32 Id=Book.Cards[I];
  if(Id==Book.Pending||(!Book.OpenFor(*P)&&Id==Book.Received))Row=I;
  auto& C=Choices[I];C.Id=Id;
  const auto& G=P->Gun(Id);
  const bool Owned=P->Owned.Contains(Id);
  const bool Known=P->Owned.ContainsByPredicate([&](int32 K){return P->Gun(K).Model==G.Model;});
  C.FamilyName=FluxRequestUI::Family(G.Model);
  C.Status=Owned?TEXT("UPGRADE"):Known?TEXT("NEW GUN"):TEXT("NEW STYLE");
  C.Gate=Book.Reason(*P,Id);
  const bool Receipt=Book.Paid==P->Wave;
  auto& R=Estimate->Rolls[Id];
  if(!Receipt){
   const int Gate=Owned&&P->JourneyId==1&&AuroraBook::Zone(Id)>=0?1:G.Unlock;
   R.Quality=FMath::Max(R.Quality,FluxRequests::Floor(Gate));
   R.ItemLevel=FMath::Max(FMath::Min(100000000,R.ItemLevel+int32(Owned)),FMath::Max(P->Level,Gate));
   if(Owned&&P->Level>=10)Estimate->GunXP[Id]=FMath::Min(MAX_int32-80,Estimate->GunXP[Id])+80;
  }
  C.Grade=Estimate->RarityName(Id);C.Rank=Estimate->GunLevel(Id);
  C.Signature=FString::Printf(TEXT("%s   /   %s"),P->SignatureName(Id),*Estimate->SignatureText(Id,false));
  C.DPS=Estimate->DPSFor(Id);C.Round=Estimate->DamageFor(Id)*G.Pellets;
  C.Mag=Estimate->MagazineFor(Id);C.Reload=Estimate->ReloadFor(Id);
 }
 FluxSound(F.GetWorld(),13);
}

void FSalvageScreen::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Close=[&](){Active=false;Finder={};F.Vector.PinReady=false;F.Vector.PageHeld=0;};
 if(!F.Menu||F.Practice||F.Proof.Active||!F.P||F.P->Requests.Cards.Num()!=3){Close();return;}
 if(Finder.Open){Search(F,PC,Accept);return;}
 if(Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
    Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){
  Close();return;
 }
 auto* P=F.P.Get();auto& Book=P->Requests;
 const bool Confirm=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(!ConfirmReady){
  if(Confirm||PC.IsInputKeyDown(EKeys::Enter)||PC.IsInputKeyDown(EKeys::SpaceBar)||
     PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom))return;
  ConfirmReady=true;
 }
 if(PC.WasInputKeyJustPressed(EKeys::F)||(!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))||
    F.Pointer.Hit(1014,45,216,47)){
  Finder.Start(*P,INDEX_NONE,Book.Pending);
  ConfirmReady=false;Notice.Reset();FluxSound(F.GetWorld(),13);return;
 }
 if(!Book.OpenFor(*P)){
  if(Confirm&&Book.Received>=0&&P->Owned.Contains(Book.Received)){
   F.LootSort=F.LootFilter=0;F.Cursor=P->Owned.IndexOfByKey(Book.Received);Close();
  }
  return;
 }
 const bool Left=Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Press(EKeys::Gamepad_DPad_Up,EKeys::Up);
 const bool Right=Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||Press(EKeys::Gamepad_DPad_Down,EKeys::Down);
 if(Left||Right){
  Row=(Row+3+int32(Right)-int32(Left))%3;
  Notice.Reset();FluxSound(F.GetWorld(),13);return;
 }
 const bool Clear=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 if(!Clear&&!Confirm)return;
 if(!Book.Select(*P,Clear?INDEX_NONE:Row))return;
 F.Store();
 Notice=Clear?TEXT("Cleared. Elite rewards use the normal drop pool."):TEXT("Request placed. Your choice stays active through death and sector changes.");
 FluxSound(F.GetWorld(),Clear?13:17);
}

void FSalvageScreen::Draw(AHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace FluxRequestUI;
 if(Finder.Open){Finder.Draw(HUD,F,Canvas);return;}
 const auto* P=F.P.Get();
 const auto& Book=P->Requests;
 const bool Done=!Book.OpenFor(*P);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.005f,.012f,.021f,.99f),Panel(.018f,.034f,.056f),Edge(.076f,.135f,.184f),
   White(.94f,.98f,1),Soft(.57f,.72f,.82f),Mint(.17f,.94f,.83f),Gold(1,.61f,.24f),Red(1,.44f,.34f);
 auto Rect=[&](float X,float Y,float W,float H,FLinearColor Color){HUD->DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& T,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(Canvas,T,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 HUD->DrawRect(FLinearColor(.002f,.006f,.016f,.79f),0,0,Canvas->SizeX,Canvas->SizeY);
 Rect(26,24,1228,672,Ink);Rect(26,24,1228,3,Edge);Rect(26,24,245,3,Mint);
 Text(TEXT("ELITE REQUEST"),51,45,34,White);
 Text(FString::Printf(TEXT("SECTOR %02d    /    LV %d"),P->Wave,P->Level),376,60,17,Mint);
 const bool Queued=Book.Pending>=0;
 const int32 ActiveId=Done?Book.Received:Book.Pending;
 if(ActiveId>=0){
  const FString Heading=FString(Done?TEXT("DELIVERED    /    "):TEXT("REQUESTED    /    "))+P->Gun(ActiveId).Name;
  Text(Heading,781,45,FMath::Min(20.f,20.f*437.f/FMath::Max(1.f,FluxTextWidth(Heading,20.f))),Gold,true);
  Text(Done?FString(TEXT("Permanent    /    "))+P->RarityName(ActiveId):Book.Reason(*P,ActiveId),781,74,16,Soft,true);
 }else Text(TEXT("ONE REQUEST PER SECTOR    /    FREE"),781,58,17,Soft,true);
 const bool Browse=F.Pointer.Over(1014,45,216,47);
 Rect(1014,45,216,47,Browse?White:!Done&&P->TrailPaid()>=2?Mint:Edge);
 Text(TEXT("Y / F    Find a gun"),1122,50,17,Browse||(!Done&&P->TrailPaid()>=2)?Ink:White,true);
 const TCHAR* Hint=Done?TEXT("Browse collection"):P->TrailPaid()<2?TEXT("Silver unlocks custom picks"):
    Queued?TEXT("Change your target"):TEXT("Silver request ready");
 Text(Hint,1122,72,14,Browse||(!Done&&P->TrailPaid()>=2)?Ink:Soft,true);
 Text(Done?TEXT("Your gun is in the armory. The next sector brings three new offers."):
  TEXT("Pick a gun for your next eligible elite drop from a gear cache, beacon, boss, gold hunt or chapter."),52,105,18,White);

 const float Now=P->DPSFor(P->Equipped);
 for(int32 I=0;I<3;++I){
  const auto& C=Choices[I];const int32 Id=C.Id;
  const float X=49+I*399;
  const bool Mark=ActiveId==Id,Chosen=Done?Mark:Row==I;
  const auto Tint=Mark?Gold:Chosen?Mint:Soft;
  Rect(X,147,384,361,Chosen?Tint:Edge);Rect(X+2,149,380,357,Panel);
  Rect(X+2,149,380,34,Chosen?Tint:Edge);
  Text(C.FamilyName,X+16,156,16,Chosen?Ink:White);
  Text(Mark?(Done?TEXT("RECEIVED"):TEXT("QUEUED")):*C.Status,X+296,156,15,Chosen?Ink:Tint,true);
  Rect(X+2,183,380,116,FLinearColor(.059f,.106f,.147f));
  FluxArmory::Preview(Canvas,AuroraBook::Preview(Id,P->Gun(Id).Model),FAuroraRig::InstrumentPreview(*P,Id),FVector2D(X0+(X+192)*U,Y0+240*U),U*.84f);
  Text(P->Gun(Id).Name,X+15,308,25,White);
  Text(C.Gate,X+16,343,16,Tint);
  const TCHAR* Metrics[]={TEXT("DPS"),TEXT("ROUND"),TEXT("MAG"),TEXT("RELOAD")};
  const FString Values[]={Number(C.DPS),Number(C.Round),FString::FromInt(C.Mag),FString::Printf(TEXT("%.2fs"),C.Reload)};
  for(int32 J=0;J<4;++J){
   Text(Metrics[J],X+17+J*89,377,13,Soft);
   Text(Values[J],X+17+J*89,396,20,White);
  }
  Rect(X+15,429,354,1,Edge);
  Text(Technique(Id),X+16,440,16,White);
  Text(C.Signature,X+16,470,C.Signature.Len()>40?14:15,Soft);
 }
 const auto& C=Choices[Row];
 if(!Done){
  const float Delta=(C.DPS/FMath::Max(.001f,Now)-1)*100.f;
  Text(FString::Printf(TEXT("Min. %s   /   MK %d"),*C.Grade,C.Rank),51,527,18,Mint);
  Text(FString::Printf(TEXT("%+.0f%% DPS vs %s"),Delta,P->Gun().Name),453,527,18,Delta<0?Gold:Mint);
  FString Reward=TEXT("Permanent unlock   /   Keep every gun");
  if(P->Owned.Contains(C.Id)){
   Reward=FString::Printf(TEXT("Upgrade   /   +%d Alloy"),FMath::Min(8,MAX_int32-P->Alloy));
   if(P->Level>=10)Reward+=FString::Printf(TEXT(", +%d MK XP"),FMath::Min(80,MAX_int32-P->GunXP[C.Id]));
  }
  Text(Reward,850,527,17,White);
  Text(TEXT("Estimates use your build and minimum rarity before new traits. DPS includes reloads. Round assumes all pellets hit."),51,560,16,Soft);
 }else if(Book.Received>=0){
  Text(FString::Printf(TEXT("%s   /   %s   /   MK %d"),P->Gun(Book.Received).Name,P->RarityName(Book.Received),P->GunLevel(Book.Received)),51,527,19,Gold);
  Text(TEXT("Cards show current stats. Inspect your reward in the armory to compare its rolled traits or equip it."),51,560,16,Soft);
 }
 const FString Tip=F.SaveFail?FString(TEXT("Save failed. The change is active in memory only.")):!Notice.IsEmpty()?Notice:
  Done?FString(TEXT("This sector's request is complete.")):FString(TEXT("New family guarantees and every third focused duplicate take priority. Your request waits if needed."));
 Text(Tip,51,597,17,F.SaveFail?Red:Gold);
 Rect(49,636,1182,1,Edge);
 if(!Done){
  Text(TEXT("D-PAD / ARROWS    Choose"),51,656,17,White);
  Text(C.Id==Book.Pending?TEXT("Already requested"):Queued?TEXT("A / ENTER    Replace"):TEXT("A / ENTER    Request"),404,656,17,Mint);
  Text(TEXT("X / R    Clear"),742,656,17,Queued?Gold:Soft);
 }else if(Book.Received>=0)Text(TEXT("A / ENTER    Inspect reward"),51,656,17,Mint);
 Text(TEXT("B / TAB    Armory"),1046,656,17,White);
}
