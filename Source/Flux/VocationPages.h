#pragma once
#include "VocationRules.h"

namespace CallingPages
{
 namespace C=FluxClasses;
 inline constexpr int Across=4,Down=6,TabY=83,TabH=27,TabWidth=142;
 inline constexpr const char* Names[]={"Origins","Elements","Weapons","Allies and craft","High Seas"};
 constexpr int TabLeft(int Sheet){return 48+153*Sheet;}
 static_assert(Across*Down==C::PageSize&&C::Pages==sizeof(Names)/sizeof(*Names));
 constexpr int Page(int Id){return C::Valid(Id)?Id/C::PageSize:-1;}
 constexpr int Cell(int Id){return C::Valid(Id)?Id%C::PageSize:-1;}
 constexpr int Top(int Id){return 117+84*(Cell(Id)/Across);}
 constexpr int Left(int Id){return 48+191*(Cell(Id)%Across);}
 constexpr int Start(int Id){return C::Valid(Id)?Page(Id)*C::PageSize:0;}
 constexpr int On(int Id,int Sheet){
  return !C::Valid(Id)||Sheet<0||Sheet>=C::Pages?-1:Sheet*C::PageSize+Cell(Id);
 }
 constexpr int Turn(int Id,int Steps){
  return C::Valid(Id)?On(Id,(Page(Id)+C::Pages+Steps%C::Pages)%C::Pages):-1;
 }
 constexpr bool Visible(int Id,int Candidate){return C::Valid(Id)&&Page(Id)==Page(Candidate);}
 constexpr bool Audit(){
  for(int P=0;P<C::Pages;++P)if(TabLeft(P)<48||TabLeft(P)+TabWidth>802||(P&&TabLeft(P-1)+TabWidth>=TabLeft(P)))return false;
  if(Turn(-1,1)>=0||Turn(C::Count,-1)>=0||On(0,-1)>=0||On(0,C::Pages)>=0)return false;
  for(int Id=0;Id<C::Count;++Id){
   if(Turn(Turn(Id,-1),1)!=Id||Turn(Turn(Id,1),-1)!=Id||Turn(Id,C::Pages)!=Id)return false;
   if(Left(Id)<48||Left(Id)+181>802||Top(Id)<117||Top(Id)+74>611)return false;
   int Cards=0;
   for(int Candidate=Start(Id);Candidate<Start(Id)+C::PageSize;++Candidate)if(Visible(Id,Candidate)){
    if(Cell(Candidate)!=Candidate-Start(Id))return false;
    ++Cards;
   }
   if(Cards!=C::PageSize)return false;
   for(int P=0;P<C::Pages;++P)if(Page(On(Id,P))!=P||Cell(On(Id,P))!=Cell(Id))return false;
  }
  return true;
 }
 static_assert(Audit());
}
