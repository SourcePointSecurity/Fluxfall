#include "Salvage.h"
#include "Field.h"
#include "AudioFX.h"
#include "AuroraRender.h"
#include "LootUI.h"
#include "Type.h"
#include "VocationMastery.h"
#include "Engine/Canvas.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"

namespace SilverShelf
{
 using Box=FluxTitle::FRect;
 inline constexpr Box Back{1035,625,196,48},Okay{737,625,288,48},Kit{488,625,239,48};
 inline constexpr Box Prev{49,625,211,48},Next{270,625,208,48};
 inline constexpr Box Place{327,391,302,54},Cancel{651,391,302,54};
 constexpr Box Filter(int32 Index){return {49+237.f*Index,112,234,42};}
 constexpr Box Cell(int32 Column,int32 Number){
  return {Column?381.f:49.f,203.f+43.f*Number,Column?387.f:324.f,40.f};
 }
 static constexpr const TCHAR* Tabs[]={TEXT("Missing"),TEXT("New families"),TEXT("Class fit"),TEXT("Locked"),TEXT("Held + starred")};
 static_assert(UE_ARRAY_COUNT(Tabs)==FSalvageFinder::TabCount);
 static bool Special(const UFluxSave& P,int32 Id){return P.JourneyId==1&&AuroraBook::Zone(Id)>=0;}
 static int32 Wrap(int32 K,int32 N){return N>0?(K%N+N)%N:0;}
}

void FSalvageFinder::Start(UFluxSave& P,int32 View,int32 At)
{
 *this=FSalvageFinder{};
 if(P.Bench.Loan||!P.Requests.Enabled||P.Requests.Sector!=P.Wave)return;
 Owner=&P;Sector=P.Wave;Open=true;
 Families.SetNum(Arsenal::ModelCount);
 TBitArray<> Owned(false,P.GunCount());
 for(const int32 Id:P.Owned)if(Id>=0&&Id<P.GunCount())Owned[Id]=true;
 // First count all owned variants, including those above the level gate.
 // A missing sibling of a known weapon is never a new family.
 for(int32 Id=0;Id<P.GunCount();++Id){
  const int32 M=P.Gun(Id).Model;
  if(!Families.IsValidIndex(M))continue;
  auto& Group=Families[M];
  ++Group.Total;
  if(Owned[Id]&&++Group.Have==1)++Represented;
 }
 // Build once per filter change. The draw loop only visits visible rows.
 TArray<uint8> Tags;
 Tags.Init(0,P.GunCount());
 for(int32 Id=0;Id<P.GunCount();++Id){
  const int32 M=P.Gun(Id).Model;
  if(!Families.IsValidIndex(M))continue;
  auto Add=[&](int32 Type){Tags[Id]|=uint8(1<<Type);++Totals[Type];};
  if(Owned[Id]){
   if(Id==P.Equipped||P.Roll(Id).Favorite)Add(Gear);
  }else if(P.CanFind(Id)){
   Add(Missing);
   if(!Families[M].Have)Add(Unseen);
   if(FluxMastery::Gun(P.Calling(),M))Add(Affinity);
  }else Add(Later);
 }
 const bool Auto=View<0||View>=TabCount;
 Tab=Auto?(Totals[Missing]?Missing:Gear):View;
 if(Auto&&Tags.IsValidIndex(At)){
  if(Tags[At]&(1<<Later))Tab=Later;
  if(Tags[At]&(1<<Gear))Tab=Gear;
 }
 for(int32 Id=0;Id<P.GunCount();++Id)if(Tags[Id]&(1<<Tab))
  Families[P.Gun(Id).Model].Items.Add(Id);
 for(int32 M=0;M<Families.Num();++M){
  auto& Group=Families[M];
  if(!Group.Items.Num())continue;
  Group.Items.Sort([&](int32 A,int32 B){
   if(Tab==Gear&&A!=B&&(A==P.Equipped||B==P.Equipped))return A==P.Equipped;
   const auto LA=P.Gun(A).Unlock,LB=P.Gun(B).Unlock;
   return LA==LB?A<B:LA<LB;
  });
  const int32 Match=Group.Items.IndexOfByKey(At);
  if(Match>=0){FamilyRow=List.Num();ItemRow=Match;}
  List.Add(M);
 }
 Refresh(P);
}

