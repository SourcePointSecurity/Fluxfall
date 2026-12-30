#pragma once
#include "VocationRules.h"

namespace FluxRoutes
{
 namespace C=FluxClasses;
 using Code=C::Code;
 struct FChange
 {
  Code Next=0;
  int Forms=0,Lost=0,Gained=0,Touched=0,Closed=0;
 };
 constexpr FChange Diff(Code V,int Pins,Code N){
  FChange D;
  D.Next=N;D.Forms=C::CleanFocus(N,Pins);
  for(int I=0;I<C::AllNodes;++I){
   const int R=C::Trained(N,I)-C::Trained(V,I);
   if(R<0)D.Lost-=R;
   if(R>0)D.Gained+=R;
   if(R)++D.Touched;
   if(I<C::Cols&&C::Rank(V,I)>0&&!C::Rank(N,I))++D.Closed;
  }
  return D;
 }
 // Construct a short legal route to a specific skill without undoing any
 // other route. Another branch already at the first step costs less to join.
 constexpr Code Extend(Code V,int Node){
  if(Node<0||Node>=C::Nodes||!C::Legal(V,C::Budget))return V;
  const int Col=Node%C::Cols,End=Node/C::Cols;
  Code Next=V;
  int Second=(Col+1)%3,Third=(Col+2)%3;
  const auto Fit=[&](int I){return 2*(C::Rank(V,3+I)>0)+(C::Rank(V,I)>0);};
  if(Fit(Third)>Fit(Second)){int T=Third;Third=Second;Second=T;}
  if(End==5&&C::Apex(V)>=0)return V;
  for(int R=0;R<=End;++R){
   const int I=R*3+Col;
   if(R<End&&C::Rank(Next,I))continue;
   // Spend bridge prerequisites before filling early thresholds. A rank
   // taken here contributes to both the link and the point requirement.
   if(R>=2&&End>=4&&!C::Rank(Next,3+Second)){
    if(!C::Rank(Next,Second))Next=C::Learn(Next,Second,C::Budget);
    Next=C::Learn(Next,3+Second,C::Budget);
   }
   for(int Row=R-1;Row>=0&&C::Spent(Next,R)<C::Threshold[R];--Row){
    for(int Order=0;Order<3&&C::Spent(Next,R)<C::Threshold[R];++Order){
     const int S=3*Row+(Order==0?Col:Order==1?Second:Third);
     for(int J=0;J<2&&C::Spent(Next,R)<C::Threshold[R];++J)
      Next=C::Learn(Next,S,C::Budget);
    }
   }
   const Code Step=C::Learn(Next,I,C::Budget);
   if(Step==Next)return V;
   Next=Step;
  }
  return Next;
 }
}

