#pragma once
// Display policy only. No input polling, save mutations or simulation timers.
namespace ControlHints {
struct FView {
 bool Reference=false;
 bool Melee=false;
 bool Paths=false;
 bool Weapon=false;
 bool Quiet=false;
 bool Air=false;
};
struct FBank {
 float Base=0;
 bool Inline=false;
};
// The spell ribbons follow the lower edge. Bench and melee receipts sit a
// fixed distance below the sight. Accommodate either anchor at every aspect.
constexpr FBank Place(float Height,bool Canticle,bool SpellNote,bool Receipt,bool CenterBusy){
 float Y=Height-(Canticle?171.f:137.f);
 if(SpellNote&&Canticle)Y=Height-208.f;
 if(Receipt&&Y-34.f<Height*.5f+189.f&&Y>Height*.5f+152.f)Y=Height*.5f+152.f;
 return {Y,Canticle||SpellNote||Receipt||CenterBusy};
}
constexpr FView Resolve(int Wave,float Age,bool Muted,bool Lesson,
 bool Practice,bool Compact,bool ClearLane,bool Air,bool Action,bool Equipment)
{
 // The first lesson is followed by alternating reminders. Avoid stacking
 // the two lower captions under a live lesson or repeating them every wave.
 const bool First=Wave==1&&!Muted;
 const bool Welcome=First&&Age<5.f;
 const bool Quiet=!Practice&&!Lesson&&!Welcome&&!ClearLane;
 const bool Room=!Compact&&!Lesson&&!Action&&!Practice&&!Muted&&!Air;
 const bool Strike=Room&&First&&Age>=5.f&&Age<9.f;
 const bool Bank=Room&&((First&&Age>=9.f&&Age<14.f)||(ClearLane&&Age>=14.f));
 const bool Details=Equipment||Age<4.f||(!Compact&&(Practice||ClearLane||Welcome));
 return {!Quiet,Strike,Bank||(!Compact&&Practice),Details,Quiet,Air};
}
template<class Field>
inline FView For(const Field& F,bool Lesson)
{
 const bool Practice=F.Practice||F.Proof.Active;
 const bool Action=F.Firing||F.Fire>0||F.Hurt>0||F.Evade>0||F.SpellAim||F.Aim>.18f||F.PowerTime>0;
 const bool ClearLane=F.Bots.IsEmpty()&&!F.HasBoss&&F.SinceHit>2.f&&!Action;
 const bool Equipment=F.Swap>0||F.Reload>0||F.ToastTime>0;
 return Resolve(F.P->Wave,F.Age,F.Lighthouse.Book.Muted,Lesson,
  Practice,F.OutputCab.Applied.Compact!=0,ClearLane,F.AirStep.Hint(),Action,Equipment);
}
} // namespace ControlHints
