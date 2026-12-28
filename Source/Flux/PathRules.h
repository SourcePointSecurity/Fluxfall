#pragma once
#include "CoreMinimal.h"

// Codes are three base-3 digits (none / left / right), low digit first.
// The first row powers the other two. Style and finish can be mixed freely.
namespace SlipPaths
{
 constexpr int Heroes=22,Rows=3,Nodes=6;
 constexpr int Need[Rows]={2,8,18};
 constexpr int Weight[Rows]={1,3,9};
 constexpr int Retain=-1;
 constexpr bool ValidHero(int H){return H>=0&&H<Heroes;}
 constexpr bool ValidNode(int N){return N>=0&&N<Nodes;}
 constexpr int Pick(int Code,int Row){return Row>=0&&Row<Rows&&Code>=0&&Code<27?(Code/Weight[Row])%3:0;}
 constexpr int Clean(int Code,int Level){
  if(Level<Need[0]||!Pick(Code,0))return 0;
  return Level>=Need[2]?Code:Level>=Need[1]?Code%9:Code%3;
 }
 constexpr bool Legal(int Code){return Code>=0&&Clean(Code,Need[2])==Code;}
 constexpr bool Open(int Code,int Node,int Level){
  return ValidNode(Node)&&Level>=Need[Node/2]&&(Node<2||Pick(Code,0));
 }
 constexpr int Write(int Code,int Node,int Level,bool Clear=false){
  Code=Clean(Code,Level);
  if(!Open(Code,Node,Level))return Code;
  const int Row=Node/2;
  return Clean(Code+(int(Clear?0:1+Node%2)-Pick(Code,Row))*Weight[Row],Level);
 }
 constexpr int Move(int Node,int DX,int DY){
  const int N=ValidNode(Node)?Node:0;
  return ((N/2+(DY>0?1:DY<0?2:0))%Rows)*2+((N+(DX!=0))%2);
 }
 enum class EGoal:int {
  None,Hit,Swap,Guarded,Spell,Stunned,Crit,Burn,Reload,Marked,Dash,Close,Far,
  Net,Aimed,Well,MovingCast,AirHit,AirCast,Kite,Linked,Loom,Bell,Steady,Burst,Heal,Parry,Crossing,Spin,Shell,Lure,Note,Ray,Jet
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
   {{TEXT("Evacuation"),EGoal::Close,EGift::Mend},{TEXT("Afterburner"),EGoal::Dash,EGift::Guard}}}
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
