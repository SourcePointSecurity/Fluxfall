#pragma once
// Controller-independent timing and formation rules. Use a separate stream
// so a different dodge or delayed landing cannot reroll a level or its loot.
namespace LineMotion
{
 constexpr unsigned Mix(unsigned X){
  X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;
  return X^(X>>16);
 }
 constexpr unsigned Ticket(unsigned Seed,int Sector,int Round,int Seat,int Type){
  return Mix(Seed^Mix(unsigned(Sector)*127u+unsigned(Round)*431u)^Mix(unsigned(Seat)*71u+unsigned(Type)));
 }
 constexpr int Size(unsigned U){return int(Mix(U+53u)%16u);}
 constexpr float Scale(int N){return N<3?.84f:N<8?.95f:N<12?1.02f:N<15?1.12f:1.185f;}
 constexpr float Health(int N){return N<3?.91f:N<8?.97f:N<12?1.f:N<15?1.07f:1.14f;}
 constexpr float Run(int N){return N<3?1.11f:N<8?1.04f:N<12?1.f:N<15?.97f:.93f;}
 constexpr int Formation(unsigned U,bool Clear){
  // 0 front, 1 left, 2 right, 3 rear. Only a clear window can ask for a rear approach.
  const int Roll=int(Mix(U+47u)%100u);
  return Clear&&Roll<21?3:Roll<47?0:Roll<74?1:2;
 }
 constexpr float ApproachAngle(int Lane,int Wobble){
  return (Lane==0?0.f:Lane==1?-82.f:Lane==2?82.f:180.f)+(Wobble-20);
 }
 constexpr float Saturate(float P){return P<0.f?0.f:P>1.f?1.f:P;}
 constexpr float Height(float P,float Apex){return 4.f*Apex*Saturate(P)*(1-Saturate(P));}
 constexpr float Vertical(float P,float Apex,float Span){return Span>0?4.f*Apex*(1-2*Saturate(P))/Span:0;}
 constexpr float Ease(float P){return Saturate(P)*Saturate(P)*(3-2*Saturate(P));}
 constexpr int Pace(int Type){
  return Type==2||Type==7||Type==15?0:Type==0||Type==4||Type==9?2:1;
 }
 constexpr float Delay(unsigned U,int Moves){
  return 2.7f+.01f*float(Mix(U+unsigned(Moves)*71u)%211);
 }
}

