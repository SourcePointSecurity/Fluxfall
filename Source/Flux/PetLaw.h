#pragma once
#include <cstdint>

// Companions use stable 1-based IDs. Zero means the operator is travelling
// alone. Each record owns its own experience and a 30-bit tree.
namespace FieldPet
{
enum ESpecies : int { Alone=0,Faro=1,Gasket,Nori,Cirrus,Tock,Rime=6,Brim,Fin,Mica,Lux,
 Nacre=11,Ora,Skip,Rasp,Chit,Flit,Pogo,Coil,Burr,Silt };
constexpr int Count=Silt,Trees=3,Rows=5,Nodes=Trees*Rows,MaxBond=12;
constexpr bool Shore(int Id){return Id>=Nacre&&Id<=Silt;}
constexpr bool Newcomer(int Id){return Id>=Rime&&Id<=Count;}
constexpr int MechanicalCue(int Id,int Event){return Newcomer(Id)&&Event>=0&&Event<4?
 (Shore(Id)?2774+(Id-Nacre)*4:1660+(Id-Rime)*4)+Event:-1;}
constexpr bool Valid(int Id){return Id>Alone&&Id<=Count;}
constexpr bool Node(int Index){return Index>=0&&Index<Nodes;}
constexpr int Clamp(int V,int A,int B){return V<A?A:V>B?B:V;}
constexpr int Threshold(int Bond)
{
 const int N=Clamp(Bond,1,MaxBond)-1;
 return 8*N*(N+5); // 48, 112, 192 ... 1408
}
constexpr int MaxXP=Threshold(MaxBond);
constexpr int Level(int XP)
{
 int N=1;
 while(N<MaxBond&&XP>=Threshold(N+1))++N;
 return N;
}
constexpr int Award(int XP,int Gain)
{
 const int Start=Clamp(XP,0,MaxXP);
 return Start+Clamp(Gain,0,MaxXP-Start);
}
constexpr int Rank(int Code,int Index)
{
 return Code<0||!Node(Index)?0:int((uint32_t(Code)>>(Index*2))&3u);
}
constexpr int Cap(int Index){return !Node(Index)?0:Index%Rows<=2?2:1;}
constexpr int Branch(int Index){return Node(Index)?Index/Rows:-1;}
constexpr int Write(int Code,int Index,int Value)
{
 if(!Node(Index)||Code<0)return Code;
 const int Shift=2*Index;
 return int((uint32_t(Code)&~(3u<<Shift))|(uint32_t(Clamp(Value,0,Cap(Index)))<<Shift));
}
constexpr int Spent(int Code,int Tree=-1)
{
 if(Tree<-1||Tree>=Trees)return 0;
 int Points=0;
 for(int I=0;I<Nodes;I++)if(Tree<0||Tree==Branch(I))Points+=Rank(Code,I);
 return Points;
}
constexpr bool Available(int Code,int Index)
{
 if(!Node(Index))return false;
 const int Root=Index/Rows*Rows;
 const int Fork=Rank(Code,Root+1)+Rank(Code,Root+2);
 switch(Index%Rows){
  case 0:return true;
  case 1:return Rank(Code,Root)>0&&!Rank(Code,Root+2);
  case 2:return Rank(Code,Root)>0&&!Rank(Code,Root+1);
  case 3:return Fork>0&&Rank(Code,Root)+Fork>=3;
  default:return Rank(Code,Root)==2&&Fork==2&&Rank(Code,Root+3)>0;
 }
}
// Walk parents before children. This same projection is used for loading,
// previews and refunds, so no detached child can survive a parent change.
constexpr int Canon(int Code,int Budget)
{
 if(Code<=0)return 0;
 int Result=0,Left=Clamp(Budget,0,MaxBond);
 for(int I=0;I<Nodes&&Left;I++){
  if(!Available(Result,I))continue;
  const int R=Clamp(Rank(Code,I),0,Clamp(Cap(I),0,Left));
  Result=Write(Result,I,R);Left-=R;
 }
 return Result;
}
enum class EGate : uint8_t { Ready, Invalid, Full, OtherFork, NeedRoot, NeedThree, NeedFive, NoPoint };
constexpr EGate Gate(int Code,int Budget,int Index)
{
 if(!Node(Index))return EGate::Invalid;
 if(Rank(Code,Index)>=Cap(Index))return EGate::Full;
 if(!Available(Code,Index)){
  const int Row=Index%Rows;
  if(Row==4)return EGate::NeedFive;
  if(Row==3)return EGate::NeedThree;
  return Rank(Code,Index-Row)?EGate::OtherFork:EGate::NeedRoot;
 }
 return Spent(Code)>=Clamp(Budget,0,MaxBond)?EGate::NoPoint:EGate::Ready;
}
constexpr int Upgrade(int Code,int Budget,int Index)
{
 Code=Canon(Code,Budget);
 if(Gate(Code,Budget,Index)!=EGate::Ready)return Code;
 return Write(Code,Index,Rank(Code,Index)+1);
}
constexpr int Refund(int Code,int Budget,int Index,bool WholeTree=false)
{
 Code=Canon(Code,Budget);
 if(!Node(Index))return Code;
 if(WholeTree)Index=Branch(Index)*Rows;
 const int Next=Write(Code,Index,WholeTree?0:Rank(Code,Index)-1);
 return Canon(Next,Budget);
}
constexpr int Navigate(int Index,int DX,int DY)
{
 if(!Node(Index))Index=0;
 return (Branch(Index)+Trees+DX%Trees)%Trees*Rows+(Index%Rows+Rows+DY%Rows)%Rows;
}
constexpr int Pick(int Id,int D)
{
 if(!Valid(Id))Id=Faro;
 return 1+(Id-1+Count+D%Count)%Count;
}
// These bounds are shared by pointer input, drawing, and the preview trial.
struct FTab {float X,Y,W,H;};
constexpr FTab RosterTab(int Id)
{
 constexpr int Columns=10;
 constexpr float Pitch=1190.f/Columns;
 return Valid(Id)?FTab{46.f+(Id-1)%Columns*Pitch,84.f+((Id-1)/Columns)*36.f,Pitch-5.f,33.f}:FTab{};
}
static_assert(RosterTab(Count).X+RosterTab(Count).W<=1236.f&&RosterTab(Count).W>=110.f);
static_assert(Nodes*2<31&&MaxXP==1408&&Threshold(2)==48&&Level(111)==2);
static_assert(Canon(0x3fffffff,MaxBond)==Canon(Canon(0x3fffffff,MaxBond),MaxBond));

template<class T> int XP(const T& P,int Id)
{
 return Valid(Id)&&P.PetXP.IsValidIndex(Id-1)?Clamp(P.PetXP[Id-1],0,MaxXP):0;
}
template<class T> int Code(const T& P,int Id)
{
 return Valid(Id)&&P.PetTrees.IsValidIndex(Id-1)?Canon(P.PetTrees[Id-1],Level(XP(P,Id))):0;
}
template<class T> void Repair(T& P)
{
 // Old saves had five or ten records. An out-of-range slot in a damaged old
 // profile cannot select a newly appended companion on its own.
 const int Records=P.PetXP.Num();
 const bool Prior=(Records==Tock||Records==Lux)&&P.PetTrees.Num()==Records;
 if(!Valid(P.PetSlot)||(Prior&&P.PetSlot>Records))P.PetSlot=Alone;
 P.PetXP.SetNumZeroed(Count);
 P.PetTrees.SetNumZeroed(Count);
 for(int Id=1;Id<=Count;Id++){
  P.PetXP[Id-1]=XP(P,Id);
  P.PetTrees[Id-1]=Code(P,Id);
 }
}
struct FAward
{
 int Id=0,Gain=0,Before=0,After=0;
 bool Promotion()const{return Gain>0&&After>Before;}
};
// Rested pets can learn a small amount while one is equipped. A resting
// award may never push past bond 4 or lower a pet that already exceeded it.
template<class T> FAward Credit(T& P,bool Warden,bool Storm=false,bool Relay=false,bool Chain=false)
{
 if(!Valid(P.PetSlot))return {};
 if(P.PetXP.Num()!=Count||P.PetTrees.Num()!=Count)Repair(P);
 if(!Valid(P.PetSlot))return {};
 const int Active=P.PetSlot;
 const int Old=XP(P,Active);
 for(int Id=1;Id<=Count;Id++){
  const int Have=XP(P,Id);
  const int Gain=Id==Active?(Warden?(Storm?(Relay?(Chain?96:88):64):40):8):
   Clamp(Warden?(Storm?(Relay?11:8):5):1,0,Threshold(4)>Have?Threshold(4)-Have:0);
  P.PetXP[Id-1]=Award(Have,Gain);
 }
 const int Now=XP(P,Active);
 return {Active,Now-Old,Level(Old),Level(Now)};
}
}
