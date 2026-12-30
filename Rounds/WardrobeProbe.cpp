// C++17, compile with /I Source/Flux. No engine, profiles or save files.
#include "WardrobeRules.h"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <vector>
namespace W=FluxWardrobe;
struct Slots : std::vector<unsigned char> {
 using std::vector<unsigned char>::vector;
 void SetNumZeroed(int Count){resize(Count,0);}
 bool IsValidIndex(int Id)const{return Id>=0&&Id<int(size());}
};
static int Tests=0;
static void Check(bool OK,const char* Name){
 ++Tests;
 if(!OK){std::cerr<<"Outfit probe failed "<<Name<<"\n";std::exit(1);}
}
int main(){
 std::set<std::string> looks;
 for(int id=0;id<W::Count;++id){
  const auto& item=W::Livery[id];
  Check(looks.insert(item.Name).second,"duplicate finish");
  Check(item.Relief>.5f&&item.Relief<2.f&&item.Repeat>=12.f&&item.Repeat<=36.f,"physical repeat");
  Check(item.Base!=item.Print&&item.Print!=item.Foil&&item.Base!=item.Foil,"pigment channels");
  Check(std::string(item.Name).size()<=15&&std::string(item.Motif).size()<=18,"menu fit");
  Check(W::Cycle(W::Cycle(id,-1),1)==id,"reverse browse");
  Check(W::Cycle(W::Cycle(id,1),-1)==id,"forward browse");
  Check(W::Cycle(id,0)==id,"both buttons held");
 }
 for(int length:{0,1,11,22,23,44,120}){
  Slots ids(length);
  for(int i=0;i<length;++i)ids[i]=static_cast<unsigned char>(i%9);
  Slots snapshot=ids;
  W::Repair(ids);
  Check(int(ids.size())==Crew::Count,"normalize");
  for(int hero=0;hero<Crew::Count;++hero){
   const int saved=snapshot.IsValidIndex(hero)?W::Safe(snapshot[hero]):int(W::Standard);
   Check(W::Read(ids,hero)==saved,"preserve earned items");
  }
  snapshot=ids;W::Repair(ids);Check(snapshot==ids,"repair idempotent");
 }
 for(int hero=-2;hero<Crew::Count+2;++hero)for(int value=-2;value<=256;++value){
  Slots state(Crew::Count,5),original=state;
  const bool valid=Crew::Valid(hero)&&W::Valid(value);
  bool changed=W::Equip(state,hero,value);
  Check(changed==(valid&&value!=5),"confirmed edit");
  if(!changed)Check(original==state,"invalid or duplicate edit");
  for(int j=-1;j<=Crew::Count;++j){
   int expected=Crew::Valid(j)?(valid&&j==hero?value:5):0;
   Check(W::Read(state,j)==expected,"independent pilot");
  }
 }
 Slots slots[30];
 for(int i=0;i<30;++i)W::Equip(slots[i],i%Crew::Count,i%6+1);
 for(int i=0;i<30;++i){
  for(int j=0;j<Crew::Count;++j)Check(W::Read(slots[i],j)==(j==i%Crew::Count?i%6+1:0),"profile isolation");
 }
 std::cout<<"Wardrobe PASS checks="<<Tests<<" pilots="<<Crew::Count<<" looks="<<W::Count<<" profiles=30\n";
 return 0;
}

