#pragma once

// Only primary fire is continuous here. Assignment, menus, aiming and all
// other keys retain their normal routing. No waiting for a diagnostic poll.
namespace RejoinPolicy
{
struct FDecision
{
 bool Cancel=false,BlockPad=false,BlockMouse=false;
};
struct FGate
{
 int Device=-1;
 bool Offline=false,Inactive=false,FocusEdge=false,PadCut=false;
 bool WaitPad=false,WaitDevice=false,WaitMouse=false,PriorPad=false,PriorMouse=false;

 // A threshold event on an explicitly routed trigger identifies its source.
 // Another pad (or an untracked input provider) must never inherit its latch.
 void Claim(int Id)
 {
  if(Id==Device)return;
  Device=Id;Offline=false;
  WaitDevice=false;
 }
 void Link(int Id,bool Connected)
 {
  const bool Missing=!Connected;
  if(Id<0||Id!=Device||Missing==Offline)return;
  Offline=Missing;
  // If the mouse was already in control, its charge or release is genuine.
  // Preserve the loss edge even if the driver reconnects before the next tick.
  if(Offline&&PriorPad&&!PriorMouse)PadCut=true;
  WaitDevice=true;
 }
 void Blur(){FocusEdge=true;}
 FDecision Step(bool Focus,bool PadDown,bool MouseDown)
 {
  const bool LostFocus=FocusEdge||(!Focus&&!Inactive);
  // A held action on the first foreground sample must return to rest.
  // A neutral sample re-arms immediately. No grace timer or device lock.
  const bool Edge=LostFocus||Inactive||!Focus;
  WaitDevice&=PadDown;
  WaitPad=PadDown&&(WaitPad||Edge);
  WaitMouse=MouseDown&&(WaitMouse||Edge);
  FDecision Out{LostFocus||PadCut,!Focus||WaitPad||WaitDevice,!Focus||WaitMouse};
  Inactive=!Focus;
  PriorPad=PadDown&&!Out.BlockPad;
  PriorMouse=MouseDown&&!Out.BlockMouse;
  FocusEdge=PadCut=false;
  return Out;
 }
};
}
