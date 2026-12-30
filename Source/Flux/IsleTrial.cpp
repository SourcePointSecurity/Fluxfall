#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "IslePlans.h"
#include "IsleSockets.h"
#include "Wildcoast.h"
#include "StormWarden.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"

namespace BrassIsles
{
 struct FLab
 {
  TWeakObjectPtr<AField> Host;
  TWeakObjectPtr<UFluxSave> Original;
  bool Done=false;
  int N=0,Phase=0,Checks=0,Index=0,Shots=0,Bits=0,Motion=0,Passes=0;
  int Breaks=0,Pay=0,Spans=0,Mask=0,Arrivals=0,Seals=0,Choice=0;
  float At=0,Timer=0;
  bool Star=false;
  int GunPin=-1;
  FVector Lens=FVector::ZeroVector;
  TWeakObjectPtr<AActor> Previous;
 };
}
void FluxIslesTrial(AField& F,float Previous)
{
 using namespace BrassIsles;
 static FLab T;
 if(T.Host.Get()!=&F||Previous<=0){T=FLab{};T.Host=&F;T.Original=F.P.Get();}
 if(T.Done)return;
 const float Now=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto Fail=[&](const TCHAR* Issue){
  F.TrialFail=T.Done=true;
  UE_LOG(LogTemp,Error,TEXT("Isles complete FAIL %s t=%.2f island=%d step=%d wave=%d selected=%d open=%d pending=%d target=%d bodies=%d marks=%d"),
   Issue,Now,T.N,T.Phase,F.P?F.P->Wave:-1,F.IsleRun.Selected,F.IsleRun.Open,F.Trek.Pending,F.IsleRun.Target,F.Bots.Num(),T.Breaks);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.TrialFail||F.P.Get()!=T.Original.Get()||!PC||!F.P||F.Practice||F.Proof.Active||F.Story||
    Now>96||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Fail(TEXT("fixture"));return;}
 auto& P=*F.P;
 auto& Isles=F.IsleRun;
 auto Check=[&](bool Value,const TCHAR* Note){
  ++T.Checks;if(!Value)Fail(Note);
  return Value;
 };
 auto Capture=[&](const FString& Label){
  ++T.Shots;
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  if(FScreenshotRequest::IsScreenshotRequested()){Fail(TEXT("picture overlap"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Isles")+Label+TEXT(".png")),false,false);
 };
 auto At=[&](float Stamp){return Stamp<=Now&&Previous<Stamp;};
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float Stamp,FKey Button){
  if(At(Stamp)||At(Stamp+.073f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Button,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_RightY,Value,Now-Previous,1,FPlatformTime::Cycles64()));};
 auto Mouse=[&](float A,float B){
  F.Pointer.Synthetic=F.Pointer.Inject=true;
  F.Pointer.Width=1920;F.Pointer.Height=720;F.Pointer.Px=A+320;F.Pointer.Py=B;
 };
 auto Next=[&](int Phase){T.Phase=Phase;T.At=Now;};
 F.Spawn=900;
 if(!T.Phase){
  if(At(.09f)){
   F.Ready=true;F.Menu=false;P.JourneyId=1;P.Wave=1;P.TrekHall=P.TrekPaid=0;P.Isles={};
   P.CampaignSeed=F.Seed=775;F.Sector();F.Spawn=900;
  }
  if(At(.30f)){
   if(!Check(F.Trek.Choosing(F)&&Isles.Offer(F)&&!Isles.Selected&&!Isles.Open,TEXT("offer fresh contract")))return;
   Capture(TEXT("Board"));
  }
  Axis(Now>.41f&&Now<.77f?.94f:0);
  if(At(.94f)){
   if(!Check(Isles.Open&&Isles.Neutral&&Isles.PickTrack==Gun&&!P.Isles.Hall,TEXT("right stick / no commit")))return;
   Capture(TEXT("Guns"));
  }
  Tap(1.02f,EKeys::Gamepad_RightShoulder);
  Tap(1.20f,EKeys::Gamepad_FaceButton_Top);
  if(At(1.34f)&&!Check(Isles.PickTarget==P.Equipped,TEXT("equipped shortcut")))return;
  Tap(1.43f,EKeys::Gamepad_DPad_Right);
  if(At(1.64f)){
   if(!Check(Isles.Open&&Isles.PickTrack==Coat,TEXT("controller armor hunt")))return;
   Capture(TEXT("Coat"));
  }
  if(At(1.82f))Mouse(1040,228);
  if(At(2.02f)){
   if(!Check(Isles.PickTrack==Steel,TEXT("ultrawide pointer target")))return;
   Capture(TEXT("Steel"));
  }
  Tap(2.10f,EKeys::Right);Tap(2.25f,EKeys::E);
  if(At(2.43f)){
   if(!Check(Isles.PickTrack==Book&&Isles.PickTarget==(P.SpellSlot(0)+1)%8,TEXT("keyboard magic")))return;
   Capture(TEXT("Magic"));
  }
  Tap(2.54f,EKeys::Gamepad_FaceButton_Right);
  if(At(2.75f)&&!Check(!Isles.Open&&!Isles.Selected&&!P.Isles.Hall&&F.Trek.Choosing(F),TEXT("cancel unchanged")))return;
  if(At(2.86f))Mouse(334,17);
  Tap(3.16f,EKeys::Enter);
  if(At(3.35f)&&!Check(!Isles.Open&&Isles.Selected&&!P.Isles.Hall&&F.Trek.Pending,TEXT("choose preview only")))return;
  Tap(3.46f,EKeys::I);Tap(3.72f,EKeys::Gamepad_FaceButton_Left);
  if(At(3.94f)&&!Check(!Isles.Open&&!Isles.Selected&&!P.Isles.Hall,TEXT("standard restored")))return;
  Tap(4.02f,EKeys::I);
  Tap(4.35f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(4.52f)){
   if(!Check(!Isles.Open&&Isles.Selected&&!P.Isles.Hall&&F.Trek.Pending,TEXT("accept does not sign")))return;
   Capture(TEXT("Armed"));T.Choice=Isles.Target;
  }
  Tap(4.65f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(4.92f)){
   if(!Check(Booked(P)&&!F.Trek.Pending&&!Isles.Active()&&!F.HasBoss&&P.Isles.Target==T.Choice,TEXT("signed and district one intact")))return;
   Next(1);
  }
  return;
 }
 const float Elapsed=Now-T.At;
 if(T.Phase==1){
  // Only the short schedule is scripted. Each sector, retry, boss seat,
  // real damage, reward and subsequent save pass through production code.
  const int Hall=1+T.N/2;
  if(T.N&&T.N%2==0){
   P.Wave=4*Hall-3;P.TrekHall=P.TrekLane=0;
   if(!Check(Driftbound::Book(P,Driftbound::Temper,P.Equipped),TEXT("book repeat keep")))return;
   Isles.Selected=true;Isles.Track=(Hall-1)%4;
   Isles.Target=Isles.Track==Gun?P.Equipped:Hall%8;
   Isles.Sign(F,false);
  }
  P.Wave=4*Hall-2+T.N%2;
  P.CacheWave=0;F.Sector();
  const int Chart=Map(P.CampaignSeed,Hall,1+T.N%2);
  auto* Coast=Wildcoast::Find(F.GetWorld());
  if(!Check(Isles.Active()&&Isles.Chart==Chart&&TestMap(Chart)&&!(T.Mask&(1<<Chart))&&
    F.Trek.Room==P.Wave&&!F.HasBoss&&F.BossPending&&F.BossType==Body[King(Chart)]&&
    Coast&&Coast->SitesPlan.Id==Geography(Chart)&&Coast->SitesPlan.Built==3&&Coast->Crossings.Open()&&
    F.District==ANSI_TO_TCHAR(Area[Chart])&&F.BiomeLabel==ANSI_TO_TCHAR(Routes[King(Chart)]),TEXT("unique map and route")))return;
  T.Mask|=1<<Chart;
  const FVector Witness=Coast->SitesPlan.Wells[1];
  const int Structures=FluxMap(F.GetWorld()).Num();
  P.CacheMask=5;F.Sector();
  Coast=Wildcoast::Find(F.GetWorld());
  if(!Check(Isles.Chart==Chart&&Coast&&Coast->SitesPlan.Wells[1].Equals(Witness,.01)&&
      P.CacheMask==5&&Structures==FluxMap(F.GetWorld()).Num()&&F.Nav.Spans.Num()>=2&&
      F.BossType==Body[King(Chart)]&&!T.Previous.IsValid(),TEXT("restored retry layout and retired guardian")))return;
  F.Nav.Update(FVector::ZeroVector);
  for(const auto& Span:F.Nav.Spans){
   const auto Top=Span.At(0,0,Highline::Rise);
   if(!Check(F.Nav.Walkable(Top)&&F.Nav.Connected(Top),TEXT("bridge navigation")))return;
   ++T.Spans;
  }
  for(const auto& W:Coast->SitesPlan.Wells)if(!Check(F.Nav.Connected(W)&&F.Nav.Walkable(W),TEXT("tidewell navigation")))return;
  for(int I=0;I<24;++I)if(!Check(F.Nav.Connected(FluxSpawn(F.GetWorld(),I)),TEXT("spawn connection")))return;
  for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
  F.Bots.Reset();F.Left=1;F.Spawn=999;F.BossPending=false;
  F.Ready=true;F.Anomaly=0;F.Wait=F.ToastTime=0;
  F.GetCharacterMovement()->DisableMovement();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.AddBot(F.BossType);
  if(!Check(F.Bots.Num()==1&&F.Bots[0].Island&&F.Bots[0].Core&&Isles.Engaged&&Isles.Breaks==0,TEXT("successful guardian rig")))return;
  FHostile& B=F.Bots[0];
  B.Pos=FVector(Isles.Kind()==Drake?940:782,0,0);
  B.Lock=F.GetActorLocation();B.Lane=1;B.Attack=900;B.Pattern=0;B.Strike=.34f;
  F.Anim(B,0,0);T.Previous=B.Actor;
  PC->SetControlRotation((B.At(112)-F.GetActorLocation()-FVector(0,0,66)).Rotation());
  TArray<UProceduralMeshComponent*> PartsNow;B.Actor->GetComponents(PartsNow);
  if(!Check(PartsNow.Num()==Sizes[Isles.Kind()]&&Wildhunt::SampleCount(B)==8,TEXT("bone and hit volume count")))return;
  for(const auto* Part:PartsNow)if(!Check(Part&&Part->GetNumSections()>0&&Part->IsRegistered(),TEXT("registered body mesh")))return;
  for(int I=0;I<8;I++){
   const auto V=Wildhunt::Sample(B,I);
   if(!Check(V.Radius>15&&V.Critical==(I==3)&&!V.Center.ContainsNaN()&&FVector::Dist(V.Center,B.Pos)<900,TEXT("hit volume")))return;
  }
  T.Lens=Wildhunt::Aim(B);
  ++T.Arrivals;
  Next(2);
  return;
 }
 if(T.Phase==2){
  if(!Check(F.Bots.Num()>=1&&F.Bots[0].Actor==T.Previous.Get(),TEXT("guardian survives")))return;
  auto& B=F.Bots[0];
  B.Attack=890;B.Pos=FVector(Isles.Kind()==Drake?940:782,0,0);B.Stun=0;
  if(Elapsed<.24f)return;
  if(!Check(FVector::Dist(T.Lens,Wildhunt::Aim(B))>.05f,TEXT("tracked moving lens")))return;
  ++T.Motion;
  B.Lock=F.GetActorLocation();
  B.WindMax=.1f;Isles.WindUp(F,B);
  Next(3);
  return;
 }
 if(T.Phase==3){
  if(!Check(!F.Bots.IsEmpty()&&F.Bots[0].Island,TEXT("windup body")))return;
  auto& B=F.Bots[0];
  B.Pos=FVector(Isles.Kind()==Drake?940:782,0,0);
  if(Elapsed<.79f)return;
  if(!Check(B.Wind>0&&B.WindMax>=1.3f&&Isles.Status(B).Contains(TEXT("lens")),TEXT("told charge")))return;
  if(!(T.Bits&(1<<Isles.Kind()))){
   Capture(FString::Printf(TEXT("Guardian%d"),Isles.Kind()));T.Bits|=1<<Isles.Kind();
  }
  Next(4);return;
 }
 if(T.Phase==4){
  if(Elapsed<.125f)return;
  if(!Check(!F.Bots.IsEmpty()&&F.Bots[0].Island,TEXT("interrupt body")))return;
  auto& B=F.Bots[0];
  for(int Phase=0;Phase<3;++Phase){
   if(Phase){
    B.HP=B.Max*(Phase==1?.53f:.24f);B.Stun=B.Exposure=0;
    B.Lock=F.GetActorLocation();Isles.WindUp(F,B);
   }
   if(Phase==1)F.Damage(0,B.Max*.057f,false);
   else{F.Damage(0,.002f*B.Max,true);F.Damage(0,.002f*B.Max,true);}
   if(!Check(Isles.Breaks==Phase+1&&B.Exposure>0&&B.Wind==0&&Isles.Shots==Phase,TEXT("once per phase break")))return;
   ++T.Breaks;
   B.Pattern=Phase;B.Stun=B.Exposure=B.Dash=0;B.Lock=F.GetActorLocation();
   Isles.WindUp(F,B);
   const int Before=F.Bolts.Num()+F.Zones.Num();
   F.Damage(0,.002f*B.Max,true);F.Damage(0,.002f*B.Max,true);
   if(!Check(Isles.Breaks==Phase+1&&B.Wind>0,TEXT("no repeated stagger")))return;
   B.Wind=0;F.EnemyAttack(B);
   if(!Check(F.Bolts.Num()+F.Zones.Num()>Before&&Isles.Shots==Phase+1,TEXT("release actual fire and zones")))return;
   for(const auto& Bolt:F.Bolts)if(!Check(!Bolt.Thunder,TEXT("guardian shot survives pursuit cleanup")))return;
   ++T.Passes;
  }
  F.HP=P.MaxHP();F.Evade=3;
  if(!Check(P.Isles.PaidWave<P.Wave,TEXT("no early payout")))return;
  const int Before=P.Isles.Captures;
  F.Damage(0,B.Max*10.f,true);
  if(!Check(Isles.Defeated&&P.Isles.Captures==Before&&F.Bots.Num()==0,TEXT("down, no award until clear")))return;
  F.Left=0;F.BossPending=false;F.Spawn=999;
  if(T.N==0)PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_FaceButton_Top,IE_Pressed,FPlatformTime::Cycles64()));
  Next(5);return;
 }
 if(T.Phase==5){
  if(Elapsed<.24f)return;
  const int Hall=1+T.N/2,Wave=4*Hall-2+T.N%2;
  if(!Check(F.Clear&&P.Wave==Wave+1&&P.Isles.PaidWave==Wave&&P.Isles.Captures==T.N+1&&
     P.Isles.Seen==T.Mask&&!Isles.Receipt.IsEmpty(),TEXT("single payout and advance")))return;
  const int Before=P.Alloy;Isles.Finish(F);
  if(!Check(Before==P.Alloy&&P.Isles.Captures==T.N+1,TEXT("second settlement inert")))return;
  if(!Check(F.AfterAction.Visible(F)&&F.AfterAction.Room==Wave&&!F.AfterAction.Reading&&
    F.AfterAction.Lists[FSectorReport::Summary].Num()>0&&F.AfterAction.Lists[FSectorReport::Summary][0].Name==Isles.Receipt&&
    !F.AfterAction.Lists[FSectorReport::Study].IsEmpty(),TEXT("leader, gains and initial held-button fence")))return;
  ++T.Pay;
  if(T.N<8&&T.N%2==0)Capture(FString::Printf(TEXT("Prize%d"),T.N/2));
  if(T.N%2==1){
   if(!Check(P.Wave==4*Hall&&Driftbound::Signed(P),TEXT("warden room signed")))return;
   ++T.Seals;
  }
  if(T.N==0){
   PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_FaceButton_Top,IE_Released,FPlatformTime::Cycles64()));
   Next(7);return;
  }
  ++T.N;Next(6);return;
 }
 if(T.Phase==7){
  auto& R=F.AfterAction;
  Tap(T.At+.18f,EKeys::Gamepad_FaceButton_Top);
  if(At(T.At+.34f)){
   if(!Check(R.Reading&&R.Tab==FSectorReport::Finds&&!R.Lists[R.Tab].IsEmpty(),TEXT("review and freeze")))return;
   T.Timer=F.Wait;
   Capture(TEXT("Equipment"));
  }
  if(Elapsed>.40f&&Elapsed<1.15f&&R.Reading){
   const auto& Lines=R.Lists[R.Tab];
   if(T.GunPin<0){
    for(int I=0;I<Lines.Num()&&I<FSectorReport::Rows;++I)if(Lines[I].Gun>=0){
     T.GunPin=Lines[I].Gun;T.Star=P.Rolls[T.GunPin].Favorite;Mouse(544,234+I*49);break;
    }
    if(!Check(T.GunPin>=0,TEXT("one pinnable firearm")))return;
   }
  }
  Tap(T.At+.67f,EKeys::Gamepad_FaceButton_Left);
  if(At(T.At+.88f)){
   if(!Check(T.GunPin>=0&&T.Star!=P.Rolls[T.GunPin].Favorite&&P.Isles.Captures==1,TEXT("favorite without payout")))return;
   Mouse(546,626);
  }
  if(At(T.At+1.04f)&&!Check(T.GunPin>=0&&T.Star==P.Rolls[T.GunPin].Favorite,TEXT("pointer unfavorite")))return;
  Tap(T.At+1.17f,EKeys::Gamepad_RightShoulder);
  Tap(T.At+1.34f,EKeys::Down);
  if(At(T.At+1.52f)){
   if(!Check(R.Reading&&R.Tab==FSectorReport::Study&&R.Row==int(R.Lists[R.Tab].Num()>1)&&
      F.Wait==T.Timer&&P.Wave==3&&P.Isles.Captures==1,TEXT("stable paused gains, no repeated credits")))return;
   Capture(TEXT("Training"));
  }
  if(At(T.At+1.67f))Mouse(535,185);
  if(At(T.At+1.85f)&&!Check(R.Tab==FSectorReport::Summary&&R.Row==0,TEXT("summary click")))return;
  Tap(T.At+1.96f,EKeys::V);
  if(At(T.At+2.21f)&&!Check(!R.Reading&&F.Wait<T.Timer&&F.Wait>0,TEXT("resume timer")))return;
  Tap(T.At+2.36f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(T.At+2.59f)){
   if(!Check(!R.Ready&&!R.Reading&&F.Wait<=0&&P.Wave==3&&Isles.Active()&&F.Ammo==P.Magazine()&&
    !F.Clear&&!F.Menu&&!F.Dead&&P.Isles.Captures==1,TEXT("advance once without a leaked input")))return;
   ++T.N;Next(1);
  }
  return;
 }
 if(T.Phase==6&&Elapsed>.21f){
  if(T.N%2==0){
   F.Sector();
   if(!Check(!Isles.Active()&&F.HasBoss&&F.BossType==F.Trek.Boss(P.TrekLane),TEXT("ordinary warden restored")))return;
  }
  if(T.N<Charts){Next(1);return;}
  if(!Check(T.Mask==4095&&T.Bits==7&&T.Motion==12&&T.Passes==36&&T.Breaks==36&&T.Pay==12&&T.Seals==6,TEXT("coverage")))return;
  T.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Isles complete PASS maps=%d guardians=%d breaks=%d releases=%d awards=%d wardens=%d bridges=%d views=%d checks=%d"),
    T.N,T.Arrivals,T.Breaks,T.Passes,T.Pay,T.Seals,T.Spans,T.Shots,T.Checks);
  FPlatformMisc::RequestExit(false);
 }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "IslePlans.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBrassIslesTest,"Flux.Outrider.BrassIsles",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBrassIslesTest::RunTest(const FString&)
{
 using namespace BrassIsles;
 // Include both signed extremes because the save seed is a signed int32.
 for(int I=0;I<512;++I){
  const int Seed=int(Driftbound::Mix(unsigned(I)+0x31859bd4u));
  int Last=-1;
  for(int Cycle=0;Cycle<52;++Cycle){
   int Seen=0,Forms=0;
   for(int Gate=1;Gate<=6;++Gate)for(int Room=1;Room<=2;++Room){
    const int Index=Map(Seed,6*Cycle+Gate,Room);
    if(!Valid(Index)||King(Index)==Last||(Seen&(1<<Index)))return TestTrue(TEXT("Fresh guardian and chart"),false);
    Last=King(Index);Forms|=1<<Last;Seen|=1<<Index;
   }
   if(Seen!=4095||Forms!=7)return TestTrue(TEXT("Reach every anchorage"),false);
  }
 }
 for(int Wave=2;Wave<=512;++Wave){
  float Prior=0;
  for(float Output:{1.f,150.f,280.f,400.f,600.f,850.f,1200.f,3800.f,600000.f}){
   const float Standard=Hull(15000.f,Output,Wave,false,false);
   const float Island=Hull(15000.f,Output,Wave,false,true);
   const float Keep=Hull(15000.f,Output,Wave,true,false);
   if(!TestTrue(TEXT("Bounded ascending duel budget"),Prior<=Island&&Standard>=15000.f&&Standard<=Island&&Island<=Keep&&Keep<1100000.f))return false;
   Prior=Island;
  }
 }
 if(!TestTrue(TEXT("Opening unchanged"),Hull(9500,600,1,true,false)==9500&&Hull(0,400,6,true,true)==0&&Hull(3500000,500,11,false,true)==3500000))return false;
 if(!TestTrue(TEXT("Map boundaries"),Map(0,0,2)==-1&&Map(MIN_int32,1,0)==-1&&Map(MAX_int32,2,3)==-1&&
      Valid(Map(MAX_int32,536870912,2))&&Map(0,MAX_int32,1)==-1&&Rank(24)==5))return false;
 for(int I=0;I<Charts;++I){
  if(!TestTrue(TEXT("Valid layout"),TestMap(I)&&Wildcoast::Valid(Geography(I))))return false;
  for(int J=0;J<Charts+Wildcoast::Count;++J){
   if(I==J)continue;
   auto& Board=J<Charts?Docks[J]:Wildcoast::Lots[J-Charts];
   int Diff=0;
   for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)Diff+=Board[Row][Col]!=Docks[I][Row][Col];
   if(!TestTrue(TEXT("Substantial terrain differences"),Diff>=20))return false;
  }
 }
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=931;P->JourneyId=1;P->Wave=1;
 if(!TestTrue(TEXT("No new route on old profiles"),!Booked(*P)&&Here(*P)==-1&&P->Isles.Target==-1))return false;
 P->Level=20;
 if(!TestTrue(TEXT("Start normal Keep"),Driftbound::Book(*P,Driftbound::Temper,P->Equipped)))return false;
 P->Isles.Hall=1;
 P->Isles.Track=Gun;
 P->Isles.Target=Driftbound::Scout(*P);
 const int Target=P->Isles.Target,Equipped=P->Equipped;
 if(!TestTrue(TEXT("No payout before first island"),Target>=0&&Claim(*P,0,2).IsEmpty()))return false;
 P->Wave=2;
 const int Before=Here(*P);
 P->JourneyId=0;
 if(!TestTrue(TEXT("No campaign transfer"),!Booked(*P)&&Claim(*P,Before,2).IsEmpty()))return false;
 P->JourneyId=2;
 if(!TestTrue(TEXT("No swarm transfer"),!Booked(*P)&&Claim(*P,Before,2).IsEmpty()))return false;
 P->JourneyId=1;
 if(!TestTrue(TEXT("Only today's anchorage"),Claim(*P,(Before+1)%Charts,2).IsEmpty()&&P->Isles.PaidWave==0))return false;
 int Locked=-1;
 for(int I=0;I<P->GunCount();++I)if(!P->CanFind(I)){Locked=I;break;}
 P->Isles.Target=Locked;
 if(!TestTrue(TEXT("Locked firearm cannot be requested"),Locked>=0&&Claim(*P,Before,1).IsEmpty()&&P->Isles.PaidWave==0))return false;
 P->Isles.Target=Target;
 TArray<uint8> Save;
 if(!UGameplayStatics::SaveGameToMemory(P,Save))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Save));
 if(!TestTrue(TEXT("Reload retains target"),Q&&Q->Isles.Target==Target&&Here(*Q)==Before&&!Q->Owned.Contains(Target)))return false;
 const int Old=Q->Alloy;
 if(!TestTrue(TEXT("Guaranteed missing weapon, never auto equip"),!Claim(*Q,Before,3).IsEmpty()&&Q->Owned.Contains(Target)&&Q->Equipped==Equipped&&
    Q->Isles.Captures==1&&Q->GunXP[Target]==Talent(Gun,0)&&Q->Alloy==Old+Metal(0,3)))return false;
 Save.Reset();
 if(!UGameplayStatics::SaveGameToMemory(Q,Save))return false;
 auto* R=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Save));
 if(!TestTrue(TEXT("Paid save cannot pay twice"),R&&Claim(*R,Before,1).IsEmpty()&&R->Alloy==Q->Alloy))return false;
 R->Wave=3;
 auto& Roll=R->Rolls[Target];Roll.Quality=9;Roll.FirstValue=105;Roll.Primary=6;Roll.Favorite=true;Roll.Engraving=4;R->Skins[Target]=2;
 if(!TestTrue(TEXT("No downgrade or duplicate on second shore"),!Claim(*R,Here(*R),0).IsEmpty()&&R->Owned.Num()==Q->Owned.Num()&&
   Roll.Quality==9&&Roll.FirstValue==105&&Roll.Primary==6&&Roll.Favorite&&Roll.Engraving==4&&R->Skins[Target]==2&&
   R->GunXP[Target]==Talent(Gun,0)+Talent(Gun,1)&&R->Isles.Captures==2&&R->Isles.Breaks==3))return false;
 R->Wave=4;
 if(!TestTrue(TEXT("No island payout on Warden"),Here(*R)==-1&&Claim(*R,1,0).IsEmpty()&&R->TrekPaid==0))return false;
 int NextHall=2;
 for(int Track=Coat;Track<=Book;Track++)for(int Id=0;Id<(Track==Steel?EdgeLaw::Families:Track==Coat?FluxAttire::Cuts:8);++Id){
  const int Hall=NextHall++;
  R->Wave=(Hall-1)*4+2;R->Isles.Hall=R->TrekHall=Hall;R->Isles.Track=Track;R->Isles.Target=Id;
  const int MapId=Here(*R),Real=Pick(*R,Track,Id,MapId);
  if(!TestTrue(TEXT("Valid target"),Real>=0&&Ready(*R,Track,Id)))return false;
  const int Blade=R->Edges.Equipped,Primary=R->SpellSlot(0),Second=R->SpellSlot(1);
  auto Worn=R->Attire.Worn;
  const int A=R->Isles.Captures;
  if(!TestTrue(TEXT("Exactly one prize"),!Claim(*R,MapId,3).IsEmpty()&&Claim(*R,MapId,1).IsEmpty()&&R->Isles.Captures==A+1&&
    R->Edges.Equipped==Blade&&Worn==R->Attire.Worn&&Primary==R->SpellSlot(0)&&Second==R->SpellSlot(1)))return false;
  if(Track==Coat&&!TestTrue(TEXT("Correct armor family and per-piece XP"),FluxAttire::Set(Real)==Id&&
   R->Attire.Tier(Real)>=0&&R->Attire.Experience(Real)>0&&R->Attire.Tier(Real)<=FluxAttire::LevelCap(R->Level)))return false;
  if(Track==Steel&&!TestTrue(TEXT("Correct melee family and gear gate"),R->Edges.Owned(Real)&&EdgeLaw::Family(Real)==Id&&
    R->Edges.Marks(Id)>0&&EdgeLaw::Lock(Real)<=R->Level))return false;
  if(Track==Book&&!TestTrue(TEXT("Legendary at three breaks"),R->TomeRank(Id)>=4&&R->TomeGrade(Id)==3&&R->CatalystOwned(Id,4)))return false;
 }
 if(!TestTrue(TEXT("All payout ranks"),Rank(R->Isles.Captures)==5&&Rank(R->Isles.Captures+100)==5))return false;
 R->Isles.Target=MAX_int32;
 if(!TestTrue(TEXT("Malformed target is inert"),!Ready(*R,Book,MAX_int32)&&Pick(*R,Book,-1,8)==-1&&Claim(*R,1,1).IsEmpty()))return false;
 return true;
}
#endif
