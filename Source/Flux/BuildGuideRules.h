#pragma once

// Priorities only. Every point is spent by the profile's ordinary Learn and
// SpellLearn methods, using its real budgets, prerequisite graph and caps.
namespace BuildGuide
{
 struct FRoute { int Left,Right,Goal,Start; };
 constexpr FRoute Route(int Family,bool Boss){
  if(Family==0)return Boss?FRoute{5,7,1,1}:FRoute{2,0,2,1};
  if(Family==1)return Boss?FRoute{6,1,2,0}:FRoute{4,2,0,0};
  return Boss?FRoute{7,0,2,0}:FRoute{1,0,0,0};
 }
 constexpr int Goal(int Page,int Spec,int Family,bool Boss){
  if(Page==45)return Route(Family,Boss).Goal;
  if(Page==0){
   if(Spec==0)return Family==2?0:1;
   if(Spec==1)return Boss?2:1;
   return Boss?2:1;
  }
  if(Spec==0)return Boss?2:Family==1?1:Family==2?0:2;
  if(Spec==1)return Boss||Family==2?2:Family==1?0:1;
  return Boss?2:Family==1?1:0;
 }
 constexpr int SchoolGoal(int K,bool Boss){
  if(K==7)return 1; // Starburst preserves manual release.
  if(K==5)return 2; // Keep blade launches and sustain.
  if(K==0||K==1||K==2||K==4||K==6)return 0;
  return Boss?1:0;
 }
 template<class S> void FillPage(S& P,int Page,int Family,bool Boss){
  int Target=Goal(Page,P.Spec,Family,Boss);
  for(int Col=0;Col<3;++Col)if(P.Rank(Page+12+Col))Target=Col;
  const int Link=(Target+1)%3;
  const int Start=Page==45?Route(Family,Boss).Start:Target;
  // Prioritize the intended capstone and its two prerequisite columns. At a
  // locked tier, spend in an accessible earlier tier and reconsider the row.
  const int Plan[]={12+Target,Start,Target,Link,3+Target,3+Link,6+Target,6+Link,9+Target,
                    (Target+2)%3,9+Link,3+(Target+2)%3,6+(Target+2)%3,9+(Target+2)%3};
  for(int Step=0;Step<45&&P.Points(Page)>0;++Step){
   bool Added=false;
   for(int Pass=0;Pass<2&&!Added;++Pass){
    for(int Node:Plan){
     const int I=Page+Node;
     if(!Pass&&P.Rank(I))continue;
     if(P.Rank(I)<P.MaxRank(I)&&P.Learn(I)){Added=true;break;}
    }
   }
   if(!Added)break;
  }
 }
 template<class S> void FillSpell(S& P,int K,bool Boss){
  int Target=SchoolGoal(K,Boss);
  for(int I=0;I<3;++I)if(P.SpellRank(K,6+I))Target=I;
  const int Plan[]={6+Target,0,2,1,3+Target,3,4,5};
  for(int Step=0;Step<18&&P.SpellPoints(K)>0;++Step){
   bool Added=false;
   for(int Pass=0;Pass<2&&!Added;++Pass)for(int I:Plan){
    if(!Pass&&P.SpellRank(K,I))continue;
    if(P.SpellRank(K,I)<P.SpellMax(I)&&P.SpellLearn(K,I)){Added=true;break;}
   }
   if(!Added)break;
  }
 }
 template<class S> bool Allocate(S& P,bool Boss,bool Reroute){
  const int Family=P.ArtFamily(P.Equipped);
  if(P.JourneyId!=1||Family<0||Family>2||P.Spec<0||P.Spec>2)return false;
  const auto R=Route(Family,Boss);
  P.EquipSpell(0,R.Left);P.EquipSpell(1,R.Right);
  if(P.SpellSlot(0)!=R.Left||P.SpellSlot(1)!=R.Right)return false;
  if(Reroute)P.Respec(45);
  for(int Page:{0,15,45})FillPage(P,Page,Family,Boss);
  FillSpell(P,R.Left,Boss);FillSpell(P,R.Right,Boss);
  return true;
 }
 struct FGesture
 {
  bool Neutral=false,Centered=false;
  void Begin(){Neutral=false;Centered=false;}
  int Flick(float X){
   if(X>-.34f&&X<.34f)Centered=true;
   if(!Centered||!(X>.70f||X<-.70f))return 0;
   Centered=false;return X>0?1:-1;
  }
 };
}
