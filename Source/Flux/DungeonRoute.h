#pragma once
// Engine-independent Expedition rules. Neither the physical door nor a HUD
// event can settle a run. The profile, chamber and run number must all match.
namespace AuroraRoute
{
 constexpr int Count=3, Limit=2147483647;
 enum EStamp:int { Solo=1, AllCaches=2, Unbroken=4, Veteran=8, FullCircuit=16, Perfect=32 };
 constexpr bool Valid(int V){return V>=0&&V<Count;}
 constexpr int CountBits(int Value){return (Value&1)+((Value>>1)&1)+((Value>>2)&1);}
 constexpr int Gates(int Room){return Room==0?1:Room==1?3:0;}
 constexpr int Foes(int Room){return Room==2?1:3;}
 constexpr int Next(int Wins){return Wins<0||Wins>=Limit?0:Wins+1;}
 constexpr bool Available(int Sector,int Site,int PriorWins){
  return Valid(Site)&&Sector>0&&(Site==0||Sector>Site*4||PriorWins>0);
 }
 constexpr unsigned Mix(unsigned A){
  A^=A>>16; A*=0x7feb352du; A^=A>>15; A*=0x846ca68bu; return A^(A>>16);
 }
 constexpr unsigned Seed(int Campaign,int Zone,int Run){
  return Mix(unsigned(Campaign)^unsigned(Zone)*0x47ae1cabu^unsigned(Run)*0x2a3ffc6bu);
 }
 // The approach teaches the first symbol of the engine room's order.
 // The final room answers in reverse. Routes cycle all six permutations
 // before repeating, regardless of deaths, saves or campaign progress.
 constexpr int Station(int Campaign,int Zone,int Run,int Room,int Step){
  if(!Valid(Step)||!Valid(Zone)||!Valid(Room)||Run<=0)return -1;
  const unsigned Pattern=(Seed(Campaign,Zone,0)%6u+unsigned(Run-1))%6u;
  const int Place=Room==2?2-Step:Step;
  return (int(Pattern/2u)+(Pattern%2u?2:1)*Place)%3;
 }
 constexpr int Slots(int Room){return Room==0?1:3;}
 constexpr int CacheLimit(int Room){return Valid(Room)?(2<<Room)-1:0;}
 constexpr int Target(int Zone,int Room,int Which){
  // Two different guard profiles at each gate. No bosses in the approach.
  constexpr int Deck[]={7,9,16,19,2,15,17,10,8,18,2,7};
  return !Valid(Zone)||!Valid(Room)||Which<0||Which>1?-1:
         Room==2?(Which?-1:33+Zone):Deck[(Zone*2+Room)*2+Which];
 }
 constexpr int Escorts(int Zone,int Room,bool Hard){return 2+Zone+Room+int(Hard)*2;}
 constexpr int Alloy(int Room,bool Hard){return 18+Room*6+int(Hard)*12;}
 constexpr int Grade(int Zone,bool Hard){return Hard?2:Zone>0?1:0;}
 constexpr int ClaimMarks(int Risk,int Caches,int Falls,int Charged){
  const bool Full=Caches==7,Whole=Falls==0,All=Charged==3;
  return Solo|(Full?AllCaches:0)|(Whole?Unbroken:0)|(Risk?Veteran:0)|
         (All?FullCircuit:0)|(Risk&&Full&&Whole&&All?Perfect:0);
 }

 template<class R> void Reset(R& Rcd){
  const int Honours=Rcd.Stamps&63;
  Rcd=R{};Rcd.Stamps=Honours;
 }
 template<class R> bool ValidRun(const R& Rcd,int Wins){
  return Rcd.Run>0&&Rcd.Run==Next(Wins)&&Valid(Rcd.Chamber)&&
   Rcd.Grade>=0&&Rcd.Grade<=(Wins>0?1:0)&&Rcd.Keys>=0&&Rcd.Keys<=Slots(Rcd.Chamber)&&
   Rcd.Foes>=0&&Rcd.Foes<=Foes(Rcd.Chamber)&&Rcd.Cabinets>=0&&Rcd.Cabinets<=CacheLimit(Rcd.Chamber)&&
   Rcd.Falls>=0;
 }
 template<class R> void Repair(R& Rcd,int Wins){
  // A malformed input cannot turn a set of invalid bits into a cleared room.
  Rcd.Stamps=Wins>0?(Rcd.Stamps&63):0;
  if(!ValidRun(Rcd,Wins))Reset(Rcd);
 }
 template<class R> bool Open(R& Rcd,int Wins,int GradeIn){
  if(Rcd.Run||!Next(Wins)||GradeIn<0||GradeIn>int(Wins>0))return false;
  Reset(Rcd);
  Rcd.Run=Next(Wins);Rcd.Grade=GradeIn;
  return true;
 }
 template<class R> bool Ready(const R& Rcd){
  return Rcd.Run>0&&Valid(Rcd.Chamber)&&Rcd.Keys>=Gates(Rcd.Chamber)&&Rcd.Foes==Foes(Rcd.Chamber);
 }

