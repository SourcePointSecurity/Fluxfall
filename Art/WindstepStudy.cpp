#include "WindstepRules.h"
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include <limits>

using namespace Windstep;

int main()
{
 int Edges=0,Plans=0,Taps=0,Fails=0,Ceilings=0;
 auto expect=[&](bool Pass,int Row){if(!Pass){if(Fails<3)std::printf("Failed row %d\n",Row);++Fails;}};
 #define CHECK(x) expect((x),__LINE__)
 for(double Hz:{20.,23.97,24.,29.97,30.,40.,48.,50.,59.94,60.,75.,90.,120.,144.,165.,240.})
 for(int Spec=0;Spec<3;++Spec)
 for(int Mode=0;Mode<=9;++Mode)
 {
  const int Stop=int(std::ceil(2*Hz));
  const double Dt=1./Hz;
  FInAir S;
  const auto Begin=S.Update(Spec,Dt,true,false,Mode!=3,true,true,false);
  CHECK(Begin==EEdge::None);
  int Kicks=0,Lands=0;
  for(int J=1;J<=Stop;++J)
  {
   const double T=J*Dt;
   const bool Press=J==int(std::round((Mode==8?1.57:.42)*Hz))||J==int(std::round((Mode==8?1.89:.67)*Hz));
   const bool Interrupt=J==int(std::round(.25*Hz));
   const auto Use=S.Update(Spec+(Mode==4&&Interrupt?1:0),Mode==9&&Interrupt?.51:Dt,
       J==Stop,J!=Stop,Press,T<.13||Mode==2||Press,Mode!=5||!Interrupt,Mode==6&&Interrupt);
   Kicks+=int(Use==EEdge::Push);
   Lands+=int(Use==EEdge::Land);
   CHECK(Kicks<=1&&Lands<=Kicks);
   if(Mode==7&&J==int(std::round(.58*Hz)))S.End();
   ++Edges;
  }
  const bool Success=Mode==0||Mode==1||Mode==7;
  CHECK(Kicks==int(Success)&&Lands==int(Success&&Mode!=7));
  CHECK(!S.Ready()&&S.Path==-1&&!S.Left&&!S.Used);
  Taps+=Kicks;
 }
 double Lo[3]={999.,999.,999.},Hi[3]={0.,0.,0.};
 for(int Spec=0;Spec<3;++Spec)
 for(double G:{588.,980.,1100.})
 for(int I=0;I<36;++I)
 for(double Power:{0.,.08,.25,.6,1.})
 for(double Speed:{0.,660.,1060.,1420.})
 for(int J=1;J<=85;++J)
 {
  const double A=I*.174532925199433;
  const double T=J*.012;
  const double V=G<800?530.:480.;
  const double Rise=(V-G*T*.5)*T;
  if(Rise<=0.)continue;
  const double X=std::cos(A)*Power,Y=std::sin(A)*Power;
  const auto F=Plan(Spec,Speed,0.,V-G*T,X,Y,Rise,G,264.);
  if(!F.Ok){CHECK(Spec==2&&V-G*T>F.Z);continue;}
  ++Plans;
  const double Peak=Rise+F.Z*F.Z/(2.*G);
  const double Horizontal=std::sqrt(F.X*F.X+F.Y*F.Y);
  CHECK(Peak<=(G<800.?306.1:221.1)&&Horizontal<=1420.1&&F.Z>0.);
  if(I==18&&Spec==0&&Power==1.)CHECK(F.X<=-910.);
  if(Spec==1)CHECK(Horizontal<363.);
  Lo[Spec]=Peak<Lo[Spec]?Peak:Lo[Spec];
  Hi[Spec]=Peak>Hi[Spec]?Peak:Hi[Spec];
  for(double Cap:{0.,6.,13.,50.,84.,158.,205.})
  {
   const auto W=Plan(Spec,Speed,0.,V-G*T,X,Y,Rise,G,Cap);++Ceilings;
   if(W.Ok)CHECK(W.Z*W.Z/(2.*G)+11.999<=Cap);
   if(Cap<=12.)CHECK(!W.Ok);
  }
 }
 const double Invalid=std::numeric_limits<double>::quiet_NaN();
 for(int Spec=-2;Spec<=4;++Spec)
 {
  for(int I=0;I<8;++I)
  {
   double V[]={310.,42.,15.,.6,.6,100.,980.,189.};V[I]=Invalid;
   CHECK(!Plan(Spec,V[0],V[1],V[2],V[3],V[4],V[5],V[6],V[7]).Ok);
  }
  CHECK(!Plan(Spec,600.,0.,0.,0.,1.,-370.,980.,122.).Ok);
 }
 std::printf("Windstep frames=%d voluntary=%d plans=%d ceiling tests=%d failures=%d\n",Edges,Taps,Plans,Ceilings,Fails);
 for(int I=0;I<3;++I)std::printf("path %d peak %.2f..%.2f cm\n",I,Lo[I],Hi[I]);
 return Fails?1:0;
}
