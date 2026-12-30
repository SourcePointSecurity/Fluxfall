#include "OperatorPaths.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "Hero.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

static_assert(SlipPaths::Heroes==Crew::Count);

int FOperatorPaths::Read(const UFluxSave& P,int H)
{
 return SlipPaths::ValidHero(H)&&P.HeroPaths.IsValidIndex(H)?SlipPaths::Clean(P.HeroPaths[H],P.Level):0;
}
void FOperatorPaths::Repair(UFluxSave& P)
{
 P.HeroPaths.SetNumZeroed(SlipPaths::Heroes);
 for(int H=0;H<SlipPaths::Heroes;++H)P.HeroPaths[H]=Read(P,H);
}
const TCHAR* FOperatorPaths::Label(int H,int N)
{
 if(!SlipPaths::ValidHero(H)||!SlipPaths::ValidNode(N))return TEXT("None");
 const auto& D=SlipPaths::Deck[H];
 return N<2?D.Gates[N].Name:N<4?D.Styles[N-2].Name:N<6?D.Finals[N-4].Name:N==6?D.Action:SlipPaths::Second[H].Name;
}
const TCHAR* FOperatorPaths::Choice(int H,int Code,int Row)
{
 const int Side=SlipPaths::Pick(Code,Row);
 return Side?Label(H,Row*2+Side-1):TEXT("None");
}

