#include <iostream>
#include <cstdlib>
#include <set>
#include <string>
#define require(q) do{if(!(q)){std::cerr<<"check failed "<<__LINE__<<" "<<#q<<std::endl;exit(7);}}while(false)
// Only view, collision and actor data are substituted. The driver below uses
// the production Reticle, AtSite, Goal and Vent, injected by Survey.py.
namespace TitheCheck {
using namespace SkyTithe;
struct Wall{FVector P,H;};
struct Scene{
 TArray<Wall> Walls;
 bool Open(FVector a,FVector b,FVector extent={})const{
  for(const auto& w:Walls){
   double start=0.,stop=1.;
   const auto v=w.P-a,d=b-a,r=w.H+extent;
   auto slab=[&](double at,double rate,double half){
    if(std::abs(rate)<1.e-9)return std::abs(at)<=half;
    double lo=(at-half)/rate,hi=(at+half)/rate;
    if(lo>hi)std::swap(lo,hi);
    start=std::max(start,lo);stop=std::min(stop,hi);
    return stop>=start;
   };
   if(slab(v.Z,d.Z,r.Z)&&slab(v.X,d.X,r.X)&&slab(v.Y,d.Y,r.Y))return false;
  }
  return true;
 }
};
struct Bot{
 FVector Feet;
 double HP=100.,Scale=1.;
 FVector At(double height)const{return Feet+FVector(0,0,height*Scale);}
};
struct Save{
 int JourneyId=1,CampaignSeed=757,Wave=3,TithePaidWave=0,XP=0,Skill=0,Alloy=0;
 bool Locked=false;
 bool ReadOnly()const{return Locked;}
 float MaxHP()const{return 200.f;}
 int SpellSlot(int)const{return 4;}
 void AwardSpellXP(int id,int x){require(id==4);Skill+=x;}
 void AwardMastery(int x){require(TithePaidWave==Wave);XP+=x;}
 void GrantAlloy(int x){Alloy+=x;}
};
struct AField;
struct FStronghold{
 bool Pending=false;
 int Room=3;
 bool Mode(const AField&)const;
};
struct AField{
 FStronghold Trek;
 Save* P=nullptr;
 struct Flag{bool Active=false;} Vigil,Proof;
 struct Activity{bool Live=false;bool Active()const{return Live;}} Dungeon,Summit;
 bool HasBoss=false,Practice=false,Menu=false,Chart=false,Dead=false,Clear=false,SavePending=false;
 bool BossPending=true,Ready=true;
 float Wait=0,HP=200,Shield=0;
 const Scene* Geometry=nullptr;
 FVector Pos{0,0,90},Ray{1,0,0};
 bool Air=false;
 TArray<Bot> Bots;
 const AField* Eye=this;
 FVector GetActorLocation()const{return Pos;}
 FVector GetComponentLocation()const{return Pos+FVector(0,0,70);}
 const AField& GetControlRotation()const{return *this;}
 FVector Vector()const{return Ray;}
 const AField* GetCharacterMovement()const{return this;}
 const AField* GetCapsuleComponent()const{return this;}
 double GetScaledCapsuleHalfHeight()const{return 90.;}
 bool IsFalling()const{return Air;}
 void Look(FVector point){Ray=(point-GetComponentLocation()).GetSafeNormal();}
};
static double operator|(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
static bool Clear(const AField& F,FVector a,FVector b){return F.Geometry->Open(a,b);}
/*Mode*/
/*Eligible*/
/*Safe*/
/*AtSite*/
struct FSkyTithe{
 FLane Lane;
 FRun Run;
 FVector Core,Left,Right;
 bool Visible=true;
 bool VisibleEvent()const{return Visible;}
 /*Markers*/
 int Room=3;
 bool Primed=false;
 EMark Queued=EMark::None;
 void Shot(AField&);
 void Order(AField& F){/*Order*/}
 void Bank(AField& F){
  do{
   /*Bank*/
  }while(false);
 }
 EMark Reticle(const AField&)const;
};
/*Reticle*/
/*Shot*/

static void Contact(){
 Scene scene;
 AField f;f.Geometry=&scene;
 FSkyTithe t;t.Run.Stage=EStage::Drift;
 t.Core={1200,0,160};
 require(t.Reticle(f)==EMark::Core);
 t.Visible=false;require(t.Reticle(f)==EMark::None);t.Visible=true;
 f.Bots.Add({{600,0,0}});
 require(t.Reticle(f)==EMark::None);
 f.Bots[0].Feet.X=1400;
 require(t.Reticle(f)==EMark::Core);
 f.Bots[0].Feet.X=600;f.Bots[0].HP=0;
 require(t.Reticle(f)==EMark::Core);
 scene.Walls.Add({{80,0,100},{3,50,80}});
 require(t.Reticle(f)==EMark::None&&!AtSite(f,{160,0,0},BaseRange));
 scene.Walls.Reset();
 for(double radius:{BaseRange,Grab}){
  require(AtSite(f,{radius,0,0},radius)&&!AtSite(f,{radius+.01,0,0},radius));
  f.Air=true;require(!AtSite(f,{},radius));f.Air=false;
  for(double v:{-1.,1.})require(AtSite(f,{0,0,45.99*v},radius)&&!AtSite(f,{0,0,46.*v},radius));
 }
 t.Left={1170,-105,166};t.Right={1170,105,166};
 t.Run.Stage=EStage::Bid;
 f.Look(t.Left);require(t.Reticle(f)==EMark::Fork);
 Save save;f.P=&save;
 t.Shot(f);require(t.Queued==EMark::None);
 t.Primed=true;
 for(auto* excluded:{&f.Menu,&f.Chart,&f.Dead,&f.Clear,&f.HasBoss,&f.Practice,&f.Proof.Active,
                     &f.Vigil.Active,&f.Trek.Pending,&f.Dungeon.Live,&f.Summit.Live,&save.Locked}){
  *excluded=true;t.Shot(f);require(t.Primed&&t.Queued==EMark::None);*excluded=false;
 }
 f.BossPending=false;t.Shot(f);require(t.Primed&&t.Queued==EMark::None);f.BossPending=true;
 t.Shot(f);require(!t.Primed&&t.Queued==EMark::Fork);
 f.Look(t.Right);require(t.Reticle(f)==EMark::Gun);
 t.Run.Stage=EStage::Tell;
 for(int i:{0,1}){
  t.Run.Wins=i;
  f.Look(i?t.Right:t.Left);require(t.Reticle(f)==EMark::None);
  f.Look(t.Vent());require(t.Reticle(f)==t.Run.Vent());
 }
}

// Follow the two legs used by TitheTrial: steer through B, turning within
// 134 cm. Supply constant planar speed, not an emulated Unreal movement tick.
// Use actual proximity ordering at the spawn and near C. Also stress the
// opposite order starting at B, regardless of the automated proximity choice.
template<class Ground>
static double Race(const FLane& lane,const Scene& scene,Ground flat,int hz,int origin){
 FSkyTithe t;t.Lane=lane;
 AField f;f.Geometry=&scene;
 if(origin==1)f.Pos+=lane.B;
 if(origin==2)f.Pos+=lane.Point(1.7);
 auto& r=t.Run;
 r.Stage=EStage::Bid;
 const double dt=1./hz;
 require(r.Step(dt,{EMark::Fork})==EBeat::Send);
 t.Order(f);
 if(origin==1)r.Reverse=false;
 else require(r.Reverse==(origin==0));
 int gates=0;
 bool via=origin==2;
 double longest=0;
 for(int i=0;i<16*hz&&!r.Terminal();i++){
  FSample sample;
  if(r.Stage==EStage::Fly){
   if(FVector::Dist2D(f.Pos,lane.B)<134.)via=true;
   const auto toward=(via?t.Goal():lane.B)-f.Pos;
   const auto next=f.Pos+toward.GetSafeNormal2D()*std::min(420.*dt,toward.Size2D());
   require(flat({next.X,next.Y,0.}));
   require(scene.Open(f.Pos,next,{34,34,84}));
   f.Pos=next;
   sample.Gate=AtSite(f,t.Goal(),Grab);
   if(sample.Gate)longest=std::max(longest,r.Since+dt);
  }
  if(r.Step(dt,sample)==EBeat::Gate){via=false;++gates;}
 }
 require(gates==2&&r.Stage==EStage::Paid&&r.Payoff==EPath::Race&&longest<=Lap+1.e-6);
 return longest;
}

// World-space core offset at t=1.1, the editor trial's catch instant.
// The hull faces the origin on an unobstructed run. Test both sway settings.
static FVector DriftCore(const FLane& lane,double time,double motion){
 const auto center=lane.Point(Glide(time));
 return center-center.GetSafeNormal2D()*74.+FVector(0,0,lane.Level+motion*10.*std::sin(2.08*time)-7.);
}
}
int main(int argc,char**argv)
{
 using namespace FluxArena;
 using namespace SkyTithe;
 TitheCheck::Contact();
 using TitheCheck::Save;
 int schedules=0;
 for(int S=1;S<=512;++S)for(int J=0;J<500;++J){
    int Count=0;
    for(int Wave=J*4+1;Wave<=J*4+4;Wave++){
        const int W=Visit(S,Wave);
        require(W>=J*4+1&&W<=J*4+3&&W!=DeadLetter::Post(S,Wave));
        if(Wave==W)Count++;
    }
    require(Count==1);++schedules;
 }
 // No delayed payment after an inactive/closed room. High-water, offer
 // timeout, late contacts, and exactly-on-edge parry and gate decisions.
 {
    Save s;
    for(int id:{0,2}){s.JourneyId=id;require(!Pay(s,3,EPath::Duel));}
    s.JourneyId=1;
    require(!Pay(s,5,EPath::Cash));
    s.TithePaidWave=9;
    require(!Pay(s,3,EPath::Duel)&&!s.Alloy&&!s.XP&&!s.Skill);
    FRun r;
    require(r.Step(.02,{EMark::Core})==EBeat::Quiet&&!r.Engaged());
    r.Stage=EStage::Drift;
    require(r.Step(.02,{EMark::Fork})==EBeat::Quiet&&!r.Engaged());
    require(r.Step(.02,{EMark::Core})==EBeat::Catch&&r.Engaged());
    require(r.Close()==EBeat::Bank&&r.Payoff==EPath::Cash&&!r.Engaged()&&r.Collect()==EBeat::Quiet);
    for(double offset:{-.001,0.,.001}){
        for(auto state:{EStage::Tell,EStage::Bid,EStage::Fly}){
            r={};r.Stage=state;
            const double limit=state==EStage::Tell?Charge:state==EStage::Fly?Lap:Choose;
            r.Since=limit-.02+offset;
            require(r.Step(.30,{})==EBeat::Quiet&&r.Since==limit-.02+offset);
            auto result=r.Step(.02,{EMark::Gun,false,true});
            auto ontime=state==EStage::Tell?EBeat::Crack:state==EStage::Fly?EBeat::Gate:EBeat::Send;
            require(result==(offset<=0.?ontime:state==EStage::Tell?EBeat::Impact:EBeat::Bank));
        }
    }
    r={};r.Stage=EStage::Lower;r.Since=Delay-.01;
    require(r.Step(.02,{EMark::Gun,true})==EBeat::Quiet&&r.Stage==EStage::Bid);
    require(r.Step(.02,{EMark::None,true})==EBeat::Quiet&&!r.Away);
    r.Step(.02,{});require(r.Away&&r.Step(.02,{EMark::None,true})==EBeat::Bank);
    FLane empty;
    auto yes=[](FVector){return true;};
    require(!empty.Plan(1,yes,yes,[](FVector,FVector,double){return false;}));
    require(!empty.Plan(1,[](FVector){return false;},yes,[](FVector,FVector,double){return true;}));
 }
 require(Threatened(Radius,86.99)&&!Threatened(Radius+.01,0.)&&!Threatened(0,87.));
 require(RadiusAt(EMark::None,240.)==0.&&RadiusAt(EMark::Core,2901.)==0.&&RadiusAt(EMark::Fork,30.)==0.);
 require(RadiusAt(EMark::Gun,2900.)<75.&&RadiusAt(EMark::Core,1600.)>50.);
 for(bool outward:{false,true})for(int n=0;n<=680;++n){
    const double dock=Flyway(1.,outward,n*.01);
    require(Flyway(dock,!outward,0.)==dock);
    require(std::abs(Flyway(dock,!outward,3.9)-(outward?0.:2.))<.001);
 }
 int checks=0;
 for(int hz:{20,24,30,45,60,90,120,144,165,240})for(int mode=0;mode<10;mode++){
    const double dt=1./hz; FRun r;r.Stage=EStage::Drift; int pulses=0;
    for(int n=1;n<31*hz&&!r.Terminal();n++){
       FSample s;s.Tap=mode?EMark::Core:EMark::None;
       if(r.Stage==EStage::Bid&&r.Since>.5){
          if(mode==1)s.Base=true;
          if(mode==2||mode==3)s.Tap=EMark::Fork;
          if(mode>3&&mode!=9)s.Tap=EMark::Gun;
       }
       if(mode==2)s.Gate=r.Since>3.;
       if(mode==3)s.Gate=r.Wins==0;
       if(mode==6)s.Far=true;
       s.Line=!s.Far&&mode!=7;
       if(r.Stage==EStage::Tell&&r.Since>.52){
          if(mode==4||(mode==8&&pulses))s.Tap=r.Vent();
          else s.Tap=r.Wins?EMark::Gun:EMark::Fork;
       }
       auto c=r.Step(dt,s);
       if(c==EBeat::Impact)++pulses;
       if(c==EBeat::Wind)require(s.Line);
    }
    if(!mode){require(!r.Engaged()&&r.Close()==EBeat::Leave);continue;}
    require(r.Stage==EStage::Paid);
    require(r.Payoff==(mode==2?EPath::Race:(mode==4||mode==8)?EPath::Duel:EPath::Cash));
    require(pulses==(mode==5?3:mode==8?1:0));
    Save p;
    require(Pay(p,3,r.Payoff)&&!Pay(p,3,EPath::Duel));
    require(p.Alloy==Metal(r.Payoff)&&p.XP==Weapon(r.Payoff)&&p.Skill==Book(r.Payoff));
    const int alloy=mode==2?28:mode==4||mode==8?34:12;
    const int mastery=mode==2?120:45;
    const int spell=mode==4||mode==8?65:0;
    require(p.Alloy==alloy&&p.XP==mastery&&p.Skill==spell&&p.TithePaidWave==3);
    for(float shield:{0.f,36.f,60.f}){
       Save reward;
       TitheCheck::AField f;f.P=&reward;f.Shield=shield;
       TitheCheck::FSkyTithe trial;trial.Run=r;
       reward.Locked=true;trial.Bank(f);
       require(!f.SavePending&&!reward.TithePaidWave&&f.Shield==shield);
       reward.Locked=false;trial.Bank(f);
       const float wanted=mode==2?std::max(shield,std::min(44.f,shield+28.16f)):shield;
       require(f.SavePending&&fabs(f.Shield-wanted)<.001&&reward.TithePaidWave==3);
       f.SavePending=false;trial.Bank(f);
       require(!f.SavePending&&fabs(f.Shield-wanted)<.001);
       require(reward.Alloy==alloy&&reward.XP==mastery&&reward.Skill==spell);
    }
    ++checks;
 }
 require(checks==90&&schedules==256000);
 const int runs=argc>1?atoi(argv[1]):FluxDistrictCount;
 const int base=argc>2?atoi(argv[2]):757;
 const bool legacy=false,pinned=false,highline=false,drift=false,relayfall=false,undertow=false,longreach=false;
 const bool prior80=false,prior104=false,prior128=false,prior138=false,focus=false,onlyAir=false;
 const std::string lineage=argc>3?argv[3]:"current";
 const bool prior150=lineage=="furnace",prior162=lineage=="pinned162";
 const bool onlyCoast=false,atlasCoast=lineage=="current";
 require(prior150||prior162||atlasCoast);
 static_assert(Glasshouse::Count==150&&Zephyr::Count==162&&Causeway::Count==192&&FluxDistrictCount==Causeway::Count);
 const int expected=prior150?Glasshouse::Count:prior162?Zephyr::Count:Causeway::Count;
 int scanned=0,coastal=0;
 std::set<int> deck;
 int supplied=0,offered=0,supplyCount=0,cacheCount=0;
 std::set<int> scatterLayouts;
 int ok=0,eligible=0,seen=0,openings=0,walks=0;
 int races=0,aims=0;
 double maxLap=0;
 std::set<int> layouts;double shortest=99999,longest=0;
 for(int j=1;j<=runs;j++)
 {
  const int s=j;
  /*Frontiers*/
  require(yard.District>=0&&yard.District<expected);
  const auto layout=uint32(base)+7919u*uint32(s);
  const int wanted=prior150?Glasshouse::Card(layout,s):prior162?Zephyr::Card(layout,s):Causeway::Card(layout,s);
  require(yard.District==wanted);
  const int coast=atlasCoast?Wildcoast::Plan(wanted):-1;
  require(yard.Isles.Active()==Wildcoast::Valid(coast));
  if(yard.Isles.Active()){require(yard.Isles.Id==coast);++coastal;}
  require(deck.insert(wanted).second);
  if(s%expected==0){
   require(int(deck.size())==expected);
   require(coastal==(atlasCoast?(s/expected)*Wildcoast::Count:0));
   deck.clear();
  }
  nav.Update(FVector::ZeroVector);
  FLane route;
  FVector front{580.+double((j*277)%621),148.+double((j*23)%71),1.};
  FVector barrel{1610.+double((j*119)%691),double((j*173)%1387)-693.,1.};
  auto Space=[&](FVector p){
   for(auto q:yard.Sites)if((q-p).Size2D()<248.)return false;
   for(auto q:surveys)if((q-p).Size2D()<248.)return false;
   return true;
  };
  TitheCheck::Scene scene,all;
  for(const auto& [style,batch]:yard.Batches)if(style&Solid)for(const auto& t:batch){
    const auto v=t.GetLocation(),h=(t.GetScale3D()*50.).GetAbs();
    const auto rot=t.GetRotation();
    const double rad=.017453292519943295,cy=cos(rot.Yaw*rad),sy=sin(rot.Yaw*rad);
    const double cp=cos(rot.Pitch*rad),sp=sin(rot.Pitch*rad),cr=cos(rot.Roll*rad),sr=sin(rot.Roll*rad);
    const FVector half{fabs(cp*cy)*h.X+fabs(sr*sp*cy-cr*sy)*h.Y+fabs(cr*sp*cy+sr*sy)*h.Z,
                       fabs(cp*sy)*h.X+fabs(sr*sp*sy+cr*cy)*h.Y+fabs(cr*sp*sy-sr*cy)*h.Z,
                       fabs(sp)*h.X+fabs(sr*cp)*h.Y+fabs(cr*cp)*h.Z};
    if(v.Z+half.Z>=14.&&v.Z-half.Z<=198.)all.Walls.Add({v,half});
    if(v.Z+half.Z<1||v.Z-half.Z>450||fabs(v.Y)>half.Y+800.||v.X< -250.-half.X||v.X>2650.+half.X)continue;
    scene.Walls.Add({v,half});
  }
  // Enclose both the 180x180x90 half-extents hull and the 50 cm radius
  // suspended chest. The box around the latter is conservative at corners.
  auto Fits=[&](FVector a,FVector b,double z){
    const FVector lift{0,0,z};
    return scene.Open(a+lift,b+lift,{180,180,90})&&
           scene.Open(route.B+lift,route.B+FVector(0,0,56),FVector(50));
  };
  auto Ground=[&](FVector p){return nav.Walkable(p)&&fabs(nav.OnFloor(p).Z)<1.;};
  const auto Seed=int(uint32(base)+7919u*j);
  if(route.Plan(Seed,Ground,Space,Fits))++openings;
  auto Permit=[&](FVector p){
   for(auto q:{front,barrel})if((q-p).Size2D()<148.)return false;
   return Space(p);
  };
  if(Visit(base,j)==j)++eligible;
  // Fresh sector. Use Field.cpp's seeded placement loops, substituting only
  // the overlap query and actor creation. Keep the actor's one yaw draw.
  const auto* Plumbing=yard.Cistern.Present()?&yard.Cistern:nullptr;
  auto& Nav=nav;
  const int LayoutSeed=Seed;
  struct FSupply{FVector Pos;int Type;};
  TArray<FSupply> Supplies;
  { // Scatter loop body selected from the live Field.cpp.
   FRandomStream R(Seed^193023);
  /*Scatter*/
    const auto center=At+FVector(0,0,105);
    if(!all.Open(center,center,{105,105,92}))continue;
    R.FRandRange(0.f,360.f);
    Supplies.Add({At,Type});break;
   }
  }
  }
  require(Supplies.Num()>0&&Supplies.Num()<=56);
  supplyCount+=Supplies.Num();
  /*Caches*/
  cacheCount+=Chosen.Num();
  for(auto loc:Chosen)Supplies.Add({loc,4});
  const auto& Jobs=yard.Sites;const auto& Survey=surveys;
  /*Clear*/
  for(bool seeded:{false,true}){
   const bool placed=seeded?route.Plan(Seed,Ground,Clear,Fits):route.Plan(Seed,Ground,Permit,Fits);
   if(!placed){if(j<170)std::cout<<"skip "<<j<<" layout "<<yard.District<<" seeded "<<seeded<<"\n";continue;}
   if(seeded){
    ++supplied;scatterLayouts.insert(yard.District);if(Visit(base,j)==j)++offered;
   }else{
    ++ok;layouts.insert(yard.District);if(Visit(base,j)==j)++seen;
   }
   double distance=0;
   for(int t=1;t<=384;++t){
    auto p=route.Point(t/192.);require(Ground(p));distance+=(p-route.Point((t-1)/192.)).Size2D();
   }
   require(distance<420.*Lap);
   for(int hz:{20,30,60,120,240}){
     const auto point=route.Point(Glide(1.1));
     const auto last=route.Point(Glide(1.1-1./hz));
     const double range=point.Size2D();
     require(range<=2900.&&range>=300.);
     // The offscreen driver's scripted camera has a single-tick lag.
     require((point-last).Size2D()<RadiusAt(EMark::Core,range-80.));
     for(double motion:{.33,1.}){
      TitheCheck::AField f;f.Geometry=&scene;
      TitheCheck::FSkyTithe t;t.Run.Stage=EStage::Drift;
      f.Look(TitheCheck::DriftCore(route,1.1-1./hz,motion));
      t.Core=TitheCheck::DriftCore(route,1.1,motion);
      require(t.Reticle(f)==EMark::Core);++aims;
     }
     for(int origin:{0,1,2}){
      maxLap=std::max(maxLap,TitheCheck::Race(route,scene,Ground,hz,origin));++races;
     }
   }
   ++walks;
   shortest=std::min(shortest,distance);longest=std::max(longest,distance);
   if(j==3&&seeded)std::cout<<"Third sector "<<yard.District<<" A "<<route.A.X<<","<<route.A.Y<<" B "<<route.B.X<<","<<route.B.Y<<" C "<<route.C.X<<","<<route.C.Y<<"\n";
  }
 }
 std::cout<<"Lineage "<<lineage<<" cards "<<expected<<" full decks "<<runs/expected<<" Wildcoast visits "<<coastal<<"\n";
 std::cout<<"Uncluttered "<<openings<<"/"<<runs<<"; 420cm/s traversals "<<walks<<"\n";
 std::cout<<"Seeded supplies "<<supplied<<"/"<<runs<<" layouts "<<scatterLayouts.size()<<" featured "<<offered<<"/"<<eligible<<"; placed "<<supplyCount<<" supplies, "<<cacheCount<<" caches\n";
 require(walks==supplied+ok&&races==walks*15&&aims==walks*10);
 require(supplied*100>=runs*99&&offered*100>=eligible*99&&(runs<expected||int(scatterLayouts.size())==expected));
 std::cout<<races<<" two-gate races, max lap "<<maxLap<<" / "<<Lap<<" s; "<<aims<<" delayed reticle contacts\n";
 std::cout<<"Pass (synthetic clutter) "<<ok<<"/"<<runs<<" layouts "<<layouts.size()<<" featured "<<seen<<"/"<<eligible<<" length "<<shortest<<".."<<longest<<" schedules "<<schedules<<", replay "<<checks<<"\n";
 require(scanned==runs&&ok*100>=runs*99&&seen*100>=eligible*99&&(runs<expected||int(layouts.size())==expected));
}
