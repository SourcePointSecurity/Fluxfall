#include "ArmorShop.h"
#include "Field.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace FluxDressing
{
 namespace A=FluxAttire;
 FLinearColor Brush(unsigned Hue){return FLinearColor::FromSRGBColor(FColor((Hue>>16)&255,(Hue>>8)&255,Hue&255));}
 FLinearColor Color(int Tier){return Tier>=0&&Tier<A::Tiers?Brush(A::Hue[Tier]):FLinearColor(.37f,.44f,.52f);}
 FLinearColor Dye(int Index){return Index>0&&Index<A::Dyes?Brush(A::Swatches[Index]):FLinearColor::Transparent;}
 FString Short(int Id){
  if(!A::Valid(Id))return TEXT("Empty");
  return ANSI_TO_TCHAR(A::Ring(Id)?A::BandNames[A::CutOf(Id)]:A::Sets[A::Set(Id)]);
 }
 FString Name(int Id){
  if(!A::Valid(Id))return TEXT("Empty");
  const FString Title=Short(Id);
  if(A::Cape(Id)>=0)return Title+TEXT(" Cape");
  if(A::Ring(Id))return Title.EndsWith(TEXT(" ring"))?Title:Title+TEXT(" Ring");
  return Title+TEXT(" ")+FString(ANSI_TO_TCHAR(A::Location[A::SlotOf(Id)]));
 }
 FFieldSuit::FKit Figure(const UFluxSave& P,int32 Slot,int32 Id,int32 Tint,int32 Code){
  FFieldSuit::FKit Kit;Kit.Hero=P.Hero;
  Kit.Mantle=VictoryMantles::Ledger(P).Allowed(P.Attire.Mantle);
  const auto& G=P.Attire;
  for(int I=0;I<A::Places;++I){
   const bool Edit=I==Slot;
   const int Item=Edit?Id:G.At(I);
   if(!A::Fits(I,Item)||(!Edit&&Item==Id))continue;
   auto& Piece=Kit.Slot[I];
   Piece.Cut=A::CutOf(Item);
   Piece.Tier=FMath::Max(0,G.Tier(Item));
   Piece.Tint=Dye(Edit?Tint:G.Paint(Item));Piece.Gem=Color(Piece.Tier);
   for(int J=0;J<A::Tracks;++J)Piece.Ranks[J]=A::Ranks(Edit?Code:G.Code(Item),J);
  }
  return Kit;
 }
}
bool FArmorShop::Pending(const UFluxSave& P)const
{
 const auto& G=P.Attire;
 return G.Tier(Id())>=0&&(G.Code(Id())!=Draft||G.Paint(Id())!=Dye);
}
void FArmorShop::Select(AField& F,int32 SlotId,int32 Cut)
{
 namespace A=FluxAttire;
 if(!A::LocationOK(SlotId))return;
 const auto& G=F.P->Attire;
 const int Old=Slot;
 Slot=SlotId;
 if(Cut<0||Cut>=A::Options(Slot)){
  Cut=A::CutOf(G.At(Slot));
  if(Cut<0){
   // Prefer the latest drop for that socket. Otherwise lead with a piece
   // the player already owns, avoiding the other nine occupied fingers.
   if(A::Fits(Slot,Recent)&&G.Where(Recent)<0)Cut=A::CutOf(Recent);
   for(int I=0;Cut<0&&I<A::Options(Slot);++I){
    const int Item=A::Item(Slot,I);
    if(G.Tier(Item)>=0&&G.Where(Item)<0)Cut=I;
   }
  }
 }
 Choice=FMath::Max(0,Cut);
 Draft=G.Code(Id());Dye=G.Paint(Id());
 Prompt=EPrompt::None;Compare=false;Training=false;Unworn=false;
 Notice.Reset();Track=0;
 if(Old!=Slot){
  Pitch=0;Idle=0;
  if(Zoom){Yaw=YawSpeed=0;Auto=Drag=false;}
  else if(Slot==A::Cloak||Old==A::Cloak){
   Yaw=Slot==A::Cloak?165.f:-17.f;YawSpeed=0;Drag=false;
  }
 }
}
void FArmorShop::Open(AField& F)
{
 if(Active||!F.P||!F.P->Attire.Ready()||!F.Eye||!F.Weapon)return;
 F.Deck.Hide(F,true);F.BlockTrigger=true;
 Fov=F.Eye->FieldOfView;
 OriginalHidden=F.Weapon->bHiddenInGame;
 F.Weapon->SetHiddenInGame(true,true);F.DisplayGun->SetVisibility(false);
 F.FlashLight->SetIntensity(0);F.Eye->SetFieldOfView(56);
 if(auto* S=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")))){
  S->SetRelativeScale3D(FVector(.004,2.15,2.85));S->SetVisibility(true);
 }
 Mantles=VictoryMantles::FCollection{};
 Active=true;Auto=F.Tune[6]>.5f;Zoom=Compare=Drag=Ready=false;
 Yaw=-18;Pitch=YawSpeed=Idle=0;LastDir=0;
 Select(F,FMath::Clamp(Slot,0,FluxAttire::Places-1));
 View(F);
 FluxSoundAtGain(F.GetWorld(),FluxAcoustic::Navigation,.52f);
}
void FArmorShop::Leave(AField& F,APlayerController* PC)
{
 if(!Active)return;
 Figure.Hide(F);
 Mantles=VictoryMantles::FCollection{};
 if(F.Eye)F.Eye->SetFieldOfView(Fov);
 if(F.Weapon)F.Weapon->SetHiddenInGame(OriginalHidden,true);
 if(F.Bench)F.Bench->SetIntensity(0);
 if(auto* S=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")))){
  S->SetRelativeScale3D(FVector(.004,1.3,1.1));S->SetVisibility(false);
 }
 Active=Zoom=Compare=Drag=Training=false;Prompt=EPrompt::None;
 F.Firing=false;F.BlockTrigger=true;
 if(PC){F.PadFeel.Exit(F,*PC);F.Quick.Fence(F,*PC);}
}
void FArmorShop::View(AField& F)
{
 if(!Active||!F.P)return;
 if(Mantles.Active){
  auto Preview=FluxDressing::Figure(*F.P);
  if(!Compare)Mantles.Adapt(Preview);
  Figure.Show(F,Preview,Mantles.Location(),Zoom,Yaw,Pitch);
  return;
 }
 const auto Model=Compare?FluxDressing::Figure(*F.P):FluxDressing::Figure(*F.P,Slot,Unworn?-1:Id(),Dye,Draft);
 Figure.Show(F,Model,Slot,Zoom,Yaw,Pitch);
}
void FArmorShop::Keep(AField& F,const FString& Feedback)
{
 const bool Local=F.Practice||F.Proof.Active;
 if(!Local)F.Store();
 Notice=F.SaveFail&&!Local?TEXT("Save failed. Apply to retry."):Feedback;
 FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathApply,.46f);
}
void FArmorShop::Apply(AField& F,bool Remove)
{
 auto& P=*F.P;auto& G=P.Attire;
 if(P.ReadOnly()&&!F.Practice){Notice=TEXT("This profile is read only.");return;}
 if(!Remove&&G.Tier(Id())<0){Notice=TEXT("Forge this piece or find it in combat.");return;}
 if(Remove&&G.At(Slot)<0){Notice=TEXT("Nothing worn here.");return;}
 const float Old=FMath::Max(1.f,P.MaxHP()),Reload=FMath::Max(.01f,P.ReloadTime());
 const int Item=Remove?INDEX_NONE:Id();
 if(!G.Set(Slot,Item,Remove?0:Dye,Remove?0:Draft)){Notice=TEXT("Review your item rank and points.");return;}
 F.HP=FMath::Clamp(F.HP/Old,0.f,1.f)*P.MaxHP();
 if(F.Reload>0)F.Reload*=P.ReloadTime()/Reload;
 Compare=false;Training=false;Prompt=EPrompt::None;Unworn=Remove;
 Draft=G.Code(Id());Dye=G.Paint(Id());
 Keep(F,Remove?TEXT("Unequipped. All upgrades kept."):FString(TEXT("Equipped   /   "))+FluxDressing::Short(Item));
}

