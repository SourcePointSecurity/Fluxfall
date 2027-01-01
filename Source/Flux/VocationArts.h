#pragma once
#include "VocationTalents.h"

// Portable branch powers. Resolve once on a cast or preview, then dispatch
// each event once from its beat. No direct actor or save dependencies.
namespace FluxArts
{
 using Code=FluxClasses::Code;
 enum class EForm:int {Volley,Ricochet,Summon,Turret,Ward,Evade,Orbit,Retaliate,Bombard,Field,Spiral,Mines,Gate,Blade,Trap,Shatter,Tether,Recall,Count};
 enum class ETone:int {Steel,Fire,Frost,Volt,Light,Shadow,Growth,Gravity,Water,Count};
 // The five trace materials follow FluxOutput::Ink in the game.
 // 0 amber, 1 cyan, 2 red, 3 violet, 4 green. Keep effects on the same
 // palette from a branch opening through the player-triggered second cast.
 constexpr int TraceTint(ETone Tone){
  constexpr int Ink[]={1,0,1,3,0,3,4,3,1};
  static_assert(sizeof(Ink)/sizeof(*Ink)==int(ETone::Count));
  return Tone<ETone::Steel||Tone>=ETone::Count?1:Ink[int(Tone)];
 }
 static_assert(TraceTint(ETone::Water)==1&&TraceTint(ETone::Fire)==0&&TraceTint(ETone::Volt)==3);
 enum class EBeat:int {Open,Impact,Half,End,Count};
 enum class ESite:int {Caster,Origin,Aim,Last,Pet,Nearby,Left,Right,Count};
 enum class EAction:int {None,Burst,Fork,Return,Orbit,Lance,Pull,Repel,Freeze,Burn,Shock,Stun,Heal,Guard,Ammo,Mana,Spell,HealCD,Nova,Evade,Hero,Pet,Cape,Bond,Duet,Count};
 constexpr int Count=FluxClasses::Count*FluxClasses::Cols;
 struct FEvent
 {
  EBeat At=EBeat::Open;
  ESite Site=ESite::Caster;
  EAction Action=EAction::None;
  float Amount=0;
  constexpr bool Any()const{return Action>EAction::None&&Action<EAction::Count&&Amount>0;}
 };
 using FFocus=FEvent;
 struct FArt
 {
  const char *Name="",*Label="",*Guide="";
  EForm Form=EForm::Volley;
  ETone Tone=ETone::Steel;
  int Count=0;
  float Reach=0,Radius=0,Span=0,CD=0,Scale=0;
  FEvent After{};
  FFocus Options[FluxClasses::Rows]{};
  const char* Motif="";
 };
 struct FPlan
 {
  int Id=-1,Col=-1,Icon=-1,FocusN=-1,Rank=0;
  const FArt* Cast=nullptr;
  bool Unlocked=false;
  FEvent Main{},Focus{};
  constexpr bool Valid()const{return Cast!=nullptr;}
  constexpr bool CanCast(bool Loan=false)const{return Valid()&&(Loan||Unlocked);}
 };
 constexpr int Icon(int Id,int Col){
  return FluxTalents::BranchOK(Id,Col)?Id*FluxClasses::Cols+Col:-1;
 }
 // The first direct contact pays this once. The seal belongs to a path
 // and follows it through either evolution. Original paths keep their own
 // bespoke contact rules without acquiring an extra resource.
 enum class ESeal : int {None,Ammo,HP,Mana,Guard,Cape,Pet,Art,Dash,Heal,Bond,Count};
 constexpr ESeal Seal(int IconId){
  constexpr ESeal Keys[]={
#include "VocationSeals.inl"
#include "VocationSeasSeals.inl"
  };
  constexpr int First=FluxClasses::Original*FluxClasses::Cols;
  static_assert(sizeof(Keys)/sizeof(*Keys)==Count-First);
  return IconId>=First&&IconId<Count?Keys[IconId-First]:ESeal::None;
 }
 constexpr FluxTalents::FPrize Contact(int IconId){
  using G=FluxTalents::EGain;
  switch(Seal(IconId)){
   case ESeal::Ammo:return {G::Ammo,6};
   case ESeal::HP:return {G::HP,4};
   case ESeal::Mana:return {G::Mana,6};
   case ESeal::Guard:return {G::Guard,9};
   case ESeal::Cape:return {G::Cape,15};
   case ESeal::Pet:return {G::Pet,11};
   case ESeal::Art:return {G::Art,6};
   case ESeal::Dash:return {G::Dash,6};
   case ESeal::Heal:return {G::Heal,13};
   case ESeal::Bond:return {G::Bond,12};
   default:return {};
  }
 }
 constexpr const char* FormName(EForm Form){
  constexpr const char* Text[]={"Volley","Ricochet","Summon","Turret","Ward","Evade","Orbit","Counter",
   "Bombardment","Field","Spiral","Mines","Gate","Blade","Trap","Shatter","Tether","Recall"};
  static_assert(sizeof(Text)/sizeof(*Text)==int(EForm::Count));
  return Form>=EForm::Volley&&Form<EForm::Count?Text[int(Form)]:"";
 }
 constexpr const char* ToneName(ETone Tone){
  constexpr const char* Text[]={"Steel","Fire","Frost","Volt","Light","Shadow","Growth","Gravity","Water"};
  static_assert(sizeof(Text)/sizeof(*Text)==int(ETone::Count));
  return Tone>=ETone::Steel&&Tone<ETone::Count?Text[int(Tone)]:"";
 }
 namespace Library
 {
  using F=EForm;
  using T=ETone;
  using B=EBeat;
  using S=ESite;
  using A=EAction;
  // Damage amounts are fractions of base class power per contact.
  // Crowd control uses seconds, movement uses metres. HP, shield,
  // magazine and mana use whole units. Timer reductions use seconds.
  constexpr FEvent E(B At,S Where,A What,float Amount){return {At,Where,What,Amount};}
  constexpr FArt Power(const char* Name,const char* Guide,const char* Motif,F Form,T Tone,int Strikes,
   float Reach,float Radius,float Span,float CD,float Scale,FEvent After,
   FFocus Body,FFocus Quick,FFocus Signature,FFocus Chain,FFocus Bridge,FFocus Apex){
   return {Name,Name,Guide,Form,Tone,Strikes,Reach,Radius,Span,CD,Scale,After,
    {Body,Quick,Signature,Chain,Bridge,Apex},Motif};
  }
  inline constexpr FArt Powers[]={
#include "VocationArts.inl"
#include "VocationSeasArts.inl"
  };
  static_assert(sizeof(Powers)/sizeof(*Powers)==Count);
  inline constexpr FArt Missing{};
  constexpr bool Resource(A What){return What>=A::Heal&&What<=A::Mana;}
  constexpr bool Damage(A What){return What>=A::Burst&&What<=A::Lance;}
  constexpr int Round(float Value){return int(Value+.50001f);}
  constexpr FEvent Upgrade(FEvent Plain){
   const int Unit=Resource(Plain.Action)?1:Damage(Plain.Action)?100:10;
   Plain.Amount=float(Round(Plain.Amount*1.25f*Unit))/Unit;
   return Plain;
  }
 }
 constexpr const FArt& Art(int Id,int Col){
  const int I=Icon(Id,Col);
  return I>=0?Library::Powers[I]:Library::Missing;
 }
 constexpr FEvent Focus(int Id,int N,int Rank=1){
  if(N<0||N>=FluxClasses::Nodes||!FluxClasses::Valid(Id)||Rank<=0)return {};
  const int Row=N/FluxClasses::Cols;
  const auto Event=Art(Id,N%FluxClasses::Cols).Options[Row];
  return Rank>1&&FluxClasses::Caps[Row]>1?Library::Upgrade(Event):Event;
 }
 constexpr const char* FocusName(int Id,int N){
  return FluxClasses::Valid(Id)&&N>=0&&N<FluxClasses::Nodes?FluxTalents::Node(Id,N).Name:"";
 }
 constexpr FPlan Resolve(int Id,int Col,Code V,int FocusN=-1){
  FPlan Out;
  if(Icon(Id,Col)<0||!FluxClasses::Legal(V,FluxClasses::Budget))return Out;
  Out.Id=Id;Out.Col=Col;Out.Icon=Icon(Id,Col);Out.Cast=&Art(Id,Col);
  Out.Unlocked=FluxClasses::Rank(V,Col)>0;
  Out.Main=Out.Cast->After;
  if(FocusN>=0&&FocusN<FluxClasses::Nodes&&FocusN%FluxClasses::Cols==Col){
   const int Rank=FluxClasses::Rank(V,FocusN);
   if(Rank){
    Out.FocusN=FocusN;Out.Rank=Rank;
    Out.Focus=Focus(Id,FocusN,Rank);
   }
  }
  return Out;
 }
 constexpr const char* BeatText(EBeat At){
  switch(At){
   case EBeat::Open:return "On cast";
   case EBeat::Impact:return "On first hit";
   case EBeat::Half:return "Halfway through";
   case EBeat::End:return "At the end";
   default:return "";
  }
 }
 constexpr const char* SiteText(ESite Site){
  switch(Site){
   case ESite::Caster:return "at your feet";
   case ESite::Origin:return "at the starting point";
   case ESite::Aim:return "at the aim point";
   case ESite::Last:return "at the last hit";
   case ESite::Pet:return "beside your pet";
   case ESite::Nearby:return "at the nearest foe";
   case ESite::Left:return "left of your aim";
   case ESite::Right:return "right of your aim";
   default:return "";
  }
 }
 inline std::string EventText(FEvent Event)
 {
  if(!Event.Any())return {};
  using A=EAction;
  const auto Number=std::to_string(Library::Round(Event.Amount));
  const auto Charge=std::to_string(Library::Round(Event.Amount*100.f))+"%";
  const auto Value=FluxTalents::Tenths(Library::Round(Event.Amount*10.f));
  std::string Line=std::string(BeatText(Event.At))+", ";
  switch(Event.Action){
   case A::Burst:Line+="detonate a "+Charge+" pulse";break;
   case A::Fork:Line+="split a shot into two "+Charge+" bolts";break;
   case A::Return:Line+="launch a "+Charge+" return wave";break;
   case A::Orbit:Line+="spin two "+Charge+" blades";break;
   case A::Lance:Line+="fire a "+Charge+" piercing beam";break;
   case A::Pull:Line+="pull foes inward "+Value+" m";break;
   case A::Repel:Line+="push foes back "+Value+" m";break;
   case A::Freeze:Line+="chill foes for "+Value+"s";break;
   case A::Burn:Line+="ignite foes for "+Value+"s";break;
   case A::Shock:Line+="electrify foes for "+Value+"s";break;
   case A::Stun:Line+="stun foes for "+Value+"s";break;
   case A::Heal:return Line+"restore "+Number+"% HP.";
   case A::Guard:return Line+"raise your shield to "+Number+"% if lower.";
   case A::Ammo:return Line+"refill "+Number+"% of your magazine.";
   case A::Mana:return Line+"recover "+Number+" mana.";
   case A::Spell:return Line+"cut both spell timers by "+Value+"s.";
   case A::HealCD:return Line+"cut the Heal timer by "+Value+"s.";
   case A::Nova:return Line+"cut the Nova timer by "+Value+"s.";
   case A::Evade:return Line+"cut your evade timer by "+Value+"s.";
   case A::Hero:return Line+"cut the hero power timer by "+Value+"s.";
   case A::Pet:return Line+"cut the pet timer by "+Value+"s.";
   case A::Cape:return Line+"cut the cape timer by "+Value+"s.";
   case A::Bond:return Line+"cut the Bond Art timer by "+Value+"s.";
   case A::Duet:return Line+"cut the duet timer by "+Value+"s.";
   default:return {};
  }
  return Line+" "+SiteText(Event.Site)+".";
 }
 inline std::string FocusText(int Id,int N,int Rank=1){return EventText(Focus(Id,N,Rank));}
}
