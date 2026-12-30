#pragma once
#include "IsleRules.h"
#include "WildcoastPaths.h"

// Every pair shares a contract only. The guardian's island has its own
// topology, reflected by the saved layout seed. A/a and U/u are two-cell
// elevations. The runway, indoor caches and four flanking rallies stay legal.
namespace BrassIsles
{
 constexpr int Geography(int MapId){
  return Valid(MapId)?(King(MapId)==Hart?Wildcoast::Island:King(MapId)==Crab?Wildcoast::Cinder:Wildcoast::Water)*4+Port(MapId):-1;
 }
 constexpr const char* Docks[Charts][9]={
  // Prism Landing. Three dry shelves overlook a central tidal race.
  {"B-Ww!Ww-B","T@-L-L-@V","PLU-P-U-B","s-uAa-u-s","B---S>--B","s!P-L-P!s","-U-Aa-Aa-","@uB-L-B@T","Ww-P-B-Ww"},
  // Gilt Narrows. Two channels fork behind the southern vault.
  {"V-Ww-P-LB","-PL-!-B@T","@B-L-Aa-s","-U-P-BLU-","Lu!-S>-uB","-sB-P-s!-","L@UAa-@BP","B-u-Ww--T","TP-B-L-Ww"},
  // Mirrorwood. The west nave and east nave have different cover angles.
  {"Ww-V-T-Ww","P-U---U-P","B@u-L-u@B","L-s-!-s-L","--B-S>B--","s-P-L-P-s","U!Aa-Aa!U","uB@-V-@Bu","Ww-LPL-Ww"},
  // Abalone Steps. Three terraces run north from the lower hall.
  {"L-T-P-WwV","B@UAa-!@P","s-u-P-U-L","P--B--u-B","-!LsS>s!-","B-Aa--P-T","L-P-UL-Aa","V@-Bu-B@B","Ww-sL-WwT"},
  // Ashen Breakers. Long lava spill, paired causeways and a dry west route.
  {"Ww!sB-sWw","UB-LP-L@T","u-@Aa--LB","P-BL-B-P-","B---S>--!","-UAa-P-B-","Lu!--s-@V","P@-B-Aa-P","Ww-LT-LWw"},
  // Kettle Bay. A broken ring of cool ridges flanks the boiler court.
  {"T-BV!B-Ww","s@-Aa--@P","LPB-L-UBL","-U--P-u-s","-uP-S>P--","s-Aa-B-U-","L!B-s-Bu!","T@-P-L-@V","WwB---WwB"},
  // Furnace Gardens. Alternating low screens make a switchback between kilns.
  {"PL-WwB-PV","-B@-!-@-B","s-U-B-LUs","LBuBP--uL","---!S>---","B--Ls-B-P","P-AaB-Aa-","T@-L-!B@L","Ww-sVP-Ww"},
  // Sulphur Gates. Gatehouses divide the dry and flooded approaches.
  {"BL!VPBL-T","Ww-@L--Ww","s-B-Aa-@s","U-P-B-L-P","u!--S>--B","-B-UAa!U-","L@-u-s-uL","PWw-B@-Ww","B-sT-PL-V"},
  // Thunder Moor. Windward crossing between four sentry towers.
  {"Ww-LP-VWw","s@P-BU-@B","U--L!uU-s","uLAa-Bu-P","T-P-S>--B","B!L-P-Aa-","-U-B-Ls!-","Pu@--T-@V","Ww-LBPLWw"},
  // Rain Flotilla. Islands of cover along a broad horizontal water lane.
  {"Ww-!T-WwB","L-PU-PB@V","B@-uLAa-P","-sB-!-L-s","----S>---","-UL-B-PU-","Bu-P-AauB","P-@LB-@-T","WwBs!LsWw"},
  // Cloudsworn Pier. Outer raised avenues and a staggered central quay.
  {"B@V-Ww-PB","-UsUAaL@T","-uBu!-PU-","PL-B-P-uL","s!--S>--s","-BAa-s!VB","LU--B--UL","@uLP-T@uP","WwB-Aa-Ww"},
  // Beacon of Tides. Three forks terminate in asymmetric sheltered gardens.
  {"WwBP-T-Ww","V@!LUAa-B","s-LBu-P@L","-UAa-!-UP","Bu--S>-uB","LP--B-L-s","s-@-P-Aa-","T-BU!B-@V","Ww-u-P-Ww"}
 };
 constexpr bool TestMap(int Index){
  return Valid(Index)&&Wildcoast::ValidTiles(Docks[Index]);
 }
 static_assert(TestMap(0)&&TestMap(1)&&TestMap(2)&&TestMap(3));
 static_assert(TestMap(4)&&TestMap(5)&&TestMap(6)&&TestMap(7));
 static_assert(TestMap(8)&&TestMap(9)&&TestMap(10)&&TestMap(11));
}
