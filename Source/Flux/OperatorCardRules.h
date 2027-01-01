#pragma once
#include "CrewRules.h"

// Only presentation state. A title inspection must never edit a save or
// consume the next button press after a trigger reconnects.
namespace OperatorCards
{
 struct FNote
 {
  const char* Role;
  const char* Tip;
  int Talent;
 };
 inline constexpr FNote Notes[]={
  {"Gunner","Empty your magazine first. Keep the trigger down when you cast.",2},
  {"Field medic","Save the first barrier for a heavy hit. Stay in cover while you heal.",3},
  {"Gravity","Pull the pack into one spot. Detonate Nova before the stun wears off.",5},
  {"Incendiary","Ignite the front line. Sweep your fire across the rest of the pack.",1},
  {"Skirmisher","Set up a clear firing lane. Aim for the marks as soon as you reload.",2},
  {"Drone pilot","Stay within drone range. Focus your gun on the most dangerous target.",4},
  {"Interceptor","Step into a volley as you cast. The net returns intercepted shots.",3},
  {"Crowd control","Catch a pack in the well. Keep shooting into its center.",3},
  {"Air assault","Launch from the ground. Steer toward a clear landing spot.",3},
  {"Support","Place the kite near cover and stay inside its circle for each pulse.",2},
  {"Marksman","Shoot to mark. Keep the targets in sight until the stars strike.",3},
  {"Sentinel","Set the bell in the path of a volley. Stay close for the release.",3},
  {"Replay","Land a string of shots before casting. Echo repeats your recent hits.",3},
  {"Ricochet","Throw at a tight group. Move to meet the returning saw.",4},
  {"Parry","Face incoming fire. Catch a bolt just before impact to power the slash.",3},
  {"Area denial","Place the lane across a chokepoint. Cross the link for a bonus.",4},
  {"Disc runner","Shoot to charge your disc. Strafe to bend its return path.",5},
  {"Artillery","Lead the pack by a step. Fire into the blast zone as each shell lands.",3},
  {"Decoy","Lure a volley. Press Down or Z again to recall the fox for a burst.",3},
  {"Rhythm","Time your hits to the ring. Aim through the final chime.",3},
  {"Lightweaver","Cast a spell to charge the lens. Keep firing to release bright rays.",5},
  {"Vanguard","Face the pack. Move or cast between pressure waves to charge the next.",3},
  {"Skirmisher","Face the pack. The blades close from both sides on the last beat.",3},
  {"Demolition","Aim at the floor beneath a cluster. The first ring stuns the center.",1},
  {"Medic","Plant the spring at your feet. Stay in its light through the last pulse.",5},
  {"Conductor","Aim at the nearest edge of a group to bounce through the whole pack.",4},
  {"Grappler","Hook a distant shooter. Keep the line clear as it reels toward your gun.",5},
  {"Outrider","Strafe around a pack. The wing cuts farther out with each revolution.",1},
  {"Disruptor","Wait for incoming fire. Turn between slashes to catch the next volley.",3},
  {"Gunner","Walk your sights across targets. Land pulses to top off the magazine.",5},
  {"Keeper","Set the pool a step in front of a group. The center hits harder at the end.",1},
  {"Breaker","Face down a corridor. The moving wall shoves ordinary foes down the lane.",1},
  {"Arcfrost","Lead with a central enemy. The arc branches to neighbors in clear view.",5},
  {"Blademaster","Aim between two groups. The two blades trade sides across the same point.",1},
  {"Warden","Face a volley. Each pulse sends a shard even if the shield caught nothing.",5},
  {"Scout","Move for a clean shot. The drone circles and chooses a clear target.",4},
  {"Sniper","Hold the line as the barrel charges. Keep a row of enemies in sight.",2},
  {"Bombardier","Mark a cluster. The falling flares spiral in toward your marker.",1},
  {"Sapper","Retreat through a choke. The mines arm in sequence at your previous steps.",4},
  {"Sprayer","Turn through a crowd to coat it. Ordinary enemies keep burning.",5},
  {"Guardian","Stay near the dome before the next volley. Caught bolts add shield.",5},
  {"Lancer","Face three enemies in a row across your view. Fan the lances over them.",1},
  {"Skater","Move across the pack on the return trip to bend the path of the saw.",3},
  {"Miner","Aim through the first row. The drill erupts at the opposite end.",2},
  {"Surge","Choose a spot in the open. Shoot the group before the last surge.",5},
  {"Courier","Line up foes on your flanks. The last relay bridges both lanes.",1},
  {"Prism","Sight a front foe. The beam bounces toward a nearby enemy behind it.",4},
  {"Regent","Aim within a crowd. Petals orbit your mark before closing on its center.",5},
  {"Surveyor","Start low and turn with the rising fan. Fire at the marks to deal more damage.",5},
  {"Bellfounder","Throw past a crowd. Sidestep after the turn to bring the hammer back through it.",4},
  {"Wellkeeper","Cast near your feet. Hold a spring as it erupts, then move to the next one.",5},
  {"Railwright","The crossing moves outwards. Look down a long lane to mark targets on both sides.",2},
  {"Diver","Aim at the ground among a group. Its edges pull ordinary foes towards the center.",1},
  {"Wing lead","Turn between beats. One rider tracks your aim while its twin attacks a flank.",5},
  {"Gatekeeper","Point the guard into incoming fire. Caught bolts add shield and power your next fan.",5},
  {"Drummer","Hit the front rank with the drum. Each bounce throws a wider ring through the pack.",5},
  {"Signalman","Aim above a tight group. Watch the three impacts converge and finish with fire.",5},
  {"Tide medic","Keep moving near an enemy. Your inner and outer lights restore health when they hit.",5},
  {"Escort","Fire down a clear lane. The convoy catches ordinary shots and refills ammo on hits.",5},
  {"Navigator","Cast on a choke point. The two currents close towards the center in opposite lanes.",1},
 };
 static_assert(sizeof(Notes)/sizeof(*Notes)==Crew::Count);
 constexpr const FNote& Note(int H){return Notes[Crew::Valid(H)?H:0];}

