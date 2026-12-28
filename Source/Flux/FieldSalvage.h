#pragma once
#include "ArmorRules.h"
namespace FieldSalvage
{
 constexpr int Overflow=-2;
 // Rotate the starting point without advancing the loot or map random streams.
 inline int Deposit(int* Rack,int Kills,int Seed,int& Order)
 {
  using namespace UndertowPlate;
  if(!Rack||Kills<=0||Kills%18)return -1;
  const int Start=int((unsigned(Seed)+unsigned(Kills/18)*7u)%unsigned(Count));
  for(int Pass=0;Pass<2;++Pass){
   for(int I=0;I<Count;++I){
    const int Id=(Start+I)%Count;
    if(Rack[Id]>=Need[Cap]||(!Pass&&Rack[Id]>0))continue;
    Rack[Id]=Clean(Rack[Id])+1;
    if(Order==Id&&Rack[Id]>=Need[Cap])Order=-1;
    return Id;
   }
  }
  return Overflow;
 }
}
