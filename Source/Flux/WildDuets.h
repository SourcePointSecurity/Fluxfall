#pragma once
#include "CoreMinimal.h"
#include "WildDuetRules.h"

class AField;
class AActor;
class UFluxSave;
struct FHostile;
namespace WildDuet { struct FSilk; }

// Lifetime is the current encounter. No input polling, new bindings, save
// fields, progression writes, autonomous casts or persistent combat timers.
struct FWildDuets
{
 using FActorKey=TWeakObjectPtr<AActor>;
 WildDuet::FClock Clock;
 TWeakObjectPtr<UFluxSave> Owner;
 TSharedPtr<WildDuet::FSilk> Silk;
 FActorKey Candidate,Subject,Payee,Taken[WildDuet::MaxTargets]{};
 FVector Origin=FVector::ZeroVector,Aim=FVector::ZeroVector;
 FVector Forward=FVector::ForwardVector,Side=FVector::RightVector;
 int Hero=-1,Stage=-1,Weapon=-1;
 int Openings=0,Launches=0,Contacts=0,Grants=0,Beats=0,Blocked=0,Painted=0;
 float TaggedAt=-1,DPS=0,Acknowledged=0,Feedback=0,Delivered=0;
 bool Issuing=false,Practice=false,Success=false,ExtraPaid=false;
 void Reset();
 void Stop();
 void Arm(AField& F,const FluxArts::FPlan* Path=nullptr,bool Loan=false);
 void Note(const AField& F,const FHostile& B);
 bool Match(const AField& F,const FHostile& B);
 void Receive(AField& F,const FHostile& B,float Before,float Amount,bool Crit,bool Direct);
 void Tick(AField& F,float Dt);
 void Display(AField& F);
 bool Cue()const{return Clock.Primed()||Clock.Active()||Feedback>0;}
 FString Label()const;
 FString Detail()const;
 bool Eligible(const AField& F)const;
private:
 void Strike(AField& F,int Beat);
 void Reward(AField& F);
 void Hide();
};
