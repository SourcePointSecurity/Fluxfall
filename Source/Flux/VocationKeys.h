#pragma once
// Portable arbitration of the class overlay and weapon tap. No time window
// on a chord, and releasing an interrupted hold never swaps a gun.
namespace FluxPathKeys
{
 // A device cut can send a release on the last packet, before the
 // reconnect banner opens. Keep keyboard shortcuts separate from pad edges.
 constexpr bool LivePad(bool Focused,bool FireCut,bool AimCut,bool Reassigning,bool Suspect){
  return Focused&&!FireCut&&!AimCut&&!Reassigning&&!Suspect;
 }
 struct FFrame
 {
  bool Available=false,TopPressed=false,TopHeld=false,TopReleased=false,Aiming=false;
  bool Left=false,Middle=false,Right=false;
  float Delta=0;
 };
 struct FAction
 {
  int Branch=-1;
  bool Mask=false,Swap=false,Signature=false;
 };
 struct FGrip
 {
  bool Armed=false,Busy=false,Signature=false;
  float Held=0;
  static constexpr float Reveal=.24f;
  constexpr bool Open()const{return Armed&&!Signature&&(Held>=Reveal||Busy);}
  constexpr void Cancel(){Armed=Busy=Signature=false;Held=0;}
  constexpr FAction Step(const FFrame& In){
   FAction Out;
   if(!In.Available){Cancel();return Out;}
   if(In.TopPressed){
    Armed=true;Busy=false;Held=0;Signature=In.Aiming;
    Out.Signature=Signature;
   }
   if(!Armed)return Out;
   if(!Signature&&(In.TopHeld||In.TopPressed||In.TopReleased)){
    const int N=int(In.Left)+int(In.Middle)+int(In.Right);
    if(N>0){
     // Chording two actions deliberately pays neither, including on release.
     Busy=true;Out.Mask=true;
     if(N==1)Out.Branch=In.Left?0:In.Middle?1:2;
    }
   }
   if(In.TopReleased){
    Out.Swap=!Busy&&!Signature&&Held<Reveal;
    Cancel();
   }else if(!In.TopHeld&&!In.TopPressed){
    // A missed release on device removal is not a tap.
    Cancel();
   }else if(!In.TopPressed){
    Held=Held+(In.Delta>0?In.Delta:0);
    if(Held>30)Held=30;
   }
   return Out;
  }
 };
}
