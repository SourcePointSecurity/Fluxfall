#pragma once
#include <cmath>

// Code 0 means empty. Stable base-three digits encode the three equipped
// pieces. No ledger of transactions or mutable stacks is needed.
namespace SpellLoom
{
constexpr int Rows=3,Columns=3,Total=27;
constexpr float Window=7.f,Rest=6.f;
constexpr bool Valid(int Code){return Code>=0&&Code<=Total;}
constexpr int Unit(int Row){return Row==0?1:Row==1?3:9;}
constexpr int Piece(int Code,int Row){return Code>0&&Valid(Code)&&Row>=0&&Row<3?((Code-1)/Unit(Row))%3:-1;}
constexpr int Select(int Code,int Row,int Col){
 if(Row<0||Row>2||Col<0||Col>2)return Code;
 const int C=Code>0&&Valid(Code)?Code:1;
 return C+(Col-Piece(C,Row))*Unit(Row);
}
constexpr int Set(int Col){return Col>=0&&Col<3?1+13*Col:0;}
constexpr int Whole(int Code){return Code==1?0:Code==14?1:Code==27?2:-1;}
constexpr int Need(int Row,int Col){
 return Col==0?0:Col==1?(Row==2?2:1):2+Row;
}
constexpr int Required(int Code){
 if(!Valid(Code))return 5;
 int N=0;
 for(int I=0;I<3&&Code;++I){const int T=Need(I,Piece(Code,I));if(T>N)N=T;}
 return N;
}
template<class S> constexpr int Keeps(const S& P){
 if(P.JourneyId!=1||P.Wave<4||P.TrekPaid<1)return 0;
 const int Safe=P.TrekPaid<P.Wave/4?P.TrekPaid:P.Wave/4;
 return Safe<4?Safe:4;
}
template<class S> constexpr bool Owned(const S& P,int Code){
 return P.JourneyId==1&&Valid(Code)&&Required(Code)<=Keeps(P);
}
template<class S> constexpr int Worn(const S& P){return Owned(P,P.LoomCode)?P.LoomCode:0;}
constexpr int Count(int KeepsWon){return KeepsWon<1?3:KeepsWon==1?5:KeepsWon==2?7:KeepsWon==3?8:9;}
constexpr int Width(int Code){return Whole(Code)==0?300:160;}
constexpr int Rounds(int Magazine){return Magazine<6?1:Magazine>30?6:Magazine/5;}
constexpr int Cut(int Level){
 const int Bounded=Level<1?1:Level>1000000?1000000:Level;
 return 50+2*(Bounded-1);
}
constexpr bool InBand(double RadialSquared,double Above,int Code){
 return RadialSquared<=double(Width(Code)*Width(Code))&&Above>=-152&&Above<=152;
}
inline double Along(double X,double Y,double PX,double PY){
 const double Size=X*X+Y*Y;
 if(Size<=1.)return 0.;
 const double T=(PX*X+PY*Y)/Size;
 return T<=0.?0.:T>=1.?1.:T;
}
struct FNearest
{
 int Id[3]={-1,-1,-1};
 double Cost[3]={1.e17,1.e17,1.e17};
 void Offer(int Idx,bool Direct,bool Cut,double Dist2){
  const double Score=(Direct==Cut?1.e13:0.)+Dist2;
  for(int J=0;J<3;++J)if(Score<Cost[J]){
   for(int K=2;K>J;--K){Id[K]=Id[K-1];Cost[K]=Cost[K-1];}
   Id[J]=Idx;Cost[J]=Score;break;
  }
 }
};
enum class EReply { Ignored,First,Release };
struct FClock
{
 unsigned Epoch=1,Ticket=1;
 int Code=0;
 bool Half=false,Queued=false;
 float Left=0,Lock=0;
 static void Next(unsigned& V){if(++V==0)++V;}
 unsigned Permit()const{return Code&&!Queued&&Left<=0&&Lock<=0?Epoch:0;}
 unsigned Shot()const{return Code&&!Queued&&Left>0?Ticket:0;}
 void Bind(int Worn,bool Room=false){
  Next(Epoch);Next(Ticket);Code=Valid(Worn)?Worn:0;
  Half=Queued=false;Left=0;
  if(Room)Lock=0;
 }
 void Tick(float Dt){
  if(!(Dt>0)||!std::isfinite(Dt))return;
  if(Lock>0)Lock=Lock>Dt?Lock-Dt:0;
  if(Left>0){Left=Left>Dt?Left-Dt:0;if(Left==0)Half=false;}
 }
 bool Arm(unsigned Pass){
  if(!Pass||Pass!=Permit())return false;
  Next(Epoch);Next(Ticket);Left=Window;Half=false;return true;
 }
 EReply Contact(unsigned Pass,float Aim,bool Visible,bool& Used){
  if(!Pass||Pass!=Shot()||Used||!std::isfinite(Aim))return EReply::Ignored;
  // Shared by pellets and pierces. Invalid shots never spend the spell.
  Used=true;
  const int Key=Piece(Code,1);
  if(!Visible||(Key==0&&Aim>=.5f)||(Key==1&&Aim<.5f))return EReply::Ignored;
  if(Key==2&&!Half){Half=true;return EReply::First;}
  Half=false;Queued=true;Left=0;Lock=Rest;Next(Ticket);
  return EReply::Release;
 }
 bool Take(){const bool Was=Queued;Queued=false;return Was;}
};
struct FBoard
{
 bool Active=false;
 int Row=0,Draft=1;
 void Open(int Current){Active=true;Row=0;Draft=Current>0&&Valid(Current)?Current:1;}
 void Move(int DX,int DY){
  if(!Active)return;
  if(DY){Row=(Row+3+(DY>0?1:-1))%3;return;}
  if(DX)Draft=Select(Draft,Row,(Piece(Draft,Row)+3+(DX>0?1:-1))%3);
 }
 void Match(){if(Active)Draft=Set(Piece(Draft,Row));}
};
}
