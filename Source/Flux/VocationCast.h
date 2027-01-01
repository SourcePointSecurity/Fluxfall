#pragma once
#include "CoreMinimal.h"
#include "VocationArts.h"
#include "VocationKeys.h"
#include "VocationSeas.h"
#include "CallingActors.h"
#include "CallingGlyphs.h"

class AField;
class APlayerController;
class AFluxHUD;
class UFluxSave;
class UCanvas;
class AActor;
struct FHostile;

// Independent activations can overlap. A slot owns only targeting and visuals.
// All damage still uses the same guarded queue as the class signature.
struct FPathCast
{
 using EForm=FluxArts::EForm;
 using ETone=FluxArts::ETone;
 using EAction=FluxArts::EAction;
 using ESite=FluxArts::ESite;
 using EBeat=FluxArts::EBeat;
 using FGrant=FluxTalents::FGrant;
 using FTarget=TWeakObjectPtr<AActor>;
 FluxArts::FPlan Plan;
 CallingGlyphs::FPlate Plate;
 CallingActors::FRig Body;
 FVector Origin=FVector::ZeroVector,Aim=FVector::ZeroVector,Last=FVector::ZeroVector;
 FVector Forward=FVector::ForwardVector,Side=FVector::RightVector;
 FVector Anchor=FVector::ZeroVector,Seat=FVector::ZeroVector,Post=FVector::ZeroVector;
 FVector Course=FVector::ForwardVector,Trail=FVector::ZeroVector,Target=FVector::ZeroVector;
 FVector Spots[5]{};
 FTarget Lock,Prior;
 FLinearColor Color=FLinearColor::White;
 float CD=0,Period=1,Elapsed=0,Signal=0,Next=0,Paint=0,Wind=0,Grip=0,GuardTime=0,Alert=0,Stride=0;
 bool Up=false,Dismiss=false,Auxiliary=false;
 int Count=0,Hits=0,Deflect=0,Applied=0,Fired=0,Stamps=0,Set=0,Discharges=0;
 int Starts=0,Exits=0,Direct=0,Echoes=0,HitsTotal=0,Landed=0,Blocks=0,FocusHits=0;
 int LastBeat=-1;
 int Extra=-1,Recasts=0;
 bool SpentExtra=false;
 FluxSeas::FWindow Sea;
 FluxSeas::FOffer FollowOffer()const{
  return Up&&!Dismiss&&Plan.Valid()?Sea.Offer(Plan.Icon,Elapsed,Art().Span):FluxSeas::FOffer{};
 }
 FString FollowTag(bool ShowClock)const;
 bool FollowReady()const{return Up&&!Dismiss&&Plan.Valid()&&Sea.Open(Plan.Icon,Elapsed,Art().Span);}
 const char* FollowName()const{return FluxSeas::Read(Plan.Icon).Title(Sea.Done);}
 bool FollowUp(AField& F);
 bool Armed()const{return Up&&Extra>=0&&!SpentExtra&&Elapsed>=.18f&&!Dismiss;}
 bool Recast(AField& F);
 const FluxArts::FArt& Art()const{return *Plan.Cast;}
 EForm Form()const{return Art().Form;}
 ETone Tone()const{return Art().Tone;}
 // A distinct second press can return after the initial pulse, even at 24 Hz.
 bool CanReturn()const{return Up&&Form()==EForm::Recall&&Stride==0&&!Dismiss&&Elapsed>=.18f;}
 bool Moving()const{return Form()==EForm::Summon||Form()==EForm::Orbit;}
 float Progress()const{return FMath::Clamp(Elapsed/Art().Span,0.f,1.f);}
 FGrant Status()const;
 void Begin(AField& F);
 void Tick(AField& F,float Dt);
 void Fire(AField& F,int Part);
 void Travel(AField& F,float Dt,float Was);
 void Finish(AField& F);
 void Hide();
 void Destroy();
 float Guard(AField& F);
 void UpdateArt(AField& F);
 void Impact(AField& F,FVector Point,float Width=1)const;
 void Link(AField& F,FVector From,FVector To,float Width=1)const;
 void Ring(AField& F,FVector Point,float Radius,int Sides=9,float Start=0,float Angle=360)const;
 void Trigger(AField& F,EBeat Beat);
 void Resolve(AField& F,const FluxArts::FEvent& Event,bool Pinned,bool Encore=false);
 FVector Point(AField& F,ESite Where)const;
 int Pick(AField& F,FVector From,float Reach,FTarget Skip={},bool AimOnly=false)const;
 bool Touch(AField& F,int Index,FVector From,float Scale,const FGrant& Buff,bool Ray=true);
 int Burst(AField& F,FVector Spot,float Radius,float Scale,const FGrant& Buff,float Cone=-1,int Limit=8);
 void Beam(AField& F,FVector From,FVector To,float Scale,const FGrant& Buff,float Radius,int Limit=6);
 void Afterglow(AField& F,EAction Action,const FVector& Where)const;
 void Glyph(AField& F);
};
struct FPathCombat
{
 FluxPathKeys::FGrip Grip;
 TWeakObjectPtr<UFluxSave> Owner;
 int Id=-1,Pins=-1,Recent=-1;
 int64 Build=-1;
 bool Loan=false;
 float Notice=0,EchoTime=0;
 int EchoSlot=-1;
 FString Tip;
 FPathCast Slots[FluxClasses::Cols];
 bool Active()const{return Slots[0].Up||Slots[1].Up||Slots[2].Up;}
 void Cancel();
 void Reset();
 void Bind(AField& F);
 bool Launch(AField& F,int Col);
 float Guard(AField& F,float Power);
 FluxPathKeys::FAction Read(AField& F,APlayerController& PC,bool Aiming,float Dt);
 void Tick(AField& F,float Dt);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const;
};
