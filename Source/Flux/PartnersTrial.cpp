#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "PetLaurel.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxPartners -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// Pass -NullRHI for CPU collision checks or -FluxShots to capture the five boards.
void FluxPartnersTrial(AField& F,APlayerController& PC,float Previous)
{
 namespace P=FieldPet;
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Wall;
  int Checks=0,Views=0,Contacts=0,Blocked=0,Offset=0,Points=0;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 const auto* Flags=FCommandLine::Get();
 auto& Team=F.Pets;
 auto& Menu=F.PetDesk;
 auto End=[&](bool Good){
  if(S.Wall.IsValid())S.Wall->Destroy();
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Partners complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("Partners complete PASS checks=%d views=%d contacts=%d blocked=%d writes=0"),
       S.Checks,S.Views,S.Contacts,S.Blocked);}
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Showcase||F.Proof.Active||F.TrialFail||
    F.Dead||T>18||!F.P||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||
    F.SaveFail||!FParse::Param(Flags,TEXT("FluxPartners"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& Save=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool Good,const TCHAR* What){
  ++S.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("Partners FAIL %s t=%.2f desk=%d index=%d equipped=%d hits=%d assists=%d"),
      What,T,Menu.Pet,Menu.Index,Save.PetSlot,Team.Contacts,Team.Assists);
   End(false);
  }
  return Good;
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,
    At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,float X,float Y){
  if(!At(Stamp))return;
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1920;F.Pointer.Height=720;
  F.Pointer.Px=X+320;F.Pointer.Py=Y;
 };
 if(At(.19f)){
  if(!Check(!F.Ready&&!Save.PetSlot,TEXT("fresh deployment")))return;
  F.Ready=true;Save.CampaignSeed=F.Seed=757;Save.Wave=1;Save.Level=10;Save.QuickEnabled=false;
  P::Repair(Save);PetLaurel::Repair(Save);
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  S.Points=Save.Points(0);
  for(auto& B:F.Bots){B.Stun=60;B.Attack=90;B.HP=B.Max=25000;}
 }
 Key(.43f,EKeys::Gamepad_DPad_Up);
 if(At(.72f)&&!Check(F.Tree&&F.Menu&&!Menu.Active,TEXT("Skills")))return;
 Key(.86f,EKeys::Gamepad_RightTrigger,.14f);
 if(At(1.14f)&&!Check(Menu.Active&&Menu.Pet==P::Faro,TEXT("neutral opening")))return;
 for(int Id=P::Rime;Id<=P::Lux;++Id){
  const float Time=1.27f+1.04f*(Id-P::Rime);
  const auto Tab=P::RosterTab(Id);
  if(Id==P::Rime)Click(Time,Tab.X+Tab.W*.5f,Tab.Y+Tab.H*.5f);
  else if(Id==P::Brim)Key(Time,EKeys::Gamepad_RightShoulder);
  else if(Id==P::Fin)Key(Time,EKeys::E);
  else Click(Time,Tab.X+Tab.W*.5f,Tab.Y+Tab.H*.5f);
  if(At(Time+.18f)&&!Check(Menu.Active&&Menu.Pet==Id&&Menu.Index==0&&Save.PetSlot!=Id&&!P::Code(Save,Id),
       TEXT("browse without equipping")))return;
  if(Id==P::Fin)Key(Time+.26f,EKeys::C);
  else if(Id==P::Lux)Click(Time+.26f,139,576);
  else Key(Time+.26f,EKeys::Gamepad_FaceButton_Top);
  if(At(Time+.45f)&&!Check(Team.Id==Id&&Save.PetSlot==Id&&!P::XP(Save,Id),TEXT("starter call")))return;
  if(Id==P::Fin)Key(Time+.52f,EKeys::Enter);
  else if(Id==P::Lux)Click(Time+.52f,152,675);
  else Key(Time+.52f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(Time+.81f)){
   if(!Check(P::Spent(P::Code(Save,Id))==1&&P::Rank(P::Code(Save,Id),0)==1&&Save.Points(0)==S.Points,
        TEXT("one independent starter skill")))return;
   ++S.Views;
   if(FApp::CanEverRender()&&FParse::Param(Flags,TEXT("FluxShots"))){
    if(!Check(FPetDesk::Picture(Id)!=nullptr,TEXT("companion portrait")))return;
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
      FString::Printf(TEXT("Partners_%02d.png"),Id),false,false);
   }
  }
 }
 Key(6.58f,EKeys::Gamepad_RightThumbstick);
 if(At(6.76f)&&!Check(Menu.Pet==P::Silt&&Save.PetSlot==P::Lux,TEXT("swap to shore companions")))return;
 Key(6.86f,EKeys::PageDown);
 if(At(7.07f)&&!Check(Menu.Pet==P::Lux,TEXT("swap back to previous partners")))return;
 Key(7.16f,EKeys::Gamepad_RightShoulder);
 if(At(7.34f)&&!Check(Menu.Pet==P::Nacre,TEXT("advance to shore roster")))return;
 Key(7.42f,EKeys::Gamepad_LeftShoulder);
 if(At(7.63f)&&!Check(Menu.Pet==P::Lux,TEXT("return to prior roster")))return;
 Key(7.73f,EKeys::Gamepad_Special_Right);
 if(At(8.02f)){
  if(!Check(!F.Menu&&!F.Tree&&!Menu.Active&&!F.Firing&&Team.Playing(F),TEXT("resume without firing")))return;
  for(int Id=P::Faro;Id<=P::Lux;++Id)if(!Check(P::Spent(P::Code(Save,Id))==int(P::Newcomer(Id)),
      TEXT("per-pet tree isolation")))return;
  S.Offset=F.Bots.Num();
  for(int N=0;N<3;++N)F.AddBot(0);
  if(!Check(F.Bots.Num()==S.Offset+3,TEXT("three live targets")))return;
  for(int I=0;I<S.Offset;++I){
   auto& B=F.Bots[I];
   B.Pos=B.Prev=F.Nav.OnFloor(FVector(2950,1300+I*100,0));B.Stun=60;B.Attack=90;
   F.Anim(B,.016f,0);
  }
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("transient panel")))return;
  S.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);
  Wall->SetRootComponent(Box);Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
  auto Panel=[&](int State){
   Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   if(!State)return;
   Box->SetBoxExtent(State==1?FVector(20,900,600):FVector(20,54,600));
   Wall->SetActorLocation(State==1?FVector(475,0,190):FVector(880,0,190));
   Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  };
  auto Place=[&](int N,double X,double Y){
   auto& B=F.Bots[S.Offset+N];
   B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,Y,0));B.Turn=180;B.Attack=98;B.HP=B.Max=25000;
   B.Variant=0;B.Armor=B.Guard=B.Wind=B.Burn=B.Stun=B.ChilledUntil=B.SoakedUntil=B.ArcUntil=B.Disrupt=0;
   F.Anim(B,.016f,0);
  };
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  for(int Id=P::Rime;Id<=P::Lux;++Id){
   Place(0,750,0);Place(1,1210,0);Place(2,1670,0);
   auto& Lead=F.Bots[S.Offset];
   auto& Second=F.Bots[S.Offset+1];
   auto& Third=F.Bots[S.Offset+2];
   PC.SetControlRotation((Lead.At(116)-F.Eye->GetComponentLocation()).Rotation());
   if(Id==P::Mica)Second.Variant=3;
   if(Id==P::Lux)Lead.Wind=.7f;
   F.HP=.35f*Save.MaxHP();F.Shield=0;F.Magic.Mana=0;F.DashCD=4.f;F.Ammo=0;
   Save.PetSlot=Id;Team.Reset(F);Team.Cooldown=0;
   Team.LinkCast(F,P::Match(Id).First);
   Team.Tick(F,.01f);
   if(!Check(Team.Charge>0&&Team.Link.Live(Id)&&Team.Pending.Get()==(Id==P::Mica?Second.Actor:Lead.Actor),
        TEXT("matching reply finds its preferred target")))return;
   Panel(1);Team.Tick(F,.35f);
   if(!Check(!Team.Contacts&&!Team.Assists&&Team.Link.Live(Id)&&!Team.TrailLive()&&Lead.HP==Lead.Max&&
       Second.HP==Second.Max&&!Team.Affinities,TEXT("late cover cancels the release and preserves the link")))return;
   ++S.Blocked;
   Team.Tick(F,.41f);
   if(!Check(!Team.Pending.IsValid()&&!Team.Charge,TEXT("cannot acquire through a wall")))return;
   Panel(0);Team.Tick(F,.18f);Team.Tick(F,.35f);
   if(!Check(Team.Contacts>0&&Team.Assists==1&&Team.Answers==1&&Team.Matched&&Team.Affinities==1&&
      !Team.Link.Live(Id)&&Team.Link.Rest>0,TEXT("one live matching reply")))return;
   S.Contacts+=Team.Contacts;
   if(Id==P::Rime&&!Check(Lead.HP<Lead.Max&&Lead.ChilledUntil>F.Age&&Lead.Stun>0&&Team.FrostHits==2&&
       F.DashCD<3.f,TEXT("pounce and evade")))return;
   if(Id==P::Brim){
    const float Health=Lead.HP;
    if(!Check(Team.TrailLive()&&Health<Lead.Max&&F.Ammo>0,TEXT("ember lane and magazine")))return;
    F.Menu=true;Team.Tick(F,10.f);F.Menu=false;
    if(!Check(Team.TrailLive()&&!Team.Scorched&&Health==Lead.HP,TEXT("fire pauses in menus")))return;
    Panel(1);Team.Tick(F,.47f);
    if(!Check(!Team.Scorched&&Health==Lead.HP,TEXT("cover blocks an existing ember lane")))return;
    ++S.Blocked;Panel(0);Team.Tick(F,.47f);
    if(!Check(Team.Scorched>0&&Lead.HP<Health,TEXT("one burn after cover clears")))return;
   }
   if(Id==P::Fin&&!Check(Team.SoakedHits==3&&Lead.SoakedUntil>F.Age&&Second.ArcUntil>F.Age&&
      Third.SoakedUntil>F.Age&&Third.HP<Third.Max&&F.Magic.Mana>=9.f,TEXT("three-hop chain beyond the original radius")))return;
   if(Id==P::Mica&&!Check(Team.ArmoredHits==1&&Team.Marked.Get()==Second.Actor&&Team.MarkScale>.27f&&
      Team.Amplify(Second,100.f)>127.f&&Second.HP<Second.Max&&F.Shield>0,TEXT("armored priority, breach and shield")))return;
   if(Id==P::Lux&&!Check(Team.Blinded==1&&Team.Siphoned>0&&F.HP>.4f*Save.MaxHP()&&Lead.Wind==0&&Lead.Disrupt>0,
      TEXT("lamp blind and drain on confirmed damage")))return;
   Save.PetSlot=P::Alone;Team.Sync(F);
   if(!Check(!Team.TrailLive()&&!Team.Id&&!Team.Marked.IsValid()&&Team.Link.Rest>0,TEXT("dismiss clears effects and preserves recovery")))return;
  }
  // The operator can see both targets. A narrow divider between them
  // must still block the second leg of Fin's conducting wave.
  Place(0,780,-220);Place(1,980,220);Place(2,2100,0);Panel(2);
  const auto Start=Wildhunt::Body(F.Bots[S.Offset]);
  const auto Next=Wildhunt::Body(F.Bots[S.Offset+1]);
  FCollisionQueryParams Trace(NAME_None,false,&F);
  Trace.AddIgnoredActor(F.Bots[S.Offset].Actor);Trace.AddIgnoredActor(F.Bots[S.Offset+1].Actor);
  auto Blocked=[&](FVector A,FVector B){return F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Trace);};
  const FVector Eye=F.Eye->GetComponentLocation();
  if(!Check(!Blocked(Eye,Start)&&!Blocked(Eye,Next)&&Blocked(Start,Next),TEXT("divider only blocks the hop")))return;
  Save.PetSlot=P::Fin;Team.Reset(F);Team.Cooldown=0;
  Team.Tick(F,.01f);Team.Tick(F,.35f);
  if(!Check(Team.Contacts==1&&Team.SoakedHits==1,TEXT("Fin respects each intervening wall")))return;
  ++S.Blocked;Panel(0);
  for(auto& B:F.Bots){B.Stun=60;B.Attack=90;}
  Save.PetSlot=P::Alone;Team.Sync(F);
  End(S.Blocked==7&&S.Views==5&&S.Contacts>=8&&!Save.SaveRevision()&&!F.SaveFail);
 }
}
#endif
