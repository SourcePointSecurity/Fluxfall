#pragma once
#include "VocationArts.h"

// The form and element change how a learned path actually plays. The
// original path's class event and the player's pinned effect travel with it.
// The catalog owns every returned FArt, so copying a live plan stays safe.
namespace FluxEvolution
{
 namespace C=FluxClasses;
 namespace A=FluxArts;
 using F=A::EForm;
 using T=A::ETone;
 struct FVariant {const char* Name;F Delivery;T Element;};
 struct FFork {FVariant Side[2];};
 constexpr FFork Fork(const char* One,F First,T E1,const char* Two,F Second,T E2){
  return {{{One,First,E1},{Two,Second,E2}}};
 }
 inline constexpr FFork Options[]={
#include "VocationEvolutions.inl"
#include "VocationSeasEvolutions.inl"
 };
 static_assert(sizeof(Options)/sizeof(*Options)==A::Count);
 struct FPattern
 {
  int Steps;
  float Reach,Radius,Seconds,Total,MinimumCD;
  const char* Guide;
 };
 // Each damage budget is split over all primary contacts. Wide, repeating
 // area skills forego single-target output. Shields and summons pay in time.
 inline constexpr FPattern Pattern[]={
  {7,3220,240,2.9f,2.52f,11,"Sweep your aim across a lane to place seven quick shots."},
  {5,2850,690,3.6f,2.34f,12,"Bounce five hits through the pack. The last foe loses priority."},
  {6,2670,390,6.7f,2.16f,16,"Call an ally that pursues a target and fires six shots."},
  {8,2640,360,6.9f,2.24f,16,"Plant a sentry near the aim point to deliver eight shots."},
  {4,1330,488,5.3f,1.60f,16,"Hold your ground in a ward. Four pulses protect you and hit nearby foes."},
  {3,574,362,2.6f,1.89f,12,"Dash forward. Strike on departure, along your trail and on landing."},
  {6,2280,300,5.9f,2.06f,14,"Keep moving. An orbiting weapon picks targets around you."},
  {3,2360,360,4.5f,1.86f,15,"Guard up to three hits. Each counter lands harder and blasts close attackers."},
  {4,2810,415,4.3f,2.04f,14,"Mark a spot. Four blasts fall around it after a short delay."},
  {5,2380,493,5.2f,1.97f,15,"Place a field at your aim point. Lure enemies through five pulses."},
  {7,2580,473,5.4f,2.24f,15,"Send seven blasts spiraling out from a point in the crowd."},
  {4,2380,388,6.1f,2.16f,15,"Set four mines. Enemies trip them early. Unused mines burst at the end."},
  {5,2370,481,5.2f,2.04f,14,"Raise a gate across your aim. Five sweeping beams pierce a crowd."},
  {4,501,327,2.9f,2.31f,12,"Get close and turn to steer four broad cuts in front of you."},
  {4,2260,400,5.7f,1.84f,15,"Trap a patch of ground. Four pulses stun targets in the snare."},
  {4,2580,505,4.7f,2.07f,14,"Fracture the ground. Four bursts grow wider and the last hits harder."},
  {5,2430,483,5.6f,1.93f,15,"Lock a foe in a tether. Five hits jump to one nearby target."},
  {4,2120,420,5.3f,1.96f,15,"Leave a firing anchor. Press the same power again to return to it."}
 };
 static_assert(sizeof(Pattern)/sizeof(*Pattern)==int(F::Count));
 constexpr A::FArt Make(int K,int Mode){
  auto R=A::Library::Powers[K];
  const auto& Side=Options[K].Side[Mode-1];
  const auto& P=Pattern[int(Side.Delivery)];
  R.Name=R.Label=Side.Name;R.Guide=P.Guide;
  R.Form=Side.Delivery;R.Tone=Side.Element;
  R.Count=P.Steps;R.Reach=P.Reach;R.Radius=P.Radius;R.Span=P.Seconds;
  R.Scale=P.Total/P.Steps;
  if(R.CD<P.MinimumCD)R.CD=P.MinimumCD;
  return R;
 }
 struct FBook {
  A::FArt Pages[A::Count][2]{};
  constexpr FBook(){
   for(int K=0;K<A::Count;++K)for(int N=0;N<2;++N)Pages[K][N]=Make(K,N+1);
  }
 };
 inline constexpr FBook Book{};
 constexpr const A::FArt& Read(int Id,int Col,int Mode){
  const int I=A::Icon(Id,Col);
  return I<0||Mode<1||Mode>2?A::Art(Id,Col):Book.Pages[I][Mode-1];
 }
 constexpr A::FPlan Resolve(int Id,int Col,C::Code V,int Pins){
  auto Plan=A::Resolve(Id,Col,V,C::FocusNode(V,Pins,Col));
  if(Plan.Valid()){
   const int Mode=C::Shape(Pins,Col);
   if(Mode&&C::CanShape(V,Col,Mode))Plan.Cast=&Read(Id,Col,Mode);
  }
  return Plan;
 }
 constexpr bool Check(){
  for(int K=0;K<A::Count;++K){
   const auto& O=A::Library::Powers[K];
   const auto& V=Book.Pages[K];
   if(V[0].Form==O.Form||V[1].Form==O.Form||V[1].Form==V[0].Form)return false;
   for(auto& D:V)if(!D.After.Any()||D.CD<O.CD||D.Span>=D.CD||D.Count<1||D.Count>9||
     (D.Form==F::Mines&&D.Count>5)||D.Count*D.Scale>2.53f)return false;
  }
  return true;
 }
 static_assert(Check());
}

