// Compile with /std:c++20 /W4 /WX /UNDEBUG /I Source/Flux or equivalent.
#include "CrownfallRules.h"
#include "IsleRules.h"
#include "KeepTempo.h"
#include "CrownfallPose.h"
#include "CausewayRules.h"
#include "WildcoastRules.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <initializer_list>
#include <fstream>
#include <iomanip>
#ifdef NDEBUG
#error CrownfallStudy requires active assertions
#endif

namespace Crownfall::Lab
{
 struct FPlayer
 {
  struct FBag {bool Contains(int Id)const{return Id==0;}} Owned;
  struct FLedger {int Hall=0,Seed=0,Lane=0,Paid=0,Stars=0;} Astral;
  struct FHunt {int Hall=0,Track=0,Target=0,PaidWave=0;} Isles;
  int JourneyId=1,Wave=1,CampaignSeed=0,TrekPaid=0,TrekLane=0,TrekSeals=0,TrekGun=-1,TrekHall=0,TrekReserve=0,Equipped=0;
  bool TrekFreshOpening=false,TrekForecast=false;
  int GunCount()const{return 2;}
  bool CanFind(int Id)const{return Id==1||Id==0;}
 };
 void Routes(){
  int Cases=0,Keeper=0,Types=0,Ships=0;
  for(int Seed=0;Seed<1024;++Seed){
   FPlayer P;P.CampaignSeed=int32_t(Driftbound::Mix(unsigned(Seed)));
   for(int Lane=1;Lane<=2;++Lane){
    P.Astral={};P.Isles={};P.TrekPaid=0;
    int Seen=0,Past=0;
    for(int Hall=1;Hall<=40;++Hall){
     P.Wave=4*Hall-3;
     Driftbound::Repair(P);Repair(P);
     P.Isles={Hall,(Hall+Lane)%4,2,P.Isles.PaidWave};
     const int Z=Offer(P,Lane),Other=Offer(P,3-Lane);
     assert(!Valid(Here(P))&&!Driftbound::Signed(P));
     assert(Driftbound::Book(P,Lane,2-Lane));
     const auto Legacy=P;
     assert(SignedCourt(P)==-1); // never silently enable a pre-upgrade contract
     Sign(P,true);
     assert(SignedCourt(P)==-1);
     Sign(P,false);
     assert(SignedCourt(P)==Z&&BrassIsles::Booked(P));
     assert(P.TrekPaid==Legacy.TrekPaid&&P.TrekSeals==Legacy.TrekSeals&&P.TrekGun==Legacy.TrekGun&&P.Isles.Track==Legacy.Isles.Track);
     if(Hall<FirstHall)assert(Z==-1&&Other==-1);
     else{
      assert(Valid(Z)&&Valid(Other)&&Kind(Other)!=Kind(Z));
      assert(!(Seen&(1<<Z)));
      assert(!(Past&((1<<Z)|(1<<Other))));
      Seen|=1<<Z;Past=(1<<Z)|(1<<Other);
      if(((Hall-FirstHall)%6)==5){assert(Seen==63);Seen=0;}
      auto Invalid=P;
      Invalid.TrekForecast=false;assert(SignedCourt(Invalid)==-1);Invalid=P;
      Invalid.TrekFreshOpening=false;assert(SignedCourt(Invalid)==-1);Invalid=P;
      ++Invalid.Astral.Hall;assert(SignedCourt(Invalid)==-1);Invalid=P;
      Invalid.JourneyId=2;assert(SignedCourt(Invalid)==-1);Invalid=P;
      Invalid.Astral.Seed^=1;assert(SignedCourt(Invalid)==-1);Invalid=P;
      Invalid.Astral.Lane=3-Lane;assert(SignedCourt(Invalid)==-1);Invalid=P;
      Invalid.Astral.Stars=-1;Repair(Invalid);assert(Invalid.Astral.Stars==0);
     }
     for(int Step=0;Step<4;++Step){
      P.Wave=4*Hall-3+Step;
      Driftbound::Repair(P);Repair(P);
      assert(SignedCourt(P)==Z);
      const auto Keep=Here(P);
      assert(Keep==(Step==3?Z:-1));
      assert(!Redeem(P,Z));
      if(Valid(Keep)){
       Driftbound::FPlan Plan;Plan.Deal(P.CampaignSeed,P.Wave);
       Types|=1<<Plan.Warden(Lane);
       ++Keeper;
       assert(Plan.Foe(Lane)==Plan.Warden(Lane)&&KeepTempo::Ranked(true,P.Wave)&&BossPact::Windows(P.Wave,true)==2);
      }
      const int Chart=BrassIsles::Here(P);
      if(Step==1||Step==2){
       assert(BrassIsles::CanPay(P,Chart)&&Keep==-1);
       P.Isles.PaidWave=P.Wave;
       Ships|=1<<Chart;
       assert(!BrassIsles::CanPay(P,Chart));
      }else assert(!BrassIsles::Valid(Chart));
      if(Step<3)assert(Driftbound::Record(P,true));
      else{
       assert(Driftbound::Count(P.TrekSeals)==3);
       assert(Driftbound::Claim(P));
       assert(!Driftbound::Claim(P)&&!Valid(Here(P)));
       assert(Redeem(P,Z)==Valid(Z));
       if(Valid(Z)){
        P.Astral.Paid=P.TrekHall;
        assert(!Redeem(P,Z));
       }
      }
      ++Cases;
     }
    }
   }
  }
  assert(Ships==4095&&Types==32767);
  std::printf("Crownfall routes PASS rooms=%d courts=%d wardens=15 hunts=12\n",Cases,Keeper);
 }
 void Progress(){
  int Cases=0,Mask=0,Timings=0;
  for(int Z=0;Z<Zones;++Z){
   int Ledger=0;
   for(int N=0;N<=20;++N){
    assert(Count(Ledger,Z)==Bound(N,15)&&Rank(Ledger,Z)>=0&&Rank(Ledger,Z)<=5);
    for(int Other=0;Other<Zones;++Other)if(Other!=Z)assert(Count(Ledger,Other)==0);
    Ledger=Rise(Ledger,Z,1);
   }
   for(int A=-1;A<3;++A)for(int B=-1;B<3;++B)for(int Success=0;Success<16;++Success){
    FScore Score;
    for(int Slot=0;Slot<2;++Slot){
     const int G=Slot?B:A;
     assert(Score.Open()&&!Score.Touch(3)&&Score.Touch(G)==Gate(G));
     if(Gate(G))assert(!Score.Touch((G+1)%3));
     assert(Score.Begin()&&!Score.Begin()&&!Score.Open()&&!Score.Touch(0));
     const bool Good=!!(Success&(1<<Slot)),Cut=!!(Success&(4<<Slot));
     assert(Score.Resolve(Good,Cut)&&!Score.Resolve(true,true));
    }
    assert(!Score.Open()&&!Score.Begin()&&!Score.Touch(2)&&Score.Cuts<=Score.Won);
    assert(Score.Focus(Z)==(B>=0?B:A>=0?A:Default(Z)));
    const bool Travel=A>=0&&B>=0&&A!=B;
    assert(Score.Travel()==Travel&&Score.Stars()==1+int(Travel)+int((Success&3)==3));
    for(int Level:{1,3,7,8,15,26,27,44,45,80,1200})for(int Value=0;Value<=15;++Value){
     const auto R=Reward(Level,Rise(0,Z,Value),Z,Score);
     assert(R.Id>=FluxAttire::FirstRing&&FluxAttire::Fits(23,R.Id));
     assert(R.Tier>=0&&R.Tier<=FluxAttire::LevelCap(Level)&&R.After>=R.Before&&R.After<=5&&R.XP>0&&R.Alloy>0);
     assert(Count(R.Book,Z)==Bound(Value+Score.Stars(),15));
     Mask|=1<<(R.Id-FluxAttire::FirstRing);++Cases;
    }
   }
   for(int Phase=0;Phase<2;++Phase){
    const int N=BossPact::Lanes(20,true,Phase);
    assert(N==(Phase==0?3:5));
    for(int I=0;I<N;++I){
     const auto A=Cell(Z,Phase,I);
     assert(A.Back>=0);
     for(int J=I+1;J<N;++J){
      const auto B=Cell(Z,Phase,J);
      const int X=B.Back-A.Back,Y=B.Side-A.Side;
      assert(X*X+Y*Y>=334*334);
     }
     for(int Radius:{138,158})for(int FPS:{10,24,30,60,120,240}){
      // Start movement after a 700 ms reaction, at an unusually slow
      // 2 m/s. Even the shortest legal warning has time to clear all rings.
      const int Tick=int((BossPact::Delay(1200,true)-.7f)*FPS);
      const double X=A.Back+200.*Tick/FPS,Y=A.Side;
      assert(X*X+Y*Y>(Radius+9.)*(Radius+9.));
      ++Timings;
     }
    }
   }
  }
  assert(Mask==65535&&Rise(0xffffff,0,99)==0xffffff&&Ring(7,5)==-1);
  assert(Deal(std::numeric_limits<int>::min(),536870912,1)>=0);
  std::printf("Crownfall progression PASS combinations=%d rings=16 patterns=12 lanes=%d\n",Cases,Timings);
 }
 void Districts(){
  int Deck=0;
  for(int Z=0;Z<Zones;++Z){
   const int Lane=1+Z%2;
   bool Found=false;
   for(int Wave=20+4*Z;Wave<=116&&!Found;Wave+=24)for(int Seed=757;Seed<18000;++Seed){
    if(Deal(Seed,Driftbound::Hall(Wave),Lane)!=Z)continue;
    Driftbound::FPlan Run;Run.Deal(Seed,Wave);
    if(Run.Foe(Lane)!=1)continue; // Seraph is already in the live deck
    const int Card=Causeway::Card(unsigned(Seed)+unsigned(Wave)*7919u,Wave);
    if(Wildcoast::Region(Wildcoast::Plan(Card))!=Z)continue;
    std::printf("Court %d wave %d seed %d lane %d regional district %d\n",Z,Wave,Seed,Lane,Card);
    Deck|=1<<Z;Found=true;break;
   }
  }
  assert(Deck==63);
 }
 void Rig(std::ofstream& Out){
  using namespace Art;
  int Tested=0;
  Out<<std::setprecision(10);
  for(int Type=0;Type<Colossi;++Type){
   for(int Calm=0;Calm<=1;++Calm){
    for(int Frame=0;Frame<=180;++Frame){
     const int Phase=Frame%90;
     FMotion Input{Type,Frame/30.,Unit((Phase-10.)/50.)*(Phase<=60),Phase>60?Unit((84.-Phase)/24.):0.,
      double(Frame>=90&&Frame<180),Unit(1.-std::abs(Phase-67.)/6.),Calm!=0};
     Input.Finale*=Ease(Phase/10.)*Ease((90.-Phase)/9.);
     const auto Model=Pose(Input);
     auto Span=[&](int I,int K,double Length){
      const auto& A=Model.Part[I];const auto& B=Model.Part[K];
      const double X=B.X-A.X,Y=B.Y-A.Y,Z=B.Z-A.Z;
      assert(std::abs(X*X+Y*Y+Z*Z-Length*Length)<1.e-5);
     };
     assert(Model.Part[Heart].X==119.&&Model.Part[Heart].Y==0.&&Model.Part[Heart].Z==-15.);
     for(int I:{0,1}){
      if(Type==0){
       Span(8+I,10+I,std::sqrt(25.*25.+126.*126.));
       Span(10+I,12+I,std::sqrt(52.*52.+102.*102.));
      }else if(Type==1){
       Span(8+I,14+I,std::sqrt(26.*26.+18.*18.));
       Span(8+I,12+I,190.);
      }else{
       Span(8+I,10+I,87.);Span(10+I,12+I,81.);
      }
     }
     for(int I=0;I<Bones;++I){
      const auto& J=Model.Part[I];
      for(double V:{J.X,J.Y,J.Z,J.P,J.A,J.R})assert(std::isfinite(V)&&std::abs(V)<450.);
      if(!Calm&&Out.is_open())Out<<Lord[Type]<<'\t'<<Frame<<'\t'<<I<<'\t'<<Bone[I]<<'\t'
       <<J.X<<'\t'<<J.Y<<'\t'<<J.Z<<'\t'<<J.P<<'\t'<<J.A<<'\t'<<J.R<<'\n';
      ++Tested;
     }
    }
   }
  }
  std::printf("Crownfall rigs PASS transforms=%d calm=3 hearts=3 assets=%d\n",Tested,Assets);
 }
}
int main(int Count,char** Args){
 if(Count>2)return 1;
 std::ofstream Out;
 if(Count==2){Out.open(Args[1],std::ios::out|std::ios::binary);if(!Out)return 2;}
 Crownfall::Lab::Routes();
 Crownfall::Lab::Progress();
 Crownfall::Lab::Districts();
 Crownfall::Lab::Rig(Out);
 if(Count==2){Out.flush();if(!Out.good())return 3;}
 return 0;
}
