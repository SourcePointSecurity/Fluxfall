#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "WildDuets.h"
#include "WildDuetDrill.h"
#include "Wildhunt.h"
#include "VocationShapes.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxWildDuets -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// Also supports -NullRHI for CPU verification. -FluxShots on a graphics run
// captures each silhouette once and proves the material actually bound.
namespace WildDuetTrial
{
 namespace C=FluxClasses;
 namespace P=FieldPet;
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Wall;
  TWeakObjectPtr<UFluxSave> Parked;
  TArray<uint8> Bytes;
  int Checks=0,Pairs=0,Pets=0,Views=0,Moves=0,Modes=0,Weapon=0,Blade=0;
  int Starts=0,Rewards=0,Contacts=0,AtBot=0;
  bool Done=false;
 };
 static int VisibleMesh(AField& F)
 {
  TInlineComponentArray<UProceduralMeshComponent*> Pieces;
  F.GetComponents(Pieces);
  int Count=0;
  for(auto* Piece:Pieces)if(Piece->ComponentHasTag(TEXT("WildDuet"))&&Piece->IsVisible()){
   if(!Piece->GetNumSections()||!Piece->GetMaterial(0)||Piece->CastShadow||
      Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Piece->GetGenerateOverlapEvents())return -1;
   ++Count;
  }
  return Count;
 }
 static void Place(AField& F,int I,double X,double Y)
 {
  auto& B=F.Bots[I];
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,Y,0));B.Turn=180;
  B.Stun=60;B.Attack=91;B.HP=B.Max=25000;
  F.Anim(B,.016f,0);
 }
 static void Team(AField& F,int Id)
 {
  F.P->PetSlot=Id;
  F.Pets.Sync(F);
  F.Pets.Cooldown=F.Pets.Period=80;
 }
 static TArray<uint8> Snapshot(UFluxSave* Save)
 {
  TArray<uint8> Data;
  if(Save)UGameplayStatics::SaveGameToMemory(Save,Data);
  return Data;
 }
 static bool AllBindings(AField& F,int& Count)
 {
  auto& D=F.Duets;
  // Actual save setter -> form resolver -> transient operator state. No
  // FX or projectiles are needed to verify every class, shape and pet.
  for(int Pet=1;Pet<=P::Count;++Pet){
   Team(F,Pet);
   for(int Role=0;Role<C::Count;++Role)for(int K=-1;K<9;++K){
    const int Col=K<0?-1:K/3;
    const auto Code=C::Plan(K<0?0:Col,20);
    const int Pin=K<0?0:C::PutShape(0,Col,K%3);
    if(!F.P->ChooseCalling(Role,Code,Pin))return false;
    if(Col<0)D.Arm(F);
    else{
     const auto Route=FluxEvolution::Resolve(Role,Col,F.P->CallingBuild(),F.P->CallingFocus());
     D.Arm(F,&Route);
    }
    if(!D.Clock.Primed()||!D.Eligible(F)||D.Clock.Plan.Pet!=Pet||D.Clock.Plan.Role!=Role||
       D.Clock.Plan.Col!=Col||D.Clock.Left!=4.)return false;
    if(K<0&&D.Clock.Plan.Hue!=WildDuet::Style(Role).Element)return false;
    if(K>=0&&D.Clock.Plan.Hue!=FluxEvolution::Read(Role,Col,K%3).Tone)return false;
    if(!WildDuet::Drill::Check(D.Clock))return false;
    D.Stop();
    ++Count;
   }
  }
  D.Reset();
  return Count==P::Count*C::Count*10;
 }
}