void FArmorShop::Input(AField& F,APlayerController& PC,bool Accept,float Dt)
{
 namespace A=FluxAttire;
 if(!Active)return;
 if(!F.P||!F.Ward.Active||!F.Menu||!F.HeroPage){Leave(F,&PC);return;}
 auto& P=*F.P;auto& G=P.Attire;
 const auto& M=F.Pointer;
 auto Key=[&](FKey K){return (!K.IsGamepadKey()||!F.Rejoin.BlockPad)&&PC.WasInputKeyJustPressed(K);};
 auto Tap=[&](FKey K,FKey Alt){return Key(K)||Key(Alt);};
 auto Click=[&](float X,float Y,float W,float H){return M.Hit(X,Y,W,H);};
 auto Sound=[&](){FluxSoundAtGain(F.GetWorld(),FluxAcoustic::Navigation,.32f);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Key(EKeys::RightMouseButton);
 const bool Ok=Accept||Key(EKeys::Enter)||Key(EKeys::Gamepad_FaceButton_Bottom);
 const bool Start=Tap(EKeys::Gamepad_Special_Right,EKeys::F);
 const int Item=Id();
 const int Points=A::Limit(G.Experience(Item));
 const int Equipped=G.At(Slot);
 if(Prompt!=EPrompt::None){
  if(Back||Click(648,408,202,48)){
   Prompt=EPrompt::None;Notice.Reset();Sound();
  }else if(Ok||Click(430,408,202,48)){
   const auto Prev=Prompt;Prompt=EPrompt::None;
   if(Prev==EPrompt::Move)Apply(F);
   if(Prev==EPrompt::ExitTree){
    if(Training)Select(F,Slot,Choice);else Leave(F,&PC);
   }
   if(Prev==EPrompt::Purchase){
    const float Fraction=F.HP/FMath::Max(1.f,P.MaxHP());
    const float Reload=FMath::Max(.01f,P.ReloadTime());
    if(F.Practice||F.Proof.Active||P.ReadOnly()||!G.Purchase(Item,P.Level,Ask,P.Alloy)){
     Notice=TEXT("Price changed. No Alloy spent.");
    }else{
     F.HP=FMath::Clamp(Fraction,0.f,1.f)*P.MaxHP();
     if(F.Reload>0)F.Reload*=P.ReloadTime()/Reload;
     Keep(F,FString::Printf(TEXT("%s    /    %d Alloy spent"),ANSI_TO_TCHAR(A::Grade[G.Tier(Item)]),Ask));
     if(Item>=A::Prior)FluxSoundAtGain(F.GetWorld(),A::Sound(A::Set(Item),3),.31f);
    }
   }
  }
  View(F);return;
 }
 if(Back||Click(1100,24,145,49)){
  if(Mantles.Active){Mantles.Close(*this);Sound();View(F);return;}
  if(Pending(P))Prompt=EPrompt::ExitTree;
  else if(Training)Training=false;
  else {Leave(F,&PC);return;}
  Sound();View(F);return;
 }
 const bool Pad=!F.Rejoin.BlockPad&&F.Rejoin.Foreground;
 auto Axis=[&](FKey K,FKey Minus,FKey Plus){
  float Value=Pad?PC.GetInputAnalogKeyState(K):0.f;
  Value=FMath::Sign(Value)*FMath::Max(0.f,(FMath::Abs(Value)-.15f)/.85f);
  return FMath::Clamp(Value+int(PC.IsInputKeyDown(Plus))-int(PC.IsInputKeyDown(Minus)),-1.f,1.f);
 };
 const float Turn=Axis(EKeys::Gamepad_RightX,EKeys::A,EKeys::D);
 const float Look=Axis(EKeys::Gamepad_RightY,EKeys::S,EKeys::W);
 if(Click(330,96,466,474)){Drag=true;DragX=M.X;DragY=M.Y;}
 if(!PC.IsInputKeyDown(EKeys::LeftMouseButton)||!F.Rejoin.Foreground)Drag=false;
 if(Drag){
  Yaw+=FMath::Clamp(M.X-DragX,-70.f,70.f)*.64f;Pitch+=FMath::Clamp(M.Y-DragY,-50.f,50.f)*.27f;
  DragX=M.X;DragY=M.Y;YawSpeed=0;
 }
 if(Drag||Turn||Look){Auto=false;Idle=0;}
 else Idle+=Dt;
 YawSpeed=FMath::FInterpTo(YawSpeed,Turn*149.f,Dt,14.5f);
 Yaw=FMath::UnwindDegrees(Yaw+Dt*(YawSpeed+(Auto&&Idle>2?9.f:0.f)));
 Pitch=FMath::Clamp(Pitch+Look*Dt*69.f,-24.f,24.f);
 // Each socket has a hand-authored camera angle. A ring should open
 // on the visible hand even if the player was inspecting the cape.
 auto Focus=[&](bool Close){
  if(Close==Zoom)return;
  Zoom=Close;Pitch=YawSpeed=Idle=0;Drag=false;
  if(Zoom){Yaw=0;Auto=false;}
 };
 if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::Z)||Click(337,568,144,37)){Focus(!Zoom);Sound();}
 if(Key(EKeys::Home)||Click(641,568,144,37)){Yaw=Zoom?0:-18;YawSpeed=Pitch=0;Auto=Drag=false;Sound();}
 if(Tap(EKeys::Gamepad_Special_Left,EKeys::SpaceBar)||Click(489,568,144,37)){Auto=!Auto;Idle=3;Sound();}
 const bool Trigger=Pad&&(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.48f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger));
 if(Tap(EKeys::Gamepad_LeftTrigger,EKeys::U)||Click(895,25,193,48)||(Trigger&&Ready)){
  Compare=!Compare;Sound();
 }
 Ready=!Trigger;
 if(M.Over(330,96,466,460)){
  if(Key(EKeys::MouseScrollUp))Focus(true);
  if(Key(EKeys::MouseScrollDown))Focus(false);
 }
 int DX=int(Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right))-int(Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left));
 int DY=int(Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down))-int(Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up));
 if(M.Over(28,95,297,490))DY+=int(Key(EKeys::MouseScrollDown))-int(Key(EKeys::MouseScrollUp));
 const auto Axis2=F.PadFeel.MoveRaw;
 const float Tilt2=Axis2.X*Axis2.X+Axis2.Y*Axis2.Y;
 if(!Pad||Tilt2<.14f)LastDir=0;
 else if(!DX&&!DY&&Tilt2>.48f){
  const int Dir=FMath::Abs(Axis2.Y)>FMath::Abs(Axis2.X)?(Axis2.Y>0?-2:2):(Axis2.X>0?1:-1);
  if(Dir!=LastDir||F.Clock>=Repeat){
   Repeat=F.Clock+(Dir==LastDir?.171f:.38f);LastDir=Dir;
   DX=FMath::Abs(Dir)==1?Dir:0;DY=Dir/2;
  }
 }
 const int Bumper=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const bool Action=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Click(261,642,218,51);
 const bool Train=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::T)||Click(488,642,218,51);
 const bool Tune=Tap(EKeys::Gamepad_LeftThumbstick,EKeys::G)||Click(715,642,218,51);
 const bool Fit=Start||Click(942,642,303,51);
 const bool Remove=Tap(EKeys::Gamepad_RightTrigger,EKeys::Delete)||Click(34,642,218,51);
 if(!Training&&Mantles.Route(*this,F,{Bumper,DX,DY,Key(EKeys::V),Action,Train,Tune,Remove,Ok||Fit})){
  View(F);return;
 }
 auto Commit=[&](){
  const int Old=G.Where(Item);
  if(Old>=0&&Old!=Slot)Prompt=EPrompt::Move;
  else Apply(F);
 };
 if(Training){
  int Step=DX?DX:DY;
  if(Step){Track=(Track+A::Tracks+Step)%A::Tracks;Notice.Reset();Sound();}
  bool Buy=Ok||Tune;
  for(int I=0;I<3;++I)if(Click(825+132*I,244,124,203)){
   if(Track==I)Buy=true;else{Track=I;Sound();}
  }
  if(Action||Buy){
   const int After=A::Change(Draft,Track,Action?-1:1,Points);
   if(After!=Draft){
    Draft=After;Notice.Reset();Compare=false;Unworn=false;
    FluxSoundAtGain(F.GetWorld(),FluxAcoustic::UiRank,.48f);
   }else Notice=Action?TEXT("No ranks here to refund."):A::Ranks(Draft,Track)>=3?
      TEXT("This path is complete."):TEXT("Earn a point every two item levels.");
  }else if(Remove){Draft=0;Notice=TEXT("Preview cleared. Apply to keep.");Compare=false;}
  else if(Train)Training=false;
  else if(Fit)Commit();
 }else{
  const bool Hand=Slot>=A::Body;
  const int Count=A::Options(Slot);
  int Next=Slot;
  if(DY)Next=(Slot+A::Places+DY)%A::Places;
  if(Bumper||Click(35,94,74,41)||Click(113,94,87,41)){
   if(Bumper)Next=Hand?0:A::Body;
   else Next=Click(35,94,74,41)?0:A::Body;
  }
  for(int I=0;I<(Hand?A::Fingers:A::Body);++I)
   if(Click(35,141+I*(Hand?43:31),275,Hand?41:30))Next=I+(Hand?A::Body:0);
  int Cut=Choice;
  const int Page=A::PageSize(Slot,Choice),First=A::PageStart(Slot,Choice);
  const bool Paging=Click(1100,102,120,30)||Key(EKeys::P);
  if(Paging)Cut=A::NextPage(Slot,Choice);
  else if(DX)Cut=(Choice+Count+DX)%Count;
  else if(M.Over(822,184,406,150)){
   const int TurnPage=int(Key(EKeys::MouseScrollDown))-int(Key(EKeys::MouseScrollUp));
   if(TurnPage)Cut=(Choice+Count+TurnPage)%Count;
  }
  for(int I=0;I<Page;++I)
   if(Click(824+I%4*100,190+(I/4)*(Hand?35:70),96,Hand?33:65))Cut=First+I;
  if(Next!=Slot||Cut!=Choice){
   if(Pending(P)){Notice=TEXT("Apply first, or press B to discard.");Sound();}
   else{Select(F,Next,Next==Slot?Cut:INDEX_NONE);Sound();}
  }else if(Action){
   Ask=G.Price(Item,P.Level);
   if(F.Practice||F.Proof.Active||P.ReadOnly())Notice=TEXT("Purchases are off during practice.");
   else if(G.Tier(Item)>=A::Tiers-1)Notice=TEXT("Highest rarity reached.");
   else if(!Ask)Notice=FString::Printf(TEXT("Reach operator level %d."),A::Gates[G.Tier(Item)+1]);
   else if(Ask>P.Alloy)Notice=FString::Printf(TEXT("Need %d more Alloy."),Ask-P.Alloy);
   else Prompt=EPrompt::Purchase;
  }else if(Train){
   if(G.Tier(Item)<0)Notice=TEXT("Collect this piece before training.");
   else {Training=true;Track=0;Notice.Reset();Compare=Unworn=false;Sound();}
  }else if(Tune||M.Hit(826,548,396,41)){
   if(G.Tier(Item)<0)Notice=TEXT("Collect this piece before dyeing.");
   else{
    Dye=(Dye+1)%A::Dyes;
    for(int I=0;I<A::Dyes;++I)if(Click(826+I*44,548,43,41))Dye=I;
    Notice.Reset();Sound();Compare=Unworn=false;
   }
  }else if(Remove&&Equipped>=0){
   if(Pending(P))Notice=TEXT("Apply or discard the preview first.");
   else Apply(F,true);
  }else if(Fit||Ok)Commit();
 }
 View(F);
}
