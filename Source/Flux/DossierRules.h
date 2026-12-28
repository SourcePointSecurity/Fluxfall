#pragma once

// Order is serialized. Append new species, never reorder. No Unreal dependencies.
namespace BattalionBook
{
 inline constexpr int Types[]={0,1,2,3,4,7,8,9,10,15,16,17,18,19,20,27,28,29};
 inline constexpr int Count=int(sizeof(Types)/sizeof(*Types)),Rows=6,Mask=(1<<Count)-1;
 static_assert(Count<31&&Count%Rows==0);
 constexpr int Index(int Type){
  for(int I=0;I<Count;++I)if(Types[I]==Type)return I;
  return -1;
 }
 constexpr int Bit(int Slot){return Slot>=0&&Slot<Count?1<<Slot:0;}
 constexpr int Clean(int Bits){return Bits<0?0:Bits&Mask;}
 constexpr int Tally(int Bits){int Sum=0;for(int I=0;I<Count;++I)if(Bits&Bit(I))++Sum;return Sum;}
 constexpr bool Campaign(bool Ready,bool Practice,bool Range,bool Test,bool Automation){
  return Ready&&!Practice&&!Range&&!Test&&!Automation;
 }
 struct FGrant {int New=0,Advanced=0,Sparks=0,Alloy=0;bool Pinned=false;};
 struct FRecord
 {
  int Seen=0,First=0,Second=0,Studied=0,Pin=0,Through=0;
  constexpr void Repair(int Sector){
   // Never make a paid bit eligible again, even on a malformed prerequisite.
   Studied=Clean(Studied);Second=Clean(Second)|Studied;
   First=Clean(First)|Second;Seen=Clean(Seen)|First;
   if(Pin<1||Pin>Count||(Studied&Bit(Pin-1)))Pin=0;
   if(Through<0)Through=0;
   else if(Through>Sector)Through=Sector>0?Sector:0;
  }
  constexpr int Wins(int Slot)const{
   const int B=Bit(Slot);
   return Studied&B?3:Second&B?2:First&B?1:0;
  }
  constexpr bool Toggle(int Slot){
   if(!Bit(Slot)||Wins(Slot)==3)return false;
   Pin=Pin==Slot+1?0:Slot+1;
   return true;
  }
  constexpr FGrant Resolve(int Sector,int Defeated,bool Eligible){
   FGrant G;
   if(!Eligible||Sector<=0||Sector<=Through)return G;
   Through=Sector;
   const int Bits=Clean(Defeated);
   G.Advanced=Bits&~Studied;
   G.New=G.Advanced&Second;
   G.Pinned=Pin>=1&&Pin<=Count&&(G.New&Bit(Pin-1))!=0;
   G.Sparks=2*Tally(G.New)+(G.Pinned?1:0);
   G.Alloy=10*Tally(G.New);
   if(G.Pinned)Pin=0;
   Studied|=G.New; Second|=First&Bits; First|=Bits; Seen|=Bits;
   return G;
  }
 };
 // Build a stable snapshot only on opening. Never reorder under a cursor.
 struct FPage
 {
  int Order[Count]={};
  int Cursor=0;
  constexpr void Open(int Live,int Pinned){
   int N=0;
   for(int Priority=0;Priority<3;++Priority)
    for(int I=0;I<Count;++I)
     if(((Live&Bit(I))?0:(Pinned==I+1?1:2))==Priority)Order[N++]=I;
   Cursor=0;
  }
  constexpr int Pick()const{return Order[Cursor];}
  constexpr bool Move(int DX,int DY){
   if(!DX&&!DY)return false;
   Cursor=(Count+Cursor+(DY?(DY>0?1:-1):(DX>0?Rows:-Rows)))%Count;
   return true;
  }
 };
 enum class EInput { Idle,Back,Leave,Browse,Pin };
 constexpr EInput Intent(bool Back,bool Leave,bool Browse,bool Pin){
  return Leave?EInput::Leave:Back?EInput::Back:Browse?EInput::Browse:Pin?EInput::Pin:EInput::Idle;
 }
}
