#pragma once
#include "CoreMinimal.h"
#include "RejoinRules.h"

class AField;
class APlayerController;
class UGameViewportClient;

struct FFireRejoin
{
 void Begin(AField& Field);
 void End();
 void Read(AField& Field,APlayerController& PC);
 void CancelActions(AField& Field);
 bool Foreground=true;
 float Trigger=0;
 bool Mouse=false,BlockPad=false,LensBlocked=false;
#if !UE_BUILD_SHIPPING
 struct FFixture
 {
  bool Enabled=false,Focus=true,Click=false;
  float Pressure=0;
  int Interruptions=0;
 } Sim;
 RejoinPolicy::FGate& Synthetic(){return Gate;}
 void BeginLoopback(AField& Field);
 bool Attached()const{return Button.IsValid()||Device.IsValid()||Activation.IsValid();}
#endif
private:
 RejoinPolicy::FGate Gate;
 bool Listening=false,SeenViewportFocus=false,LensEdge=false;
 int32 LensDevice=INDEX_NONE;
 TWeakObjectPtr<UGameViewportClient> View;
 FDelegateHandle Button,Device,Activation;
 void Watch(AField& Field,UGameViewportClient* Client);
 void Detach();
};
