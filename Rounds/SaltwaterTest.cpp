#include "Saltwater.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
using namespace Breakshore::Saltwater;
int main(){
 static_assert(CrownCount*Interval>Lifetime);
 int samples=0,arcs=0,rates=0;
 for(int frequency:{12,20,25,30,45,48,60,75,90,120,144,165,240,360,480}){
  FCadence c;
  double latest[CrownCount]{};
  std::fill_n(latest,CrownCount,-2.);
  int next=0,sounds=0,wades=0;
  double launch=-2.,pulse=-2.,sound=-2.,step=-2.;
  const auto invalid=std::numeric_limits<double>::quiet_NaN();
  for(double value:{-1.,invalid})assert(c.Accept(value)<0&&!c.Prime(value)&&!c.Hear(value)&&!c.Ford(value));
  for(int i=0;i<=frequency*780;i++){
   const double time=double(i)/frequency;
   if(c.Ford(time)){
    assert(time-step>=.094-1.e-8);step=time;++wades;
   }
   for(int j=0;j<12;j++){
    const int slot=c.Accept(time);
    if(slot>=0){
     assert(slot==next&&time-latest[slot]>Lifetime&&time-launch>=Interval-1.e-8);
     launch=latest[slot]=time;next=(next+1)%CrownCount;
     if(c.Hear(time)){assert(time-sound>=.165-1.e-8);++sounds;sound=time;}
    }
    if(c.Prime(time)){assert(time-pulse>=PrimeInterval-1.e-8);pulse=time;}
    ++samples;
   }
  }
  assert(c.Visible<9000&&c.Visible>4600&&c.Scans<2800&&c.Scans>2125);
  assert(wades>4600&&wades<8325&&sounds<=c.Visible);
  ++rates;
 }
 for(int channel=0;channel<12;channel++)for(double input:{-42.,.2,.35,.72,.98,1.,1.44,1.94,2.,3.,18.}){
  FSpray splash{12.,Strength(input),.71,channel};
  assert(!splash.Alive(11.99)&&splash.Alive(12.)&&!splash.Alive(12.+Lifetime));
  double prior[Segments]{};
  for(int frame=0;frame<=900;frame++){
   const double t=frame*.001;
   for(int i=0;i<Segments;i++){
    auto a=splash.Ring(t,i);
    assert(a.Radius>=prior[i]&&a.Radius<198.&&a.Z>=0.&&a.Z<50.&&a.Width>=0.&&a.Width<9.4);
    if(t>=Lifetime)assert(!a.Width&&!a.Z);
    for(int row=0;row<5;++row){
     const auto rim=splash.Lip(t,i,row);
     assert(rim.R>=1.&&rim.R<224.&&rim.H>=-7.01&&rim.H<72.);
     assert(rim.Froth>=0.&&rim.Froth<=1.);
     if(t>=.46||t==0.)assert(rim.Froth==0.&&rim.H==-7.);
     if(!i){
      const auto seam=splash.Lip(t,Segments,row);
      assert(rim.R==seam.R&&rim.H==seam.H&&rim.Froth==seam.Froth);
     }
     ++arcs;
    }
    prior[i]=a.Radius;++arcs;
   }
   for(int i=0;i<Drops;i++){
    auto a=splash.Drop(t,i);
    assert(a.Radius>=0&&a.Radius<205.&&a.Z>=0.&&a.Z<51.&&a.Width>=0.&&a.Width<4.4);
    if(t>=Lifetime)assert(!a.Width&&!a.Z);
    ++arcs;
   }
  }
 }
 assert(Reachable(-12.,0.)&&Reachable(185.,255.*255.)&&!Reachable(-12.01,0.)&&!Reachable(185.01,0.)&&!Reachable(0.,255.01*255.01));
 assert(Floor(-7.,1.)&&Floor(18.,.71)&&!Floor(18.02,1.)&&!Floor(0.,.7)&&!Floor(-7.01,1.));
 std::printf("Saltwater PASS rates=%d queries=%d arcs=%d pockets=%d\n",rates,samples,arcs,CrownCount);
}
