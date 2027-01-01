// Standalone source of native hand, link and technique transforms for Blender.
// Build using ArmatureProbe.cmd. No editor process or player state is required.
#include "ArmatureMotion.h"
#include "EdgeArtsBook.h"
#include "EdgeArtsProof.h"
#include "EdgeArtsMotion.h"
#include "EdgeTabs.h"
#include "VocationMastery.h"
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace
{
using namespace Armature;
using namespace EdgeArts;
unsigned long long Checks=0;
double WorstContact=0.,WorstStride=0.;
int Current=0;
void Verify(bool Fine,const char* What,int Row=0){
 ++Checks;
 if(!Fine){std::printf("FAIL %s, item %d at %d\n",What,Current,Row);std::exit(2);}
}
double Distance(FPoint A,FPoint B){
 const double X=A.X-B.X,Y=A.Y-B.Y,Z=A.Z-B.Z;
 return std::sqrt(X*X+Y*Y+Z*Z);
}
FPoint World(FMount A,FPoint B,double Size){
 const double C=std::cos(-A.Roll*Rad),S=std::sin(-A.Roll*Rad);
 const double E=std::cos(A.Pitch*Rad),G=std::sin(A.Pitch*Rad);
 const double K=std::cos(A.Yaw*Rad),L=std::sin(A.Yaw*Rad);
 const double Q=B.Y*C-B.Z*S,R=B.Y*S+B.Z*C;
 const double T=B.X*E-R*G;
 return {A.X+Size*(T*K-Q*L),A.Y+Size*(T*L+Q*K),A.Z+Size*(B.X*G+R*E)};
}
void Mechanics(){
 const auto D=Layout(Current);
 const int Kind=EdgeLaw::Family(Current);
 Verify(D.Links>0&&D.Links<=MaxLinks&&D.Tip>=31.&&D.Die>=5&&D.Die<=7,"layout");
 for(int Combo=0;Combo<3;++Combo)for(bool Heavy:{false,true})for(bool Contacted:{true,false})
 for(double M:{0.,.5,1.}){
  const double H=Contact(Heavy);
  auto A=Handle(Current,H,Combo,Heavy,M,Contacted);
  auto V=Drive(Current,H,Combo,Heavy,M,Contacted);
  const auto Tip=World(A,V.Tip,D.Scale);
  const double Error=std::hypot(Tip.Y,Tip.Z);
  WorstContact=std::max(WorstContact,Error);
  Verify(Error<.00001&&Tip.X>52.,"contact");
  Verify(Distance(V.Tip,{D.Tip,0.,0.})<.00001,"socket");
  FPoint Last{};
  for(int I=0;I<=240;++I){
   const double T=I/240.;
   A=Handle(Current,T,Combo,Heavy,M,Contacted);
   V=Drive(Current,T,Combo,Heavy,M,Contacted);
   const auto At=World(A,V.Tip,D.Scale);
   Verify(V.Count==D.Links&&At.X>6.&&std::isfinite(At.Y)&&std::isfinite(At.Z),"travel",I);
   if(I){
    const double Stride=Distance(Last,At);
    WorstStride=std::max(WorstStride,Stride);
    Verify(Stride<10.,"discontinuity",I);
   }
   if(I==0||I==240)Verify(At.Z<-.34*At.X,"holster",I);
   for(int K=0;K<V.Count;++K){
    const auto& L=V.Link[K];
    Verify(std::isfinite(L.X+L.Y+L.Z+L.Pitch+L.Yaw+L.Roll),"link",K);
    if(Kind==EdgeLaw::Flail&&K>0){
     const double Length=(D.Tip-D.Pole-D.Width)/(D.Links-1);
     Verify(Distance(V.Link[K-1].Forward(Length),{L.X,L.Y,L.Z})<.00001,"chain",K);
    }
    if(Kind==EdgeLaw::Claw&&K>2)
     Verify(Distance(V.Link[K-3].Forward(.49*(D.Tip-D.Pole)),{L.X,L.Y,L.Z})<.00001,"finger",K);
   }
   Last=At;
  }
 }
}
void Choices(){
 const int Family=EdgeLaw::Family(Current);
 const auto XP=EdgeLaw::Ranks[EdgeLaw::LastRank-1];
 for(int I=0;I<EdgeLaw::Nodes;++I){
  int Bits=0;
  for(int J=I-I%4;J<I;++J)for(int Rank=0;Rank<2;++Rank)Bits=EdgeLaw::Train(Bits,J,XP);
  for(int Rank=0;Rank<EdgeLaw::Cap(I);++Rank)Bits=EdgeLaw::Train(Bits,I,XP);
  Verify(EdgeLaw::Legal(Bits)&&EdgeLaw::Rank(Bits,I)==EdgeLaw::Cap(I),"node",I);
  auto Stats=EdgeLaw::Sheet(Current,1000,5,11,XP,Bits);
  Verify(Stats.Seconds>.17f&&Stats.Seconds<.95f&&Stats.Reach>150.f&&Stats.Power>0,"sheet",I);
 }
 for(int Code=0;Code<128;++Code){
  FStroke S{EUse::Technique,Current,Code,XP,true};
  Verify(S.Mode()==Family*2+(Code&1),"mode",Code);
  Verify(Echo(S.Mode())==bool(Code&1),"timed actions",Code);
  Verify(S.Length()>=.6&&S.Length()<=1.1&&S.Lockout()>=3.&&S.Lockout()<=7.,"pace",Code);
  FResult Result;
  for(int N=0;N<S.Cap();++N)Result.Record(true,true,N?414.:141.,N?1.:-1.);
  auto B=Benefits(S,Result);
  Verify(B.Heal<=.2&&B.Shield<=.16&&B.Spell<=2.&&B.Mana<=24.&&B.Prime<=.38&&B.Seconds<=6.,"payout",Code);
 }
}
void Travel(){
 for(int Id=0;Id<FluxClasses::Count;++Id){
  int Assignments=0;
  for(int I=0;I<EdgeLaw::Families;++I)Assignments+=int(FluxMastery::Edge(Id,I));
  Verify(Assignments==4,"affinity",Id);
 }
 for(int I=0;I<EdgeLaw::Families;++I){
  for(int J=0;J<EdgeTabs::Columns;++J){
   const int X=EdgeTabs::X+EdgeTabs::Pitch*J+EdgeTabs::Width/2,Y=EdgeTabs::Top+EdgeTabs::Height/2;
   auto Hit=[X,Y](int A,int B,int W,int H){return X>=A&&X<A+W&&Y>=B&&Y<B+H;};
   const int J0=EdgeTabs::Page(I)*EdgeTabs::Columns+J;
   Verify(EdgeTabs::Pick(I,0,0,Hit)==(J0<EdgeLaw::Families?J0:I),"pointer",J);
  }
  Verify(EdgeTabs::Jump(EdgeTabs::Jump(I,0,1),0,-1)==I,"page",I);
  Verify(EdgeTabs::Jump(EdgeTabs::Jump(I,1,0),-1,0)==I,"turn",I);
  if(!EdgeLaw::Mechanical(I))continue;
  int Matches=0;
  for(int J=0;J<FluxClasses::Count;++J)Matches+=int(FluxMastery::Edge(J,I));
  Verify(Matches==FluxClasses::Count/(I<EdgeLaw::Shunt?12:6),"class",I);
  const auto Path=Flight(I);
  Verify(Path.Lanes>=1&&Path.Lanes<=3&&Path.Targets<=6&&Path.Radius>0&&Path.Span()<1.1f,"travel",I);
  const int Steps=int(std::ceil(72.f*Path.Duration));
  for(const int Hz:{15,24,30,48,60,72,90,120,144,240})for(int J=0;J<Path.Lanes;++J){
   float Age=0.f;int Frame=0;
   for(int N=0;N<2*Hz&&Frame<Steps;++N){
    Age+=1.f/float(Hz);
    if(Age<Path.Delay)continue;
    const int End=std::min(Steps,int(Bound((Age-Path.Delay)/Path.Duration)*Steps+.00005));
    while(Frame<End){
     ++Frame;
     const auto A=Lane(I,J,(Frame-1.)/Steps),B=Lane(I,J,double(Frame)/Steps);
     Verify(Distance(A,B)<53.,"segment",I);
    }
   }
   Verify(Frame==Steps,"clock",I);
  }
 }
 Verify(Armature::Power(1.e7f,1000.f,true)==12.f&&Armature::Power(10.f,1000.f,false)==10.f,"encounter cap");
}
void Export(const char* Name){
 std::FILE* Out=nullptr;
 Verify(fopen_s(&Out,Name,"wb")==0&&Out,"open");
 constexpr int Frames=241,Rate=60,Width=9,Channels=MaxLinks+3;
 const unsigned Header[]={0x41524D45,EdgeLaw::Count-First,Frames,Rate,Channels,Width};
 Verify(std::fwrite(Header,sizeof(Header),1,Out)==1,"header");
 auto Row=[&](FMount T,double J=0.,double K=0.,double L=0.){
  const float W[]={float(T.X),float(T.Y),float(T.Z),float(T.Pitch),float(T.Yaw),float(T.Roll),float(J),float(K),float(L)};
  Verify(std::fwrite(W,sizeof(W),1,Out)==1,"motion");
 };
 for(int Id=First;Id<EdgeLaw::Count;++Id)for(int Frame=0;Frame<Frames;++Frame){
  const int Beat=Frame?(Frame-1)/60:0,Combo=std::min(Beat,2);
  const bool Heavy=Beat>=2,Impact=Beat!=1;
  const int Slot=Frame?(Frame-1)%60:0;
  const double H=Contact(Heavy);const int Mid=Heavy?34:25;
  const double T=!Frame?H:Slot<=Mid?H*Slot/Mid:H+(1.-H)*(Slot-Mid)/(59.-Mid);
  const double M=Frame?1.:0.;
  const auto Swing=Frame?Handle(Id,T,Combo,Heavy,M,Impact):FMount{};
  const auto Parts=Frame?Drive(Id,T,Combo,Heavy,M,Impact):Inspection(Id);
  Row(Swing);
  for(int J=0;J<MaxLinks;++J)Row(Parts.Link[J]);
  const auto G=Beat==3?Gesture(EdgeLaw::Family(Id)*2+(Id&1),false,T,H,M):FAccent{};
  Row({G.X,G.Y,G.Z,G.Pitch,G.Yaw,G.Roll});
  Row({Parts.Tip.X,Parts.Tip.Y,Parts.Tip.Z,Layout(Id).Scale,T,double(Combo)},Heavy,Impact,M);
 }
 Verify(std::fclose(Out)==0,"close");
}
}
int main(int Count,char** Args){
 for(Current=First;Current<EdgeLaw::Count;++Current){Mechanics();Choices();}
 Travel();
 EdgeArts::Audit::FTally T;
 auto Error=EdgeArts::Audit::Exercise(T);
 std::printf("Trials %d weapons, %d choices, %d active, %d codes, %d guards, %d angle, %d pose, %d locks.\n",
  T.Weapons,T.Choices,T.Active,T.Codes,T.Guarded,T.Angles,T.PosesChecked,T.Locks);
 if(Error)Verify(false,Error);
 if(Count==2)Export(Args[1]);
 std::printf("PASS %llu checks, contact drift %.8f cm, largest 1/240 swing step %.5f cm.\n",Checks,WorstContact,WorstStride);
 return 0;
}
