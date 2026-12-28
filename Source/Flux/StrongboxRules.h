#pragma once

// Independent of input device, actors, profiles and the loot random stream.
namespace GalleryCase
{
 constexpr int None=-1,Claimed=-2,Limit=2147483647;
 constexpr int First=2;
 constexpr unsigned Mix(unsigned X)
 {
  X^=X>>16;X*=0x7feb352dU;X^=X>>15;X*=0x846ca68bU;return X^(X>>16);
 }
 constexpr unsigned Seed(int Campaign,int Wave){return Mix(unsigned(Campaign)^(unsigned(Wave)*0x45649ca9U)^0x635f890bU);}
 constexpr int Sat(int Base,int Increment){return Base>Limit-Increment?Limit:Base+Increment;}
 constexpr bool Active(int Sector,int Wave,int Id,int Count){return Wave>=First&&Sector==Wave&&Id>=0&&Id<Count;}
 constexpr int Bucket(bool Owned,bool Known,bool Pinned,bool Held,bool Pending)
 {
  if(!Owned)return Known?(Pending?3:5):(Pending?4:6);
  return Held?0:Pinned?2:1;
 }
 struct FPick {
  int Id=None,Priority=-1;
  unsigned Score=0;
  void Consider(int I,unsigned Key,int Rank){
   const unsigned Roll=Mix(unsigned(I)^Key);
   if(Rank>Priority||(Rank==Priority&&Roll>Score)){Priority=Rank;Score=Roll;Id=I;}
  }
 };
 struct FValues {
  int Grade=0,Primary=0,Secondary=0,A=0,B=0,Item=1,XP=0,Alloy=0;
  bool Same(const FValues& O)const{
   return Grade==O.Grade&&Primary==O.Primary&&Secondary==O.Secondary&&A==O.A&&B==O.B&&Item==O.Item&&XP==O.XP&&Alloy==O.Alloy;
  }
 };
 struct FQuote {
  int Wave=0,Slot=None,Id=None,Held=None,Effective=None,Level=0;
  bool Owned=false;
  FValues Before,After;
  bool Valid()const{return Wave>=First&&Slot>=0&&Slot<=1&&Id>=0&&Held>=0&&(!Owned||!After.Same(Before));}
  bool Same(const FQuote& O)const{
   return Wave==O.Wave&&Slot==O.Slot&&Id==O.Id&&Held==O.Held&&Effective==O.Effective&&
          Level==O.Level&&Owned==O.Owned&&Before.Same(O.Before)&&After.Same(O.After);
  }
 };
 constexpr int Raise(int Old,int Target,int Cap){return Old>=Cap?Old:Target>Cap?Cap:Target;}
 inline FValues Price(FValues Old,unsigned Key,int Slot,int Level,bool Owned,int GradeFloor)
 {
  // No serial advance. Only a truly blank roll receives its original pair.
  if(Slot<0||Slot>1||Level<1||Level>100000000||Old.Grade<0||Old.Grade>11||
     Old.A<0||Old.A>(Old.Grade>9?8+2*Old.Grade:26)||Old.B<0||Old.B>(Old.Grade>9?8+2*Old.Grade:26)||Old.XP<0||Old.Alloy<0||GradeFloor<0||GradeFloor>11)return Old;
  FValues V=Old;
  if(!Owned){
   const int Base=Level>=180?5:Level>=60?4:Level>=15?3:2;
   V.Grade=Base>GradeFloor?Base:GradeFloor;
  }
  const int Cap=5+2*V.Grade+(Level>=45?3:Level/15);
  if(!V.A){
   V.Primary=int(Mix(Key)%8);
   V.Secondary=(V.Primary+1+int(Mix(Key^83U)%7))%8;
  }
  if(!Owned){
   V.A=Cap-1-int(Mix(Key^127U)%4);
   V.B=Cap-2-int(Mix(Key^359U)%3);
  }else if(Slot==0){
   // A late collection still gets a meaningful find. Target the weaker of
   // the two existing traits and add an alloy stipend for the next forge.
   if(V.Grade>=2&&V.B<V.A)V.B=Raise(V.B,V.B+2,Cap);
   else V.A=Raise(V.A,V.A+2,Cap);
   V.Alloy=Sat(Old.Alloy,Level<30?9:18);
   V.XP=Sat(Old.XP,60);
  }else{
   V.A=Raise(V.A,V.A+1,Cap);
   if(V.Grade>=2)V.B=Raise(V.B,V.B+1,Cap);
   const bool AtCap=V.A==Old.A&&V.B==Old.B;
   V.XP=Sat(Old.XP,Level<30?90:Level<180?160:240);
   if(AtCap||V.XP==Old.XP)V.Alloy=Sat(Old.Alloy,Level<30?6:12);
  }
  if(V.Item<Level)V.Item=Level;
  return V;
 }
 // Require a neutral preview, then a fresh, continuous aim hold.
 struct FHold {
  int Hover=None;
  float Still=0,Time=0;
  bool Armed=false,Pressing=false;
  static constexpr float Need=.85f;
  void Stop(){*this=FHold{};}
  bool Step(int Choice,bool Down,bool Safe,float Dt){
   if(Choice<0||Choice>1||!Safe||Dt<=0||Dt>.125f){Stop();return false;}
   if(Choice!=Hover){Stop();Hover=Choice;}
   if(!Down){
    if(Pressing){Still=0;Armed=false;}
    Pressing=false;Time=0;
    Still+=Dt;
    if(Still+.00001f>=.16f)Armed=true;
    return false;
   }
   if(!Armed){Still=0;return false;}
   Pressing=true;Time+=Dt;
   if(Time+.00001f<Need)return false;
   Stop();return true;
  }
 };
 // Gallery shell ordinals 0 to 9. A tram is too narrow to display both trays.
 struct FAnchor {double X,Y,Angle;};
 constexpr FAnchor Points[]={
  {-550,392,0},{496,-608,90},{-1578,-511,0},{1448,-1606,90},{1448,-1606,90},
  {-1570,504,0},{2336,-1630,90},{1099,-1598,90},{3082,-1640,90},{2257,-663,90}};
}
