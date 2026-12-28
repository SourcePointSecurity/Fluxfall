#include "Technique.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/AudioComponent.h"

void LensBurst(AField& F,int Spec,int Crown);

void UFluxSave::RepairLens()
{
 TechniqueCodes.SetNumZeroed(Lens::Specs);
 for(int& Code:TechniqueCodes)Code=Lens::Clean(Code,Level);
}
int UFluxSave::LensCode(int S)const
{
 return Lens::Valid(S)&&TechniqueCodes.IsValidIndex(S)?Lens::Clean(TechniqueCodes[S],Level):0;
}
bool UFluxSave::LensSelect(int R,int Side)
{
 if(!Lens::Valid(Spec)||!Lens::Row(R)||Side<0||Side>2||Level<Lens::Thresholds[R])return false;
 const int Was=LensCode(Spec),Now=Lens::Set(Was,R,Side);
 if(Was==Now||(R>0&&Side&&!Lens::Pick(Was,0)))return false;
 TechniqueCodes.SetNumZeroed(Lens::Specs);TechniqueCodes[Spec]=Now;
 return true;
}

namespace LensField
{
 static void Cue(AField& F,int Sound,float Gain){
  FluxSoundAtGain(F.GetWorld(),Sound,Gain);
 }
 static bool CanPlay(const AField& F){
  return F.P&&F.Ready&&!F.Menu&&!F.Proof.Active&&!F.Clear&&!F.Dead&&F.Wait<=0&&F.HP>0;
 }
}
void FTechnique::Clear(){const int Seen=ShownLevel;*this=FTechnique{};ShownLevel=Seen;}
void FTechnique::Change(AField& F)
{
 if(!F.P)return;
 const int S=F.P->Spec,C=F.P->LensCode(S);
 if(S!=Run.Spec||C!=Run.Code){
  F.CloseLens();Run.Sync(S,C);Flash=0;
 }
}
bool FTechnique::Enabled(const AField& F)const
{
 return F.P&&!F.Proof.Active&&Run.Enabled()&&Run.Spec==F.P->Spec&&Run.Code==F.P->LensCode(Run.Spec);
}
bool FTechnique::Ready(const AField& F)const{return Enabled(F)&&Run.Ready(F.Age)&&(Run.Spec==1?F.Heal:F.Pulse)<=0;}
bool FTechnique::Live(const AField& F)const{return Enabled(F)&&Run.Live(F.Age);}
float FTechnique::Dial(const AField& F)const{return Enabled(F)?Run.Dial(F.Age):0;}
void FTechnique::Announce(AField& F)
{
 if(Ready(F)&&!Run.Announced){
  Run.Announced=true;Flash=.28f;LastCue=F.Age;
  LensField::Cue(F,180,.43f);
 }
}
void FTechnique::Tick(AField& F,float Dt)
{
 if(!LensField::CanPlay(F))return;
 Change(F);Flash=FMath::Max(0.f,Flash-Dt);
 if(!F.Practice&&ShownLevel!=F.P->Level){
  if(ShownLevel<8&&F.P->Level>=8)IntroUntil=F.Age+8;
  ShownLevel=F.P->Level;
 }
 Announce(F);
}
void FTechnique::Apply(AField& F,const Lens::FRider& Out)
{
 if(Out.Ammo>0&&F.Reload<=0){
  const int N=F.P->Magazine();
  F.Ammo=FMath::Min(N,F.Ammo+FMath::CeilToInt(N*Out.Ammo));F.Mags.Add(F.P->Equipped,F.Ammo);
 }
 if(Out.DashTrim>0&&F.DashCD>0)F.DashCD=FMath::Max(0.f,F.DashCD-Out.DashTrim);
 if(Out.HealTrim>0&&F.Heal>0)F.Heal=FMath::Max(0.f,F.Heal-Out.HealTrim);
 if(Out.Mana>0)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Out.Mana);
 if(Out.Shield>0)F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*Out.Shield);
 if(Out.Recovery>0&&F.HP>0&&F.HP<F.P->MaxHP())F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*Out.Recovery);
 if(Out.MagicTrim>0&&Out.School>=0&&Out.School<UFluxSave::SchoolCount){
  float& Timer=F.Magic.Cooldown[Out.School];
  if(Timer>0)Timer=FMath::Max(0.f,Timer-Out.MagicTrim);
 }
 if(Out.Event){
  Flash=FMath::Max(Flash,.22f);
  if(F.Age-LastCue>=.35f){LensField::Cue(F,184,.27f);LastCue=F.Age;}
 }
}
void FTechnique::Act(AField& F,Lens::EStep Action,int School)
{
 if(!LensField::CanPlay(F)||!Enabled(F))return;
 if(Live(F)){Apply(F,Run.During(F.Age,Action,School));return;}
 if(!Run.Feed(F.Age,Action))return;
 Flash=.28f;
 if(Ready(F))Announce(F);
 else if(F.Age-LastCue>=.24f){LensField::Cue(F,179,.23f);LastCue=F.Age;}
}
void FTechnique::Spend(AField& F,bool Heal)
{
 // The caller has already committed the real Heal/Nova cooldown.
 if(!LensField::CanPlay(F)||!Enabled(F)||!Run.Ready(F.Age))return;
 Lens::FRider Out;
 if(!Run.Spend(F.Age,Heal,Out,Run.Spec==1&&F.P->Rank(13)>0))return;
 Origin=F.GetActorLocation();Flash=.5f;
 Apply(F,Out);
 LastCue=F.Age;LensField::Cue(F,181+Run.Spec,.46f);
 LensBurst(F,Run.Spec,Lens::Pick(Run.Code,3));
}
float FTechnique::Intercept(AField& F,float Damage)
{
 if(!LensField::CanPlay(F)||!Live(F)||Run.Spec!=1)return Damage;
 const bool Near=FVector::DistSquared(F.GetActorLocation(),Origin)<=500.*500.;
 const float Left=Run.Intercept(F.Age,F.P->MaxHP(),Damage,Near);
 if(Left<Damage)Flash=FMath::Max(.16f,Flash);
 return Left;
}
unsigned FTechnique::Stamp(const AField& F)const
{
 // Phase + epoch bind a delayed impact to the action live at launch.
 return Enabled(F)?(Run.Epoch<<1)|unsigned(Live(F)):0;
}
float FTechnique::Contact(AField& F,FHostile& B,unsigned Tag,FShot& Shot)
{
 if(!Tag||Tag!=Stamp(F)||!LensField::CanPlay(F)||B.HP<=0||!B.Actor)return 1;
 const unsigned Target=B.Actor->GetUniqueID();
 if(Shot.Used)return Shot.Target==Target?Shot.Mult:1.f;
 Shot.Used=true;Shot.Target=Target;
 if(!Live(F)){Act(F,Lens::Hit);return 1;}
 Lens::FRider Out;
 Shot.Mult=Run.Contact(F.Age,Target,B.Boss(),Out);
 if(Out.Stun>0&&!B.Boss())B.Stun=FMath::Max(B.Stun,Out.Stun);
 Apply(F,Out);
 return Shot.Mult;
}
