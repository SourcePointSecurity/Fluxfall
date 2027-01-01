#pragma once
#include "CoreMinimal.h"

// Preserve each existing path code and its three choice digits. Only the
// checked Alternate tag above the legacy range can select another action.
// Opening, style and finish keep their original row numbers in saves.
namespace SlipPaths
{
 constexpr int Heroes=60,Rows=4,Nodes=8,ActionRow=3,Alternate=0x2D00;
 constexpr int Need[Rows]={2,8,18,2};
 constexpr int Weight[3]={1,3,9};
 constexpr int Retain=-1;
 constexpr bool ValidHero(int H){return H>=0&&H<Heroes;}
 constexpr bool ValidNode(int N){return N>=0&&N<Nodes;}
 constexpr int Visual(int Row){return Row==ActionRow?1:Row==1?2:Row==2?3:0;}
 constexpr int StageRow(int At){return At==1?ActionRow:At==2?1:At==3?2:0;}
 constexpr bool Shape(int Code){return (Code>=0&&Code<27)||(Code>=Alternate&&Code<Alternate+27);}
 constexpr bool Other(int Code){return Shape(Code)&&(Code&Alternate)!=0&&((Code&~Alternate)%3)!=0;}
 constexpr int Pick(int Code,int Row){
  if(!Shape(Code)||Row<0||Row>=Rows)return 0;
  const int Base=Code&~Alternate;
  return Row==ActionRow?(Base%3?1+int(Other(Code)):0):(Base/Weight[Row])%3;
 }
 constexpr int Clean(int Code,int Level){
  if(Level<Need[0]||!Pick(Code,0))return 0;
  const int Base=Code&~Alternate;
  return (Level>=Need[2]?Base:Level>=Need[1]?Base%9:Base%3)|(Code&Alternate);
 }
 constexpr bool Legal(int Code){return Code>=0&&Clean(Code,Need[2])==Code;}
 constexpr bool Open(int Code,int Node,int Level){
  return ValidNode(Node)&&Level>=Need[Node/2]&&(Node<2||Pick(Code,0));
 }
 constexpr int Write(int Code,int Node,int Level,bool Clear=false){
  Code=Clean(Code,Level);
  if(!Open(Code,Node,Level))return Code;
  const int Row=Node/2;
  if(Row==ActionRow)return Clear||!(Node%2)?Code&~Alternate:Code|Alternate;
  return Clean(Code+(int(Clear?0:1+Node%2)-Pick(Code,Row))*Weight[Row],Level);
 }
 constexpr int Move(int Node,int DX,int DY){
  const int N=ValidNode(Node)?Node:0;
  return StageRow((Visual(N/2)+(DY>0?1:DY<0?Rows-1:0))%Rows)*2+((N+(DX!=0))%2);
 }
 static_assert(Clean(26,18)==26&&Clean(26,8)==8&&Clean(26,2)==2&&Clean(26,1)==0);
 static_assert(Write(26,7,18)==Alternate+26&&Write(Alternate+26,6,18)==26&&Write(Alternate+26,0,18,true)==0);
 static_assert(!Legal(27)&&!Legal(Alternate)&&!Legal(Alternate+27)&&!Legal(0x101)&&!Legal(0x201)&&!Legal(-1));