namespace PathCombat
{
 using SlipPaths::EGift;
 using SlipPaths::EGoal;
 static bool Live(const AField& F){
  return F.P&&F.Ready&&!F.Proof.Active&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0;
 }
 static bool Air(const AField& F){return F.Slip.IsTethered()||F.GetCharacterMovement()->IsFalling();}
 static bool Sight(AField& F,FVector From,FVector To){
  return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static bool Painted(const AField& F,const FHostile& B){
  if(!F.Constellation.Painting()||F.Constellation.Returning||!B.Actor)return false;
  for(const auto& M:F.Constellation.Marks)if(M.Actor.Get()==B.Actor)return true;
  return false;
 }
 static void Guard(AField& F,float Amount){
  const float Life=F.P->MaxHP();
  F.Shield=FMath::Max(F.Shield,FMath::Min(.25f*Life,F.Shield+Amount*Life));
 }
 static void Block(AField& F,float Radius,int Count,const FVector* Site=nullptr){
  const FVector Here=Site?*Site:F.GetActorLocation();
  while(Count-->0){
   int Best=INDEX_NONE;double Dist=Radius;
   for(int I=0;I<F.Bolts.Num();++I){
    const auto& Bolt=F.Bolts[I];
    const double D=FVector::Dist(Here,Bolt.Pos);
    if(Bolt.Life<=0||D>Dist||!Sight(F,Here,Bolt.Pos)||(Site&&!Sight(F,F.GetActorLocation(),Bolt.Pos)))continue;
    Best=I;Dist=D;
   }
   if(Best<0)return;
   F.Burst(F.Bolts[Best].Pos,6,true);F.Recycle(F.Bolts[Best].Orb);F.Bolts.RemoveAtSwap(Best);
  }
 }
 static void Ignite(AField& F,FHostile& B){
  const float Value=10.f+.48f*F.P->Level;
  if(B.Boss()||(B.Burn>0&&B.HeatDamage>=Value))return;
  B.Burn=2.1f;B.HeatDamage=Value;B.HeatSource=INDEX_NONE;
 }
 static void Interrupt(FHostile& B,float Seconds){
  if(B.Boss())return;
  B.Stun=FMath::Max(B.Stun,Seconds);B.Wind=B.Dash=0;
 }
 static void Grant(AField& F,EGift Gift){
  switch(Gift){
   case EGift::Rack:{
    const int Mag=F.P->Magazine();
    F.Ammo=FMath::Min(Mag,F.Ammo+(3*Mag+9)/10);
    F.Mags.Add(F.P->Equipped,F.Ammo);
    break;
   }
   case EGift::Mana:F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+16.f);break;
   case EGift::Guard:Guard(F,.08f);break;
   case EGift::Evade:F.Evade=FMath::Max(F.Evade,.4f);break;
   case EGift::Sprint:F.Turbo=FMath::Max(F.Turbo,3.f);break;
   case EGift::Purge:F.Bind=0;F.Evade=FMath::Max(F.Evade,.35f);break;
   case EGift::Mend:F.HP=FMath::Min(F.P->MaxHP(),F.HP+.07f*F.P->MaxHP());break;
   case EGift::Dash:F.DashCD=0;break;
   case EGift::Spell:{
    int Slow=0;
    for(int I=1;I<UFluxSave::SchoolCount;++I)if(F.Magic.Cooldown[I]>F.Magic.Cooldown[Slow])Slow=I;
    float& Time=F.Magic.Cooldown[Slow];Time=FMath::Max(0.f,Time-2.f);break;
   }
   case EGift::Heal:F.Heal=FMath::Max(0.f,F.Heal-4.f);break;
   case EGift::Nova:if(!F.InNova)F.Pulse=FMath::Max(0.f,F.Pulse-3.f);break;
   case EGift::Erase:Block(F,600,3);break;
   case EGift::Flash:case EGift::Scorch:{
    const FVector Here=F.GetActorLocation();
    for(auto& B:F.Bots){
     if(B.HP<=0||B.Boss()||FVector::Dist(Here,FluxWeakspot::Center(B,102))>(Gift==EGift::Flash?500:600)||!Sight(F,Here,FluxWeakspot::Center(B,102)))continue;
     if(Gift==EGift::Flash)Interrupt(B,.85f);else Ignite(F,B);
     F.TraceLight(Here,FluxWeakspot::Center(B,102),Gift==EGift::Flash?1:0,1.4f,.13f);
    }
    break;
   }
   default:break;
  }
 }
 // Acquire the complete set before the first hit. Actor identity is stable
 // across RemoveAtSwap. No hostile reference survives a Damage call.
 struct FVolleyPlan{
  int H=0,Limit=0,N=0;
  FVector Here=FVector::ZeroVector,Center=FVector::ZeroVector;
  TWeakObjectPtr<AActor> Keys[6];
  double Score[6]={};
  bool Required=false;
  void Add(AActor* Key,double Cost){
   if(!Key||!Limit)return;
   int I=0;while(I<N&&Score[I]<=Cost)++I;
   if(I>=Limit)return;
   if(N<Limit)++N;
   for(int J=N-1;J>I;--J){Score[J]=Score[J-1];Keys[J]=Keys[J-1];}
   Keys[I]=Key;Score[I]=Cost;
  }
  bool Plan(AField& F,int Hero,FVector Site){
   H=Hero;Here=Center=F.GetActorLocation();
   if(H<0||H>=OperatorRules::First)return false;
   const FVector Aim=F.GetControlRotation().Vector();
   const bool Remote=H==Crew::Rill||H==7||H==9||H==11||H==Crew::Echo||H==Crew::Vale;
   if(Remote){
    Center=Site;
    if(!Sight(F,Here,Center))return false;
   }
   if(H==4||H==6)return true;
   if(H==2){
    float Best=.84f;bool Found=false;
    for(const auto& B:F.Bots){
     const FVector At=FluxWeakspot::Center(B,108),D=At-Here;
     const float Facing=float(Aim|D.GetSafeNormal());
     if(!B.Actor||B.HP<=0||Facing<Best||D.Size()>2400||!Sight(F,Here,At))continue;
     Best=Facing;Center=At;Found=true;
    }
    if(!Found)return false;
   }
   static constexpr int Counts[]={3,6,5,6,0,2,0,5,5,6,1,5,4,2,1,4,0,0,4,3,2,4};
   static constexpr int Distances[]={2600,500,500,900,0,1800,0,700,900,700,3000,600,700,800,1600,600,0,0,3600,1800,2500,700};
   static_assert(UE_ARRAY_COUNT(Counts)==OperatorRules::First&&UE_ARRAY_COUNT(Distances)==OperatorRules::First);
   Limit=Counts[H];Required=H!=1&&H!=9&&H!=Crew::Ferris&&H!=Crew::Vale;
   for(const auto& B:F.Bots){
    const FVector At=FluxWeakspot::Center(B,108),D=At-Center;
    if(!B.Actor||B.HP<=0||D.Size()>Distances[H]||!Sight(F,Here,At))continue;
    if((H==2||Remote)&&!Sight(F,Center,At))continue;
    if(H==Crew::Rill&&FMath::PointDistToSegment(At,Here,Center)>305.)continue;
    const double Facing=Aim|D.GetSafeNormal();
    if(H==Crew::Suri){if(Facing>=.92)Add(B.Actor,-Facing);continue;}
    if((H==Crew::Orris&&Facing<.86)||(H==0&&Facing<.78)||(H==3&&Facing<.6)||(H==Crew::Kora&&Facing<.85))continue;
    const double Cost=H==Crew::Kora?(B.HP<.35f*B.Max?0.:3.)-Facing:H==10?(Painted(F,B)?0.:3.)-Facing:H==0?-Facing:D.Size()+(H==Crew::Ferris&&B.Stun<=0?900.:0.);
    Add(B.Actor,Cost);
   }
   return !Required||N>0;
  }
  void Run(AField& F)const{
   const int Hue=H==3||H==5||H==11||H==Crew::Rill||H==Crew::Kest?0:H==Crew::Orris||H==2||H==7||H==10?3:H==1||H==9?4:1;
   const float Base=56+2.6f*F.P->Level;
   if(H==1)F.HP=FMath::Min(F.P->MaxHP(),F.HP+.10f*F.P->MaxHP());
   if(H==4){F.Bind=0;F.Evade=FMath::Max(F.Evade,.6f);}
   if(H==Crew::Orris){
    Block(F,800,2);
    FluxSoundAtGain(F.GetWorld(),756,.47f);
   }
   if(H==Crew::Rill){
    const auto Lane=Center-Here;
    for(int J=1;J<=8;++J){
     const FVector Along=Here+Lane*(J/9.);
     F.Particle(Along,FVector(0,0,145+15*(J%3)),FVector(5,5,22),.27f,false);
    }
    FluxWorldSound(F.GetWorld(),752,Center,.36f,2850.f);
   }
   if(H==Crew::Kest)F.Turbo=FMath::Max(F.Turbo,2.5f);
   if(H==Crew::Ferris)Block(F,800,2);
   if(H==Crew::Vale)Block(F,600,3,&Center);
   if(H==6){Block(F,800,4);Guard(F,.07f);}
   if(H==9)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+14.f);
   if(FVector::Dist(Here,Center)>20)F.TraceLight(Here,Center,Hue,3,.19f);
   for(int I=0;I<N;++I){
    if(!Keys[I].IsValid())continue;
    const int K=F.Bots.IndexOfByPredicate([&](const FHostile& B){return Keys[I].Get()==B.Actor&&B.HP>0;});
    if(K==INDEX_NONE)continue;
    const FVector At=FluxWeakspot::Center(F.Bots[K],108);
    if(FVector::Dist(Center,At)>1)F.TraceLight(Center,At,Hue,3,.15f);
    F.Burst(At,6,Hue==1||Hue==4);
    if(H==Crew::Suri)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+6.f);
    if(H==Crew::Rill)Ignite(F,F.Bots[K]);
    if(H==Crew::Orris)Interrupt(F.Bots[K],.62f);
    if(H==3&&!F.Bots[K].Boss()){Ignite(F,F.Bots[K]);continue;}
    if(H==1||H==5||H==8||H==9||H==11||H==Crew::Vale||H==Crew::Ferris)Interrupt(F.Bots[K],H==5?.45f:H==11?.72f:1.05f);
    if(H==1||H==9)continue;
    // All direct damage goes through normal warden phase limits.
    const float Force=Base*(H==Crew::Rill?.78f:H==Crew::Orris?.8f+.13f*F.Firefly.Notes():H==Crew::Kora?(F.Bots[K].HP<.35f*F.Bots[K].Max?2.f:1.f):H==Crew::Vale?.5f:H==10?1.7f:H==5?1.15f:H==8?.75f:1.f);
    F.Damage(K,Force);
   }
   const auto Color=Crew::Color(H);
   F.Flare(Center+FVector(0,0,18),Color*1.8f,145,.29f,1,1.1f);
   const int Radius=H==Crew::Kest?700:H==1||H==2?500:H==6?800:H==7||H==9?700:H==8?900:H==11||H==Crew::Vale?600:140;
   for(int I=0;I<12;++I){
    const FVector V=FVector(1,0,0).RotateAngleAxis(I*30.,FVector::UpVector);
    const FVector To=Center+V*Radius;
    if(!Sight(F,Center,To))continue;
    F.Particle(Center+V*28,V*(Radius*3.2),FVector(37,3,3),.25f,Hue==1||Hue==4);
   }
  }
 };
}