bool FSalvageFinder::Ready(const UFluxSave& P)const
{
 if(!Open||Owner.Get()!=&P||Sector!=P.Wave||!P.Requests.OpenFor(P)||P.ReadOnly()||
    P.TrailPaid()<2||P.Bench.Loan||Selection<0||Selection>=P.GunCount()||
    P.Requests.Pending==Selection||Tab==Later)return false;
 return Tab!=Gear||!Totals[Missing];
}

void FSalvageFinder::Refresh(const UFluxSave& P)
{
 Proposed=Prior=INDEX_NONE;Gate.Reset();Selection=INDEX_NONE;
 if(!Families.IsValidIndex(Family())||Count()==0){Right=false;return;}
 ItemRow=FMath::Clamp(ItemRow,0,Count()-1);
 Selection=Families[Family()].Items[ItemRow];
 if(Tab==Later){
  Gate=SilverShelf::Special(P,Selection)?
   FString::Printf(TEXT("First clear   /   %s"),AuroraBook::Site(AuroraBook::Zone(Selection))):
   FString::Printf(TEXT("Unlocks at level %d"),P.Gun(Selection).Unlock);
 }else if(!P.Requests.OpenFor(P))Gate=TEXT("Request filled this sector");
 else if(P.Requests.Pending==Selection)Gate=TEXT("Already requested");
 else if(Tab==Gear&&Totals[Missing])Gate=TEXT("Missing guns take priority");
 else if(P.TrailPaid()<2)Gate=TEXT("Earn Silver in this sector");
 else Gate=P.Requests.Reason(P,Selection);
}

void FSalvageFinder::Step(const UFluxSave& P,int32 Amount,bool Page)
{
 if(!Amount||Proposed>=0||!Open||List.IsEmpty())return;
 int32& Cursor=Right?ItemRow:FamilyRow;
 const int32 Size=Right?Count():List.Num();
 if(Page){
  const int32 Pages=(Size+Rows-1)/Rows;
  const int32 PageNo=SilverShelf::Wrap(Cursor/Rows+Amount,Pages);
  Cursor=FMath::Min(Size-1,PageNo*Rows+Cursor%Rows);
 }else Cursor=SilverShelf::Wrap(Cursor+Amount,Size);
 if(!Right)ItemRow=0;
 Refresh(P);
}

