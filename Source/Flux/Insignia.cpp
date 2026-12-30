#include "Insignia.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

VanguardInk::Shelf UFluxSave::SigilShelf()const
{
 VanguardInk::Shelf S{SigilKnown,SigilEtched,SigilWave};
 S.Repair(Wave);return S;
}
int32 UFluxSave::EarnSigil(int32 Kind,bool Broken,bool Eligible)
{
 if(!Eligible)return 0;
 auto S=SigilShelf();
 const int Rank=S.Grant(Kind,Broken,Wave,Eligible);
 SigilKnown=S.Known;SigilEtched=S.Etched;SigilWave=S.Paid;
 return Rank;
}
bool UFluxSave::SetSigil(int32 School,int32 Kind)
{
 if(!Spellbooks.IsValidIndex(School))return false;
 const int Active=Catalyst(School);
 if(!Kind){
  if(!VanguardInk::KindOf(Active))return false;
 }else if(!SigilShelf().Has(Kind)||Active==VanguardInk::Catalyst(Kind))return false;
 Spellbooks[School].ActiveCatalyst=VanguardInk::Catalyst(Kind);return true;
}

void FInsignia::Changed(){Prime.Reset();First.Reset();Flash=0;Receipt.Reset();}
void FInsignia::Reset()
{
 Changed();Open=false;School=Row=0;Status.Reset();
 // A find on the last hit remains available for its full reading time.
}
const TCHAR* FInsignia::Role(int Kind)
{
 static const TCHAR* Names[]={TEXT("Elite"),TEXT("Loom"),TEXT("Kilnback"),TEXT("Haven"),TEXT("Zenith")};
 return Names[VanguardInk::Valid(Kind)?Kind:0];
}
void FInsignia::Credit(AField& F,int Kind,int Breaks)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Proof.Leaving||F.Automation||!VanguardInk::Valid(Kind))return;
#if !UE_BUILD_SHIPPING
 if(F.Test&&!(F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSigil"))))return;
#endif
 const int Rank=F.P->EarnSigil(Kind,Breaks>0,true);
 if(!Rank)return;
 F.SavePending=true;Notice=Kind;Result=Rank;Wait=5.2f;
 FluxSound(F.GetWorld(),Rank==2?316:315);
}
void FInsignia::Step(AField& F,float Dt)
{
 if(!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0)return;
 if(Prime.Kind&&!Prime.Live(F.Age)){Prime.End();First.Reset();}
 Flash=FMath::Max(0.f,Flash-Dt);
 if(Notice&&!F.Practice&&!F.Proof.Active&&!F.Bonds.Flash&&F.Rituals.Until<=F.Age){
  Wait-=Dt;if(Wait<=0)Notice=Result=0;
 }
}
static bool InkAvailable(const AField& F)
{
 return F.Ready&&!F.Menu&&!F.Clear&&!F.Dead&&F.HP>0&&F.Wait<=0&&!F.Proof.Leaving;
}
static bool InkFit(const AField& F,int School,int Kind)
{
 return VanguardInk::Fit(School,Kind,F.P->Catalyst(School),F.P->SpellSlot(0),F.P->SpellSlot(1))&&F.P->SigilShelf().Has(Kind);
}

VanguardInk::Cast FInsignia::Paid(AField& F,int SchoolId)
{
 const int Id=F.P->Catalyst(SchoolId),Kind=VanguardInk::KindOf(Id);
 if(!Kind||!InkAvailable(F)||!InkFit(F,SchoolId,Kind))return {};
 return Prime.CastPaid(Id,SchoolId,F.P->SigilShelf().Fine(Kind));
}
void FInsignia::Land(AField& F,VanguardInk::Cast& Ticket)
{
 if(InkAvailable(F)&&InkFit(F,Ticket.School,Ticket.Kind)&&Prime.Arm(Ticket,F.Age)){
  First.Reset();Flash=0;Receipt.Reset();
 }
}
VanguardInk::Mark FInsignia::Release(AField& F)const
{
 if(!Prime.Live(F.Age)||!InkAvailable(F))return {};
 return Prime.Release(F.Age,Prime.Kind==VanguardInk::Zenith&&F.GetCharacterMovement()->IsFalling());
}

void FInsignia::Contact(AField& F,FHostile& Bot,VanguardInk::Mark Fired,bool Crit,float Range,bool InHands,bool& Used)
{
 using namespace VanguardInk;
 const int K=Prime.Kind;
 if(Used||!InHands||!InkAvailable(F)||!Prime.Live(F.Age)||Fired.Epoch!=Prime.Epoch||
  !IsValid(Bot.Actor)||Bot.HP<=0||!InkFit(F,Prime.School,K))return;
 // No damage callbacks here. Contact is evaluating multipliers with a live
 // reference into Bots, so an array mutation would invalidate the shooter.
 FHostile* Targets[2]={};
 if(K==Loom&&Crit){
  const FVector Start=Bot.At(110);
  double Dist[2]={1e15,1e15};
  for(auto& B:F.Bots){
   if(&B==&Bot||B.Boss()||B.HP<=0||B.Stun>=.65f||!IsValid(B.Actor))continue;
   const FVector End=B.At(110);const double R=FVector::DistSquared(Start,End);
   if(R>550.*550.||R>=Dist[1])continue;
   if(F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   const int Slot=R<Dist[0]?0:1;
   if(!Slot){Targets[1]=Targets[0];Dist[1]=Dist[0];}
   Targets[Slot]=&B;Dist[Slot]=R;
  }
 }
 const int Mag=K==Kiln?F.P->Magazine():0;
 const Recovery Aid=K==Haven?Mercy(F.HP,F.Shield,F.P->MaxHP()):Recovery{};
 const Shot Info{Fired,F.Age,Range,Crit,true,InHands,First.Get()==Bot.Actor,Bot.Boss(),
  Targets[0]!=nullptr,F.Reload<=0&&F.Ammo<Mag,Aid.Health>0||Aid.Guard>0,
  F.Magic.Mana<F.Magic.MaxMana||F.DashCD>0};
 const int Work=Prime.Resolve(Info,Used);
 if(!Work)return;
 if(Work==1){First=Bot.Actor;return;}
 First.Reset();
 if(K==Loom){
  int Count=0;
  for(auto* B:Targets)if(B){
   ++Count;B->Stun=.65f;B->Wind=B->Dash=0;
   F.TraceLight(Bot.At(110),B->At(110),4,4,.16f);
  }
  Receipt=FString::Printf(TEXT("ARC STITCH    /    %d stunned"),Count);
 }else if(K==Kiln){
  const int Gain=FMath::Min(Mag-F.Ammo,Rounds(Mag));
  F.Ammo+=Gain;F.Mags.Add(F.P->Equipped,F.Ammo);
  Receipt=FString::Printf(TEXT("FURNACE    /    +%d rounds"),Gain);
 }else if(K==Haven){
  F.HP+=Aid.Health;F.Shield+=Aid.Guard;
  Receipt=FString::Printf(TEXT("MERCY    /    +%.1f HP    +%.1f shield"),Aid.Health,Aid.Guard);
 }else{
  const float Mana=FMath::Min(6.f,FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
  const float Evade=FMath::Clamp(F.DashCD,0.f,1.5f);
  F.Magic.Mana+=Mana;F.DashCD-=Evade;
  Receipt=FString::Printf(TEXT("SKYTRACE    /    +%.1f mana    -%.1fs evade"),Mana,Evade);
 }
 Flash=1.4f;
 FluxSound(F.GetWorld(),317);
}
FString FInsignia::Prompt(const AField& F)const
{
 using namespace VanguardInk;
 if(!Prime.Live(F.Age))return Flash>0?Receipt:FString();
 const TCHAR* Hint=Prime.Kind==Loom?TEXT("Crit near another foe within 5.5 m"):
  Prime.Kind==Kiln?TEXT("Hit within 10 m to refill this gun"):
  Prime.Kind==Zenith?TEXT("Hit at 16 m+ or shoot while airborne"):
  !Prime.Tagged?TEXT("Hit two foes or one boss twice"):TEXT("Hit a new foe or repeat on a boss");
 return FString::Printf(TEXT("%.1fs     /     %s"),FMath::Max(.1f,Prime.Until-F.Age),Hint);
}

bool FInsignia::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const bool Toggle=Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)||
  (Open?SpellDesk::Back.Hit(F.Pointer):SpellDesk::Sigils.Hit(F.Pointer));
 const bool Back=Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
  Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||PC.WasInputKeyJustPressed(EKeys::I)||PC.WasInputKeyJustPressed(EKeys::G);
 auto& P=*F.P;
 if(!Open){
  if(!Toggle||Back)return false;
  Open=true;School=FMath::Clamp(F.School,0,UFluxSave::SchoolCount-1);
  const int Equipped=VanguardInk::KindOf(P.Catalyst(School));
  Row=Equipped?Equipped-1:Notice?Notice-1:0;Status.Reset();return true;
 }
 if(Back||Toggle){Open=false;return true;}
 for(int I=0;I<UFluxSave::SchoolCount;++I)if(SpellDesk::Rune(I).Hit(F.Pointer)){
  School=I;Status.Reset();return true;
 }
 for(int I=0;I<4;++I)if(SpellDesk::Sigil(I).Hit(F.Pointer)){
  Row=I;Status.Reset();return true;
 }
 const bool Up=Press(EKeys::Gamepad_DPad_Up,EKeys::Up),Down=Press(EKeys::Gamepad_DPad_Down,EKeys::Down);
 const bool Prev=Press(EKeys::Gamepad_DPad_Left,EKeys::Left),Next=Press(EKeys::Gamepad_DPad_Right,EKeys::Right);
 if(Up||Down||Prev||Next){
  if(Up||Down)Row=(Row+4+int(Down)-int(Up))%4;
  else School=(School+UFluxSave::SchoolCount+int(Next)-int(Prev))%UFluxSave::SchoolCount;
  Status.Reset();return true;
 }
 const bool Clear=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||SpellDesk::Remove.Hit(F.Pointer);
 Accept|=SpellDesk::Select.Hit(F.Pointer);
 if(Clear==Accept||P.ReadOnly())return true;
 if((F.Practice&&!F.Proof.Active)||F.Proof.Leaving){Status=TEXT("Return to your campaign to change sigils.");return true;}
 if(!P.SetSigil(School,Clear?0:Row+1)){
  Status=Clear?TEXT("No sigil equipped on this school."):P.SigilShelf().Has(Row+1)?TEXT("Already equipped."):TEXT("Defeat this elite to collect its sigil.");
  return true;
 }
 Changed();F.School=School;F.Node=60;F.Rituals.Row=School;
 Status=Clear?TEXT("Sigil removed. Other catalysts remain in your collection."):
  (P.SpellSlot(0)==School||P.SpellSlot(1)==School)?TEXT("Equipped. Hit with the spell, then follow the weapon prompt."):
   TEXT("Equipped. Bind this school in Spellbook to cast it.");
 F.Store();FluxSound(F.GetWorld(),17);return true;
}