void FOperatorPaths::Cancel()
{
 Window.Clear();Site=FVector::ZeroVector;Due=SlipPaths::EGift::None;
 Action=FPathAction{};HadShell=NetCaught=false;
 Result.Reset();ResultUntil=0;Active=Confirm=false;Notice.Reset();Node=0;
 Suggestion=INDEX_NONE;Across=Flick={};FocusAt=0;ChosenAt=-5;
}

void FOperatorPaths::Begin(AField& F)
{
 Cancel();
 if(!PathCombat::Live(F))return;
 const int H=F.P->Hero;
 Window.Begin(H,Read(*F.P,H),F.P->Level,F.P->Equipped,F.Age);
 if(H==7)Site=F.GravityWell;
 if(H==Crew::Briar)Site=F.Mobility.Anchor;
 if(H==Crew::Echo)Site=F.GetActorLocation();
 if(H==Crew::Vale)Site=F.Sol.Anchor+FVector(0,0,92);
 if(H==Crew::Beryl)Site=F.Constellation.Anchor;
}

void FOperatorPaths::Signal(AField& F,SlipPaths::EGoal Goal)
{
 if(!PathCombat::Live(F)||!Window.Alive(F.P->Hero,F.Age))return;
 if(Window.Hero==6&&Goal==SlipPaths::EGoal::Net)NetCaught=true;
 const auto Event=Window.Signal(F.P->Hero,F.Age,Goal,Window.Serial);
 if(Event==SlipPaths::ESignal::Ready){
  if(SlipPaths::Other(Window.Code))FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathReady,.53f);
  else FluxWorldSound(F.GetWorld(),116,F.GetActorLocation(),.30f,1500.f);
 }else if(Event==SlipPaths::ESignal::Reward){
  // Run the finisher after the shot guard restores the real held gun.
  Due=SlipPaths::Deck[Window.Hero].Finals[SlipPaths::Pick(Window.Code,2)-1].Gift;
 }
}

