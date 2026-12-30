#include "Field.h"
#include "RuneStroke.h"
#if !UE_BUILD_SHIPPING
#include "FluxWeakspot.h"
#include "Wildhunt.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// EdgeArtsTrial earns Drive from zero on each weapon and checks the live
// inputs. This fixture preloads the meter, then tests the second contact
// with actors moving, departing, behind cover or dying on the return.
void FluxRuneTrial(AField& F,APlayerController& PC,float Before)
{
 struct FTrial
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Cover;
  int Step=0,Index=0,Checks=0,Seen=0,Hits=0,Shots=0,Blocks=0,Pulses=0,Prior=0,XP=0,Gun=0,Kills=0;
  float At=0,Health=0,PullStart=0;
  bool Down=false,Mutation=false,Shot=false,Done=false;
 };
 static FTrial R;
 if(Before<=0.f||R.Owner.Get()!=&F){R=FTrial{};R.Owner=&F;}
 if(R.Done||F.Clock<.17f)return;
 auto& E=F.Blades;
 auto& Arts=E.Arts;
 auto& Rune=Arts.Rune;
 auto& Flow=Arts.Flow;
 const float Now=F.Clock,Time=Now-R.At;
 const TCHAR* Args=FCommandLine::Get();
 auto Finish=[&](bool Good){
  R.Done=true;
  if(R.Cover.IsValid())R.Cover->Destroy();
  F.TrialFail|=!Good;
  UE_LOG(LogTemp,Display,TEXT("Runearms complete %s modes=%d casts=%d pulses=%d blocks=%d lamps=%d drag=%d retire=%d views=%d checks=%d writes=%d"),
   Good?TEXT("PASS"):TEXT("FAIL"),R.Seen,R.Index,R.Pulses,R.Blocks,Rune.Relief,Rune.Dragged,Rune.Resolved,
   R.Shots,R.Checks,F.P?int(F.P->SaveRevision()):-1);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* Why){
  ++R.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("Runearms FAIL %s step=%d index=%d mode=%d t=%.3f state=%.3f contacts=%d paid=%d resolved=%d"),
    Why,R.Step,R.Index,Rune.Mode,Now,Rune.Time,Rune.Contacts,Arts.Paid,Rune.Resolved);
   Finish(false);
  }
  return Good;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&!F.Dead&&
  F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&F.Clock<65.f&&
  FParse::Param(Args,TEXT("FluxRuneArms"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad")),
  TEXT("isolated player and clock")))return;
 auto& P=*F.P;
 auto& B=P.Edges;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Press=[&](bool Down){
  R.Down=Down;
  PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightThumbstick,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 if(!R.Step){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=5;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;P.QuickEnabled=false;
  F.Sector();
  if(F.Bots.Num()==1)F.AddBot(0);
  F.Spawn=999;F.Anomaly=0;F.ToastTime=F.Aim=F.Swap=0;
  PC.SetControlRotation(FRotator::ZeroRotator);
  if(!Check(F.Bots.Num()>=2&&B.Total()==EdgeLaw::Families&&!E.Open,TEXT("stable opening")))return;
  for(int Kind=8;Kind<12;++Kind)B.Gain(Kind*12,EdgeArts::Root(EdgeArts::Apex));
  R.Kills=P.Kills;R.Gun=P.GunXP[P.Equipped];R.Step=1;R.At=Now;
  return;
 }
 for(auto& B0:F.Bots){B0.Stun=999;B0.Attack=999;}
 if(!Check(P.GunXP[P.Equipped]==R.Gun&&!F.Menu&&!F.Bots.IsEmpty()&&!F.Clear,TEXT("no gun credit or menu leak")))return;
 constexpr int Moves[]={16,17,18,19,20,21,22,23,16,19,17,21,20,18,16};
 constexpr int Scenes=UE_ARRAY_COUNT(Moves);
 if(R.Index==Scenes){
  if(!Check(!R.Down&&!Rune.Active()&&!Rune.Mesh.IsValid()&&Rune.Resolved==14&&Rune.Casts==15&&
   Rune.Relief==1&&Rune.Blocks==3&&R.Blocks==3&&Rune.Dragged==1&&R.Seen==8&&R.Pulses==7&&
   P.Kills==R.Kills+1&&E.Downs==1&&Arts.Paid==15,TEXT("complete effects, single takedown, no leaked meshes")))return;
  Finish(true);return;
 }
 const int N=R.Index,Mode=Moves[N],Family=Mode/2,Id=Family*EdgeLaw::Variants;
 if(R.Step==1){
  if(Time<.18f)return;
  if(!Check(F.Bots.Num()>=2&&!E.Active()&&!Rune.Active(),TEXT("previous cast retired")))return;
  auto& V=F.Bots[0];
  const int Code=(Mode%2)|((N==5||N==9||N==11||N==13)?1<<EdgeArts::Signature:0);
  if(!Check(B.Equip(Id)&&B.SetArt(Family,Code),TEXT("correct family and signature")))return;
  B.Layout=0;Flow={};Flow.Family[Family].Drive=3;E.ChainTime=E.Boost=E.BoostPower=0;
  R.Hits=Rune.Contacts;R.Prior=Rune.Casts;R.XP=B.Marks(Family);
  R.Mutation=R.Shot=false;
  const double Distance=Mode==22?343.:N==9?365.:Mode==16?221.:192.;
  V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(Distance,0,0));V.Turn=180;
  V.HP=V.Max=500000;V.Stun=999;V.Armor=0;V.Variant=0;V.Dash=V.Lift=0;
  V.ArcUntil=V.ChilledUntil=0;F.Anim(V,.016f,0);
  R.PullStart=float(FVector::Dist2D(V.Pos,F.GetActorLocation()));
  auto& Other=F.Bots[1];
  Other.Pos=Other.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(-1280,745,0));
  Other.HP=Other.Max=500000;F.Anim(Other,.016f,0);
  F.HP=P.MaxHP()*.42f;F.Shield=0;F.Magic.Mana=25;F.Swap=F.Aim=F.Evade=0;
  PC.SetControlRotation((FluxWeakspot::Center(V,108)-F.Eye->GetComponentLocation()).Rotation());
  Press(true);R.At=Now;R.Step=2;return;
 }
 if(R.Down&&Time>.08f)Press(false);
 if(!Check(Time<4.62f,TEXT("swing and effect deadline")))return;
 if(R.Step==2){
  if(!Rune.Active())return;
  if(!Check(Rune.Mode==Mode&&Rune.Casts==R.Prior+1&&Flow.Swing.Paid&&Flow.Drive(Id)==0&&
       B.Marks(Family)>R.XP&&Rune.Mesh.IsValid()&&!Rune.Mesh->GetGenerateOverlapEvents()&&
       Rune.Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("one confirm and a non-blocking telegraph")))return;
  if(N<8)++R.Seen;
  if(Mode==19&&!Check(F.Bots[0].ChilledUntil>F.Age,TEXT("lamp chills on contact")))return;
  if(Mode==21&&!Check(F.Shield>=P.MaxHP()*.089f,TEXT("Belfry shield")))return;
  R.Health=F.HP;
  R.Step=3;
 }
 if(R.Step==3&&Rune.Active()){
  if(!R.Shot&&Rune.Time>=.116f){
   R.Shot=true;
   if(FParse::Param(Args,TEXT("FluxShots"))&&N<8){
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
      FString::Printf(TEXT("Runearms%02d.png"),Mode),false,false);
    ++R.Shots;
   }
  }
  if(!R.Mutation&&Rune.Time>=.19f){
   R.Mutation=true;
   if(N==8){
    auto* Wall=F.GetWorld()->SpawnActor<AActor>();
    if(!Check(IsValid(Wall),TEXT("cover probe")))return;
    R.Cover=Wall;
    auto* Box=NewObject<UBoxComponent>(Wall);
    Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(9,275,375));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetGenerateOverlapEvents(false);
    Box->RegisterComponent();Wall->SetActorLocation(F.Eye->GetComponentLocation()+FVector(98,0,0));
   }
   if(N==10){B.Equip(0);return;}
   if(N==14)F.Bots[0].HP=1;
   if(N==4||N==5||N==12){
    const bool Boss=N==12;
    if(!Check(FMath::IsNearlyEqual(Arts.Intercept(F,100.f,Boss),N==4?40.f:N==5?65.f:76.f,.001f)&&
      Arts.Intercept(F,100.f,Boss)==100.f&&Rune.Parried,TEXT("single block, boss resistance and no double catch")))return;
    if(N==5&&!Check(E.Boost>3.9f&&E.BoostPower>=.26f,TEXT("bell primes ranged fire")))return;
    ++R.Blocks;
   }
  }
  return;
 }
 if(E.Active()||R.Down)return;
 if(R.Cover.IsValid())R.Cover->Destroy();
 if(!Check(!Rune.Active()&&!Rune.Mesh.IsValid()&&!Rune.Surface.IsValid()&&R.Shot&&R.Mutation,TEXT("mesh lifecycle")))return;
 const bool Pulse=N==0||N==1||N==2||N==5||N==7||N==13||N==14;
 if(!Check(Rune.Contacts==R.Hits+int(Pulse),TEXT("secondary strike reaches only the intended victim")))return;
 R.Pulses+=int(Pulse);
 if(N==2||N==7||N==13)if(!Check(F.Bots[0].ArcUntil>F.Age,TEXT("conductive mark")))return;
 if(N==3&&!Check(F.HP>=R.Health+.078f*P.MaxHP()&&Rune.Relief==1,TEXT("staying by a lamp heals")))return;
 if(N==9&&!Check(Rune.Relief==1&&Rune.Receipt==3,TEXT("distant lamp cannot pay")))return;
 if(N==6){
  const double End=FVector::Dist2D(F.Bots[0].Pos,F.GetActorLocation());
  if(!Check(End<R.PullStart-146.&&End>=139.9&&End>=R.PullStart-180.5,TEXT("wind in without overlap or overpull")))return;
 }
 R.Step=1;R.At=Now;++R.Index;
}
#endif
