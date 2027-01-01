#include "GunLegacySwitch.h"
#if (FLUX_GUN_LEGACY && WITH_DEV_AUTOMATION_TESTS) || defined(FLUX_LEGACY_PROBE)
#include "GunLegacyDesk.h"
#include "GunLegacyBeat.h"
#include "GunLegacyGlyph.h"
#include <cstring>
#include <limits>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace GunLegacy::Audit
{
 struct FTrial {
  int Checks=0,Line=0,Builds=0,Clocks=0,Frames=0,Peak=0,Sketch=0,Routes=0;
  int Windows=0,Dials=0;
  const char* Why="";
  bool Assert(bool Ok,int RowNumber,const char* Message){
   ++Checks;
   if(!Ok){Line=RowNumber;Why=Message;}
   return Ok;
  }
 };
 static bool Near(double V,double W){return std::abs(V-W)<.00005;}
 static bool Overlap(const FBox2& A,const FBox2& B){
  return A.X<B.X+B.W&&A.X+A.W>B.X&&A.Y<B.Y+B.H&&A.Y+A.H>B.Y;
 }
 static bool Art(const Glyph::FStroke& S,bool CardView){
  const auto Inside=[&](const Glyph::FPoint& P){
   return CardView?P.X>=0&&P.Y>=0&&P.X<=480&&P.Y<=118:P.Length2()<=38.*38.;
  };
  return Inside(S.A)&&Inside(S.B)&&(S.A-S.B).Length2()>.00001&&
    S.Size>0&&S.Size<=20&&S.Alpha>0&&S.Alpha<=1.;
 }
 bool Test(FTrial& T)
 {
  #define LEGACY_ASSERT(expr) if(!T.Assert(bool(expr),__LINE__,#expr))return false
  const auto Inf=std::numeric_limits<float>::infinity();
  const auto Nan=std::numeric_limits<double>::quiet_NaN();
  const int XP[]={980,4940,10440,22440,38940,67940};
  LEGACY_ASSERT(!Valid(-1)&&!Valid(255)&&!Valid(65537)&&!Valid(2147483647));
  LEGACY_ASSERT(Direct(0)==1&&Sound(0)<0&&Tax(1)==3&&Tax(2)==4&&Tax(3)==5);
  LEGACY_ASSERT(Next(0)==8&&Next(1)==8&&Next(80)==0&&Next(1000)==0);
  LEGACY_ASSERT(!Attained(80,79)&&!Attained(1,7)&&Attained(1,51)==45&&Attained(45,60)==60);
  for(int J=0;J<GatesTotal;++J){
   const int MK=Gates[J];
   LEGACY_ASSERT(FloorXP(MK)==XP[J]&&Unlocked(MK)==J+1&&Next(MK-1)==MK);
  }
  for(int MK=-2;MK<84;++MK){
   int Variants=0;
   for(int Word=-3;Word<258;++Word){
    const int Fixed=Clean(Word,MK);
    const bool Legal=Word>=0&&Word<=15&&(!Word||(Word%4&&MK>=8&&
                     (MK>=20||!(Word&4))&&(MK>=45||!(Word&8))));
    LEGACY_ASSERT(Allowed(Word,MK)==Legal&&Allowed(Fixed,MK)&&Clean(Fixed,MK)==Fixed);
    LEGACY_ASSERT((Legal&&Word==Fixed)||(!Legal&&Word!=Fixed));
    if(Fixed)LEGACY_ASSERT(Word%4==Fixed%4&&Word<=15&&Word>=1&&Word>=Fixed);
    if(Legal)++Variants;
   }
   LEGACY_ASSERT(Variants==(MK>=45?13:MK>=20?7:MK>=8?4:1));
  }
  const FKit Stock{1,8,0,30,.1f};
  FFinalBeat Locked;
  LEGACY_ASSERT(!Locked.Begin(Stock,2)&&!Locked.Active());
  LEGACY_ASSERT(!Locked.Begin({},0)&&!Locked.Complete(Stock));
  LEGACY_ASSERT(Near(Aftershock(100.f,10000.f,false),10.)&&Near(Aftershock(1000.f,100.f,false),4.));
  LEGACY_ASSERT(Near(Aftershock(1000.f,100.f,true),.08)&&!Aftershock(-1,100,false));
  LEGACY_ASSERT(!Aftershock(Inf,100,true)&&!Aftershock(50,Inf,false));
  LEGACY_ASSERT(SettleScale>.70f&&SettleScale<.80f&&Near(RelayScale,.50));
  for(int First=-1;First<=Schools;++First)for(int Second=-1;Second<=Schools;++Second){
   const bool Pair=School(First)&&School(Second)&&First!=Second;
   LEGACY_ASSERT(PartnerSchool(First,First,Second)==(Pair?Second:-1));
   LEGACY_ASSERT(PartnerSchool(Second,First,Second)==(Pair?First:-1));
   LEGACY_ASSERT(PartnerSchool(-1,First,Second)==-1);
  }
  LEGACY_ASSERT(Stock.Ready()&&Stock.Beat().Travel==210&&Near(Stock.Window(),3.45)&&Near(Stock.LoadCut(),28.));
  LEGACY_ASSERT(Stock.Rounds()==5&&Near(Stock.KickCut(),27.)&&Near(Stock.Recovery(),7.2));
  FKit One{1,80,0,30,.1f};
  LEGACY_ASSERT(One.Rounds()==7&&Near(One.LoadCut(),35.)&&Near(One.KickCut(),34.)&&Near(One.Recovery(),6.25));
  One.Code=9;
  LEGACY_ASSERT(!One.LoadCut()&&Near(One.KickCut(),23.)&&Near(One.FocusTime(),2.5));
  One.Capacity=500;
  LEGACY_ASSERT(One.Rounds()==10);
  One={2,8,0,30,.1f};
  LEGACY_ASSERT(Near(One.Damage(100,1000,false),40)&&Near(One.Delay(),.304)&&Near(One.Window(),2.3));
  LEGACY_ASSERT(Near(One.Damage(1000,100,false),20)&&Near(One.Damage(1000,100,true),.4));
  LEGACY_ASSERT(!One.Damage(-4,100,false)&&!One.Damage(Inf,100,true)&&!One.Damage(20,0,false));
  One.MK=80;
  LEGACY_ASSERT(Near(One.Damage(100,1000,false),48)&&Near(One.Delay(),.304)&&Near(One.Window(),3.05));
  One.Code=10;
  LEGACY_ASSERT(Near(One.Damage(100,1000,false),19)&&Near(One.Damage(1000,100,true),.24));
  LEGACY_ASSERT(One.Targets()==3&&One.Radius()==550.f&&Near(One.FinishDelay(),.26));
  One={3,8,1,6,.16f};
  LEGACY_ASSERT(One.Mana()==7.f&&!One.Cool()&&!One.Damage(100,100,false));
  One.MK=60;
  LEGACY_ASSERT(One.Mana()==10.f);
  One.Code=11;
  LEGACY_ASSERT(!One.Mana()&&Near(One.Cool(),1.15)&&One.Targets()==3);
  One.MK=45;
  LEGACY_ASSERT(Near(One.Cool(),.75));
  One.Period=Inf;LEGACY_ASSERT(!One.Ready());
  One.Period=0;LEGACY_ASSERT(!One.Ready());
  One.Period=.45f;One.Model=-1;LEGACY_ASSERT(!One.Ready());
  One.Model=0;One.Capacity=0;LEGACY_ASSERT(!One.Ready());
  One.Capacity=30;One.MK=44;LEGACY_ASSERT(!One.Ready());
  One.Code=0;LEGACY_ASSERT(!One.Ready());
  One.Code=4;LEGACY_ASSERT(!One.Ready());

  int StyleCount[Styles]={},NewCount[Styles]={},Bank[12]={};
  const int Expected[]={35,17,20,24,23,15},TideStyles[]={11,4,4,7,5,3};
  for(int Model=0;Model<Arsenal::ModelCount;++Model){
   const int Rhythm=int(Style(Model));
   LEGACY_ASSERT(Rhythm>=0&&Rhythm<Styles);
   if(Model<Arsenal::TideModel)++StyleCount[Rhythm];
   else ++NewCount[Rhythm];
   for(int Word=1;Word<=15;++Word)if(Valid(Word)){
    ++T.Builds;
    const int Id=Sound(Word)-1540;
    LEGACY_ASSERT(Id>=0&&Id<12&&Need(Word)>0&&Need(Word)<=45);
    ++Bank[Id];
    const FKit Rule{Word,80,Model,30,.05f+float(Model%16)*.08f};
    FKit LockedRule=Rule;LockedRule.MK=TopMK-1;
    LEGACY_ASSERT(!Locked.Begin(LockedRule,4,2,3));
    const double Lead=LeadTime(Rule),Span=GoldTime(Rule),Step=StepCm(Rule);
    LEGACY_ASSERT(Lead>.5&&Span>.47&&Span<.90&&Lead+Span+ImpactDelay<Rule.Recovery());
    LEGACY_ASSERT(Step>=75.&&Step<=105.);
    if(Rule.Path()==EPath::Rainmaker){
     LEGACY_ASSERT(!Locked.Begin(Rule,0,1,1)&&!Locked.Begin(Rule,0,1,-1));
    }
    LEGACY_ASSERT(Rule.Ready()&&Rule.Recovery()>4.5f&&Rule.Window()>Rule.Delay()+Rule.Cadence());
    LEGACY_ASSERT(Make(Rule.Path(),Rule.Alt(),Rule.Final())==Word);
    LEGACY_ASSERT(Rule.KickCut()<40&&Rule.LoadCut()<=35&&Rule.Rounds()>0&&Rule.Rounds()<=10);
    LEGACY_ASSERT(std::strlen(Action(Word))<=15&&std::strlen(Name(Word))<=15&&std::strlen(Finish(Word))<=15);
    for(int FPS:{20,30,60,90,144,240}){
     ++T.Clocks;
     const double Dt=1./FPS;
     const bool Wind=Rule.Path()==EPath::Switchback,Rain=Rule.Path()==EPath::Rainmaker;
     const int ElementId=Model%8;
     // Model a held trigger, a released trigger, a miss and the permitted
     // follow-up at each native update rate on all 12 paths of each family.
     const bool Aim=!Wind&&!Rain;
     FFinalBeat Timing;
     LEGACY_ASSERT(Timing.Begin(Rule,8,ElementId,(ElementId+1)%Schools));
     LEGACY_ASSERT(Timing.Timing()&&!Timing.Released&&Timing.Fence==8&&!Timing.Ticket);
     Timing.Age(Rule,Nan,true,false);Timing.Age(Rule,Inf,true,false);Timing.Age(Rule,0,true,false);
     LEGACY_ASSERT(Timing.Left==Lead&&!Timing.Released);
     auto Held=Timing;
     Held.Age(Rule,Lead+.05,false,false);
     Held.Launch(Rule,10,Aim,Step*Step);
     LEGACY_ASSERT(Held.Phase==EBeat::Open&&!Held.Ticket);
     Held.Age(Rule,Span,false,false);
     LEGACY_ASSERT(Held.Reason==ESlip::Lift&&!Held.Active());
     auto Early=Timing;Early.Age(Rule,.10,true,false);Early.Launch(Rule,8,Aim,Step*Step);
     LEGACY_ASSERT(Early.Reason==ESlip::Early&&!Early.Hit(Rule,9,true));
     auto Late=Timing;Late.Age(Rule,Lead+Span,true,false);
     LEGACY_ASSERT(Late.Reason==ESlip::Late&&!Late.Active());
     auto Exact=Timing;Exact.Age(Rule,Lead,true,false);
     LEGACY_ASSERT(Exact.Phase==EBeat::Open&&Near(Exact.Left,Span));
     Exact.Age(Rule,.30,true,true);
     LEGACY_ASSERT(Exact.Loading&&Near(Exact.Left,Span));
     int Ticks=0;
     while(Timing.Phase==EBeat::Lead&&Ticks<3*FPS){Timing.Age(Rule,Dt,true,false);++Ticks;}
     LEGACY_ASSERT(Timing.Phase==EBeat::Open&&Timing.Released&&
        Ticks*Dt+1.e-6>=Lead&&Ticks*Dt<Lead+Dt+.000001);
     auto Wrong=Timing;
     Wrong.Launch(Rule,8,!Aim,Step*Step-1.);
     LEGACY_ASSERT(Wrong.Reason==(Wind?ESlip::Move:Rain?ESlip::Hip:ESlip::Sight));
     if(Wind){
      Wrong=Timing;Wrong.Launch(Rule,8,false,Nan);LEGACY_ASSERT(Wrong.Reason==ESlip::Move);
     }
     Timing.Launch(Rule,7,Aim,Step*Step);
     LEGACY_ASSERT(!Timing.Ticket);
     Timing.Launch(Rule,9,Aim,Step*Step);
     LEGACY_ASSERT(Timing.Accepts(10)&&!Timing.Accepts(9)&&!Timing.Accepts(11));
     auto Miss=Timing;
     Miss.Age(Rule,3.,true,false);
     LEGACY_ASSERT(Miss.Reason==ESlip::Miss&&!Miss.Hit(Rule,10,true));
     if(Aim){
      auto Other=Timing;
      LEGACY_ASSERT(!Other.Hit(Rule,10,false)&&Other.Reason==ESlip::Mark);
     }
     Timing.Launch(Rule,10,Aim,Step*Step);
     Timing.Age(Rule,Span+.10,false,false);
     LEGACY_ASSERT(!Timing.Hit(Rule,9,true)&&!Timing.Hit(Rule,11,true)&&Timing.Hit(Rule,10,Aim));
     LEGACY_ASSERT(!Timing.Hit(Rule,10,true)&&Timing.Phase==EBeat::Impact);
     auto Blocked=Timing;Blocked.Fail(ESlip::Cover);
     LEGACY_ASSERT(!Blocked.Complete(Rule)&&!Blocked.Steady);
     LEGACY_ASSERT(Timing.Complete(Rule)&&!Timing.Complete(Rule)&&Timing.Phase==EBeat::Won);
     LEGACY_ASSERT(Near(Timing.Steady,Wind?SettleTime:0.f)&&Timing.Feedback>0);
     Timing.Age(Rule,1.5,false,false);
     LEGACY_ASSERT(!Timing.Steady&&!Timing.Feedback&&!Timing.Active());
     ++T.Windows;
     FClock C;C.Bind(Rule,0,true);
     FContact Hit{1,false,true,true,0,0};
     LEGACY_ASSERT(C.Charge()&&!C.Armed()&&!C.Open()&&C.Recoil()==1&&C.Reload()==1);
     LEGACY_ASSERT(C.Hit({},0)==EEvent::None&&C.Hit(Hit,0)==EEvent::None);
     LEGACY_ASSERT(C.Spell(-1,0)==EEvent::None&&C.Spell(8,0)==EEvent::None);
     if(Rain&&!Rule.Alt()){
      LEGACY_ASSERT(C.Hit(Hit,1)==EEvent::None&&C.Spell(ElementId,3)==EEvent::Prime);
      LEGACY_ASSERT(C.Spell((ElementId+1)%8,3)==EEvent::None&&C.ElementId==ElementId);
     }else{
      LEGACY_ASSERT(C.Spell(ElementId,0)==EEvent::None&&C.Hit(Hit,3)==EEvent::Prime);
     }
     LEGACY_ASSERT(C.Armed()&&C.Fence==3&&Near(C.Left,Rule.Window()));
     Hit.Serial=3;Hit.Sight=true;
     LEGACY_ASSERT(C.Hit(Hit,3)==EEvent::None);
     Hit.Serial=2;
     LEGACY_ASSERT(C.Hit(Hit,3)==EEvent::None);
     Hit.Serial=4;
     C.Age(-1,4);C.Age(Nan,4);C.Age(Inf,4);
     LEGACY_ASSERT(Near(C.Left,Rule.Window())&&C.Wait==Rule.Delay());
     if(!Wind&&!Rain){
      Hit.Same=!Rule.Alt();Hit.Span2=40000;
      LEGACY_ASSERT(!C.Open()&&C.Hit(Hit,4)==EEvent::None);
      int Steps=0;
      while(!C.Open()&&Steps<FPS*2){C.Age(Dt,4);++Steps;}
      LEGACY_ASSERT(C.Open()&&Steps*Dt+1.e-6>=Rule.Delay()&&Steps*Dt<Rule.Delay()+Dt+.000001);
      Hit.Same=Rule.Alt();
      LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None);
      Hit.Same=!Rule.Alt();
      if(Rule.Alt()){
       for(double InvalidDistance2:{39999.,3240001.,Nan}){
        Hit.Span2=InvalidDistance2;LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None);
       }
       Hit.Span2=Model%2?40000.:3240000.;
      }
     }else if(Wind){
      Hit.Sight=false;
      LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None);
      Hit.Sight=true;
      if(Rule.Alt()){
       const double D=Rule.Beat().Travel;
       Hit.Moved2=D*D-1.;LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None);
       Hit.Moved2=Nan;LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None);
       Hit.Moved2=D*D;
      }
     }
     if(Rain&&Rule.Alt()){
      LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::None&&C.Spell(ElementId,4)==EEvent::Release);
     }else LEGACY_ASSERT(C.Hit(Hit,4)==EEvent::Release);
     LEGACY_ASSERT(C.Fence==4&&!C.Armed()&&!C.Charge()&&Near(C.Rest,Rule.Recovery()));
     if(Rain)LEGACY_ASSERT(C.ElementId==ElementId);
     if(Wind){
      LEGACY_ASSERT(Near(C.Recoil(),1.-Rule.KickCut()*.01));
      LEGACY_ASSERT(Near(C.Reload(),1.-Rule.LoadCut()*.01));
     }
     LEGACY_ASSERT(C.Reload()==1&&C.Hit(Hit,4)==EEvent::None&&C.Spell(ElementId,4)==EEvent::None);
     Hit.Serial=5;
     LEGACY_ASSERT(C.Hit(Hit,5)==EEvent::None);
     C.Age(.25,6);C.Bind(Rule,6,false);
     LEGACY_ASSERT(C.Recoil()==1&&!C.Braced&&Near(C.Rest,Rule.Recovery()-.25)&&!C.Armed());
     C.Age(C.Rest,9);Hit.Serial=9;
     LEGACY_ASSERT(C.Charge()&&!C.Rest&&C.Hit(Hit,9)==EEvent::None);
     LEGACY_ASSERT(C.Begin(10,Rain?ElementId:-1,false)==EEvent::Prime);
     C.Age(Rule.Window(),18);Hit.Serial=18;
     LEGACY_ASSERT(!C.Armed()&&C.Charge()&&C.Hit(Hit,18)==EEvent::None&&C.Pay(18)==EEvent::None);
    }
   }
  }
  for(int I=0;I<Styles;++I){
   LEGACY_ASSERT(StyleCount[I]==Expected[I]);
   LEGACY_ASSERT(NewCount[I]==TideStyles[I]);
  }
  for(int Occurrences:Bank)LEGACY_ASSERT(Occurrences==Arsenal::ModelCount);
  FClock Lost;
  Lost.Bind({2,8,0,30,.1f},0,true);
  LEGACY_ASSERT(Lost.Hit({1,false,false},1)==EEvent::None&&Lost.Hit({2,true,true},2)==EEvent::Prime);
  Lost.LoseActor(4);
  LEGACY_ASSERT(!Lost.Armed()&&Lost.Fence==4);
  Lost.Bind({6,20,0,30,.1f},0,true);
  LEGACY_ASSERT(Lost.Hit({1,false,false},1)==EEvent::Prime);
  Lost.LoseActor(4);LEGACY_ASSERT(Lost.Armed());
  for(int I=0;I<Schools;++I){
   const auto& Elem=Element(I);
   LEGACY_ASSERT(Elem.RGB!=0&&(Elem.Arc+Elem.Stun+Elem.Burn+Elem.Chill)>0&&Elem.Stun<.55f);
   for(int J=0;J<I;++J){
    const auto& Other=Element(J);
    LEGACY_ASSERT(Other.RGB!=Elem.RGB&&std::strcmp(Elem.Label,Other.Label));
    LEGACY_ASSERT(Elem.Arc!=Other.Arc||Elem.Stun!=Other.Stun||Elem.Burn!=Other.Burn||
                  Elem.Chill!=Other.Chill||Elem.Force!=Other.Force);
   }
  }
  FStick Tap;
  LEGACY_ASSERT(!Tap.Flick(0,-1,false)&&!Tap.Flick(0,0,false)&&Tap.Flick(0,-.9,false)==-2);
  LEGACY_ASSERT(!Tap.Flick(0,-.9,false)&&!Tap.Flick(0,0,true)&&!Tap.Flick(.8,0,false));
  LEGACY_ASSERT(!Tap.Flick(.1,-.1,false)&&Tap.Flick(.83,-.2,false)==1&&!Tap.Flick(.95,0,false));
  LEGACY_ASSERT(!Tap.Flick(0,0,false)&&!Tap.Flick(.85,.85,false));
  FBoard Desk;
  Desk.Show(-1,80,1,false);LEGACY_ASSERT(!Desk.Open());
  Desk.Show(0,1,3,false);LEGACY_ASSERT(!Desk.Open());
  Desk.Show(0,80,3,true);
  Desk.Step(1,0);LEGACY_ASSERT(Desk.Preview()==1&&!Desk.Stage()&&!Desk.Clear()&&Desk.Leave());
  for(int MK:{1,7,8,19,20,29,30,44,45,59,60,79,80})for(int Code=1;Code<=15;++Code)if(Valid(Code)){
   ++T.Routes;
   Desk.Show(7,MK,0,false);
   Desk.Look(0,Row(Code));Desk.Step(0,1);Desk.Step(!!(Code&4),0);
   Desk.Step(0,1);Desk.Step(!!(Code&8),0);
   LEGACY_ASSERT(Desk.Preview()==Code&&Desk.Base==0&&!Desk.Dirty()&&!Desk.Applicable());
   Desk.Look(0,(Row(Code)+1)%3);Desk.Step(-1,0);
   LEGACY_ASSERT(Desk.Preview()==Code&&Desk.Stage()==Allowed(Code,MK));
   if(!Allowed(Code,MK)){LEGACY_ASSERT(!Desk.Dirty()&&!Desk.Applicable()&&Desk.Leave());continue;}
   LEGACY_ASSERT(Desk.Dirty()&&Desk.Applicable()&&!Desk.Stage()&&!Desk.Leave()&&Desk.Ask&&!Desk.Applicable());
   Desk.Step(1,0);LEGACY_ASSERT(Desk.Preview()==Code&&!Desk.Clear()&&!Desk.Leave());
   Desk.Stay();LEGACY_ASSERT(Desk.Draft==Code&&Desk.Applicable()&&Desk.Clear()&&!Desk.Dirty()&&Desk.Leave());
   Desk.Show(10,MK,Code,false);
   LEGACY_ASSERT(Desk.Preview()==Code&&Desk.Draft==Code&&!Desk.Dirty()&&Desk.Clear()&&Desk.Applicable());
  }
  const FBox2 Buttons[]={Select,Blank,Apply,Exit,PathCard(0),PathCard(1),PathCard(2),
                         ChoiceCard(0,0),ChoiceCard(0,1),ChoiceCard(1,0),ChoiceCard(1,1)};
  for(const auto& A:Buttons){
   LEGACY_ASSERT(A.X>=30&&A.Y>=100&&A.X+A.W<=1250&&A.Y+A.H<=688&&A.Contains(A.X,A.Y));
   for(const auto& B:Buttons)if(&A!=&B)LEGACY_ASSERT(!Overlap(A,B));
  }
  LEGACY_ASSERT(!Overlap(Keep,Lose));
  for(int Code=1;Code<=15;++Code)if(Valid(Code)){
   for(int Model:{0,1,2,5,16,12}){
    for(int Frame=0;Frame<=96;++Frame){
     const bool Reduced=Frame==96;
     const auto U=Frame/96.;
     const int SchoolId=Frame%8;
     const FKit Rule{Code,80,Model,30,.1f};
     bool Ink=true;
     const int Sketched=Glyph::Preview(Rule,U,SchoolId,Reduced,[&](const Glyph::FStroke& S){Ink&=Art(S,true);});
     ++T.Frames;
     LEGACY_ASSERT(Ink&&Sketched>8&&Sketched<=Glyph::DeskLimit);
     T.Sketch=Max(T.Sketch,Sketched);
     for(bool Out:{false,true}){
      const int Count=Glyph::Draw({Code,SchoolId,80,U,Out,Frame>=35,Reduced},
         [&](const Glyph::FStroke& S){Ink&=Art(S,false);});
      LEGACY_ASSERT(Ink&&Count>=0&&Count<=Glyph::Limit&&(Out||Count>0));
      T.Peak=Max(T.Peak,Count);
      const int Dial=Glyph::DrawBeat({Code,SchoolId,80,U,Out,Frame>=35,Reduced},
         [&](const Glyph::FStroke& S){Ink&=Art(S,false);});
      LEGACY_ASSERT(Ink&&Dial>=36&&Dial<=Glyph::Limit);
      LEGACY_ASSERT(!Glyph::DrawBeat({Code,SchoolId,79,U,Out,Frame>=35,Reduced},
         [](const Glyph::FStroke&){}));
      ++T.Dials;
     }
    }
   }
  }
  LEGACY_ASSERT(T.Builds==12*Arsenal::ModelCount&&T.Clocks==6*T.Builds&&T.Routes==156&&T.Frames==6984);
  LEGACY_ASSERT(T.Windows==T.Clocks&&T.Dials==2*T.Frames);
  #undef LEGACY_ASSERT
  return true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGunLegacyLogic,"Flux.Guns.LegacyLogic",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FGunLegacyLogic::RunTest(const FString&)
{
 GunLegacy::Audit::FTrial T;
 if(!GunLegacy::Audit::Test(T)){
  AddError(FString::Printf(TEXT("Gun Legacy rule line %d after %d checks %s"),T.Line,T.Checks,ANSI_TO_TCHAR(T.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Gun Legacy %d builds, %d clocks, %d choices, %d frames, %d checks"),
  T.Builds,T.Clocks,T.Routes,T.Frames,T.Checks));
 AddInfo(FString::Printf(TEXT("Final beat %d timing trials and %d dial frames"),T.Windows,T.Dials));
 return true;
}
#endif
#endif
