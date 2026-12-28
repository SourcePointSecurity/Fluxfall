#pragma once
#include "BeaconBook.h"

namespace SignalRiddle
{
// The three receivers are always visible. A highlighted icon is the request.
// On the upper floors wait for the sweep, then fire at that receiver.
enum class EReply { Ignore, OffBeat, Different, Note, Solved };
constexpr int Beats(int Stage,bool Hard)
{
 return BeaconBook::Valid(Stage)?2+Stage+int(Hard):0;
}
struct FReceiver
{
 int Floor=-1,Size=0,Cursor=0,Code[5]{},Sockets[3]{0,1,2};
 float Clock=0,Lock=0,Notice=0;
 bool Expert=false;
 EReply Reply=EReply::Ignore;
 void Tune(int Stage,int Seed,int Epoch,int Frame,bool Hard)
 {
  *this={};Floor=Stage;Expert=Hard;
  Size=Beats(Stage,Hard);
  unsigned V=unsigned(Seed)^(unsigned(Epoch)*27829u)^(unsigned(Frame)*74623u)^(unsigned(Stage)*80783u);
  auto Take=[&](){V=V*1664525u+1013904223u;return V>>10;};
  Sockets[0]=int(Take()%3u);
  Sockets[1]=(Sockets[0]+1+int(Take()%2u))%3;
  Sockets[2]=3-Sockets[0]-Sockets[1];
  for(int K=0;K<Size;++K)Code[K]=K?(Code[K-1]+1+int(Take()%2u))%3:int(Take()%3u);
 }
 float Period()const{return Expert?2.25f:3.f;}
 float Duration()const{return Expert?.64f:Floor==1?1.42f:1.08f;}
 bool Live()const{return Size>0&&Cursor>=0&&Cursor<Size;}
 int Target()const{return Live()?Code[Cursor]:-1;}
 bool Listening()const{return Live()&&Lock<=0&&(Floor==0||Clock<Duration());}
 void Tick(float Dt)
 {
  if(!(Dt>0))return;
  const float D=Dt>.1f?.1f:Dt;
  Lock=Lock>D?Lock-D:0;
  Notice=Notice>D?Notice-D:0;
  Clock+=D;
  if(Clock>=Period())Clock-=Period();
 }
 EReply Fire(int Icon)
 {
  if(!Live()||!BeaconBook::Valid(Icon)||Lock>0)return EReply::Ignore;
  if(!Listening()){Reply=EReply::OffBeat;Notice=.43f;return Reply;}
  if(Icon!=Target()){
   // An errant pellet never erases a learned note. One accepted use per volley.
   Reply=EReply::Different;Notice=.48f;Lock=.18f;return Reply;
  }
  ++Cursor;Clock=Floor==0?0.f:Period()-.56f;Lock=.36f;Notice=.55f;
  Reply=Live()?EReply::Note:EReply::Solved;
  return Reply;
 }
};
inline bool Acquire(double Along,double RadiusSq,double MaxRange)
{
 return Along>=53.&&Along<=MaxRange&&RadiusSq>=0.&&RadiusSq<=42.*42.;
}
constexpr int Forces(int Stage,bool Hard)
{
 return Stage<0||Stage>2?0:2+Stage+(Hard?2:0);
}
constexpr int Role(int Stage,int Step,bool Hard)
{
 // A short ranged pack, then a sniper screen, then the tower garrison.
 constexpr int Bands[3][6]={{0,2,7,1,4,7},{1,3,10,16,2,19},{4,8,16,0,19,28}};
 return Stage<0||Stage>2||Step<0||Step>=Forces(Stage,Hard)?-1:Bands[Stage][Step];
}
}
