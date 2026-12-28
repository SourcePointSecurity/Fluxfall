#include "SignalRiddle.h"
#include <cstdio>
#include <initializer_list>
#include <cassert>
int main()
{
 using namespace SignalRiddle;
 int Done=0,On=0,Off=0,Steps=0;
 for(int Hz:{24,30,60,90,120,165,240})for(int F=0;F<3;++F)
 for(int Stage=0;Stage<=2;++Stage)for(int Risk=0;Risk<2;++Risk)
 for(int Epoch:{1,2,618,100000000})for(int Seed=1;Seed<65536;Seed+=211)
 {
  FReceiver Board;
  Board.Tune(Stage,Seed,Epoch,F,Risk>0);
  assert(Board.Live()&&Board.Listening());
  assert(Board.Size>=2&&Board.Size<=5);
  int Mask=0;
  for(int Icon:Board.Sockets){assert(Icon>=0&&Icon<3);Mask|=1<<Icon;}
  assert(Mask==7);
  int Prev=-1;
  for(int I=0;I<Board.Size;++I)
  {
   int Expect=Board.Target();
   assert(Expect>=0&&Expect<3&&Expect!=Prev);
   int Wait=0;
   while(!Board.Listening()){
    if(Board.Fire(Expect)==EReply::OffBeat)++Off;
    Board.Tick(1.f/Hz);++Wait;
    assert(Wait<=4*Hz);
   }
   assert(Board.Fire((Expect+1)%3)==EReply::Different);
   assert(Board.Target()==Expect&&Board.Fire(Expect)==EReply::Ignore);
   Wait=0;
   while(!Board.Listening()){Board.Tick(1.f/Hz);assert(++Wait<=4*Hz);}
   if(Stage&&((Epoch+Seed+Stage)%2)){
    while(Board.Listening())Board.Tick(1.f/Hz);
    assert(Board.Fire(Expect)==EReply::OffBeat);
    while(!Board.Listening())Board.Tick(1.f/Hz);
   }
   const auto Answer=Board.Fire(Expect);
   assert(Answer==(I+1==Board.Size?EReply::Solved:EReply::Note));
   assert(Board.Fire(Expect)==EReply::Ignore);
   ++On;Prev=Expect;++Steps;
  }
  assert(Board.Target()<0&&!Board.Live());++Done;
  for(int I=0;I<Forces(Stage,Risk>0);++I)assert(Role(Stage,I,Risk>0)>=0);
 }
 assert(!Acquire(-4.,1.,1400.)&&!Acquire(300.,2000.,1400.)&&Acquire(1400.,1300.,1400.));
 std::printf("Signal stations PASS puzzles=%d notes=%d offbeat=%d steps=%d\n",Done,On,Off,Steps);
}
