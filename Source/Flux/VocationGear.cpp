#include "Progress.h"
#include "VocationTalents.h"
#include "HighwaterBook.h"

static_assert(FluxMastery::Models==Highwater::ModelCount);
void UFluxSave::ApplyClass(int32 Item,FFluxSkills& Info)const
{
 namespace M=FluxMastery;
 using S=FluxTalents::EStat;
 const int Id=Calling(),Grade=ClassRank(Id);
 const auto V=CallingBuild();
 if(!V&&Grade==1)return;
 // Training values are validated at the save and editor boundaries.
 // Traverse only the nine fixed passive slots for a stat-line query.
 int Stat[int(S::Count)]={};
 const bool On=Vocation.PoweredId==Id;
 if(V)for(int Row=0;Row<=(On?4:2);Row+=2){
  for(int Col=0;Col<3;++Col){
   const int N=Row*3+Col;
   const int R=FluxClasses::Rank(V,N);
   if(!R)continue;
   const auto& T=FluxTalents::Node(Id,N);
   Stat[int(T.Stat)]+=T.Bonus(R);
  }
 }
 auto Fraction=[&](S Key){return .01f*FMath::Min(FluxTalents::Limit(Key),Stat[int(Key)]);};
 Info.Power*=1+Fraction(S::Gun);
 if(M::Gun(Id,Gun(Item).Model))Info.Power*=1+.01f*M::Affinity(Grade);
 Info.Interval/=1+Fraction(S::Rate);
 Info.Spread*=1-Fraction(S::Accuracy);
 Info.Incoming*=1-Fraction(S::Armor);
 if(M::Armor(Id,Plate))Info.Incoming*=1-.01f*M::Protection(Grade);
 Info.Speed*=1+Fraction(S::Speed);
}
float UFluxSave::ClassEdgePower(int32 Item)const
{
 const int Id=Calling();
 const int Strike=FluxTalents::Stat(Id,CallingBuild(),FluxTalents::EStat::Strike,Vocation.PoweredId==Id);
 const int Match=FluxMastery::Edge(Id,EdgeLaw::Family(Item))?FluxMastery::Affinity(ClassRank(Id)):0;
 return (1+.01f*Strike)*(1+.01f*Match);
}
