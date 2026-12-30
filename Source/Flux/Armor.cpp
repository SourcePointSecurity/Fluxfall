#include "Armor.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"

void UFluxSave::RepairArmor()
{
 using namespace UndertowPlate;
 Attire.Repair(Kills);
 PlateStock.SetNumZeroed(Count);
 for(auto& Pieces:PlateStock)Pieces=Clean(Pieces);
 PlateStock[Reef]=FMath::Max(PlateStock[Reef],1);
 if(!Valid(Plate)||!PlateRank(Plate))Plate=INDEX_NONE;
 if(!CanFit(Plate,Lining,PlateRank(Plate)))Lining=0;
 if(!Valid(PlateOrder)||PlateStock[PlateOrder]>=Need[Cap])PlateOrder=INDEX_NONE;
 if(PlateWave>Wave||PlateWave<0)PlateWave=0;
 if(PlatePhase<0||PlatePhase>2)PlatePhase=0;
}

int32 UFluxSave::PlateRank(int32 Id) const
{
 return UndertowPlate::Valid(Id)&&PlateStock.IsValidIndex(Id)?UndertowPlate::Rank(PlateStock[Id],Level):0;
}

bool UFluxSave::FitPlate(int32 Id,int32 Style)
{
 if(!UndertowPlate::CanFit(Id,Style,PlateRank(Id)))return false;
 Plate=Id;Lining=Style;return true;
}

bool UFluxSave::BuyPlate(int32 Id,const UndertowPlate::FQuote& Bid)
{
 if(!PlateStock.IsValidIndex(Id)||!Bid.Purchase(Id,Level,PlateStock[Id],Alloy))return false;
 if(PlateOrder==Id&&PlateStock[Id]>=UndertowPlate::Need[UndertowPlate::Cap])PlateOrder=INDEX_NONE;
 return true;
}

UndertowPlate::FFind UFluxSave::ClaimPlate(bool Practice)
{
 using namespace UndertowPlate;
 if(Practice||Wave<=0||PlateWave>=Wave||PlateStock.Num()!=Count)return {};
 auto Item=Choose(PlateStock.GetData(),CampaignSeed,Wave,PlateOrder,PlatePhase);
 PlateWave=Wave;
 PlatePhase=PlatePhase>=2?0:PlatePhase+1;
 auto Deposit=[&](int Id,int Amount){
  if(!Valid(Id))return;
  auto& Value=PlateStock[Id];Value=Clean(Clean(Value)+Amount);
  if(PlateOrder==Id&&Value>=Need[Cap])PlateOrder=INDEX_NONE;
 };
 Deposit(Item.Item,Item.Amount);
 Deposit(Item.BonusItem,1);
 const int32 Old=Alloy;
 GrantAlloy(Item.Extra);
 Item.Extra=Alloy-Old;
 return Item;
}

const TCHAR* FFluxArmor::Name(int32 Id)
{
 static const TCHAR* Names[]={TEXT("Reef"),TEXT("Skiff"),TEXT("Lantern"),TEXT("Ballast"),TEXT("Tideslip"),TEXT("Foundry"),
  TEXT("Harrier"),TEXT("Accord"),TEXT("Cinder"),TEXT("Orbit")};
 static_assert(UE_ARRAY_COUNT(Names)==UndertowPlate::Count);
 return UndertowPlate::Valid(Id)?Names[Id]:TEXT("None");
}
const TCHAR* FFluxArmor::StyleName(int32 Id,int32 Pick)
{
 static const TCHAR* Styles[][2]={
  {TEXT("Shallows"),TEXT("Breaker")},{TEXT("Rudder"),TEXT("Hull")},
  {TEXT("Long glow"),TEXT("Hot wick")},{TEXT("Gimbal"),TEXT("Anchor")},
  {TEXT("Riptide"),TEXT("Ice wall")},{TEXT("Bellows"),TEXT("Crucible")},
  {TEXT("Perch"),TEXT("Talon")},{TEXT("Chorus"),TEXT("Unison")},
  {TEXT("Kiln"),TEXT("Slipstream")},{TEXT("Wide arc"),TEXT("Eclipse")}};
 static_assert(UE_ARRAY_COUNT(Styles)==UndertowPlate::Count);
 return UndertowPlate::Valid(Id)&&Pick>0&&Pick<=2?Styles[Id][Pick-1]:TEXT("Standard");
}
FString FFluxArmor::Summary(const UFluxSave& P)
{
 return P.Plate<0?TEXT("No armor"):FString::Printf(TEXT("%s %d   /   %s"),Name(P.Plate),P.PlateRank(P.Plate),StyleName(P.Plate,P.Lining));
}
FLinearColor FFluxArmor::Tint(int32 Id)
{
 static const FLinearColor Palette[]={
  {.14f,.96f,.78f},{1,.42f,.12f},{.72f,.5f,1},{1,.75f,.19f},{.33f,.78f,1},{1,.32f,.29f},
  {1,.74f,.5f},{.16f,1,.91f},{1,.42f,.18f},{.43f,.61f,1}};
 static_assert(UE_ARRAY_COUNT(Palette)==UndertowPlate::Count);
 return UndertowPlate::Valid(Id)?Palette[Id]:FLinearColor(.53f,.66f,.75f);
}
UndertowPlate::FStats FFluxArmor::Stats(const UFluxSave& P)
{
 auto S=UndertowPlate::Build(P.Plate,P.Lining,P.PlateRank(P.Plate));
 FluxTalent::Armor(P,S);
 return S;
}

