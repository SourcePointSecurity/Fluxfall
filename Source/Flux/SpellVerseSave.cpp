#include "SpellVerse.h"
#if FLUX_SPELL_VERSES
#include "Progress.h"
#include "Bonds.h"

static_assert(FluxVerses::Schools==UFluxSave::SchoolCount);

int32 UFluxSave::VerseMK(int32 SchoolId)const
{
 if(!FluxVerses::School(SchoolId)||!Spellbooks.IsValidIndex(SchoolId))return 0;
 return FluxVerses::Rank(SpellMK(SchoolId),Bench.Loan);
}
int32 UFluxSave::VerseChoice(int32 SchoolId)const
{
 if(!FluxVerses::School(SchoolId)||!Spellbooks.IsValidIndex(SchoolId))return 0;
 return FluxVerses::Clean(Spellbooks[SchoolId].Incantation,VerseMK(SchoolId));
}
bool UFluxSave::SetVerse(int32 SchoolId,int32 Form)
{
 if(ReadOnly()||!FluxVerses::School(SchoolId)||!Spellbooks.IsValidIndex(SchoolId)||
    !FluxVerses::Allowed(Form,VerseMK(SchoolId)))return false;
 Spellbooks[SchoolId].Incantation=Form;
 return true;
}

namespace FluxVerses
{
 FPlan Plan(const UFluxSave& P,int Id,int Form,int MK)
 {
  if(!School(Id)||!Valid(Form)||!Form)return {};
  const auto S=P.Spell(Id);
  return {Id,Form,MK,{S.Damage,S.Radius,S.Interval,S.Duration,S.Reach,S.Pull,
          S.Count,S.Mode,S.Form,S.Gift,S.Focused}};
 }
 FString Label(const UFluxSave& P,int Id)
 {
  if(!School(Id))return TEXT("Unbound");
  if(P.VerseChoice(Id))return FString(ANSI_TO_TCHAR(Page(Id).Name));
  return Id==3?FCompanionMenu::FormName(P.WolfForm()):P.SpellName(Id);
 }
 FString Forecast(const UFluxSave& P,int Id)
 {
  const auto Recipe=Plan(P,Id,P.VerseChoice(Id),P.VerseMK(Id));
  if(!Recipe.Ready())return {};
  return FString::Printf(TEXT("%d pulses    /    %.1fs    /    %.0f first hit"),
    Recipe.Count(),Recipe.At(Recipe.Count()-1),Recipe.Cast.Power*Recipe.Gain()*Recipe.Grade(0));
 }
 FString Perk(const UFluxSave& P,int Id,int N)
 {
  if(!School(Id)||N<0||N>8)return {};
  if(P.VerseChoice(Id)){
   // Names and costs remain shared with the original nine nodes.
   // Show where their inputs enter the alternate geometry and timing.
   switch(Id*10+N){
    case 1:return TEXT("Longer casts, jumps and wider strikes");
    case 4:return TEXT("+1 lightning strike");
    case 5:return TEXT("+0.14s stun per strike");
    case 11:return TEXT("Wider flame with a longer reach");
    case 14:return TEXT("+1 pulse, -15% damage per pulse");
    case 21:return TEXT("Wider breaks between footsteps");
    case 24:return TEXT("+1 ice fracture");
    case 30:return TEXT("+8% howl damage");
    case 31:return TEXT("Shorter gaps between howls");
    case 33:return TEXT("Faster howls, +1 howl at rank 2");
    case 34:return TEXT("+1 howl, -15% damage per howl");
    case 35:return TEXT("Longer watch and a wider howl");
    case 40:return TEXT("+9% current damage");
    case 41:return TEXT("Wider current and splash");
    case 44:return TEXT("+3.5 m buoy placement range");
    case 45:return TEXT("+0.08s stagger per pulse");
    case 46:return TEXT("One more pulse for 55% damage");
    case 47:return TEXT("+45% width, -16% damage");
    case 50:return TEXT("+8% impact and ring damage");
    case 51:return TEXT("Longer mark and wider impact");
    case 54:return TEXT("Wider impact and a faster ring");
    case 55:return TEXT("Shorter gap after impact");
    case 56:return TEXT("Extra ring, 62% damage per hit");
    case 57:return TEXT("2 hits shield 5% each, -20% damage");
    case 61:return TEXT("Wider blooms and longer jumps");
    case 64:return TEXT("+1 bloom");
    case 65:return TEXT("Longer hop, +1 bloom at rank 2");
    case 66:return TEXT("50% echo, wider, -14% damage");
    case 67:return TEXT("First new host grants 4% shield");
    case 70:return TEXT("+9% ray damage");
    case 71:return TEXT("Wider rays and starburst");
    case 74:return TEXT("+1 sweep and 40 cm of reach");
    case 75:return TEXT("Shorter gaps between sweeps");
    case 76:return TEXT("Extra sweep, 75% damage per hit");
    case 77:return TEXT("First sweep splashes for 60%");
    default:break;
   }
  }
  return P.SpellNode(Id,N).Effect;
 }
}
#endif
