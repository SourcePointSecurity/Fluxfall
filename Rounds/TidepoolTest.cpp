#include "TidepoolMotion.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 int bodies=0,checks=0,runs=0,events=0;
 double high=0,fast=0;
 for(int water=1;water<=3;water++)for(int district=350+4*(water-1);district<450;district+=10)
 for(int hz:{12,18,24,30,60,90,144,240}){
  ChannelLife::FMotion m;
  const int seat=(district*13+hz)%21;
  assert(!m.Update(0.,-1,false)&&!m.Disturb(seat));
  assert(m.Update(0.,seat,false)&&m.Seat==seat&&!m.Disturb(seat+1));
  assert(!m.Update(-1.,seat,false));
  int n=ChannelLife::Actors(water,false);
  ChannelLife::FPose old[3]{};
  for(int frame=0;frame<=hz*39;frame++){
   const double t=double(frame)/hz;
   const bool quiet=t>=23.&&t<28.;
   assert(m.Update(t,seat,quiet));
   if(frame%hz==0&&m.Disturb(seat))++events;
   assert(m.Alarm()>=0&&m.Alarm()<=1);
   for(int i=0;i<n;i++){
    auto r=m.At(water,district,i,quiet);
    const auto& p=r.Body;
    assert(std::abs(p.X)<730.&&std::abs(p.Y)<Breakshore::Bank(water,p.X,seat));
    assert(p.Z>=-77.&&p.Z<=106.);
    assert(r.Scale>=1.1&&r.Scale<=1.75);
    for(int j=0;j<4;j++){
     auto hinge=ChannelLife::Hinge(water,j);
     auto a=r.Part[j];
     assert(a.X==hinge.X&&a.Y==hinge.Y&&a.Z==hinge.Z);
     assert(std::abs(a.Yaw)<49.&&std::abs(a.Roll)<60.&&std::abs(a.Pitch)<32.);
     checks++;
    }
    if(frame>0&&t!=23.&&t!=28.){
      const auto& b=old[i].Body;
      const double speed=std::hypot(p.X-b.X,p.Y-b.Y,p.Z-b.Z)*hz;
      assert(speed<1330.);
      if(quiet)assert(speed==0.);
      fast=std::max(fast,speed);
    }
    old[i]=r;high=std::max(high,p.Z);
    bodies++;
   }
  }
  assert(m.Update(40.,seat+1,false)&&m.Alarm()==0.&&!m.Disturb(seat));
  ++runs;
 }
 std::printf("Tidepool PASS runs=%d bodies=%d joints=%d startled=%d max=%.2fcm speed=%.2fcm/s\n",runs,bodies,checks,events,high,fast);
}