void FFluxArmor::Advance(AField& F)
{
 if(!F.P||F.Practice||F.Proof.Active)return;
 auto& P=*F.P;
 const auto Drop=P.ClaimPlate(false);
 if(Drop.Item<0){
  if(Drop.Extra)Receipt=FString::Printf(TEXT("ARMOR COMPLETE     /     +%d ALLOY"),Drop.Extra);
  return;
 }
 const int32 Id=Drop.Item,Previous=P.PlateStock[Id]-Drop.Amount;
 const int32 OldRank=UndertowPlate::Rank(Previous,P.Level),Now=P.PlateRank(Id);
 const TCHAR* Label=OldRank==0?TEXT("NEW ARMOR"):OldRank<Now?TEXT("RANK UP"):Drop.Focused?TEXT("ORDER"):TEXT("ARMOR");
 Receipt=FString::Printf(TEXT("%s    /    %s R%d    +%d PART%s"),Label,Name(Id),Now,Drop.Amount,Drop.Amount>1?TEXT("S"):TEXT(""));
 if(Drop.BonusItem>=0)Receipt+=FString::Printf(TEXT("    +1 %s"),Name(Drop.BonusItem));
 else Receipt+=TEXT("    /    CREW > LS or O");
 if(Drop.Extra)Receipt+=FString::Printf(TEXT("    +%d ALLOY"),Drop.Extra);
 if(OldRank<Now)FluxSound(F.GetWorld(),91);
}

void FFluxArmor::Update(AField& F,float Dt)
{
 if(!F.P||F.Proof.Active)return;
 if(F.P->Plate<0){Cool=Decay(Cool,Dt);return;}
 Step(Stats(*F.P),Dt,F.Aim,float(F.GetVelocity().Size2D()),F.GetCharacterMovement()->IsMovingOnGround(),F.P->MaxHP());
}

void FFluxArmor::Cue(AField& F,UndertowPlate::EEvent Reason,int32 Loaded)
{
 if(!F.P||F.Proof.Active||F.Dead||F.Clear||F.P->Plate<0)return;
 const int32 Before=Serial;
 React(Stats(*F.P),{Reason,F.HP,F.P->MaxHP(),0,false,Loaded,F.P->Magazine()});
 if(Before==Serial)return;
 FluxTalent::Activated(F,FluxTalent::Plate,F.P->Plate);
 FluxSound(F.GetWorld(),90);
 // A brief ground ring follows a dash or a reserve charge. The HUD carries
 // the same signal in first person, including for players who disable audio.
 F.Flare(F.GetActorLocation()-FVector(0,0,91),Tint(F.P->Plate),42,.31f,2,4.3f,true);
}

float FFluxArmor::Intercept(AField& F,float Incoming,bool Broken)
{
 if(!F.P||F.Proof.Active)return Incoming;
 Incoming*=F.P->Attire.Current.Reduce(FluxAttire::Guard);
 if(F.P->Plate<0)return Incoming;
 const int32 Before=Serial;
 const float Block=React(Stats(*F.P),{UndertowPlate::EEvent::Impact,F.HP,F.P->MaxHP(),Incoming,Broken,F.Ammo,F.P->Magazine()});
 if(Before!=Serial)FluxTalent::Activated(F,FluxTalent::Plate,F.P->Plate);
 if(Before!=Serial||(Block>0&&Current.Reserve==0&&Life<=0))FluxSound(F.GetWorld(),89);
 return FMath::Max(0.f,Incoming-Block);
}
