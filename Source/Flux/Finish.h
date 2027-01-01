#pragma once
#include "CoreMinimal.h"
#include "Progress.h"
#include "CircuitRules.h"
#include "TideplateBook.h"
#define FLUX_TIDEPLATE 1
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace Enamel {
struct FSwatch { const TCHAR* Name; uint32 Body,Detail; int32 Need; };
inline constexpr FSwatch Coats[]={
 {TEXT("Factory"),0x455568,0x65798A,0},
 {TEXT("Rescue stripe"),0x26354C,0xFF712B,0},
 {TEXT("Alpine digital"),0xD4EAE5,0x438391,0},
 {TEXT("Tidal glass"),0x144C82,0x5BF5F2,1},
 {TEXT("Redline"),0x550F27,0xFF3752,2},
 {TEXT("Laser grid"),0x271958,0xC768FF,3},
 {TEXT("Jungle fault"),0x224A32,0x9CCA57,5},
 {TEXT("Solar halo"),0x805821,0xFFE780,7},
 {TEXT("Dust devil"),0xC7895C,0x5B2827,10},
 {TEXT("Night pilot"),0x122C47,0xBDD8FE,13},
 {TEXT("Porcelain"),0xFBEFE4,0x285EB5,16},
 {TEXT("Checkmate"),0x211822,0xFDE5BE,20},
 {TEXT("Festival Kite"),0xB32B27,0xFFD05D,2},
 {TEXT("Pearl Tide"),0x127A83,0xF9F1D3,2},
 {TEXT("Sun Pear"),0x146647,0xFBB74C,2},
 {TEXT("Orbits in Ink"),0x302661,0xECBD75,2},
 {TEXT("Lift Lines"),0x246073,0xF04928,1},
 {TEXT("Sun Clock"),0x56301E,0xFFE3AD,1},
 {TEXT("Rain Wire"),0x250D48,0x41FFE8,1},
 {TEXT("Star Charter"),0x113348,0x8AE9F2,3},
{TEXT("Crownstone"),0x10352F,0x73FBCB,1},
{TEXT("Kiln Bloom"),0x361820,0xF38945,5},
{TEXT("Tempest Tail"),0x182964,0x78DEFF,10},
{TEXT("North Rose"),0x241E37,0xEECB76,16}
};
inline constexpr int End=Tideplate::First;
static_assert(UE_ARRAY_COUNT(Coats)==Tideplate::Limit);
static_assert(End==SkyRuns::Coats+4);
inline int Styles(const UFluxSave* P){return P&&P->JourneyId==1?End:SkyRuns::Coats;}
inline bool Listed(const UFluxSave* P,int Id){return Id>=0&&(Id<Styles(P)||Tideplate::Printed(Id));}
inline int Heroics(const UFluxSave* P)
{
 if(!P||P->JourneyId!=1)return 0;
 int Mask=0;
 for(int I=0;I<3;++I)if(P->PassageGold.IsValidIndex(I)&&P->PassageGold[I]>0&&
     P->PassageWins.IsValidIndex(I)&&P->PassageWins[I]>=P->PassageGold[I])Mask|=1<<I;
 return Mask;
}
inline int Browse(const UFluxSave* P,int Pick,int DX,int DY,int Scroll)
{
 if(Tideplate::Printed(Pick))return Tideplate::Browse(Pick,DY?DY:DX?DX:Scroll);
 const int Count=Styles(P);
 if(Count==SkyRuns::Coats)return SkyRuns::Browse(Pick,DX,DY,Scroll);
 if(Pick<0||Pick>=Count)Pick=0;
 const int Step=DY?4*(DY>0?1:-1):DX?(DX>0?1:-1):int(Scroll>0)-int(Scroll<0);
 return (Pick+Count+Step)%Count;
}
inline FLinearColor RGB(uint32 Hex){return FLinearColor::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255));}
inline bool Owned(const UFluxSave* P,int Id){
 if(P&&Tideplate::Printed(Id))return Tideplate::Earned(VictoryMantles::Ledger(*P),Id);
 if(!P||Id<0||Id>=Styles(P))return false;
 if(Id>=SkyRuns::Coats){
  const int Mask=Heroics(P);return Id==End-1?Mask==7:(Mask&(1<<(Id-SkyRuns::Coats)))!=0;
 }
 if(Id>=SkyRuns::OldCoats)return SkyRuns::Owned(P->SkyMap,Id);
 return P->Contracts>=Coats[Id].Need||(P->StyleBits&(1<<Id));
}
inline int Index(const UFluxSave* P,int Gun){return P->Skins.IsValidIndex(Gun)&&Owned(P,P->Skins[Gun])?P->Skins[Gun]:0;}
// The bench, finish lookup, active receiver and action select the same complete kit.
inline const TCHAR* ServiceKey(int Id)
{
 static const TCHAR* Keys[]={TEXT("reed"),TEXT("ox"),TEXT("kite")};
 return Id>=2&&Id<=4?Keys[Id-2]:TEXT("");
}
inline bool ServiceReady(int Id)
{
 if(Id<2||Id>4)return false;
 const auto Available=[](int Idx,const TCHAR* First,const TCHAR* Second)
 {
  if(FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers")))return false;
  const FString Stem=FPaths::ProjectContentDir()/TEXT("Models")/ServiceKey(Idx);
  auto Bytes=[&](const TCHAR* Key){return IFileManager::Get().FileSize(*(Stem+TEXT("_")+Key+TEXT(".tri")));};
  int64 Count=0;
  for(const TCHAR* Key:{TEXT("frame"),TEXT("mag"),TEXT("action"),First,Second})
  {
   if(!Key)continue;
   const int64 Size=Bytes(Key);
   if(Size<9000)return false;
   Count+=Size;
  }
  return Count==Bytes(TEXT("preview"));
 };
 static const bool Complete[]={Available(2,TEXT("pump"),TEXT("shell")),Available(3,TEXT("belt"),TEXT("roller")),Available(4,TEXT("grip"),nullptr)};
 return Complete[Id-2];
}
inline bool HeroReady(int Id){
 if(Id!=0&&Id!=1)return false;
 const auto Ready=[](const TCHAR* Prefix,bool HasMag){
  if(FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers")))return false;
  const FString Base=FPaths::ProjectContentDir()/TEXT("Models")/Prefix;
  auto Bytes=[&Base](const TCHAR* Suffix){return IFileManager::Get().FileSize(*(Base+Suffix));};
  const int64 BodyBytes=Bytes(TEXT("_frame.tri")),SlideBytes=Bytes(TEXT("_action.tri"));
  const int64 MagBytes=HasMag?Bytes(TEXT("_mag.tri")):0;
  return BodyBytes>100000&&SlideBytes>10000&&(!HasMag||MagBytes>10000)
   &&Bytes(TEXT("_preview.tri"))==BodyBytes+SlideBytes+MagBytes;
 };
 static const bool Sets[]={Ready(TEXT("kestrel"),true),Ready(TEXT("courier"),false)};
 return Sets[Id];
}
inline const TCHAR* Model(int Id){
 if(ServiceReady(Id))return ServiceKey(Id);
 if(HeroReady(Id))return Id==0?TEXT("kestrel"):TEXT("courier");
 static const TCHAR* Models[]={TEXT("rifle"),TEXT("pistol"),TEXT("shotgun"),TEXT("lmg"),TEXT("smg"),TEXT("sniper"),TEXT("ak"),TEXT("revolver"),TEXT("scatter"),TEXT("coil"),TEXT("rotary"),TEXT("vector"),TEXT("pulse"),TEXT("lance"),TEXT("hammer"),TEXT("fang"),TEXT("cannon"),TEXT("prism"),TEXT("vortex"),TEXT("breaker"),TEXT("needle"),TEXT("cyclone"),TEXT("bullpup"),TEXT("breach"),TEXT("ion"),TEXT("harpoon"),TEXT("recurve"),TEXT("rampart"),TEXT("dynamo"),TEXT("skipper"),TEXT("cadence"),TEXT("bellows"),TEXT("cleaver"),TEXT("trident"),TEXT("pitch"),TEXT("duet"),TEXT("hailstone"),TEXT("shiver"),TEXT("diadem"),TEXT("sundog"),TEXT("chasm"),TEXT("bellvine"),TEXT("krait"),TEXT("bobbin"),TEXT("ratchet"),TEXT("accord"),TEXT("shrike"),TEXT("fanlight"),TEXT("tapper"),TEXT("stoker"),TEXT("longspur"),TEXT("cicada"),TEXT("tine"),TEXT("mainspring"),TEXT("turnstile"),TEXT("crosstie"),TEXT("palisade"),TEXT("gannet"),TEXT("killick"),TEXT("snowline"),TEXT("thresher"),TEXT("fulmar"),TEXT("catspaw"),TEXT("polestar"),TEXT("cutwater"),TEXT("helmsman"),TEXT("shearwater"),
    TEXT("tocsin"),TEXT("caroler"),TEXT("calliope"),TEXT("dulcet"),TEXT("campana"),TEXT("rattlepin"),TEXT("timbrel"),
    TEXT("octave"),TEXT("chancery"),TEXT("bellowsong"),TEXT("chorister"),TEXT("sorrel"),TEXT("nectar"),TEXT("briar"),
    TEXT("sundew"),TEXT("morel"),TEXT("kumquat"),TEXT("hazel"),TEXT("wisteria"),TEXT("croton"),TEXT("snappea"),
    TEXT("nightshade"),TEXT("tuyere"),TEXT("quench"),TEXT("riser"),TEXT("striker"),TEXT("cruet"),TEXT("kettle"),
    TEXT("gritter"),TEXT("bessemer"),TEXT("hardpan"),TEXT("swage"),TEXT("dross"),TEXT("nautilus"),TEXT("skate"),
    TEXT("barbel"),TEXT("murex"),TEXT("pipefish"),TEXT("clawfoot"),TEXT("petrel"),TEXT("whalefall"),TEXT("abyssal"),
    TEXT("mackerel"),TEXT("corsair"),TEXT("cowrie"),TEXT("remora"),TEXT("paddle"),TEXT("trawler"),TEXT("narwhal"),
    TEXT("oarfish"),TEXT("orison"),TEXT("scarab"),TEXT("estrella"),TEXT("janus"),TEXT("lunette"),TEXT("obelisk"),
    TEXT("serpentis"),TEXT("sundial"),TEXT("nebula"),TEXT("gemina"),TEXT("analemma"),TEXT("khepri"),TEXT("equinox"),
    TEXT("coronet"),TEXT("ananke"),TEXT("meteora"),TEXT("celestine"),
    TEXT("gantline"),TEXT("lanyard"),TEXT("hawser"),TEXT("marline"),TEXT("rigger"),TEXT("bowline"),TEXT("splice"),
    TEXT("ratline"),TEXT("halyard"),TEXT("carrick"),TEXT("bower"),TEXT("shackle"),TEXT("deadeye"),TEXT("clipper"),
    TEXT("bobstay"),TEXT("flemish"),TEXT("sailmaker"),TEXT("rimeguard"),TEXT("floe"),TEXT("albedo"),TEXT("moraine"),
    TEXT("niveus"),TEXT("icefall"),TEXT("firn"),TEXT("nunatak"),TEXT("glissade"),TEXT("snowcap"),TEXT("vitrice"),
    TEXT("rookery"),TEXT("facet"),TEXT("driftglass"),TEXT("halite"),TEXT("skater"),TEXT("whiteout")};
 return Models[FMath::Clamp(Id,0,int32(UE_ARRAY_COUNT(Models))-1)];
}
inline const TCHAR* Objective(int Id){
 static const TCHAR* Text[]={TEXT("Open gear caches"),TEXT("Land critical kills"),TEXT("Use active powers"),TEXT("Eliminate enemies"),TEXT("Shatter stunned foes")};
 return Text[Id];
}
inline int Goal(int Id){constexpr int Goals[]={2,2,2,6,2};return Goals[Id];}
}
