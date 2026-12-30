#include "Salvage.h"
#include "SalvageRules.h"
#include "Progress.h"

namespace FluxRequestData
{
 using FRows=TArray<FluxRequests::FCandidate,TInlineAllocator<Arsenal::End>>;
 static FRows Read(const UFluxSave& P)
 {
  FRows Rows;
  for(int32 Id=0;Id<P.GunCount();++Id){
   const auto& G=P.Gun(Id);
   Rows.Add({G.Model,P.JourneyId==1&&AuroraBook::Zone(Id)>=0&&!P.CanFind(Id)?MAX_int32:G.Unlock,P.GunLevel(Id),P.Owned.Contains(Id),P.Roll(Id).Favorite});
  }
  return Rows;
 }
 static bool Valid(const UFluxSave& P,int32 Id)
 {
  return Id>=0&&Id<P.GunCount()&&(P.CanFind(Id)||(P.Level==1&&Id==4));
 }
 static bool ValidCards(const UFluxSave& P,const TArray<int32>& Cards)
 {
  if(Cards.Num()!=3)return false;
  for(int32 I=0;I<3;++I){
   if(!Valid(P,Cards[I]))return false;
   for(int32 J=0;J<I;++J)if(P.Gun(Cards[J]).Model==P.Gun(Cards[I]).Model)return false;
  }
  return true;
 }
}

void FSalvageBook::Repair(const UFluxSave& P)
{
 JustFilled=false;
 if(Sector<1||Sector>P.Wave||!FluxRequestData::ValidCards(P,Cards)){Sector=0;Cards.Reset();}
 Paid=FMath::Clamp(Paid,0,P.Wave);
 if(!Paid||!P.Owned.Contains(Received))Received=INDEX_NONE;
 if(Paid==P.Wave||!FluxRequestData::Valid(P,Pending))Pending=INDEX_NONE;
}
void FSalvageBook::Begin(const UFluxSave& P,bool Practice)
{
 Enabled=!Practice;JustFilled=false;
 if(!Enabled)return;
 Repair(P);
 if(Sector==P.Wave)return;
 const auto Rows=FluxRequestData::Read(P);
 const auto Deck=FluxRequests::Deal(Rows,Rows.Num(),P.Level,P.Wave,uint32(P.CampaignSeed),P.Equipped);
 Sector=P.Wave;
 Cards.Reset(3);
 for(int32 Id:Deck.Ids)Cards.Add(Id);
}
bool FSalvageBook::OpenFor(const UFluxSave& P)const
{
 return Enabled&&Sector>0&&P.Wave==Sector&&Paid<Sector&&Cards.Num()==3;
}
bool FSalvageBook::Select(const UFluxSave& P,int32 Row)
{
 if(!OpenFor(P))return false;
 if(Row!=INDEX_NONE&&(!Cards.IsValidIndex(Row)||!FluxRequestData::Valid(P,Cards[Row])))return false;
 const int32 Choice=Row==INDEX_NONE?INDEX_NONE:Cards[Row];
 if(Choice==Pending)return false;
 Pending=Choice;
 return true;
}
bool FSalvageBook::Silver(const UFluxSave& P,int32 Id)
{
 // A paid Silver or Gold mark unlocks a choice, never an item or an
 // additional draw. Do not inherit the LV 1 card's future reservation.
 if(!OpenFor(P)||P.ReadOnly()||P.Bench.Loan||P.TrailPaid()<2||
    Id==Pending||Id<0||Id>=P.GunCount()||!P.Rolls.IsValidIndex(Id)||!P.CanFind(Id))return false;
 if(P.Owned.Contains(Id)){
  if(Id!=P.Equipped&&!P.Roll(Id).Favorite)return false;
  // A completed level bracket can pursue a favorite. Recheck the live
  // pool here even if the view was built before a promotion or pickup.
  for(int32 K=0;K<P.GunCount();++K)
   if(!P.Owned.Contains(K)&&P.CanFind(K))return false;
 }
 Pending=Id;
 return true;
}
void FSalvageBook::Route(const UFluxSave& P,int32 PoolSize,int32 Guaranteed,int32& Pick,bool& NewItem)
{
 // Chapter chests roll immediately after Advance, still in the old sector.
 // No input or new board is allowed during that transition.
 if(!Enabled||Pending<0||Paid>=Sector||Sector<1||(P.Wave!=Sector&&P.Wave-1!=Sector)||
    !FluxRequestData::Valid(P,Pending))return;
 const bool Owned=P.Owned.Contains(Pending);
 const int32 Focus=P.Owned.Contains(P.FocusGun)?P.FocusGun:INDEX_NONE;
 const FluxRequests::FAttempt Try{true,false,Owned,NewItem,P.Level,P.Gun(Pending).Unlock,Pending,Guaranteed,
                                   PoolSize,P.Owned.Num(),Focus,P.FocusProgress};
 const auto Gate=FluxRequests::Gate(Try);
 if(Gate==FluxRequests::EGate::Focus&&Owned){
  // Requesting an upgrade intentionally routes this find to the duplicate
  // path. Let the forge receive its third find, then honor this order on
  // the next eligible roll instead of waiting on a random duplicate.
  Pick=Focus;NewItem=false;return;
 }
 if(Gate!=FluxRequests::EGate::Ready)return;
 Paid=Sector;
 Pick=Received=Pending;
 // A carried request may predate this board. Reflect it on the receipt,
 // leaving the other two models distinct and the unrevealed rolls alone.
 if(Cards.Num()==3&&!Cards.Contains(Received)){
  const int32 Same=Cards.IndexOfByPredicate([&](int32 Id){return P.Gun(Id).Model==P.Gun(Received).Model;});
  Cards[Same>=0?Same:0]=Received;
 }
 Pending=INDEX_NONE;
 NewItem=!Owned;
 JustFilled=true;
}

