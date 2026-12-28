#pragma once

// Fifteen one-point nodes. Each column can reach the others through a bridge.
// Bits are saved by owner. Index order and the old columns must remain stable.
namespace FluxTalent
{
 enum EPage:int { Specialization,Operator,Weapon,Spell,Plate,Pages };
 constexpr int Width=3,Nodes=15,BaseBits=4095,All=32767,Limit=10,Finishes=All^BaseBits;
 constexpr bool Page(int P){return P>=0&&P<Pages;}
 constexpr bool Cell(int N){return N>=0&&N<Nodes;}
 constexpr int Bit(int N){return Cell(N)?1<<N:0;}
 constexpr bool Has(int Bits,int N){return (Bits&Bit(N))!=0;}
 constexpr int Spent(int Bits){
  unsigned X=unsigned(Bits&All);
  X=X-((X>>1)&0x5555u);
  X=(X&0x3333u)+((X>>2)&0x3333u);
  X=(X+(X>>4))&0x0f0fu;
  return int((X+(X>>8))&31u);
 }
 constexpr int Gates[Pages][Limit]={
  {2,4,7,10,14,19,25,36,55,85},          // specialization level
  {0,1,2,3,4,6,8,10,14,20},              // operator shards, earned once for everyone
  {1,2,3,5,7,10,14,20,30,45},            // weapon MK
  {1,2,3,4,6,8,10,14,20,30},             // spell MK
  {1,1,2,2,3,4,5,6,8,10}                  // armor rank
 };
 constexpr int Budget(int P,int Value){
  if(!Page(P)||Value<0)return 0;
  int N=0;
  while(N<Limit&&Value>=Gates[P][N])++N;
  return N;
 }
 constexpr int Next(int P,int Value){
  const int N=Budget(P,Value);
  return Page(P)&&Value>=0&&N<Limit?Gates[P][N]:-1;
 }
 constexpr int Neighbors(int Column){return Column==1?5:2;}
 constexpr bool Ready(int Bits,int N){
  if(!Cell(N))return false;
  const int C=N%3;
  if(N<3)return true;
  if(N<6)return (Bits&(Neighbors(C)|Bit(C)))!=0;
  if(N<9)return (Has(Bits,3+C)&&(Bits&Neighbors(C))!=0)||
                (Has(Bits,C)&&(Bits&(Neighbors(C)<<3))!=0);
  if(N<12)return Has(Bits,3+C)&&(Bits&((Neighbors(C)|Bit(C))<<6))!=0;
  return Has(Bits,C+6)&&Has(Bits,C+9)&&Spent(Bits&BaseBits)>=7&&!(Bits&Finishes&~Bit(N));
 }
 constexpr int Clean(int Bits,int Allowance){
  if(Bits<0||Bits>All||Allowance<=0)return 0;
  int Out=0;
  for(int I=0;I<Nodes&&Allowance>0;I++)if(Has(Bits,I)&&Ready(Out,I)){
   Out|=Bit(I);--Allowance;
  }
  return Out;
 }
 constexpr int Refund(int Bits,int N){
  return !Has(Bits,N)?Bits:Clean(Bits&~Bit(N),Limit);
 }
 constexpr int Shift(int N,int DX,int DY){
  return ((N/3+DY+5)%5)*3+((N%3+DX+3)%3);
 }
 // Each recommendation is a whole legal example, including the two
 // off-lane investments that unlock the selected capstone.
 constexpr int Routes[3][Limit]={
  {0,3,1,6,9,4,7,12,2,10},
  {1,4,0,7,10,3,6,13,2,9},
  {2,5,1,8,11,4,7,14,0,10}
 };
 constexpr int Recipe(int Lane,int Allowance){
  int Bits=0;
  if(Lane>=0&&Lane<3)for(int J=0;J<Limit&&J<Allowance;++J)Bits|=Bit(Routes[Lane][J]);
  return Bits;
 }
 struct FRoute
 {
  int Bits=0,Added=0,Removed=0;
  bool Fits=false;
 };
 // Search subsets of the twelve basic nodes only when selection changes.
 // Preserve every investment except the old capstone when replacing it.
 inline FRoute Route(int Current,int N,int Allowance){
  if(!Cell(N)||Allowance<0||Allowance>Limit||Clean(Current,Allowance)!=Current)return {};
  if(Has(Current,N)){
   const int Less=Refund(Current,N);
   return {Less,0,Spent(Current^Less),true};
  }
  const int Base=N>=12?Current&BaseBits:Current;
  const int Must=Base|Bit(N);
  int Best=0,Need=Nodes+1,Score=-1;
  const int Preference=Recipe(N%3,Limit);
  const int Free=BaseBits&~Must;
  for(int Add=0;;Add=(Add-Free)&Free){
   const int Choice=Must|Add;
   const int Count=Spent(Choice);
   const int Points=Spent(Choice&Preference);
   if((Count<Need||(Count==Need&&Points>Score))&&Clean(Choice,Nodes)==Choice){
    Best=Choice;Need=Count;Score=Points;
    if(!Add)break;
   }
   if(Add==Free)break;
  }
  return {Best,Spent(Best&~Current),Spent(Current&~Best),Best!=0&&Need<=Allowance};
 }
 // This is a transaction for one owner, not a replacement for live profile data.
 // Changing weapons or companions invalidates a pending apply.
 struct FPlan
 {
  int PageId=-1,Subject=-1,Original=0,Draft=0,Last=0,Allowance=0;
  bool Undoable=false;
  void Start(int P,int I,int Bits,int Points){
   PageId=P;Subject=I;Original=Draft=Last=Bits;Allowance=Points;Undoable=false;
  }
  bool Dirty()const{return Original!=Draft;}
  bool CanApply(int P,int I,int Current,int Points)const{
   return Page(P)&&P==PageId&&I==Subject&&I>=0&&Original==Current&&Points==Allowance&&
    Points>=0&&Points<=Limit&&Dirty()&&Clean(Draft,Points)==Draft;
  }
  bool Set(int Bits){
   if(Draft==Bits||Clean(Bits,Allowance)!=Bits)return false;
   Last=Draft;Draft=Bits;Undoable=true;return true;
  }
  bool Undo(){
   if(!Undoable)return false;
   const int Temp=Draft;Draft=Last;Last=Temp;return true;
  }
 };
}
