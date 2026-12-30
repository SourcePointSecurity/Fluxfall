#include "Bench.h"
#include "Progress.h"

void FFluxBench::Repair(const UFluxSave& P)
{
 using namespace BenchRules;
 Collection.SetNumZeroed(Inventory);
 Charms.SetNumZeroed(Keepsakes::Count);
 for(auto& C:Charms)if(C>Tiers)C=0;
 if(!Charms[0])Charms[0]=1;
 Assembled.SetNumZeroed(P.GunCount());
 Drawings.SetNumZeroed(P.GunCount()*Plans);
 Spares=FMath::Clamp(Spares,0,MaxParts);Receipts=FMath::Clamp(Receipts,0,1000000000);
 for(int K=0;K<Inventory;++K){
  if(Collection[K]>Tiers)Collection[K]=0;
  // Old profiles and new operators start with exactly the same twenty
  // basics. New hardware drops independently from the first engagement.
  if(K<OldCount&&K%Items<2&&!Collection[K])Collection[K]=1;
 }
 TrimTarget(false);
 for(int Gun=0;Gun<Assembled.Num();Gun++){
  if(Assembled[Gun]&&!CanFit(P,Gun,Assembled[Gun]))Assembled[Gun]=0;
  for(int Page=0;Page<Plans;++Page){
   auto& V=Drawings[Gun*Plans+Page];
   if(V<0||(V>0&&!CanFit(P,Gun,V-1)))V=0;
  }
 }
}
int FFluxBench::CharmsFound()const
{
 int Count=0;
 for(uint8 T:Charms)Count+=T&&T<=BenchRules::Tiers;
 return Count;
}
int FFluxBench::TrackedSlot()const
{
 using namespace BenchRules;
 static_assert(Keepsakes::Count==Items);
 return TargetSlot(Tracked);
}
int FFluxBench::TrackedPart()const
{
 return TrackedSlot()==INDEX_NONE?0:Tracked%BenchRules::Items+1;
}
int FFluxBench::Goal()const
{
 return TrackedSlot()==BenchRules::Charm?Keepsakes::Goal:BenchRules::TrackGoal;
}
int FFluxBench::Need(int Slot,int Item)const
{
 using namespace BenchRules;
 const int T=Tier(Slot,Item);
 if(Slot==Charm)return FMath::Max(Keepsakes::Gate(Item),GradeLevel(T?T+1:Keepsakes::Base(Item)));
 return NextLevel(Item,T);
}
void FFluxBench::TrimTarget(bool Restart)
{
 using namespace BenchRules;
 if(Loan||TrackedSlot()<0||Tier(TrackedSlot(),TrackedPart())>=Tiers){
  Tracked=INDEX_NONE;Tracker=0;
 }else Tracker=(Restart||Tracker<0||Tracker>=Goal())?0:Tracker;
}
bool FFluxBench::Track(int Slot,int Item)
{
 using namespace BenchRules;
 if(Loan||!Collectible(Slot,Item)||Collection.Num()!=Inventory||Charms.Num()!=Keepsakes::Count||Tier(Slot,Item)>=Tiers)return false;
 const int K=Key(Slot,Item);
 Tracked=Tracked==K?INDEX_NONE:K;Tracker=0;
 return true;
}
int FFluxBench::TrackLevel()const
{
 using namespace BenchRules;
 return TrackedSlot()>=0?Need(TrackedSlot(),TrackedPart()):0;
}
void FFluxBench::Range()
{
 Loan=true;TrimTarget(true);Charms.Init(BenchRules::Tiers,Keepsakes::Count);Spares=BenchRules::MaxParts;Collection.Init(BenchRules::Tiers,BenchRules::Inventory);
}
int FFluxBench::Tier(int Slot,int Item)const
{
 using namespace BenchRules;
 if(!Valid(Slot,Item)||!Item)return 0;
 if(Slot==Charm)return Charms.IsValidIndex(Item-1)&&Charms[Item-1]<=Tiers?Charms[Item-1]:0;
 if(Slot>=Functional)return 1;
 const int K=Index(Slot,Item);
 return Collection.IsValidIndex(K)&&Collection[K]<=Tiers?Collection[K]:0;
}
int FFluxBench::Total()const
{
 int N=0;
 for(const uint8 T:Collection)N+=T>0&&T<=BenchRules::Tiers;
 return N;
}
int FFluxBench::Capacity(const UFluxSave& P,int Gun)const
{
 return Loan?BenchRules::Cap:BenchRules::Capacity(P.GunLevel(Gun),P.Rarity(Gun));
}
bool FFluxBench::CanFit(const UFluxSave& P,int Gun,int64 Code)const
{
 using namespace BenchRules;
 if(!Assembled.IsValidIndex(Gun)||!P.Owned.Contains(Gun)||!Shape(Code)||Spend(Code)>Capacity(P,Gun))return false;
 if(Read(Code,Charm)&&!Tier(Charm,Read(Code,Charm)))return false;
 for(int S=0;S<Functional;++S){
  const int I=Read(Code,S);
  if(I&&!Tier(S,I))return false;
 }
 return true;
}
bool FFluxBench::Fit(const UFluxSave& P,int Gun,int64 Code)
{
 if(!CanFit(P,Gun,Code))return false;
 Assembled[Gun]=Code;
 return true;
}
int64 FFluxBench::Pattern(int Gun,int Page)const
{
 if(Page<0||Page>=BenchRules::Plans||!Assembled.IsValidIndex(Gun))return INDEX_NONE;
 const int I=Gun*BenchRules::Plans+Page;
 return Drawings.IsValidIndex(I)&&Drawings[I]>0?Drawings[I]-1:INDEX_NONE;
}
bool FFluxBench::Record(const UFluxSave& P,int Gun,int Page,int64 Code)
{
 if(Page<0||Page>=BenchRules::Plans||!CanFit(P,Gun,Code))return false;
 const int I=Gun*BenchRules::Plans+Page;
 if(!Drawings.IsValidIndex(I))return false;
 Drawings[I]=Code+1;
 return true;
}
int FFluxBench::Price(int Slot,int Item)const
{
 if(!BenchRules::Collectible(Slot,Item))return 0;
 const int C=BenchRules::Cost(Tier(Slot,Item),Item);
 return Slot==BenchRules::Charm?2*C:C;
}
bool FFluxBench::Craft(int Level,int Slot,int Item)
{
 using namespace BenchRules;
 const int Debit=Price(Slot,Item);
 if(Debit<=0||Debit>Spares||Level<Need(Slot,Item)||Collection.Num()!=Inventory||Charms.Num()!=Keepsakes::Count)return false;
 auto& T=Slot==Charm?Charms[Item-1]:Collection[Index(Slot,Item)];
 const int Next=T?T+1:Slot==Charm?Keepsakes::Base(Item):GradeFloor(Item);
 if(Next>GradeCap(Level)||Next>Tiers)return false;
 T=uint8(Next);Spares-=Debit;
 if(Tracked==Key(Slot,Item))TrimTarget(true);
 return true;
}
void FFluxBench::ClaimCharm(FPartFind& Drop,const UFluxSave& P,int Seed,bool Due)
{
 using namespace BenchRules;
 if(Charms.Num()!=Keepsakes::Count)return;
 const int Max=GradeCap(P.Level);
 int Item=0,Best=-1;
 // Side awards never replace a normal attachment. Prefer discoveries,
 // then older variations. Loot RNG is independent from enemy generation.
 for(int Id=1;Id<=Keepsakes::Count;++Id){
  if(P.Level<Keepsakes::Gate(Id))continue;
  const int T=Tier(Charm,Id);
  const int Score=int(Noise(unsigned(Seed)+984u,P.Kills,Id)%64)+(!T?600:0)+(Max-T)*64;
  if(Score>Best){Best=Score;Item=Id;}
 }
 if(Due)Item=TrackedPart();
 if(!Keepsakes::Valid(Item))return;
 auto& Have=Charms[Item-1];
 const int Find=FMath::Min(Max,FMath::Max(Keepsakes::Base(Item),int(Have)+1));
 Drop.Charm=Item;Drop.Previous=Have;
 Have=uint8(FMath::Max(int(Have),Find));
 Drop.Rank=Have;
 if(Tracked==Key(Charm,Item)&&Have>Drop.Previous){Drop.Tracked=true;TrimTarget(true);}
 if(Drop.Previous==Have)Drop.Salvage=FMath::Min(MaxParts-Spares,Drop.Salvage+Scraps(Have));
}
FPartFind FFluxBench::Claim(const UFluxSave& P,int Seed,bool Major,bool Officer)
{
 using namespace BenchRules;
 FPartFind Drop;
 if(Loan||Collection.Num()!=Inventory||(!Major&&!Officer&&!Drops(P.Kills)))return Drop;
 const int Limit=GradeCap(P.Level);
 const int Start=Noise(Seed,P.Kills,Receipts)%Inventory;
 const int Quality=Noise(Seed,P.Kills,271)%100;
 int Best=-1;
 // A guaranteed discovery every third pickup or on a major win when eligible.
 // Lesser pulls still favor parts below the current tier and give spare springs.
 const bool PreferMissing=Major||Receipts%3==0;
 for(int J=0;J<Inventory;J++){
  const int K=(Start+J*37)%Inventory,I=K%Items+1;
  if(P.Level<Unlock(I))continue;
  const int Grade=Collection[K];
  const int Score=int(Noise(Seed,P.Kills,K)%96)+(!Grade?(PreferMissing?300:12):0)
   +(Grade<Limit?22:0)+(Major?GradeFloor(I)*12:0);
  if(Score>Best){Drop.Index=K;Best=Score;}
 }
 // A pin never downgrades loot or bypasses a rank gate. Progress counts
 // eligible part events only. A natural upgrade starts the next streak.
 TrimTarget(false);
 const bool Ready=Tracked>=0&&P.Level>=TrackLevel();
 const bool Promise=Ready&&(Major||++Tracker>=Goal());
 const bool Due=Promise&&TrackedSlot()!=Charm;
 const bool TokenDue=Promise&&TrackedSlot()==Charm;
 if(Due)Drop.Index=Index(TrackedSlot(),TrackedPart());
 if(Drop.Index<0)return Drop;
 auto& Grade=Collection[Drop.Index];
 Drop.Old=Grade;
 const int Base=GradeFloor(Drop.Index%Items+1);
 const int Roll=Quality<3?6:Quality<10?5:Quality<24?4:Quality<48?3:Quality<77?2:1;
 const int Floor=Due?FMath::Max(Base,Drop.Old+1):Base;
 const int Find=FMath::Clamp(Major?FMath::Max(Limit-1,Roll+1):Roll,Floor,Limit);
 Grade=uint8(FMath::Max(Find,int(Grade)));
 Drop.Tier=Grade;
 Drop.Tracked=Tracked==Key(Drop.Index/Items,Drop.Index%Items+1)&&Drop.Higher();
 if(Drop.Tracked)TrimTarget(true);
 Drop.Salvage=(Major?4:1)+(Drop.Old>0?Scraps(Find):0);
 Drop.Salvage=FMath::Min(MaxParts-Spares,Drop.Salvage);
 if(Major||TokenDue||Receipts%10==9)ClaimCharm(Drop,P,Seed,TokenDue);
 Spares+=Drop.Salvage;
 Receipts=FMath::Min(1000000000,Receipts+1);
 return Drop;
}
BenchRules::FStats FFluxBench::Evaluate(int64 Code) const
{
 using namespace BenchRules;
 FStats Mods;
 if(Code>0){
  for(int S=0;S<Functional;++S){
   const int I=Read(Code,S);
   if(I>0&&I<=Items){
    const int Quality=Tier(S,I);
    if(Quality)Mods.Add(Guide[S][I-1],Quality);
   }
  }
 }
 return Mods;
}
