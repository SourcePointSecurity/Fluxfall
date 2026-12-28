#include "GyreRules.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Updraft;
int main(){
 int orders=0,prizes=0,walk=0,hops=0,clean=0,fake=0;
 std::array<int,4> k={0,1,2,3};
 do{
  for(int sector:{1,5,12,13,17,37,99,101,167,5000000,99999999})
  for(int extra=0;extra<16;++extra){
   int mask=0,alloy=0,mk=0,mana=0,sets=0;
   for(int i:k){
    FPrize pay=Offer(mask,i);
    assert(pay.Bit==(1<<i));
    mask|=pay.Bit;alloy+=pay.Alloy;mk+=pay.Mastery;mana+=pay.Mana;sets+=pay.Complete;
    ++prizes;
    for(int j=0;j<extra;++j){
     int again=Read(sector,sector,mask);
     assert(again==mask&&!Offer(again,i).Bit);
     assert(Read(sector+1,sector,mask)==0&&!Offer(-1,i).Bit&&!Offer(1000,i).Bit);
     assert(!Offer(mask,-1).Bit&&!Offer(mask,4).Bit&&!Offer(mask,9999).Bit);
     for(int n=0;n<4;++n)assert((Offer(again,n).Bit!=0)==((again&(1<<n))==0));
    }
   }
   assert(sets==1&&alloy==68&&mk==225&&mana==90&&mask==15);
   ++orders;
  }
 }while(std::next_permutation(k.begin(),k.end()));
 for(int x=-145;x<=145;++x)
 for(int y=-146;y<=146;++y)
 for(int z=0;z<227;z+=10){
  const bool hit=Touch(x,y,z+96.-166.,512.+z,true);
  assert(!Touch(x,y,z+96.-166.,512.+z,false));
  assert(hit==(x*x+y*y<=15625&&z>=38&&std::abs(z-70)<=52));
  ++walk;
 }
 for(int hz:{20,24,30,40,45,59,60,72,75,90,100,120,144,165,200,240}){
  const double t=1./hz;
  for(int sy=-398;sy<400;sy+=14)
  for(int sx=-240;sx<100;sx+=15)
  for(int ms:{600,710,840,948,1023,1118,1263,1500}){
   const int steps=(ms*hz+500)/1000;
   auto move=[&](int mode){
    FJump run;
    int hits=0;
    for(int a=0;a<=steps+3;++a){
     double u=std::min(double(a)/steps,1.);
     double x=sx+(984.-sx)*u;
     double y=sy*(1.-u);
     double z=512.+620.*u*(1.-u);
     bool ground=a==0||a>=steps;
     if(mode==1)z=512.;
     if(mode==2)ground=true;
     if(mode==3&&a>steps/2)x+=500.;
     if(mode==4&&a==steps/3)y+=1880.;
     if(mode==5&&a==steps/2)z=344.;
     if(run.Move(mode==6&&a==steps/2?.21:t,x,y,z,ground,a==0&&mode!=7,mode==8&&a==steps/2))++hits;
    }
    return hits;
   };
   ++hops;
   int n=move(0);assert(n<=1);clean+=n;
   for(int f=1;f<=8;++f){assert(move(f)==0);++fake;}
  }
 }
 printf("PASS %d orders, %d rewards, %d comparisons, %d valid of %d jumps, %d negative controls\n",orders,prizes,walk,clean,hops,fake);
 assert(clean==hops);
}