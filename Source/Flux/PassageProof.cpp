#include "Field.h"
#if WITH_EDITOR && !UE_BUILD_SHIPPING
#include "Wildhunt.h"
#include "ProceduralMeshComponent.h"
#include "SignalPlan.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Disposable Expedition test. Only Drive() supplies player inputs. Nothing in
// the mission writes the actor transform, targeting, profile or encounter.
namespace PassageProof
{
enum EButton { Up,Right,Accept,Next,Atlas,Previous,Reload,Hero,Count };
struct FPad
{
 float X=0,Y=0,Yaw=0,Pitch=0,LT=0,RT=0;
 int Keys=0;
 void Push(EButton K){Keys|=1<<K;}
};
struct FRun
{
 TWeakObjectPtr<UFluxSave> Original,Profile;
 FFluxNav Route;
 FString Tape;
 const TCHAR* Action=TEXT("title");
 bool Hunting=false,Done=false,Prepared=false,Inside=false,Fallen=false,Reward=false,Shots=false;
 int Buttons=0,Frames=0,Photo=0,Stage=-1,Checkpoint=0,Leg=0,Retries=0,Attacks=0;
 int Guards[3]{},Notes[3]{},LastAmmo=-1,Verses=0,Bells=0,HoldHeal=0;
 float Progress=0,Report=0,Skill=0,NextRoute=0,NextFire=0;
 double Walked=0;
 FVector Last=FVector::ZeroVector,Target=FVector::ZeroVector,Station=FVector::ZeroVector;
 int TargetType=-1;
 FString Root()const{return FPaths::ProjectSavedDir()/TEXT("Verification/PassageProof");}
 void Drive(APlayerController& PC,const FPad& P,float Dt)
 {
  static const FKey Key[]={EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_FaceButton_Bottom,
   EKeys::Gamepad_RightShoulder,EKeys::Gamepad_Special_Right,EKeys::Gamepad_LeftShoulder,
   EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_DPad_Down};
  static_assert(UE_ARRAY_COUNT(Key)==Count);
  const auto D=FInputDeviceId::CreateFromInternalId(0);
  auto Axis=[&](FKey K,float V){PC.InputKey(FInputKeyEventArgs(nullptr,D,K,V,Dt,1,FPlatformTime::Cycles64()));};
  Axis(EKeys::Gamepad_LeftX,P.X);Axis(EKeys::Gamepad_LeftY,P.Y);
  Axis(EKeys::Gamepad_RightX,P.Yaw);Axis(EKeys::Gamepad_RightY,P.Pitch);
  Axis(EKeys::Gamepad_LeftTriggerAxis,P.LT);Axis(EKeys::Gamepad_RightTriggerAxis,P.RT);
  for(int I=0;I<Count;++I)if((Buttons^P.Keys)&(1<<I))
   PC.InputKey(FInputKeyEventArgs(nullptr,D,Key[I],(P.Keys&(1<<I))?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  Buttons=P.Keys;
  Tape.Appendf(TEXT("%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d\n"),Frames++,P.X,P.Y,P.Yaw,P.Pitch,P.LT,P.RT,P.Keys);
 }
 void Snap(int Id,const TCHAR* Name)
 {
  if(!Shots||(Photo&(1<<Id)))return;
  Photo|=1<<Id;
  FScreenshotRequest::RequestScreenshot(Root()/FString::Printf(TEXT("SignalProof_%s.png"),Name),false,false);
 }
 void State(const AField& F)const
 {
  const auto& L=F.Lantern;
  UE_LOG(LogTemp,Display,TEXT("PassageProof t=%.2f %s stage=%d leg=%d secured=%d/%d notes=%d hp=%.1f ammo=%d reload=%.2f here=%s yaw=%.1f pitch=%.1f goal=%s target=%d at=%s"),
   F.Clock,Action,Stage,Leg,L.Secured,L.Sent,L.FloorHits,F.HP,F.Ammo,F.Reload,*F.GetActorLocation().ToCompactString(),
   F.GetControlRotation().Yaw,F.GetControlRotation().Pitch,*Station.ToCompactString(),TargetType,*Target.ToCompactString());
  for(const auto& B:F.Bots)UE_LOG(LogTemp,Display,TEXT("PassageProof enemy=%d hp=%.1f pos=%s blocked=%.2f"),
    B.Type,B.HP,*B.Pos.ToCompactString(),B.Blocked);
 }
 void Stop(AField& F,const TCHAR* Error)
 {
  Done=true;
  if(!Error){
   const FString File=Root()/TEXT("First60.csv");
   if(!IFileManager::Get().FileExists(*File)&&
      !FFileHelper::SaveStringToFile(Tape,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting))
    Error=TEXT("cannot archive inputs");
  }
  if(Error){
   F.TrialFail=true;State(F);
   UE_LOG(LogTemp,Error,TEXT("PassageProof FAIL %s frame=%d"),Error,Frames);
  }else{
   UE_LOG(LogTemp,Display,TEXT("PassageProof PASS seed=758 frames=%d t=%.2f movementCm=%.0f guards=9 notes=9 verses=%d cuts=%d shots=%d deaths=%d frameId=415 wave=5"),
    Frames,F.Clock,Walked,Verses,Bells,Attacks,Retries);
  }
  FPlatformMisc::RequestExit(false);
 }
 const TCHAR* Board(AField& F,float T,float Before,FPad& Pad)
 {
  auto Tap=[&](float At,EButton K){if(T>=At&&T<At+.085f)Pad.Push(K);};
  if(Before<=0){
   Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
   Original=F.P.Get();
   if(F.P->JourneyId||F.Ready||F.P->SaveRevision()!=0)return TEXT("expected disposable campaign");
   IFileManager::Get().MakeDirectory(*Root(),true);
   Tape=TEXT("frame,lx,ly,rx,ry,lt,rt,buttons\n");
  }
  Tap(.36f,Up);Tap(.70f,Right);
  if(T>=.97f&&!Prepared){
   if(!F.Journey.Screen.Open||F.Journey.Screen.Selected!=1||!F.JourneyFiles.IsValidIndex(1))return TEXT("journey picker");
   auto* P=F.JourneyFiles[1].Get();
   if(!P||P==F.P.Get()||P->CampaignSeed||P->JourneyId!=1||P->Wave!=1||P->Level!=1||P->SaveRevision()!=0||
       P->Equipped||!P->GunXP.IsValidIndex(0)||P->Owned.Contains(415)||P->ReadOnly())return TEXT("expected empty expedition preview");
   // The only fixture. No changes to starting skills, gear quality or stock hero.
   P->CampaignSeed=758;P->Level=7;P->Wave=5;P->TrekPaid=1;P->GunXP[0]=780;
   Profile=P;Prepared=true;
   UE_LOG(LogTemp,Display,TEXT("PassageProof profile level=7 gun=0 mk=%d wave=5"),P->GunLevel(0));
  }
  Tap(1.12f,Accept);Tap(1.66f,Next);Tap(2.05f,Accept);
  if(T>1.46f&&(F.P.Get()!=Profile.Get()||F.P->Wave!=5||F.P->JourneyId!=1||F.Seed!=758))return TEXT("journey activation");
  if(T>2.35f&&(!F.Ready||F.P->Hero!=1||!F.Trek.Choosing(F)))return TEXT("Moss deployment");
  Tap(2.56f,Atlas);Tap(2.97f,Previous);
  if(T>=3.26f){
   if(!F.Lantern.Reading||F.Lantern.Selection||F.Lantern.Grade)return TEXT("standard voyage");
   if(T>3.78f&&!F.Lantern.Confirm)return TEXT("confirmation");
   Snap(0,TEXT("Voyage"));
  }
  Tap(3.47f,Accept);Tap(3.94f,Accept);
  return T>4.5f?TEXT("entry timeout"):nullptr;
 }
};
const TCHAR* Play(AField& F,FRun& J,FPad& Pad,float Dt)
{
 const float T=F.Clock;
 auto& P=*F.P;const auto& L=F.Lantern;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(P.JourneyId!=1||&P!=J.Profile.Get()||P.Wave!=5||P.Equipped||P.SaveRevision()||P.ReadOnly()||P.TrekHall||P.TrekPaid!=1)
  return TEXT("unexpected campaign, loadout or storage change");
 if(L.Unbound)return TEXT("quest integrity");
 if(J.Reward){
  J.Action=TEXT("return");
  if(!F.Clear&&F.Trek.Choosing(F)){
   if(Site||L.Active()||P.BeaconPick||P.BeaconClears[0]!=1||!P.Owned.Contains(415)||P.BeaconIssued!=1||
      !J.Original.IsValid()||J.Original->Wave!=1||J.Original->JourneyId||J.Original->SaveRevision()||J.Original->Owned.Contains(415))
    return TEXT("junction or payout isolation");
   J.Stop(F,nullptr);
  }
  return nullptr;
 }
 if(!Site||(!L.Won&&!L.Signed(F))||L.Hard()||L.Ticket.Frame||!F.Ready||F.Menu)return TEXT("unexpected travel or menu");
 const int D=L.Ticket.Stage;
 if(D<0||D>3||(!L.Won&&D!=P.BeaconStep))return TEXT("checkpoint mismatch");
 if(F.Dead){
  if(!J.Fallen){
   J.State(F);J.Fallen=true;J.Action=TEXT("retry");
   if(++J.Retries>3)return TEXT("retry ceiling");
  }
  return nullptr; // default FPad releases every button and axis
 }
 if(F.Wait>0&&!L.Won)return nullptr;
 const FVector Here=F.GetActorLocation(),Feet=F.Nav.OnFloor(Here),Eye=F.Eye->GetComponentLocation();
 const FRotator Look=F.GetControlRotation();
 const auto Face=Look.Vector();
 if(!J.Inside||J.Fallen||D!=J.Stage){
  if(D<J.Checkpoint||D>J.Checkpoint+1||(D!=J.Checkpoint&&J.Fallen))return TEXT("skipped or lost deck");
  J.Checkpoint=D;J.Stage=D;J.Leg=!D?0:J.Fallen?(D==1?4:7):(D==1?1:D==2?5:7);
  J.Hunting=false;J.Inside=true;J.Fallen=false;J.Last=Here;J.LastAmmo=F.Ammo;J.NextRoute=0;J.HoldHeal=0;
  J.Route=F.Nav;J.Progress=T;J.Report=T+9;
  UE_LOG(LogTemp,Display,TEXT("PassageProof checkpoint %d t=%.2f deaths=%d at=%s"),D,T,J.Retries,*Here.ToCompactString());
 }
 J.Walked+=FVector::Dist2D(J.Last,Here);J.Last=Here;
 if(J.LastAmmo>F.Ammo)J.Attacks+=J.LastAmmo-F.Ammo;
 J.LastAmmo=F.Ammo;
 if(L.Won){
  if(!F.Clear||!L.Reward.NewFrame||L.Reward.Gun!=415||!P.Owned.Contains(415)||P.BeaconClears[0]!=1||
     J.Verses<3||L.Secured!=1||J.Attacks<9||J.Walked<9600.)return TEXT("unverified payment");
  for(int I=0;I<3;++I)if(J.Guards[I]!=2+I||J.Notes[I]!=2+I)return TEXT("missing guards or notes");
  J.Snap(4,TEXT("Payment"));J.Reward=true;return nullptr;
 }
 if(F.Clear||P.BeaconIssued||P.Owned.Contains(415))return TEXT("early reward");
 if(D<3&&(L.Secured>J.Guards[D]||L.FloorHits>J.Notes[D])){
  J.Guards[D]=FMath::Max(J.Guards[D],L.Secured);J.Notes[D]=FMath::Max(J.Notes[D],L.FloorHits);
  J.Progress=T;
 }
 if(T>J.Report){J.State(F);J.Report=T+9;}
 if(T-J.Progress>60.f)return TEXT("60s without route, kill, verse or receiver progress");
 // The negative-Y solar rail is open from the garden. Pass the lower
 // promenade's arches before turning across the middle landing.
 const FVector Marks[]={{0,0,0},{-240,0,0},{-240,-2048,0},{3560,-2048,512},{3560,0,512},
                       {3560,-1024,512},{7650,-1024,1024},{7740,-440,1024},Site->Escape};
 const bool Exit=D==3&&L.Secured==1;
 const int End=Exit?8:D==0?0:D==1?4:7;
 if(Exit)J.Leg=8;
 while(J.Leg<End&&FVector::Dist(Feet,Marks[J.Leg])<98.){++J.Leg;J.Progress=T;}
 J.Station=Marks[J.Leg];
 const double Remaining=FVector::Dist(Feet,J.Station);
 const bool Puzzle=D<3&&L.Puzzle.Live()&&L.Secured==2+D;
 const bool Solved=D<3&&L.Puzzle.Reply==SignalRiddle::EReply::Solved;
 int Visible=-1,Closest=-1;
 double Score=1e12,Near=1e12;
 J.TargetType=-1;J.Target=J.Station;
 auto Free=[&](FVector To){return !F.GetWorld()->LineTraceTestByChannel(Eye,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));};
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];const double Dist=FVector::Dist(Here,B.Pos);
  if(D==3){
   if(B.Type!=33||!B.CrownFight||!B.CrownFight->Keeper)return TEXT("wrong guardian");
   const auto& Boss=*B.CrownFight;
   if(Boss.Verses>J.Verses){J.Verses=Boss.Verses;J.Progress=T;}
   J.Bells=FMath::Max(J.Bells,Boss.Beat.Cracks);
  }
  if(Dist<Near){Near=Dist;Closest=I;}
  if(Dist>=Score)continue;
  for(int K:{3,2,1}){
   const FVector Point=B.Boss()?Wildhunt::Aim(B):Wildhunt::Sample(B,K).Center;
   if(!Free(Point))continue;
   Score=Dist;J.Target=Point;Visible=I;J.TargetType=B.Type;break;
  }
 }
 const bool Hostile=Visible>=0;
 FVector Travel=J.Station;
 bool Pursue=false;
 if(Hostile||Closest<0)J.Hunting=false;
 if(!Hostile&&Closest>=0&&D<3&&J.Leg==End&&(Remaining<180.||J.Hunting)){
  J.Hunting=true;
  Travel=F.Bots[Closest].Pos;J.TargetType=F.Bots[Closest].Type;J.Target=Travel;Pursue=true;
 }
 if(Puzzle){
  bool Seen=false;
  for(int K=0;K<3;++K)if(L.Puzzle.Sockets[K]==L.Puzzle.Target()&&L.Targets[K].IsValid()){
   J.Target=L.Targets[K]->GetComponentLocation();Seen=Free(J.Target);break;
  }
  if(!Seen&&Remaining<80.)return TEXT("occluded resonator from tested stand");
 }
 const double Gap=FVector::Dist(Feet,Travel);
 J.Action=Exit?TEXT("claim"):Hostile?D==3?TEXT("keeper"):TEXT("guard"):Pursue?TEXT("pursue"):Puzzle?TEXT("tune"):TEXT("traverse");
 const double Stop=Pursue?56.:J.Leg==End?46.:72.;
 FVector Walk=FVector::ZeroVector;
 if(!Solved&&Gap>Stop){
  FVector Toward=(Travel-Feet).GetSafeNormal2D();
  if(Pursue||!F.Nav.Line(Feet,Travel)){
   if(T>=J.NextRoute){J.Route.Update(Travel);J.NextRoute=T+.24f;}
   auto Detour=J.Route.Direction(Feet);
   if(!Detour.IsNearlyZero())Toward=Detour;
  }
  Walk=Toward*FMath::Clamp(.33+Gap/260.,.55,1.);
 }
 const auto Move=FRotator(0,Look.Yaw,0).UnrotateVector(Walk);
 Pad.X=float(Move.Y);Pad.Y=float(Move.X);
 const bool Pointing=Hostile||Puzzle;
 const auto Need=Pointing?(J.Target-Eye).Rotation():!Walk.IsNearlyZero()?Walk.Rotation():FRotator(0,Look.Yaw,0);
 auto Steer=[&](double Angle,double Rate){
  const double Error=FRotator::NormalizeAxis(Angle);
  const double Scale=FMath::Max(3.,Rate*Dt*2.25)*(1.-.4*F.Aim);
  return FMath::Abs(Error)<.17?0.f:float(FMath::Sign(Error)*(.32+.68*FMath::Min(1.,FMath::Abs(Error)/Scale)));
 };
 Pad.Yaw=Steer(Need.Yaw-Look.Yaw,225.);Pad.Pitch=Steer(Need.Pitch-Look.Pitch,165.);
 const double Cos=Need.Vector()|Face;
 const bool Aligned=Cos>.99955;
 if(Hostile&&D==3&&F.Bots[Visible].CrownLit&&Cos>.969)J.Snap(3,TEXT("Keeper"));
 if(Hostile&&D==0&&Aligned)J.Snap(1,TEXT("Garden"));
 if(Puzzle&&D==1&&L.Puzzle.Listening()&&Aligned)J.Snap(2,TEXT("Resonance"));
 if(!Exit&&!Solved){
  const bool Heal=F.HP<P.MaxHP()*.67f&&F.Heal<=0;
  if(Heal)++J.HoldHeal;else J.HoldHeal=0;
  Pad.LT=!Heal&&Pointing&&Cos>.955?1.f:0.f;
  if(Hostile&&Aligned)Pad.RT=1.f;
  if(Puzzle&&J.Leg==End&&Remaining<85.&&L.Puzzle.Listening()&&F.Fire<=0&&F.Reload<=0&&F.Ammo>0&&T>J.NextFire){
   const FVector Line=J.Target-Eye;
   const double Along=Line|Face;
   if(Along>60.&&(Line-Face*Along).SizeSquared()<24.*24.){
    Pad.RT=1.f;J.NextFire=T+.18f;
   }
  }
  if(!Hostile&&!Puzzle&&F.Ammo<P.Magazine()/2&&F.Reload<=0)Pad.Push(Reload);
  if(T>=J.Skill){
   if(Heal&&J.HoldHeal>=4)Pad.Push(Previous);
   else if(!Heal&&Hostile&&F.HP<P.MaxHP()*.76f&&F.HeroCD<=0)Pad.Push(Hero);
   else if(!Heal&&Hostile&&D<3&&Aligned&&F.Aim>.7f&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost)Pad.Push(Previous);
   if(Pad.Keys&((1<<Previous)|(1<<Hero)))J.Skill=T+.44f;
  }
 }
 return nullptr;
}


}

