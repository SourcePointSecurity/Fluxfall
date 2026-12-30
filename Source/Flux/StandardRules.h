#pragma once
// A sector has a stable counter for each reinforcement wave. Issuing a
// captain changes its existing seat. No extra spawns, blockers or mission IDs.
namespace FluxStandards
{
 enum class ERole:int { None, Pyre, Coil, Shelter };
 constexpr int Clamp(int A,int Max){return A<0?0:A>Max?Max:A;}
 constexpr bool Chosen(int Round,bool Swarm){
  return Swarm?(Round==2||Round==3):(Round==3||Round==6||Round==8||Round==10);
 }
 constexpr ERole Rank(unsigned Seed,int Sector,int Round,bool Swarm){
  if(!Chosen(Round,Swarm))return ERole::None;
  const int N=Swarm?Round-2:Round==3?0:Round==6?1:Round==8?2:3;
  return ERole(1+int((Seed%3+unsigned(Sector%3)+unsigned(N))%3u));
 }
 constexpr float Progress(int Round,bool Swarm){
  return Swarm?.5f*Clamp(Round-1,2):.125f*Clamp(Round-1,8);
 }
 // A modest increase per wave, with a ceiling independent of the player's
 // rarity, attack power, class or level. Stack only once at admission.
 constexpr float Defense(int Sector,int Round,bool Swarm,bool Principal){
  const float Late=Clamp(Sector-1,16)/16.f;
  return Principal?1.12f+.07f*Late:1.07f+.115f*Progress(Round,Swarm)+.055f*Late;
 }
 constexpr float Force(int Sector,int Round,bool Swarm){
  return 1.065f+.052f*Progress(Round,Swarm)+.036f*(Clamp(Sector-1,16)/16.f);
 }
 constexpr float Rally(int Sector,int Round,bool Swarm){
  return 1.f-.072f*Progress(Round,Swarm)-.034f*(Clamp(Sector-1,16)/16.f);
 }
 constexpr float Grit(int Round,bool Swarm){
  // Three to four infantry health pools allow a player to recognize
  // the signal. The captain still takes full damage during entry.
  return 3.35f+.55f*Progress(Round,Swarm);
 }
 constexpr float Warning(ERole R){return R==ERole::Pyre?1.55f:R==ERole::Coil?1.48f:1.94f;}
 constexpr float Silence=4.8f;
 constexpr float Exposed=2.75f;
 constexpr bool Counter(ERole R,bool Crit,bool Chill,bool Fire,bool Shock,bool Stagger){
  return R!=ERole::None&&(Crit||Stagger||(R==ERole::Pyre&&Chill)||(R==ERole::Coil&&Fire)||(R==ERole::Shelter&&Shock));
 }
 // A visible arrival can unfold its banner as it approaches. Keep the
 // entire counter window and never release an attack during entry grace.
 constexpr float ArrivalDelay(ERole Role,float Grace){
  const float Hold=Grace+.18f-Warning(Role);
  return Hold>.21f?Hold:.21f;
 }
 constexpr bool Bearing(float Side,float Distance,bool First=false){
  // New arrivals can be up to 28.9 m away. Start the opening signal only
  // in the forward cone and within the 27 m HUD range. Later signals keep
  // the familiar close-range rules.
  if(Distance<=110)return false;
  return First?(Side>.62f&&Distance<2590.f):(Side>.04f&&Distance<2090.f);
 }
}

