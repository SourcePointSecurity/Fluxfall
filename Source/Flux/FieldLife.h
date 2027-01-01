#pragma once
#include "CoreMinimal.h"
namespace FluxStandards {struct FBanner;}
namespace Mech {struct FRig;}
namespace BreakshoreFauna {struct FRig;}

// Pose contract shared by field AI and the wildlife and walker rigs.
// The owner places the actor at B.At(85) with world yaw B.Turn and a uniform
// B.Scale. In local cm, the floor is -85 and positive X faces the player.
// A flying body's unscaled center is at local z=0. Flight and jumps move the
// root through B.Lift. All durations are seconds and all phases are [0,1].
namespace FluxLife
{
 enum class EKind : uint8 { Regular, Dart, Skitter, Kite, Crawler, Roller, Raspjaw, Gravebell, Dreadwing, BlindSun, Headsman,
  Slipfin, Embermoth, Rimehorn, Forkfin };
 struct FFrame {
  float Age=0,Dt=0,Speed=0,Phase=0; // Speed in cm/s. Phase is stride in radians.
  float Wind=0,Shot=0,Hit=0; // windup rises; shot recoil & hit fall from 1
  float Launch=0,Air=0,Land=0; // load, progress in flight, impact recovery
  float Fold=0,Lean=0,Pitch=0; // 0 vehicle .. 1 walker, bank -1..1, sight degrees
  float Stun=0,Guard=0;
  bool Still=false;
 };
}


class AField;
struct FHostile;
namespace Wildsignal { struct FRig; }
namespace Ironfold { struct FRig; }
namespace FluxLife
{
 enum class EMove : uint8 { None, Hop, Step, Bound };
 struct FUnit
 {
  // Species changes behavior and silhouette. B.Type remains the original
  // tactical seat for the mission, payout, squad and encounter director.
  TSharedPtr<FluxStandards::FBanner> Standard;
  TSharedPtr<Mech::FRig> MachineRig;
  TSharedPtr<BreakshoreFauna::FRig> Coastal;
  float ShelteredUntil=0;
  EKind Kind=EKind::Regular;
  EMove Move=EMove::None;
  int Paint=0,Build=0,Style=0,Direction=1,Moves=0;
  uint32 Ticket=0;
  float Elapsed=0,Change=0,Hold=0,Next=0,Run=0,Delay=0,Apex=0;
  float Grace=0,Approach=0,Alert=0,Recovery=0,Timer=0,Profile=1,Altitude=0;
  FVector Goal=FVector::ZeroVector,From=FVector::ZeroVector;
  // Walker deployment, aerial banking, bounds and pressure are local to
  // this life. No transient encounter state is written into the save slot.
  float Fold=0,Bank=0,Rise=0,HoldOpen=0,Engage=0,Shot=0,Scan=0,Limit=0;
  bool Enabled=false,Rear=false,Open=false,Contact=false,Shown=false,Far=false;
  bool Busy()const{return Move!=EMove::None;}
  bool Custom()const{return Kind!=EKind::Regular;}
  bool Aerial()const{
   return Kind==EKind::Dart||Kind==EKind::Kite||Kind==EKind::Dreadwing||Kind==EKind::BlindSun||
    Kind==EKind::Slipfin||Kind==EKind::Embermoth;
  }
 };
 struct FTraffic
 {
  bool Active=false;
  int Spawned=0,Flanks=0,Rear=0,Front=0,Left=0,Right=0,Leap=0,Slide=0,Land=0,Checks=0;
  int Eligible=0,Released=0,Last=0,Variety=0,Bounds=0,Flips=0,Darts=0,Bombs=0;
  unsigned StandardMask=0;
  int Officers=0,Broken=0,Signals=0,Defeated=0;
  int MechEligible=0,MechReleased=0,MechLast=0;
  int Pending=0;
  float LastRear=-100,LastMove=-100;
 };
 bool Recruit(AField& F,FHostile& B,int Override,float OldHealth);
 bool RecruitGuest(AField& F,FHostile& B,float StockHP,int32 Kind);
 void Begin(AField& F);
 void Arrive(AField& F,FHostile& B,int Override);
 void Plan(AField& F,FHostile& B,float Dt);
 bool Move(AField& F,FHostile& B,float Dt);
 void Steer(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Pace);
}

