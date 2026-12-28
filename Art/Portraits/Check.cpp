#include "../../Source/Flux/PortraitMotion.h"
#include <cstdio>
#include <cassert>
#include <algorithm>
using namespace PortraitMotion;
int main(){
 FILE* out=nullptr;fopen_s(&out,"takes.txt","w");assert(out);
 int total=0;
 for(int i=0;i<Count;i++)for(int d=0;d<2;d++){
  FTake prev{};
  float turn=0;
  for(int f=0;f<=1440;f++){
   float t=f/120.f;
   FTake p=Sample(i,t,true,d);
   const auto off=Sample(i,t,false,d);
   assert(off.Tool.Pitch==0&&off.Head.Yaw==0&&off.Chest.Lift==0&&off.Key==0);
   assert(p.Chest.Lift<.90f&&std::abs(p.Head.Yaw)<21);
   if(f){
    assert(std::abs(p.Head.Yaw-prev.Head.Yaw)<.93f);
    assert(std::abs(std::remainder(p.Tool.Pitch-prev.Tool.Pitch,360.f))<4.65f);
   }
   turn=std::max(turn,std::abs(p.Head.Yaw));
   if(f%4==0){
    std::fprintf(out,"%d %d %f",i,d,t);
    for(const auto& a:{FAngles{},p.Chest,p.Head,p.Left,p.Right,p.Tool})
     std::fprintf(out," %.6f %.6f %.6f %.6f",a.Pitch,a.Yaw,a.Roll,a.Lift);
    std::fputs("\n",out);
   }
   total++;prev=p;
  }
  assert(turn>(d?1.6f:5.f));
 }
 fclose(out);std::printf("PASS 12 portraits, carousel + fitted, motion and reduced motion, %d poses\n",total);
}
