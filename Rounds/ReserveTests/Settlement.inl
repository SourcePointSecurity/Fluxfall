// Keep the historical CSV controls unchanged. Exercise newer rewards in a
// separate, fully owned inventory where the contract and Reserve IDs are fixed.
static void Settlement(){
 int cases=0,arms=0,tools=0,exclusions=0;
 for(int wave:{4,8,20,24,36,1296,1300,2400})
 for(int level:{60,90,180,300,500,750,1000})
 for(int style=0;style<=2;++style)
 for(int prior:{0,int(WardenCrest::Mastery),int(WardenCrest::Mask)}){
  UFluxSave p;
  p.Wave=wave-3;p.Level=level;p.CampaignSeed=757+style;
  p.TrekPaid=p.CrestThrough=Driftbound::Hall(wave)-1;
  for(int id=2;id<p.GunCount();++id)if(p.CanFind(id))p.Owned.Add(id);
  p.TrekRepair();
  REQUIRE(ReserveStudy::Sign(p,1));
  for(int n=0;n<3;++n){
   REQUIRE(Driftbound::Record(p,true));
   ++p.Wave;p.TrekRepair();
  }
  REQUIRE(p.Wave==wave&&p.TrekSeals==7&&ReserveStudy::Read(p)==1);
  AField f;f.P=&p;f.HasBoss=true;
  auto& h=f.Trek;h.Room=wave;h.Plan.Deal(p.CampaignSeed,wave);
  f.BossType=h.Boss(p.TrekLane);
  const int core=FluxRelic::Core(f.BossType);
  REQUIRE(FluxRelic::Valid(core)&&h.RegularWarden(f)&&FBossPact::Eligible(f));
  p.WardenCrests[core-1]=std::uint8_t(prior);
  auto& pact=f.BossPact;
  pact.Main=pact.Warden=true;
  REQUIRE(!pact.Reward(f,1)&&!pact.Paid);
  pact.Prize.Arm(f);
  const bool milestone=wave>=24&&wave%12==0;
  auto& press=pact.Prize.Press;
  REQUIRE(press.Active==milestone);
  arms+=int(milestone);
  // Zero, one or two clean windows. The second clean window is interrupted.
  auto& score=pact.Score;
  score.Goal=BossPact::Windows(wave,true);
  REQUIRE(score.Goal==2);
  for(int i=0;i<2;++i){
   const bool good=i<style,cut=good&&i==1;
   score.Start(BossPact::Crits(wave,true));
   score.Tagged=!good;
   if(cut){
    for(int j=1;j<score.Need;++j)REQUIRE(!score.Hit());
    REQUIRE(score.Hit());
   }
   if(milestone){
    const auto tool=Prizewind::Deal(p.CampaignSeed,wave,i);
    press.Start(tool);tools|=1<<int(tool);
    if(!cut){
     press.Travel(210.);
     press.Hit(1.f,true);press.Hit(1.2f,true);
     REQUIRE(press.Done);
    }
    REQUIRE(press.Close(good,cut)==good);
    REQUIRE(!press.Close(true,true));
   }
   score.End(cut);
  }
  const bool clean=style==2;
  REQUIRE(press.Stamps==(milestone?style:0)&&score.Clean()==clean&&score.Cancelled==int(clean));
  if(clean){
   h.Encore.Opened(0,true);
   REQUIRE(h.Encore.Commit(8,WardenEncore::EAction::Spell,true,true));
   REQUIRE(h.Encore.Spend(8,true,10,3,0,900,1000,0,30)>0&&h.Encore.SpentOnce);
  }
  pact.Defeated=true;
  // A scored contract still pays the chosen gun and Reserve, but no crest
  // or standard pact. Its separate Vigil payout is covered in Economy.cpp.
  {
   auto copy=p;auto scored=f;scored.P=&copy;scored.Vigil.Active=true;
   REQUIRE(!scored.Trek.RegularWarden(scored)&&!FBossPact::Eligible(scored));
   REQUIRE(!scored.BossPact.Reward(scored,1));
   scored.Trek.Finish(scored);
   REQUIRE(copy.TrekPaid==copy.TrekHall&&!copy.TrekReserve&&copy.CrestThrough==p.CrestThrough);
   REQUIRE(copy.WardenCrests==p.WardenCrests&&copy.GunXP[1]==780&&copy.GunXP[0]==340);
   ++exclusions;
  }
  const int grade=pact.Reward(f,1);
  const auto kit=KeepTempo::Pay(wave,true,clean,true);
  const int floor=milestone&&style?Prizewind::Floor(level,style):0;
  REQUIRE(grade==std::max(kit.Grade,floor)&&pact.Paid&&p.Equipped==0);
  REQUIRE(p.GunXP[0]==0&&p.GunXP[1]==kit.Mastery&&p.Alloy==kit.Alloy&&p.Sparks==kit.Sparks);
  REQUIRE(!pact.Reward(f,0));
  p.EliteRewardWave=wave;
  const int roll=p.RollLoot(true,Loot::Warden,grade);
  REQUIRE(roll>=0&&p.Rolls[roll].Quality>=grade&&p.LootSerial==1);
  const auto killed=p;
  // Death after the Warden but before escort clear. No second elite prize
  // after rebuilding the pact and no lost Reserve on eventual victory.
  f.Clear=false;f.Dead=true;h.Finish(f);
  REQUIRE(p.TrekPaid==killed.TrekPaid&&p.GunXP==killed.GunXP&&p.CrestThrough==killed.CrestThrough);
  p.TrekRepair();f.Clear=true;f.Dead=false;
  pact.Paid=false;pact.Prize={};pact.Prize.Arm(f);
  REQUIRE(!pact.Prize.Press.Active&&!pact.Reward(f,1));
  h.Finish(f);
  const int result=WardenCrest::Discovery|WardenCrest::ThreeSeals|
                   (clean?WardenCrest::Encore|WardenCrest::Flawless|WardenCrest::Duet:0);
  const auto crest=WardenCrest::Quote(prior,result);
  REQUIRE(p.TrekPaid==p.TrekHall&&!p.TrekReserve&&p.CrestThrough==p.TrekHall);
  REQUIRE(WardenCrest::Read(p,core)==(prior|result));
  REQUIRE(p.GunXP[1]-killed.GunXP[1]==780&&p.GunXP[0]-killed.GunXP[0]==340+crest.Training);
  REQUIRE(p.Alloy-killed.Alloy==70+crest.Metal&&p.Sparks-killed.Sparks==crest.Sparks);
  const auto paid=p;
  p.TrekRepair();h.Finish(f);
  REQUIRE(p.GunXP==paid.GunXP&&p.Alloy==paid.Alloy&&p.Sparks==paid.Sparks&&p.LootSerial==1);
  REQUIRE(p.WardenCrests==paid.WardenCrests&&p.CrestThrough==paid.CrestThrough);
  ++cases;
 }
 REQUIRE(cases==504&&arms==252&&exclusions==cases&&tools==7);
 std::cout<<"Settlement PASS "<<cases<<" pact and crest retries, "<<arms
          <<" Prizewind milestones, "<<exclusions<<" scored exclusions\n";
}
