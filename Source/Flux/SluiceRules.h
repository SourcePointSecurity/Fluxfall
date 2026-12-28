#pragma once

// Values are intentionally independent of UE clock, geometry and randomness.
namespace Canal
{
 constexpr int Cap=2147483647;
 constexpr double HoldTime=1.1;
 enum ELayer:int { Auto=0,Lower,Upper };
 enum EStation:int { Inlet=0,Gilded,Pearl };
 enum EState:int { Dry=0,Primed,GunPaid,BookPaid,Sealed };
 constexpr bool ValidSite(int I){return I>=Inlet&&I<=Pearl;}
 constexpr int FloorOf(int I){return I==Pearl?Upper:Lower;}
 constexpr int Layer(int Requested,bool High){return Requested==Lower||Requested==Upper?Requested:High?Upper:Lower;}
 constexpr int NextLayer(int Now){return Now==Auto?Lower:Now==Lower?Upper:Auto;}
 constexpr int NextPin(int State,int Pin)
 {
  return State==Dry?(Pin==Inlet?-1:Inlet):State==Primed?(Pin==Gilded?Pearl:Pin==Pearl?-1:Gilded):-1;
 }
 constexpr int Read(int Wave,int Stamp,int State)
 {
  if(Wave<=0||Stamp<0||Stamp>Wave)return Sealed;
  if(Stamp!=Wave)return Dry;
  return State>=Primed&&State<BookPaid+1?State:Sealed;
 }
 constexpr bool Open(int State,int Site)
 {
  return State==Dry?Site==Inlet:State==Primed&&(Site==Gilded||Site==Pearl);
 }
 constexpr int Grant(int Current,int Want,int Limit=Cap)
 {
  return Current<0||Current>=Limit||Want<1?0:Want<Limit-Current?Want:Limit-Current;
 }
 constexpr int Face(int Site,int MK)
 {
  const int Rank=MK<1?1:MK>15?15:MK;
  return Site==Pearl?(Rank>=13?200:70+10*Rank):Site==Gilded?(Rank>=15?450:160+20*Rank):0;
 }
 struct FQuote
 {
  int Wave=0,Site=-1,Id=-1,XP=0,MK=0,Rank=0,Grade=0;
  int Gain=0,Pages=0,Alloy=0,Sparks=0;
  bool operator==(const FQuote&) const=default;
  bool Valid()const{
   return Wave>0&&(Site==Inlet||((Site==Pearl||Site==Gilded)&&Id>=0&&MK>0&&
     (Gain||Pages||Alloy||Sparks||(Site==Pearl&&Grade<3))));
  }
  bool Converted()const{return Gain<Face(Site,MK)||(Site==Pearl&&Pages<4);}
  void Price(int CurrentAlloy,int CurrentSparks,int SparkCap)
  {
   if(Site!=Gilded&&Site!=Pearl)return;
   const int Want=Face(Site,MK);
   Gain=Grant(XP,Want);
   Pages=Site==Pearl?Grant(Rank,4):0;
   // Preserve duplicate value near integer limits. Normal builds never see
   // this conversion. No spending, wallet reset or overflow into negatives.
   const int Metal=(Site==Gilded?12:7*(4-Pages))+(Want-Gain+6)/7;
   Alloy=Grant(CurrentAlloy,Metal);
   Sparks=Grant(CurrentSparks,(Metal-Alloy+9)/10,SparkCap);
  }
 };
 struct FHold
 {
  FQuote Quote;
  double Progress=0;
  bool Armed=false;
  void Stop(){*this=FHold{};}
  bool Step(const FQuote& Shown,bool Aim,bool Safe,double Dt)
  {
   if(!Safe||!Shown.Valid()){Stop();return false;}
   if(!(Shown==Quote)){Stop();Quote=Shown;}
   // New presses require a neutral frame on this exact, current quote.
   if(!Aim){Progress=0;Armed=true;return false;}
   if(!Armed||!(Dt>0))return false;
   Progress+=Dt>.05?.05:Dt;
   if(Progress+.000001<HoldTime)return false;
   Stop();return true;
  }
 };
}
