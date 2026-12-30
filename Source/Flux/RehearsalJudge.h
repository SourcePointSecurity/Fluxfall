#pragma once
#include <cmath>

// The Judge is a sequence of contacts with the three range plates and
// lateral crossings on the real deck. No RNG, global clock or profile state.
namespace Rehearsal::Judge
{
 constexpr int Courses=3,Count=5,MaxSteps=6;
 constexpr double StepCm=180.,QuickSeconds=3.;
 // Capitals require a fresh weapon release. Lowercase requires spell damage.
 // Arrows are measured from the position where the preceding hit landed.
 inline constexpr const char* Orders[Courses][Count]={
  {"C<L","L>R","RC>L","L<CR","CR<LC"},    // Broadside, gun relays
  {"c>R","R<CL","L>rC","C<R>L","l>R<C"}, // Squall, a spell every other cue
  {"C>R","R<C","L>C<R","RC>L<R","C>R<C"} // Undertow, return crossings
 };
 constexpr bool ValidCourse(int Course){return Course>=0&&Course<Courses;}
 constexpr bool Beat(int I){return I>=0&&I<Count;}
 constexpr bool Shift(char C){return C=='<'||C=='>';}
 constexpr bool Cast(char C){return C=='l'||C=='c'||C=='r';}
 constexpr int Plate(char C){
  return C=='L'||C=='l'?0:C=='C'||C=='c'?1:C=='R'||C=='r'?2:-1;
 }
 constexpr int Phase(int I){return I<2?0:I<4?1:2;}
 constexpr const char* Order(int Course,int I){return ValidCourse(Course)&&Beat(I)?Orders[Course][I]:"";}
 constexpr int Length(int Course,int I){
  const char* P=Order(Course,I);int N=0;while(P[N])++N;return N;
 }
 constexpr int Total(int Course){
  int N=0;for(int I=0;I<Count;++I)N+=Length(Course,I);return N;
 }
 constexpr int Way(char C,double Y){
  // Mirror the call near the edge, never require a step through the rail.
  if(!Shift(C))return 0;
  return Y>=360.?-1:Y<=-360.?1:C=='<'?-1:1;
 }
 constexpr bool Audit(){
  for(int K=0;K<Courses;++K)for(int I=0;I<Count;++I){
   const int N=Length(K,I);
   const auto P=Order(K,I);
   if(N<3||N>MaxSteps||Plate(P[0])<0||Plate(P[N-1])<0)return false;
   int Shifts=0,Spells=0;
   for(int J=0;J<N;++J){
    if(Shift(P[J])){
     if(!J||Plate(P[J-1])<0||Plate(P[J+1])<0)return false;
     ++Shifts;
    }else if(Plate(P[J])<0)return false;
    if(Cast(P[J]))++Spells;
   }
   if(!Shifts||Spells!=int(K==1&&I%2==0))return false;
  }
  return true;
 }
 static_assert(Audit(),"Tide Judge needs a readable opening, crossing and finish");

 struct FAttempt
 {
  int Course=0,Step[Count]={},Direction=0;
  int Hits=0,Spells=0,Crossings=0,Quick=0,Streak=0,Longest=0;
  int LateMove=0,LateSpell=0,LateShot=0;
  double OriginY=0;
  int Actions()const{return Hits+Spells+Crossings;}
  char Need(int I,int Offset=0)const{
   if(!Beat(I)||Offset<0||Offset>=MaxSteps)return 0;
   const int J=Step[I]+Offset;
   return J>=0&&J<Length(Course,I)?Order(Course,I)[J]:0;
  }
  int Next(int I)const{
   const char C=Need(I);
   if(C)return Plate(Shift(C)?Need(I,1):C);
   const int N=Length(Course,I);
   return N?Plate(Order(Course,I)[N-1]):-1;
  }
  double Distance(double Y)const{
   const double Travel=(Y-OriginY)*Direction;
   return Travel>=StepCm?0.:StepCm-Travel;
  }
  // A movement tick can never substitute for a plate hit, or vice versa.
  // At most one action advances on any event. The parent track owns deadlines.
  bool Advance(int I,int K,double Age,double Y,bool Direct,bool Spell,bool Walking){
   const char C=Need(I);
   if(!C||!std::isfinite(Y)||!std::isfinite(Age)||Age<0)return false;
   if(Shift(C)){
    if(!Walking||!Direction||Distance(Y)>0)return false;
    ++Crossings;
   }else{
    if(Walking||Plate(C)!=K)return false;
    if(Cast(C)){if(!Spell)return false;++Spells;}
    else{if(!Direct)return false;++Hits;}
   }
   ++Step[I];
   const char Following=Need(I);
   Direction=Way(Following,Y);
   if(Direction)OriginY=Y;
   if(Following)return false;
   if(Age<QuickSeconds)++Quick;
   ++Streak;if(Streak>Longest)Longest=Streak;
   return true;
  }
  void Miss(int I){
   const char C=Need(I);
   if(!C)return;
   if(Shift(C))++LateMove;
   else if(Cast(C))++LateSpell;
   else ++LateShot;
   Streak=0;Direction=0;
  }
  int Points(int Stops,double Lost)const{
   return Actions()*10+Stops*100+Quick*20+Longest*10+((Stops==Count&&Lost==0.)?50:0);
  }
  int Medal(int Stops,double Lost)const{
   return Stops==Count&&Lost==0.&&Quick>=3?4:Stops==Count?3:Stops==4?2:Stops==3?1:0;
  }
 };
 struct FRecord
 {
  int Attempts=0,Best=0,Medal=0;
  bool Submit(const FAttempt& Value,int Stops,double Lost){
   const int Award=Value.Medal(Stops,Lost),Score=Value.Points(Stops,Lost);
   const bool Better=!Attempts||Score>Best||Award>Medal;
   ++Attempts;
   if(Score>Best)Best=Score;
   if(Award>Medal)Medal=Award;
   return Better;
  }
 };
}
