#include "Attire.h"

bool FFluxAttire::Ready()const
{
 return Worn.Num()==FluxAttire::Places&&Stock.Num()==FluxAttire::Count&&
  Dye.Num()==FluxAttire::Count&&Skills.Num()==FluxAttire::Count&&Earned.Num()==FluxAttire::Count;
}
int32 FFluxAttire::At(int32 Slot)const
{
 if(!Worn.IsValidIndex(Slot))return INDEX_NONE;
 const int32 Id=FluxAttire::ReadWear(Slot,Worn[Slot]);
 return FluxAttire::Fits(Slot,Id)&&Tier(Id)>=0?Id:INDEX_NONE;
}
int32 FFluxAttire::Tier(int32 Id)const
{
 return Stock.IsValidIndex(Id)&&Stock[Id]<=FluxAttire::Tiers?Stock[Id]-1:INDEX_NONE;
}
int32 FFluxAttire::Experience(int32 Id)const{return Earned.IsValidIndex(Id)?Earned[Id]:0;}
int32 FFluxAttire::Paint(int32 Id)const{return Dye.IsValidIndex(Id)?Dye[Id]:0;}
int32 FFluxAttire::Code(int32 Id)const{return Skills.IsValidIndex(Id)?Skills[Id]:0;}
int32 FFluxAttire::Where(int32 Id)const{
 if(FluxAttire::Valid(Id))for(int I=0;I<FluxAttire::Places;++I)if(At(I)==Id)return I;
 return INDEX_NONE;
}
int32 FFluxAttire::Count()const
{
 int N=0;
 for(int I=0;I<Stock.Num();++I)N+=int(Tier(I)>=0);
 return N;
}
int32 FFluxAttire::Price(int32 Id,int32 Level)const
{
 const int32 Next=Tier(Id)+1;
 return !Ready()||Level<1||Next>FluxAttire::LevelCap(Level)?0:FluxAttire::Cost(Id,Next);
}
int32 FFluxAttire::Strength(int32 Id)const
{
 return Tier(Id)<0?0:1+10*Tier(Id)+FluxAttire::Level(Experience(Id))+FluxAttire::Spent(Code(Id));
}
void FFluxAttire::Repair(int32 Kills)
{
 namespace A=FluxAttire;
 const bool Legacy=Stock.IsEmpty();
 Mantle=Legacy?0:VictoryMantles::Safe(Mantle);
 MantleMove=Legacy?0:VictoryMantles::Safe(MantleMove);
 Worn.SetNumZeroed(A::Places);
 Stock.SetNumZeroed(A::Count);Dye.SetNumZeroed(A::Count);
 Skills.SetNumZeroed(A::Count);Earned.SetNumZeroed(A::Count);
 Paid=Legacy?FMath::Max(0,Kills):FMath::Clamp(Paid,0,FMath::Max(0,Kills));
 // Starter pieces live in the bag. Loading a previous release never
 // auto-equips anything or changes its health, damage or class choices.
 constexpr int32 Starter[]={0,3,2,7,0,0,2,3,1,4,1,5,5,6};
 static_assert(UE_ARRAY_COUNT(Starter)==A::Body);
 for(int32 Slot=0;Slot<A::Body;++Slot){
  auto& Piece=Stock[A::Item(Slot,Starter[Slot])];
  if(Piece==0||Piece>A::Tiers)Piece=1;
 }
 for(int32 I=0;I<4;++I){
  auto& Band=Stock[A::FirstRing+I];
  if(Band==0||Band>A::Tiers)Band=1;
 }
 for(int32 I=0;I<A::Count;++I){
  if(Stock[I]>A::Tiers)Stock[I]=0;
  if(!Stock[I]||Dye[I]>=A::Dyes)Dye[I]=0;
  Earned[I]=Stock[I]?FMath::Clamp(Earned[I],0,int(A::XP[A::MaxLevel-1])):0;
  if(!Stock[I]||!A::Legal(Skills[I],A::Limit(Earned[I])))Skills[I]=0;
 }
 for(int32 I=0;I<A::Places;++I){
  const int32 Id=At(I);
  if(Id<0||Where(Id)!=I)Worn[I]=0;
 }
 Update();
}
void FFluxAttire::Range()
{
 namespace A=FluxAttire;
 if(!Ready())Repair(0);
 Stock.Init(A::Tiers,A::Count);
 Earned.Init(A::XP[A::MaxLevel-1],A::Count);
 Update();
}
bool FFluxAttire::Purchase(int32 Id,int32 Level,int32 Expected,int32& Alloy)
{
 const int32 Cost=Price(Id,Level);
 if(Cost<=0||Expected!=Cost||Alloy<Cost||!Stock.IsValidIndex(Id))return false;
 Alloy-=Cost;++Stock[Id];Update();return true;
}
bool FFluxAttire::Set(int32 Slot,int32 Id,int32 Color,int32 V)
{
 namespace A=FluxAttire;
 if(!Ready()||!A::LocationOK(Slot))return false;
 if(Id==INDEX_NONE){
  if(Color||V)return false;
  Worn[Slot]=0;Update();return true;
 }
 if(!A::Fits(Slot,Id)||Tier(Id)<0||Color<0||Color>=A::Dyes||!A::Legal(V,A::Limit(Earned[Id])))return false;
 // Moving one band never creates a copy. The old slot becomes empty.
 const int32 Old=Where(Id);
 if(Old>=0)Worn[Old]=0;
 Worn[Slot]=uint8(A::Wear(Id));Skills[Id]=uint8(V);Dye[Id]=uint8(Color);
 Update();return true;
}
void FFluxAttire::Export(TArray<int32>& Kit)const
{
 Kit.SetNumZeroed(FluxAttire::Places);
 for(int I=0;I<Kit.Num();++I){
  const int Id=At(I);
  Kit[I]=FluxAttire::Pack(Id,Paint(Id),Code(Id));
 }
}
bool FFluxAttire::Apply(const TArray<int32>& Kit)
{
 namespace A=FluxAttire;
 if(Kit.IsEmpty())return true;
 if(!Ready()||!A::ValidKit(Kit.GetData(),Kit.Num()))return false;
 for(int CodeValue:Kit)if(CodeValue){
  const int Id=A::Unpack(CodeValue);
  if(Tier(Id)<0||!A::Legal(A::Tree(CodeValue),A::Limit(Experience(Id))))return false;
 }
 for(int I=0;I<A::Places;++I){
  const int Id=A::Unpack(Kit[I]);
  Worn[I]=uint8(A::Wear(Id));
  if(Id>=0){Skills[Id]=A::Tree(Kit[I]);Dye[Id]=A::DyeOf(Kit[I]);}
 }
 Update();return true;
}
FluxAttire::FBenefits FFluxAttire::Preview(int32 Slot,int32 Id,int32 V)const
{
 namespace A=FluxAttire;
 A::FBenefits Result;
 for(int I=0;I<A::Places;++I){
  const int K=At(I);
  if(I!=Slot&&K>=0&&K!=Id)Result.Add(K,Tier(K),Experience(K),Code(K));
 }
 if(A::Fits(Slot,Id))Result.Add(Id,FMath::Max(Tier(Id),0),Experience(Id),V);
 return Result;
}
void FFluxAttire::Update(){Current=Preview(INDEX_NONE,INDEX_NONE,0);}
FluxAttire::FDrop FFluxAttire::Award(int32 Seed,int32 Kills,int32 Level,bool Major)
{
 namespace A=FluxAttire;
 A::FDrop Drop;
 if(!Ready()||Kills<=Paid||Level<=0)return Drop;
 Paid=Kills;
 const auto Train=[&](int32 Id,int32 Add){
  if(Tier(Id)<0)return;
  const int Previous=A::Level(Earned[Id]);
  const int Gain=FMath::Min(Add,A::XP[A::MaxLevel-1]-Earned[Id]);
  Earned[Id]+=Gain;
  Drop.Experience+=Gain;Drop.Ranks+=A::Level(Earned[Id])-Previous;
 };
 for(int I=0;I<A::Places;++I)Train(At(I),Major?38:5);
 if(A::Due(Kills,Major)){
  const unsigned Roll=A::Mix(unsigned(Seed)^A::Mix(unsigned(Kills)+0xe3d52f1au));
  int Id=int(Roll%A::Count);
  // Most early rewards fill unowned locations. A boss favours unexplored
  // designs until the collection is complete. No global RNG is consumed.
  if(Major||((Roll>>10)%5)<3){
   const int Stride=1+2*int((Roll>>21)%(A::Count/2));
   for(int N=0;N<A::Count&&Tier(Id)>=0;++N)Id=(Id+Stride)%A::Count;
  }
  const int Old=Tier(Id);
  const int Q=A::RollTier(A::Mix(Roll^0x8c89b5u),Level,Major);
  Drop.Id=Id;Drop.First=Old<0;Drop.Improved=Old>=0&&Q>Old;
  Stock[Id]=FMath::Max(Q,Old)+1;Drop.Tier=Tier(Id);
  if(!Drop.First)Train(Id,Major?132:68);
 }
 if(Drop.Ranks||Drop.Id>=0)Update();
 return Drop;
}
