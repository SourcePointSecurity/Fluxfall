#include "EstuaryBook.h"
#include <vector>
#include <array>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <climits>
using namespace EstuaryBook;
template<class T> struct Items : std::vector<T> {
 bool IsValidIndex(int I) const {return I>=0&&size_t(I)<this->size();}
 void SetNumZeroed(int N){this->resize(size_t(N));}
 bool Contains(int I)const{return std::find(this->begin(),this->end(),I)!=this->end();}
};
struct Piece{int Quality=0;};
struct Item{int Model,Pellets; float Spread,Interval;int Unlock;};
struct Save{
 int JourneyId=1,CampaignSeed=191,EstuaryStamp=0,EstuaryCycle=0,EstuaryPaid=0,
  EstuaryGold=0,EstuaryViews=0,EstuaryFinds=0,EstuaryParcel=0,EstuaryGun=-1,
  EstuaryPlus=0,Equipped=0,Level=1;
 Items<int> EstuaryWins,EstuaryHero,GunXP,Owned;
 Items<Piece> Rolls;
 static constexpr int GunCount(){return 448;}
 static Item Gun(int Id){
  return {Id%53,Id%3==0?3:1,.7f,Id%3==1?.1f:.25f,1+Id/4};
 }
 bool CanFind(int Id)const{return Id>=0&&Id<448&&Id<433&&Gun(Id).Unlock<=Level;}
 Save(){Owned.push_back(0);Owned.push_back(1);Rolls.SetNumZeroed(448);GunXP.SetNumZeroed(448);}
};
int main(){
 int runs=0,chests=0,found=0;
 for(const int Top:{1,59,60,89,90,179,180,299,300,499,500,5000})
 for(int Hard=0;Hard<8;++Hard)
 for(int Special=0;Special<8;++Special){
  std::array<int,3> Order={0,1,2};
  do{
   ++runs;
   Save P;P.Level=Top;P.CampaignSeed=runs+51;Repair(P);
   for(int I:Order){
    assert(!Fresh(P));
    auto T=Enter(P,I);assert(T.Match(P)&&Focus(P,I)==T.Id&&T.Id<433);
    FAward A;
    assert(!Pay(P,T,A)&&Lock(P,T,(Hard&Bit(I))!=0)&&!Lock(P,T,false));
    assert(Enter(P,(I+1)%3).Area<0);
    Save Retry=P;Repair(Retry);
    assert(T.Cash(Retry)&&Parcel(Retry).Cash(Retry)&&!Fresh(Retry));
    ++Retry.CampaignSeed;Repair(Retry);assert(!T.Cash(Retry)&&!Ready(Retry));
    --Retry.CampaignSeed;assert(!T.Cash(Retry));
    if(Special&Bit(I)){
     assert(Find(P,I,true)&&!Find(P,I,true)&&!Album(P,I));
     for(int J=0;J<2;++J)assert(Find(P,2*I+J,false)&&!Find(P,2*I+J,false));
     assert(Album(P,I));++found;
    }
    assert(Pay(P,T,A)&&!Pay(P,T,A)&&!Ready(P));
    assert(A.Area==I&&A.Gun==T.Id&&A.Hard==bool(Hard&Bit(I))&&A.Special==bool(Special&Bit(I)));
    assert(A.Grade>=3&&A.Grade<=11&&!(A.Grade>9&&Top<500)&&!(A.Grade>5&&Top==1));
    if(A.Final)assert(A.Complete==(Hard==7));
    if(A.Complete&&Top>=500)assert(A.Grade==(A.Special?11:10));
    if(!A.Owned)P.Owned.push_back(A.Gun);
    P.Rolls[T.Id].Quality=A.Grade;Repair(P);
    assert(Victories(P,I)==1&&Heroic(P,I)==int(A.Hard)&&!Lock(P,T,false));++chests;
   }
   assert(P.EstuaryPaid==7&&P.EstuaryGold==Hard&&P.EstuaryViews==Special);
   auto Wrong=Enter(P,Order[0]);assert(!Wrong.Match(P));
   assert(Fresh(P)&&P.EstuaryPaid==0&&P.EstuaryGold==0&&P.EstuaryViews==Special&&P.EstuaryCycle==2);
   auto Early=Enter(P,Order[0]);++P.EstuaryCycle;assert(!Lock(P,Early,true));
  }while(std::next_permutation(Order.begin(),Order.end()));
 }
 for(int Bad:{INT_MIN,-255,-1,0,4,8,63,255,Ceiling,INT_MAX}){
  Save P;Repair(P);auto T=Enter(P,1);assert(Lock(P,T,true));P.EstuaryParcel=Bad;
  Repair(P);assert(!Ready(P));
  P.EstuaryPaid=Bad;P.EstuaryGold=Bad;P.EstuaryCycle=Bad;P.EstuaryViews=Bad;P.EstuaryFinds=Bad;
  P.EstuaryWins[0]=Bad;P.EstuaryHero[0]=Bad;Repair(P);
  assert(P.EstuaryCycle>0&&P.EstuaryCycle<=Ceiling&&Bits(P.EstuaryPaid)&&Bits(P.EstuaryGold)&&
   Bits(P.EstuaryViews)&&P.EstuaryFinds>=0&&P.EstuaryFinds<=63);
 }
 for(int Mode:{0,2}){Save P;P.JourneyId=Mode;Repair(P);assert(P.EstuaryCycle==0&&Enter(P,0).Area==-1&&!Fresh(P)&&!Find(P,1,false));}
 Save Max;Max.EstuaryCycle=Ceiling;Max.EstuaryPaid=7;assert(Fresh(Max)&&Max.EstuaryCycle==1);
 std::printf("PASS %d circuits, %d chests with stale/duplicate/seed checks, %d complete albums, all orderings\n",runs,chests,found);
}
