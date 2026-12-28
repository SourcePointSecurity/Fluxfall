#include "DungeonRoute.h"
#include "VaultMotion.h"
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <array>
#include <cmath>
#include <limits>
#include <initializer_list>
using namespace AuroraRoute;
static void verify(bool ok,int at){if(!ok){std::printf("Failure at %d\n",at);std::exit(1);}}
#define REQUIRE(x) verify(bool(x),__LINE__)
struct FStop {
 int Run=0,Chamber=0,Grade=0,Keys=0,Foes=0,Cabinets=0,Falls=0,Stamps=0;
 bool operator==(const FStop&)const=default;
};
int main(){
 long long visits=0,wins=0,acts=0,perms=0,gates=0,holds=0,errors=0,steps=0,alts=0;
 REQUIRE(Next(INT_MAX)==0&&Next(INT_MAX-1)==INT_MAX&&Next(-1)==0&&Next(0)==1);
 FStop Exhausted;REQUIRE(!Open(Exhausted,INT_MAX,0));
 for(int SeedValue:{INT_MIN,-7,0,1,757,12345678,INT_MAX})for(int Z=0;Z<3;Z++){
  unsigned Seen[3]={};
  for(int Run=1;Run<=390;++Run){
   int Occupied=0;
   for(int Room=0;Room<3;Room++){
    int Pattern=0,Mask=0;
    for(int I=0;I<3;I++){
     const int Id=Station(SeedValue,Z,Run,Room,I);
     REQUIRE(Valid(Id));Mask|=1<<Id;Pattern=Pattern*3+Id;
     REQUIRE(Id==Station(SeedValue,Z,Run,1,Room==2?2-I:I));
    }
    REQUIRE(Mask==7);REQUIRE((Seen[Room]&(1u<<Pattern))==0);Seen[Room]|=1u<<Pattern;
    if(Run%6==0)Seen[Room]=0;
    ++perms;
    if(Room<2)for(int I=0;I<2;I++){
     const int Kind=Target(Z,Room,I);
     REQUIRE(Kind>=0&&Kind<21&&Kind!=5&&Kind!=6&&(Kind<11||Kind>14));
     REQUIRE(!(Occupied&(1<<Kind)));Occupied|=1<<Kind;
    }
    else REQUIRE(Target(Z,Room,0)==33+Z&&Target(Z,Room,1)==-1);
   }
  }
 }
 for(int SeedValue=1;SeedValue<=64;SeedValue++)for(int Z=0;Z<3;Z++)for(int Risk=0;Risk<2;Risk++)
 for(int Caches=0;Caches<=7;Caches++)for(int Fall=0;Fall<=1;Fall++)for(int Bonus=0;Bonus<4;Bonus++){
  FStop R;
  REQUIRE(!Open(R,0,1));
  for(int Win=Risk;Win<30;Win++){
   REQUIRE(Open(R,Win,Risk)); REQUIRE(!Open(R,Win,Risk)); REQUIRE(ValidRun(R,Win));
   REQUIRE(!ValidRun(R,Win-1)); REQUIRE(!ValidRun(R,Win+1));
   for(int Room=0;Room<3;++Room){
    FVisit V{Z,Room,Win+1,SeedValue,Risk};
    REQUIRE(V.Match(R,Win,SeedValue));
    REQUIRE(!V.Match(R,Win,SeedValue+1));
    REQUIRE(!V.Match(R,Win+1,SeedValue));
    REQUIRE(!V.Advance(R,Win,SeedValue));
    int Required=Room==2?Bonus:Gates(Room);
    VaultPlan::FMotion Lamps;
    Lamps.Set(R.Keys,false,false,V.Linked(R),V.Need(R));
    REQUIRE(Lamps.Focus==V.Need(R)&&Lamps.Linked==0);
    int Touches=0;
    for(int I=0;I<Required;++I){
     const int J=V.Need(R);
     REQUIRE(J>=0&&J<3);REQUIRE(!V.Mark(R,(J+1)%3));
     REQUIRE(V.Mark(R,J));REQUIRE(!V.Mark(R,J));Touches|=1<<J;
     REQUIRE(Lamps.Set(R.Keys,false,false,V.Linked(R),V.Need(R)));
     REQUIRE(Lamps.Focus==V.Need(R)&&Lamps.Linked==Touches);
     REQUIRE(!Lamps.Set(0,false,false,0,-1));
     REQUIRE(!Lamps.Set(R.Keys,false,false,Touches,J));
     if(Room==0||I==2)REQUIRE(Lamps.Focus==-1);
     VaultPlan::FMotion Restored;
     REQUIRE(Restored.Set(R.Keys,true,false,V.Linked(R),V.Need(R)));
     REQUIRE(Restored.Linked==Touches&&Restored.Focus==V.Need(R));
     REQUIRE(!Restored.Step(.05));
     REQUIRE(!Ready(R));++acts;
    }
    if(Caches&(1<<Room)){
     REQUIRE(V.Secret(R));REQUIRE(!V.Secret(R));
     auto Snapshot=R;Repair(Snapshot,Win);REQUIRE(Snapshot==R);
     REQUIRE(!V.Secret(Snapshot));
    }
    for(int I=0;I<(Room==2?1:2);++I){
     const int Kind=Target(Z,Room,I);
     REQUIRE(!V.Defeat(R,I,Kind+1));REQUIRE(V.Defeat(R,I,Kind));
     REQUIRE(!V.Defeat(R,I,Kind));++gates;
    }
    REQUIRE(Ready(R));R.Falls+=Fall;
    auto Snapshot=R;Repair(Snapshot,Win);REQUIRE(Snapshot==R);
    REQUIRE(!V.Advance(R,Win+1,SeedValue));
    if(Room!=2){
     REQUIRE(V.Advance(R,Win,SeedValue));
     REQUIRE(!V.Advance(R,Win,SeedValue));
     REQUIRE(!V.Match(R,Win,SeedValue));
     REQUIRE(!V.Defeat(R,0,Target(Z,Room,0))&&!V.Secret(R));
     REQUIRE(V.Need(R)==-1&&!V.Mark(R,1));
     REQUIRE(!Ready(R));
    }else{
     REQUIRE(!V.Advance(R,Win,SeedValue));
     REQUIRE(R.Cabinets==Caches);
     REQUIRE(V.Excellent(R)==bool(Risk||Caches==7));
     int Marks=ClaimMarks(Risk,Caches,R.Falls,Bonus);
     REQUIRE(((Marks&Perfect)>0)==bool(Risk&&Caches==7&&!Fall&&Bonus==3));
     if(Risk){auto P=R;P.Grade=0;REQUIRE(!V.Match(P,Win,SeedValue));++alts;}
     R.Stamps|=Marks;
     Reset(R);REQUIRE(!V.Match(R,Win,SeedValue));REQUIRE(!R.Run&&!R.Cabinets&&!R.Keys&&!R.Foes);
     REQUIRE((R.Stamps&Marks)==Marks);++wins;
    }
    ++visits;
   }
  }
 }
 for(int Room=-2;Room<6;++Room)for(int Grade0=-1;Grade0<=3;++Grade0)for(int Keys=-2;Keys<8;++Keys)
 for(int Bad=-5;Bad<=12;++Bad)for(int F=-4;F<=6;++F){
  FStop R{2,Room,Grade0,Keys,F,Bad,0,0};
  const bool Ok=ValidRun(R,1);
  Repair(R,1);
  if(Ok)REQUIRE(ValidRun(R,1));
  else {REQUIRE(!R.Run&&!Ready(R));++errors;}
 }
 for(int Hz=15;Hz<=300;++Hz)for(int Decay=0;Decay<15;++Decay)for(int Opportunity=0;Opportunity<3;++Opportunity){
  const double Dt=1./Hz;
  FHold H;FThreshold Gate;
  REQUIRE(H.Tick(0,0,true,std::numeric_limits<double>::quiet_NaN())==EEvent::None);
  REQUIRE(H.Tick(2,1,true,-100)==EEvent::None);
  int Hits=0,Wrong=0,Cross=0;
  for(int J=0;J<Hz*2;++J){REQUIRE(!Gate.Tick(true,true,Dt));++steps;}
  for(int J=0;J<Hz*5;++J){
   const bool Aim=J>=Decay;
   const int Which=J<2*Hz?(Opportunity+1)%3:Opportunity;
   const auto Code=H.Tick(Which,Opportunity,Aim,Dt);
   Hits+=int(Code==EEvent::Correct);Wrong+=int(Code==EEvent::Invalid);
   if(Code==EEvent::Correct)REQUIRE(std::abs(double(J+1-2*Hz)*Dt-.65)<Dt+.00001);
   Cross+=int(Gate.Tick(true,Aim,Dt));
   ++steps;
  }
  REQUIRE(Hits==1&&Wrong==1);REQUIRE(Cross==(Decay?1:0));
  REQUIRE(H.Fill()==1.f);H.Tick(Opportunity,Opportunity,false,Dt);REQUIRE(!H.Latched&&H.Fill()==0);
  ++holds;
 }
 std::printf("AuroraRoute PASS visits=%lld wins=%lld keys=%lld permutations=%lld guards=%lld malformed=%lld timecases=%lld frames=%lld stepdowns=%lld\n",
  visits,wins,acts,perms,gates,errors,holds,steps,alts);
}
