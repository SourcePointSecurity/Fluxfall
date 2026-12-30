#include "TalentDeck.h"
#include "TrainingMap.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace FluxTalent
{
 static constexpr int Sections[]={Specialization,Operator,Weapon,Spell,Spell,Plate};
 static int SubjectAt(const UFluxSave& P,int Option){return Owner(P,Sections[Option],Option==4?1:0);}
}

bool FFluxTalentDesk::Available(const AField& F)
{
 return FPetDesk::Enabled(F)&&!F.PetDesk.Active&&!F.Lighthouse.Book.Active()&&!F.HeroPage&&!F.Chart;
}

void FFluxTalentDesk::Enter(AField& F,APlayerController& PC)
{
 if(!Available(F))return;
 *this={};Active=true;
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 FluxSoundAtGain(F.GetWorld(),922,.55f);
}

void FFluxTalentDesk::Say(AField& F,const FString& Text,bool Warn,int Cue)
{
 Notice=Text;Until=F.Clock+2.5f;
 FluxSoundAtGain(F.GetWorld(),Warn?822:Cue,.55f);
}

void FFluxTalentDesk::Select(int N)
{
 Target=N;
 Route=FluxTalent::Route(Plan.Draft,Target,Plan.Allowance);
 HasRoute=Route.Bits!=0||FluxTalent::Has(Plan.Draft,Target);
}

void FFluxTalentDesk::BeginPage(AField& F,int Item)
{
 using namespace FluxTalent;
 const auto& P=*F.P;
 const int K=Sections[Item],I=SubjectAt(P,Item);
 if(I<0)return;
 Index=Item;Editing=true;Discard=false;Recipe=-1;Neutral=Center=false;Direction=0;
 Until=0;
 Plan.Start(K,I,Read(P,K,I),Points(P,K,I));
 // Focus an immediately available investment, even on a half-finished draft.
 int Focus=0;
 for(int N=0;N<Nodes;++N)if(!Has(Plan.Draft,N)&&Ready(Plan.Draft,N)){Focus=N;break;}
 Select(Focus);
 FluxSoundAtGain(F.GetWorld(),922,.57f);
}

void FFluxTalentDesk::Back(AField& F,APlayerController& PC,bool Resume)
{
 if(Editing&&Plan.Dirty()&&!Discard){
  Discard=true;Neutral=false;
  Say(F,TEXT("Discard edits? Back or Resume again discards. Apply to keep."),true);
  return;
 }
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 F.Firing=false;F.PadFeel.TriggerHeld=false;
 FluxSoundAtGain(F.GetWorld(),924,.52f);
 if(Editing&&!Resume){
  Editing=Neutral=Center=Discard=false;Direction=0;Until=0;Plan={};return;
 }
 if(Resume){F.Menu=F.Tree=false;F.Node=0;}
 *this={};
}

void FFluxTalentDesk::Open(AField& F,APlayerController& PC)
{
 int Item=Index;
 if(Item<6){
  if(Item!=5||F.P->Plate>=0){BeginPage(F,Item);return;}
  Item=15;
 }
 *this={};F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 F.Firing=false;F.PadFeel.TriggerHeld=false;
 if(Item>=6&&Item<11){
  F.Node=(Item-6)*15;
  if(F.Node==60)F.School=F.P->SpellSlot(0);
 }else if(Item==11){
  F.Technique.Open(F);
 }else if(Item==12){
  F.PetDesk.Open(F,PC);
 }else{
  F.Tree=false;F.Node=0;F.Cursor=F.P->Owned.IndexOfByKey(F.P->Equipped);F.LootFilter=0;
  if(Item==17){F.ArmoryDesk.Restore(F);return;}
  F.HeroPage=true;F.HeroNode=0;F.CrewMenu.Reset();
  if(Item==14)F.Paths.Open(F);
  if(Item==15)F.Ward.Open(F);
  if(Item==16)F.Builds.Open(F);
 }
}

