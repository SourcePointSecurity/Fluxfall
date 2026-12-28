#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// All paths keep the same mesh section, UV convention and texture bindings.
// Resolve at creation or re-equip only. A missing cooked surface falls back
// without leaving a pink or checkerboard actor in the arena.
namespace FluxSilver
{
enum class ECoat:uint8 { Steel,Award,Armor,Course,Plating,Reflector };
inline bool Enabled()
{
 static const bool Simple=FParse::Param(FCommandLine::Get(),TEXT("PlainFinish"));
 return !Simple&&FApp::CanEverRender();
}
inline bool Mill()
{
 static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicMill"));
 return !Legacy&&Enabled();
}
inline const TCHAR* Path(ECoat Coat)
{
 switch(Coat){
  case ECoat::Steel:return TEXT("/Game/Finish/M_Temper.M_Temper");
  case ECoat::Award:return TEXT("/Game/Finish/M_Hearth.M_Hearth");
  case ECoat::Armor:return TEXT("/Game/Finish/M_Rivet.M_Rivet");
  case ECoat::Course:return TEXT("/Game/Finish/M_Rill.M_Rill");
  case ECoat::Plating:return TEXT("/Game/Finish/M_Refinery.M_Refinery");
  case ECoat::Reflector:return TEXT("/Game/Finish/M_Louver.M_Louver");
 }
 return nullptr;
}
inline UMaterialInterface* Resolve(ECoat Coat,const TCHAR* Fallback)
{
 if(Enabled()){
  struct FEntry {TWeakObjectPtr<UMaterialInterface> Material;bool Missing=false;};
  static FEntry Table[6];
  auto& Entry=Table[int32(Coat)];
  if(!Entry.Material.IsValid()&&!Entry.Missing){
   Entry.Material=LoadObject<UMaterialInterface>(nullptr,Path(Coat),nullptr,LOAD_NoWarn|LOAD_Quiet);
   Entry.Missing=!Entry.Material.IsValid();
   if(Entry.Missing)UE_LOG(LogTemp,Display,TEXT("Unavailable finish %s, using %s"),Path(Coat),Fallback);
  }
  if(Entry.Material.IsValid())return Entry.Material.Get();
 }
 return LoadObject<UMaterialInterface>(nullptr,Fallback,nullptr,LOAD_NoWarn|LOAD_Quiet);
}
inline UMaterialInterface* Gear()
{
 return Resolve(ECoat::Armor,TEXT("/Game/Finish/M_Galleria.M_Galleria"));
}
inline FLinearColor Exposure(int32 Climate,int32 Mood,int32 Weather)
{
 // R = ecosystem, G = local film coverage, B = rain ripple magnitude.
 // Zero motion keeps a still wet glaze. No rain outside the rain district.
 const float Coverage=Climate==3?.61f:Climate==2?.41f:Climate==1?.12f:.28f;
 const float Ripple=Climate!=3||Weather<=0?0.f:Weather==1?.42f:Weather==2?.78f:1.f;
 return FLinearColor(float(Climate),Coverage+(Mood==2?.09f:0.f),Ripple,1.f);
}
}
