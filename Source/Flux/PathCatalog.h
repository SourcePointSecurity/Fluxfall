#pragma once
#include "PathRules.h"

// Same position as Crew::Name and SlipPaths::Deck. Each action uses the
// existing second press and leaves the operator's recovery time running.
namespace SlipPaths
{
struct FAlternative
{
 const TCHAR* Name;
 const TCHAR* Short;
 const TCHAR* Effect;
 const TCHAR* Detail;
};
inline constexpr FAlternative Second[Heroes]={
 {TEXT("Needle burst"),TEXT("Focus one target"),TEXT("Converge three shots on one foe."),TEXT("Aim within 28 m. Sights boost the burst.")},
 {TEXT("Orchard"),TEXT("Plant a healing field"),TEXT("Plant a healing circle for 3 seconds."),TEXT("Stay within 4 m for four pulses of 4% HP.")},
 {TEXT("Twin snare"),TEXT("Expose a pair"),TEXT("Pin two foes and expose them to fire."),TEXT("Aim within 22 m. Deal +18% for 3 seconds.")},
 {TEXT("Firebreak"),TEXT("Trap a crossing"),TEXT("Burn enemies crossing a line for 3s."),TEXT("Aim within 15 m. Hits up to 6 foes.")},
 {TEXT("Mirror"),TEXT("Leave a decoy"),TEXT("Leave a decoy to draw two attacks."),TEXT("Move 4 m away. The decoy lasts 4 seconds.")},
 {TEXT("Sun cross"),TEXT("Strike two lanes"),TEXT("Cross two beams at the aimed enemy."),TEXT("Aim within 22 m. Hits up to 5 foes once.")},
 {TEXT("Return fire"),TEXT("Reflect a shot"),TEXT("Reflect one bolt or fire a net charge."),TEXT("Catch within 10 m. Aim after a net catch.")},
 {TEXT("Sluice"),TEXT("Sweep from the well"),TEXT("Pull nearby foes toward the well."),TEXT("Keep the well in view. Hits up to 4 foes.")},
 {TEXT("Tailwind"),TEXT("Extend a glide"),TEXT("Launch forward and ride the air."),TEXT("Steer with movement. Glide for 1.6 seconds.")},
 {TEXT("Tripwire"),TEXT("Guard a crossing"),TEXT("Kite line intercepts up to 5 bolts."),TEXT("Stay in sight of the kite for 3 seconds.")},
 {TEXT("Filament"),TEXT("Spread a mark"),TEXT("Mark a target and two nearby foes."),TEXT("Your shots deal +22% for 3 seconds.")},
 {TEXT("Bell lance"),TEXT("Spend a stored bolt"),TEXT("Strike one target with a focused bolt."),TEXT("A stored charge powers up the shot.")},
 {TEXT("Safe return"),TEXT("Shelter in place"),TEXT("Leave a shelter where you now stand."),TEXT("Block 4 bolts and earn shield for each.")},
 {TEXT("Draw iron"),TEXT("Gather a pack"),TEXT("Draw 4 nearby enemies into a knot."),TEXT("Aim within 18 m. Bosses resist the pull.")},
 {TEXT("Dayguard"),TEXT("Sweep a frontal arc"),TEXT("Clear bolts in front and gain shield."),TEXT("Face a volley within 10 m. Stops up to 5.")},
 {TEXT("Lockgate"),TEXT("Seal the lane"),TEXT("Protect the middle of the stone lane."),TEXT("Block up to 6 bolts there for 3 seconds.")},
 {TEXT("Throwback"),TEXT("Cast a returning blade"),TEXT("Cut ahead and catch the returning blade."),TEXT("Aim down a 17 m lane. Four targets per pass.")},
 {TEXT("Aftershock"),TEXT("Echo a mortar impact"),TEXT("A ring stuns up to 6 foes near impact."),TEXT("Before impact, aim at open ground.")},
 {TEXT("Foxglow"),TEXT("Move the distraction"),TEXT("Place a second lure after recalling Foxfire."),TEXT("Draw 2 attacks. A burst stuns foes nearby.")},
 {TEXT("Soundproof"),TEXT("Guard with notes"),TEXT("Turn scored notes into shield and mana."),TEXT("Gain 4% and 8 mana. +3% and 4 per note.")},
 {TEXT("Prism fork"),TEXT("Chain through a mark"),TEXT("Split one beam between up to 3 foes."),TEXT("Aim within 26 m. Marks favor the next hit.")},
 {TEXT("Airbrake"),TEXT("Stop and push ahead"),TEXT("Brake and blast up to 5 enemies ahead."),TEXT("Use before a turn. Reach 12 m in a cone.")},
 {TEXT("Backdraft"),TEXT("Spread three rays"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Sprint for 2s.")},
 {TEXT("Coal seam"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Burn for 2s.")},
 {TEXT("Cool front"),TEXT("Spread three rays"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Sting shot"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Burn for 2s.")},
 {TEXT("Mooring"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Sea breeze"),TEXT("Cross two rays"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Heal 5% HP.")},
 {TEXT("Shroud"),TEXT("Detonate a field"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Scatter pins"),TEXT("Cross two rays"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Soft landing"),TEXT("Draw foes together"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Heal 5% HP.")},
 {TEXT("Full bore"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Stored arc"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Gain 14 mana.")},
 {TEXT("Night light"),TEXT("Cover a large area"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Mark for 3s.")},
 {TEXT("Halo shield"),TEXT("Cover a large area"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Nectar"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Heal 5% HP.")},
 {TEXT("Recoil step"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Sprint for 2s.")},
 {TEXT("Smoke trail"),TEXT("Cross two rays"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Deep net"),TEXT("Draw foes together"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Fume trail"),TEXT("Arc to neighbors"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Burn for 2s.")},
 {TEXT("Amber lance"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Gain 14 mana.")},
 {TEXT("Fold feathers"),TEXT("Draw foes together"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Skate edge"),TEXT("Clear the lane"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Stone shard"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Tidal fan"),TEXT("Clear the lane"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Short track"),TEXT("Cross two rays"),TEXT("Cross two rays through 5 foes."),TEXT("Aim within 24 m. Sprint for 2s.")},
 {TEXT("Keen eye"),TEXT("Arc to neighbors"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Gain 14 mana.")},
 {TEXT("Royal seed"),TEXT("Detonate a field"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Gain 14 mana.")},
 {TEXT("Flare line"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Deep chime"),TEXT("Cover a large area"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Stun for 0.8s.")},
 {TEXT("Mineral bed"),TEXT("Detonate a field"),TEXT("Blast 5 foes within 5 m of impact."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Flux nail"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Chill for 2s.")},
 {TEXT("Sea vent"),TEXT("Clear the lane"),TEXT("Push 4 foes away from impact."),TEXT("Aim within 24 m. Gain 14 mana.")},
 {TEXT("Paired flares"),TEXT("Arc to neighbors"),TEXT("Chain a hit across 3 foes."),TEXT("Aim within 24 m. Gain 8% shield.")},
 {TEXT("Iron spray"),TEXT("Fan out"),TEXT("Fan three lines through 5 foes."),TEXT("Aim within 24 m. Heal 5% HP.")},
 {TEXT("Carry wave"),TEXT("Cover a large area"),TEXT("Strike 6 foes in a 7 m circle."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Signal flare"),TEXT("Pick one target"),TEXT("Focus a heavy shot on one foe."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Refuge"),TEXT("Pierce a lane"),TEXT("Pierce up to 4 foes in one line."),TEXT("Aim within 24 m. Heal 5% HP.")},
 {TEXT("Supply run"),TEXT("Draw foes together"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Refill 20% of a mag.")},
 {TEXT("Whirlpool"),TEXT("Draw foes together"),TEXT("Pull 4 foes toward impact."),TEXT("Aim within 24 m. Mark for 3s.")},
};
inline constexpr const TCHAR* ActionName(int H,int Code)
{
 return !ValidHero(H)?TEXT(""):Other(Code)?Second[H].Name:Deck[H].Action;
}
}

