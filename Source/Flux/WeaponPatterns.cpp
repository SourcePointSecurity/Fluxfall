#include "WeaponPatterns.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"

const TCHAR* FWeaponPatterns::Name(int Die)
{
 if(Die==CaravanLaw::Giltspike)return TEXT("Giltspike");
 if(Die==CaravanLaw::Murmur)return TEXT("Murmur");
 if(Die==CaravanLaw::Cinderwell)return TEXT("Cinderwell");
 return Die==PatternLaw::Reline?TEXT("Reline"):Die==PatternLaw::Catch?TEXT("Catch"):
  Die==PatternLaw::Passage?TEXT("Passage"):TEXT("None");
}
FLinearColor FWeaponPatterns::Ink(int Die)
{
 if(Die==CaravanLaw::Giltspike)return FLinearColor(1.f,.74f,.27f);
 if(Die==CaravanLaw::Murmur)return FLinearColor(.64f,.66f,1.f);
 if(Die==CaravanLaw::Cinderwell)return FLinearColor(1.f,.49f,.33f);
 return Die==PatternLaw::Reline?FLinearColor(1.f,.64f,.23f):Die==PatternLaw::Catch?
  FLinearColor(.31f,.87f,1.f):FLinearColor(.89f,.62f,1.f);
}
FString FWeaponPatterns::Hint(const UFluxSave& P,int Id)
{
 const auto Pages=PatternLaw::Study(P,Id);
 const int Die=PatternLaw::Worn(P,Id);
 const auto Book=CaravanLaw::Book(P);
 if(CaravanLaw::Signature(Die))return FString::Printf(TEXT("%s   /   Rank %d   /   Hunt cores"),Name(Die),CaravanLaw::Level(Book,Die));
 if(Book)return FString::Printf(TEXT("%s   /   LB or E   Hunt cores %d/3"),Name(Die),CaravanLaw::Discoveries(Book));
 const int Next=Pages.Available()+1;
 const FString Fitted=Die?FString(Name(Die))+(P.GunLevel(Id)>=PatternLaw::Master?TEXT(" +"):TEXT("")):FString(TEXT("None"));
 if(Next<=3)return FString::Printf(TEXT("%s    /    %d ready    /    %s %d/%d"),*Fitted,Pages.Available(),Name(Next),Pages.Total(),PatternLaw::Need(Next));
 return Fitted+TEXT("    /    3 ready");
}
void FWeaponPatterns::Equip(const AField& F,bool Room)
{
 const int Id=F.Trek.Mode(F)?F.P->Equipped:INDEX_NONE;
 const int Die=Id>=0?PatternLaw::Worn(*F.P,Id):0;
 Press.Bind(Id,Die,Die?F.P->Gun().Model:0,Room);
 Arsenal.Reset(F,Die);
 Previous.Reset();First.Reset();Last.Reset();
 Power=Feedback=Pulse=0;Message.Reset();
 if(Room){Board={};Note.Reset();Fires=Bounces=Blocks=Steps=0;}
}
bool FWeaponPatterns::Live(const AField& F)const
{
 return Press.Die&&F.Trek.Mode(F)&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0&&
  !F.Trek.Choosing(F)&&F.P->Equipped==Press.Gun&&F.P->PatternCuts.IsValidIndex(Press.Gun)&&
  F.P->PatternCuts[Press.Gun]==Press.Die;
}

void FWeaponPatterns::Hit(AField& F,FHostile& Target,unsigned Stamp,int Id,bool& Used,float Sight,float Distance,bool Special)
{
 if(!Stamp||Used||!Live(F)||Target.HP<=0||!IsValid(Target.Actor))return;
 if(CaravanLaw::Signature(Press.Die)){
  if(Stamp==Press.Ticket()&&Press.Gun==Id)Arsenal.Contact(F,Target,Used,Sight);
  return;
 }
 const bool FirstContact=!Press.Charge;
 const bool Ready=Press.Hit(Stamp,Id,Used,Previous.Get()==Target.Actor,Sight,Distance,
   F.GetVelocity().SizeSquared2D()>=100.*100.,Special,F.P->GunLevel(Id)>=PatternLaw::Master);
 if(!Used)return;
 if(FirstContact){
  First=Target.Actor;
  if(Press.Die==PatternLaw::Reline)F.Flare(Wildhunt::Body(Target),Ink(Press.Die),53,.21f,1,.7f,true);
 }
 Previous=Target.Actor;
 if(!Ready)return;
 ++Fires;
 Feedback=Pulse=0;Message.Reset();Previous.Reset();
 // No references into the hostile array across a kill. Resolution is deferred
 // out of the impact loop and cannot make another direct-contact credit.
 if(Press.Die==PatternLaw::Reline){
  Origin=Wildhunt::Body(Target);Last=Target.Actor;
  Power=PatternLaw::Arc(F.P->DPSFor(Id),Press.Gold);
 }else{
  Origin=F.GetActorLocation();
  F.Flare(Origin-FVector(0,0,72),Ink(Press.Die),131,.24f,1,1.4f,true);
 }
 FluxSoundAtGain(F.GetWorld(),144,.31f);
}

