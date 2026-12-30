// Standalone transform and catalog test. Pass one output path to bake the
// evaluated action as floor-space cm for Blender. The game is never launched.
#include "IronfoldDrive.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <set>
#include <string>

namespace {
using namespace Ironfold;
using namespace Ironfold::Drive;
struct FTimeline {
 double Age=0,Speed=0,Phase=0,Wind=0,Shot=0,Hit=0,Launch=0,Air=0,Land=0,Fold=0,Lean=0,Pitch=0,Stun=0,Guard=0;
 bool Still=false;
};
constexpr int Frames=240;
int Checks=0;
void Require(bool Ok,const char* Message){
 ++Checks;
 if(!Ok){std::fprintf(stderr,"Ironfold probe failed at check %d (%s)\n",Checks,Message);std::exit(2);}
}
FAssembly Build(int Kind,const FTimeline& F,const FAdjust& A){
 return Kind==4?Crawler(F,A):Roller(F,A);
}
void Inspect(int Kind,const FTimeline& F,const FAdjust& A){
 const auto R=Build(Kind,F,A);
 Require(R.Shot.Length()<400.&&R.Shot.X>17&&R.Shot.Z>13,"barrel exit");
 for(int I=0;I<Slots;++I){
  const auto& B=R.Joint[I];
  Require(B.Extension>.16&&B.Extension<1.9,"positive telescoping travel");
  Require(B.P.Length()<425&&B.Map(90).Length()<475&&B.P.Z>=-3,"finite joint");
  Require(std::abs((B.Map(20)-B.P).Length()-20*B.Extension)<1.e-5,"positive transform");
 }
 for(int J=0;J<2;++J){
  const auto& Upper=R.Joint[8+J];
  const auto& Lower=R.Joint[10+J];
  const auto& Foot=R.Joint[(Kind==4?4:12)+J];
  Require((Upper.Map(Kind==4?78:58)-Lower.P).Length()<.0001,"sealed knee");
  auto Socket=Foot.P+(Kind==4?FPoint{-1,0,4}:FPoint{0,0,2});
  Require((Lower.Map(Kind==4?81:61)-Socket).Length()<.0001,"closed ankle");
  if(Kind==4){
   for(int Pair=0;Pair<2;++Pair){
    const auto Axle=R.Joint[4+J+2*Pair].Map(Pair?-27.:27.);
    Require((Axle-R.Joint[20+J+2*Pair].P).Length()<.001,"driver follows track");
   }
   Require((R.Joint[12+J].Map(42,0,23)-R.Joint[14+J].P).Length()<.001,"sealed hatch");
   Require((R.Joint[16+J].Map(61)-R.Joint[12+J].Map(-8,0,-4)).Length()<.001,"connected yoke");
  }else{
   Require((R.Joint[14+J].Map(59)-R.Joint[16+J].P).Length()<.001,"connected blade");
   Require(R.Joint[16+J].Map(80).Z>1,"blade clearance");
   const double S=J?1.:-1.;
   Require((R.Joint[16+J].Map(17,0,-7)-R.Joint[20+J].P).Length()<.001,"hook follows blade");
   Require((R.Joint[20+J].Map(14,5*S,-6)-R.Joint[22+J].Map(26)).Length()<.001,"actuator follows jaw");
  }
 }
}
void Sweep(){
 std::set<std::string> Names;
 for(int Kind=4;Kind<6;++Kind){
  for(int I=0;I<Slots;++I)for(int Paint=0;Paint<4;++Paint)for(int Far=0;Far<2;++Far){
   const auto& Part=Piece(Kind,I);
   const auto Path=std::string(Part.Stem)+(Part.Enamel?std::to_string(Paint):"")+(Far?"_lo":"");
   Require(Path.size()<48&&Path.find("ironfold_")==0,"asset basename");
   Names.insert(Path);
  }
  for(int I=0;I<=100;++I)for(int J=0;J<120;++J){
   FTimeline F;
   F.Fold=I/100.;F.Phase=J*.17;F.Age=J*.4;
   F.Speed=J*4.;F.Pitch=(J%7-3)*11.;F.Lean=std::sin(F.Phase);
   F.Wind=J%11*.1;F.Shot=J%5*.25;F.Launch=J%3*.5;F.Air=J%6*.2;
   F.Land=J%4*.33;F.Stun=J%2;F.Hit=J%3*.35;F.Guard=J%2;
   F.Still=J%12==0;
   FAdjust A;
   A.Travel=J*82.4;A.Ground[0]=J%23-11.;A.Ground[1]=11.-J%23;
   Inspect(Kind,F,A);
  }
  FTimeline F;F.Still=true;
  auto Initial=Build(Kind,F,{});
  for(int Index=1;Index<=100;++Index){
   F.Fold=Index*.01;
   const auto R=Build(Kind,F,{});
   for(int J=0;J<Slots;++J)Require((R.Joint[J].P-Initial.Joint[J].P).Length()<12.,"no teleport during fold");
   Initial=R;
  }
  F.Fold=0;
  const auto Start=Build(Kind,F,{});
  const double Delta=Initial.Joint[1].P.Z-Start.Joint[1].P.Z;
  Require(Delta>(Kind==4?130:70),"head rises");
  std::printf("Chassis %d lens %.1f / %.1f -> %.1f / %.1f, muzzle %.1f / %.1f -> %.1f / %.1f\n",Kind,
   Start.Joint[1].P.X,Start.Joint[1].P.Z,Initial.Joint[1].P.X,Initial.Joint[1].P.Z,
   Start.Shot.X,Start.Shot.Z,Initial.Shot.X,Initial.Shot.Z);
 }
 Require(Names.size()==76,"near/far mesh names");
}
void Export(const char* Path){
 std::ofstream Out(Path);
 Require(bool(Out),"action output");
 Out<<std::fixed<<std::setprecision(6);
 Out<<"Kind,Frame,Slot,X,Y,Z,Pitch,Yaw,Roll,Extension,Fold,Wind,Recoil\n";
 for(int Kind=4;Kind<6;++Kind)for(int I=0;I<Frames;++I){
  const double T=I/30.;
  const double Delay=Kind==4?1.45:.95;
  FTimeline F;FAdjust A;
  F.Age=T;F.Phase=(T-3.1)*(Kind==4?6:10.);
  F.Fold=Limit((T-.95)/Delay)-Limit((T-6.2)/Delay);
  F.Speed=(1-Ramp(T,.45,.94))*180+Ramp(T,3.05,3.28)*(1-Ramp(T,4.42,4.76))*339;
  F.Wind=Ramp(T,4.8,5.43)*(1-Ramp(T,5.44,5.53));
  F.Shot=Ramp(T,5.43,5.51)*(1-Ramp(T,5.51,5.87));
  F.Pitch=F.Wind*10;F.Lean=std::sin(T*5.)*F.Speed/340.;
  F.Hit=Ramp(T,5.85,5.92)*(1-Ramp(T,5.92,6.1));
  A.Travel=-140*Limit(T/.92);
  Inspect(Kind,F,A);
  const auto R=Build(Kind,F,A);
  for(int J=0;J<Slots;++J){
   const auto& B=R.Joint[J];
   Out<<Kind<<','<<I+1<<','<<J<<','<<B.P.X<<','<<B.P.Y<<','<<B.P.Z<<','
      <<B.Pitch<<','<<B.Yaw<<','<<B.Roll<<','<<B.Extension<<','<<F.Fold<<','<<F.Wind<<','<<F.Shot<<'\n';
  }
 }
 Require(bool(Out),"action stream");
}
}
int main(int argc,char** argv){
 Sweep();
 if(argc==2)Export(argv[1]);
 std::printf("PASS Ironfold %d checks. Two rigs, 8 finishes, 76 runtime parts.\n",Checks);
}