void FOperatorPaths::Capture(const AField& F,FFluxOffense& Shot)const
{
 if(!F.P||!Window.Alive(F.P->Hero,F.Age))return;
 Shot.PathSerial=Window.Serial;
 Shot.PathGuard=F.Shield>0;
 Shot.PathAir=PathCombat::Air(F);
 Shot.PathStill=!Shot.PathAir&&F.GetVelocity().Size2D()<=60;
 Shot.PathLink=F.Mobility.Linked&&F.Mobility.Deployed();
}

void FOperatorPaths::Contact(AField& F,const FHostile& B,const FFluxOffense& Shot,bool Critical,float Aim,float Range,bool& Used)
{
 using SlipPaths::EGoal;
 if(Used||Shot.PathSerial!=Window.Serial||!F.P||!Window.Alive(F.P->Hero,F.Age)||B.HP<=0)return;
 const auto G=Window.GoalNow();
 bool Match=false;
 switch(G){
  case EGoal::Hit:Match=true;break;
  case EGoal::Swap:Match=Shot.Id!=Window.OriginGun;break;
  case EGoal::Guarded:Match=Shot.PathGuard;break;
  case EGoal::Stunned:Match=B.Stun>0;break;
  case EGoal::Crit:Match=Critical;break;
  case EGoal::Burn:Match=B.Burn>0;break;
  case EGoal::Marked:Match=B.Marked>0;break;
  case EGoal::Close:Match=Range<=800;break;
  case EGoal::Far:Match=Range>800;break;
  case EGoal::Aimed:Match=Aim>=.65f;break;
  case EGoal::Well:Match=B.Disrupt>0;break;
  case EGoal::AirHit:Match=Shot.PathAir;break;
  case EGoal::Linked:Match=Shot.PathLink;break;
  case EGoal::Loom:Match=PathCombat::Painted(F,B);break;
  case EGoal::Steady:Match=Shot.PathStill;break;
  default:break;
 }
 if(Match){Used=true;Signal(F,G);}
}
void FOperatorPaths::OnSpell(AField& F)
{
 if(Window.GoalNow()==SlipPaths::EGoal::AirCast&&PathCombat::Air(F))Signal(F,SlipPaths::EGoal::AirCast);
 else if(Window.GoalNow()==SlipPaths::EGoal::MovingCast&&F.GetVelocity().Size2D()>=180)Signal(F,SlipPaths::EGoal::MovingCast);
 else Signal(F,SlipPaths::EGoal::Spell);
}
bool FOperatorPaths::Release(AField& F)
{
 if(!PathCombat::Live(F)||!Window.Alive(F.P->Hero,F.Age)||Window.Phase!=SlipPaths::EPhase::Armed)return false;
 if(SlipPaths::Other(Window.Code)||OperatorRules::Valid(Window.Hero)){
  FPathAction Candidate;
  Candidate.OperatorAlternate=SlipPaths::Other(Window.Code);
  FString Why;
  if(!Candidate.Build(F,Window.Hero,Site,HadShell,NetCaught,Why)){
   Result=Why.IsEmpty()?TEXT("Try a different angle"):Why;ResultUntil=F.Age+.7f;
   FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathBlocked,.36f);
   return true;
  }
  if(!Window.Spend(F.P->Hero,F.Age))return true;
  const int H=Window.Hero,Style=SlipPaths::Pick(Window.Code,1);
  Result=SlipPaths::ActionName(H,Window.Code);ResultUntil=F.Age+.88f;
  Action=MoveTemp(Candidate);
  Action.Start(F);
  if(Style)PathCombat::Grant(F,SlipPaths::Deck[H].Styles[Style-1].Gift);
  FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathCast,.54f);
  return true;
 }
 PathCombat::FVolleyPlan Plan;
 const bool NewPilot=Window.Hero==Crew::Juno||Window.Hero==Crew::Cairn;
 if(Window.Hero==Crew::Rill)Site=F.Firefly.Fox+FVector(0,0,86);
 if(NewPilot?!F.Furnace.CanFollow(F,Window.Hero):!Plan.Plan(F,Window.Hero,Site)){
  Result=Window.Hero==Crew::Kest?TEXT("Get within 7 m"):Window.Hero==Crew::Rill?TEXT("Line up a foe with the fox's last position"):Window.Hero==7||Window.Hero==9||Window.Hero==11||Window.Hero==Crew::Echo||Window.Hero==Crew::Vale?TEXT("Get a clear view of the site"):TEXT("Aim at a visible foe");
  ResultUntil=F.Age+.7f;
  FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathBlocked,.36f);
  return true;
 }
 if(!Window.Spend(F.P->Hero,F.Age))return true;
 const int Style=SlipPaths::Pick(Window.Code,1);
 const auto& D=SlipPaths::Deck[Window.Hero];
 Result=D.Action;ResultUntil=F.Age+.76f;
 if(NewPilot)F.Furnace.Follow(F,Window.Hero);else Plan.Run(F);
 if(Style)PathCombat::Grant(F,D.Styles[Style-1].Gift);
 if(!NewPilot)FluxWorldSound(F.GetWorld(),117,F.GetActorLocation(),.42f,1800.f);
 return true;
}
void FOperatorPaths::Step(AField& F)
{
 if(!PathCombat::Live(F))return;
 Action.Step(F);
 if(F.P->Hero!=Window.Hero)return;
 // Rill uses the same command to recall first. Give a full follow-up
 // window after the fox returns, including a max-duration auto-return.
 if(Window.Hero==Crew::Rill&&Window.Phase==SlipPaths::EPhase::Armed&&F.Firefly.Active())Window.Until=F.Age+4.f;
 if(Due!=SlipPaths::EGift::None){
  const auto Award=Due;Due=SlipPaths::EGift::None;
  PathCombat::Grant(F,Award);
  FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathFinish,.47f);
  Result=SlipPaths::Gift(Award);ResultUntil=F.Age+1.4f;
 }
 if(Window.Phase!=SlipPaths::EPhase::Off&&!Window.Alive(F.P->Hero,F.Age)){
  Window.Clear();Result.Reset();ResultUntil=0;
 }
}