void FWeaponPatterns::Bounce(AField& F)
{
 // Locked to the finishing point. Corners, deck slabs and temporary barriers
 // block the second leg. When the marked target dies a nearby add can fill in.
 F.Flare(Origin,Ink(Press.Die),82,.17f,1);
 int Chosen=INDEX_NONE,Best=0;
 double Nearest=0;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(!IsValid(B.Actor)||B.HP<=0)continue;
  const FVector Line=Wildhunt::Body(B)-Origin;
  const double D2=Line.SizeSquared();
  const int Rank=PatternLaw::Pick(float(D2),B.Actor==First.Get(),B.Actor==Last.Get());
  if(!Rank||Rank<Best||(Rank==Best&&D2>=Nearest))continue;
  if(D2>1.){
   const double Distance=FMath::Sqrt(D2);
   if(F.Squad.PanelHit(Origin,Line/Distance,float(Distance))>=0)continue;
   if(F.GetWorld()->LineTraceTestByChannel(Origin,Origin+Line,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
  }
  Best=Rank;Chosen=I;Nearest=D2;
  if(Best==3)break;
 }
 Last.Reset();First.Reset();Feedback=1.25f;
 if(Chosen==INDEX_NONE){Message=TEXT("No link");return;}
 const FVector End=Wildhunt::Body(F.Bots[Chosen]);
 if(Nearest>4.)F.TraceLight(Origin,End,1,3.7f,.25f);
 F.Flare(End,Ink(Press.Die),107,.22f,1);
 Message=Best==1?TEXT("Half hit"):Best==2?TEXT("Redirect"):TEXT("Relink");
 ++Bounces;
 F.Damage(Chosen,Power*(Best==1?.5f:1.f),false,Press.Gun);
}

bool FWeaponPatterns::Stop(AField& F,FVector End)
{
 // Called only after a bolt reaches its player, with earlier counters honored.
 if(!Live(F)||F.Evade>0||F.SinceHit<.26f||!Press.Spend(PatternLaw::Catch))return false;
 ++Blocks;
 if(Press.Gold){
  const float Max=F.P->MaxHP();
  F.Shield=FMath::Max(F.Shield,FMath::Min(.20f*Max,F.Shield+.05f*Max));
 }
 F.Flare(End,Ink(PatternLaw::Catch),104,.22f,2);
 Message=TEXT("Caught");Feedback=1.35f;
 FluxSoundAtGain(F.GetWorld(),144,.34f);
 return true;
}
void FWeaponPatterns::Tick(AField& F,float Dt)
{
 // Lock belongs to the operator even when a bare gun is in hand.
 if(!F.Trek.Mode(F)||F.Menu||F.Wait>0||F.Dead||F.Clear||F.HP<=0||!F.Ready||F.Trek.Choosing(F))return;
 Press.Step(Dt);Feedback=FMath::Max(0.f,Feedback-Dt);
 if(!Live(F))return;
 if(CaravanLaw::Signature(Press.Die)){Arsenal.Step(F,Dt);return;}
 if(Press.Take()){Bounce(F);return;}
 if(Press.Active<=0)return;
 const FVector Here=F.GetActorLocation();
 if(Press.Die==PatternLaw::Passage&&Press.Spend(Press.Die,FVector::DistSquared2D(Here,Origin))){
  ++Steps;
  F.Magic.Mana+=FMath::Clamp(F.Magic.MaxMana-F.Magic.Mana,0.f,float(PatternLaw::Mana(Press.Gold)));
  F.DashCD=FMath::Max(0.f,F.DashCD-PatternLaw::Dash(Press.Gold));
  Message=TEXT("Crossed");Feedback=1.35f;
  F.Flare(Here-FVector(0,0,69),Ink(Press.Die),128,.26f,1,1.52f,true);
  FluxSoundAtGain(F.GetWorld(),144,.34f);
  return;
 }
 Pulse-=Dt;
 if(Pulse<=0){
  const bool Guard=Press.Die==PatternLaw::Catch;
  Pulse=.32f;
  F.Flare((Guard?Here:Origin)-FVector(0,0,77),Ink(Press.Die),Guard?77:236,.34f,1,1.f,true);
 }
}
FString FWeaponPatterns::Status()const
{
 if(!Press.Die)return {};
 if(CaravanLaw::Signature(Press.Die))return Arsenal.Status(Press.Lock);
 if(Feedback>0)return Message;
 if(Press.Active>0)return FString::Printf(TEXT("%s %.1fs"),Press.Die==PatternLaw::Catch?TEXT("Guard"):TEXT("Move"),Press.Active);
 if(Press.Lock>0)return FString::Printf(TEXT("%s %ds"),Name(Press.Die),FMath::CeilToInt(Press.Lock));
 return FString::Printf(TEXT("%s %d/%d"),Name(Press.Die),Press.Charge,PatternLaw::Capacity(Press.Grip));
}
