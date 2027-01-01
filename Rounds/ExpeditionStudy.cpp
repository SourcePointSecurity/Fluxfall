// Compiled by VerifyJourney.py. Inventory and roll sinks are deterministic
// substitutes. The tested rule and eligibility functions come from Source/Flux.
#include "Sliprace.h"
constexpr int BossOrder[]={/*Roster*/};
static_assert(sizeof(BossOrder)/sizeof(*BossOrder)==15);
#include "PetLaurel.h"
#include "PartnerRules.h"
#include "StrongholdRules.h"
#include "TempestRules.h"
#include "PrizewindRules.h"
#include "WardenCrest.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <numeric>
#include <array>
using int32=int;
constexpr int INDEX_NONE=-1;
struct FMath {
 static int Min(int a,int b){return std::min(a,b);}
 static float Max(float a,float b){return std::max(a,b);}
 static float Clamp(float x,float a,float b){return std::clamp(x,a,b);}
};
template<class T>struct Arr:std::vector<T>{
 void SetNumZeroed(int n){this->resize(n);}
 void Reset(){this->clear();}
 int Num()const{return int(this->size());}
 bool IsValidIndex(int n)const{return n>=0&&n<Num();}
 bool Contains(int n)const{return std::find(this->begin(),this->end(),n)!=this->end();}
};
namespace VaultTrail {enum class ESource {Masks,Sliprace};}
struct UFluxSave{
 int JourneyId=1,Wave=1,CampaignSeed=757,Level=5200,TrekHall=0,TrekPaid=0,TrekGun=-1,TrekLane=0,TrekSeals=0;
 int CourtStamp=0,CourtBits=0,SpillwayWave=0,PetSlot=1,Equipped=0,Alloy=0,Sparks=0;
 int EliteRewardWave=0,Claims=0,Grade=0,Spell[2]{},CrestThrough=0;
 Arr<int> GunXP,Owned,Rolls,PetMedals,PetXP,PetTrees,WardenCrests;
 bool Block=false,FailRoll=false,TrekFreshOpening=false;
 UFluxSave(){GunXP.resize(480);Owned.resize(480);Rolls.resize(480);std::iota(Owned.begin(),Owned.end(),0);}
 bool ReadOnly()const{return Block;}
 bool CanFind(int Id)const{return Owned.Contains(Id);}
 int GunCount()const{return 480;}
 static constexpr int SchoolCount=8;
 int SpellSlot(int n)const{return n;}
 void AwardSpellXP(int Id,int X){Spell[Id]+=X;}
 void GrantAlloy(int n){Alloy+=n;}
 void AwardMastery(int n){GunXP.at(Equipped)+=n;}
 int GrantStudySparks(int n){Sparks+=n;return n;}
 int RollLoot(bool Elite,VaultTrail::ESource Source,int Floor){
  if(FailRoll)return INDEX_NONE; assert(Elite);++Claims;Grade=Floor;return 39;
 }
};
/*FieldPrizes*/
void reload(UFluxSave& P){
 Driftbound::Repair(P);FieldPet::Repair(P);PetLaurel::Repair(P);FieldPrizes::Repair(P);WardenCrest::Repair(P);
}
struct FHostile {
 struct FRef {bool Bound=false;bool IsValid()const{return Bound;}};
 float HP=1, Max=1, Wind=.4f, Armor=0, Guard=0, SoakedUntil=0, ChilledUntil=0, Burn=0, Disrupt=0;
 int Variant=0;
 bool IsBoss=false;
 FRef Shell;
 struct {int Kind=0;} Patrol,Pursuit;
 struct {int Kind=0;FRef GuardedBy;} Court;
 struct {float ShelteredUntil=0;} Maneuver;
 struct {bool Active=false;} Moon;
 struct {int Kind=1;bool Earned=false;} Caravan;
 bool Boss()const{return IsBoss;}
};
struct AField{
 struct Profile{int Wave=1297,CaravanPaid=1296;};
 const Profile* P;float Aim=0,Age=10;
};
namespace PetSupport {
/*Protect*/
/*Surface*/
}
static double Rating(const AField& F,const FHostile& B,int Id,double Dist,double Angle){
/*Score*/
 return Value;
}
static void targetProbe(){
 AField::Profile Player;
 AField F{&Player};
 FHostile Courier, Ordinary;
 Ordinary.Caravan.Kind=0;Ordinary.HP=480;Ordinary.Wind=0;
 const auto priority=Rating(F,Courier,1,1200.,1.);
 const auto alternative=Rating(F,Ordinary,1,600.,1.);
 assert(priority<alternative&&PetSupport::Protected(F,Courier)&&!PetSupport::Protected(F,Ordinary));
 int states=0;
 for(int type=0;type<=3;++type)for(bool earned:{false,true})for(int stamp:{0,1296,1297})
 for(float hp:{.5f,1.f,1.1f,98.f}){
  Courier.Caravan={type,earned};Courier.HP=hp;Player.CaravanPaid=stamp;
  float limit=(type&&!earned&&stamp<1297)?std::min(80.f,std::max(0.f,hp-1.f)):80.f;
  assert((limit<=0)==PetSupport::Protected(F,Courier));++states;
 }
 std::printf("PASS %d Caravan targeting states, original Faro scores %.0f vs %.0f, protected excluded at selection and release\n",states,priority,alternative);
}
static void surfaceProbe(){
 using namespace FieldPet;
 AField::Profile Player;
 AField F{&Player};
 FHostile Base;
 Base.Caravan.Kind=0;Base.Wind=0;Base.HP=Base.Max=100;
 // Status timers equal to the current age have expired.
 Base.SoakedUntil=Base.ChilledUntil=Base.Maneuver.ShelteredUntil=F.Age;
 int states=0;
 for(int kind=0;kind<7;++kind)for(int plate=0;plate<7;++plate)for(bool wet:{false,true}){
  auto B=Base;
  B.IsBoss=kind==1;B.Patrol.Kind=kind==2;B.Pursuit.Kind=kind==3;
  B.Caravan.Kind=kind==4;B.Court.Kind=kind==5;B.Moon.Active=kind==6;
  B.Variant=plate==1?3:0;B.Armor=plate==2;B.Guard=plate==3;
  B.Shell.Bound=plate==4;B.Court.GuardedBy.Bound=plate==5;
  if(plate==6)B.Maneuver.ShelteredUntil+=1;
  if(wet)B.SoakedUntil+=1;
  const auto state=PetSupport::Surface(F,B);
  assert(state.Ordinary==(kind==0)&&state.Armor==(plate!=0)&&state.Wet==wet);
  ++states;
 }
 // Lower production scores put candidates first in the target queue.
 // Compare at equal aim and range unless noted.
 std::array<int,Count+1> covered{};
 auto prefer=[&](int id,const FHostile& first,const FHostile& second,double d1=800.,double d2=800.){
  assert(Rating(F,first,id,d1,1.)<Rating(F,second,id,d2,1.));
  ++covered.at(id);
 };
 auto wind=Base;wind.Wind=.4f;
 auto special=wind;special.Caravan.Kind=1;
 auto boss=Base;boss.IsBoss=true;
 auto soaked=Base;soaked.SoakedUntil+=1;
 auto cold=Base;cold.ChilledUntil+=1;
 auto hot=Base;hot.Burn=1;
 auto guarded=Base;guarded.Guard=1;
 auto weak=Base;weak.HP=25;
 auto jammed=Base;jammed.Disrupt=1;
 for(int id:{Faro,Gasket,Nori,Tock})prefer(id,wind,Base);
 prefer(Cirrus,boss,Base);
 for(int id:{Rime,Skip})prefer(id,Base,cold);
 for(int id:{Brim,Burr})prefer(id,Base,hot);
 for(int id:{Fin,Silt})prefer(id,soaked,Base);
 for(int id:{Mica,Pogo})prefer(id,guarded,Base);
 for(int id:{Lux,Nacre,Ora,Chit})prefer(id,wind,special);
 prefer(Rasp,weak,Base);
 prefer(Flit,Base,Base,1200.,600.);
 prefer(Coil,Base,jammed);
 for(int id=1;id<=Count;++id)assert(covered[id]==1);
 std::printf("PASS %d target surfaces and %d companion priorities\n",states,Count);
}
int main(){
 targetProbe();
 surfaceProbe();
 using namespace FieldPrizes;
 int claims=0,keeps=0,missions=0,flags=0,activeCourses=0,joins=0,repeats=0;
 for(int Pet=1;Pet<=5;++Pet)for(int Pick=0;Pick<3;++Pick){
  auto Code=PetLaurel::Plan(Pet,Pick,12);assert(PetLaurel::Route(Code)==Pick);
  FieldPet::FSignal Signal{};
  auto Trigger=FieldPet::Prepare(Pet,Code,Signal);
  assert(PetLaurel::Apply(Trigger,Pet,Code,100)==Pick);
  if(Trigger.Read(FieldPet::EStat::Duration)>0)assert(Trigger.Read(FieldPet::EStat::Mark)>0);
 }
 for(int seed:{0,757,758,3602,192837,10234567,1000079,2147483646}){
  UFluxSave P;
  P.CampaignSeed=seed;
  Tempest::FDraft Tier{};
  Tier.SelectedTier=5;
  int Serial=0;
  for(int W=1;W<=12960;++W){
   ++missions;P.Wave=W;
   reload(P);
   int Room=Driftbound::Step(W);
   if(Room==0){
    assert(!P.TrekFreshOpening&&Driftbound::Book(P,W%8==1?1:2,17));
    reload(P);
   }
   assert(P.TrekFreshOpening&&Driftbound::FreshDeck(P));
   if(W%12==1){
    auto legacy=P;legacy.TrekFreshOpening=false;
    reload(legacy);assert(Driftbound::Signed(legacy)&&!Driftbound::FreshDeck(legacy));
    legacy.Wave+=4;reload(legacy);
    assert(!Driftbound::Signed(legacy)&&Driftbound::FreshDeck(legacy));
   }
   assert(Driftbound::Signed(P)&&P.TrekHall==P.TrekPaid+1);
   Driftbound::FPlan Plan{};Plan.Deal(seed,W,Driftbound::FreshDeck(P));
   if(W>1&&W%12==1){
    Driftbound::FPlan Previous,Old;
    Previous.Deal(seed,W-1);Old.Deal(seed,W,false);
    for(int side:{1,2}){
     ++joins;
     if(Previous.Warden(side)==Old.Foe(side))++repeats;
     assert(Previous.Warden(side)!=Plan.Foe(side));
    }
    for(int i=3;i<15;++i)assert(Plan.Order[i]==Old.Order[i]);
    for(int i=0;i<4;++i)assert(Plan.Goals[i]==Old.Goals[i]);
    for(int i=0;i<3;++i)assert(std::count(Old.Order,Old.Order+3,Plan.Order[i])==1);
   }
   assert(Plan.Room==Room&&Plan.Foe(P.TrekLane)>=0&&Plan.Foe(P.TrekLane)<15);
   if(W>=24&&W%12==0){assert(Prizewind::Milestone(P));++flags;}
   Tempest::FContext C{P.Level,W,false};
   assert(Tempest::Begin(Tier,C,Serial)==5);
   for(int n=0;n<7;++n)assert(Tempest::Duplicate(Tier,C,++Serial,true)==(n<6));
   Tempest::Repair(Tier,C,Serial);
   assert(Tempest::Duplicate(Tier,C,++Serial,true)==0);
   bool lowered=W%11==0;
   if(lowered){
    Tempest::FAlternate A;
    assert(Tempest::Act(Tier,C,Tempest::EAction::LowerNow,2,{},A).Allowed());
    Tempest::Repair(Tier,C,Serial);
    assert(Tempest::Begin(Tier,C,Serial)==2);
    assert(Tempest::Act(Tier,C,Tempest::EAction::Schedule,5,{},A).Allowed());
   }
   P.PetSlot=(W-1)%5+1;
   FieldPet::Credit(P,false);
   bool earned=PetLaurel::Award(P,P.PetSlot,1);
   assert(earned==(W<=500));
   P.EliteRewardWave=W;reload(P);assert(!PetLaurel::Award(P,P.PetSlot,1));
   if(Room<3){
    FAward Award;
    if(W>=6){
     assert(Advance(P,2,1,Award)&&Award.Id<0);reload(P);
     assert(!Advance(P,2,1,Award)&&!Advance(P,1,0,Award));
     P.FailRoll=true;assert(!Advance(P,1,1,Award));P.FailRoll=false;
     assert(Advance(P,1,1,Award)&&Award.Id==39);++claims;
     assert(P.Grade==(W>=256?6:W>=96?5:W>=24?4:3));
     reload(P);
     for(int i=1;i<=4;i++)assert(!Advance(P,i,4,Award));
    }
    if(Sliprace::Offered(P.CampaignSeed,W)){
     ++activeCourses;
     assert(!Grant(P,true,1,Award));assert(Grant(P,true,2+(W%2),Award));++claims;reload(P);
     assert(!Grant(P,true,3,Award)&&!Grant(P,true,2,Award));
    }
    assert(Driftbound::Record(P,true));
    assert(!Driftbound::Record(P,true));
   }else{
    assert(P.TrekSeals==7);assert(Driftbound::Claim(P));++keeps;
    const int id=FluxRelic::Core(BossOrder[Plan.Warden(P.TrekLane)]);
    const int before=WardenCrest::Read(P,id);
    const int lane=P.TrekLane==Driftbound::Collection?1:2;
    const int after=before|60|lane;
    const int xp=P.GunXP.at(17),metal=P.Alloy,sparks=P.Sparks;
    auto prize=WardenCrest::Collect(P,id,17,true,true,1);
    const int gained=before==0?5:((before&lane)?0:1);
    const bool repeat=before==63,complete=before!=63&&after==63;
    assert(prize.Repeat==repeat&&prize.Finish==complete&&prize.Gain==gained);
    assert(P.CrestThrough==W/4&&WardenCrest::Read(P,id)==after);
    assert(P.GunXP.at(17)==xp+70*gained+(repeat?250:complete?600:0));
    assert(P.Alloy==metal+15*gained+(repeat?20:0));
    assert(P.Sparks==sparks+(repeat?1:complete?4:0));
    reload(P);assert(!Driftbound::Claim(P));
    auto pay=WardenCrest::Collect(P,FluxRelic::Core(BossOrder[Plan.Warden(P.TrekLane)]),17,true,true,1);
    assert(!pay.Repeat&&!pay.Gain);
   }
   int got=Tempest::Clear(Tier,C);
   assert(got==(lowered?0:11));assert(!Tempest::Clear(Tier,C));
  }
  assert(WardenCrest::Learned(P)==90&&P.TrekPaid==3240);
  for(int pet=1;pet<=5;++pet){
   assert(PetLaurel::Medals(P,pet)==100);
   assert(FieldPet::XP(P,pet)==FieldPet::MaxXP);
  }
 }
 assert(activeCourses==8*3239&&joins==17264&&repeats>0);
 std::printf("PASS %d possible chapter transitions, adjacent repeat pairs before=%d after=0\n",joins,repeats);
 std::printf("PASS %d scheduled Sliprace offers\n",activeCourses);
 std::printf("PASS %d synthetic progressions, %d signed keeps, %d prizewind flags, %d side grants, 15 pair templates\n",missions,keeps,flags,claims);
}
