// Exhaust the entire state space independently of the menu and serializer.
#include <bit>
#include <cassert>
#include <iostream>
#include <vector>
#include "TalentRules.h"
using namespace FluxTalent;
static int Cost(int M){return std::popcount(unsigned(M));}
static bool Legal(int M,int P){
 if(M<0||M>=32768||Cost(M)>P)return false;
 int Caps=0;
 for(int C=0;C<3;C++){
  const int Side=C==0?2:C==1?5:2;
  const int Root=1<<C;
  if(M&(Root<<3))if(!(M&(Root+Side)))return false;
  if(M&(Root<<6))if(!(((M&Root)&&(M&(Side*8)))||((M&Side)&&(M&(Root*8)))))return false;
  if(M&(Root<<9))if(!(M&(Root<<3))||!(M&((Side+Root)*64)))return false;
  if(M&(Root<<12)){
   if(++Caps>1||Cost(M%4096)<7||!(M&(Root<<6))||!(M&(Root<<9)))return false;
  }
 }
 return true;
}
int main(){
 long long Checks=0,Total=0,Refunds=0,Full=0;
 int Ways[3]{};
 std::vector<int> Stock;
 for(int Bits=0;Bits<32768;Bits++){
  if(Legal(Bits,15))Stock.push_back(Bits);
  assert(Spent(Bits)==Cost(Bits));
  for(int P=0;P<=10;P++){
   const int R=Clean(Bits,P);
   assert(Legal(R,P)&&Clean(R,P)==R&&!(R&~Bits));
   assert((Bits==R)==Legal(Bits,P));
   ++Checks;
  }
 }
 for(int Lane=0;Lane<3;++Lane)for(int P=0;P<=10;P++){
  const int R=Recipe(Lane,P);
  assert(Cost(R)==P&&Legal(R,P)&&(P<8||Has(R,Lane+12)));
 }
 for(int B:Stock)if(Cost(B)<=10){
  ++Total;
  for(int C=0;C<3;C++)Ways[C]+=Has(B,C+12);
  for(int N=0;N<15;N++){
   assert(Shift(Shift(N,1,0),-1,0)==N&&Shift(Shift(N,0,-1),0,1)==N);
   const auto Q=Route(B,N,10);
   if(Has(B,N)){
    ++Refunds;
    assert(Q.Fits&&!(Q.Bits&Bit(N))&&!(Q.Bits&~B)&&Q.Removed>0);
    for(int Other:Stock)if(!(Other&Bit(N))&&!(Other&~B)){
     // Removing the seventh paid prerequisite also removes its final node.
     assert(!(Other&~Q.Bits));
    }
   }else{
    const int Keep=(N>=12?B%4096:B)|Bit(N);
    int Best=16;
    for(int Other:Stock)if((Other&Keep)==Keep&&Cost(Other)<Best)Best=Cost(Other);
    assert((Q.Bits&Keep)==Keep&&Legal(Q.Bits,Best)&&Cost(Q.Bits)==Best);
    assert(Q.Fits==(Best<=10));
    if(Best<=10&&Best>Cost(B))assert(!Route(B,N,Best-1).Fits);
   }
   if(Q.Fits){
    FPlan A;A.Start(2,479,B,10);
    assert(A.Set(Q.Bits)&&A.CanApply(2,479,B,10)&&!A.CanApply(2,478,B,10)&&
      !A.CanApply(3,479,B,10)&&!A.CanApply(2,479,B,9)&&!A.CanApply(2,479,Q.Bits,10));
    assert(A.Undo()&&A.Draft==B&&!A.Dirty()&&A.Undo()&&A.Draft==Q.Bits);
    ++Full;
   }
  }
 }
 assert(Ways[0]==92&&Ways[1]==108&&Ways[2]==92&&Total==995);
 for(int P=0;P<Pages;P++){
  assert(Budget(P,-1)==0&&Budget(P,1000000000)==10);
  for(int V=0;V<=1000;V++){
   if(Next(P,V)>=0)assert(Budget(P,V)<Budget(P,Next(P,V))&&Next(P,V)>V);
   assert(Budget(P,V)<=Budget(P,V+1));
  }
 }
 std::cout<<"PASS talents masks="<<Checks<<" eligible="<<Total<<" affordable="<<Full
  <<" refunds="<<Refunds<<" capstones="<<Ways[0]<<"/"<<Ways[1]<<"/"<<Ways[2]<<"\n";
}
