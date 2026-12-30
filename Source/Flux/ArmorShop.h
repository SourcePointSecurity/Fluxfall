#pragma once
#include "CoreMinimal.h"
#include "Attire.h"
#include "FieldSuit.h"
#include "MantleWorkshop.h"
#include "CapeArts.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

namespace FluxDressing
{
 FLinearColor Color(int Tier);
 FLinearColor Dye(int Index);
 FString Name(int Id);
 FString Short(int Id);
 FFieldSuit::FKit Figure(const UFluxSave& P,int32 Slot=-1,int32 Id=-1,int32 Tint=0,int32 Code=0);
}

struct FArmorShop
{
 enum class EPrompt:uint8 {None,Purchase,Move,ExitTree};
 bool Active=false,Zoom=false,Compare=false,Training=false,Drag=false,OriginalHidden=false;
 bool Auto=true,Ready=false,Unworn=false;
 int32 Slot=0,Choice=0,Dye=0,Draft=0,Track=0,Ask=0,Previous=-1,LastDir=0;
 int32 Recent=INDEX_NONE;
 EPrompt Prompt=EPrompt::None;
 FFieldSuit Figure;
 VictoryMantles::FCollection Mantles;
 float Yaw=-17,Pitch=0,YawSpeed=0,Fov=94,DragX=0,DragY=0,Repeat=0,Idle=0;
 FString Notice;
 int32 Id()const{return FluxAttire::Item(Slot,Choice);}
 bool Pending(const UFluxSave& P)const;
 void Open(AField& F);
 void Leave(AField& F,APlayerController* PC=nullptr);
 void Select(AField& F,int32 SlotId,int32 Cut=INDEX_NONE);
 void View(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept,float Dt);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Apply(AField& F,bool Remove=false);
 void Keep(AField& F,const FString& Feedback);
};

struct FAttireCombat
{
 enum ETrigger:int { Dash,FinishReload,Spell,Kill };
 VictoryMantles::FRelay Relay;
 CapeFlight::FWeave Weave;
 float Next[FluxAttire::Cuts]{};
 int32 Procs=0,Last=INDEX_NONE,Rolls=0;
 float Until=0;
 FString Notice;
 void Clear(){Weave.Clear();*this=FAttireCombat{};}
 void Trigger(AField& F,ETrigger Act);
 void Credit(AField& F,bool Major);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
};
