#include "RainfrontPlans.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <climits>
#include <set>
#include <string>

namespace
{
unsigned long long Checks=0;
void Require(bool OK,const char* Msg,int Line){
 if(!OK){std::fprintf(stderr,"Rainfront FAILED at %d %s\n",Line,Msg);std::exit(1);}
 ++Checks;
}
#define VERIFY(x) Require(!!(x),#x,__LINE__)
}
int main()
{
 using namespace Rainfront;
 std::set<std::string> Patterns,Titles;
 VERIFY(!Present(-1)&&!Present(191)&&!Present(350)&&Present(349));
 VERIFY(!Valid(INT_MIN)&&!Valid(INT_MAX)&&!Valid(158)&&Region(158)==-1&&Course(-1)==-1);
 VERIFY(Current(false,17,0)&&Current(true,22,22)&&!Current(true,22,21)&&!Current(true,0,0));
 for(int K=0;K<Extra;++K){
   const auto& M=Atlas[K];std::string All;
   VERIFY(Titles.emplace(M.Name).second);
   VERIFY(Region(K)<Belts&&Course(K)<Slots(Region(K)));
   VERIFY(Guild(First+K)>0&&Guild(First+K)<=4);
   int N[128]={};
   for(int Y=0;Y<9;++Y){
     std::string Line(M.Lots[Y]);VERIFY(Line.size()==9);
     for(int X=0;X<9;++X){
       const char C=Line[X];++N[int(C)];
       if(C=='F')VERIFY(X<8&&Line[X+1]=='f');
       if(C=='B')VERIFY(Y<8&&M.Lots[Y+1][X]=='b');
       if(C=='p')VERIFY(X>0&&Line[X-1]=='P');
       if(C=='P')VERIFY(X<8&&Line[X+1]=='p');
       if(C=='~')VERIFY((std::abs(X-4)==2&&std::abs(Y-4)<2)||(std::abs(Y-4)==2&&std::abs(X-4)<2));
     }
     All+=Line;
   }
   VERIFY(Patterns.insert(All).second);
   VERIFY(N['F']==1&&N['f']==1&&N['B']==1&&N['b']==1);
   VERIFY(N['P']==2&&N['p']==2&&N['S']==1&&N['@']==4&&N['~']==4&&N['M']==4);
   VERIFY(N['A']>=4&&N['H']+N['V']>=8&&N['Q']==1&&N['L']>=6&&All[40]=='S'&&All[41]=='>');
   for(int J=0;J<4;++J){
     int Marks=0,Old=-1;
     for(int T=0;T<120*36;++T){
       const auto Beat=Tide(K,J,double(T)/120.);
       VERIFY(Beat.Step>=Old&&Beat.Rise>=-.000001&&Beat.Rise<=1.000001&&Beat.Time>=0&&Beat.Time<=10.);
       if(Beat.Step!=Old){++Marks;Old=Beat.Step;}
       VERIFY(Beat.Crest==(Beat.Time<1.8));
     }
     VERIFY(Marks>=4&&Marks<=6);
   }
 }
 VERIFY(Inside(262144,158)&&!Inside(262144.1,158)&&!Inside(0,159)&&!Inside(0,-21));
 VERIFY(Tide(0,-1,80).Step==-1&&Tide(0,4,80).Step==-1&&Tide(-1,1,0).Step==-1);
 int Runs=0;
 for(int T=0;T<1024;++T){
   const uint32_t Seed=T<2?(T?0xffffffffu:0u):Whitecap::Mix(uint32_t(T)*0xbb671dd9u);
   for(int Deck=0;Deck<12;++Deck){
     int Old=0,New=0,Cover[Count]={},Zones[Belts]={};
     for(int At=0;At<Count;++At){
       const int Wave=Deck*Count+At+1;
       const uint32_t Key=Seed+uint32_t(Wave)*7919u;
       const int Id=Card(Key,Wave);
       VERIFY(Id>=0&&Id<Count);
       if(++Cover[Id]!=1)std::fprintf(stderr,"seed %u deck %d wave %d id %d\n",Seed,Deck,Wave,Id);
       VERIFY(Cover[Id]==1);
       if(Id<First){
         const int Prior=Deck*First+(++Old);
         VERIFY(Id==Causeway::Card(Seed+uint32_t(Prior)*7919u,Prior));
       }else{
         ++New;
         ++Zones[Region(Id-First)];
       }
       if(Wave<=2)VERIFY(Id==Causeway::Card(Key,Wave));
       if(Wave==3)VERIFY(Present(Id));
       ++Runs;
     }
     VERIFY(Old==First&&New==Extra);
     for(int Z=0;Z<Belts;++Z)VERIFY(Zones[Z]==Slots(Z));
   }
 }
 for(int I=0;I<1000;++I)VERIFY(Card(uint32_t(I),INT_MAX-I)>=0&&Card(uint32_t(I),INT_MAX-I)<Count);
 std::printf("RainfrontStudy PASS %d draws, %d maps, %zu new, %d regions, %llu checks\n",
  Runs,Count,Patterns.size(),Belts,Checks);
 return 0;
}
