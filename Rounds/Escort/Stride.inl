#include <cassert>
#include "GroundKinetics.h"
void Footsteps(){
 for(int Id:{1,2,5})for(int speed:{95,175,300,640,1060,1450}){
  FEscortPose P;
  P.Id=Id;P.Speed=float(speed);P.Move=float(Pace(Id,speed));
  double arc=0.,step=0.,frames=0;
  for(int hz:{60,120,240}){
   GroundKinetics::Frame Before={};
   for(int i=0;i<hz*2;++i){
    double t=double(i)/hz;
    P.Time=float(t);
    P.Stride=float(std::fmod(t*std::min(double(speed)/Gait(Id),4.1),1.));
    GroundKinetics::Frame Q={};GroundKinetics::Solve(Q,P);
    for(int K=0;K<Legs(Id);++K)if(Q.Planted[K]&&Before.Planted[K]){
     auto N=8+3*K+2;
     double dx=double(speed)/hz;
     double slip=dx+Q.Parts[N].At.X-Before.Parts[N].At.X;
     arc+=std::abs(slip);step+=dx;frames++;
    }
    Before=Q;
   }
  }
  assert(frames>0&&arc/step<.0001);
  std::cout<<"Foot "<<Id<<" speed "<<speed<<" cm/s contact frames "<<frames<<" planted slip "<<arc/std::max(1.,step)*100<<"%"<<std::endl;
 }
}
