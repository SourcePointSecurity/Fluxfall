#pragma once

class UFluxSave;
class AHUD;
class UCanvas;

namespace Heirloom
{
 // Keep the saved ID stable. Zero means no insignia.
 constexpr int Count=12,Columns=4,Models=134;
 struct FRecord
 {
  int Have[Count]{},Need[Count]{};
  int Earned=0,Next=0;
  bool CanWear(int Id)const{return Id>0&&Id<=Count&&Have[Id-1]>=Need[Id-1];}
  int Validate(int Id)const{return CanWear(Id)?Id:0;}
  bool Toggle(int Id,int& Current)const
  {
   if(!CanWear(Id))return false;
   Current=Current==Id?0:Id;
   return true;
  }
  void Add(int Index,int Actual,int Goal)
  {
   Need[Index]=Goal;
   Have[Index]=Actual<0?0:(Actual>Goal?Goal:Actual);
   if(Have[Index]>=Goal){++Earned;return;}
   // Nearest percentage, then the earliest card in reading order.
   if(!Next||Have[Index]*Need[Next-1]>Have[Next-1]*Goal)Next=Index+1;
  }
 };
 constexpr int Move(int Id,int X,int Y)
 {
  const int I=Id-1;
  return Y?1+(I+Y*Columns+Count)%Count:1+I/Columns*Columns+(I%Columns+X+Columns)%Columns;
 }
 inline int Repair(int Bits,int Wave,int CacheWave,int Mask,int CaseSector,bool Strongbox)
 {
  if(Bits<0||Bits>7)return 4;
  if(!(Bits&4)){
   // Import only once, before RepairCase turns invalid offers into spent ones.
   if(Wave>0&&CacheWave==Wave&&Mask>0&&Mask<=255)Bits|=1;
   if(Wave>=2&&CaseSector==Wave&&Strongbox)Bits|=2;
  }
  return Bits|4;
 }
 FRecord Inspect(const UFluxSave& P);
 void Badge(AHUD& H,int Id,float X,float Y,float Radius,bool Lit=true);
 void Draw(AHUD& H,UCanvas& C,const FRecord& Stats,int Id,int Worn);
}