 enum class EGoal:int {
  None,Hit,Swap,Guarded,Spell,Stunned,Crit,Burn,Reload,Marked,Dash,Close,Far,
  Net,Aimed,Well,MovingCast,AirHit,AirCast,Kite,Linked,Loom,Bell,Steady,Burst,Heal,Parry,Crossing,Spin,Shell,Lure,Note,Ray,Jet,Pulse
 };
 enum class EGift:int {
  None,Rack,Mana,Guard,Evade,Sprint,Purge,Mend,Dash,Spell,Heal,Nova,Flash,Erase,Scorch
 };
 struct FGoal{const TCHAR* Name; EGoal Event; int Count;};
 struct FStyle{const TCHAR* Name; EGift Gift;};
 struct FFinish{const TCHAR* Name; EGoal Event; EGift Gift;};
 struct FHero{
  const TCHAR* Action;
  const TCHAR* Effect;
  const TCHAR* Detail;
  FGoal Gates[2];
  FStyle Styles[2];
  FFinish Finals[2];
 };
 inline constexpr FHero Deck[]={
  {TEXT("Crossfire"),TEXT("Fan shots into up to 3 enemies ahead."),TEXT("26 m cone. Aim between targets."),
   {{TEXT("Four count"),EGoal::Hit,4},{TEXT("Off hand"),EGoal::Swap,1}},
   {{TEXT("Speed loader"),EGift::Rack},{TEXT("Clear lane"),EGift::Flash}},
   {{TEXT("Dead center"),EGoal::Crit,EGift::Dash},{TEXT("Cover sprint"),EGoal::Dash,EGift::Guard}}},
  {TEXT("Canopy"),TEXT("Heal 10% HP and stun a 5 m circle."),TEXT("Break close pressure before regrouping."),
   {{TEXT("Thick bark"),EGoal::Guarded,2},{TEXT("New growth"),EGoal::Spell,1}},
   {{TEXT("Safe haven"),EGift::Erase},{TEXT("Rainwater"),EGift::Mana}},
   {{TEXT("Fresh leaves"),EGoal::Reload,EGift::Guard},{TEXT("Transplant"),EGoal::Dash,EGift::Heal}}},
  {TEXT("Gravity lens"),TEXT("Detonate a 5 m field on an aimed foe."),TEXT("Hits up to 5 visible targets within 24 m."),
   {{TEXT("Suspension"),EGoal::Stunned,1},{TEXT("Fine focus"),EGoal::Crit,1}},
   {{TEXT("Solar flare"),EGift::Scorch},{TEXT("Refraction"),EGift::Spell}},
   {{TEXT("Close orbit"),EGoal::Close,EGift::Evade},{TEXT("Redshift"),EGoal::Far,EGift::Mana}}},
  {TEXT("Kiln door"),TEXT("Set a 9 m cone alight for 2.1 seconds."),TEXT("Scorch up to 6 foes. Bosses take one hit."),
   {{TEXT("Fire walker"),EGoal::Burn,2},{TEXT("Bellows"),EGoal::Reload,1}},
   {{TEXT("Back blast"),EGift::Flash},{TEXT("Stoke"),EGift::Nova}},
   {{TEXT("Hot hands"),EGoal::Burn,EGift::Rack},{TEXT("Quench"),EGoal::Heal,EGift::Dash}}},
  {TEXT("Slip veil"),TEXT("Break binds and evade hits for 0.6s."),TEXT("Time the second step through a hazard."),
   {{TEXT("Shadow tag"),EGoal::Marked,1},{TEXT("Double step"),EGoal::Dash,1}},
   {{TEXT("Smokescreen"),EGift::Erase},{TEXT("Escape route"),EGift::Sprint}},
   {{TEXT("Nightfall"),EGoal::Close,EGift::Spell},{TEXT("Ghost shot"),EGoal::AirHit,EGift::Rack}}},
  {TEXT("Binary star"),TEXT("Sear the 2 nearest enemies within 18 m."),TEXT("Strike and briefly stun both flanks."),
   {{TEXT("Dawn"),EGoal::Close,2},{TEXT("Dusk"),EGoal::Far,2}},
   {{TEXT("Photosphere"),EGift::Guard},{TEXT("Fusion"),EGift::Mana}},
   {{TEXT("Zenith"),EGoal::Crit,EGift::Nova},{TEXT("Low sun"),EGoal::Spell,EGift::Mend}}},
  {TEXT("Breakwater"),TEXT("Clear 4 bolts at 8 m and gain a shield."),TEXT("Gain 7% of max HP. Cannot erase beams."),
   {{TEXT("Catch"),EGoal::Net,1},{TEXT("Steady hand"),EGoal::Aimed,3}},
   {{TEXT("Quick repair"),EGift::Heal},{TEXT("Hold ground"),EGift::Flash}},
   {{TEXT("Turnabout"),EGoal::Guarded,EGift::Rack},{TEXT("Break ranks"),EGoal::Dash,EGift::Evade}}},
  {TEXT("Undertow"),TEXT("Strike up to 5 foes near your last well."),TEXT("7 m from the well. Keep it in sight."),
   {{TEXT("Rip current"),EGoal::Well,1},{TEXT("Flow state"),EGoal::MovingCast,1}},
   {{TEXT("Whitewater"),EGift::Purge},{TEXT("Heat vent"),EGift::Scorch}},
   {{TEXT("Spring tide"),EGoal::Aimed,EGift::Mana},{TEXT("Riptide"),EGoal::Reload,EGift::Dash}}},
  {TEXT("Downwash"),TEXT("Stun and hit up to 5 enemies within 9 m."),TEXT("An airborne burst without a second launch."),
   {{TEXT("Strafing run"),EGoal::AirHit,1},{TEXT("Cloudburst"),EGoal::AirCast,1}},
   {{TEXT("Wing shield"),EGift::Guard},{TEXT("Lift reserve"),EGift::Dash}},
   {{TEXT("Skim"),EGoal::Close,EGift::Spell},{TEXT("High wind"),EGoal::Far,EGift::Sprint}}},
  {TEXT("Root signal"),TEXT("Kite site stuns foes. Recover 14 mana."),TEXT("7 m around the deployment. Keep line of sight."),
   {{TEXT("Graft"),EGoal::Kite,1},{TEXT("Cross-pollinate"),EGoal::Linked,2}},
   {{TEXT("Sapling"),EGift::Mend},{TEXT("Thorn wall"),EGift::Erase}},
   {{TEXT("Nourish"),EGoal::Spell,EGift::Guard},{TEXT("Trail seed"),EGoal::AirHit,EGift::Mana}}},
  {TEXT("Star needle"),TEXT("Strike one visible foe, favoring a mark."),TEXT("30 m. Favors a painted foe near your aim."),
   {{TEXT("Stitch"),EGoal::Loom,2},{TEXT("Pinpoint"),EGoal::Crit,1}},
   {{TEXT("Tailwind"),EGift::Dash},{TEXT("Bright thread"),EGift::Spell}},
   {{TEXT("Knot"),EGoal::Aimed,EGift::Rack},{TEXT("Unravel"),EGoal::Dash,EGift::Mana}}},
  {TEXT("Carom"),TEXT("Ring a 6 m shockwave at the bell site."),TEXT("Up to 5 visible foes. Does not spend stored bolts."),
   {{TEXT("Strike plate"),EGoal::Bell,1},{TEXT("Hold fast"),EGoal::Steady,3}},
   {{TEXT("Shelter"),EGift::Guard},{TEXT("Alarm"),EGift::Nova}},
   {{TEXT("Steady beat"),EGoal::Reload,EGift::Mend},{TEXT("Overtone"),EGoal::Burst,EGift::Spell}}},
  {TEXT("Return address"),TEXT("Strike up to 4 foes near your cast point."),TEXT("7 m around your departure. Keep it in sight."),
   {{TEXT("Express"),EGoal::Dash,1},{TEXT("Hand off"),EGoal::Swap,1}},
   {{TEXT("Overnight"),EGift::Sprint},{TEXT("Fresh start"),EGift::Rack}},
   {{TEXT("Postmark"),EGoal::Far,EGift::Mana},{TEXT("Forwarding"),EGoal::MovingCast,EGift::Evade}}},
  {TEXT("Magnetic brake"),TEXT("Erase 2 bolts and shock 2 nearby foes."),TEXT("8 m around you. Prioritizes stunned enemies."),
   {{TEXT("Spare tooth"),EGoal::Stunned,1},{TEXT("Wind up"),EGoal::Reload,1}},
   {{TEXT("Tempered"),EGift::Guard},{TEXT("Sparking"),EGift::Scorch}},
   {{TEXT("Close fit"),EGoal::Close,EGift::Heal},{TEXT("Flywheel"),EGoal::Dash,EGift::Spell}}},
  {TEXT("Dawn cut"),TEXT("Slash one target. Double damage below 35% HP."),TEXT("Aim within 16 m. The strike favors wounded foes."),
   {{TEXT("Catch fire"),EGoal::Parry,1},{TEXT("Close in"),EGoal::Close,2}},
   {{TEXT("Break step"),EGift::Dash},{TEXT("Coals"),EGift::Scorch}},
   {{TEXT("Sword dance"),EGoal::Swap,EGift::Rack},{TEXT("Sun flare"),EGoal::Spell,EGift::Guard}}},
  {TEXT("Fault line"),TEXT("Stun 4 foes. Clear 3 bolts near the lane center."),TEXT("Keep the site in view. Reach 6 m from center."),
   {{TEXT("Threshold"),EGoal::Crossing,1},{TEXT("Plumb line"),EGoal::Steady,3}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Vaulted"),EGift::Guard}},
   {{TEXT("Stonework"),EGoal::Stunned,EGift::Spell},{TEXT("Keel"),EGoal::Dash,EGift::Mend}}},
  {TEXT("Crosscut"),TEXT("Slice across a line of up to 4 enemies."),TEXT("Aim within 16 m. Cut 5 m to either side."),
   {{TEXT("Hot edge"),EGoal::Spin,2},{TEXT("Carve"),EGoal::Dash,1}},
   {{TEXT("Kickturn"),EGift::Sprint},{TEXT("Slipstream"),EGift::Rack}},
   {{TEXT("Scrap rush"),EGoal::Close,EGift::Mend},{TEXT("Cut away"),EGoal::Swap,EGift::Spell}}},
  {TEXT("Skyfall"),TEXT("Lob a shell at a visible target."),TEXT("Aim within 24 m. Blast lands after 0.68s."),
   {{TEXT("Spotter"),EGoal::Shell,1},{TEXT("Rangefinder"),EGoal::Aimed,2}},
   {{TEXT("Earthwork"),EGift::Guard},{TEXT("Supply"),EGift::Mana}},
   {{TEXT("Counterfire"),EGoal::Crit,EGift::Heal},{TEXT("Fire step"),EGoal::MovingCast,EGift::Dash}}},
  {TEXT("Cinder trail"),TEXT("Burn up to 4 foes along the fox's return."),TEXT("Recall first. Keep the fox's last position in sight."),
   {{TEXT("Decoy"),EGoal::Lure,1},{TEXT("Wild sprint"),EGoal::Dash,1}},
   {{TEXT("Banked heat"),EGift::Mana},{TEXT("Hot heels"),EGift::Sprint}},
   {{TEXT("Kindling"),EGoal::Burn,EGift::Mend},{TEXT("Torch relay"),EGoal::Swap,EGift::Guard}}},
  {TEXT("Overtone"),TEXT("Stun 3 in a cone and clear 2 bolts."),TEXT("Aim within 18 m. Each scored note adds damage."),
   {{TEXT("Resonance"),EGoal::Note,2},{TEXT("Sight read"),EGoal::Aimed,3}},
   {{TEXT("Encore"),EGift::Rack},{TEXT("Interlude"),EGift::Guard}},
   {{TEXT("Crescendo"),EGoal::Stunned,EGift::Nova},{TEXT("Downbeat"),EGoal::Crit,EGift::Spell}}},
  {TEXT("Daymark"),TEXT("Hit up to 2 near your aim. Gain 6 mana per foe."),TEXT("Look within 25 m. The lens keeps firing."),
   {{TEXT("Bearing"),EGoal::Ray,2},{TEXT("Charge"),EGoal::Spell,1}},
   {{TEXT("Film advance"),EGift::Rack},{TEXT("Day watch"),EGift::Guard}},
   {{TEXT("Sunspot"),EGoal::Crit,EGift::Spell},{TEXT("Parhelion"),EGoal::Spell,EGift::Nova}}},
  {TEXT("Breakout"),TEXT("Blast nearby foes. Sprint for 2.5s."),TEXT("Hit up to 4 foes all around you within 7 m."),
   {{TEXT("Full power"),EGoal::Jet,2},{TEXT("Takeoff"),EGoal::Dash,1}},
   {{TEXT("Fresh air"),EGift::Mana},{TEXT("Flyby"),EGift::Dash}},
   {{TEXT("Evacuation"),EGoal::Close,EGift::Mend},{TEXT("Afterburner"),EGoal::Dash,EGift::Guard}}},
  {TEXT("Crosscut"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Clean hit"),EGoal::Crit,1}},
   {{TEXT("Guard plate"),EGift::Guard},{TEXT("Light step"),EGift::Dash}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Dash},{TEXT("Quick step"),EGoal::Dash,EGift::Guard}}},
  {TEXT("Anvil fall"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Fresh mag"),EGoal::Reload,1}},
   {{TEXT("Wound care"),EGift::Mend},{TEXT("Quick nova"),EGift::Nova}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Nova},{TEXT("Spell spark"),EGoal::Spell,EGift::Mend}}},
  {TEXT("Rain song"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Heal 5% HP."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Spell spark"),EGoal::Spell,1}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Clear mind"),EGift::Purge}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Purge},{TEXT("New grip"),EGoal::Swap,EGift::Mana}}},
  {TEXT("Wax seal"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Steady sights"),EGoal::Aimed,2}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Quick weave"),EGift::Spell}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Spell},{TEXT("Steady sights"),EGoal::Aimed,EGift::Rack}}},
  {TEXT("Dry dock"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Close ranks"),EGoal::Close,2}},
   {{TEXT("Stun wave"),EGift::Flash},{TEXT("Fresh clip"),EGift::Rack}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Rack},{TEXT("Close ranks"),EGoal::Close,EGift::Flash}}},
  {TEXT("Snap turn"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Quick step"),EGoal::Dash,1}},
   {{TEXT("Light step"),EGift::Dash},{TEXT("First aid"),EGift::Heal}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Heal},{TEXT("Quick step"),EGoal::Dash,EGift::Dash}}},
  {TEXT("Night teeth"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("First burst"),EGoal::Hit,2}},
   {{TEXT("Safe circle"),EGift::Erase},{TEXT("Quick dodge"),EGift::Evade}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Evade},{TEXT("Spell spark"),EGoal::Spell,EGift::Erase}}},
  {TEXT("Hot rivet"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Fresh mag"),EGoal::Reload,1}},
   {{TEXT("Hot spark"),EGift::Scorch},{TEXT("Reservoir"),EGift::Mana}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Mana},{TEXT("New grip"),EGoal::Swap,EGift::Scorch}}},
  {TEXT("Ice shelf"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Chill for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Running cast"),EGoal::MovingCast,1}},
   {{TEXT("Quick weave"),EGift::Spell},{TEXT("Guard plate"),EGift::Guard}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Guard},{TEXT("Steady sights"),EGoal::Aimed,EGift::Spell}}},
  {TEXT("Cattle gate"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Close ranks"),EGoal::Close,2}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Break away"),EGift::Sprint}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Sprint},{TEXT("Close ranks"),EGoal::Close,EGift::Rack}}},
  {TEXT("Forked wire"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Chill for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Spell spark"),EGoal::Spell,1}},
   {{TEXT("Guard plate"),EGift::Guard},{TEXT("Light step"),EGift::Dash}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Dash},{TEXT("Quick step"),EGoal::Dash,EGift::Guard}}},
  {TEXT("Paired cut"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Clean hit"),EGoal::Crit,1}},
   {{TEXT("Clear mind"),EGift::Purge},{TEXT("First aid"),EGift::Heal}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Heal},{TEXT("Spell spark"),EGoal::Spell,EGift::Purge}}},
  {TEXT("Glass rain"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Brace shot"),EGoal::Guarded,1}},
   {{TEXT("Guard plate"),EGift::Guard},{TEXT("Stun wave"),EGift::Flash}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Flash},{TEXT("New grip"),EGoal::Swap,EGift::Guard}}},
  {TEXT("Pinwheel"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("New grip"),EGoal::Swap,1}},
   {{TEXT("Light step"),EGift::Dash},{TEXT("Reservoir"),EGift::Mana}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Mana},{TEXT("Steady sights"),EGoal::Aimed,EGift::Dash}}},
  {TEXT("Bore sight"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Far shot"),EGoal::Far,1}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Guard plate"),EGift::Guard}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Guard},{TEXT("Close ranks"),EGoal::Close,EGift::Rack}}},
  {TEXT("Red sky"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Running cast"),EGoal::MovingCast,1}},
   {{TEXT("Hot spark"),EGift::Scorch},{TEXT("Break away"),EGift::Sprint}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Sprint},{TEXT("Quick step"),EGoal::Dash,EGift::Scorch}}},
  {TEXT("Countermine"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Quick step"),EGoal::Dash,1}},
   {{TEXT("Wound care"),EGift::Mend},{TEXT("Quick weave"),EGift::Spell}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Spell},{TEXT("Spell spark"),EGoal::Spell,EGift::Mend}}},
  {TEXT("Bitter bite"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("First burst"),EGoal::Hit,2}},
   {{TEXT("Quick nova"),EGift::Nova},{TEXT("First aid"),EGift::Heal}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Heal},{TEXT("New grip"),EGoal::Swap,EGift::Nova}}},
  {TEXT("Sun dome"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Heal 5% HP."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Brace shot"),EGoal::Guarded,1}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Fresh clip"),EGift::Rack}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Rack},{TEXT("Steady sights"),EGoal::Aimed,EGift::Mana}}},
  {TEXT("Far wing"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Steady sights"),EGoal::Aimed,2}},
   {{TEXT("Quick weave"),EGift::Spell},{TEXT("Break away"),EGift::Sprint}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Sprint},{TEXT("Close ranks"),EGoal::Close,EGift::Spell}}},
  {TEXT("Cold return"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Chill for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Quick step"),EGoal::Dash,1}},
   {{TEXT("Quick dodge"),EGift::Evade},{TEXT("Guard plate"),EGift::Guard}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Guard},{TEXT("Quick step"),EGoal::Dash,EGift::Evade}}},
  {TEXT("Slag vent"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Fresh mag"),EGoal::Reload,1}},
   {{TEXT("Hot spark"),EGift::Scorch},{TEXT("Wound care"),EGift::Mend}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Mend},{TEXT("Spell spark"),EGoal::Spell,EGift::Scorch}}},
  {TEXT("Spring tides"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Gain 14 mana."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Spell spark"),EGoal::Spell,1}},
   {{TEXT("Stun wave"),EGift::Flash},{TEXT("Quick nova"),EGift::Nova}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Nova},{TEXT("New grip"),EGoal::Swap,EGift::Flash}}},
  {TEXT("Race flags"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Refill 20% of a mag."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("New grip"),EGoal::Swap,1}},
   {{TEXT("Break away"),EGift::Sprint},{TEXT("Quick weave"),EGift::Spell}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Spell},{TEXT("Steady sights"),EGoal::Aimed,EGift::Sprint}}},
  {TEXT("Hot spot"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Steady sights"),EGoal::Aimed,2}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Wound care"),EGift::Mend}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Mend},{TEXT("Close ranks"),EGoal::Close,EGift::Rack}}},
  {TEXT("Thorn veil"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,2},{TEXT("Clean hit"),EGoal::Crit,1}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Light step"),EGift::Dash}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Dash},{TEXT("Quick step"),EGoal::Dash,EGift::Mana}}},
  {TEXT("Daybreak"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Gain 8% shield."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Marked prey"),EGoal::Marked,1}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Break away"),EGift::Sprint}},
   {{TEXT("Fresh mag"),EGoal::Reload,EGift::Sprint},{TEXT("Quick step"),EGoal::Dash,EGift::Mana}}},
  {TEXT("Rebound"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Gain 8% shield."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Dazed target"),EGoal::Stunned,1}},
   {{TEXT("Brace"),EGift::Guard},{TEXT("Fresh clip"),EGift::Rack}},
   {{TEXT("New grip"),EGoal::Swap,EGift::Rack},{TEXT("First burst"),EGoal::Hit,EGift::Guard}}},
  {TEXT("Wet season"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Heal 5% HP."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Spell spark"),EGoal::Spell,1}},
   {{TEXT("Wound care"),EGift::Mend},{TEXT("Reservoir"),EGift::Mana}},
   {{TEXT("Close ranks"),EGoal::Close,EGift::Mana},{TEXT("Quick step"),EGoal::Dash,EGift::Mend}}},
  {TEXT("Blue shears"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Steady sights"),EGoal::Aimed,1}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Stun wave"),EGift::Flash}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Flash},{TEXT("New grip"),EGoal::Swap,EGift::Rack}}},
  {TEXT("Dry chamber"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Burn for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Close ranks"),EGoal::Close,1}},
   {{TEXT("Quick nova"),EGift::Nova},{TEXT("Wound care"),EGift::Mend}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Mend},{TEXT("Quick step"),EGoal::Dash,EGift::Nova}}},
  {TEXT("High draft"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Running cast"),EGoal::MovingCast,1}},
   {{TEXT("Break away"),EGift::Sprint},{TEXT("Quick weave"),EGift::Spell}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Spell},{TEXT("Clean hit"),EGoal::Crit,EGift::Sprint}}},
  {TEXT("Backstop"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Refill 20% of a mag."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Guard up"),EGoal::Guarded,1}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Wound care"),EGift::Mend}},
   {{TEXT("Spell spark"),EGoal::Spell,EGift::Mend},{TEXT("Fresh mag"),EGoal::Reload,EGift::Rack}}},
  {TEXT("Foam line"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Mark for 3s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Close ranks"),EGoal::Close,1}},
   {{TEXT("Stun wave"),EGift::Flash},{TEXT("Break away"),EGift::Sprint}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Sprint},{TEXT("New grip"),EGoal::Swap,EGift::Flash}}},
  {TEXT("Watch flag"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Stun for 0.8s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Live ember"),EGoal::Burn,1}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Quick weave"),EGift::Spell}},
   {{TEXT("Clean hit"),EGoal::Crit,EGift::Spell},{TEXT("First burst"),EGoal::Hit,EGift::Rack}}},
  {TEXT("Quiet glow"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("First aid"),EGoal::Heal,1}},
   {{TEXT("Wound care"),EGift::Mend},{TEXT("Brace"),EGift::Guard}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Guard},{TEXT("Fresh mag"),EGoal::Reload,EGift::Mend}}},
  {TEXT("Pit lane"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Sprint for 2s."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Fresh mag"),EGoal::Reload,1}},
   {{TEXT("Fresh clip"),EGift::Rack},{TEXT("Light step"),EGift::Dash}},
   {{TEXT("First burst"),EGoal::Hit,EGift::Dash},{TEXT("Spell spark"),EGoal::Spell,EGift::Rack}}},
  {TEXT("Inner eye"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Gain 14 mana."),
   {{TEXT("Power hit"),EGoal::Pulse,1},{TEXT("Spell spark"),EGoal::Spell,1}},
   {{TEXT("Reservoir"),EGift::Mana},{TEXT("Quick nova"),EGift::Nova}},
   {{TEXT("Quick step"),EGoal::Dash,EGift::Nova},{TEXT("First burst"),EGoal::Hit,EGift::Mana}}},
 };
 static_assert(sizeof(Deck)/sizeof(Deck[0])==Heroes);
 inline constexpr const TCHAR* Goal(EGoal Kind){
  switch(Kind){
   case EGoal::Hit:return TEXT("Land gun hits");
   case EGoal::Swap:return TEXT("Hit with a different gun");
   case EGoal::Guarded:return TEXT("Hit while shielded");
   case EGoal::Spell:return TEXT("Cast a spell");
   case EGoal::Stunned:return TEXT("Shoot a stunned foe");
   case EGoal::Crit:return TEXT("Land a gun crit");
   case EGoal::Burn:return TEXT("Shoot a burning foe");
   case EGoal::Reload:return TEXT("Finish a reload");
   case EGoal::Marked:return TEXT("Shoot a phase mark");
   case EGoal::Dash:return TEXT("Dash");
   case EGoal::Close:return TEXT("Hit within 8 m");
   case EGoal::Far:return TEXT("Hit beyond 8 m");
   case EGoal::Net:return TEXT("Net catches a bolt");
   case EGoal::Aimed:return TEXT("Hit while aiming");
   case EGoal::Well:return TEXT("Hit a foe in the well");
   case EGoal::MovingCast:return TEXT("Cast while moving");
   case EGoal::AirHit:return TEXT("Hit from the air");
   case EGoal::AirCast:return TEXT("Cast in the air");
   case EGoal::Kite:return TEXT("Receive a kite pulse");
   case EGoal::Linked:return TEXT("Hit while linked");
   case EGoal::Loom:return TEXT("Hit a painted foe");
   case EGoal::Bell:return TEXT("Bell catches a bolt");
   case EGoal::Steady:return TEXT("Hit while stationary");
   case EGoal::Burst:return TEXT("Cast Nova");
   case EGoal::Heal:return TEXT("Use your heal");
   case EGoal::Parry:return TEXT("Parry a bolt");
   case EGoal::Spin:return TEXT("Charge the disc");
   case EGoal::Shell:return TEXT("Land a mortar hit");
   case EGoal::Lure:return TEXT("Divert a shot with Foxfire");
   case EGoal::Note:return TEXT("Score a Peal note");
   case EGoal::Ray:return TEXT("Fire Sunprint rays");
   case EGoal::Jet:return TEXT("Hit with Ramjet waves");
   case EGoal::Pulse:return TEXT("Land power pulses");
   case EGoal::Crossing:return TEXT("Cross the lane");
   default:return TEXT("Pick an opening");
  }
 }
 inline constexpr const TCHAR* Gift(EGift Kind){
  switch(Kind){
   case EGift::Rack:return TEXT("Load 30% of your magazine");
   case EGift::Mana:return TEXT("Recover 16 mana");
   case EGift::Guard:return TEXT("Gain 8% max HP as shield");
   case EGift::Evade:return TEXT("Evade for 0.4s");
   case EGift::Sprint:return TEXT("Gain sprint speed for 3s");
   case EGift::Purge:return TEXT("Break bind and evade for 0.35s");
   case EGift::Mend:return TEXT("Restore 7% max HP");
   case EGift::Dash:return TEXT("Refresh dash");
   case EGift::Spell:return TEXT("Cut longest spell timer by 2s");
   case EGift::Heal:return TEXT("Cut heal recovery by 4s");
   case EGift::Nova:return TEXT("Cut Nova recovery by 3s");
   case EGift::Flash:return TEXT("Stun nearby foes within 5 m");
   case EGift::Erase:return TEXT("Clear 3 hostile bolts within 6 m");
   case EGift::Scorch:return TEXT("Burn nearby foes within 6 m");
   default:return TEXT("No extra effect");
  }
 }
 constexpr int NeedCount(int H,int Code){
  const int Gate=Pick(Code,0);return ValidHero(H)&&Gate?Deck[H].Gates[Gate-1].Count:0;
 }
 enum class EPhase:int {Off,Building,Armed,Finish};
 enum class ESignal:int {Idle,Ready,Reward};
 struct FWindow{
  int Hero=-1,Code=0,Count=0,Serial=0,OriginGun=-1;
  float Until=0;
  EPhase Phase=EPhase::Off;
  void Clear(){
   Hero=OriginGun=-1;Code=Count=0;Until=0;Phase=EPhase::Off;
   Serial=Serial==2147483647?1:Serial+1;
  }
  void Begin(int H,int Raw,int Level,int Gun,float Time){
   Clear();
   if(!ValidHero(H)||!Clean(Raw,Level))return;
   Hero=H;Code=Clean(Raw,Level);OriginGun=Gun;Phase=EPhase::Building;Until=Time+8;
  }
  bool Alive(int H,float Time)const{return Phase!=EPhase::Off&&H==Hero&&Time<Until;}
  EGoal GoalNow()const{
   if(Phase==EPhase::Building)return Deck[Hero].Gates[Pick(Code,0)-1].Event;
   if(Phase==EPhase::Finish)return Deck[Hero].Finals[Pick(Code,2)-1].Event;
   return EGoal::None;
  }
  ESignal Signal(int H,float Time,EGoal Event,int Stamp){
   if(!Alive(H,Time)||Stamp!=Serial||Event==EGoal::None||Event!=GoalNow())return ESignal::Idle;
   if(Phase==EPhase::Finish){Phase=EPhase::Off;return ESignal::Reward;}
   if(++Count<NeedCount(Hero,Code))return ESignal::Idle;
   Phase=EPhase::Armed;Until=Time+4;return ESignal::Ready;
  }
  bool Spend(int H,float Time){
   if(!Alive(H,Time)||Phase!=EPhase::Armed)return false;
   Phase=Pick(Code,2)?EPhase::Finish:EPhase::Off;Until=Time+5;
   Serial=Serial==2147483647?1:Serial+1;return true;
  }
 };
}
