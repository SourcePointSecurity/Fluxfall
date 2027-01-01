#include "WildDuetMotion.h"
#if WITH_DEV_AUTOMATION_TESTS || defined(FLUX_DUET_PROBE)
#include "WildDuetDrill.h"
#include "VocationShapes.h"
#include "VocationKeys.h"
#include <limits>
#include <initializer_list>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace WildDuet::Audit
{
 struct FTrial
 {
  int Cases=0,Steps=0,Clips=0,Peak=0,Visits=0,Input=0,Line=0,Checks=0;
  const char* Why="";
  bool Require(bool OK,const char* Label,int At){
   ++Checks;if(OK)return true;
   Why=Label;Line=At;return false;
  }
 };
 static bool Near(float V,float Expected){return std::abs(V-Expected)<.0001f;}
 static bool Test(FTrial& T)
 {
  #define FLUX_DUET_MUST(Expr) if(!T.Require(bool(Expr),#Expr,__LINE__))return false
  constexpr FVictim Troop{500,1000},Leader{500,1000,true},Reserved{500,1000,false,true};
  constexpr auto BadFloat=std::numeric_limits<float>::quiet_NaN();
  constexpr auto Pal=SignaturePlan(P::Faro,C::Paladin);
  FLUX_DUET_MUST(!SignaturePlan(-1,C::Fighter).Valid()&&!SignaturePlan(0,C::Fighter).Valid());
  FLUX_DUET_MUST(!SignaturePlan(P::Count+1,C::Fighter).Valid()&&!SignaturePlan(P::Nori,-1).Valid());
  FLUX_DUET_MUST(Sound(0)<0&&Sound(1)==1449&&Sound(5)==1453&&Sound(P::Count+1)<0);
  for(int Pet=P::Rime;Pet<=P::Count;++Pet)FLUX_DUET_MUST(Sound(Pet)==P::MechanicalCue(Pet,2));
  FLUX_DUET_MUST(!PathPlan(P::Tock,FluxEvolution::Resolve(C::Gunner,2,0,0)).Valid());
  FLUX_DUET_MUST(PathPlan(P::Tock,FluxEvolution::Resolve(C::Gunner,2,0,0),true).Valid());
  FLUX_DUET_MUST(Near(Pal.Damage(100,Troop,true,false),21.6f));
  FLUX_DUET_MUST(Near(Pal.Damage(100,Troop,false,true),14.256f));
  FLUX_DUET_MUST(Near(Pal.Damage(1.e6f,Troop,true,true),210));
  FLUX_DUET_MUST(Near(Pal.Damage(1.e6f,Leader,true,true),4.5f));
  FLUX_DUET_MUST(Pal.Damage(100,Reserved,true,true)==0&&Pal.Damage(BadFloat,Troop,true,true)==0);
  FLUX_DUET_MUST(Pal.Damage(-1,Troop,true,true)==0&&Pal.Damage(100,{0,100},true,true)==0);
  FLUX_DUET_MUST(Near(SignaturePlan(P::Gasket,C::Engineer).Damage(100,Troop,true,false),28.05f));
  FLUX_DUET_MUST(Near(SignaturePlan(P::Nori,C::Rogue).Damage(100,{45,100},true,false),17.375f));
  FLUX_DUET_MUST(Near(SignaturePlan(P::Tock,C::Pyromancer).Radius(),365));
  FLUX_DUET_MUST(Pal.Reaches(0,1000,290,0,0)&&!Pal.Reaches(0,1000,440,0,0));
  FLUX_DUET_MUST(!Pal.Reaches(1,1000,1000,0,0)&&Pal.Reaches(2,1000,1000,0,0));
  FLUX_DUET_MUST(!Pal.Reaches(2,1000,1000,156,0)&&!Pal.Reaches(2,1000,1000,0,-156));
  constexpr auto Hawk=SignaturePlan(P::Cirrus,C::Ranger);
  FLUX_DUET_MUST(Hawk.Reaches(0,700,700,-350,0)&&!Hawk.Reaches(1,700,700,-350,0));
  FLUX_DUET_MUST(Hawk.Reaches(1,700,700,375,0)&&!Hawk.Reaches(0,700,700,375,0));
  FLUX_DUET_MUST(!Hawk.Reaches(0,700,869,-221,0)&&!Hawk.Reaches(1,700,535,0,3));
  FLUX_DUET_MUST(!SignaturePlan(P::Nori,C::Druid).Reaches(1,1200,1200,0,0));
  FLUX_DUET_MUST(!SignaturePlan(P::Rime,C::Gunner).Reaches(0,1200,1200,260,0));
  FLUX_DUET_MUST(SignaturePlan(P::Rime,C::Gunner).Reaches(1,1200,1200,260,0));
  FLUX_DUET_MUST(SignaturePlan(P::Brim,C::Gunner).Reaches(0,1200,360,0,0));
  FLUX_DUET_MUST(SignaturePlan(P::Fin,C::Gunner).Reaches(1,900,900,-395,0));
  FLUX_DUET_MUST(!SignaturePlan(P::Mica,C::Gunner).Reaches(0,900,900,-277,0));
  FLUX_DUET_MUST(SignaturePlan(P::Lux,C::Gunner).Reaches(1,900,900,350,0));
  FLUX_DUET_MUST(!SignaturePlan(P::Gasket,C::Bard).Reaches(0,1200,1200,270,270));
  FLUX_DUET_MUST(SignaturePlan(P::Gasket,C::Pyromancer).Reaches(0,1200,1200,270,270));
  unsigned Elements=0;
  for(int Role=0;Role<C::Count;++Role){
   const auto Example=Drill::Example(Role);
   const auto& Good=Example.Good;
   const auto& Poor=Example.Poor;
   FLUX_DUET_MUST(Bonus(Role,Signature,0,Example.Left,Good)&&!Bonus(Role,Signature,0,Example.Miss,Poor));
   FLUX_DUET_MUST(!Bonus(Role,Signature,0,0.,Good)&&!Bonus(Role,Signature,0,5.,Good));
   if(C::Extended(Role)){
    const auto& R=FluxAspects::Rule(Role);
    const auto Info=Style(Role);
    FLUX_DUET_MUST(Info.Element==R.Tone&&Info.Challenge==Encore::Read(Role).Hint);
    const auto Pay=Encore::Share(Role).Pay;
    FLUX_DUET_MUST(Pay.Gain==R.Gift&&Pay.Value>0&&Pay.Value<R.Amount);
    FluxAspects::FSequence Seq;
    Seq.Start(Role);
    FLUX_DUET_MUST(!Encore::Prepared(Role,Seq));
    FLUX_DUET_MUST(Seq.Offer(R.First)==FluxAspects::EAnswer::Prime);
    FLUX_DUET_MUST(Encore::Prepared(Role,Seq)==Encore::Setup(Role));
    FLUX_DUET_MUST(Seq.Offer(R.Then)==FluxAspects::EAnswer::Release);
    FLUX_DUET_MUST(Encore::Prepared(Role,Seq)==Encore::Setup(Role));
    FLUX_DUET_MUST(!Encore::Prepared(Role==C::Shipwright?C::Hydromancer:C::Shipwright,Seq));
   }
   for(int Pet=1;Pet<=P::Count;++Pet)for(int J=-1;J<9;++J){
    const int Col=J<0?Signature:J/3;
    FPlan Plan=SignaturePlan(Pet,Role);
    if(J>=0){
     const auto Build=C::Plan(Col,20);
     const int Pin=C::PutShape(0,Col,J%3);
     const auto Route=FluxEvolution::Resolve(Role,Col,Build,Pin);
     Plan=PathPlan(Pet,Route);
     FLUX_DUET_MUST(Plan.Col==Col&&Plan.Hue==FluxEvolution::Read(Role,Col,J%3).Tone);
     int PetCode=P::Upgrade(P::Upgrade(0,12,Col*5),12,Col*5);
     FLUX_DUET_MUST(!Bonus(Role,Col,PetCode,1.,Good));
     PetCode=P::Upgrade(PetCode,12,Col*5+1);
     FLUX_DUET_MUST(Bonus(Role,Col,PetCode,1.,Poor)&&!Bonus(Role,(Col+1)%3,PetCode,1.,Good));
    }
    FLUX_DUET_MUST(Plan.Valid()&&Plan.Role==Role&&Plan.Pet==Pet&&Plan.Col==Col);
    FClock DrillRoom;
    FLUX_DUET_MUST(DrillRoom.Arm(Plan)&&Drill::Check(DrillRoom));
    FLUX_DUET_MUST(Plan.Accent().Color&&Plan.Move().Targets<=MaxTargets);
    Elements|=1u<<int(Plan.Hue);
    FLUX_DUET_MUST(Plan.Damage(1.e6f,Leader,true,true)<=4.50001f&&Plan.Damage(200,Reserved,true,true)==0);
    FLUX_DUET_MUST(Plan.Damage(200,Troop,true,true)>Plan.Damage(200,Troop,true,false));
    ++T.Cases;
    for(int Hz:{20,30,60,90,144,240}){
     FClock Timer;
     FLUX_DUET_MUST(Timer.Ready()&&!Timer.Fire(true,true)&&!Timer.Arm({}));
     FLUX_DUET_MUST(Timer.Arm(Plan)&&!Timer.Arm(Pal)&&!Timer.Fire(false,true));
     Timer.Step(BadFloat);Timer.Step(-.1);Timer.Step(0.);
     FLUX_DUET_MUST(Timer.Left==4.&&Timer.Rest==0);
     const double Dt=1./Hz;
     for(int I=1;I<4*Hz;++I)Timer.Step(Dt);
     FLUX_DUET_MUST(Timer.Primed());
     Timer.Step(Dt);
     FLUX_DUET_MUST(Timer.Ready()&&!Timer.Fire(true,false)&&!Timer.Collect(true).Any());
     FLUX_DUET_MUST(Timer.Arm(Plan)&&Timer.Fire(true,true)&&Timer.Strong&&!Timer.Fire(true,true));
     FLUX_DUET_MUST(Timer.Rest==11.&&!Timer.Confirm(1.f)&&Timer.Take()<0&&Timer.Age==0.);
     int Paid=0,Count=0,Frame=0;
     while(!Timer.Over()&&Frame<2*Hz){
      ++Frame;Timer.Step(Dt);
      const int Beat=Timer.Take();
      if(Beat<0)continue;
      FLUX_DUET_MUST(Beat==Count&&Timer.Take()==-1);
      FLUX_DUET_MUST(!Timer.Confirm(0)&&!Timer.Confirm(-1)&&!Timer.Confirm(BadFloat));
      if(!Count)FLUX_DUET_MUST(!Timer.Collect(true).Any());
      ++Count;
      if(Pet!=P::Nori||!Beat)FLUX_DUET_MUST(Timer.Confirm(4.f));
      FLUX_DUET_MUST(!Timer.Collect(false).Any());
      const auto Gift=Timer.Collect(true);
      if(Gift.Any()){
       FLUX_DUET_MUST(Beat==int(Pet==P::Nori));
       FLUX_DUET_MUST(Near(Gift.Health,(Pet==P::Nori?.03f:Pet==P::Lux?.035f:Pet==P::Rasp?.03f:Pet==P::Coil?.022f:0)+(Plan.Hue==Tone::Growth?.02f:0)));
       FLUX_DUET_MUST(Near(Gift.Ward,(Pet==P::Faro?.04f:Pet==P::Mica?.03f:Pet==P::Nacre?.035f:Pet==P::Chit?.024f:Pet==P::Pogo?.015f:Pet==P::Silt?.023f:0)+(Plan.Hue==Tone::Light?.025f:0)));
       FLUX_DUET_MUST(Gift.Mana==(Pet==P::Nori?5:Pet==P::Fin?10:Pet==P::Lux?3:Pet==P::Nacre?4:Pet==P::Ora?6:Pet==P::Coil?8:0));
       FLUX_DUET_MUST(Gift.Rounds==(Pet==P::Gasket?8:Pet==P::Brim?6:Pet==P::Skip?9:Pet==P::Chit?5:Pet==P::Flit?3:Pet==P::Burr?4:0));
       FLUX_DUET_MUST(Gift.Dash==(Pet==P::Cirrus?.75f:Pet==P::Rime?.93f:Pet==P::Mica?.45f:Pet==P::Ora?.52f:Pet==P::Skip?.28f:Pet==P::Flit?.84f:Pet==P::Silt?.62f:0));
       FLUX_DUET_MUST(Gift.Nova==(Pet==P::Tock?1.f:Pet==P::Brim?.45f:Pet==P::Rasp?.55f:Pet==P::Pogo?.8f:Pet==P::Burr?.68f:0));
       FLUX_DUET_MUST((Gift.Extra.Value>0)==(Col==Signature&&C::Extended(Role)));
       ++Paid;
      }
     }
     FLUX_DUET_MUST(Timer.Over()&&Paid==1&&Count==Plan.Move().Beats&&!Timer.Collect(true).Any());
     while(Timer.Hits<Plan.Move().Targets)FLUX_DUET_MUST(Timer.Confirm(1));
     FLUX_DUET_MUST(!Timer.Confirm(1));
     Timer.Stop();
     FLUX_DUET_MUST(!Timer.Arm(Pal)&&!Timer.Active()&&!Timer.Collect(true).Any());
     for(int I=Frame+1;I<11*Hz;++I)Timer.Step(Dt);
     FLUX_DUET_MUST(!Timer.Ready());
     Timer.Step(Dt);
     FLUX_DUET_MUST(Timer.Ready()&&Timer.Arm(Plan));
     // Deliberately skip a large frame. No event may repeat or grant a
     // reward if every hit is blocked during the entire sequence.
     FLUX_DUET_MUST(Timer.Fire(true,false));
     Timer.Step(1.4);
     for(int I=0;I<Plan.Move().Beats;++I)FLUX_DUET_MUST(Timer.Take()==I);
     FLUX_DUET_MUST(Timer.Take()==-1&&!Timer.Collect(true).Any()&&Timer.Over());
     ++T.Steps;
    }
   }
  }
  FLUX_DUET_MUST(T.Cases==C::Count*P::Count*10&&Elements==((1u<<int(Tone::Count))-1u)&&T.Steps==T.Cases*6);
  // Elemental challenges must be possible with the class's own opening
  // effect, even on a partner with no matching element or trained nodes.
  unsigned Crests=0;
  for(int Role=C::Original;Role<C::Count;++Role){
   const auto& R=FluxAspects::Rule(Role);
   const auto E=FluxAspects::Element(R.Tone,false);
   const auto Example=Drill::Example(Role);
   const double At=Window-Example.Left;
   FLUX_DUET_MUST(At>0&&At<C::Roster[Role].Duration);
   FLUX_DUET_MUST(!Example.Good.Soaked||E.Soak>At);
   FLUX_DUET_MUST(!Example.Good.Burning||E.Burn>At);
   FLUX_DUET_MUST(!Example.Good.Charged||E.Arc>At);
   FLUX_DUET_MUST(!Example.Good.Cold||E.Chill>At);
   for(int Pet=1;Pet<=P::Count;++Pet){
    if(R.First==Encore::W::Assist)FLUX_DUET_MUST(P::Initial(Pet)+.34<At);
    Motion::FScene Scene;
    Scene.Plan=SignaturePlan(Pet,Role);Scene.Strong=true;
    Scene.Goal={Example.Good.Distance,0.,65.};
    Scene.Home={-35,24,13};
    const auto& Move=Scene.Plan.Move();
    bool Painted=false;
    for(int I=1;I<70;++I){
     Scene.Time=I/60.;
     Scene.Confirmed=false;
     const int Unpaid=Motion::Weave(Scene,[](const Motion::FStroke&){});
     Scene.Confirmed=Scene.Time>=Move.Hit[Move.Beats-1];
     bool Safe=true;
     const int N=Motion::Weave(Scene,[&](const Motion::FStroke& S){
      Safe&=S.Light>0&&S.Light<=1.&&S.WidthA>0&&S.WidthB>0&&S.WidthA<=14.&&S.WidthB<=14.&&
       S.A.Length2()<5000.*5000.&&S.B.Length2()<5000.*5000.;
     });
     FLUX_DUET_MUST(Safe&&N<=Motion::Capacity&&N>=Unpaid);
     if(N>Unpaid){Painted=true;Crests|=1u<<int(Scene.Plan.Hue);}
     if(N>T.Peak)T.Peak=N;
     ++T.Clips;
    }
    FLUX_DUET_MUST(Painted);
   }
  }
  FLUX_DUET_MUST(Crests==((1u<<int(Tone::Count))-1u));
  for(int Pet=1;Pet<=P::Count;++Pet)for(int Hz:{20,30,60,144})
  for(int Test=0;Test<3;++Test)for(bool Strong:{false,true}){
   Motion::FScene Scene;
   Scene.Plan=SignaturePlan(Pet,Test==2?C::Gunner:C::Pyromancer);
   Scene.Strong=Strong;
   Scene.Goal={Test==0?0.:Test==1?170.:3400.,0.,Test==0?-100.:Test==1?0.:640.};
   Scene.Home={-85,35,16};
   for(int Frame=0;Frame<Hz*2;++Frame){
    Scene.Time=double(Frame)/Hz;Scene.Confirmed=Test>0;
    bool Safe=true;
    const int N=Motion::Weave(Scene,[&](const Motion::FStroke& S){
     Safe&=S.Light<=1.&&S.Light>0&&S.WidthA>0&&S.WidthB>0&&S.WidthA<=14&&S.WidthB<=14&&
      S.A.Length2()<5000.*5000.&&S.B.Length2()<5000.*5000.;
    });
    FLUX_DUET_MUST(Safe&&N<=Motion::Capacity);
    if(Scene.Time>.09&&Scene.Time<Scene.Plan.Move().Life-.24)FLUX_DUET_MUST(N>0);
    if(Scene.Time==0||Scene.Time>=Scene.Plan.Move().Life)FLUX_DUET_MUST(N==0);
    if(N>T.Peak)T.Peak=N;
    ++T.Clips;
   }
  }
  FLUX_DUET_MUST(T.Peak>120);
  // Capture class gestures through the actual production reader. A tap
  // retains its original switch action, and input loss cannot start a duet.
  for(int Mask=0;Mask<8;++Mask)for(bool Aim:{false,true})for(bool Block:{false,true}){
   FluxPathKeys::FGrip Grip;
   const auto First=Grip.Step({!Block,true,true,false,Aim,bool(Mask&1),bool(Mask&2),bool(Mask&4)});
   const auto Last=Grip.Step({true,false,false,true});
   const int Path=Mask==1?0:Mask==2?1:Mask==4?2:-1;
   FLUX_DUET_MUST(First.Branch==(!Block&&!Aim?Path:-1)&&First.Signature==(!Block&&Aim));
   FLUX_DUET_MUST(Last.Swap==(!Block&&!Aim&&!Mask)&&!Last.Signature&&Last.Branch==-1);
   ++T.Input;
  }
  int Cases=0;
  for(int Pet=1;Pet<=P::Count;++Pet){
   const auto Plan=SignaturePlan(Pet,C::Arcanist);
   for(int J=0;J<9;++J){
    FVictim Victim{500,1000,J==1||J==2||J==3,J==4||J==5};
    if(J==6)Victim.HP=0;
    if(J==7)Victim.Max=BadFloat;
    if(J==8)Victim.HP=-1;
    const float Amount=Plan.Damage(1000,Victim,true,false);
    FLUX_DUET_MUST(J==0?Amount>100:J<=3?Near(Amount,4.5f):Amount==0);
    ++Cases;
   }
  }
  T.Visits=Cases;
  FLUX_DUET_MUST(T.Visits==9*P::Count&&T.Input==32);
  #undef FLUX_DUET_MUST
  return true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWildDuetTest,"Flux.Partner.WildDuets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWildDuetTest::RunTest(const FString&)
{
 WildDuet::Audit::FTrial T;
 if(!WildDuet::Audit::Test(T)){
  AddError(FString::Printf(TEXT("Wild Duets line %d after %d checks: %s"),T.Line,T.Checks,ANSI_TO_TCHAR(T.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Wild Duets %d combinations, %d clocks, %d frames, %d controls, %d checks"),
  T.Cases,T.Steps,T.Clips,T.Input,T.Checks));
 return true;
}
#endif
#endif
