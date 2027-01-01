#pragma once
#include "VocationRules.h"
#include <string>

// All branch data, descriptions and state transitions use this one source.
// The engine supplies successful contacts only and resolves the returned grants
// after combat callbacks, never recursively from an effect awarded here.
namespace FluxTalents
{
 using Code=FluxClasses::Code;
 enum class EWhen:int {None,Shot,Crit,Melee,Assist,Cast,Dash,Reload,Kill,Hurt,Nova,Heal,Hero,Start,Finish,Opener,Answer,Finisher,Count};
 enum class EStat:int {None,Gun,Strike,Armor,Speed,Rate,Accuracy,Power,Life,Haste,Count};
 enum class EGain:int {None,HP,Guard,Ammo,Mana,Spell,Heal,Nova,Dash,Hero,Class,Pet,Damage,Stun,Burn,Chill,Arc,Impulse,Barrier,
                       Soak,Blind,Draw,Reload,Cape,Bond,Reply,Duet,Art,Count};
 enum class EKind:int {Body,Quick,Signature,Chain,Bridge,Apex};
 constexpr int Columns=FluxClasses::Cols,Nodes=FluxClasses::Nodes;
 constexpr float ComboSeconds=5.f;
 constexpr int Limit(EStat S)
 {
  switch(S){
   case EStat::Gun:return 12;
   case EStat::Strike:return 24;
   case EStat::Armor:return 10;
   case EStat::Speed:return 13;
   case EStat::Rate:return 13;
   case EStat::Accuracy:return 22;
   case EStat::Power:return 36;
   case EStat::Life:return 26;
   case EStat::Haste:return 20;
   default:return 0;
  }
 }
 struct FPrize
 {
  EGain Gain=EGain::None;
  int Value=0; // Percent or raw points. Durations and distances use tenths.
 };
 struct FNode
 {
  const char* Name="Unavailable";
  EKind Kind=EKind::Body;
  EStat Stat=EStat::None;
  int Points=0,Trained=0;
  EWhen First=EWhen::None,Then=EWhen::None;
  FPrize Prize{},Extra{};
  int Delay=0; // tenths of a second
  constexpr int Bonus(int R)const{return Stat==EStat::None||R<=0?0:R>1&&Trained?Trained:Points;}
  constexpr FPrize Gift(int R)const{
   return R>0&&Prize.Gain!=EGain::None?FPrize{Prize.Gain,R>1&&Trained?Trained:Prize.Value}:FPrize{};
  }
 };
 struct FLane
 {
  const char* Name;
  const char* Idea;
  FNode Skill[FluxClasses::Rows];
 };
 namespace Cards
 {
  using S=EStat;
  using W=EWhen;
  using G=EGain;
  // Constructor names intentionally identify each row in the source catalog.
  constexpr FNode Body(const char* N,S Stat,int R1,int R2){
   return {N,EKind::Body,Stat,R1,R2};
  }
  constexpr FNode Quick(const char* N,W First,G Gain,int R1,int R2,int Delay){
   return {N,EKind::Quick,S::None,0,R2,First,W::None,{Gain,R1},{},Delay};
  }
  constexpr FNode Signature(const char* N,S Stat,int R1,int R2){
   return {N,EKind::Signature,Stat,R1,R2};
  }
  constexpr FNode Chain(const char* N,W First,W Then,G Gain,int R1,int R2,int Delay){
   return {N,EKind::Chain,S::None,0,R2,First,Then,{Gain,R1},{},Delay};
  }
  constexpr FNode Bridge(const char* N,W First,G Gain,int Value,S Stat,int Bonus){
   return {N,EKind::Bridge,Stat,Bonus,0,First,W::None,{Gain,Value},{},30};
  }
  constexpr FNode Apex(const char* N,W First,G Main,int Amount,G Extra,int Value,int Delay){
   return {N,EKind::Apex,S::None,0,0,First,W::None,{Main,Amount},{Extra,Value},Delay};
  }
  inline constexpr FLane Trees[][Columns]={
#include "VocationTree.inl"
#include "VocationSeasTree.inl"
  };
  static_assert(sizeof(Trees)/sizeof(*Trees)==FluxClasses::Count);
  inline constexpr FNode Missing{};
 }
 constexpr bool BranchOK(int Id,int Col){
  return FluxClasses::Valid(Id)&&Col>=0&&Col<Columns;
 }
 constexpr const char* Branch(int Id,int Col){
  return BranchOK(Id,Col)?Cards::Trees[Id][Col].Name:"Unavailable";
 }
 constexpr const char* Strategy(int Id,int Col){
  return BranchOK(Id,Col)?Cards::Trees[Id][Col].Idea:"";
 }
 constexpr const FNode& Node(int Id,int N){
  return FluxClasses::Valid(Id)&&N>=0&&N<Nodes?Cards::Trees[Id][N%Columns].Skill[N/Columns]:Cards::Missing;
 }
 constexpr const char* Trigger(EWhen E)
 {
  switch(E){
   case EWhen::Shot:return "Gun hit";
   case EWhen::Crit:return "Gun crit";
   case EWhen::Melee:return "Melee hit";
   case EWhen::Assist:return "Pet assist";
   case EWhen::Cast:return "Spell";
   case EWhen::Dash:return "Evade";
   case EWhen::Reload:return "Reload";
   case EWhen::Kill:return "Kill";
   case EWhen::Hurt:return "Take a hit";
   case EWhen::Nova:return "Nova";
   case EWhen::Heal:return "Heal";
   case EWhen::Hero:return "Hero power";
   case EWhen::Start:return "Class start";
   case EWhen::Finish:return "Class end";
   case EWhen::Opener:return "Path opener";
   case EWhen::Answer:return "Path reply";
   case EWhen::Finisher:return "Path finish";
   default:return "";
  }
 }
 constexpr const char* Tag(int Id,int N)
 {
  const auto& T=Node(Id,N);
  switch(T.Kind){
   case EKind::Body:return T.Stat==EStat::None?"":"Passive";
   case EKind::Quick:return Trigger(T.First);
   case EKind::Signature:return "Class power";
   case EKind::Chain:return "5s combo";
   case EKind::Bridge:return Trigger(T.First);
   case EKind::Apex:return "Apex";
  }
  return "";
 }
 // No localization or engine dependency. Text and values are derived from
 // the chosen rank, including signed changes to incoming damage and timers.
 inline std::string Tenths(int N){
  return std::to_string(N/10)+(N%10?"."+std::to_string(N%10):std::string());
 }
 inline std::string StatText(EStat S,int Value)
 {
  const auto P=std::to_string(Value)+"%";
  switch(S){
   case EStat::Gun:return "+"+P+" gun damage";
   case EStat::Strike:return "+"+P+" melee damage";
   case EStat::Armor:return "-"+P+" damage taken";
   case EStat::Speed:return "+"+P+" move speed";
   case EStat::Rate:return "+"+P+" fire rate";
   case EStat::Accuracy:return "-"+P+" spread";
   case EStat::Power:return "+"+P+" class strength";
   case EStat::Life:return "+"+P+" class duration";
   case EStat::Haste:return "-"+P+" class cooldown";
   default:return {};
  }
 }
 inline std::string GiftText(FPrize Gift)
 {
  const auto N=std::to_string(Gift.Value),T=Tenths(Gift.Value)+"s";
  switch(Gift.Gain){
   case EGain::HP:return "restore "+N+"% HP";
   case EGain::Guard:return "raise shield to "+N+"% if lower";
   case EGain::Ammo:return "refill "+N+"% of the mag";
   case EGain::Mana:return "recover "+N+" mana";
   case EGain::Spell:return "cut spell timers by "+T;
   case EGain::Heal:return "cut Heal wait by "+T;
   case EGain::Nova:return "cut Nova wait by "+T;
   case EGain::Dash:return "cut evade wait by "+T;
   case EGain::Hero:return "cut hero wait by "+T;
   case EGain::Class:return "cut class wait by "+T;
   case EGain::Pet:return "cut pet wait by "+T;
   case EGain::Damage:return "pulse for "+N+"% power in 6 m";
   case EGain::Stun:return "stun in 6 m for "+T;
   case EGain::Burn:return "burn in 6 m for "+T;
   case EGain::Chill:return "chill in 6 m for "+T;
   case EGain::Arc:return "electrify in 6 m for "+T;
   case EGain::Impulse:return "push nearby foes "+Tenths(Gift.Value)+" m";
   case EGain::Barrier:return "block bolts for "+T;
   case EGain::Soak:return "soak foes in 6 m for "+T;
   case EGain::Blind:return "blind foes in 6 m for "+T;
   case EGain::Draw:return "pull nearby foes "+Tenths(Gift.Value)+" m";
   case EGain::Reload:return "shorten next reload by "+T;
   case EGain::Cape:return "cut cape wait by "+T;
   case EGain::Bond:return "cut Bond Art wait by "+T;
   case EGain::Reply:return "cut spell link wait by "+T;
   case EGain::Duet:return "cut duet wait by "+T;
   case EGain::Art:return "cut path timers by "+T;
   default:return {};
  }
 }
 // The event noun follows "On" in reactions and "After" in linked steps.
 constexpr const char* Cause(EWhen E){
  switch(E){
   case EWhen::Shot:return "a gun hit";
   case EWhen::Crit:return "a gun crit";
   case EWhen::Melee:return "a melee hit";
   case EWhen::Assist:return "a pet assist";
   case EWhen::Cast:return "a spell cast";
   case EWhen::Dash:return "an evade";
   case EWhen::Reload:return "a reload";
   case EWhen::Kill:return "a kill";
   case EWhen::Hurt:return "taking a hit";
   case EWhen::Nova:return "Nova";
   case EWhen::Heal:return "Heal";
   case EWhen::Hero:return "a hero power";
   case EWhen::Opener:return "the opening art";
   case EWhen::Answer:return "a path reply";
   case EWhen::Finisher:return "a path finisher";
   default:return "";
  }
 }
 constexpr const char* Action(EWhen E){
  switch(E){
   case EWhen::Shot:return "land a shot";
   case EWhen::Crit:return "land a gun crit";
   case EWhen::Melee:return "land a melee hit";
   case EWhen::Assist:return "get a pet assist";
   case EWhen::Cast:return "cast a spell";
   case EWhen::Dash:return "evade";
   case EWhen::Reload:return "reload";
   case EWhen::Kill:return "get a kill";
   case EWhen::Hurt:return "take a hit";
   case EWhen::Nova:return "use Nova";
   case EWhen::Heal:return "use Heal";
   case EWhen::Hero:return "use a hero power";
   case EWhen::Opener:return "start a path art";
   case EWhen::Answer:return "use a path reply";
   case EWhen::Finisher:return "finish a path art";
   default:return "";
  }
 }
 inline std::string Description(int Id,int N,int Rank=1)
 {
  const auto& T=Node(Id,N);
  const int R=Rank>1?2:1;
  if(T.Kind==EKind::Body||T.Kind==EKind::Signature){
   return T.Stat==EStat::None?std::string():StatText(T.Stat,T.Bonus(R))+".";
  }
  std::string Line;
  if(T.Kind==EKind::Bridge){
   Line=T.First==EWhen::Start?"When the class power starts, ":T.First==EWhen::Finish?"When the class power ends, ":
        T.First==EWhen::Opener?"On a path opener, ":T.First==EWhen::Answer?"On a path reply, ":"On a path finisher, ";
   return Line+GiftText(T.Prize)+". While active, "+StatText(T.Stat,T.Points)+".";
  }
  if(T.Kind==EKind::Chain)Line="After "+std::string(Cause(T.First))+", "+Action(T.Then)+" within 5s to ";
  else if(T.Kind==EKind::Apex)Line="During class power, "+std::string(Action(T.First))+" to ";
  else Line="On "+std::string(Cause(T.First))+", ";
  Line+=GiftText(T.Gift(R));
  if(T.Extra.Gain!=EGain::None)Line+=" and "+GiftText(T.Extra);
  return Line+". "+Tenths(T.Delay)+"s cooldown.";
 }
 namespace Detail
 {
  constexpr bool Match(EWhen Need,EWhen Event){
   return Need==Event||(Need==EWhen::Shot&&Event==EWhen::Crit);
  }
  // Bind validates the training code once. Hot paths use the same pure
  // stat calculation as the preview without re-running the link solver.
  constexpr int ActiveStat(int Id,Code V,EStat StatId,bool Powered)
  {
   if(!FluxClasses::Valid(Id)||StatId<=EStat::None||StatId>=EStat::Count)return 0;
   int Total=0;
   for(int Row=0;Row<=(Powered?4:2);Row+=2){
    for(int Col=0;Col<Columns;++Col){
     const int N=Row*Columns+Col;
     const auto& T=Node(Id,N);
     if(T.Stat==StatId)Total+=T.Bonus(FluxClasses::Rank(V,N));
    }
   }
   return Total<Limit(StatId)?Total:Limit(StatId);
  }
  template<typename T> constexpr T Larger(T A,T B){return A>B?A:B;}
  template<typename T> constexpr T Add(T A,T B,T Cap){return A+B<Cap?A+B:Cap;}
  constexpr float Elapse(float Left,float Dt){return Left>Dt+.00001f?Left-Dt:0;}
 }
 constexpr int Stat(int Id,Code V,EStat S,bool Powered=false)
 {
  return FluxClasses::Legal(V,FluxClasses::Budget)?Detail::ActiveStat(Id,V,S,Powered):0;
 }
 struct FGrant
 {
  int HP=0,Guard=0,Ammo=0,Mana=0;
  float Spell=0,Heal=0,Nova=0,Dash=0,Hero=0,Class=0,Pet=0;
  int Damage=0;
  float Stun=0,Burn=0,Chill=0,Arc=0,Impulse=0,Barrier=0;
  float Soak=0,Blind=0,Draw=0,Reload=0,Cape=0,Bond=0,Reply=0,Duet=0,Art=0;
  unsigned Triggered=0;
  constexpr bool Any()const{return Triggered!=0;}
  constexpr void Award(FPrize P){
   const int N=P.Value;
   const float V=.1f*N;
   switch(P.Gain){
    case EGain::HP:HP=Detail::Add(HP,N,20);break;
    case EGain::Guard:Guard=Detail::Larger(Guard,N);break;
    case EGain::Ammo:Ammo=Detail::Add(Ammo,N,50);break;
    case EGain::Mana:Mana=Detail::Add(Mana,N,36);break;
    case EGain::Spell:Spell=Detail::Add(Spell,V,3.f);break;
    case EGain::Heal:Heal=Detail::Add(Heal,V,4.f);break;
    case EGain::Nova:Nova=Detail::Add(Nova,V,4.f);break;
    case EGain::Dash:Dash=Detail::Add(Dash,V,2.f);break;
    case EGain::Hero:Hero=Detail::Add(Hero,V,4.f);break;
    case EGain::Class:Class=Detail::Add(Class,V,3.f);break;
    case EGain::Pet:Pet=Detail::Add(Pet,V,3.f);break;
    case EGain::Damage:Damage=Detail::Add(Damage,N,100);break;
    case EGain::Stun:Stun=Detail::Larger(Stun,V);break;
    case EGain::Burn:Burn=Detail::Larger(Burn,V);break;
    case EGain::Chill:Chill=Detail::Larger(Chill,V);break;
    case EGain::Arc:Arc=Detail::Larger(Arc,V);break;
    case EGain::Impulse:Impulse=Detail::Larger(Impulse,V);break;
    case EGain::Barrier:Barrier=Detail::Larger(Barrier,V);break;
    case EGain::Soak:Soak=Detail::Larger(Soak,V);break;
    case EGain::Blind:Blind=Detail::Larger(Blind,V);break;
    case EGain::Draw:Draw=Detail::Larger(Draw,V);break;
    case EGain::Reload:Reload=Detail::Larger(Reload,V);break;
    case EGain::Cape:Cape=Detail::Add(Cape,V,4.f);break;
    case EGain::Bond:Bond=Detail::Add(Bond,V,3.f);break;
    case EGain::Reply:Reply=Detail::Add(Reply,V,3.f);break;
    case EGain::Duet:Duet=Detail::Add(Duet,V,3.f);break;
    case EGain::Art:Art=Detail::Add(Art,V,3.f);break;
    default:break;
   }
  }
 };
 struct FTree
 {
  int Id=-1;
  Code Build=0;
  float Rest[Nodes]{},Window[Columns]{};
  constexpr void Bind(int ClassId,Code V){
   if(Id==ClassId&&Build==V)return;
   if(!FluxClasses::Valid(ClassId)||!FluxClasses::Legal(V,FluxClasses::Budget)){
    ClassId=-1;V=0;
   }
   // Different builds cannot inherit a prepared combo. Carry the longest
   // cooldown of a row across lanes to prevent gear-switch farming.
   for(float& W:Window)W=0;
   for(int Start=0;Start<Nodes;Start+=Columns){
    float Left=0;
    for(int I=0;I<Columns;++I)Left=Detail::Larger(Left,Rest[Start+I]);
    for(int I=0;I<Columns;++I)Rest[Start+I]=Left;
   }
   Id=ClassId;Build=V;
  }
  constexpr void Tick(float Dt){
   if(!(Dt>0))return;
   for(float& Time:Rest)Time=Detail::Elapse(Time,Dt);
   for(float& Time:Window)Time=Detail::Elapse(Time,Dt);
  }
  constexpr int Value(EStat S,bool Powered=false)const{
   return Detail::ActiveStat(Id,Build,S,Powered);
  }
  constexpr FGrant Signal(EWhen Event,bool Powered){
   FGrant Out;
   if(!FluxClasses::Valid(Id)||Event<=EWhen::None||Event>=EWhen::Count)return Out;
   for(int I=Columns;I<Nodes;++I){
    const int R=FluxClasses::Rank(Build,I);
    if(!R||Rest[I]>0)continue;
    const auto& T=Node(Id,I);
    if(T.Kind==EKind::Signature||(T.Kind==EKind::Apex&&!Powered))continue;
    if(T.Kind==EKind::Chain){
     float& Wait=Window[I%Columns];
     // One contact cannot start and finish the same chain. Later starts
     // refresh the opportunity, never a cooldown.
     if(!(Wait>0&&Detail::Match(T.Then,Event))){
      if(Detail::Match(T.First,Event))Wait=ComboSeconds;
      continue;
     }
     Wait=0;
    }else if(!Detail::Match(T.First,Event))continue;
    Out.Triggered|=1u<<I;
    Out.Award(T.Gift(R));Out.Award(T.Extra);
    Rest[I]=.1f*T.Delay;
   }
   return Out;
  }
 };
}
