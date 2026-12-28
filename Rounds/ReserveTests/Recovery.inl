// Compile the actual FStronghold entry point to cover failed-room and replay guards.
// Only presentation, UE actor state and context outside the receipt are substituted.
struct FString {
 FString()=default;
 FString(const char*){}
 const char* operator*()const{return "";}
 template<class... A> static FString Printf(const char*,A...){return {};}
 template<class A> FString& operator+=(const A&){return *this;}
};
namespace FluxRun {static const char* Name(int){return "";}}
template<class T> struct TGuardValue {
 T& Ref;T Original;
 TGuardValue(T& V,T Next):Ref(V),Original(V){Ref=Next;}
 ~TGuardValue(){Ref=Original;}
};
struct AField;
static void FluxSoundAtGain(void*,int,float){}
namespace Prizewind {
 struct FMachine {
  FPress Press;
  int Seed=0,Wave=0;
  float ShowTo=0;
  void Arm(AField&);
 };
}
struct FBossPact {
 bool Main=false,Warden=false,Defeated=false,Paid=false;
 int Grade=0;
 BossPact::FScore Score;
 Prizewind::FMachine Prize;
 FString Report;
 static bool Eligible(const AField&);
 int32 Reward(AField&,int32);
};
struct FStronghold{
 int Room=0,Lane=1;
 bool Pending=false,Fresh=false;
 Driftbound::FChallenge Progress;
 Driftbound::FPlan Plan;
 struct {void Reward(AField&,Wakecraft::FGrant){}} Wake;
 WardenEncore::FWindow Encore;
 FString Receipt,ReserveReceipt,CrestReceipt;
 int Boss(int)const;
 int Objective(const UFluxSave& P)const;
 bool Mode(const AField& F)const;
 bool RegularWarden(const AField& F)const;
 void Finish(AField&);
};
struct AField{
 UFluxSave* P=nullptr;
 bool Ready=true,Practice=false,HasBoss=false,Clear=true,Dead=false,Story=false;
 int HP=100,BossType=-1;
 float Age=0.f;
 void* GetWorld()const{return nullptr;}
 struct {bool Active=false;} Proof;
 struct {bool Active=false;void Finish(AField&,int=-1){}} Vigil;
 struct Activity {bool Live=false;bool Active()const{return Live;}};
 Activity Aviary,Summit,Dungeon,Lantern,Estuary,Opera,Passage,Redoubt;
 FStronghold Trek;
 FBossPact BossPact;
};
#include "Close.inl"

static void Recovery(){
 int rejected=0,paid=0;
 for(int j=0;j<64;++j)for(int route=0;route<3;++route)for(int seals=0;seals<=3;++seals){
  UFluxSave p;p.CampaignSeed=757+j*104729;p.Level=1000;p.Wave=321;p.TrekPaid=80;
  for(int i=2;i<p.GunCount();++i)if(p.CanFind(i))p.Owned.Add(i);
  p.Rolls[1].Favorite=true;
  p.TrekRepair();
  if(route==0)REQUIRE(ReserveStudy::Sign(p,1));
  else REQUIRE(Driftbound::Book(p,route,route==1?0:1));
  for(int i=0;i<4;++i){
   AField f;f.P=&p;f.HasBoss=i==3;
   FStronghold h;h.Room=p.Wave;h.Plan.Deal(p.CampaignSeed,p.Wave);h.Progress.Score=i<seals?4:0;
   const auto snapshot=p;
   for(int state=0;state<10;++state){
    auto after=f;
    auto test=h;
    p=snapshot;p.TrekRepair();
    switch(state){
     case 0:after.Dead=true;break;
     case 1:after.HP=0;break;
     case 2:after.Clear=false;break;
     case 3:after.Ready=false;break;
     case 4:test.Pending=true;break;
     case 5:test.Room--;break;
     case 6:after.Practice=true;break;
     case 7:after.Proof.Active=true;break;
     case 8:p.JourneyId=0;break;
     case 9:p.JourneyId=2;break;
    }
    test.Finish(after);
    REQUIRE(p.GunXP==snapshot.GunXP&&p.Alloy==snapshot.Alloy&&p.Sparks==snapshot.Sparks);
    REQUIRE(p.TrekPaid==80&&p.TrekSeals==snapshot.TrekSeals&&p.TrekReserve==snapshot.TrekReserve);
    REQUIRE(p.Owned==snapshot.Owned&&p.LootSerial==snapshot.LootSerial&&p.WakeStudy==snapshot.WakeStudy);
    REQUIRE(!p.Spellbooks[0].Experience&&!p.Spellbooks[1].Experience);
    ++rejected;
   }
   p=snapshot;p.TrekRepair();h.Finish(f);
   if(i<3){
    h.Finish(f);
    REQUIRE(p.TrekPaid==80&&p.TrekSeals==(1<<std::min(i+1,seals))-1);
    REQUIRE(p.GunXP==snapshot.GunXP&&!p.Alloy&&p.TrekReserve==snapshot.TrekReserve);
    ++p.Wave;p.TrekRepair();continue;
   }
   int base=Driftbound::XP(route==2?2:1,seals);
   REQUIRE(p.TrekPaid==81&&!p.TrekReserve&&p.Alloy==Driftbound::Alloy(seals));
   REQUIRE(p.GunXP[0]==(route==2?0:base));
   REQUIRE(p.GunXP[1]==(route==2?base:route==0?ReserveStudy::XP(seals):0));
   REQUIRE(p.Spellbooks[0].Experience==(route==2?0:100));
   REQUIRE(p.Spellbooks[1].Experience==(route==2?0:100));
   const auto committed=p;
   // Repeated result notifications, reload of a paid checkpoint and replay
   // after reverting entirely to the pre-credit snapshot all end at one payout.
   for(int attempt=0;attempt<4;++attempt){
    if(attempt==1)p=committed;
    if(attempt==2)p=snapshot;
    if(attempt==3)++p.Wave;
    p.TrekRepair();h.Finish(f);h.Finish(f);
    REQUIRE(p.GunXP==committed.GunXP&&p.Alloy==committed.Alloy&&p.Sparks==committed.Sparks);
    REQUIRE(p.TrekPaid==committed.TrekPaid&&!p.TrekReserve&&p.WakeStudy==committed.WakeStudy);
    REQUIRE(p.Spellbooks[0].Experience==committed.Spellbooks[0].Experience);
    REQUIRE(p.Spellbooks[1].Experience==committed.Spellbooks[1].Experience&&p.Owned==committed.Owned);
   }
   ++paid;
  }
 }
 std::cout<<"Recovery PASS "<<rejected<<" rejected finishes, "<<paid<<" one-time payments\n";
}