 struct FVisit
 {
  int Zone=-1,Room=-1,Run=0,Campaign=0,Risk=0;
  template<class R> bool Match(const R& Rcd,int Wins,int Current)const{
   return Valid(Zone)&&Valid(Room)&&Run>0&&Campaign==Current&&ValidRun(Rcd,Wins)&&Rcd.Run==Run&&
    Rcd.Grade==Risk&&Rcd.Chamber==Room;
  }
  template<class R> bool At(const R& Rcd)const{
   return Run>0&&Valid(Zone)&&Valid(Room)&&Rcd.Run==Run&&Rcd.Chamber==Room&&Risk==Rcd.Grade;
  }
  template<class R> int Need(const R& Rcd)const{
   return !At(Rcd)||Rcd.Keys>=Slots(Room)?-1:Station(Campaign,Zone,Run,Room,Rcd.Keys);
  }
  template<class R> int Linked(const R& Rcd)const{
   int Mask=0;
   if(At(Rcd))for(int I=0;I<Rcd.Keys&&I<Slots(Room);++I)
    Mask|=1<<Station(Campaign,Zone,Run,Room,I);
   return Mask;
  }
  template<class R> bool Mark(R& Rcd,int StationId)const{
   if(!Valid(StationId)||StationId!=Need(Rcd))return false;
   ++Rcd.Keys;return true;
  }
  template<class R> bool Defeat(R& Rcd,int Tag,int Type)const{
   if(!At(Rcd)||Tag<0||Tag>1||Type<0||Target(Zone,Room,Tag)!=Type||(Rcd.Foes&(1<<Tag)))return false;
   Rcd.Foes|=1<<Tag;return true;
  }
  template<class R> bool Secret(R& Rcd)const{
   if(!At(Rcd)||(Rcd.Cabinets&(1<<Room)))return false;
   Rcd.Cabinets|=1<<Room;return true;
  }
  template<class R> bool Advance(R& Rcd,int Wins,int Current)const{
   if(!Match(Rcd,Wins,Current)||Room==2||!Ready(Rcd))return false;
   ++Rcd.Chamber;Rcd.Keys=Rcd.Foes=0;return true;
  }
  template<class R> bool Excellent(const R& Rcd)const{
   return Risk>0||Rcd.Cabinets==7;
  }
 };

 enum class EEvent:int { None,Invalid,Correct };
 struct FHold
 {
  int At=-1;
  double Time=0.;
  bool Latched=false;
  static constexpr double Span=.65;
  void Cancel(){*this=FHold{};}
  EEvent Tick(int Here,int NextStation,bool Aiming,double Dt){
   if(At!=Here||!Aiming||!Valid(Here)||!Valid(NextStation))Cancel();
   if(!Aiming||!Valid(Here)||!Valid(NextStation)||Latched||!(Dt>0.))return EEvent::None;
   At=Here;Time+=Dt>.1?.1:Dt;
   if(Time+1.e-8<Span)return EEvent::None;
   Time=Span;Latched=true;
   return At==NextStation?EEvent::Correct:EEvent::Invalid;
  }
  float Fill()const{return float(Time/Span);}
 };
 // Moving out cancels a crossing. Entering while the door is still locked
 // never starts a transfer the instant the last guard falls.
 struct FThreshold
 {
  bool Armed=false;
  double Time=0.;
  bool Tick(bool ReadyToPass,bool Inside,double Dt){
   if(!ReadyToPass){Time=0;Armed=false;return false;}
   if(!Inside){Time=0;Armed=true;return false;}
   if(!Armed||!(Dt>0.))return false;
   Time+=Dt>.1?.1:Dt;
   if(Time+1.e-8<.36)return false;
   Armed=false;Time=0;
   return true;
  }
 };
}
