#include "SpellEvolutionSwitch.h"
#if FLUX_SPELL_EVOLUTIONS
#include "Progress.h"
#include "SpellEvolutionRules.h"

static_assert(SpellEvo::Schools==UFluxSave::SchoolCount);

int32 UFluxSave::EvolutionMK(int32 SchoolId)const
{
 if(!SpellEvo::Valid(SchoolId)||!Spellbooks.IsValidIndex(SchoolId))return 0;
 // A range loan can try a complete build. It never writes XP into a
 // campaign record just to preview a late-school form.
 return Bench.Loan?FMath::Max(SpellEvo::MaxMK,SpellMK(SchoolId)):SpellMK(SchoolId);
}
int32 UFluxSave::EvolutionCode(int32 SchoolId)const
{
 if(!SpellEvo::Valid(SchoolId)||!Spellbooks.IsValidIndex(SchoolId))return 0;
 return SpellEvo::Clean(Spellbooks[SchoolId].Evolution,EvolutionMK(SchoolId));
}
bool UFluxSave::SetEvolution(int32 SchoolId,int32 Code)
{
 if(ReadOnly()||!SpellEvo::Valid(SchoolId)||!Spellbooks.IsValidIndex(SchoolId)||
    !SpellEvo::Legal(Code,EvolutionMK(SchoolId)))return false;
 Spellbooks[SchoolId].Evolution=Code;
 return true;
}
#endif
