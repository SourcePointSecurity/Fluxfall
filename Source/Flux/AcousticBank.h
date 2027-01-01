#pragma once

// Game-thread only. Keep sample selection independent from loot, camera and spread RNG.
namespace FluxAcoustic
{
 constexpr int OperatorFirst=1726,CallingFirst=1804,AtelierFirst=2096,RainFirst=2412,HighcourtFirst=2423;
 constexpr int ShoreArmsFirst=2600,WeatherFirst=2750,ShorePetFirst=2774,ShoreBladeFirst=2814,ShoreOperatorFirst=2900;
 constexpr int ShoreCallingFirst=3000,ShoreChainFirst=ShoreCallingFirst+24*4;
 constexpr int Total=ShoreChainFirst+72*2;
 static_assert(ShoreOperatorFirst+12*3<=ShoreCallingFirst&&Total==3240);
 static_assert(HighcourtFirst+36*4<=ShoreArmsFirst&&ShoreArmsFirst+34*4<=WeatherFirst&&
   WeatherFirst+24==ShorePetFirst&&ShorePetFirst+10*4==ShoreBladeFirst&&ShoreBladeFirst+60<=ShoreOperatorFirst);
 constexpr int PartnerFirst=1660,MechFirst=1680,CapeFirst=1710;
 constexpr int CrownFirst=1612,RuneFirst=1636;
 constexpr int LegacyFirst=1540,MantleFirst=1552,SaltFirst=1568,VerseFirst=1584,FieldFirst=1600;
 constexpr int ArchFirst=1472,EdgeFirst=1496,EvolutionFirst=1512,HeartFirst=1528;
 constexpr int WingFirst=1444,DuetFirst=1449,CoastFirst=1454,IslandFirst=1460;
 constexpr int PathMove=1434,PathApply=1435,PathReady=1436,PathCast=1437,PathBlocked=1438,PathFinish=1439;
 constexpr int UiSuggest=1440,UiRank=1441,UiPin=1442,UiBack=1443;
 // Wildlife kit, in FluxLife::EKind order. Steps are arrival, tell, attack.
 constexpr int Fauna(int Kind,int Step)
 {
  return Kind>=1&&Kind<=5&&Step>=0&&Step<3?1417+3*(Kind-1)+Step:-1;
 }
 constexpr int Morph(int Kind){return Kind==4?1432:Kind==5?1433:-1;}
 constexpr int Navigation=959;
 constexpr int Hard=1048,Deck=1052,Snow=1056,Water=1060,Dash=1064;
 constexpr int Library[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,19,20,21,22,23,24,25,34,35,38,39,40,41,364,371,412,415,886,889,892,895,928,932,936,940};
 constexpr int Size=sizeof(Library)/sizeof(Library[0]);
 static_assert(962+2*Size==Hard&&Dash+4==1068&&Fauna(1,0)==1417&&
   Fauna(5,2)+1==Morph(4)&&Morph(5)+1==PathMove&&PathFinish+1==UiSuggest&&UiBack+1==WingFirst&&WingFirst+5==DuetFirst&&DuetFirst+5==CoastFirst&&CoastFirst+6==IslandFirst&&IslandFirst+12==ArchFirst&&
   ArchFirst+24==EdgeFirst&&EdgeFirst+16==EvolutionFirst&&EvolutionFirst+16==HeartFirst&&HeartFirst+12==LegacyFirst&&
   LegacyFirst+12==MantleFirst&&MantleFirst+16==SaltFirst&&SaltFirst+16==VerseFirst&&
   VerseFirst+16==FieldFirst&&FieldFirst+12==CrownFirst&&CrownFirst+24==RuneFirst&&RuneFirst+24==PartnerFirst&&
   PartnerFirst+20==MechFirst&&MechFirst+30==CapeFirst&&CapeFirst+16==OperatorFirst&&
   OperatorFirst+26*3==CallingFirst&&CallingFirst+73*4==AtelierFirst&&
   AtelierFirst+67*4+12*4==RainFirst&&RainFirst+11==HighcourtFirst);
 constexpr int Variant(int Id,int Index)
 {
  if(Index<=0)return Id;
  if(Id==Navigation)return Id+Index%3;
  if(Id>=Hard&&Id<=Dash&&Id%4==0)return Id+Index%4;
  for(int T=0;T<Size;++T)if(Library[T]==Id)return 962+2*T+(Index-1)%2;
  return Id;
 }
 constexpr float Gap(int Id)
 {
  return Id==7?.045f:Id==8?.078f:Id==9?.090f:Id==13?.088f:Id==14?.052f:
   Id==Navigation?.036f:Id==PathMove?.045f:Id==PathBlocked?.16f:Id==16?.15f:Id==931||Id==935||Id==939||Id==943?.075f:0.f;
 }
 struct FSequence
 {
  unsigned State=0x615d341u;
  unsigned char Last[Total]{};
  float Until[Total]{};
  void Reset(){*this=FSequence{};}
  int Choose(int Id,float Now)
  {
   if(Id<0||Id>=Total)return -1;
   const float Quiet=Gap(Id);
   if(Quiet>0&&Until[Id]>Now)return -1;
   Until[Id]=Now+Quiet;
   State=State*1664525u+1013904223u;
   const int Count=Id>=Hard&&Id<=Dash&&Id%4==0?4:3;
   const int Index=Last[Id]?(Last[Id]+int((State>>17)%(Count-1)))%Count:0;
   Last[Id]=static_cast<unsigned char>(Index+1);
   return Variant(Id,Index);
  }
 };
 struct FStride
 {
  float Distance=0,Guard=0;
  bool Advance(float Dt,float Speed,bool Ground,bool Sprint,bool Aiming)
  {
   if(!(Dt>0))return false;
   Guard=Guard>Dt?Guard-Dt:0.f;
   if(!Ground||Speed<85.f){Distance=0;return false;}
   const float Length=Aiming?146.f:Sprint?233.f:181.f;
   // Ignore teleports and skipped frames. Never catch up by spamming footsteps.
   Distance+=(Dt<.075f?Dt:.075f)*(Speed<1230.f?Speed:1230.f);
   if(Distance<Length||Guard>0)return false;
   Distance-=Length;
   if(Distance>Length)Distance=0;
   Guard=.155f;
   return true;
  }
 };
}
