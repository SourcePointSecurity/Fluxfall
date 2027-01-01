#include "PartnerRules.h"
#if WITH_DEV_AUTOMATION_TESTS || defined(FLUX_PARTNER_PROBE)
#include "PetTrainingChecks.h"
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace PartnerAudit
{
 namespace P=FieldPet;
 namespace A=FieldPet::Arts;
 namespace C=PartnerCombat;
 using S=P::EStat;
 struct FReport {
  int Checks=0,Line=0,Skills=0,Links=0,Paths=0,Frames=0,Trials=0;
  const char* Why="";
  bool Expect(bool OK,int Where,const char* Expression){
   ++Checks;
   if(!OK){Line=Where;Why=Expression;}
   return OK;
  }
 };
 static bool Close(float X,float Y){return std::abs(X-Y)<.00002f;}
 struct FRecords {
  int Values[P::Count+3]{},Size=0;
  int Num()const{return Size;}
  bool IsValidIndex(int I)const{return I>=0&&I<Size;}
  void SetNumZeroed(int N){for(int I=Size;I<N;++I)Values[I]=0;Size=N;}
  int& operator[](int I){return Values[I];}
  int operator[](int I)const{return Values[I];}
 };
 struct FProfile {
  int PetSlot=0,Wave=3,EliteRewardWave=0,JourneyId=0;
  FRecords PetXP,PetTrees,PetMedals;
  bool Locked=false;
  bool ReadOnly()const{return Locked;}
 };
 static P::FSignal Trigger(P::EWhen Condition,bool Pass)
 {
  P::FSignal R;
  R.Winding=R.Dodged=R.Hurt=R.Crowd=R.Aimed=R.Loaded=R.Spell=R.Warden=R.Plated=Pass;
  R.Enemy=R.Mana=R.Magazine=Pass?.15f:.93f;
  R.Distance=(Pass==(Condition==P::EWhen::Far))?16.f:4.f;
  R.HP=(Pass==(Condition==P::EWhen::Healthy))?.9f:.2f;
  return R;
 }
 // Build each row through legal purchases. Compare each marginal rank
 // against the previous release under the exact same attack conditions.
 static int Parents(int Index){
  const int Root=P::Branch(Index)*P::Rows,Step=Index%P::Rows;
  int Code=0;
  if(Step)Code=P::Upgrade(Code,12,Root);
  if(Step>=3){Code=P::Upgrade(Code,12,Root);Code=P::Upgrade(Code,12,Root+1);}
  if(Step==4){Code=P::Upgrade(Code,12,Root+1);Code=P::Upgrade(Code,12,Root+3);}
  return Code;
 }
 static bool Run(FReport& R)
 {
  #define PARTNER_TEST(Condition) if(!R.Expect(bool(Condition),__LINE__,#Condition))return false
  static_assert(P::Faro==1&&P::Gasket==2&&P::Nori==3&&P::Cirrus==4&&P::Tock==5);
  static_assert(P::Rime==6&&P::Brim==7&&P::Fin==8&&P::Mica==9&&P::Lux==10&&P::Nacre==11&&P::Silt==20&&P::Count==20);
  PARTNER_TEST(PetTraining::Checks::Verify()==0);
  PARTNER_TEST(!P::Valid(0)&&!P::Valid(-1)&&!P::Valid(P::Count+1));
  PARTNER_TEST(!P::RosterTab(0).W&&!P::RosterTab(P::Count+1).W);
  for(int Id=P::Alone;Id<=P::Count;++Id){
   FProfile Old;Old.PetSlot=Id;
   Old.PetXP.SetNumZeroed(5);Old.PetTrees.SetNumZeroed(5);Old.PetMedals.SetNumZeroed(5);
   for(int I=0;I<5;++I){
    Old.PetXP[I]=P::Threshold(I+4);
    Old.PetTrees[I]=PetLaurel::Plan(I+1,I%3,I+4);
    Old.PetMedals[I]=PetLaurel::Goals[I];
   }
   auto Next=Old;P::Repair(Next);PetLaurel::Repair(Next);
   PARTNER_TEST(Next.PetSlot==(Id<=P::Tock?Id:P::Alone));
   for(int N=1;N<=P::Count;++N){
    PARTNER_TEST(P::XP(Old,N)==P::XP(Next,N)&&P::Code(Old,N)==P::Code(Next,N));
    PARTNER_TEST(PetLaurel::Medals(Old,N)==PetLaurel::Medals(Next,N));
   }
   if(Id>P::Tock)PARTNER_TEST(P::Credit(Old,true).Gain==0&&!Old.PetSlot);
   auto Copy=Next;Copy.PetSlot=Id;P::Repair(Copy);
   PARTNER_TEST(Copy.PetSlot==Id);
   FProfile Highwater;Highwater.PetSlot=Id;
   Highwater.PetXP.SetNumZeroed(10);Highwater.PetTrees.SetNumZeroed(10);Highwater.PetMedals.SetNumZeroed(10);
   for(int I=0;I<10;++I){
    Highwater.PetXP[I]=P::Threshold(I+2);
    Highwater.PetTrees[I]=PetLaurel::Plan(I+1,(I+2)%3,I+2);
    Highwater.PetMedals[I]=I*10;
   }
   auto Restored=Highwater;
   P::Repair(Restored);PetLaurel::Repair(Restored);
   PARTNER_TEST(Restored.PetSlot==(Id<=P::Lux?Id:P::Alone));
   for(int I=1;I<=P::Count;++I){
    PARTNER_TEST(P::XP(Highwater,I)==P::XP(Restored,I)&&P::Code(Highwater,I)==P::Code(Restored,I));
    PARTNER_TEST(PetLaurel::Medals(Highwater,I)==PetLaurel::Medals(Restored,I));
   }
   if(!Id)continue;
   const auto Tab=P::RosterTab(Id);
   PARTNER_TEST(Tab.X>=46&&Tab.W>=110&&Tab.Y==(P::Shore(Id)?120:84)&&Tab.H==33&&Tab.X+Tab.W<=1236);
   for(int Other=1;Other<Id;++Other){
    const auto First=P::RosterTab(Other);
    PARTNER_TEST(First.X+First.W<Tab.X||First.Y+First.H<Tab.Y);
   }
   PARTNER_TEST(Tab.Y+Tab.H<168);
   PARTNER_TEST(P::Pick(P::Pick(Id,1),-1)==Id);
   PARTNER_TEST(P::Pick(P::Pick(Id,P::Count/2),P::Count/2)==Id);
   PARTNER_TEST(P::Card(Id).Name[0]&&P::Role(Id)[0]&&P::Reply(Id)[0]&&P::ReplyHelp(Id)[0]);
   PARTNER_TEST(A::Card(Id).Name[0]&&P::Call(Id).Range>=18.f);
   for(int Other=1;Other<Id;++Other){
    PARTNER_TEST(std::strcmp(P::Card(Id).Name,P::Card(Other).Name)!=0);
    PARTNER_TEST(std::strcmp(P::Card(Id).Signature,P::Card(Other).Signature)!=0);
    PARTNER_TEST(std::strcmp(A::Card(Id).Name,A::Card(Other).Name)!=0);
    PARTNER_TEST(std::strcmp(P::Reply(Id),P::Reply(Other))!=0);
   }
   if(P::Newcomer(Id)){
    PARTNER_TEST(P::ArriveCue(Id)==P::MechanicalCue(Id,0)&&P::AnswerCue(Id)==P::MechanicalCue(Id,1));
    PARTNER_TEST(A::Sound(Id)==P::MechanicalCue(Id,2)&&P::Match(Id).Effect[0]);
    for(int K=-1;K<=4;++K)
     PARTNER_TEST(P::MechanicalCue(Id,K)==((K<0||K>=4)?-1:P::Shore(Id)?2774+4*(Id-11)+K:1660+4*(Id-6)+K));
   }else PARTNER_TEST(P::ArriveCue(Id)==945+Id&&P::AnswerCue(Id)==950+Id&&A::Sound(Id)==1163+Id);
   FProfile Save;P::Repair(Save);Save.PetSlot=Id;
   for(int K=0;K<300;++K){
    const auto Receipt=P::Credit(Save,K%9==0);
    PARTNER_TEST(Receipt.Id==Id&&Receipt.After>=Receipt.Before);
    for(int J=1;J<=P::Count;++J)if(J!=Id)PARTNER_TEST(P::XP(Save,J)<=P::Threshold(4));
   }
   PARTNER_TEST(P::XP(Save,Id)==P::MaxXP&&PetLaurel::Award(Save,Id,1));
   Save.EliteRewardWave=Save.Wave;
   PARTNER_TEST(!PetLaurel::Award(Save,Id,1)&&PetLaurel::Medals(Save,Id)==1);
   Save.Locked=true;Save.Wave++;
   PARTNER_TEST(!PetLaurel::Award(Save,Id,1));
   for(int N=0;N<P::Nodes;++N){
    const auto& T=P::Talent(Id,N);
    PARTNER_TEST(T.Label[0]&&T.Value>0&&T.When<P::EWhen::Total&&T.Effect<S::Total);
    for(int J=0;J<N;++J)PARTNER_TEST(std::strcmp(T.Label,P::Talent(Id,J).Label)!=0);
    int Code=Parents(N);
    const auto On=Trigger(T.When,true),Off=Trigger(T.When,false);
    for(int Rank=1;Rank<=P::Cap(N);++Rank){
     const auto Prior=P::Prepare(Id,Code,On);
     Code=P::Upgrade(Code,12,N);
     PARTNER_TEST(P::Rank(Code,N)==Rank);
     const auto Learned=P::Prepare(Id,Code,On);
     PARTNER_TEST((Learned.Enabled&(1<<N))&&Close(Learned.Read(T.Effect)-Prior.Read(T.Effect),T.Value));
     if(T.When!=P::EWhen::Always)PARTNER_TEST(!(P::Prepare(Id,Code,Off).Enabled&(1<<N)));
     PARTNER_TEST(P::Rank(P::Refund(Code,12,N),N)==Rank-1);
    }
    PARTNER_TEST(P::Upgrade(Code,12,N)==Code);++R.Skills;
   }
   for(int Pair=0;Pair<P::Trees;++Pair){
    PARTNER_TEST(A::Card(Id).Gift[Pair][0]&&P::Card(Id).Branch[Pair][0]);
    for(int Rank=1;Rank<=P::MaxBond;++Rank){
     const auto Layout=PetLaurel::Plan(Id,Pair,Rank);
     PARTNER_TEST(P::Canon(Layout,Rank)==Layout&&P::Spent(Layout)==Rank);
     PARTNER_TEST(PetLaurel::Route(Layout)==(Rank==12?Pair:-1));++R.Paths;
     for(int School=-1;School<=8;++School){
      const auto Ready=P::Prepare(Id,Layout,Trigger(P::EWhen::Low,true));
      auto Strike=Ready;
      P::FSpellLink L;
      float Timer=5.f;
      PARTNER_TEST(L.Arm(Id,Timer,School)&&Timer<=.72f&&L.Live(Id));
      PARTNER_TEST(!L.Answer(P::Pick(Id,1),Strike)&&L.Answer(Id,Strike));
      PARTNER_TEST(!L.Live(Id)&&!L.Answer(Id,Strike)&&!L.Arm(Id,Timer,School));
      PARTNER_TEST(Strike.Hits()>=1&&Strike.Hits()<=4&&Strike.Period(Id)>=3.2f);
      if(P::Newcomer(Id)){
       const auto& Bonus=P::Match(Id);
       PARTNER_TEST(Close(Strike.Read(Bonus.Bonus)-Ready.Read(Bonus.Bonus),P::Suits(Id,School)?Bonus.Value:0.f));
       for(int Mask=0;Mask<8;++Mask){
        C::FState State{bool(Mask&1),bool(Mask&2),bool(Mask&4)};
        const auto Main=C::Assist(Id,Strike,State);
        const auto Echo=C::Assist(Id,Strike,State,true);
        PARTNER_TEST(!Echo.Drain&&!Echo.Blind&&!Echo.Chill&&!Echo.Stun&&!Echo.Pulses&&!Echo.Mark&&!Echo.Soak);
        PARTNER_TEST(State.Ordinary||(!Main.Stun&&!Main.Blind));
        if(Id==P::Rime)PARTNER_TEST(Main.Chill>=3.89f&&(!State.Ordinary||Main.Stun>=.65f));
        if(Id==P::Brim)PARTNER_TEST(Main.Pulses>=5&&Main.Pulses<=C::MaxPulses);
        if(Id==P::Fin)PARTNER_TEST(Main.Soak>=4.5f&&Main.Arc>0&&Main.Scale==(State.Wet?1.2f:1.f));
        if(Id==P::Mica)PARTNER_TEST(Main.Mark>=(State.Armor?.279f:.079f)&&Main.Time>=4.69f);
        if(Id==P::Lux)PARTNER_TEST(Main.Drain>=8&&(!State.Ordinary||Main.Blind>=1.54f));
        if(Id==P::Nacre)PARTNER_TEST(Strike.Read(S::Guard)>=12&&Strike.Read(S::Screen)>=2&&(!State.Ordinary||Main.Stun>=.4f));
        if(Id==P::Ora)PARTNER_TEST(Main.Soak>=4.5f&&Strike.Hits()>=3&&(!State.Ordinary||Main.Blind>=.8f));
        if(Id==P::Skip)PARTNER_TEST(Main.Chill>=2.65f&&Strike.Read(S::Rounds)>=26);
        if(Id==P::Rasp)PARTNER_TEST(Main.Drain>=6&&Main.Mark>=(State.Armor?.209f:.139f));
        if(Id==P::Chit)PARTNER_TEST(Strike.Hits()>=2&&Strike.Read(S::Screen)>=1&&(!State.Ordinary||Main.Stun>=1.29f));
        if(Id==P::Flit)PARTNER_TEST(Main.Mark>=.179f&&Main.Time>=3.19f&&Strike.Read(S::Evade)>=1.44f);
        if(Id==P::Pogo)PARTNER_TEST(Main.Mark>=(State.Armor?.259f:.059f)&&Strike.Read(S::Nova)>=.95f);
        if(Id==P::Coil)PARTNER_TEST(Main.Drain>=8&&Strike.Read(S::Mana)>=10&&(!State.Ordinary||Main.Blind>=1.049f));
        if(Id==P::Burr)PARTNER_TEST(Main.Pulses>=5&&Main.Pulses<=C::MaxPulses);
        if(Id==P::Silt)PARTNER_TEST(Main.Soak>=2.5f&&Main.Arc>0&&Strike.Hits()==4&&Main.Scale==(State.Wet?1.25f:1.f));
        const auto Splash=C::Assist(Id,Strike,State,false,true);
        PARTNER_TEST(!Splash.Drain&&!Splash.Mark&&!Splash.Pulses);
       }
      }
      L.Advance(9.99f);PARTNER_TEST(!L.Ready());
      L.Advance(.02f);PARTNER_TEST(L.Ready()&&L.Arm(Id,Timer,School));
      L.Advance(5.f);PARTNER_TEST(!L.Live(Id)&&!L.Answer(Id,Strike));
      ++R.Links;
     }
    }
   }
   for(int Mask=0;Mask<8;++Mask){
    int Code=0;
    for(int Branch=0;Branch<P::Trees;++Branch){
     const int Base=Branch*P::Rows;
     Code=P::Upgrade(P::Upgrade(Code,12,Base),12,Base);
     if(Mask&(1<<Branch))Code=P::Upgrade(Code,12,Base+1);
    }
    const A::FPlan Move{Id,Code};
    PARTNER_TEST(Move.Count()>0&&Move.Count()<=4&&Move.Life()>Move.Deadline(Move.Count()-1));
    for(int Beat=0;Beat<Move.Count();++Beat){
     const auto Protected=C::Art(Move,Beat,{false,true,true}),Normal=C::Art(Move,Beat,{true,false,false});
     PARTNER_TEST(!Protected.Stun&&!Protected.Blind);
     if(Id==P::Rime)PARTNER_TEST(Normal.Stun==.9f&&Normal.Chill>3&&Move.Count()==2+int(Move.Gift(1)));
     if(Id==P::Brim)PARTNER_TEST(Normal.Pulses==(Beat?0:Move.Gift(0)?5:3));
     if(Id==P::Fin)PARTNER_TEST(Protected.Scale>Normal.Scale&&Normal.Soak>0&&Normal.Arc>0);
     if(Id==P::Mica)PARTNER_TEST(Protected.Mark>Normal.Mark&&Move.Count()==2);
     if(Id==P::Lux)PARTNER_TEST(Normal.Blind>0.f&&Normal.Drain==(Move.Gift(0)?3.f:2.f));
    }
   }
  }
  for(int Hz:{20,24,30,60,90,120,144,240})for(int Count=-1;Count<=10;++Count){
   C::FEmbers E;E.Start(Count);E.Advance(-1.);E.Advance(std::numeric_limits<double>::quiet_NaN());
   PARTNER_TEST(!E.Age&&E.Take()==-1);
   int Used=0;
   for(int Frame=1;Frame<=5*Hz;++Frame){
    E.Advance(1./Hz);
    const int Beat=E.Take();
    if(Beat>=0){PARTNER_TEST(Beat==Used&&Frame/double(Hz)+1.e-6>=C::PulseGap*(Used+1));++Used;}
    PARTNER_TEST(E.Take()<0);++R.Frames;
   }
   PARTNER_TEST(!E.Active()&&Used==P::Clamp(Count,0,C::MaxPulses));++R.Trials;
  }
  C::FEmbers All;All.Start(9);All.Advance(10.);
  for(int I=0;I<9;++I)PARTNER_TEST(All.Take()==I);
  PARTNER_TEST(!All.Active()&&All.Take()<0);
  PARTNER_TEST(C::Along(0,0)==1&&C::Along(20,-1)==0&&C::Along(20,10)==.5&&C::Along(20,21)==1);
  PARTNER_TEST(Close(C::Heat(100,1000,false),3.2f)&&C::Heat(1.e7f,1000,true)<.64f);
  PARTNER_TEST(!C::Heat(-1,1000,false)&&!C::Heat(std::numeric_limits<float>::infinity(),1,true));
  PARTNER_TEST(R.Skills==P::Nodes*P::Count&&R.Links==P::Count*P::Trees*P::MaxBond*10);
  #undef PARTNER_TEST
  return true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPartnerRuntimeRules,"Flux.Pets.MechanicalRules",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPartnerRuntimeRules::RunTest(const FString&)
{
 PartnerAudit::FReport R;
 if(!PartnerAudit::Run(R)){
  AddError(FString::Printf(TEXT("Partner rules failed at %d after %d checks, %s"),R.Line,R.Checks,ANSI_TO_TCHAR(R.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Mechanical partners, %d skills, %d links, %d plans, %d frames, %d checks"),
  R.Skills,R.Links,R.Paths,R.Frames,R.Checks));
 return true;
}
#endif
#endif
