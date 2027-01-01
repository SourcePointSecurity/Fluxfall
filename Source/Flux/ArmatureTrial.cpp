#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "FluxWeakspot.h"
#include "PetLaurel.h"
#include "ShotCredit.h"
#include "ArsenalBudget.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Opt-in transient profile. The three-hit chains, impacts, Drive and timers
// all run on the normal player tick. Only ownership and build XP are seeded.
void FluxArmatureTrial(AField& F,float Previous)
{
 enum EStage:int {First,Second,Third,Cover,Release};
 struct FRun {
  ArsenalBudget::FRun Timing;
  int WarmItem=-1,Observed=0;
  float WarmSince=0;
  bool CancelProbe=false,Cancelled=false;
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Wall,FangTarget;
  int PetXP=0,PetPlan=0;
  EStage Stage=First;
  FKey Button=EKeys::X;
  int Start=12,Take=EdgeLaw::Families-EdgeLaw::Classic,Items=0,Checks=0,Ordinary=0,Rebounds=0,Forms=0,Links=0,Layouts=0,Views=0;
  int Serial=0,Hits=0,Marks=0,Paid=0,Credits=0,Drive=0,Casts=0,Passes=0,Contacts=0;
  int Ammo=0,Kills=0,Train=0,BeforeWall=0;
  bool Began=false,Running=false,Pressed=false,Seen=false,Captured=false,Shaded=true,All=false,Done=false;
  float Next=0.f,Since=0.f;
 };
 static FRun R;
 if(R.Owner.Get()!=&F||Previous<=0.f){R=FRun{};R.Owner=&F;}
 if(R.Done)return;
 const TCHAR* Args=FCommandLine::Get();
 const bool Budget=ArsenalBudget::Measure();
 const bool ClassicDraw=FParse::Param(Args,TEXT("ClassicBladeDraw"));
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& E=F.Blades;
 auto& A=E.Arts;
 auto& Flow=A.Flow;
 auto& Echo=A.Reply;
 auto Stop=[&](bool OK){
  R.Done=true;
  if(Budget){
   R.Timing.Finish(TEXT("blade"),ClassicDraw,true);
   UE_LOG(LogTemp,Display,TEXT("GearBudget blade draws=%d baseline=%d cancellations=%d prepared=%d"),
    R.Items,int(ClassicDraw),F.BladeView.Cancelled,F.BladeView.Prepared);
  }
  F.TrialFail|=!OK;
  if(R.Wall.IsValid())R.Wall->Destroy();
  UE_LOG(LogTemp,Display,TEXT("Armature complete %s start=%d items=%d links=%d forms=%d ordinary=%d walls=%d echoes=%d contacts=%d passes=%d blocks=%d layouts=%d checks=%d views=%d shaded=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),R.Start,R.Items,R.Links,R.Forms,R.Ordinary,R.Rebounds,Echo.Resolved,Echo.Contacts,Echo.Passes,Echo.Blocked,R.Layouts,R.Checks,R.Views,int(R.Shaded));
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Reason){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("Armature FAIL %s time=%.3f item=%d phase=%d serial=%d hits=%d paid=%d drive=%d rest=%.2f use=%d mode=%d vis=%d model=%d page=%d choice=%d"),
    Reason,T,R.Start*EdgeLaw::Variants+R.Items,int(R.Stage),E.Serial,E.Hits,A.Paid,Flow.Drive(E.Id),Flow.Rest(E.Id),
    int(Flow.Swing.Use),Flow.Swing.Mode(),int(F.BladeView.Visible()),F.BladeView.Model(),int(E.Open),E.Choice);
   Stop(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&
   PC&&F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
   !F.Dead&&T<16.f+R.Take*27.f&&FParse::Param(Args,TEXT("FluxArmature"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
   FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("isolated transient player")))return;
 auto& P=*F.P;
 auto& B=P.Edges;
 auto At=[&](float When){return Previous<When&&T>=When;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,bool Down){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Tap=[&](FKey K,float When){if(At(When)||At(When+.071f))Key(K,At(When));};
 auto Click=[&](float When,float X,float Y){
  if(!At(When))return;
  auto& M=F.Pointer;
  M.Synthetic=M.Inject=true;M.Width=2560;M.Height=1080;
  const float Zoom=FMath::Min(M.Width/1280.f,M.Height/720.f);
  M.Px=M.Width*.5f+(X-640)*Zoom;M.Py=M.Height*.5f+(Y-360)*Zoom;
 };
 auto Shot=[&](const FString& Label){
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   (FString(TEXT("Armature"))+Label+TEXT(".png")),false,false);
  ++R.Views;
 };
 if(At(.15f)){
  FParse::Value(Args,TEXT("ArmatureStart="),R.Start);
  R.Start=FMath::Clamp(R.Start,EdgeLaw::Classic,EdgeLaw::Families-1);
  FParse::Value(Args,TEXT("ArmatureTake="),R.Take);
  R.Take=FMath::Clamp(R.Take,1,EdgeLaw::Families-R.Start);
  R.Shaded=!FParse::Param(Args,TEXT("ClassicArmature"))&&!FParse::Param(Args,TEXT("NoSurfaceFinish"))&&FApp::CanEverRender();
  R.All=FParse::Param(Args,TEXT("ArmatureAllViews"));
  F.Ready=true;
  P.CampaignSeed=F.Seed=757;
  P.Level=5;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;P.Alloy=89;P.QuickEnabled=false;
  F.Sector();
  F.Spawn=999;F.Anomaly=0;F.ToastTime=F.Aim=F.Swap=0;
  PC->SetControlRotation(FRotator::ZeroRotator);
  if(!Check(!F.Bots.IsEmpty()&&B.Total()==EdgeLaw::Families&&B.Worn()==0&&!E.Open&&B.Techniques.Num()==EdgeLaw::Families,TEXT("one starter per family")))return;
  for(auto& Bot:F.Bots){Bot.Stun=999;Bot.Attack=999;Bot.HP=Bot.Max=500000;}
  R.Ammo=F.Ammo;R.Kills=P.Kills;R.Train=P.GunXP[P.Equipped];R.Began=true;
 }
 Tap(EKeys::B,.34f);
 Click(.56f,948,49);
 if(At(.75f)){
  if(!Check(E.Open&&F.Menu&&E.Family==12&&E.Choice==144&&B.Worn()==0&&E.Portrait.IsValid()&&
    E.Portrait->GetSizeX()==720&&E.Portrait->GetSizeY()==360,TEXT("page two portrait and unchanged equipment")))return;
  Shot(TEXT("Locker"));
 }
 Click(.85f,1181,116);
 if(At(1.f)&&!Check(E.Choice==276&&E.Family==23,TEXT("last family of second bank reachable by pointer")))return;
 Tap(EKeys::Gamepad_RightShoulder,1.09f);
 if(At(1.25f)&&!Check(E.Family==24&&E.Choice==288,TEXT("Xbox shoulder crosses onto third page")))return;
 Click(1.33f,585,116);
 Tap(EKeys::Y,1.54f);
 if(At(1.69f)&&!Check(E.SkillPage&&E.Family==29&&E.Node==0,TEXT("new family shares skill controls")))return;
 Tap(EKeys::F,1.78f);
 Tap(EKeys::PageUp,2.f);
 if(At(2.16f)&&!Check(A.Page&&E.Family==17&&E.Choice==204,TEXT("techniques preserve the column")))return;
 Tap(EKeys::PageDown,2.25f);
 if(At(2.44f)){
  if(!Check(E.Family==29&&A.Page&&A.Badges.IsValid()&&A.Badges->GetSizeX()==1024&&
    A.Badges->GetSizeY()==3840&&B.Worn()==0,TEXT("last technique tile on the shared atlas")))return;
  Shot(TEXT("Arts"));
 }
 Tap(EKeys::Escape,2.55f);
 Tap(EKeys::Escape,2.78f);
 Click(3.f,674,301);
 if(At(3.19f)){
  if(!Check(F.GearStudio.Active&&F.GearStudio.Blade()&&F.GearStudio.HasArt&&F.GearStudio.Shown==348&&
    F.DisplayGun&&F.DisplayGun->IsVisible()&&(!R.Shaded||Armature::Dressed(F.DisplayGun.Get(),348)),TEXT("physical inspection with stamped die")))return;
  Shot(TEXT("Studio"));
 }
 Tap(EKeys::Escape,3.29f);
 Tap(EKeys::Escape,3.53f);
 if(At(3.76f)){
  if(!Check(R.Began&&!E.Open&&!F.GearStudio.Active&&!F.Menu&&B.Worn()==0&&P.Alloy==89,TEXT("reversible browse")))return;
  F.Pointer.Synthetic=false;
  B.Stock.Init(1,EdgeLaw::Count);B.XP.Init(EdgeLaw::Ranks[EdgeLaw::LastRank-1],EdgeLaw::Families);
  B.Repair();B.Repeat=false;
 }
 if(T<4.f)return;
 if((F.LineOps.LowMotor||F.LineOps.HighMotor||F.LineOps.MotorOwner.IsValid())&&
    !Check(false,TEXT("synthetic strikes must not vibrate a connected controller")))return;
 for(auto& Bot:F.Bots){Bot.Stun=999;Bot.Attack=999;}
 if(R.Pressed&&T-R.Since>.068f){Key(R.Button,false);R.Pressed=false;}
 const int Item=R.Start*EdgeLaw::Variants+R.Items;
 const int Kind=EdgeLaw::Family(Item),Style=EdgeLaw::Style(Item);
 const int Side=int(Style==EdgeLaw::Variants-1);
 if(Budget){
  R.Timing.Tick();
  if(F.BladeView.Prepared>R.Observed){
   R.Observed=F.BladeView.Prepared;
   R.Timing.Prepare.Record(F.BladeView.PrepareMS);
  }
  if(!R.CancelProbe){
   // Change the chosen weapon partway through the first hidden bind.
   R.CancelProbe=true;R.WarmSince=T;
   if(!Check(B.Equip(Item==348?336:348),TEXT("select cancellation probe")))return;
   return;
  }
  if(!R.Cancelled){
   if(T-R.WarmSince<.134f)return;
   R.Cancelled=true;
  }
  if(!R.Running&&T>=R.Next&&R.Stage==First){
   if(R.WarmItem!=Item){
    R.WarmItem=Item;R.WarmSince=T;
    if(!Check(B.Equip(Item),TEXT("pick worn edge before attack")))return;
   }
   if(!Check(!F.BladeView.Visible()&&!F.BladeView.Holstered()&&!E.Active(),
      TEXT("preparing never hides the gun or begins an attack")))return;
   // Both paths get the same controller pause and the same rendered ticks.
   if(T-R.WarmSince<.55f)return;
   if(!ClassicDraw&&!Check(F.BladeView.Cancelled>0&&F.BladeView.Model()==Item,
      TEXT("cancelled selection replaced by a complete hidden rig")))return;
  }
 }
 const bool Art=R.Stage==Cover||R.Stage==Release;
 // Put a screen BEHIND the primary target for the powered Auger echo.
 // This 370 cm follow-through must reach the target first, then stop at
 // cover. Relying on scenery to clip one of the echoes made this
 // assertion depend on the district selected by the active route deck.
 const bool Behind=R.Stage==Release&&Side&&Kind==EdgeLaw::Auger;
 if(!R.Running){
  if(T<R.Next)return;
  if(!Check(!E.Active()&&!R.Pressed&&!F.Bots.IsEmpty()&&!Echo.Active(),TEXT("prior strike settled")))return;
  if(R.Stage==First){
   if(!Check(B.Equip(Item)&&B.SetArt(Kind,Side|(Side<<EdgeArts::Signature)),TEXT("fit new weapon and fork")))return;
   Flow={};E.ChainTime=E.DashTime=0.f;
   B.Layout=Style%3;R.Layouts|=1<<B.Layout;
  }
  auto& V=F.Bots[0];
  V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(154,0,0));
  V.HP=V.Max=500000;V.Armor=0;V.Turn=180;
  F.Anim(V,.016f,0);
  PC->SetControlRotation((FluxWeakspot::Center(V,108)-F.Eye->GetComponentLocation()).Rotation());
  if(!R.Items&&R.Stage==First){
   // Seed one critical gun contact through the normal shot-credit path.
   // Only the simulated Xbox strike below may complete Rasp's FANG route.
   constexpr int Pet=FieldPet::Rasp;
   FieldPet::Repair(P);
   if(!Check(P.PetXP.IsValidIndex(Pet-1)&&P.PetTrees.IsValidIndex(Pet-1),TEXT("Rasp training slots")))return;
   R.PetXP=P.PetXP[Pet-1];R.PetPlan=P.PetTrees[Pet-1];
   P.PetSlot=Pet;P.PetXP[Pet-1]=FieldPet::MaxXP;
   P.PetTrees[Pet-1]=PetLaurel::Plan(Pet,0,12);
   F.Pets.Reset(F);F.Pets.Cooldown=8.f;
   R.FangTarget=V.Actor;
   FFluxShotCredit Impact;
   const float Gain=Impact.Multiplier(F,V,P.Equipped,true,0,154.f,F.Ammo,P.Skills());
   if(!Check(Gain>0&&F.Pets.Training.Tracks[0].Left>0&&!F.Pets.Marked.IsValid(),
        TEXT("Rasp gun crit primes FANG without a mark")))return;
  }
  if(R.Stage==Cover||Behind){
   R.BeforeWall=Echo.Blocked;
   auto* Wall=F.GetWorld()->SpawnActor<AActor>();
   if(!Check(IsValid(Wall),TEXT("create a blocking surface")))return;
   R.Wall=Wall;
   auto* Box=NewObject<UBoxComponent>(Wall);
   Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(7,212,221));
   Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
   Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
   Wall->SetActorLocation(F.Eye->GetComponentLocation()+FVector(Behind?350:61,0,0));
  }
  R.Button=B.Layout==0?EKeys::Gamepad_RightThumbstick:B.Layout==1?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_RightShoulder;
  if(R.Stage==Second)R.Button=EKeys::X;
  if(R.Stage==Third)R.Button=EKeys::MiddleMouseButton;
  R.Serial=E.Serial;R.Paid=A.Paid;R.Credits=A.Credits;R.Hits=E.Hits;
  R.Drive=Flow.Drive(Item);R.Marks=B.Marks(Kind);R.Casts=Echo.Casts;R.Passes=Echo.Passes;R.Contacts=Echo.Contacts;
  R.Seen=R.Captured=false;R.Running=R.Pressed=true;R.Since=T;
  if(Budget)R.Timing.Pressed=FPlatformTime::Seconds();
  Key(R.Button,true);
  return;
 }
 if(!Check(T-R.Since<3.f,TEXT("attack and delayed strike settle in time")))return;
 if(E.Active()){
  if(!Check(E.Serial==R.Serial+1&&E.Id==Item&&Flow.Swing.Live()==Art&&
     (!Art||(Flow.Swing.Mode()==Kind*2+Side&&E.Heavy)),TEXT("expected attack variant")))return;
  if(F.BladeView.Visible()){
   if(Budget&&!R.Seen){
    if(R.Stage==First){
     R.Timing.First.Record(F.BladeView.FirstMS);
     R.Timing.Response.Record((FPlatformTime::Seconds()-R.Timing.Pressed)*1000.);
    }else R.Timing.Repeat.Record(F.BladeView.FirstMS);
   }
   if(!Check(F.BladeView.CheckArmature(Item,R.Shaded),TEXT("finite articulated pose, die, wrist, cuff and anchors")))return;
   if(!R.Seen&&R.Stage==First)R.Links+=F.BladeView.LinkCount();
   R.Seen=true;
   if(!R.Captured&&E.Playback>=(E.Heavy?.48f:.34f)){
    if((R.All&&R.Stage==First)||(R.Stage==Release&&(Side||R.All)))
     Shot(FString::Printf(TEXT("%s%03d"),Art?TEXT("Art"):TEXT("Item"),Item));
    R.Captured=true;
   }
  }
  return;
 }
 if(!R.Seen||Echo.Active())return;
 if(!Check(!R.Pressed&&E.Serial==R.Serial+1&&E.Contacted&&!E.Applying&&
   !F.BladeView.Visible()&&!F.BladeView.Holstered(),TEXT("one complete animation and restored firearm")))return;
 bool Next=false;
 if(R.Stage==Cover){
  if(!Check(E.WallContact&&E.Hits==R.Hits&&Flow.Drive(Item)==EdgeArts::Full&&A.Paid==R.Paid&&!Flow.Swing.Paid&&
    Echo.Casts==R.Casts&&B.Marks(Kind)==R.Marks&&Flow.Rest(Item)==0.f,TEXT("wall kept Drive and denied mastery")))return;
  if(R.Wall.IsValid())R.Wall->Destroy();
  ++R.Rebounds;R.Stage=Release;
 }else if(R.Stage==Release){
  if(!Check(!E.WallContact&&E.Hits>R.Hits&&R.Captured&&A.Paid==R.Paid+1&&A.Credits==R.Credits&&Flow.Swing.Paid&&
     Flow.Drive(Item)==R.Drive-Flow.Swing.Price()&&Flow.Rest(Item)>0.f,TEXT("one technique cost per confirmed strike")))return;
  if(!Check(Echo.Casts==R.Casts+Side&&Echo.Resolved==Echo.Casts&&
     (!Side||(Echo.Passes>R.Passes&&Echo.Contacts<=R.Contacts+1)),TEXT("bounded delayed strike and one hit per target")))return;
  if(Behind){
   if(!Check(R.Wall.IsValid()&&Echo.Blocked==R.BeforeWall+1&&Echo.Contacts==R.Contacts+1&&
      Echo.Passes>R.Passes+1&&Echo.Passes-R.Passes<FMath::CeilToInt(72.f*Armature::Flight(Kind).Duration),
      TEXT("Auger lands once before its follow-through stops at the rear screen")))return;
   UE_LOG(LogTemp,Display,TEXT("Armature Auger rear screen PASS primary=1 contacts=1 blocked=1 passes=%d"),Echo.Passes-R.Passes);
   R.Wall->Destroy();
  }
  ++R.Forms;Next=true;
 }else{
  if(!Check(!E.WallContact&&A.Paid==R.Paid&&A.Credits==R.Credits+1&&E.Hits>R.Hits&&
    B.Marks(Kind)>R.Marks,TEXT("ordinary contact grants mastery once")))return;
  if(!R.Items&&R.Stage==First){
   constexpr int Pet=FieldPet::Rasp;
   const auto& Track=F.Pets.Training.Tracks[0];
   if(!Check(R.FangTarget.IsValid()&&F.Pets.Marked==R.FangTarget&&Track.Rest>0&&!Track.Pending&&
     F.Pets.MarkTime>2.f&&FMath::IsNearlyEqual(F.Pets.MarkScale,.22f),
     TEXT("Rasp FANG marks the actual first melee victim after a gun crit")))return;
   UE_LOG(LogTemp,Display,TEXT("Armature Rasp FANG PASS pet=%d tree=0 scale=%.2f timer=%.2f"),Pet,F.Pets.MarkScale,F.Pets.MarkTime);
   P.PetSlot=0;P.PetXP[Pet-1]=R.PetXP;P.PetTrees[Pet-1]=R.PetPlan;F.Pets.Reset(F);
  }
  ++R.Ordinary;
  if(R.Stage==First){
   if(!Style||Side)R.Stage=Second;else Next=true;
  }else if(R.Stage==Second)R.Stage=Third;
  else{
   if(!Check(E.Heavy&&Flow.Drive(Item)==EdgeArts::Full,TEXT("primary chain funds technique")))return;
   R.Stage=Side?Release:Cover;
  }
 }
 if(Next){
  ++R.Items;R.Stage=First;
  if(R.Items==R.Take*EdgeLaw::Variants){
   if(!Check(R.Forms==R.Take*2&&R.Rebounds==R.Take&&Echo.Resolved==R.Take&&
      Echo.Contacts>=R.Take-1&&R.Ordinary==16*R.Take&&R.Layouts==7&&R.Links>=R.Items&&
      P.Kills==R.Kills&&F.Ammo==R.Ammo&&P.GunXP[P.Equipped]==R.Train&&
      !F.SaveFail&&!P.SaveRevision(),TEXT("complete roster, combat credit and profile isolation")))return;
   Stop(true);return;
  }
 }
 R.Running=false;R.Next=T+.098f;
}
#endif
