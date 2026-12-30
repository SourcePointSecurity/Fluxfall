#pragma once

// A single bill of materials for spawn-time lookup and independent art checks.
// Slots 0..3 are unique. Subsequent entries serve a left/right pair each.
namespace Ironfold {
inline constexpr int Slots=24, Paints=4;
struct FPiece {
 const char* Stem;
 bool Enamel;
};
inline constexpr FPiece Pieces[2][14]={
 {
  {"ironfold_crawler_hull",true},
  {"ironfold_crawler_sight",false},
  {"ironfold_crawler_bore",false},
  {"ironfold_crawler_keel",false},
  {"ironfold_crawler_track",false},
  {"ironfold_crawler_tail",false},
  {"ironfold_crawler_link",false},
  {"ironfold_crawler_shank",false},
  {"ironfold_crawler_pod",true},
  {"ironfold_crawler_shutter",false},
  {"ironfold_crawler_yoke",false},
  {"ironfold_crawler_flue",false},
  {"ironfold_crawler_driver",false},
  {"ironfold_crawler_driver",false}
 },
 {
  {"ironfold_roller_nave",true},
  {"ironfold_roller_iris",false},
  {"ironfold_roller_fan",false},
  {"ironfold_roller_cradle",false},
  {"ironfold_roller_rim",true},
  {"ironfold_roller_rim",true},
  {"ironfold_roller_haunch",false},
  {"ironfold_roller_stilt",false},
  {"ironfold_roller_talon",false},
  {"ironfold_roller_elbow",false},
  {"ironfold_roller_sickle",false},
  {"ironfold_roller_clutch",false},
  {"ironfold_roller_hook",false},
  {"ironfold_roller_ram",false}
 }
};
constexpr bool Valid(int Kind,int Paint){return (Kind==4||Kind==5)&&Paint>=0&&Paint<Paints;}
constexpr const FPiece& Piece(int Kind,int Slot){
 return Pieces[Kind-4][Slot<4?Slot:2+Slot/2];
}
} // namespace Ironfold
