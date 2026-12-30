#pragma once
// Portable model for a single profile's training plan. The stored identity is
// a board, its actual subject (never a menu row or loadout slot), and a goal.
#include "ArmorRules.h"
#include "BenchRules.h"
#include "CrewRules.h"
#include "EdgeArtsRules.h"
#include "FieldcraftCore.h"
#include "GunLegacyRules.h"
#include "LensRules.h"
#include "PetLaw.h"
#include "SpellEvolutionRules.h"
#include "SpellVerseRules.h"
#include "TalentRules.h"
#include "VocationMastery.h"
#include "WaymarkRules.h"

namespace FluxTraining
{
 // Save IDs. Never renumber or repurpose a released value.
 enum class EBoard:int {
  Empty=0,Calling=1,Core=2,Hero=3,Pet=4,Gun=5,School=6,Blade=7,Armor=8,Legacy=9,Verse=10,
  Evolution=11,BladeArt=12,Fieldcraft=13,Ascension=14,Doctrine=15,HeroFork=16,Specialty=17,
  HeroBoard=18,GunBoard=19,SchoolBoard=20,Gunsmith=21,PowerPath=22,Technique=23,End=24
 };
 enum class EPage:int { Start,Spend,Milestones };
 enum class ESubject:int { Empty,Calling,Spec,Hero,Pet,Gun,Spell,Blade,Armor,Craft };
 enum class EMeasure:int { Empty,ClassXP,Level,Shards,Bond,GunMK,SpellMK,BladeXP,ArmorRank,Lessons };
 constexpr int Pages=3,Visible=6;
 constexpr int Boards=int(EBoard::End)-1;
 // A second spell slot contributes four pages. Every reload branch gets
 // its own page. One pin can belong to a subject outside the current kit.
 constexpr int KitRows=Boards+4+FluxFieldcraft::Schools-1,MaxRows=KitRows+1;
 constexpr int Limit(int Value,int Low,int High){return Value<Low?Low:Value>High?High:Value;}
 constexpr int Floor(int Value){return Value>0?Value:0;}
 constexpr int Cycle(int Value,int Count){return Count>0?(Value%Count+Count)%Count:0;}
 constexpr bool Known(EBoard B){return B>EBoard::Empty&&B<EBoard::End;}
 constexpr ESubject Owner(EBoard B){
  switch(B){
   case EBoard::Calling:return ESubject::Calling;
   case EBoard::Core:case EBoard::Specialty:case EBoard::Ascension:case EBoard::Doctrine:
   case EBoard::Technique:return ESubject::Spec;
   case EBoard::Hero:case EBoard::HeroBoard:case EBoard::HeroFork:case EBoard::PowerPath:return ESubject::Hero;
   case EBoard::Pet:return ESubject::Pet;
   case EBoard::Gun:case EBoard::GunBoard:case EBoard::Legacy:case EBoard::Gunsmith:return ESubject::Gun;
   case EBoard::School:case EBoard::SchoolBoard:case EBoard::Verse:case EBoard::Evolution:return ESubject::Spell;
   case EBoard::Blade:case EBoard::BladeArt:return ESubject::Blade;
   case EBoard::Armor:return ESubject::Armor;
   case EBoard::Fieldcraft:return ESubject::Craft;
   default:return ESubject::Empty;
  }
 }
 constexpr EMeasure Measure(EBoard B){
  if(B==EBoard::PowerPath)return EMeasure::Level;
  switch(Owner(B)){
   case ESubject::Calling:return EMeasure::ClassXP;
   case ESubject::Spec:return EMeasure::Level;
   case ESubject::Hero:return EMeasure::Shards;
   case ESubject::Pet:return EMeasure::Bond;
   case ESubject::Gun:return EMeasure::GunMK;
   case ESubject::Spell:return EMeasure::SpellMK;
   case ESubject::Blade:return EMeasure::BladeXP;
   case ESubject::Armor:return EMeasure::ArmorRank;
   case ESubject::Craft:return EMeasure::Lessons;
   default:return EMeasure::Empty;
  }
 }
 constexpr bool SubjectOK(EBoard B,int Id,int GunCount){
  if(Id<0)return false;
  switch(Owner(B)){
   case ESubject::Calling:return FluxClasses::Valid(Id);
   case ESubject::Spec:return Id<FluxClasses::Bases;
   case ESubject::Hero:return Crew::Valid(Id);
   case ESubject::Pet:return FieldPet::Valid(Id);
   case ESubject::Gun:return Id<GunCount;
   case ESubject::Spell:return SpellEvo::Valid(Id);
   case ESubject::Blade:return Id<EdgeLaw::Families;
   case ESubject::Armor:return UndertowPlate::Valid(Id);
   case ESubject::Craft:return FluxFieldcraft::School(Id);
   default:return false;
  }
 }
 constexpr int Talent(EBoard B){
  return B==EBoard::Specialty?FluxTalent::Specialization:B==EBoard::HeroBoard?FluxTalent::Operator:
     B==EBoard::GunBoard?FluxTalent::Weapon:B==EBoard::SchoolBoard?FluxTalent::Spell:
     B==EBoard::Armor?FluxTalent::Plate:-1;
 }
 // These use native tables in Progress.cpp, SpellProgress.cpp and PathRules.h.
 // The native parity test compares every change of allowance.
 constexpr int ArtMK[]={2,3,4,5,6,7,8,9,10,11,12,13,20,30,40};
 constexpr int Powers[]={2,8,18};
 constexpr int CoreCap=24,SchoolCap=12,AscCap=18,DoctrineCap=5;
 constexpr int Next(EBoard B,int Rank,int Quality=0){
  if(!Known(B)||Rank<0||Rank>=1000)return 0;
  if(Talent(B)>=0)return Floor(FluxTalent::Next(Talent(B),Rank));
  switch(B){
   case EBoard::Calling:
    for(int M=Rank+1;M<=FluxMastery::MaxRank;++M)
     if(FluxMastery::Bonus(M)>FluxMastery::Bonus(Rank)||
        FluxClasses::EchoPoints(M)>FluxClasses::EchoPoints(Rank))return M;
    return 0;
   case EBoard::Core:return Rank<CoreCap?Rank+1:0;
   case EBoard::Hero:return Crew::Budget(Rank+1)>Crew::Budget(Rank)?Rank+1:0;
   case EBoard::Pet:return Rank<FieldPet::MaxBond?Rank+1:0;
   case EBoard::Gun:for(int G:ArtMK)if(G>Rank)return G;return 0;
   case EBoard::School:return Rank<SchoolCap?Rank+1:0;
   case EBoard::Blade:return Rank<EdgeLaw::LastRank?Rank+1:0;
   case EBoard::BladeArt:for(int G:EdgeArts::Opens)if(G>Rank)return G;return 0;
   case EBoard::Evolution:return SpellEvo::Next(Rank);
   case EBoard::Verse:return FluxVerses::Next(Rank);
   case EBoard::Legacy:return GunLegacy::Next(Rank);
   case EBoard::Gunsmith:return BenchRules::NextMark(Rank,Quality);
   case EBoard::Fieldcraft:return Rank<FluxFieldcraft::Cap?FluxFieldcraft::Next(Rank):0;
   case EBoard::Ascension:for(int I=1;I<=AscCap;++I)if(23+2*I>Rank)return 23+2*I;return 0;
   case EBoard::Doctrine:for(int I=0;I<DoctrineCap;++I)if(10+20*I>Rank)return 10+20*I;return 0;
   case EBoard::HeroFork:for(int I=0;I<Crew::Rows;++I)if(Crew::Requires(I)>Rank)return Crew::Requires(I);return 0;
   case EBoard::PowerPath:for(int G:Powers)if(G>Rank)return G;return 0;
   case EBoard::Technique:for(int G:Lens::Thresholds)if(G>Rank)return G;return 0;
   default:return 0;
  }
 }
 struct FGoal {
  EBoard Board=EBoard::Empty;
  int Id=0,Target=0;
  constexpr bool Same(FGoal B)const{return B.Board==Board&&B.Id==Id;}
  constexpr bool Exact(FGoal B)const{return Same(B)&&Target==B.Target;}
  constexpr bool Valid(int GunCount)const{
   if(!SubjectOK(Board,Id,GunCount)||Target<=0||Target>1000)return false;
   // Level 1 / MK 1 / bond 1 / blade rank 1 are defaults, never future awards.
   if(Target==1&&Measure(Board)!=EMeasure::Shards&&Board!=EBoard::Armor)return false;
   return Next(Board,Target-1)==Target;
  }
 };
 // Rank is the label on the matching board. XP is cumulative except for
 // operator levels, which reset on promotion. Plate XP means recovered pieces.
 struct FReading {
  int Rank=0,XP=0,Free=0,Level=1,LevelXP=0,Quality=0;
  bool Active=true,Loan=false;
 };
 constexpr int OperatorCost(int Rank,int XP,int Goal){
  if(Rank<1||Rank>=Goal||Goal>1000)return 0;
  int Total=0;
  for(int L=Rank;L<Goal;++L)Total+=FluxWaymark::Cost(L);
  return Total-Limit(XP,0,FluxWaymark::Cost(Rank));
 }
 constexpr int Threshold(EMeasure Unit,int Rank){
  if(Rank<1||Rank>1000)return 0;
  switch(Unit){
   case EMeasure::ClassXP:return FluxMastery::Target(Rank);
   case EMeasure::Level:return OperatorCost(1,0,Rank);
   case EMeasure::Shards:case EMeasure::Lessons:return Rank;
   case EMeasure::Bond:return FieldPet::Threshold(Rank);
   case EMeasure::GunMK:return GunLegacy::FloorXP(Rank);
   case EMeasure::SpellMK:return 10*(Rank-1)*(Rank+2);
   case EMeasure::BladeXP:return Rank<=EdgeLaw::LastRank?EdgeLaw::Ranks[Rank-1]:0;
   case EMeasure::ArmorRank:return Rank<=UndertowPlate::Cap?UndertowPlate::Need[Rank]:0;
   default:return 0;
  }
 }
 struct FMeter {
  FGoal Key;
  int Have=0,Need=0,Gate=0,LevelGap=0;
  bool Tracked=false;
  constexpr int Gap()const{return Need-Have;}
  constexpr bool Complete()const{return Key.Target>0&&Gap()==0&&LevelGap==0;}
  constexpr bool Ready()const{return Tracked&&Complete();}
  constexpr int Permille()const{
   return !Need?0:LevelGap>0&&Have>=Need?999:1000*Have/Need;
  }
 };
 constexpr FMeter Progress(EBoard B,int Id,FReading Info,FGoal Pin={}){
  const EMeasure Unit=Measure(B);
  FMeter Out;
  Out.Key={B,Id,Info.Loan?0:Next(B,Info.Rank,Info.Quality)};
  // Once operator levels already buy the entire class tree, only echo
  // points remain. Avoid promising an extra point at a bonus-only rank.
  if(B==EBoard::Calling&&!Info.Loan&&FluxMastery::Budget(Info.Level,Info.Rank)>=FluxClasses::Budget){
   while(Out.Key.Target&&FluxClasses::EchoPoints(Out.Key.Target)==FluxClasses::EchoPoints(Info.Rank))
    Out.Key.Target=Next(B,Out.Key.Target);
  }
  Out.Tracked=Pin.Target>0&&Out.Key.Same(Pin)&&Pin.Valid(2147483647);
  if(Out.Tracked)Out.Key.Target=Pin.Target;
  const int Goal=Out.Key.Target;
  if(!Goal)return Out;
  Out.Need=Threshold(Unit,Goal);
  if(Unit==EMeasure::Level)Out.Have=Out.Need-OperatorCost(Info.Rank,Info.XP,Goal);
  else if(Unit==EMeasure::Shards||Unit==EMeasure::Lessons)Out.Have=Limit(Info.Rank,0,Goal);
  else Out.Have=Limit(Info.XP,0,Out.Need);
  if(Unit==EMeasure::ArmorRank&&Goal<=UndertowPlate::Cap){
   Out.Gate=UndertowPlate::Gate[Goal];
   Out.LevelGap=OperatorCost(Info.Level,Info.LevelXP,Out.Gate);
  }
  return Out;
 }
 // Start is a short guided route. Spend only contains points or choices usable
 // today. Milestones always includes every active board and any off-kit pin.
 constexpr int StartStep(EBoard B){
  switch(B){
   case EBoard::Calling:return 0;
   case EBoard::Core:return 1;
   case EBoard::GunBoard:return 2;
   case EBoard::School:return 3;
   case EBoard::Blade:return 4;
   case EBoard::Pet:return 5;
   case EBoard::Hero:return 6;
   case EBoard::Armor:return 7;
   case EBoard::Gun:return 8;
   default:return -1;
  }
 }
 struct FRow {
  FReading Reading;
  FMeter Bar;
  constexpr EBoard Board()const{return Bar.Key.Board;}
  constexpr bool Spendable()const{return Reading.Active&&Reading.Free>0;}
  constexpr bool Shows(EPage Page)const{
   if(Page==EPage::Spend)return Spendable();
   return Bar.Tracked||Page==EPage::Milestones||(Reading.Active&&StartStep(Board())>=0);
  }
  constexpr int Priority(EPage Page)const{
   if(Bar.Tracked)return -1;
   if(Page==EPage::Start)return StartStep(Board());
   if(Page==EPage::Spend)return 1000-Limit(Reading.Free,0,999);
   return !Bar.Key.Target?2000:1000-Bar.Permille();
  }
 };
 struct FOrder {
  int Items[MaxRows]{};
  int Count=0,At=0,Top=0;
  EPage Page=EPage::Start;
  constexpr int Row()const{return At>=0&&At<Count?Items[At]:-1;}
  constexpr void Pick(int Pos){
   At=Count?Limit(Pos,0,Count-1):0;
   if(Top>At)Top=At;
   if(At>=Top+Visible)Top=At+1-Visible;
   Top=Limit(Top,0,Floor(Count-Visible));
  }
  constexpr void Step(int Delta){
   if(Delta==1||Delta==-1)Pick(Cycle(At+Delta,Count));
   else if(Delta)Pick(At+Delta);
  }
  constexpr void Build(EPage Tab,const FRow* Data,int Size,int Stay=-1){
   Count=At=Top=0;Page=Tab;
   if(!Data)return;
   for(int I=0;I<Size&&I<MaxRows;++I)if(Data[I].Shows(Tab)){
    int J=Count++;
    while(J>0&&Data[I].Priority(Tab)<Data[Items[J-1]].Priority(Tab)){
     Items[J]=Items[J-1];--J;
    }
    Items[J]=I;
   }
   for(int K=0;K<Count;++K)if(Items[K]==Stay){Pick(K);return;}
  }
 };
 struct FGate {
  bool Pad=false,Keys=false,Stick=false;
  int Direction=0;
  float Repeat=0;
  constexpr void Arm(bool Blocked,bool PadHeld,bool KeyboardHeld,float X,float Y){
   if(Blocked){Pad=Stick=false;Direction=0;Repeat=0;}
   else{
    if(!PadHeld)Pad=true;
    if(Pad&&X<.26f&&X>-.26f&&Y<.26f&&Y>-.26f)Stick=true;
   }
   if(!KeyboardHeld)Keys=true;
  }
  constexpr int Read(float X,float Y,float Dt){
   if(!Stick||!Pad)return 0;
   const float AX=X<0?-X:X,AY=Y<0?-Y:Y;
   const int NextDir=AY>AX?(Y>.59f?-1:Y<-.59f?1:0):(X>.65f?Visible:X<-.65f?-Visible:0);
   Repeat-=Dt;
   if(!NextDir){Direction=0;return 0;}
   if(NextDir==Direction&&Repeat>0)return 0;
   Repeat=NextDir==Direction?.145f:.38f;
   Direction=NextDir;return NextDir;
  }
 };
 struct FRect {float X,Y,W,H;};
 constexpr FRect MapButton{245,651,190,46},SkillButton{366,580,235,42};
 constexpr FRect Tabs(int Index){return {48+399.f*Index,103,386,56};}
 constexpr FRect Line(int Index){return {48,205+65.f*Index,512,59};}
 constexpr FRect Jump{48,626,301,50},Mark{360,626,231,50},Locate{602,626,191,50},
                 Resume{804,626,217,50},Back{1032,626,200,50};
 constexpr FRect Earlier{444,165,54,36},Later{505,165,55,36};
 static_assert(EdgeLaw::LastRank>1&&SpellEvo::Schools==FluxVerses::Schools);
 static_assert(Lens::Specs==FluxClasses::Bases&&Next(EBoard::Technique,75)==150);
 static_assert(Next(EBoard::Calling,1)==3&&Next(EBoard::Calling,9)==10&&Next(EBoard::Calling,29)==30);
 static_assert(Next(EBoard::Ascension,24)==25&&Next(EBoard::Gunsmith,12)==18);
 static_assert(Threshold(EMeasure::SpellMK,24)==FluxVerses::XP(24));
}
