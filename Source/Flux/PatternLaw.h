#pragma once
#include <cmath>
#include "CaravanLaw.h"

// Durable facts only. A second roll, profile reload or reprint grants nothing.
namespace PatternLaw
{
constexpr int Master=9;
constexpr float Recovery=8.f;
enum EDie : int { Blank, Reline, Catch, Passage };
enum EHand : int { Volley, Sidearm, Scatter, Precision, Siege, Channel };
constexpr int Need(int Die){return Die==Reline?1:Die==Catch?4:Die==Passage?8:0;}
constexpr int Hand(int Model){
 switch(Model){
 case 1:case 7:case 30:case 35:case 52:return Sidearm;
 case 2:case 8:case 14:case 19:case 27:case 32:case 40:case 44:case 48:return Scatter;
 case 5:case 9:case 13:case 20:case 25:case 26:case 28:case 43:case 47:case 50:return Precision;
 case 16:case 23:case 29:case 34:case 36:case 37:case 41:case 46:return Siege;
 case 12:case 17:case 18:case 24:case 38:case 39:case 42:case 49:return Channel;
 default:return Volley;
 }
}
constexpr int Capacity(int Grip){
 return Grip==Volley?8:Grip==Sidearm?5:Grip==Scatter?3:Grip==Precision?3:Grip==Siege?3:6;
}
struct FStudy
{
 int Finds=0,Ranks=0,Keeps=0,Delves=0,House=0;
 constexpr int Total()const{return Finds+Ranks+Keeps+Delves+House;}
 constexpr int Available()const{return Finds<1?0:Total()>=8?3:Total()>=4?2:1;}
 constexpr bool Allows(int Die)const{return Finds>0&&Die>=0&&Die<=Available();}
};
template<class T> FStudy Study(const T& P,int Id)
{
 FStudy Out;
 if(P.JourneyId!=1||Id<0||Id>=P.GunCount()||!P.Owned.Contains(Id))return Out;
 const int Family=P.Gun(Id).Model;
 if constexpr(requires{P.OperaProof.IsValidIndex(Family);}){
  if(P.OperaProof.IsValidIndex(Family)&&P.OperaProof[Family]>=1&&P.OperaProof[Family]<=3)Out.House=P.OperaProof[Family];
 }
 for(int N=0;N<P.Owned.Num();++N){
  const int I=P.Owned[N];
  if(I<0||I>=P.GunCount()||P.Gun(I).Model!=Family||P.Owned.Find(I)!=N)continue;
  ++Out.Finds;
  if(P.GunXP.IsValidIndex(I)&&P.GunXP[I]>0)Out.Ranks+=P.GunLevel(I)-1;
 }
 for(int K=1;K<=2;++K)if(P.TrekPaid>=K&&P.Wave>=4*K)++Out.Keeps;
 for(int D=0;D<3;++D)if(P.DungeonReceipts.IsValidIndex(D)&&P.DungeonReceipts[D]>0&&P.DungeonStage(D)>0){Out.Delves=1;break;}
 return Out;
}
template<class T> bool CanPrint(const T& P,int Id,int Die){
 if(!CaravanLaw::Signature(Die))return Study(P,Id).Allows(Die);
 return Id>=0&&Id<P.GunCount()&&CaravanLaw::Level(CaravanLaw::Book(P),Die)>0&&P.Owned.Contains(Id);
}
template<class T> int Worn(const T& P,int Id){
 if(!P.PatternCuts.IsValidIndex(Id))return 0;
 const int Die=P.PatternCuts[Id];
 return Die&&CanPrint(P,Id,Die)?Die:0;
}
template<class T> void Repair(T& P){
 if(P.JourneyId!=1)return;
 if constexpr(requires{P.CaravanCores;})P.CaravanCores=CaravanLaw::Book(P);
 if(!P.PatternCuts.Num())return;
 P.PatternCuts.SetNumZeroed(P.GunCount());
 for(int I=0;I<P.PatternCuts.Num();++I)if(P.PatternCuts[I]&&!Worn(P,I))P.PatternCuts[I]=0;
}
template<class T> bool Print(T& P,int Id,int Die){
 if(P.ReadOnly()||!CanPrint(P,Id,Die)||Worn(P,Id)==Die)return false;
 P.PatternCuts.SetNumZeroed(P.GunCount());
 P.PatternCuts[Id]=static_cast<unsigned char>(Die);
 return true;
}
constexpr int Bonus(int Grip,bool Same,float Sight,float Dist,bool Moving,bool Special){
 switch(Grip){
 case Volley:return Same;
 case Sidearm:return Moving;
 case Scatter:return Dist<=800;
 case Precision:return Sight>=.6f;
 case Siege:return Dist>=1200||Special;
 case Channel:return Sight<.5f;
 default:return 0;
 }
}
inline float Arc(float DPS,bool Gold){
 if(!(DPS>0)||!std::isfinite(DPS))return 0;
 const float Hit=DPS*(Gold?.60f:.42f);
 return Hit>200000000.f?200000000.f:Hit;
}
constexpr int Mana(bool Gold){return Gold?18:12;}
constexpr float Dash(bool Gold){return Gold?2.f:1.3f;}
constexpr int Pick(float Dist2,bool Original,bool Finish){
 // The original marked enemy has priority within 16 m. Next nearest
 // bystander within 6 m, then the final target at half strength.
 return Dist2<0?0:Finish?(Dist2<=360000.f?1:0):Original&&Dist2<=2560000.f?3:Dist2<=360000.f?2:0;
}
struct FPress
{
 unsigned Epoch=0;
 int Gun=-1,Die=0,Grip=Volley,Charge=0;
 float Lock=0,Active=0;
 bool Pending=false,Gold=false;

