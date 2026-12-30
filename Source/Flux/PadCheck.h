#pragma once
#include "CoreMinimal.h"
#include "PadRoute.h"
#include "SignalRules.h"

class AField;
class APlayerController;

struct FPadCheck
{
 FluxRoute::FStatus Status;
 SignalPad::FDiscovery Discovery;
 SignalPad::FProtection Protection;
 SignalPad::FTriggerGate Reconnect;
 // Keep provisional zero-axis packets from arming the replay stick.
 bool PreviewGuard=false;
 FluxRoute::EState Observed=FluxRoute::EState::Waiting;
 int32 Scans=0,RoutedPads=0,PeakPads=0,ActiveDevice=INDEX_NONE;
 int32 LostDevice=INDEX_NONE;
 void OnDisconnect(int32 Device)
 {
  if(Device>=0&&Device==ActiveDevice){LostDevice=Device;ActiveDevice=INDEX_NONE;}
 }
 bool FrozenMovement=false;
#if !UE_BUILD_SHIPPING
 struct FSimulation
 {
  bool Enabled=false,Ready=false,Focused=true,Mapper=false;
  double Now=0.;
 } Fixture;
#endif
 bool Simulated=false,Hidden=false;
 bool Poll(AField& Field,APlayerController& PC);
 const TCHAR* Name()const;
 const TCHAR* Hint()const;
 FString Lab(const AField& Field)const;
};