void FSalvageScreen::Search(AField& F,APlayerController& PC,bool Accept)
{
 using namespace SilverShelf;
 auto& P=*F.P;
 auto& V=Finder;
 auto Leave=[&](){V={};ConfirmReady=false;F.Vector.PinReady=false;F.Vector.PageHeld=0;};
 if(V.Owner.Get()!=&P||V.Sector!=P.Wave||!P.Requests.Enabled||P.Bench.Loan){Leave();return;}
 const auto& M=F.Pointer;
 auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
 auto Held=[&](FKey K){return PC.IsInputKeyDown(K);};
 auto Click=[&](Box B){return M.Hit(B.X,B.Y,B.W,B.H);};
 if(F.Rejoin.BlockPad){V.Pad=false;V.StickReady=false;}
 else if(!Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::Gamepad_FaceButton_Bottom)&&
         !Held(EKeys::Gamepad_FaceButton_Left)&&!Held(EKeys::Gamepad_FaceButton_Right)&&
         !Held(EKeys::Gamepad_DPad_Right)&&!Held(EKeys::Gamepad_DPad_Left)&&
         !Held(EKeys::Gamepad_DPad_Up)&&!Held(EKeys::Gamepad_DPad_Down)&&
         !Held(EKeys::Gamepad_LeftShoulder)&&!Held(EKeys::Gamepad_RightShoulder))V.Pad=true;
 auto Button=[&](FKey K){return V.Pad&&Tap(K);};
 if(!V.Neutral){
  V.Neutral=!Held(EKeys::F)&&!Held(EKeys::Enter)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::Escape)&&!M.Pressed;
  return;
 }
 const bool Confirm=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Button(EKeys::Gamepad_FaceButton_Bottom);
 const bool Exit=Tap(EKeys::Escape)||Tap(EKeys::Tab)||Tap(EKeys::RightMouseButton)||Tap(EKeys::BackSpace)||
    Button(EKeys::Gamepad_FaceButton_Right)||Button(EKeys::Gamepad_Special_Right)||Button(EKeys::Gamepad_Special_Left);
 if(V.Proposed>=0){
  if(Exit||Click(Cancel)){
   V.Proposed=INDEX_NONE;V.Neutral=V.Pad=false;return;
  }
  if(!Confirm&&!Click(Place))return;
  if(V.Prior!=P.Requests.Pending||V.Selection!=V.Proposed||!V.Ready(P)||!P.Requests.Silver(P,V.Proposed)){
   V.Start(P,V.Tab,V.Selection);return;
  }
  const int32 Card=P.Requests.Cards.IndexOfByKey(V.Proposed);
  if(Card>=0)Row=Card;
  Leave();F.Store();
  Notice=P.TrailPaid()==2?TEXT("Requested. Finish the Gold hunt or earn another eligible elite drop."):
    TEXT("Requested. Your next eligible elite drop will deliver this gun.");
  FluxSound(F.GetWorld(),17);return;
 }
 if(Exit||Click(Back)){Leave();FluxSound(F.GetWorld(),13);return;}
 int32 View=(Tap(EKeys::F)||Button(EKeys::Gamepad_FaceButton_Top))?(V.Tab+1)%FSalvageFinder::TabCount:INDEX_NONE;
 for(int32 K=0;K<FSalvageFinder::TabCount;++K)if(Click(Filter(K)))View=K;
 if(View>=0){V.Start(P,View,V.Selection);FluxSound(F.GetWorld(),13);return;}
 const bool Inspect=Button(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||Click(Kit);
 if(Inspect){
  if(V.Tab!=FSalvageFinder::Gear){V.Start(P,FSalvageFinder::Gear,P.Equipped);return;}
  const int32 Location=P.Owned.IndexOfByKey(V.Selection);
  if(Location>=0){
   F.LootSort=F.LootFilter=0;F.Cursor=Location;Leave();Active=false;
   FluxSound(F.GetWorld(),13);
  }
  return;
 }
 for(int32 Col=0;Col<2;++Col)for(int32 K=0;K<FSalvageFinder::Rows;++K)if(Click(Cell(Col,K))){
  const int32 At=(Col?V.ItemRow:V.FamilyRow)/FSalvageFinder::Rows*FSalvageFinder::Rows+K;
  if(At<(Col?V.Count():V.List.Num())){
   if(Col)V.ItemRow=At;
   else{V.FamilyRow=At;V.ItemRow=0;}
   V.Right=Col!=0;V.Refresh(P);FluxSound(F.GetWorld(),13);
  }
  return;
 }
 int32 Side=0,Vertical=0;
 if(V.Pad){
  const auto AX=F.PadFeel.MoveRaw.X,AY=F.PadFeel.MoveRaw.Y;
  if(FMath::Max(FMath::Abs(AX),FMath::Abs(AY))<.30)V.StickReady=true;
  else if(V.StickReady&&FMath::Max(FMath::Abs(AX),FMath::Abs(AY))>.70){
   V.StickReady=false;
   if(FMath::Abs(AX)>FMath::Abs(AY)+.1)Side=AX>0?1:-1;
   if(FMath::Abs(AY)>FMath::Abs(AX)+.1)Vertical=AY>0?-1:1;
  }
 }
 const int32 DX=int(Side>0||Tap(EKeys::Right)||Button(EKeys::Gamepad_DPad_Right))-
                  int(Side<0||Tap(EKeys::Left)||Button(EKeys::Gamepad_DPad_Left));
 const int32 DY=int(Vertical>0||Tap(EKeys::Down)||Tap(EKeys::MouseScrollDown)||Button(EKeys::Gamepad_DPad_Down))-
                  int(Vertical<0||Tap(EKeys::Up)||Tap(EKeys::MouseScrollUp)||Button(EKeys::Gamepad_DPad_Up));
 const int32 Page=int(Tap(EKeys::E)||Tap(EKeys::PageDown)||Button(EKeys::Gamepad_RightShoulder)||Click(Next))-
                  int(Tap(EKeys::Q)||Tap(EKeys::PageUp)||Button(EKeys::Gamepad_LeftShoulder)||Click(Prev));
 if(DX||DY||Page){
  if(DX)V.Right=DX>0&&V.Selection>=0;
  else V.Step(P,Page?Page:DY,Page!=0);
  FluxSound(F.GetWorld(),13);return;
 }
 if(!(Confirm||Click(Okay))||V.Selection<0)return;
 if(!V.Right){V.Right=true;return;}
 if(!V.Ready(P))return;
 V.Proposed=V.Selection;V.Prior=P.Requests.Pending;V.Neutral=V.Pad=false;
 FluxSound(F.GetWorld(),13);
}

