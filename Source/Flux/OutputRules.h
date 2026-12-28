#pragma once

// Pure policy shared by the renderer, audio mixer and portable tests.
// Deliberately no save/settings or engine singleton access here.
namespace FluxOutput
{
 inline constexpr float Unit(int Value){return Value<=0?0.f:Value>=100?1.f:float(Value)*.01f;}
 inline constexpr float Volume(int Master,int Effects,bool Room)
 {
  return Unit(Master)*(Room?1.f:Unit(Effects));
 }
 inline constexpr bool CapSupported(int Value)
 {
  switch(Value){
   case -1:case 30:case 45:case 60:case 75:case 90:case 120:case 144:case 165:case 240:return true;
   default:return false;
  }
 }
 inline constexpr bool ScaleSupported(int Value){return Value>=50&&Value<=100;}
 inline constexpr float Lamp(int Level){return Unit(Level)*Unit(Level);}
 // World-space signals share a colour palette with tracers. Preserve hue,
 // silhouette and timings, and leave an emissive floor for danger cues.
 inline constexpr float Signal(int Level){return .31f+.69f*Unit(Level);}
 inline constexpr float Corona(int Level,bool Ground,bool Near)
 {
  const float Floor=Ground?.38f:Near?.045f:.18f;
  return Level>=100?1.f:Floor+(1.f-Floor)*Lamp(Level);
 }
 inline constexpr float Bloom(int Level){return .035f+.42f*Lamp(Level);}
 struct FOverride
 {
  int Last=0;
  bool Active=false;
  enum class EAction { Keep,Set,Restore };
  // Never displace a console override, device lock, or another owner.
  EAction Next(bool Requested,int Value,bool Lower,bool StillOurs)
  {
   if(Active&&!StillOurs)Active=false;
   if(!Requested){
    if(!Active)return EAction::Keep;
    Active=false;return EAction::Restore;
   }
   if(Active?Last==Value:!Lower)return EAction::Keep;
   Last=Value;Active=true;return EAction::Set;
  }
 };
}