void FluxWildDuetsTrial(AField& F,APlayerController& PC,float Before)
{
 using namespace WildDuetTrial;
 static FRun R;
 if(R.Owner.Get()!=&F||Before<=0){R=FRun{};R.Owner=&F;}
 if(R.Done)return;
 const auto* Args=FCommandLine::Get();
 auto& D=F.Duets;
 auto& Room=F.Proof;
 auto End=[&](bool OK){
  if(R.Wall.IsValid())R.Wall->Destroy();
  F.TrialFail|=!OK;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("WildDuets complete %s pairs=%d pets=%d controls=%d range=%d checks=%d views=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Pairs,R.Pets,R.Moves,R.Modes,R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool OK,const TCHAR* What){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("WildDuets FAIL %s t=%.3f ready=%d menu=%d pet=%d class=%d path=%d primed=%d live=%d age=%.3f rest=%.3f beats=%d contacts=%d grants=%d gates=%d mesh=%d"),
    What,F.Clock,F.Ready,F.Menu,F.Pets.Id,D.Clock.Plan.Role,D.Clock.Plan.Col,D.Clock.Primed(),D.Clock.Active(),
    D.Clock.Age,D.Clock.Rest,D.Beats,D.Contacts,D.Grants,D.Blocked,D.Painted);
   End(false);
  }
  return OK;
 };
 if(!Test(F.Test&&F.TrialMode&&!F.Automation&&!F.TrialFail&&!F.SaveFail&&!F.Dead&&F.P&&F.Eye&&
   F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&F.Clock<21.f+(P::Count-P::Tock)*2.38f+.18f*P::Count&&
   FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("FluxWildDuets"))&&
   FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
   (!F.Story||(Room.Active&&F.Story==R.Parked.Get()&&F.P!=F.Story)),TEXT("disposable offscreen trial")))return;
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 const bool Images=Render&&FParse::Param(Args,TEXT("FluxShots"));
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Hold=[&](FKey Key,float Down,float Up){
  if(At(Down)||At(Up))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
   At(Down)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Tap=[&](int I,float Amount){
  F.Pets.Shot(F,F.Bots[I],false,0);
  F.Damage(I,Amount);
 };
 auto Aim=[&](int I){PC.SetControlRotation((F.Bots[I].At(116)-F.Eye->GetComponentLocation()).Rotation());};
 if(At(.19f)){
  auto& Save=*F.P;
  F.Ready=true;Save.CampaignSeed=F.Seed=757;Save.Level=25;Save.Wave=1;
  Save.Hero=0;Save.Spec=0;Save.QuickEnabled=false;Save.PetSlot=P::Alone;
  Save.Edges.Layout=0;
  Save.Bench.Range();
  P::Repair(Save);
  for(int I=0;I<P::Count;++I){
   Save.PetXP[I]=P::MaxXP;
   int Code=0;
   for(int N:{0,0,1,5,5,6,10,10,11})Code=P::Upgrade(Code,12,N);
   Save.PetTrees[I]=Code;
  }
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  F.Tune[6]=1.f;F.OutputCab.Applied.Flash=100;
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  R.AtBot=F.Bots.Num();
  for(int Type:{0,7,15})F.AddBot(Type);
  if(!Test(F.Bots.Num()==R.AtBot+3&&F.Bots[R.AtBot].Type==0&&F.Bots[R.AtBot+1].Type==7&&
    F.Bots[R.AtBot+2].Type==15,TEXT("three live enemy types")))return;
  for(int I=0;I<R.AtBot;++I)Place(F,I,1890.,1100.+I*128.);
  for(int J=0;J<3;++J)Place(F,R.AtBot+J,920.,J?J==1?-125.:125.:0.);
  Aim(R.AtBot);
 }
 if(At(.42f)){
  Team(F,P::Alone);D.Arm(F);
  if(!Test(!D.Cue()&&D.Clock.Ready(),TEXT("solo casts give no opening")))return;
  Team(F,P::Faro);
  F.Menu=true;D.Arm(F);F.Menu=false;
  if(!Test(!D.Cue()&&D.Clock.Ready(),TEXT("menus give no opening")))return;
  if(!Test(AllBindings(F,R.Pairs),TEXT("all class and form bindings")))return;
  Team(F,P::Nori);
  D.Arm(F);D.Tick(F,.25f);D.Arm(F);
  if(!Test(D.Clock.Left==3.75&&D.Openings==1,TEXT("extra casts do not refresh")))return;
  Tap(R.AtBot,0);F.Damage(R.AtBot,1);
  if(!Test(D.Clock.Primed()&&!D.Grants&&!D.Launches,TEXT("zero hit consumed, incidental damage ignored")))return;
  F.Menu=true;D.Tick(F,6.f);F.Menu=false;
  if(!Test(D.Clock.Left==3.75,TEXT("freeze opening in menus")))return;
  D.Tick(F,3.75f);Tap(R.AtBot,3);
  if(!Test(D.Clock.Ready()&&!D.Launches,TEXT("no late shot after four seconds")))return;
  D.Reset();
 }
 for(int Pet=1;Pet<=P::Count;++Pet){
  const float T=.75f+float(Pet-1)*2.38f;
  const bool Signature=Pet==P::Faro||Pet==P::Tock;
  const int Role=Signature?(Pet==P::Faro?C::Gunner:C::Paladin):C::Sorcerer;
  const int Col=Signature?-1:(Pet-2)%C::Cols;
  if(At(T)){
   auto& Save=*F.P;
   F.Calling.Reset(F);F.Arts.Reset();
   if(!Test(Save.ChooseCalling(Role,C::Plan(Signature?0:Col,20),0),TEXT("learn live route")))return;
   Team(F,Pet);
   F.Calling.Bind(F);F.Arts.Bind(F);
   R.Starts=D.Openings;R.Rewards=D.Grants;R.Contacts=D.Contacts;R.Weapon=Save.Equipped;R.Blade=F.Blades.Serial;
   F.HP=.62f*Save.MaxHP();F.Magic.Mana=12;F.Ammo=FMath::Max(2,Save.Magazine()/2);
   F.Swap=F.Fire=F.Reload=F.Heal=F.Pulse=F.Kick=F.Aim=0;
   for(int J=0;J<3;++J)Place(F,R.AtBot+J,920.,J?J==1?-125.:125.:0.);
   Aim(R.AtBot);
   if(!Test(D.Clock.Ready()&&!D.Cue()&&F.Pets.Id==Pet,TEXT("fresh unbound cast")))return;
  }
  if(Signature){
   Hold(EKeys::Gamepad_LeftTrigger,T+.13f,T+.50f);
   Hold(EKeys::Gamepad_FaceButton_Top,T+.26f,T+.38f);
  }else{
   const auto Key=Col==0?EKeys::Gamepad_LeftShoulder:Col==1?EKeys::Gamepad_FaceButton_Left:EKeys::Gamepad_RightShoulder;
   Hold(EKeys::Gamepad_FaceButton_Top,T+.12f,T+.54f);Hold(Key,T+.25f,T+.38f);
  }
  if(At(T+.83f)){
   if(!Test(D.Clock.Primed()&&D.Openings==R.Starts+1&&D.Clock.Plan.Pet==Pet&&D.Clock.Plan.Role==Role&&
       D.Clock.Plan.Col==Col&&F.Calling.Starts==int(Signature)&&(Signature||F.Arts.Slots[Col].Starts==1)&&
       F.P->Equipped==R.Weapon&&F.Blades.Serial==R.Blade&&F.Reload<=0&&F.Heal<=0&&F.Pulse<=0,
       TEXT("one real chord, no other actions")))return;
   ++R.Moves;
   Aim(R.AtBot);F.Shoot();
   if(!Test(D.Clock.Active()&&D.Clock.Rest==11.&&D.Clock.Age==0&&!D.Clock.Paid&&!D.Clock.Hits&&
    (Signature||D.Clock.Strong),TEXT("confirmed direct gun starts once, no early reward")))return;
   F.Menu=true;D.Tick(F,4.f);F.Menu=false;
   if(!Test(D.Clock.Rest==11.&&D.Clock.Age==0,TEXT("menu also freezes spent clock")))return;
   D.Arm(F);
   if(!Test(D.Openings==R.Starts+1,TEXT("no rearm before recovery")))return;
  }
  constexpr float Peaks[]={.38f,.67f,.62f,.45f,.48f,.57f,.59f,.63f,.48f,.65f,
   .52f,.63f,.64f,.54f,.49f,.49f,.55f,.62f,.61f,.46f};
  static_assert(UE_ARRAY_COUNT(Peaks)==P::Count);
  if(At(T+.83f+Peaks[Pet-1])){
   if(!Test(D.Clock.Active()&&(!Render||(D.Painted>0&&VisibleMesh(F)==1)),TEXT("one visible noncolliding effect")))return;
   if(Pet==P::Nori&&!Test(D.Clock.Hits>0&&!D.Clock.Paid&&D.Grants==R.Rewards,TEXT("return wave still outstanding")))return;
   if(Pet==P::Gasket&&!Test(!D.Clock.Hits&&D.Grants==R.Rewards,TEXT("delayed blast still winding")))return;
   if(Images){
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     (FString(TEXT("WildDuet_"))+ANSI_TO_TCHAR(P::Card(Pet).Name)+TEXT(".png")),false,false);
    ++R.Views;
   }
  }
  if(At(T+2.17f)){
   if(!Test(!D.Clock.Active()&&!D.Painted&&!VisibleMesh(F)&&D.Grants==R.Rewards+1&&
     D.Contacts>R.Contacts&&D.Contacts-R.Contacts<=WildDuet::Move(Pet).Targets&&D.Delivered>0&&D.Success,
     TEXT("settled, rewards once, bounded unique targets")))return;
   if(Pet==P::Gasket&&!Test(D.Contacts-R.Contacts==3,TEXT("three enemy types in one blast")))return;
   const auto Left=D.Clock.Rest;
   Team(F,P::Alone);Team(F,Pet);D.Arm(F);
   if(!Test(Left>9&&D.Clock.Rest==Left&&!D.Cue(),TEXT("dismiss and recall keep cooldown")))return;
   D.Tick(F,11.f);
   if(!Test(D.Clock.Ready()&&D.Grants==R.Rewards+1,TEXT("no repeated payment on expiration")))return;
   ++R.Pets;
  }
 }
 constexpr float Extra=(P::Count-P::Tock)*2.38f;
 if(At(12.72f+Extra)){
  F.Calling.Reset(F);F.Arts.Reset();Team(F,P::Gasket);
  D.Arm(F);Tap(R.AtBot,2);
  if(!Test(D.Clock.Active(),TEXT("arm cover trial")))return;
  AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Test(IsValid(Wall),TEXT("spawn blocking panel")))return;
  R.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
  Box->SetBoxExtent(FVector(20,900,600));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();Wall->SetActorLocation(FVector(475,0,190));
  const auto Ammo=F.Ammo;
  const int Rewards=D.Grants,Visits=D.Contacts;
  D.Tick(F,.8f);
  if(!Test(D.Blocked>0&&!D.Clock.Paid&&!D.Clock.Hits&&D.Clock.Rest>10&&F.Ammo==Ammo&&
    D.Grants==Rewards&&D.Contacts==Visits,TEXT("new cover blocks secondary and refund")))return;
  Wall->Destroy();R.Wall.Reset();
  D.Tick(F,12.f);
  if(!Test(D.Clock.Ready()&&D.Grants==Rewards&&F.Ammo==Ammo,TEXT("spent effect never replays")))return;
 }
 if(At(13.04f+Extra)){
  Team(F,P::Nori);
  D.Arm(F);Tap(R.AtBot,1);D.Tick(F,.41f);
  const float HP=F.HP,Mana=F.Magic.Mana;
  const int Rewards=D.Grants;
  if(!Test(D.Clock.Hits>0&&!D.Clock.Paid,TEXT("siphon awaiting return")))return;
  Team(F,P::Tock);D.Tick(F,1.f);
  if(!Test(!D.Cue()&&D.Clock.Rest>0&&D.Grants==Rewards&&F.HP==HP&&F.Magic.Mana==Mana,
    TEXT("changing companion forfeits a pending heal")))return;
  D.Tick(F,11.f);
  D.Arm(F);
  {TGuardValue<bool> Covered(F.Bots[R.AtBot].Cloaked,true);Tap(R.AtBot,1);}
  if(!Test(D.Clock.Primed(),TEXT("concealed enemy cannot trigger")))return;
  F.Dead=true;D.Tick(F,.1f);F.Dead=false;
  if(!Test(!D.Cue()&&D.Clock.Ready(),TEXT("death cancels window")))return;
 }
 if(At(13.39f+Extra)){
  Team(F,P::Faro);
  if(!Test(F.P->ChooseCalling(C::Monk,C::Plan(0,20),0),TEXT("learn melee class")))return;
  F.Calling.Reset(F);F.Calling.Bind(F);
  Place(F,R.AtBot,184,0);Aim(R.AtBot);D.Arm(F);
  R.Blade=F.Blades.Serial;
 }
 Hold(EKeys::Gamepad_RightThumbstick,13.58f+Extra,13.68f+Extra);
 if(At(14.04f+Extra)){
  if(!Test(F.Blades.Serial==R.Blade+1&&D.Clock.Active()&&D.Clock.Strong&&D.Clock.Plan.Role==C::Monk,
    TEXT("one R3 strike grants Monk challenge")))return;
  ++R.Moves;
 }
 // Use the real assist clock to prime Falconer on every species. Test
 // both payments independently, including Nori's delayed return.
 for(int Pet=1;Pet<=P::Count;++Pet)if(At(14.36f+Extra+.18f*(Pet-1))){
  F.Calling.Reset(F);F.Arts.Reset();D.Reset();Team(F,P::Alone);
  if(!Test(F.P->ChooseCalling(C::Falconer,0,0),TEXT("learn Falconer")))return;
  Team(F,Pet);F.Calling.Bind(F);
  for(int J=0;J<3;++J)Place(F,R.AtBot+J,920.,(J-1)*121.);
  Aim(R.AtBot+1);
  if(!Test(F.Calling.Launch(F)&&D.Clock.Primed()&&F.Pets.Cooldown<=.22f,
    TEXT("Falconer brings the next assist forward")))return;
  F.Calling.Flush(F);
  F.Pets.Tick(F,.24f);F.Pets.Tick(F,.38f);
  const int Victim=F.Calling.Find(F.Calling.Partner,F);
  if(!Test(Victim!=INDEX_NONE&&F.Calling.Sequence.Stage==1&&F.Calling.Grace>0&&D.Clock.Primed(),
    TEXT("partner hit primes without spending duet")))return;
  F.Calling.Signal(F,FluxTalents::EWhen::Shot);
  const float Wait=F.Pets.Cooldown;
  Tap(Victim,2);
  if(!Test(F.Calling.Sequence.Released()&&D.Clock.Active()&&D.Clock.Strong&&!D.ExtraPaid,
    TEXT("shooting the assisted target earns Falconer")))return;
  D.Tick(F,1.25f);
  if(!Test(D.ExtraPaid&&D.Success&&D.Grants==1&&Wait>.7f&&
    FMath::IsNearlyEqual(F.Pets.Cooldown,Wait-.7f,.001f),TEXT("confirmed assist refund paid once")))return;
  D.Tick(F,2.f);
  if(!Test(D.Grants==1&&FMath::IsNearlyEqual(F.Pets.Cooldown,Wait-.7f,.001f),
    TEXT("no duplicate class payment on receipt expiry")))return;
  F.Calling.Reset(F);D.Reset();Team(F,P::Alone);
 }
 constexpr float RoomOffset=Extra+.18f*P::Count;
 if(At(14.36f+RoomOffset)){
  // Hydromancer starts with its own soak. Compare identical contacts
  // before and after the spell, without borrowing Fin's water status.
  for(int Prepared=0;Prepared<2;++Prepared){
   F.Calling.Reset(F);D.Reset();Team(F,P::Gasket);
   if(!Test(F.P->ChooseCalling(C::Hydromancer,0,0),TEXT("learn Hydromancer")))return;
   F.Calling.Bind(F);
   for(int J=0;J<3;++J){
    Place(F,R.AtBot+J,920.,(J-1)*121.);
    F.Bots[R.AtBot+J].SoakedUntil=0;
   }
   Aim(R.AtBot+1);
   if(!Test(F.Calling.Launch(F)&&D.Clock.Primed(),TEXT("arm Floodplain")))return;
   F.Calling.Flush(F);
   int Wet=INDEX_NONE;
   for(int J=0;J<3;++J)if(F.Bots[R.AtBot+J].SoakedUntil>F.Age)Wet=R.AtBot+J;
   if(!Test(Wet!=INDEX_NONE,TEXT("signature supplies water setup")))return;
   if(Prepared)F.Calling.Signal(F,FluxTalents::EWhen::Cast,0);
   F.Calling.Signal(F,FluxTalents::EWhen::Shot);
   F.Magic.Cooldown[0]=5.f;
   Tap(Wet,2);
   if(!Test(D.Clock.Active()&&D.Clock.Strong==bool(Prepared),TEXT("only the prepared shot upgrades")))return;
   D.Tick(F,1.25f);
   if(!Test(D.Success&&D.Grants==1&&D.ExtraPaid==bool(Prepared)&&
     FMath::IsNearlyEqual(F.Magic.Cooldown[0],Prepared?4.4f:5.f,.001f),TEXT("Hydromancer spell recovery")))return;
  }
  F.Calling.Reset(F);F.Magic.Cooldown[0]=0;D.Reset();Team(F,P::Faro);
  if(!Test(F.P->ChooseCalling(C::Monk,C::Plan(0,20),0),TEXT("restore room loadout")))return;
  F.Calling.Bind(F);
 }
 if(At(14.78f+RoomOffset)){
  R.Parked=F.P.Get();R.Bytes=Snapshot(F.P.Get());
  if(!Test(R.Bytes.Num()>0,TEXT("profile snapshot")))return;
  Room.Enter(F,true);
  if(!Test(Room.Active&&Room.Console&&!D.Cue()&&D.Clock.Ready()&&!VisibleMesh(F),TEXT("new arena clears old state")))return;
  D.Arm(F);
  if(!Test(!D.Clock.Primed(),TEXT("desk cannot activate")))return;
 }
 if(At(15.21f+RoomOffset)){
  Room.ToggleClassLab(F);Room.Console=F.Menu=false;
  if(!Test(Room.ClassLabActive()&&F.Bots.Num()>0&&F.Calling.Launch(F)&&D.Clock.Primed()&&Room.Current.Live(),
     TEXT("timed class lab opens")))return;
  Tap(0,5);
  if(!Test(D.Clock.Active(),TEXT("class lab accepts plate contact")))return;
 }
 if(At(16.62f+RoomOffset)){
  if(!Test(D.Grants==1&&D.Contacts>0&&Room.Current.Live()&&Snapshot(F.Story.Get())==R.Bytes,
   TEXT("lab reward without campaign writes")))return;
  ++R.Modes;
  F.Menu=Room.Console=true;Room.ToggleClassLab(F);
 }
 if(At(17.04f+RoomOffset)){
  Room.ToggleGarden(F);Room.Console=F.Menu=false;
  if(!Test(Room.GardenActive()&&!Room.Current.Live()&&F.Bots.Num()>0&&F.Calling.Launch(F)&&D.Clock.Primed(),
   TEXT("unscored spell garden opens")))return;
  Tap(0,5);
  if(!Test(D.Clock.Active()&&D.Clock.Plan.Pet==P::Nori,TEXT("garden cast and target")))return;
 }
 if(At(18.45f+RoomOffset)){
  if(!Test(D.Grants==1&&D.Contacts>0&&!Room.Current.Live()&&Snapshot(F.Story.Get())==R.Bytes,
    TEXT("garden reward isolated")))return;
  ++R.Modes;Room.Leave(F);
  if(!Test(!Room.Active&&!F.Practice&&F.P.Get()==R.Parked.Get()&&Snapshot(F.P.Get())==R.Bytes&&
    !D.Cue()&&D.Clock.Ready()&&!VisibleMesh(F),TEXT("profile and visual cleanup")))return;
  End(R.Pairs==P::Count*C::Count*10&&R.Pets==P::Count&&R.Moves==P::Count+1&&R.Modes==2&&R.Views==(Images?P::Count:0));
 }
}
#endif
