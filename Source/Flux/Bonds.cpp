#include "Bonds.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

MoonBond::Record UFluxSave::Bond()const
{
 MoonBond::Record R{MoonShield,MoonHart,MoonShieldWave,MoonHartWave,MoonBossWave,MoonTarget,MoonChoice};
 R.Repair(Wave,SpellMK(3));
 return R;
}
void UFluxSave::WriteBond(const MoonBond::Record& R)
{
 MoonShield=R.Guard;MoonHart=R.Run;
 MoonShieldWave=R.GuardAt;MoonHartWave=R.RunAt;MoonBossWave=R.BossAt;
 MoonTarget=R.Track;MoonChoice=R.Code;
}
int32 UFluxSave::WolfForm()const{return Bond().Code/3;}
int32 UFluxSave::WolfGift()const{return Bond().Code%3;}
bool UFluxSave::SelectWolf(int32 Form,int32 Gift)
{
 auto R=Bond();
 if(!R.Pick(Form,Gift,SpellMK(3)))return false;
 MoonChoice=R.Code;
 return true;
}
bool UFluxSave::TrackWolf(int32 Form)
{
 auto R=Bond();
 if(!R.Toggle(Form))return false;
 MoonTarget=R.Track;
 return true;
}
int32 UFluxSave::FindWolf(int32 Enemy,bool FirstBoss,bool Eligible)
{
 if(!Eligible||(!FirstBoss&&!MoonBond::Source(Enemy)))return 0;
 auto R=Bond();
 const int Form=R.Find(Enemy,FirstBoss,Wave,Eligible);
 WriteBond(R);
 return Form;
}