bool FFluxTalentDesk::Commit(AField& F)
{
 if(!Editing||!Available(F)||!Plan.Dirty())return false;
 auto& P=*F.P;
 if(FluxTalent::SubjectAt(P,Index)!=Plan.Subject)return false;
 const float OldHP=P.MaxHP(),Scale=P.Cooldown(),Reload=P.ReloadTime(),Interval=P.IntervalFor(P.Equipped);
 if(!FluxTalent::Apply(P,Plan))return false;
 // Preserve fractions in both directions. Swapping a draft cannot heal, reload
 // or finish a timer. Running spells and fired shots retain their own snapshots.
 const float NewHP=P.MaxHP();
 if(NewHP!=OldHP&&OldHP>0){
  F.HP=FMath::Min(NewHP,(F.HP/OldHP)*NewHP);
  if(NewHP<OldHP&&F.Shield>0)F.Shield*=NewHP/OldHP;
  F.Ward.Reserve=FMath::Min(F.Ward.Reserve,NewHP*F.Ward.Current.Reserve*.01f);
 }
 const float Ratio=P.Cooldown()/FMath::Max(Scale,.001f);
 if(F.Heal>0)F.Heal*=Ratio;
 if(F.Pulse>0)F.Pulse*=Ratio;
 if(F.Fire>0&&Interval>0)F.Fire*=P.IntervalFor(P.Equipped)/Interval;
 if(F.Reload>0&&Reload>0)F.Reload*=P.ReloadTime()/Reload;
 F.Ammo=FMath::Clamp(F.Ammo,0,P.Magazine());F.Mags.Add(P.Equipped,F.Ammo);
 if(Plan.PageId==FluxTalent::Plate)F.Ward.Change();
 F.Store();
 Plan.Start(Plan.PageId,Plan.Subject,Plan.Draft,Plan.Allowance);
 Select(Target);Recipe=-1;Neutral=false;Discard=false;
 Say(F,F.SaveFail?TEXT("Save failed. This build is active in memory."):TEXT("Training applied."),F.SaveFail,925);
 return true;
}

