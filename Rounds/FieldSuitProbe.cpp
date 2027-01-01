#include "../Source/Flux/FieldSuitPose.h"
#include <cstdio>
#include <cmath>
#include <filesystem>

namespace
{
using namespace FieldSuitRig;
int Joints=0,FootLocks=0,Cycles=0,Hands=0;
double MaxError=0,MaxCycle=0;
bool Fingers(int Hero)
{
 for(int K=0;K<10;++K){
  const int Base=Finger(K);
  float Present[10]{};Present[K]=1.f;
  const int Palm=Hand(K),Other=(K/5)*5+(K+1)%5;
  float Blending[10]{};Blending[K]=Blending[Other]=.5f;
  for(int I=0;I<=240;++I){
   const auto Plain=Sample(Hero,I/30.,true,1.);
   const auto Raised=Sample(Hero,I/30.,true,1.,Present);
   const auto Between=Sample(Hero,I/30.,true,1.,Blending);
   // The whole wrist turns to present a band. The selected knuckle's
   // pivot belongs to that palm and stays fixed in its local frame.
   const auto A=Plain.Local(Base),B=Raised.Local(Base);
   if((B.Origin-A.Origin).Sq()>1.e-13)return false;
   const V Stone{0,1.9*(K<5?-1.:1.),-2.1};
   const auto Gap=(B.Apply(Stone)-A.Apply(Stone)).Sq();
   if(!std::isfinite(Gap)||Gap<.055||Gap>1.1)return false;
   const double LengthChange=Raised.Local(Base+1).Origin.Sq()-Plain.Local(Base+1).Origin.Sq();
   if(std::abs(LengthChange)>1.e-9)return false;
   if((Raised.World[Palm].Origin-Plain.World[Palm].Origin).Sq()<1.)return false;
   if((Raised.World[Palm].Apply(Z)-Between.World[Palm].Apply(Z)).Sq()>1.e-15)return false;
   for(int J=0;J<Count;++J){
    const bool SameArm=J>=Palm-2&&J<=Palm;
    const bool SameHand=J>=FirstFinger&&Hand((J-FirstFinger)/2)==Palm;
    if(SameArm||SameHand){
     const auto Here=Raised.Local(J),There=Plain.Local(J);
     if((Here.Origin-There.Origin).Sq()>1.e-13)return false;
     // Every finger reacts. Neighbors curl slightly as the selection extends.
     if(SameHand&&(Here.Apply(Z)-There.Apply(Z)).Sq()<1.e-5)return false;
     continue;
    }
    if((Raised.World[J].Apply(Z)-Plain.World[J].Apply(Z)).Sq()>1.e-15)return false;
   }
   ++Hands;
  }
 }
 return true;
}
bool Check(int Hero)
{
 const auto Start=Sample(Hero,0,true),Static=Sample(Hero,17.13,false);
 for(int I=0;I<=960;++I){
  const auto Pose=Sample(Hero,I/120.,true),Still=Sample(Hero,I/120.,false);
  for(int J=0;J<Count;++J){
   const auto Ref=Bone(J);
   const auto& Joint=Pose.World[J];
   if(Ref.Parent>=J||!std::isfinite(Joint.Facing.Sq())||!std::isfinite(Joint.Origin.Sq()))return false;
   if((Still.World[J].Origin-Static.World[J].Origin).Sq()>1.e-15||std::abs(Joint.Facing.Sq()-1.)>1.e-11)return false;
   const auto Local=Pose.Local(J);
   if(Ref.Parent>=0){
    const auto& Parent=Pose.World[Ref.Parent];
    if((Joint.Origin-Parent.Apply(Local.Origin)).Sq()>1.e-15)return false;
    const double Err=std::abs(std::sqrt(Local.Origin.Sq())-std::sqrt((Ref.Rest-Bone(Ref.Parent).Rest).Sq()));
    if(Err>MaxError)MaxError=Err;
    if(Err>1.e-8)return false;
   }
   if(J==FootL||J==FootR){
    if((Joint.Origin-Ref.Rest).Sq()>1.e-12||Joint.Facing.W!=1)return false;
    ++FootLocks;
   }
   if(I==960){
    const double Gap=std::sqrt((Joint.Origin-Start.World[J].Origin).Sq());
    if(Gap>MaxCycle)MaxCycle=Gap;
    if(Gap>1.e-8)return false;
    ++Cycles;
   }
   ++Joints;
  }
 }
 return true;
}
void Output(FILE* F)
{
 for(int J=0;J<Count;++J){
  const auto Node=Bone(J);
  std::fprintf(F,"parent %d %d %.9f %.9f %.9f\n",J,Node.Parent,Node.Rest.X,Node.Rest.Y,Node.Rest.Z);
 }
 for(int I=0;I<=240;++I){
  const auto Pose=Sample(0,I/30.,true);
  for(int J=0;J<Count;++J){
   const auto& A=Pose.World[J];
   const auto R=A.Facing.Imag;
   std::fprintf(F,"pose %d %d %.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",I+1,J,A.Origin.X,A.Origin.Y,A.Origin.Z,A.Facing.W,R.X,R.Y,R.Z);
  }
 }
}
}
int main()
{
 for(int H=0;H<60;++H)if(!Check(H)||!Fingers(H)){std::printf("FAIL pilot=%d joint=%d\n",H,Joints);return 1;}
 std::filesystem::create_directories("Saved/Release14");
 constexpr const char* Target="Saved/Release14/FieldSuitRig.txt";
#if defined(_MSC_VER)
 FILE* File=nullptr;
 if(fopen_s(&File,Target,"wb")||!File)return 2;
#else
 FILE* File=std::fopen(Target,"wb");
 if(!File)return 2;
#endif
 Output(File);std::fclose(File);
 std::printf("FieldSuit PASS joints=%d planted=%d seam=%d ring=%d length=%.12g cycle=%.12g\n",Joints,FootLocks,Cycles,Hands,MaxError,MaxCycle);
}

