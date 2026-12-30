#include "GunLegacySwitch.h"
#if FLUX_GUN_LEGACY
#include "Progress.h"
#include "GunLegacy.h"

void UFluxSave::RepairGunLegacies()
{
 const int Count=GunCount();
 MasteryPaths.SetNumZeroed(Count);
 // Neutralize unattainable entries before a later drop could activate
 // one. A bad ID or a shorter saved catalog cannot shift another gun.
 TBitArray<> Present(false,Count);
 for(int Id:Owned)if(Id>=0&&Id<Count)Present[Id]=true;
 for(int Id=0;Id<Count;++Id)if(MasteryPaths[Id]){
  MasteryPaths[Id]=Present[Id]?uint8(GunLegacy::Clean(MasteryPaths[Id],LegacyMK(Id))):0;
 }
}

int32 UFluxSave::LegacyMK(int32 GunId)const
{
 if(GunId<0||GunId>=GunCount()||!GunXP.IsValidIndex(GunId))return 0;
 const int Raw=GunLevel(GunId);
 // The range already marks its disposable copy with this transient flag.
 // No practice bonus ever writes a fabricated XP value.
 return Bench.Loan?FMath::Max(GunLegacy::TopMK,Raw):Raw;
}

int32 UFluxSave::LegacyCode(int32 GunId)const
{
 if(!MasteryPaths.IsValidIndex(GunId)||!MasteryPaths[GunId])return 0;
 if(GunId>=GunCount()||!Owned.Contains(GunId))return 0;
 return GunLegacy::Clean(MasteryPaths[GunId],LegacyMK(GunId));
}

bool UFluxSave::SetLegacy(int32 GunId,int32 Word)
{
 if(ReadOnly()||GunId<0||GunId>=GunCount()||!GunXP.IsValidIndex(GunId)||
  !Owned.Contains(GunId)||!GunLegacy::Allowed(Word,LegacyMK(GunId)))return false;
 if(MasteryPaths.Num()!=GunCount())RepairGunLegacies();
 MasteryPaths[GunId]=uint8(Word);
 return true;
}

GunLegacy::FKit GunLegacy::Build(const UFluxSave& P,int Id,int Word,int EffectiveMK)
{
 if(Id<0||Id>=P.GunCount()||!Valid(Word)||EffectiveMK<1)return {};
 const auto& Item=P.Gun(Id);
 return {Word,EffectiveMK,Item.Model,P.MagazineFor(Id),P.IntervalFor(Id)};
}
#endif
