#pragma once
#include "StrongholdRules.h"

// Two islands in the middle of a four-room Keep. A full chart visits all
// twelve anchorages, including four different approaches to each guardian.
namespace BrassIsles
{
 constexpr int Guardians=3, Ports=4, Charts=Guardians*Ports, Tracks=4;
 enum EMark:int { Gun, Coat, Steel, Book };
 enum EGuardian:int { Hart, Crab, Drake };
 constexpr unsigned Salt=0xb2d10271u;
 constexpr int Body[]={11,12,14};
 constexpr const char* Names[]={"Glass Hart","Cinder Crab","Monsoon Dragon"};
 constexpr const char* Routes[]={"Glasswater","Kiln Shoal","Typhoon Strait"};
 constexpr const char* Area[]={
  "Prism Landing","The Gilt Narrows","Mirrorwood","Abalone Steps",
  "Ashen Breakers","Kettle Bay","Furnace Gardens","The Sulphur Gates",
  "Thunder Moor","The Rain Flotilla","Cloudsworn Pier","Beacon of Tides"};
 constexpr const char* Focus[]={"Firearms","Armor","Melee","Magic"};
 constexpr const char* Counter[]={"Cut through the antler fan","Leave the burning pincers","Dodge the lightning run"};
 constexpr const char* Tells[]={"Sunburst","Mirror lance","Prism spiral",
   "Claw press","Hot coals","Kiln blossom","Thunderhead","Storm dive","Forked gale"};
 constexpr bool Valid(int Chart){return Chart>=0&&Chart<Charts;}
 constexpr int King(int Chart){return Valid(Chart)?Chart/Ports:-1;}
 constexpr int Port(int Chart){return Valid(Chart)?Chart%Ports:-1;}
 constexpr int Map(int Seed,int Hall,int Step){
  if(Hall<1||Hall>536870912||(Step!=1&&Step!=2))return -1;
  const unsigned Deck=Driftbound::Mix(unsigned(Seed)^Salt);
  const unsigned Serial=unsigned(Hall-1)*2u+unsigned(Step-1);
  // Rotate which side of the triangle opens first. No adjacent island can
  // repeat its guardian, even between the last and first chart of a cycle.
  const unsigned Order=Driftbound::Mix(Deck^(Serial/6u)*0x6e45d31bu);
  const unsigned I=Serial%3u;
  const unsigned Path=I!=0u&&((Order>>(Serial/3u%2u))&1u)?3u-I:I;
  const unsigned Kind=(Deck%3u+Path*(1u+(Deck>>4)%2u))%3u;
  const unsigned Plan=Driftbound::Mix(Deck^((Serial/12u+7u)*33037u+Kind));
  return int(Kind*Ports+((Plan&3u)+Serial/3u*(1u+2u*((Plan>>3)&1u)))%Ports);
 }
 constexpr int Stage(int K,float HP){
  return K<0||K>=Guardians?0:HP<=.30f?2:HP<=.65f?1:0;
 }
 constexpr int Pattern(int Kind,int Round,int Phase){
  // Never suppress an earned phase change or skip directly to an instant cast.
  return Kind<0||Kind>=Guardians||Round<0||Phase<0||Phase>2?-1:Kind*3+Round%3;
 }
 constexpr float Wind(int Attack,int Phase){
  constexpr float Base[]={1.34f,1.48f,1.61f,1.74f,1.62f,1.83f,1.50f,1.56f,1.78f};
  return Attack<0||Attack>=9?1.7f:Base[Attack]-.09f*(Phase==1?1:Phase==2?2:0);
 }
 constexpr int Rank(int Captures){
  return Captures>=24?5:Captures>=14?4:Captures>=8?3:Captures>=4?2:Captures>=2?1:0;
 }
 // Snapshot a signed Expedition boss once. Strong equipment can outrun
 // the chart ceiling. A slower gun still meets the original base health.
 // All hits apply normally, even across phase boundaries.
 constexpr float Hull(float Old,float Rated,int Wave,bool Keep,bool Hunt){
  if(!(Old>0)||!(Rated>0)||Wave<2)return Old;
  const float Depth=float(Wave>90?90:Wave);
  const float Horizon=Keep?136000.f+10300.f*Depth:Hunt?86500.f+7400.f*Depth:67100.f+5200.f*Depth;
  const float Aim=Rated*(Keep?173.f:Hunt?146.f:118.f);
  const float Ceiling=Horizon+.68f*Old;
  const float Goal=Aim<Ceiling?Aim:Ceiling;
  return Goal>Old?Goal:Old;
 }
 constexpr int Milestone(int Tier){constexpr int Goals[]={2,4,8,14,24};return Tier>=0&&Tier<5?Goals[Tier]:0;}
 constexpr int Metal(int Rank,int Breaks){return 20+Rank*4+6*(Breaks<=0?0:Breaks>3?3:Breaks);}
 constexpr int Talent(int Track,int Rank){
  return Track==Gun?110+26*Rank:Track==Coat?96+30*Rank:Track==Steel?54+16*Rank:Track==Book?90+32*Rank:0;
 }
 template<class S> bool Booked(const S& P){
  return P.JourneyId==1&&P.Wave>0&&Driftbound::Signed(P)&&P.Isles.Hall==Driftbound::Hall(P.Wave)
    &&P.Isles.Track>=0&&P.Isles.Track<Tracks&&P.Isles.Target>=0;
 }
 template<class S> int Here(const S& P){
  return Booked(P)?Map(P.CampaignSeed,P.Isles.Hall,Driftbound::Step(P.Wave)):-1;
 }
 template<class S> bool CanPay(const S& P,int Chart){
  return Valid(Chart)&&Here(P)==Chart&&P.Isles.PaidWave>=0&&P.Isles.PaidWave<P.Wave;
 }
 static_assert(sizeof(Area)/sizeof(*Area)==Charts);
}
