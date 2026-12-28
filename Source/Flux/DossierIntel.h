#pragma once
#include "DossierRules.h"

// Maximum two lines per tell and response. Entries follow the serialized slot order.
namespace BattalionBook
{
 struct FIntel { int Type; const char *Role,*Tell,*Follow,*Answer,*Reason; };
 inline constexpr FIntel Intel[]={
  {0,"Rush infantry","Closes fast and winds up at arm's reach.","A short strike follows the windup.",
   "Back out of reach as the swing starts.","A solid corner also stops the melee hit."},
  {1,"Rifle infantry","Stops to line up a fast single bolt.","The warning leads your current movement.",
   "Reverse your strafe once the aim settles.","Shoot back during the gap after the bolt."},
  {2,"Heavy shock troop","Closes on foot, then slams the ground.","Its impact ring spans a 3.25 m radius.",
   "Leave the ring before it bursts.","Keep firing as you retreat. It moves slowly."},
  {3,"Air skirmisher","Slides across your sights and fires","single bolts in quick succession.",
   "Lead the drift with projectile weapons.","Break sight at a corner if it gets behind you."},
  {4,"Diving striker","Lines up a straight rush from midrange.","Already close, it can strike in place.",
   "Step across its rush instead of retreating.","Keep space after it lands to avoid the swipe."},
  {7,"Armored sentinel","Closes for a short, circular ground slam.","Body shots lose 45% gun damage.",
   "Leave the ring. Aim for a critical hit.","A stun also bypasses the body protection."},
  {8,"Air artillery","Hovers at range and paints the ground.","A delayed blast follows the aiming mark.",
   "Move out of the circle before it bursts.","Keep moving sideways while looking up."},
  {9,"Fan gunner","Leads your path, then fires three bolts.","Outer shots fan 15 degrees to each side.",
   "Cross the fan or break the sightline.","Change direction after it commits its aim."},
  {10,"Combat medic","A beam restores a wounded ally's health.","Without a patient, it can fire a bolt.",
   "Stun the medic before the beam lands.","Finish the wounded ally or focus the medic."},
  {15,"Shield gunner","Three bolts fan out. GUARD lasts 2 s.","Guard cuts body shot damage by 68%.",
   "Aim for a critical hit or stun it.","While it shields a boss, flank the pair."},
  {16,"Charging lancer","Dashes toward the telegraphed point.","The landing zone detonates after the rush.",
   "Strafe across the charge to avoid contact.","Stay outside the second blast circle."},
  {17,"Blink flier","Fires straight while rings flank your path.","Can blink sideways after taking a shot.",
   "Use the gap between the rings to dodge.","Reacquire it at the end of the blink."},
  {18,"Predictive artillery","Lays up to three blasts in a row.","The row follows your direction of travel.",
   "Turn across the line before it explodes.","Staying still can stack all three circles."},
  {19,"Snare caster","A windup fixes a snare point near you.","A hit binds you. A miss can launch a bolt.",
   "Leave the lock area or hide behind cover.","Move again to avoid the fallback bolt."},
  {20,"Pursuit flier","Fires three bolts at different speeds.","Later bolts project your current path.",
   "Change direction once the volley begins.","Wait out all three before crossing open space."},
  {27,"Panel engineer","Projects a barrier in front of an ally.","The panel intercepts incoming gunfire.",
   "Flank the panel or shoot through its health.","Taking down either linked foe ends the wall."},
  {28,"Pulse bomber","Lobs an arcing orb that lands and pulses.","Three blasts repeat on the landing point.",
   "Leave the impact area and stay clear.","Wait for the third burst before returning."},
  {29,"Precision sentry","Its aiming line tracks, then locks in place.","The last 0.40 s of its aim stay fixed.",
   "Cross the line after it locks, then stay out.","Solid cover blocks the final shot."}
 };
 constexpr bool Matched(){
  if(sizeof(Intel)/sizeof(*Intel)!=Count)return false;
  for(int I=0;I<Count;++I)if(Intel[I].Type!=Types[I])return false;
  return true;
 }
 static_assert(Matched());
}