 struct FSentinel
 {
  bool Armed=false;
  bool Fire(float Depth,bool Held,bool Blocked){
   if(Blocked){Armed=false;return false;}
   if(!Held&&Depth<.18f){Armed=true;return false;}
   if(!Armed||(!Held&&Depth<.58f))return false;
   Armed=false;return true;
  }
 };

 struct FSelector
 {
  int Direction=0;
  float Next=0;
  bool Armed=false;
  int Move(float Axis,float Time,bool Blocked){
   if(Blocked){*this={};return 0;}
   if(Axis>-.36f&&Axis<.36f){Armed=true;Direction=0;Next=0;return 0;}
   if(!Armed||(Axis>-.66f&&Axis<.66f))return 0;
   const int Step=Axis>0?-1:1;
   if(Step==Direction&&Time<Next)return 0;
   Next=Time+(Step==Direction?.24f:.46f);
   Direction=Step;
   return Step;
  }
 };

 constexpr int Step(int N,int D){return ((Crew::NodeValid(N)?N:0)+Crew::Nodes+(D%Crew::Nodes))%Crew::Nodes;}
 struct FStudy
 {
  int Hero=-1,Node=0;
  float Zoom=0,LastX=0;
  bool Dragging=false;
  FSelector Flick;
  FSentinel Trigger;
  void SetPilot(int H){
   if(Hero==H||!Crew::Valid(H))return;
   Hero=H;Node=Note(H).Talent;
   Dragging=false;Zoom=0;
   Flick={};
  }
  void StepBy(int D){Node=Step(Node,D);}
  void Frame(float Axis,float Seconds,int Wheel){
   const float Requested=Zoom+Axis*Seconds*1.3f+Wheel*.2f;
   Zoom=Requested<0.f?0.f:Requested>1.f?1.f:Requested;
  }
  float Drag(float X,bool Down,bool Pressed){
   if(Pressed){Dragging=true;LastX=X;}
   if(!Down||X<0){Dragging=false;return 0;}
   if(!Dragging)return 0;
   const float Shift=X-LastX;
   LastX=X;
   return Shift*.52f;
  }
 };

 struct FZone
 {
  float X,Y,W,H;
  constexpr bool Has(float Px,float Py)const{return Px>=X&&Px<X+W&&Py>=Y&&Py<Y+H;}
  constexpr float Center()const{return X+W*.5f;}
  constexpr float Middle()const{return Y+H*.5f;}
 };
 // Reels are the top 16:9 region. The control lives immediately below.
 inline constexpr FZone DeckClip{585,99,192,142},CrewClip{962,42,256,178};
 inline constexpr FZone ClassButton{52,351,452,44};
 inline constexpr FZone Model{784,92,392,440},Pet{588,367,163,144};
 inline constexpr FZone PrevSkill{577,609,40,36},NextSkill{1201,609,40,36};
 constexpr FZone Index(int H){return {589.f+22.f*(H%30),53.f+20.f*(H/30),22.f,18.f};}
 inline constexpr FZone Before{643,41,144,37},After{794,41,147,37};
 inline constexpr FZone Armor{236,182,162,38},Loadouts{405,182,300,38},Paths{712,182,229,38};
 inline constexpr FZone Talents{48,248,213,39},Advanced{265,248,213,39};
 inline constexpr FZone TurnPage{247,633,193,55},Apply{447,633,230,55},Undo{684,633,275,55},Close{966,633,266,55};
 constexpr FZone Node(int I){return {48.f+600.f*(I%2),306.f+87.f*(I/2),584,77};}
}