const TCHAR* FCompanionMenu::FormName(int Form)
{
 static const TCHAR* Names[]={TEXT("Spirit Wolf"),TEXT("Shield Hound"),TEXT("Rift Hart")};
 return MoonBond::Legal(Form)?Names[Form]:TEXT("Unknown");
}
const TCHAR* FCompanionMenu::GiftName(int Form,int Gift)
{
 static const TCHAR* Names[][3]={
  {TEXT("Base"),TEXT("Pin"),TEXT("Scent")},
  {TEXT("Base"),TEXT("Bulwark"),TEXT("Riposte")},
  {TEXT("Base"),TEXT("Pursuit"),TEXT("Rend")}
 };
 return MoonBond::Legal(Form)&&MoonBond::Legal(Gift)?Names[Form][Gift]:TEXT("Unknown");
}
FString FCompanionMenu::Lock(const UFluxSave& P,int Form,int Gift)
{
 if(!MoonBond::Legal(Form)||!MoonBond::Legal(Gift))return TEXT("Unknown Moonwell choice.");
 const auto R=P.Bond();
 if(!R.Own(Form))return FString::Printf(TEXT("Collect 2 marks for %s."),FormName(Form));
 if(Gift&&R.Missing(Form))return TEXT("Reach 4 marks and Spirit Wolf MK 3 for gifts.");
 if(Gift&&P.SpellMK(3)<3)return TEXT("Cast Spirit Wolf to reach MK 3 for gifts.");
 return {};
}
bool FCompanionMenu::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 if(F.Rituals.Review.Active())return false;
 const bool Toggle=Press(EKeys::Gamepad_RightThumbstick,EKeys::N)||
  (Open?SpellDesk::Back.Hit(F.Pointer):SpellDesk::Forms.Hit(F.Pointer));
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
   PC.WasInputKeyJustPressed(EKeys::G)||PC.WasInputKeyJustPressed(EKeys::I);
 auto& P=*F.P;
 if(!Open){
  if(!Toggle)return false;
  if(Back||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace))return true;
  Row=P.WolfForm();Gift=P.WolfGift();
  Notice.Reset();Open=true;FluxSound(F.GetWorld(),284);return true;
 }
 for(int I=0;I<3&&!Back&&!Toggle;++I){
  if(SpellDesk::Form(I).Hit(F.Pointer)){
   Row=I;Gift=P.WolfForm()==Row?P.WolfGift():0;
   Notice.Reset();FluxSound(F.GetWorld(),284);return true;
  }
  if(SpellDesk::Gift(I).Hit(F.Pointer)){
   Gift=I;Notice.Reset();FluxSound(F.GetWorld(),284);return true;
  }
 }
 Accept|=SpellDesk::Select.Hit(F.Pointer);
 MoonBond::Input Keys{Back||Toggle,
  Press(EKeys::Gamepad_DPad_Up,EKeys::Up),Press(EKeys::Gamepad_DPad_Down,EKeys::Down),
  Press(EKeys::Gamepad_DPad_Left,EKeys::Left),Press(EKeys::Gamepad_DPad_Right,EKeys::Right),
  Accept,Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||SpellDesk::Remove.Hit(F.Pointer)};
 const auto Cmd=Keys.Resolve(Row,Gift);
 using Act=MoonBond::Action;
 if(Cmd==Act::Close){Open=false;return true;}
 if(Cmd==Act::Wait)return true;
 Notice.Reset();
 if(Cmd==Act::Move){
  if(Keys.Down||Keys.Up)Gift=P.WolfForm()==Row?P.WolfGift():0;
  FluxSound(F.GetWorld(),284);return true;
 }
 const auto R=P.Bond();
 if(P.ReadOnly()){Notice=TEXT("Protected profile. You can browse forms.");return true;}
 if((F.Practice&&!F.Proof.Active)||F.Proof.Leaving){Notice=TEXT("Return to the campaign to change your companion.");return true;}
 if(Cmd==Act::Track||(Cmd==Act::Pick&&!R.Own(Row))){
  if(F.Proof.Active){Notice=TEXT("Return to the campaign to track finds.");return true;}
  if(Cmd==Act::Pick&&R.Track==Row){Notice=TEXT("Already tracked. Press X or R to untrack.");return true;}
  if(!P.TrackWolf(Row)){Notice=TEXT("No further marks needed for this form.");return true;}
  Notice=P.MoonTarget?TEXT("The first boss will favor this track if it still needs a mark here."):TEXT("The first boss will favor the less complete track.");
 }else{
  if(R.Code==Row*3+Gift){Notice=TEXT("Already selected.");return true;}
  if(!P.SelectWolf(Row,Gift)){Notice=Lock(P,Row,Gift);return true;}
  Notice=F.Magic.WolfTime>0?TEXT("Selected for your next cast. The current pack keeps its form."):
   P.SpellSlot(0)==3||P.SpellSlot(1)==3?TEXT("Selected for your next cast."):TEXT("Selected. Bind Spirit Wolf in the spellbook to summon.");
 }
 F.Store();FluxSound(F.GetWorld(),284);
 return true;
}
void FCompanionMenu::Credit(AField& F,int Enemy,bool FirstBoss,FVector Where)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Proof.Leaving||F.Automation)return;
 if(!FirstBoss&&!MoonBond::Source(Enemy))return;
#if !UE_BUILD_SHIPPING
 if(F.Test&&!(F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxBond"))))return;
#endif
 const int Form=F.P->FindWolf(Enemy,FirstBoss,true);
 if(!Form)return;
 F.SavePending=true;
 const int Count=F.P->Bond().Marks(Form);
 const bool Earn=Count==MoonBond::Unlock||Count==MoonBond::Master;
 // The tell uses no collision, random loot rolls or pickup actors.
 for(int I=0;I<10;++I){
  const float A=I*(2.f*PI/10.f);
  const FVector V(FMath::Cos(A),FMath::Sin(A),0);
  F.Particle(Where+V*22.f,V*44.f+FVector(0,0,92+8*I),FVector(4,4,9),.66f,Form==MoonBond::Hart);
 }
 FluxSound(F.GetWorld(),Earn?286:285);
 if(!Flash||Flash==Form){Flash=Form;Left=Earn?4.8f:3.4f;}
 else Waiting=Form;
}
void FCompanionMenu::Step(AField& F,float Dt)
{
 if(!Flash||F.Practice||F.Proof.Active||F.Rituals.Until>F.Age||F.Clear||F.Dead||F.Menu||F.Wait>0)return;
 Left-=Dt;
 if(Left<=0){Flash=Waiting;Waiting=0;Left=4.8f;}
}
