#pragma once

// Derived from this build every time. Never remember a former weapon's points
// or call Learn just to predict whether it would succeed.
namespace FluxMentor
{
 struct Step {
  int Board=-1, Presses=0, Balance=0, Node=-1;
  bool Available()const{return Node>=0;}
 };

 template<class Profile>
 Step Inspect(const Profile& P,int Board,int School)
 {
  if(Board<0||Board>4)return {};
  const int Points=Board==4?P.SpellPoints(School):P.Points(Board*15);
  if(Points<=0)return {};
  for(int I=0;I<(Board==4?9:15);++I){
   const int N=Board*15+I;
   // Replacing an occupied doctrine is free and is not a new unlock.
   if(Board==2&&P.DoctrinePick(I/3))continue;
   if(Board==4?P.SpellRequirement(School,I).IsEmpty():P.Requirement(N).IsEmpty())
    return {Board,0,Points,N};
  }
  return {};
 }

 // L3/T follows all five pages. Entering the book always selects slot one.
 template<class Profile>
 Step Route(const Profile& P,int Current,bool IncludeBook=true)
 {
  if(Current<0||Current>=4)return {};
  for(int I=0;I<5;++I){
   const int B=(Current+I)%5;
   if(B==4&&!IncludeBook)continue;
   Step D=Inspect(P,B,B==4?P.SpellSlot(0):0);
   if(D.Available()){D.Presses=I;return D;}
  }
  return {};
 }
}