void FSalvageFinder::Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 using namespace SilverShelf;
 if(!Open||!F.P||Owner.Get()!=F.P.Get()||!Canvas||!HUD)return;
 const auto& P=*F.P;
 const auto& Book=P.Requests;
 const auto& M=F.Pointer;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280.f*U)*.5f,Y0=(Canvas->SizeY-720.f*U)*.5f;
 const FLinearColor Ink(.004f,.010f,.021f),Panel(.012f,.030f,.050f),Slate(.022f,.051f,.078f),
   Hover(.045f,.103f,.145f),Rail(.076f,.147f,.211f),White(.94f,.98f,1),Fog(.51f,.68f,.79f),
   Mint(.20f,.95f,.81f),Violet(.72f,.54f,1.f),Honey(1.f,.68f,.23f);
 auto Fill=[&](float X,float Y,float W,float H,FLinearColor Shade){
  if(W>0&&H>0)HUD->DrawRect(Shade,X0+X*U,Y0+Y*U,W*U,H*U);
 };
 auto Text=[&](const FString& Caption,float X,float Y,float Width,float Size,FLinearColor Shade,bool Center=false){
  const float Fit=FMath::Min(Size,Size*Width/FMath::Max(1.f,FluxTextWidth(Caption,Size)));
  FluxText(Canvas,Caption,X0+(X+(Center?.5f*Width:0))*U,Y0+(Y+.45f*(Size-Fit))*U,Fit*U,Shade,Center);
 };
 auto Hot=[&](Box B){return M.Over(B.X,B.Y,B.W,B.H);};
 auto Button=[&](Box B,const FString& Label,FLinearColor Tint,bool Lit=false){
  const bool Over=Hot(B);
  Fill(B.X,B.Y,B.W,B.H,Over?White:Lit?Tint:Slate);
  Text(Label,B.X+7,B.Y+B.H*.5f-10,B.W-14,17,Over||Lit?Ink:Tint,true);
 };
 auto Marker=[&](float X,float Y,float W,float Value,FLinearColor Tint){
  Fill(X,Y,W,4,Rail);
  Fill(X,Y,W*FMath::Clamp(Value,0.f,1.f),4,Tint);
 };
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 Fill(30,22,1220,676,Panel);Fill(30,22,1220,3,Violet);
 Text(TEXT("FIND A GUN"),49,35,320,33,White);
 Text(FString::Printf(TEXT("ELITE REQUEST    /    SECTOR %d    /    LV %d"),P.Wave,P.Level),50,76,349,16,Violet);
 const int32 Earned=P.TrailPaid();
 const bool Paid=!Book.OpenFor(P);
 Text(FString::Printf(TEXT("%d / %d   GUNS"),P.Owned.Num(),P.GunCount()),424,47,202,17,White);
 Text(FString::Printf(TEXT("%d / %d   FAMILIES"),Represented,Families.Num()),665,47,206,17,White);
 Marker(424,78,203,float(P.Owned.Num())/FMath::Max(1,P.GunCount()),Mint);
 Marker(665,78,204,float(Represented)/FMath::Max(1,Families.Num()),Mint);
 Fill(898,39,332,56,Slate);
 Text(Paid?TEXT("REQUEST FILLED"):P.ReadOnly()?TEXT("VIEW ONLY"):Book.Pending>=0&&Earned>=2?TEXT("REQUEST PENDING"):Earned>=2?TEXT("SILVER REQUEST READY"):
    Earned==1?TEXT("BRONZE    /    EARN SILVER"):TEXT("DRIFT HUNT    /    EARN SILVER"),905,44,318,18,Paid?Fog:Earned>=2?Mint:Violet,true);
 const int32 Goal=Paid?Book.Received:Book.Pending;
 Text(Goal>=0&&Goal<P.GunCount()?FString(P.Gun(Goal).Name):FString(TEXT("One request per sector")),905,69,318,16,Goal>=0?Honey:Fog,true);
 for(int32 I=0;I<TabCount;++I){
  const auto B=Filter(I);
  const bool Chosen=Tab==I,Over=Hot(B);
  Fill(B.X,B.Y,B.W,B.H,Over?White:Chosen?Mint:Slate);
  Text(Tabs[I],B.X+12,B.Y+10,151,18,Over||Chosen?Ink:White);
  Text(FString::FromInt(Totals[I]),B.X+168,B.Y+10,54,18,Over||Chosen?Ink:Fog,true);
 }
 Text(!Right?TEXT(">   FAMILY"):TEXT("FAMILY"),50,171,213,18,!Right?Mint:Fog);
 Text(TEXT("OWNED"),272,173,95,15,Fog,true);
 Text(Right?TEXT(">   GUN"):TEXT("GUN"),385,171,248,18,Right?Mint:Fog);
 Text(Tab==Gear?TEXT("MASTERY"):TEXT("ACCESS"),642,173,117,15,Fog,true);
 Text(TEXT("WEAPON PROFILE"),792,171,292,18,Violet);
 if(Selection>=0)Text(FString::Printf(TEXT("ID %04d"),Selection),1114,173,102,15,Fog,true);
 for(int32 Column=0;Column<2;++Column){
  const int32 Current=Column?ItemRow:FamilyRow;
  const int32 Size=Column?Count():List.Num();
  for(int32 I=0;I<Rows;++I){
   const int32 At=Current/Rows*Rows+I;
   const auto B=Cell(Column,I);
   const bool On=At<Size&&At==Current,Chosen=On&&Right==bool(Column);
   Fill(B.X,B.Y,B.W,B.H,Chosen?Mint:On||Hot(B)?Hover:I%2?Slate:Ink);
   if(At>=Size)continue;
   const auto Tint=Chosen?Ink:On?Mint:White;
   if(On&&!Chosen)Fill(B.X,B.Y,3,B.H,Mint);
   if(!Column){
    const auto Model=List[At];
    const auto& Group=Families[Model];
    Text(FluxRequestUI::Family(Model),B.X+12,B.Y+10,211,17,Tint);
    Text(FString::Printf(TEXT("%d / %d"),Group.Have,Group.Total),B.X+223,B.Y+10,95,16,
       Chosen?Ink:!Group.Have?Violet:Group.Have==Group.Total?Mint:Fog,true);
   }else{
    const int32 Id=Families[Family()].Items[At];
    const auto& G=P.Gun(Id);
    const bool Queued=Id==Goal;
    Text(G.Name,B.X+13,B.Y+9,247,18,Tint);
    const FString Tag=Queued?FString(Paid?TEXT("Received"):TEXT("Requested")):Tab==Gear?
      FString::Printf(TEXT("MK %d"),P.GunLevel(Id)):Special(P,Id)?FString(TEXT("Dungeon")):
      FString::Printf(TEXT("LV %d"),G.Unlock);
    Text(Tag,B.X+265,B.Y+10,114,16,Chosen?Ink:Queued?Honey:Tab==Later?Violet:Fog,true);
   }
  }
  Text(Size?FString::Printf(TEXT("%d of %d     /     Page %d of %d"),Current+1,Size,1+Current/Rows,(Size+Rows-1)/Rows):
        FString(TEXT("No matches")),Column?383:50,551,Column?385:320,15,Fog,true);
 }
 const bool CanOrder=Ready(P);
 Fill(778,203,453,365,Ink);
 if(Selection>=0){
  const auto& G=P.Gun(Selection);
  const bool Known=Tab==Gear;
  Text(G.Name,793,215,411,26,White);
  const FString Type=Known?FString::Printf(TEXT("%s    /    %s"),P.RarityName(Selection),
     P.Equipped==Selection?TEXT("Equipped"):TEXT("Starred")):Tab==Later?FString(TEXT("Locked")):
     Families[Family()].Have?FString(TEXT("First copy")):FString(TEXT("New family"));
  Text(Type,794,250,240,17,Known?P.LootColor(Selection):Mint);
  if(FluxMastery::Gun(P.Calling(),G.Model))Text(TEXT("CLASS FIT"),1063,250,148,16,Honey,true);
  Fill(793,278,423,120,Slate);
  for(int32 J=1;J<7;++J)Fill(793+J*60,283,1,110,Rail);
  Fill(797,337,415,1,Rail);
  FluxArmory::Preview(Canvas,AuroraBook::Preview(Selection,G.Model),FAuroraRig::InstrumentPreview(P,Selection),
       FVector2D(X0+U*1004,Y0+U*338),.88f*U);
  const TCHAR* const Labels[]={TEXT("BASE HIT"),TEXT("INTERVAL"),TEXT("MAG"),TEXT("RELOAD")};
  const FString Stats[]={FString::Printf(TEXT("%.1f x%d"),G.Power,G.Pellets),FString::Printf(TEXT("%.3f s"),G.Interval),
    FString::FromInt(G.Mag),FString::Printf(TEXT("%.2f s"),G.Reload)};
  for(int32 J=0;J<4;++J){
   Text(Labels[J],793+J*106,411,100,14,Fog,true);
   Text(Stats[J],793+J*106,432,100,18,White,true);
  }
  Text(FluxRequestUI::Technique(Selection),795,464,419,17,White,true);
  Text(FString::Printf(TEXT("Signature    /    %s"),P.SignatureName(Selection)),795,490,419,16,Fog,true);
  Fill(793,518,423,35,Slate);
  Text(Gate,800,526,409,17,CanOrder?Mint:Honey,true);
 }else{
  Text(Tab==Unseen?TEXT("No new families ready"):Tab==Affinity?TEXT("No missing class matches"):
       Tab==Later?TEXT("No locked guns"):Tab==Missing?TEXT("No eligible guns missing"):TEXT("No starred guns"),
       798,305,412,25,White,true);
  Text(Totals[Missing]?TEXT("Choose Missing to see every eligible first copy."):
       TEXT("Try Held + starred for an upgrade."),798,353,412,17,Fog,true);
 }
 const TCHAR* Tip=Paid?TEXT("One request was filled this sector. Browse now or return after advancing."):
   Earned<2?TEXT("Defeat two violet marks with at least one listed finish. Open the map, then RB / K for methods."):
   !Totals[Missing]?TEXT("No eligible first copies remain. Request the held gun or a starred gun for an upgrade."):
   Tab==Gear?TEXT("Eligible discoveries take priority. Inspect your gear or choose a missing gun."):
   Tab==Later?TEXT("Locked guns are previews. Dungeon weapons require their first clear in Expedition."):
   Earned==3?TEXT("Gold is claimed. You can still pick a target for the next eligible elite drop."):
   TEXT("Choose one target before Gold. Every third focused duplicate and mandatory introductions still take priority.");
 Text(Tip,51,585,1178,18,White,true);
 Button(Prev,TEXT("LB / Q    Prev page"),Fog);Button(Next,TEXT("RB / E    Next page"),Fog);
 Button(Kit,Tab==Gear?TEXT("X / R    Inspect gun"):TEXT("X / R    Held + starred"),White);
 Button(Okay,Selection<0?TEXT("No selection"):!Right?TEXT("A / Enter    Choose gun"):
         CanOrder?TEXT("A / Enter    Review request"):TEXT("Preview only"),CanOrder?Mint:Fog,CanOrder&&Right);
 Button(Back,TEXT("B / Esc    Back"),White);
 Text(TEXT("D-pad / arrows    Switch columns and move        /        Y / F    Next filter        /        Inspect keeps your gun equipped"),
   50,676,1180,15,Fog,true);
 if(Proposed<0)return;
 HUD->DrawRect(FLinearColor(0,0,0,.79f),0,0,Canvas->SizeX,Canvas->SizeY);
 Fill(301,241,678,232,Panel);Fill(301,241,678,3,Honey);
 Text(Prior>=0?TEXT("Replace the current request?"):TEXT("Place a Silver request?"),320,263,640,29,White,true);
 Text(Prior>=0?FString::Printf(TEXT("%s     >     %s"),P.Gun(Prior).Name,P.Gun(Proposed).Name):
    FString(P.Gun(Proposed).Name),318,307,644,23,Honey,true);
 Text(TEXT("Your next eligible elite drop pays this request. One per sector."),318,350,644,17,Fog,true);
 Button(Place,TEXT("A / Enter    Confirm"),Mint,true);
 Button(Cancel,TEXT("B / Esc    Cancel"),White);
}
