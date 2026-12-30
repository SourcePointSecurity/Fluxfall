// Compile as C++17. Uses only the game's portable rules.
#include "../Source/Flux/VocationRules.h"
#include <cstdio>
#include <cstdint>
#include <set>
#include <string>
int main(){
 namespace C=FluxClasses;
 if(!C::Routes())return 1;
 std::set<std::string> names,skills;
 for(const auto& r:C::Roster){
  names.insert(r.Name);skills.insert(r.Power);
  if(!r.Name||!r.Power||r.Cooldown<=r.Duration||r.Base<0||r.Base>=3)return 2;
 }
 if(names.size()!=C::Count||skills.size()!=C::Count)return 3;
 uint32_t random=105;
 auto next=[&](){random=random*1664525u+1013904223u;return random;};
 int checked=0,refunds=0,allocated=0;
 for(int level=0;level<=C::Budget;++level)for(int i=0;i<90;++i){
  C::Code v=C::Plan(i%3,level);
  for(int j=0;j<110;++j){
   const int n=int(next()%C::Nodes);
   C::Code w;
   if(next()%7<2){
    w=C::Refund(v,n,level);
    if(C::Spent(w)>C::Spent(v))return 4;
    for(int k=0;k<C::Nodes;++k)if(C::Rank(w,k)>C::Rank(v,k))return 5;
    refunds+=w!=v;
   }else{
    w=C::Learn(v,n,level);
    if(C::Spent(w)-C::Spent(v)>1)return 6;
    allocated+=w!=v;
   }
   if(!C::Legal(w,level)||C::Spent(w)>level)return 7;
   if(C::Rank(w,15)+C::Rank(w,16)+C::Rank(w,17)>1)return 8;
   const auto corrupt=(C::Code(next()&255)<<32)|next();
   auto clean=C::Trim(corrupt,level);
   if(!C::Legal(clean,level)||C::Spent(clean)>level)return 9;
   v=w;++checked;
  }
 }
 std::printf("PASS classes %d   edits %d purchases %d refunds %d budgets %d\n",int(C::Count),checked,allocated,refunds,C::Budget+1);
}