FString FSalvageBook::Reason(const UFluxSave& P,int32 Id)const
{
 using namespace FluxRequests;
 if(Paid==P.Wave)return TEXT("New choices next sector");
 if(!FluxRequestData::Valid(P,Id))return TEXT("No gun selected");
 const auto Rows=FluxRequestData::Read(P);
 int32 Missing=0,Last=INDEX_NONE;
 for(int32 I=0;I<Rows.Num();++I){
  if(!Rows[I].Owned&&Rows[I].Unlock<=P.Level){++Missing;Last=I;}
 }
 const int32 First=Introduction(Rows,P.Level);
 const int32 Focus=P.Owned.Contains(P.FocusGun)?P.FocusGun:INDEX_NONE;
 const bool NewPossible=Missing>0;
 const FAttempt Try{Enabled,Paid==P.Wave,Rows[Id].Owned,NewPossible,P.Level,Rows[Id].Unlock,Id,First,
                     Missing,P.Owned.Num(),Focus,P.FocusProgress};
 switch(Gate(Try)){
  case EGate::Locked:return FString::Printf(TEXT("Reserve now   /   unlocks at LV %d"),P.Gun(Id).Unlock);
  case EGate::Introduction:return FString::Printf(TEXT("After %s intro"),P.Gun(First).Name);
  case EGate::LastDiscovery:return FString::Printf(TEXT("After %s unlock"),P.Gun(Last).Name);
  case EGate::FirstDiscovery:return TEXT("After first new gun");
  case EGate::Focus:return FString::Printf(TEXT("After %s focus"),P.Gun(Focus).Name);
  case EGate::Ready:
   if(First==Id)return TEXT("Next elite   /   guaranteed intro");
   if(Missing==1&&Last==Id)return TEXT("Next elite   /   guaranteed unlock");
   if(Focus>=0&&P.FocusProgress==2&&Id!=Focus&&P.Owned.Num()>2)return TEXT("Ready unless focus comes due");
   return TEXT("Ready for next elite");
  default:return TEXT("Campaign only");
 }
}