void FluxPassageProof(AField& F,float PreviousTime)
{
 using namespace PassageProof;
 static FRun J;
 if(J.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Cmd=FCommandLine::Get();
 const float Dt=F.Clock-PreviousTime;
 if(!F.Test||!F.TrialMode||!F.P||!PC||F.Automation||F.Story||F.Practice||F.Proof.Active||
    !FParse::Param(Cmd,TEXT("FluxTrial"))||!FParse::Param(Cmd,TEXT("FluxPassageProof"))||
    !FParse::Param(Cmd,TEXT("RenderOffscreen"))||!FParse::Param(Cmd,TEXT("NoGamepad"))){
  J.Stop(F,TEXT("requires isolated offscreen controller trial"));return;
 }
 FPad Pad;
 const TCHAR* Error=nullptr;
 if(F.TrialFail)Error=TEXT("earlier failure");
 else if(FMath::Abs(Dt-1.f/60.f)>.0001f)Error=TEXT("requires fixed 60 Hz");
 else if(F.Clock>270.f)Error=TEXT("270s deadline");
 else if(!J.Inside&&!F.Lantern.Active())Error=J.Board(F,F.Clock,PreviousTime,Pad);
 else Error=Play(F,J,Pad,Dt);
 if(J.Done)return;
 J.Drive(*PC,Error?FPad{}:Pad,Dt);
 if(Error)J.Stop(F,Error);
}
#endif
