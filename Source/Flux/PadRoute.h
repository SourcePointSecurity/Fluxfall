#pragma once

// A key event, a device descriptor by itself or a connected keyboard
// never counts as an assigned XInput controller.
namespace FluxRoute
{
 enum class EState { Waiting,Missing,Unassigned,Other,Ready };
 struct FScan
 {
  EState Value=EState::Missing;
  void Consider(bool Connected,bool IsXInput,bool Assigned,bool Routed)
  {
   if(!Connected||!IsXInput||Value==EState::Ready)return;
   if(Assigned&&Routed)Value=EState::Ready;
   else if(Assigned)Value=EState::Other;
   else if(Value==EState::Missing)Value=EState::Unassigned;
  }
 };
 struct FStatus
 {
  EState State=EState::Waiting;
  float LastUse=-100.f,NoticeUntil=-1.f;
  bool Suspect=false;
  bool Ready()const{return State==EState::Ready;}
  bool Warn(float Time)const{return !Ready()&&Time<NoticeUntil;}
  void Observe(EState Next,float Time,bool PadActivity,bool MouseOrKeys,bool Playing)
  {
   if(MouseOrKeys||!Playing){LastUse=-100.f;NoticeUntil=-1.f;}
   // Ignore a single transient remap. No gameplay input waits on this debounce.
   if(Ready()&&Next!=EState::Ready&&!Suspect){Suspect=true;return;}
   Suspect=false;
   if(Ready()&&Next!=EState::Ready&&Playing&&Time-LastUse<=5.f)NoticeUntil=Time+3.5f;
   if(Next==EState::Ready){
    NoticeUntil=-1.f;
    if(PadActivity&&!MouseOrKeys&&Playing)LastUse=Time;
   }else LastUse=-100.f;
   State=Next;
  }
 };
}
