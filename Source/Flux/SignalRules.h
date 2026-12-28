#pragma once

// Connection time uses the platform clock. Pausing combat, slowing time and
// hitting a frame hitch must not slow discovery or stretch the grace window.
namespace SignalPad
{
 constexpr double Grace=.30;
 struct FDiscovery
 {
  double NextCheck=0.,NextScan=0.,Since=-1.;
  bool Dirty=true,Fast=false;
  void Changed(bool Lost)
  {
   Dirty=true;
   if(Lost){Fast=true;NextScan=0.;}
  }
  bool Due(double Now)const{return Dirty||Now>=NextCheck;}
  // Ask the native backend to check all slots on its next input frame.
  // Connected slots are always read per frame by XInputInterface.
  bool Sample(double Now,bool Ready,bool MissingSlot=false)
  {
   Dirty=false;
   bool Scan=false;
   // A second, idle pad can mask the loss of a previously occupied slot.
   if(Ready&&!Fast&&!MissingSlot){
    Since=-1.;NextScan=0.;NextCheck=Now+.10;
   }else{
    if(Since<0.)Since=Now;
    const bool Recent=Now-Since<5.;
    NextCheck=Now+(Recent?.032:.125);
    if(Now>=NextScan){Scan=true;NextScan=Now+(Recent?.09:.40);}
   }
   Fast=false;
   return Scan;
  }
 };

 // A device can reappear after the player switched to the keyboard. Do
 // not let an already depressed trigger turn into a new attack. Keep the
 // two axes independent so one sticky switch cannot block the other.
 struct FTriggerGate
 {
  double Until=-1.;
  bool Left=false,Right=false,AwaitPacket=false;
  void Attach(double Now){Until=Now+.05;Left=Right=true;}
  void Sample(double Now,bool LT,bool RT)
  {
   if(Now<Until)return;
   Left&=LT;Right&=RT;
  }
  // The mapper can connect in the middle of a tick. The first button
  // packet may reach PlayerInput one frame later, even after a long hitch.
  // Cover both samples and the original 50 ms window. Never treat the
  // mapper's provisional zero axes as released triggers.
  bool Receive(double Now,bool NewDevice,bool LT,bool RT)
  {
   if(NewDevice)Attach(Now);
   const bool Guard=NewDevice||AwaitPacket||Now<Until;
   AwaitPacket=NewDevice;
   if(!Guard)Sample(Now,LT,RT);
   return Guard;
  }
 };
 enum class EHold { Live,Brief,Lost,Returned };
 struct FFrame
 {
  bool Ready=false,Playing=false,PadUse=false,KeyUse=false;
  bool ConfirmDown=false,ConfirmPressed=false,KeyboardContinue=false,Focused=true;
  bool ActiveLost=false;
 };
 struct FResult
 {
  bool Suspend=false,Cut=false,Resumed=false,Keyboard=false;
 };
 struct FProtection
 {
  EHold Hold=EHold::Live;
  double Start=0.,NeutralSince=-1.;
  bool WasReady=false,OnPad=false,Armed=false;
  int Losses=0,Recoveries=0;
  bool Visible()const{return Hold==EHold::Lost||Hold==EHold::Returned;}
  void Resume(FResult& R,bool Keyboard)
  {
   Hold=EHold::Live;Armed=false;OnPad=!Keyboard;
   R.Resumed=true;R.Keyboard=Keyboard;
   if(!Keyboard)++Recoveries;
  }
  FResult Step(double Now,const FFrame& In)
  {
   FResult Out;
   const bool Dropped=WasReady&&!In.Ready;
   WasReady=In.Ready;
   if(Hold==EHold::Live){
    if(In.Focused&&In.KeyUse)OnPad=false;
    else if(In.Focused&&In.Ready&&In.PadUse)OnPad=true;
    if((Dropped||In.ActiveLost)&&OnPad&&In.Playing){
     Hold=EHold::Brief;Armed=false;NeutralSince=-1.;Start=Now;Out.Cut=true;++Losses;
     // Never give control to a different, idle pad without a deliberate press.
     if(In.ActiveLost&&In.Ready)Hold=EHold::Returned;
    }
    if(Dropped&&!In.Playing)OnPad=false;
   }
   if(Hold==EHold::Live)return Out;
   // Consume the resume frame, including reconnect-generated button edges.
   Out.Suspend=true;
   if(!In.Playing|| (In.Focused&&In.KeyboardContinue)){
    Resume(Out,true);
   }else if(Hold==EHold::Brief&&Now-Start<Grace){
    if(In.Ready&&In.Focused)Resume(Out,false);
   }else if(!In.Ready){
    Hold=EHold::Lost;Armed=false;NeutralSince=-1.;
   }else{
    const bool Fresh=Hold==EHold::Returned&&Armed&&In.Focused&&In.ConfirmPressed;
    Hold=EHold::Returned;
    // A device can be visible to the mapper before its first button
    // packet reaches PlayerInput. Ignore that synthetic neutral frame.
    if(!In.Focused||In.ConfirmDown||In.ConfirmPressed)NeutralSince=-1.;
    else if(NeutralSince<0.)NeutralSince=Now;
    Armed=NeutralSince>=0.&&Now-NeutralSince>=.05;
    if(Fresh)Resume(Out,false);
   }
   return Out;
  }
 };
}