void FFluxTalentDesk::Input(AField& F,APlayerController& PC,bool Accept,bool Finish,float Dt)
{
 using namespace FluxTalent;
 if(!Available(F)||Index<0||Index>=18||(Editing&&Index>=6)){*this={};return;}
 if(FTrainingMap::Handle(*this,F,PC,Accept,Finish,Dt))return;
 auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Pad=[&](FKey Key){return !F.Rejoin.BlockPad&&Tap(Key);};
 auto Axis=[&](FKey Key){return F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(Key);};
 auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 auto Button=[&](int N){return Hit(46+199*N,651,190,46);};
 const auto& P=*F.P;
 if(Editing&&(SubjectAt(P,Index)!=Plan.Subject||Read(P,Plan.PageId,Plan.Subject)!=Plan.Original||
    Points(P,Plan.PageId,Plan.Subject)!=Plan.Allowance)){
  Editing=Discard=Neutral=Center=false;Plan={};
  Say(F,TEXT("Loadout changed. Reopen this tree to see the current points."),true);
  return;
 }
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Right)&&!Held(EKeys::Escape)&&!Held(EKeys::Gamepad_FaceButton_Left)&&
   !Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::C)&&!Held(EKeys::R)&&!Held(EKeys::P)&&
   !Held(EKeys::Gamepad_Special_Right)&&!Held(EKeys::Gamepad_Special_Left)&&!Held(EKeys::BackSpace)&&
   !Held(EKeys::Gamepad_RightShoulder)&&!Held(EKeys::Gamepad_LeftShoulder)&&!Held(EKeys::LeftMouseButton)&&
   !Held(EKeys::Gamepad_RightTrigger)&&Axis(EKeys::Gamepad_RightTriggerAxis)<.18f;
  return;
 }
 const bool Resume=Pad(EKeys::Gamepad_Special_Right)||Tap(EKeys::Tab)||(!Editing&&Button(4));
 const bool Return=Pad(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Button(5);
 if(Resume||Return){Back(F,PC,Resume);return;}

 const float X=Axis(EKeys::Gamepad_LeftX),Y=Axis(EKeys::Gamepad_LeftY);
 if(FMath::Abs(X)<.33f&&FMath::Abs(Y)<.33f)Center=true;
 int DX=int(Pad(EKeys::Gamepad_DPad_Right)||Tap(EKeys::D)||Tap(EKeys::Right))-
        int(Pad(EKeys::Gamepad_DPad_Left)||Tap(EKeys::A)||Tap(EKeys::Left));
 int DY=int(Pad(EKeys::Gamepad_DPad_Down)||Tap(EKeys::S)||Tap(EKeys::Down)||Tap(EKeys::MouseScrollDown))-
        int(Pad(EKeys::Gamepad_DPad_Up)||Tap(EKeys::W)||Tap(EKeys::Up)||Tap(EKeys::MouseScrollUp));
 const int Stick=Center?(FMath::Abs(X)>FMath::Abs(Y)?(X>.59f?1:X<-.59f?-1:0):(Y>.59f?-2:Y<-.59f?2:0)):0;
 Repeat-=Dt;
 if(Stick&&(Direction!=Stick||Repeat<=0)){
  if(!DX&&!DY){if(FMath::Abs(Stick)==1)DX=Stick;else DY=Stick/2;}
  Repeat=Direction==Stick?.145f:.37f;
 }
 Direction=Stick;
 const int PageStep=int(Pad(EKeys::Gamepad_RightShoulder)||Tap(EKeys::E)||Hit(1058,40,177,48))-
                    int(Pad(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Q)||Hit(871,40,177,48));
 if(PageStep||DX||DY){
  Discard=false;Until=0;
  if(Editing&&PageStep){
   if(Plan.Dirty()){Say(F,TEXT("Apply or discard this preview before switching trees."),true);return;}
   const int Count=P.Plate<0?5:6;
   BeginPage(F,(Index+PageStep+Count)%Count);return;
  }
  if(Editing)Select(Shift(Target,DX,DY));
  else Index=((Index/6+(PageStep?PageStep:DX)+3)%3)*6+((Index%6+DY+6)%6);
  FluxSoundAtGain(F.GetWorld(),820,.42f);return;
 }
 Accept|=Tap(EKeys::Enter)||Button(0);
 if(!Editing){
  for(int I=0;I<18;++I)if(Hit(45+402*(I/6),141+78*(I%6),386,69)){
   Index=I;Open(F,PC);return;
  }
  if(Accept)Open(F,PC);
  return;
 }
 for(int I=0;I<Nodes;++I)if(Hit(45+260*(I%3),169+86*(I/3),238,66)){
  Select(I);Discard=false;Until=0;return;
 }
 const bool Preview=Pad(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::C)||Button(1);
 const bool Clear=Pad(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||Button(2);
 const bool Undo=Pad(EKeys::Gamepad_Special_Left)||Tap(EKeys::BackSpace)||Button(3);
 Finish|=Button(4);
 if(int(Accept)+int(Preview)+int(Clear)+int(Undo)+int(Finish)!=1)return;
 Discard=false;Until=0;
 if(Finish){
  if(!Plan.Dirty()){Say(F,TEXT("Your build is already up to date."));return;}
  if(!Commit(F))Say(F,P.ReadOnly()?TEXT("Protected profile. Preview only."):TEXT("Loadout changed. Please reopen the tree."),true);
  return;
 }
 if(Preview){
  if(!Plan.Allowance){Say(F,TEXT("Earn the first point to try a path."),true);return;}
  Recipe=(Recipe+1)%3;
  Plan.Set(FluxTalent::Recipe(Recipe,Plan.Allowance));
  Select(Routes[Recipe][Plan.Allowance-1]);
  Say(F,FString::Printf(TEXT("Trying %s     /     Use Apply to keep this path."),Lane(Plan.PageId,Plan.Subject,Recipe)));return;
 }
 Recipe=-1;
 if(Undo){
  if(!Plan.Undo()){Say(F,TEXT("No changes to undo."));return;}
  Select(Target);Say(F,Plan.Dirty()?TEXT("Last edit reversed."):TEXT("Original build restored."),false,924);return;
 }
 if(Clear){
  Plan.Set(0);Select(Target);Say(F,TEXT("Blank preview. Undo restores your last selection."),false,924);return;
 }
 if(!Route.Fits){
  Say(F,!HasRoute?TEXT("This route needs a different combination. Try a preset."):
   Spent(Route.Bits)>Limit?TEXT("This route needs more than ten points. Try clearing the preview."):
   FString::Printf(TEXT("Need %d more point%s. Try a different route."),Spent(Route.Bits)-Plan.Allowance,
    Spent(Route.Bits)-Plan.Allowance==1?TEXT(""):TEXT("s")),true);
  return;
 }
 if(Plan.Set(Route.Bits)){
  const int Add=Route.Added,Remove=Route.Removed;
  Select(Target);
  Say(F,FString::Printf(TEXT("Preview     /     %d added     %d returned     /     Apply to keep."),Add,Remove));
 }
}