 void Advance(){if(!++Epoch)++Epoch;}
 void Bind(int Id,int Cut,int Model,bool NewRoom=false){
  Advance();Gun=Id;Die=Cut;Grip=Hand(Model);Charge=0;Pending=Gold=false;Active=0;
  if(NewRoom)Lock=0;
 }
 unsigned Ticket()const{return Die>0&&Die<=CaravanLaw::Cinderwell&&Lock<=0?Epoch:0;}
 bool Hit(unsigned Serial,int Id,bool& Used,bool Same,float Aim,float Range,bool Moving,bool Special,bool Enhanced){
  if(Die>Passage||!Serial||Serial!=Ticket()||Id!=Gun||Used||!std::isfinite(Aim)||!std::isfinite(Range)||Range<0)return false;
  Used=true;
  Charge+=1+Bonus(Grip,Same,Aim,Range,Moving,Special);
  if(Charge<Capacity(Grip))return false;
  Charge=0;Gold=Enhanced;Lock=Recovery;Advance();
  Pending=Die==Reline;Active=Die==Catch?4.f:Die==Passage?5.f:0;
  return true;
 }
 void Step(float Dt){
  if(!(Dt>0)||!std::isfinite(Dt))return;
  if(Lock>0)Lock=Lock>Dt?Lock-Dt:0.f;
  if(Active>0)Active=Active>Dt?Active-Dt:0.f;
 }
 bool Take(){const bool Once=Pending;Pending=false;return Once;}
 bool Spend(int Cut,double XY2=0){
  if(Active<=0||Cut!=Die||(Die==Passage&&!(XY2>=240.*240.)))return false;
  Active=0;return true;
 }
};
struct FBoard
{
 bool Active=false,Neutral=false,Cores=false;
 int Id=-1,Choice=1;
 void Open(int Gun,int Current){Active=true;Neutral=false;Id=Gun;Choice=Current?Current:1;Cores=CaravanLaw::Signature(Current);}
 void Page(){Cores=!Cores;Choice=(Cores?4:1)+(Choice?(Choice-1)%3:0);Neutral=false;}
 int Axis(float Value){
  if(std::abs(Value)<.32f)Neutral=true;
  if(!Neutral||!(std::abs(Value)>.72f))return 0;
  Neutral=false;return Value>0?-1:1;
 }
 void Move(int Dir){if(Dir)Choice=(Cores?3:0)+(Choice?1+(Choice+(Dir<0?1:0))%3:(Dir<0?3:1));}
};
}
