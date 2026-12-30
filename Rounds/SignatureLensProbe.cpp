// cl /std:c++17 /EHsc /I Source\Flux Rounds\SignatureLensProbe.cpp
#include "SignatureLens.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
namespace SL=SignatureLens;
static int Checks=0;
static void Require(bool OK,int Line){++Checks;if(!OK){std::printf("FAIL line %d\n",Line);std::exit(1);}}
#define TEST(X) Require((X),__LINE__)
struct V {
 double X=0,Y=0,Z=0;
 V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
 V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
 V operator*(double K)const{return {X*K,Y*K,Z*K};}
 void operator+=(V B){*this=*this+B;}
 double operator|(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
 double SizeSquared()const{return *this|*this;}
};
struct Camera {
 double FieldOfView=94;
 V GetForwardVector()const{return {1,0,0};}
 V GetComponentLocation()const{return {0,0,0};}
};
struct Field {
 Camera* Eye;
 double Speed=0;
 V GetVelocity()const{return {Speed,0,0};}
};
int main(){
 Camera Eye;
 Field F{&Eye,0};
 for(double Angle:{25.,42.,54.,67.,79.,94.,112.}){
  Eye.FieldOfView=Angle;
  for(double Speed:{-1700.,-17.,0.,270.,1100.,3000.}){
   F.Speed=Speed;
   for(double Width:{.5,1.6,2.6,4.,5.}){
    for(double Duration:{.06,.14,.163,.278}){
     const double Front=SL::Front(Width,Angle,Speed,Duration);
     TEST(Front>=41.&&Front<=224.);
     for(double From:{-400.,-80.,0.,4.,Front,Front+.01,129.,340.,1001.}){
      for(double To:{-1040.,0.,1.,Front-.01,Front,137.,900.,2200.}){
       V A{From,-40.,-63.},B{To,149.,30.};
       const auto Range=SL::Clip(From,To,Front);
       const auto Reverse=SL::Clip(To,From,Front);
       TEST(Reverse.Visible()==Range.Visible());
       if(Range.Visible()){
        TEST(Range.First>=0.&&Range.Last<=1.);
        TEST(std::abs(1.-Reverse.Last-Range.First)<1e-10);
       }
       if(SL::Fit(F,A,B,Width,Duration)){
        TEST(A.X>=Front-1e-9&&B.X>=Front-1e-9);
        TEST((B-A).SizeSquared()>16.);
        TEST(std::isfinite(A.X)&&std::isfinite(B.X));
       }else TEST(!Range.Visible()||(B-A).SizeSquared()<=16.);
      }
     }
    }
   }
  }
 }
 for(int Width=0;Width<256;Width+=7)for(int Dist=0;Dist<500;Dist+=4){
  const float Narrow=SL::ClipSize(float(Width),float(Dist),44.f);
  const float Wide=SL::ClipSize(float(Width),float(Dist),94.f);
  TEST(Narrow<=Wide&&Wide<=Width&&Wide<=.721f*Dist&&Narrow>=0);
 }
 std::printf("SignatureLens PASS %d checks. Both ray directions, parallel planes, sprint, ADS, close effects.\n",Checks);
}
