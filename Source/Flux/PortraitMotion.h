#pragma once
#include <cmath>

// Deck space, centimeters. Pitch raises the nose. The rig is evaluated in
// absolute seconds to avoid integrating springs across a carousel hitch.
namespace PortraitMotion
{
constexpr int Count=12;
struct FAngles {float Pitch=0,Yaw=0,Roll=0,Lift=0;};
struct FTake
{
 FAngles Chest,Head,Left,Right,Tool;
 float Key=0;
};
struct FScore
{
 float Breath,Pause,Turn,Nod,Tilt,Lead,Focus,Rate;
};
inline FTake Sample(int I,float Seconds,bool Animate,bool Fitting)
{
 if(!Animate||I<0||I>=Count)return {};
 // Respiratory period, action time, head and shoulder accents,
 // inspection swing and tracking speed at the temple pivot.
 static constexpr FScore Score[Count]={
  {3.8f, .80f, 12,-5, 2, 1.25f, -27, 0}, // Vega sights the rangefinder
  {4.9f,1.18f,-10, 5,-4,-1.00f,  90, 0}, // Moss indexes the dose
  {5.1f,1.33f,  7, 6,-4,  .77f,  22, 0}, // Lux listens to the fork
  {3.2f, .69f,-11,-5, 3,-1.12f, 190,22}, // Flint spins up
  {4.4f, .78f,-14, 3, 3, 1.18f, -17, 0}, // Nyx checks the blind side
  {4.8f,1.37f, 10, 6, 2,-1.23f,  73, 6}, // Sol follows the dawn
  {4.2f, .91f, -9,-3, 2,-1.29f,  18, 0}, // Rook acquires a signal
  {5.7f,1.26f, 12, 4,-3,  .82f, -90,-8}, // Iris rewinds
  {3.7f, .88f, 10, 5,-3, 1.16f, -25, 0}, // Tern tests the vanes
  {4.6f,1.25f, -9,-4,-4, -.83f,  72, 4}, // Briar checks a seed
  {5.3f,1.39f,  7, 5, 3,  .75f, -58, 5}, // Lyra tracks the meridian
  {3.4f, .94f, -8,-4, 3,-1.22f,  26, 0}  // Beryl sets the hammer
 };
 const FScore& S=Score[I];
 const float T=Seconds>0?Seconds:0;
 const float Phase=T*(6.28318531f/S.Breath)+.49f*I;
 auto Rise=[](float A){
  const float U=A<=0?0:A>=1?1:A;return U*U*(3-2*U);
 };
 auto Beat=[&](float Offset,float Width){
  return Rise(1-std::abs(T/S.Pause-Offset)/Width);
 };
 const float Effort=Fitting?.36f:1.f;
 const float Cue=Beat(.76f,.64f),Answer=Beat(1.54f,.56f);
 const float Breath=.5f-.5f*std::cos(Phase);
 const float Shift=std::sin(Phase*.488f);
 const float Watch=std::sin(Phase*.63f+.45f);
 const float Look=I==4?Beat(.53f,.47f)-.8f*Beat(1.26f,.6f):
                  I==6?Beat(.67f,.56f)+.47f*Beat(1.46f,.4f):
                  I==11?Beat(.61f,.54f)+.66f*Beat(1.43f,.42f):
                  Cue-.22f*Answer;
 const float Accent=I==0||I==3||I==11?Beat(1.18f,.30f):0;
 const float Reach=Effort*S.Lead*(Beat(.98f,.75f)-.23f*Beat(1.76f,.62f));
 FTake Pose;
 Pose.Chest={Effort*(.35f*Breath+.23f*Cue),Effort*(.6f*Shift+.115f*S.Turn*Cue),
             -.34f*Reach,Effort*(.64f*Breath+.23f*Cue)};
 Pose.Head={Effort*(S.Nod*Look-2.9f*Accent+1.17f*std::sin(Phase-.47f)),
            Effort*(S.Turn*Look+3.8f*Watch),
            Effort*(S.Tilt*(Cue-.26f*Answer)+1.18f*Shift),0};
 Pose.Left={-1.4f*Reach,.53f*Reach,1.1f*Reach,
             .21f*Effort*std::sin(Phase-.72f)-.51f*Reach};
 Pose.Right={1.8f*Reach,-.68f*Reach,-1.04f*Reach,
             .21f*Effort*std::sin(Phase-.78f)+.84f*Reach};
 const float Spin=I==1||S.Rate!=0.f ?
   S.Focus*Rise((T/S.Pause-.21f)*.93f)+S.Rate*T:
   S.Focus*(Beat(.96f,.74f)-.16f*Beat(1.79f,.64f));
 Pose.Tool.Pitch=std::fmod(Effort*Spin,360.f)+Effort*3.2f*std::sin(Phase+.31f);
 Pose.Key=Effort*Beat(1.f,.93f);
 return Pose;
}
}
