#include "EdgeLocker.h"

void FFluxEdgeLocker::Repair()
{
 Stock.SetNumZeroed(EdgeLaw::Count);
 Tune.SetNumZeroed(EdgeLaw::Count);
 Forms.SetNumZeroed(EdgeLaw::Families);
 XP.SetNumZeroed(EdgeLaw::Families);
 Techniques.SetNumZeroed(EdgeLaw::Families);
 for(int I=0;I<EdgeLaw::Count;++I){
  Stock[I]=FMath::Clamp(Stock[I],int(EdgeLaw::Starter(I)),11);
  Tune[I]=Stock[I]?FMath::Clamp(Tune[I],0,EdgeLaw::MaxTune):0;
 }
 for(int I=0;I<EdgeLaw::Families;++I){
  XP[I]=FMath::Clamp(XP[I],0,EdgeLaw::MaxXP);
  Techniques[I]=EdgeArts::Repair(Techniques[I],XP[I]);
  if(!EdgeLaw::Legal(Forms[I])||EdgeLaw::Spent(Forms[I])>EdgeLaw::Points(XP[I]))Forms[I]=0;
 }
 if(!Owned(Equipped))Equipped=0;
 if(Layout<0||Layout>2)Layout=0;
}
int FFluxEdgeLocker::Total()const
{
 int Result=0;
 for(int Id=0;Id<EdgeLaw::Count;Id++)Result+=int(Owned(Id));
 return Result;
}
bool FFluxEdgeLocker::Equip(int Id)
{
 if(!Owned(Id))return false;
 Equipped=Id;return true;
}
bool FFluxEdgeLocker::SetArt(int Family,int Route)
{
 if(!Techniques.IsValidIndex(Family)||!EdgeArts::CanUse(Route,Marks(Family)))return false;
 Techniques[Family]=Route;
 return true;
}
bool FFluxEdgeLocker::Recall(int Id,int Code,int Art)
{
 if(Id==INDEX_NONE&&Code==INDEX_NONE)return Art==INDEX_NONE;
 const int F=EdgeLaw::Family(Id);
 if(!Owned(Id)||!Forms.IsValidIndex(F)||!EdgeLaw::Legal(Code)||EdgeLaw::Spent(Code)>EdgeLaw::Points(Marks(F)))return false;
 if(Art!=INDEX_NONE&&!SetArt(F,Art))return false;
 Equipped=Id;Forms[F]=Code;return true;
}
int FFluxEdgeLocker::Award(int Kills,int Level,int Seed,bool Major)
{
 if((!Major&&!EdgeLaw::Drop(Kills))||Stock.Num()!=EdgeLaw::Count)return INDEX_NONE;
 // Independent selection avoids perturbing gun drops, rolls and saved sector seeds.
 const int Base=EdgeLaw::Roll(unsigned(Seed),Kills,Major?250:53)%EdgeLaw::Count;
 int Best=-1,Score=-1;
 for(int I=0;I<EdgeLaw::Count;++I){
  const int Id=(Base+I*37)%EdgeLaw::Count;
  if(EdgeLaw::Lock(Id)>Level||Copies(Id)>=11)continue;
  const int Value=(!Owned(Id)?1000:0)+(Major?EdgeLaw::Grade(Id)*110:0)+(11-Copies(Id));
  if(Value>Score){Score=Value;Best=Id;}
 }
 if(Best>=0)++Stock[Best];
 return Best;
}
bool FFluxEdgeLocker::Adapt(int Id,int& Alloy)
{
 if(!Owned(Id)||!Tune.IsValidIndex(Id))return false;
 const int Need=EdgeLaw::Cost(Tune[Id]);
 if(Need<=0||Alloy<Need)return false;
 Alloy-=Need;++Tune[Id];return true;
}
bool FFluxEdgeLocker::Learn(int F,int Node)
{
 if(!Forms.IsValidIndex(F)||!EdgeLaw::Can(Forms[F],Node,Marks(F)))return false;
 Forms[F]=EdgeLaw::Train(Forms[F],Node,Marks(F));return true;
}
bool FFluxEdgeLocker::Gain(int Id,int Amount)
{
 const int F=EdgeLaw::Family(Id);
 if(Amount<1||!Owned(Id)||!XP.IsValidIndex(F))return false;
 const int Old=EdgeLaw::Points(XP[F]);
 XP[F]+=FMath::Min(Amount,EdgeLaw::MaxXP-XP[F]);
 return EdgeLaw::Points(XP[F])>Old;
}
EdgeLaw::FStats FFluxEdgeLocker::Stats(int Id,int Level)const
{
 const int F=EdgeLaw::Family(Id);
 return EdgeLaw::Sheet(Id,Level,Temper(Id),Copies(Id),Marks(F),Skill(F));
}
