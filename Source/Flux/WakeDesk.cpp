#include "Wake.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

const TCHAR* FWake::Name(int Code)
{
 static const TCHAR* Names[]={TEXT("Off"),TEXT("Snare"),TEXT("Screen"),TEXT("Return"),
     TEXT("Anchor"),TEXT("Aegis"),TEXT("Rewind")};
 return Names[Wakecraft::Valid(Code)?Code:0];
}
void FWake::Bind(const UFluxSave& P)
{
 Pick=Wakecraft::Family(P.WakeTrack)>=0?P.WakeTrack:1;
}
bool FWake::Input(AField& F,APlayerController& PC,float Dt)
{
 Notice-=Dt;
 const bool Pull=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.45f||
  PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 const int Action=Pointer.Input(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),Pull,
  PC.WasInputKeyJustPressed(EKeys::J),PC.WasInputKeyJustPressed(EKeys::L),PC.WasInputKeyJustPressed(EKeys::G));
 if(!Action)return false;
 if(Action==9)return true;
 auto& P=*F.P;
 if(Action==2){
  if(!Wakecraft::Learned(P,Pick)){
   Hint=TEXT("Locked. Sign this route to work toward it.");
   Notice=1.7f;FluxSound(F.GetWorld(),13);return true;
  }
  P.WakeWorn=P.WakeWorn==Pick?0:Pick;
  F.Store();
  Notice=0;FluxSound(F.GetWorld(),17);
 }else{
  Pick=1+(Pick-1+6+Action)%6;
  Notice=0;FluxSound(F.GetWorld(),13);
 }
 return true;
}
void FWake::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 const auto& P=*F.P;
 const float S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float X=(C.SizeX-1280*S)*.5f,Y=(C.SizeY-720*S)*.5f;
 const FLinearColor White(.94f,.97f,1),Soft(.65f,.76f,.82f),Gold(1,.66f,.22f),Mint(.15f,.96f,.83f);
 const FLinearColor Color[]={FLinearColor(1,.54f,.20f),FLinearColor(.28f,.8f,1),Mint};
 auto Label=[&](const FString& V,float A,float B,float Size,FLinearColor Ink){
  FluxText(&C,V,X+A*S,Y+B*S,Size*S,Ink);
 };
 auto Rect=[&](float A,float B,float W,float D,FLinearColor Ink){H.DrawRect(Ink,X+A*S,Y+B*S,W*S,D*S);};
 static const TCHAR* Effect[]={
  TEXT("Stun 2 non-boss foes for 1.05s each."),
  TEXT("Catch two hostile bolts across your trail."),
  TEXT("Retrace to the start for 15 mana."),
  TEXT("Stun 1 non-boss foe for 1.85s. Gain up to 6 mana."),
  TEXT("Catch one bolt for 9% shield. Caps at 20%."),
  TEXT("Retrace to cut 2.5s off the priming spell.")
 };
 const int I=Wakecraft::Family(Pick);
 if(I<0)return;
 const auto Ink=Color[I];
 const int N=Wakecraft::Study(P,I),Code=Wakecraft::Worn(P);
 const auto Base=Wakecraft::Offer(P,Pick,0),Full=Wakecraft::Offer(P,Pick,3);
 const bool Own=Wakecraft::Learned(P,Pick);
 Rect(645,509,570,110,FLinearColor(.021f,.047f,.069f));Rect(645,509,4,110,Ink);
 for(int K=0;K<7;++K)Rect(661+K*14.f,532,11,6,K<N?Ink:K<Wakecraft::Need(Pick)?FLinearColor(.29f,.38f,.45f):FLinearColor(.098f,.19f,.23f));
 Label(FString::Printf(TEXT("WAKE   %d/6"),Pick),661,511,15,Ink);
 Label(Name(Pick),771,513,21,White);
 Label(FString::Printf(TEXT("%d/%d"),FMath::Min(N,Wakecraft::Need(Pick)),Wakecraft::Need(Pick)),882,516,16,Ink);
 Label(FString::Printf(TEXT("Worn   %s"),Name(Code)),987,514,18,Code?Mint:Soft);
 Label(Effect[Pick-1],661,541,17,White);
 FString Study;
 if(Base.Id<0)Study=TEXT("All six learned. Switch freely before any route.");
 else if(Base.After==Full.After)
  Study=FString::Printf(TEXT("Win   %s   %d > %d / 7"),Name(Base.Id+1),Base.Before,Base.After);
 else Study=FString::Printf(TEXT("Win   %s   %d > %d    /    %d with 3 seals"),
    Name(Base.Id+1),Base.Before,Base.After,Full.After);
 Label(Notice>0?Hint:Study,661,564,17,Notice>0?Gold:Soft);
 Label(TEXT("RS left/right  J/L    Browse"),661,589,16,Ink);
 Label(Own?(Code==Pick?TEXT("LT / G    Remove"):TEXT("LT / G    Wear")):
   TEXT("Sign to research"),971,589,16,Own?Mint:Gold);
}
void FWake::Reward(AField& F,const Wakecraft::FGrant& G)
{
 if(G.Id<0||G.After<=G.Before)return;
 const int Gift=G.Discovered();
 if(Gift){
  Prize=FString::Printf(TEXT("WAKE UNLOCKED    /    %s      Wear at the next junction with LT or G"),Name(Gift));
  FluxSoundAtGain(F.GetWorld(),542,.72f);
 }else{
  Prize=FString::Printf(TEXT("WAKECRAFT    /    %s      %d > %d of 7"),Name(G.Id+1),G.Before,G.After);
 }
}
FString FWake::Status(const AField& F,int Remaining)const
{
 const int Code=Wakecraft::Worn(*F.P);
 if(!Code||(!Window.Primed&&!Window.Active))return {};
 const FString Prefix=F.Summit.Active()||F.Dungeon.Active()||F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||F.Passage.Active()||F.Redoubt.Active()?FString(TEXT("Wake")):FString::Printf(TEXT("%d left"),Remaining);
 if(Window.Active){
  const TCHAR* Kind=Wakecraft::Family(Code)==2?TEXT("Retrace"):Name(Code);
  return FString::Printf(TEXT("%s   %s %.1fs"),*Prefix,Kind,Window.Live);
 }
 return F.DashCD>0?FString::Printf(TEXT("%s   Dash in %.1fs"),*Prefix,F.DashCD):
                    FString::Printf(TEXT("%s   B/Ctrl  %.1fs"),*Prefix,Window.Ready);
}
