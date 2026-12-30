// No engine or gamepad needed. Sweep both motion modes and verify the
// inverse kinematics against the exported 18.5 cm forearm and thigh joints.
#include "CallingKinematics.h"
#include <iostream>
#include <limits>
#include <cmath>
#include <cstdlib>
namespace K=CallingKinematics;
static int Cases=0;
static void Check(bool Valid,const char* Name){
 ++Cases;
 if(!Valid){std::cerr<<"Summon pose failed "<<Name<<"\n";std::exit(1);}
}
int main(){
 for(int id=0;id<K::Variants;++id)for(int n=0;n<4096;++n){
  const float speed=float(n%37)/36.f;
  const float time=n*.01093f;
  const float shot=float(n%29)/28.f;
  const bool reduced=(n%2)==0;
  const auto f=K::Sample(id,time,n%180-90.f,speed,shot,reduced);
  Check(f.Size==K::Count(id)&&f.Socket>=0&&f.Socket<f.Size,"joint count");
  for(int j=0;j<f.Size;++j){
   const auto& p=f.Links[j];
   Check(p.Parent<j&&p.Parent>=-1&&std::isfinite(p.Pitch+p.Yaw+p.Roll+p.At.X+p.At.Y+p.At.Z),"acyclic and finite");
  }
  if(id==5||id==7){
   const auto& a=f.Links[2];
   const auto& b=f.Links[3];
   Check(a.Parent==0&&b.Parent==2&&f.Links[4].Parent==0&&f.Links[5].Parent==4,"wing bearing");
   Check(a.Roll==-f.Links[4].Roll&&b.Roll==-f.Links[5].Roll,"mirrored wing angles");
   Check(a.At.Y==-f.Links[4].At.Y&&b.At.Y==-f.Links[5].At.Y,"matched hinges");
   Check(f.Links[0].At.Z>38.f&&std::abs(a.Roll)<65.f&&std::abs(b.Roll)<34.f,"flight envelope");
   if(reduced){
    const auto still=K::Sample(id,time+3.5f,n%180-90.f,speed,shot,true);
    Check(a.Roll==still.Links[2].Roll&&f.Links[0].At.Z==still.Links[0].At.Z,"reduced motion");
   }
  }
  if(id==6){
   Check(f.Size==9&&f.Socket==5&&f.Links[0].At.Z>81.f,"marionette controller");
   for(int i=0;i<2;++i){
    const auto& cord=f.Links[i+3];
    const auto& hand=f.Links[i+5];
    Check(cord.Parent==0&&hand.Parent==i+3&&hand.At.Z==-36.f,"unbroken glove cord");
    Check(std::abs(hand.Pitch+cord.Pitch-K::Bound(n%180-90.f,-41.f,54.f))<.001f,"spell direction");
   }
  }
  if(id==4)for(int j=0;j<4;++j){
   const int i=5+3*j;
   const auto& a=f.Links[i];
   const auto& b=f.Links[i+1];
   const auto& c=f.Links[i+2];
   const float x=a.Pitch/K::Deg;
   const float y=(a.Pitch+b.Pitch)/K::Deg;
   const float foot=f.Links[0].At.Z+std::sin(x)*18.5f+std::sin(y)*18.5f;
   const float dir=(j==0||j==3)?1.f:-1.f;
   const float swing=std::cos(time*2.f*K::Pi*2.25f)*dir;
   const float want=5.f+6.1f*speed*(swing>0?swing:0.f)+(j<2?2.2f*shot*(reduced?.34f:1.f):0.f);
   Check(foot>4.999f&&foot<14.f&&std::abs(foot-want)<.001f,"paw height");
   Check(std::abs(a.Pitch+b.Pitch+c.Pitch)<.001f,"sole rotation");
   Check(a.Parent==0&&b.Parent==i&&c.Parent==i+1&&b.At.X==18.5f&&c.At.X==18.5f,"leg linkage");
  }
 }
 Check(!K::Sample(-1,0,0,0,0,false).Size&&!K::Sample(K::Variants,0,0,0,0,false).Size,"variant guard");
 Check(!K::Sample(0,std::numeric_limits<float>::quiet_NaN(),0,0,0,false).Size,"invalid clock");
 std::cout<<"Summon IK PASS checks="<<Cases<<" poses="<<(4096*K::Variants)<<"\n";
}

