#include "Field.h"
#include "CombatGauges.h"
#include "Highcourt.h"
#include "TideplateStudio.h"
#include "BlastCue.h"
#include "Standard.h"
#include "WakeEngines.h"
#include "ShellBeasts.h"
#include "ConvoyGiants.h"
#include "HudLayout.h"
#include "ScopeMap.h"
#include "ScopeGoals.h"
#include "ControlHints.h"
#include "Causeway.h"
#include "Wildcoast.h"
#include "Crossrail.h"
#include "CourtCaption.h"
#include "Blindside.h"
#include "FieldContacts.h"
#include "Gunplay.h"
#if !UE_BUILD_SHIPPING
#include "PadHardware.h"
#endif
#include "Mentor.h"
#include "Tactics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Whitecap.h"
#include "Railhead.h"
#include "Skyvault.h"
#include "Cistern.h"
#include "Undertow.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Type.h"
#include "SkillUI.h"
#include "RelayTransit.h"
#include "SpellUI.h"
#include "Hero.h"
#include "Finish.h"
#include "LootUI.h"
#include "Campaign.h"
#include "RainfrontRules.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "KeepReceipt.h"
#include "Breakshore.h"


namespace FluxChartProgress
{
 // The narrative repeats independently from the procedural district deck.
 // An old saved layout has no draw in that deck until the next deployment.
 struct FPosition { int32 Index,Period,Cycle; };
 constexpr FPosition At(int32 Sector,int32 Period)
 {
  const int32 N=Sector>0?Sector-1:0;
  return {N%Period+1,Period,1+N/Period};
 }
 constexpr FPosition Story(int32 Sector){return At(Sector,30*10);}
 constexpr FPosition Route(int32 Sector,bool Current=false){return At(Sector,Current?Breakshore::Count:Rainfront::Count);}
 static_assert(Route(450,true).Index==450&&Route(451,true).Cycle==2);
 static_assert(Story(300).Index==300&&Story(301).Cycle==2&&Story(301).Index==1);
 static_assert(Route(301).Index==301&&Route(350).Cycle==1&&Route(351).Index==1);
 static_assert(Story(351).Index==51&&Route(351).Cycle==2);
 static_assert(Story(2101).Cycle==8&&Route(2101).Cycle==7);
}

void AFluxHUD::DrawHUD(){
 Super::DrawHUD();
 AField* F=Cast<AField>(GetOwningPawn());
 if(!Canvas||!F||!F->P)return;
#if !UE_BUILD_SHIPPING
 if(F->TrialMode&&FReel::Filming())return;
 if(PadDiagnostic::Selected()){PadDiagnostic::Draw(*this,*Canvas);return;}
#endif
 auto* P=F->P.Get();
 float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 float W=Canvas->SizeX/U,H=Canvas->SizeY/U,C=W*.5f,M=H*.5f;
 FLinearColor Dark(.004f,.012f,.023f,.9f),Ice(.13f,.94f,.88f),Gold(1,.49f,.12f),White(.94f,.98f,1),Grey(.52f,.69f,.75f),Red(1,.12f,.08f);
 auto Box=[&](float X,float Y,float A,float B,FLinearColor Tint){DrawRect(Tint,X*U,Y*U,A*U,B*U);};
 auto Label=[&](FString T,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
  FluxText(Canvas,T,X*U,Y*U,Size*U,Tint,Center);
 };
 auto Bar=[&](float X,float Y,float A,float Fraction,FLinearColor Tint){
  Box(X,Y,A,5,FLinearColor(.09f,.14f,.19f));Box(X,Y,A*FMath::Clamp(Fraction,0.f,1.f),5,Tint);
 };
 auto Num=[](int32 Value){return FString::FromInt(Value);};
 if(F->PadLink.Protection.Visible()){
  const auto& Guard=F->PadLink.Protection;
  const bool Back=Guard.Hold==SignalPad::EHold::Returned;
  const auto Accent=Back?Ice:Gold;
  Box(0,0,W,H,FLinearColor(.001f,.005f,.015f,.64f));
  Box(C-310,M-121,620,242,Dark);Box(C-310,M-121,620,4,Accent);
  Label(TEXT("COMBAT PAUSED"),C,M-96,17,Accent,true);
  Label(Back?TEXT("Controller reconnected"):TEXT("Controller disconnected"),C,M-61,32,White,true);
  Label(Back?(Guard.Armed?TEXT("Press A to resume"):TEXT("Release A, then press it to resume")):
   TEXT("Checking for your controller automatically..."),C,M-2,21,Accent,true);
  Box(C-252,M+46,504,1,FLinearColor(.1f,.23f,.3f));
  Label(TEXT("ENTER     Continue with mouse and keyboard"),C,M+67,18,Grey,true);
  return;
 }
 if(F->Reel.Active){F->Reel.Large(*this,*Canvas,*F);return;}
 if(F->Classes.Active){F->Classes.Draw(*this,*F,*Canvas);return;}
 if(F->GearStudio.Active){F->GearStudio.Draw(*this,*F,*Canvas);return;}
 if(F->AirGate.Open){F->AirGate.Draw(*this,*F,*Canvas);return;}
 if(F->IsleRun.Open&&F->Trek.Choosing(*F)){F->IsleRun.Draw(*this,*F,*Canvas);return;}
 if(F->Trek.Hunts.Open()){F->Trek.Hunts.Draw(*this,*F,*Canvas);return;}
 if((F->Redoubt.Board&&F->Trek.Choosing(*F))||F->Redoubt.Shop){F->Redoubt.Draw(*this,*F,*Canvas);return;}
 if((F->Passage.Board&&F->Trek.Choosing(*F))||F->Passage.Choosing){F->Passage.Draw(*this,*F,*Canvas);return;}
 if((F->Opera.Board&&F->Trek.Choosing(*F))||F->Opera.Choosing){F->Opera.Draw(*this,*F,*Canvas);return;}
 if(F->Estuary.Board&&F->Trek.Choosing(*F)){F->Estuary.Draw(*this,*F,*Canvas);return;}
 if(F->Lantern.Reading&&F->Trek.Choosing(*F)){F->Lantern.Draw(*this,*F,*Canvas);return;}
 if(F->Vigil.Open&&F->Trek.Choosing(*F)){F->Vigil.Desk(*this,*F,*Canvas);return;}
 if(F->Zenith.Draw(*this,*F,*Canvas))return;
 if(F->Dungeon.Open&&F->Trek.Choosing(*F)){F->Dungeon.Draw(*this,*F,*Canvas);return;}
 if(F->Summit.Open&&F->Trek.Choosing(*F)){F->Summit.Draw(*this,*F,*Canvas);return;}
 if(F->Trek.Choosing(*F)){F->Trek.Draw(*this,*F,*Canvas);return;}
 if(F->Lighthouse.Book.Active()){F->Lighthouse.Draw(*this,*F,*Canvas);return;}
 if(F->Vault.Active){F->Vault.Draw(this,*F,Canvas);return;}
 if(F->RequestMenu.Active){F->RequestMenu.Draw(this,*F,Canvas);return;}
 if(F->Proof.Picker||F->Proof.Console){F->Proof.Draw(this,*F,Canvas);return;}
 if(F->Settings){
  if(F->OutputCab.Active){F->OutputCab.Draw(*this,*F,Canvas);return;}
  if(F->PadFeel.Page){F->PadFeel.Draw(this,*F,Canvas);return;}
  Box(0,0,W,H,FLinearColor(.002f,.005f,.012f,.8f));Box(C-375,M-285,750,570,Dark);
  Label(TEXT("CONTROL ROOM"),C-335,M-263,39,White);
  const auto Hover=FLinearColor(.028f,.094f,.126f);
  if(F->Pointer.Over(297,141,234,36))Box(C-343,M-219,234,36,Hover);
  if(F->Pointer.Over(683,111,290,33))Box(C+43,M-249,290,33,Hover);
  if(F->Pointer.Over(687,146,275,33)&&!F->Practice&&!F->Proof.Active)Box(C+47,M-214,275,33,Hover);
  Label(TEXT("X / R    Audio & display"),C-334,M-208,18,Ice);
  if(F->Clock<F->OutputCab.ReceiptUntil)
   Label(F->OutputCab.Returned?TEXT("Discarded"):TEXT("Applied"),C-82,M-208,16,Gold);
  Label(TEXT("LB / RB    Q / E    Controller  >"),C+53,M-236,16,Ice);
  if(!F->Practice&&!F->Proof.Active)Label(TEXT("Y / L    Field guide"),C+53,M-208,16,Gold);
  const TCHAR* Keys[]={TEXT("Horizontal look"),TEXT("Vertical look"),TEXT("Mouse sensitivity"),TEXT("Stick dead zone"),TEXT("Invert Y   /   right stick"),TEXT("Aim assist"),TEXT("Camera shake"),TEXT("Controller vibration")};
  for(int I=0;I<8;I++){
   bool Sel=I==F->SettingsRow;float Y=M-172+I*46;
   if(Sel)Box(C-340,Y,680,44,Ice);
   else if(F->Pointer.Over(300,Y-M+360,680,44))Box(C-340,Y,680,44,Hover);
   Label(I==3&&F->PadFeel.Config.Radial()?TEXT("Menu stick dead zone"):Keys[I],C-321,Y+10,21,Sel?Dark:White);
   FString Value=(I<4||I==7)?FString::Printf(TEXT("%d%%"),FMath::RoundToInt(F->Tune[I]*100)):FString((I==4?F->Tune[I]<0:F->Tune[I]>0)?TEXT("ON"):TEXT("OFF"));
   if(I==4)Label(F->Tune[4]<0?TEXT("Push up to look down"):TEXT("Push up to look up"),C-43,Y+13,16,Sel?Dark:Grey);
   Label(Value,C+250,Y+10,21,Sel?Dark:Ice,true);
   if(Sel&&I!=4&&I!=5&&I!=6){
    Label(TEXT("<"),C+176,Y+10,20,Dark,true);
    Label(TEXT(">"),C+318,Y+10,20,Dark,true);
   }
  }
  if(F->Proof.Active)Label(TEXT("D-PAD / ARROWS     Adjust             B / ESC     Session only"),C,M+213,18,Grey,true);
  else{
   const auto Save=FluxTitle::Bounds(FluxTitle::EAction::Apply);
   const bool Hot=F->Pointer.Is(FluxTitle::EAction::Apply);
   Box(C+Save.X-640,M+Save.Y-360,Save.W,Save.H,Hot?Ice:FLinearColor(.014f,.073f,.092f));
   Label(TEXT("B / ESC    Save & close"),C+Save.Center()-640,M+212,17,Hot?Dark:Ice,true);
   Label(TEXT("D-PAD / ARROWS    Adjust"),C-319,M+213,18,Grey);
  }
  if(!F->PadLink.Hidden){
   const auto& Link=F->PadLink;
   Label(FString(Link.Name())+TEXT("    /    ")+Link.Hint(),C,M+246,17,Link.Status.Ready()?Ice:White,true);
  }
  return;
 }
 if(F->HeroPage){F->CrewMenu.Draw(this,*F,Canvas);return;}
 if(F->Dossier.Active){F->Dossier.Draw(this,*F,Canvas);return;}
 if(F->Outlands.Draw(*this,*F,*Canvas))return;
 if(F->Chart){
  if(F->Lifeline.Active()){F->Lifeline.Map(*this,*F,*Canvas);return;}
  if(F->Redoubt.Active()){F->Redoubt.Map(*this,*F,*Canvas);return;}
  if(F->Passage.Active()){F->Passage.Map(*this,*F,*Canvas);return;}
  if(F->Opera.Active()){F->Opera.Map(*this,*F,*Canvas);return;}
  if(F->Estuary.Active()){F->Estuary.Map(*this,*F,*Canvas);return;}
  if(F->Lantern.Active()){F->Lantern.Map(*this,*F,*Canvas);return;}
  Box(0,0,W,H,FLinearColor(.002f,.005f,.012f,.85f));Box(C-546,M-311,1092,622,Dark);
  Label(F->District.ToUpper(),C-514,M-272,31,Ice);
  const bool SignedRoute=F->Trek.Mode(*F)&&!F->Dungeon.Active()&&!F->Summit.Active()&&Driftbound::Signed(*P);
  if(F->Trek.Mode(*F)){
   const FString Heading=SignedRoute?F->Trek.Title(*F)+TEXT("    /    ")+Highcourt::Name(*F):F->Trek.Title(*F);
   Label(Heading,C-514,M-215,Heading.Len()>37?16.f:19.f,White);
   Label(F->Trek.Aim(*F),C-514,M-174,15,Ice);
   Label(F->Trek.Hint(*F),C-514,M-144,15,Grey);
  }else{
   const bool EndlessMode=FSwarmRun::Active(*F);
   const auto Counter=[&](float Y,const TCHAR* Name,FluxChartProgress::FPosition R,FLinearColor Accent){
    Label(Name,C-514,M+Y,16,Accent);
    Label(FString::Printf(TEXT("%03d / %d"),R.Index,R.Period),C-426,M+Y,16,White);
    const float Ratio=float(R.Index)/R.Period;
    Bar(C-322,M+Y+7,103,Ratio,Accent);
    Box(C-322+100*Ratio,M+Y+5,3,9,White);
    Label(FString::Printf(TEXT("CYCLE  %d"),R.Cycle),C-198,M+Y,16,Grey);
   };
   if(EndlessMode){
    Label(FString::Printf(TEXT("ENDLESS SWARM    /    SECTOR  %03d"),P->Wave),C-514,M-215,19,White);
    Label(F->Swarm.Status(*F),C-514,M-174,17,Gold);
   }else{
    Label(FString::Printf(TEXT("CHAPTER  %02d    /    %s"),1+FluxRun::Chapter(P->Wave),FluxRun::ChapterName(P->Wave)),C-514,M-215,19,White);
    Counter(-174,TEXT("STORY"),FluxChartProgress::Story(P->Wave),Grey);
   }
   if(P->RainfrontWave==P->Wave&&P->Wave>0)
    Counter(-145,TEXT("ROUTE"),FluxChartProgress::Route(P->Wave,P->BreakshoreWave==P->Wave),Ice);
   else Label(TEXT("ROUTE    /    Returning to a saved district"),C-514,M-145,16,Ice);
  }
  if(F->Dungeon.Active()){
   Label(F->Dungeon.Final()?FluxRun::Name(F->BossType):TEXT("Sentries"),C-514,M-111,25,Gold);
   Label(TEXT("Station 2 is upstairs. Follow the ramps."),C-514,M-76,17,Grey);
  }else{
  Label(Highcourt::Name(*F),C-514,M-111,25,Gold);
  if(SignedRoute)Label(F->HasBoss?F->Trek.Brief(*F):FString(TEXT("Optional seal   /   "))+F->Trek.Brief(*F),C-514,M-76,17,Grey);
  else Label(FSwarmRun::Active(*F)?TEXT("Three surges, two resupplies, then a boss."):(F->HasBoss?TEXT("Warden encounter"):TEXT("Defeat the horde to draw out the boss.")),C-514,M-76,17,Grey);
  if(SignedRoute&&F->Anomaly&&!F->Vigil.Active&&!F->Aviary.Active())
   Label(FString(FluxRun::Event(F->Anomaly))+TEXT("   /   ")+FluxRun::Rule(F->Anomaly),C-514,M-47,15,Ice);
  }
  const TCHAR* Marks[]={TEXT("You"),TEXT("Gear cache"),TEXT("Medical supplies"),TEXT("Hostile"),TEXT("Boss")};
  FLinearColor Palette[]={Ice,FLinearColor(.8f,.27f,1),FLinearColor(.25f,1,.48f),Red,Gold};
  if(F->Dungeon.Active()){
   Label(TEXT("G   Guard       B   Boss       E   Exit"),C-514,M-12,18,Gold);
   Label(TEXT("Numbers show the station positions."),C-514,M+23,17,White);
   Label(TEXT("Stand there and hold LT or right mouse."),C-514,M+54,17,White);
   Label(TEXT("Cross the open gate to save your progress."),C-514,M+85,17,Grey);
   Label(TEXT("Look in the side passages for a hidden cache."),C-514,M+140,16,Ice);
   Label(TEXT("Repeat on Veteran or find all 3 for trait two."),C-514,M+172,16,Grey);
  }else for(int I=0;I<5;I++){Box(C-510,M-12+I*30,10,10,Palette[I]);Label(Marks[I],C-481,M-17+I*30,18,White);}
  if(F->Summit.Pair.Active()){
   const auto& Team=F->Summit.Pair.Run;
   const TCHAR* Task=Team.Z==0?TEXT("Hold LT or RMB on gold through the chime."):
    Team.Z==1?TEXT("Pause on blue. Carry the cable to gold."):TEXT("On gold, look at both allies in order.");
   Label(Team.Won()?TEXT("All links complete. Defeat the hostiles."):Task,C-514,M+166,16,Gold);
   Label(TEXT("Gold rewards speed. Late links still count."),C-514,M+198,16,White);
  }else if(F->Summit.Active()){
   Label(TEXT("Stand on a numbered seal for 0.8s."),C-514,M+166,17,Gold);
   Label(TEXT("Bank all three and win for an extra Polaris step."),C-514,M+198,16,White);
  }else if(const auto* Shore=Breakshore::Find(GetWorld());Shore&&!F->Courier.Visible()&&!F->Practice){
   Label(TEXT("RELAY PADS     /     Follow the numbered rings"),C-514,M+166,16,Gold);
   Label(TEXT("Cross two different rings within 14s for a bonus."),C-514,M+198,15,White);
  }else if(const auto* Coast=Wildcoast::Find(GetWorld());Coast&&!F->Courier.Visible()&&!F->Practice){
   Label(Coast->Status(),C-514,M+166,16,Gold);
   Label(TEXT("W +22 mana    ! Exit    X Drains 12 mana"),C-514,M+198,16,White);
   if(Coast->Crossings.Open())Label(TEXT("||   Both stripes in 2.6s   /   Haste + dodge"),C-514,M+221,16,Ice);
  }else if(const auto* Tide=Rainfront::Find(GetWorld());Tide&&!F->Courier.Visible()&&!F->Practice){
   Label(Tide->Status(),C-514,M+166,16,Gold);
   Label(Tide->Lesson(),C-514,M+198,15,White);
  }else if(const auto* Rail=Crossrail::Find(GetWorld());Rail&&!F->Courier.Visible()&&!F->Practice){
   Label(Rail->Status(F->Age),C-514,M+166,16,Gold);
   Label(TEXT("1  Slow mobs     2  Stop 8 bolts     /    24s"),C-514,M+198,16,White);
  }else if(const auto* Bell=Causeway::Find(GetWorld());Bell&&!F->Courier.Visible()&&!F->Practice){
   Label(Bell->Status(P->Kills),C-514,M+166,16,Gold);
   Label(TEXT("1  Mana     2  Heal     3  Shield + power"),C-514,M+198,16,White);
  }else if(F->Roofline.Visible()&&!F->Courier.Visible()){
   Label(F->Roofline.Status(),C-514,M+166,17,Gold);
   Label(TEXT("Jump into rings for mana, alloy and weapon XP."),C-514,M+198,16,White);
  }else if(!F->Dungeon.Active()&&!F->Courier.Visible()){
   const TCHAR* Tag=!SignedRoute?TEXT("CONTRACT   /   "):P->BountyWave==P->Wave?
    TEXT("BOUNTY COMPLETE   /   "):TEXT("OPTIONAL BOUNTY   /   ");
   Label(FString(Tag)+Enamel::Objective(F->Contract),C-514,M+166,SignedRoute?16.f:17.f,Gold);
  Label(FString::Printf(TEXT("%d completed     /     %d alloy"),P->Contracts,P->Alloy),C-514,M+198,17,White);
  }
  Label(TEXT("B / M     Close map"),C-514,M+245,18,Ice);
  const auto* Baths=FluxCistern(GetWorld());
  FCircuit::Chart(this,Canvas,*F,C,M,U);
  const float A=C+220,K=548.f/(FluxWorldHalf*2);
  Box(A-274,M-274,548,548,FLinearColor(.021f,.034f,.06f));
  for(int Pass=0;Pass<2;Pass++)for(auto& R:FluxMap(GetWorld())){
   if((R.Kind<2)!=bool(Pass))continue;
   FLinearColor Swatches[]={FLinearColor(.17f,.25f,.3f),Grey,FLinearColor(.025f,.14f,.16f),FLinearColor(.08f,.09f,.13f)};
   Box(A+(R.Center.Y-R.Half.Y)*K,M-(R.Center.X+R.Half.X)*K,FMath::Max(1.,2*R.Half.Y*K),FMath::Max(1.,2*R.Half.X*K),Swatches[R.Kind]);
  }
  if(Baths)F->Sluice.Chart(*this,*F,*Canvas,*Baths,false);
  if(const auto* Tide=FluxTides(GetWorld())){
   const bool Live=Tide->State==Undertow::EPhase::Live;
   const FLinearColor Ink=Live?Ice:Tide->State==Undertow::EPhase::Charging?Gold:Grey;
   const TCHAR* Status=Live?TEXT("LIVE"):Tide->State==Undertow::EPhase::Charging?TEXT("CHARGING"):TEXT("IDLE");
   Label(FString::Printf(TEXT("CURRENT    /    %s"),Status),C-304,M-17,16,Ink);
   Label(TEXT("Sprint with arrows for +56%"),C-304,M+11,15,White);
   Label(TEXT("Live lanes stop enemy bolts"),C-304,M+35,15,White);
   Label(TEXT("and stagger ground troops."),C-304,M+57,15,White);
   Label(TEXT("Long lamp bays open on surge."),C-304,M+86,14,Grey);
   for(const auto& Run:Tide->Plan.Runs){
    auto InkLine=[&](FVector Start,FVector End,float Width){
     DrawLine((A+Start.Y*K)*U,(M-Start.X*K)*U,(A+End.Y*K)*U,(M-End.X*K)*U,Ink,Width*U);
    };
    const FVector End=Run.At(Run.Half,0);
    InkLine(Run.At(-Run.Half,0),End,2.5f);
    for(int S:{-1,1})InkLine(End,Run.At(Run.Half-235.,S*180.),2.5f);
   }
  }
  if(const auto* Train=FluxTraffic(GetWorld())){
   const auto& Route=Train->Route;
   const FVector Cab=Route.Car(Train->Elapsed).GetLocation();
   for(int I=0;I<48;++I){
    const FVector Pos=Route.Point(I*(Route.Length()/48.));
    Box(A+Pos.Y*K-1.3f,M-Pos.X*K-1.3f,2.6f,2.6f,Grey);
   }
   for(int I=0;I<2;++I){
    const float Y=M-Route.Station(I).X*K;
    const FLinearColor Tone=Train->Open(I)?FLinearColor(.18f,1,.66f):Gold;
    Box(A-12,Y-12,24,24,Dark);Box(A-12,Y-12,24,3,Tone);
    Label(TEXT("S"),A,Y-9,16,Tone,true);
   }
   Box(A+Cab.Y*K-5,M-Cab.X*K-5,10,10,Ice);
  }
  if(F->Summit.Active())for(int I=0;I<3;++I){
   const FVector Base=F->Summit.Site(I);
   const float X=A+float(Base.Y)*K,Y=M-float(Base.X)*K;
   const auto& Team=F->Summit.Pair.Run;
   const bool Lit=F->Summit.Seals.Lit(I);
   const bool Current=Team.Active()&&!Team.Won()&&Team.Links==Team.Phase&&I==Team.Target();
   const auto Tone=Current?(Team.Task()==TandemRun::ETask::Take?Ice:Gold):Team.Active()?(Lit?Ice:Grey):Lit?Ice:Gold;
   const float Radius=Current?16.f:12.f;
   Box(X-Radius,Y-Radius,Radius*2,Radius*2,Tone);Box(X-10,Y-10,20,20,Dark);
   Label(!Current&&Lit?TEXT("+"):Num(I+1),X,Y-9,16,Tone,true);
  }
  if(const auto* Coast=Wildcoast::Find(GetWorld());Coast&&!F->Practice)
   Coast->Crossings.Mark(A,M,K,Box);
  if(!F->Dungeon.Active())F->Guideway.Draw(*this,*F,*Canvas,true);
  // Optional stations stay underneath every supply, combatant and objective.
  if(!Baths||F->Sluice.Ground(*F))F->FieldPosts.Chart(*this,*F,*Canvas,A,M,K,U);
  auto Mark=[&](FVector L,int I,float R){Box(A+L.Y*K-R,M-L.X*K-R,2*R,2*R,Palette[I]);};
  for(auto& S:F->Supplies)if(S.Type>=3&&ScopeGoals::Available(*F,S)&&(!Baths||F->Sluice.Selected(*F,S.Pos)))Mark(S.Pos,S.Type==4?1:2,4);
  for(const auto& B:F->Bots)if(ScopeGoals::Contact(B)&&(!Baths||F->Sluice.Selected(*F,B.Pos))){
   const bool Major=B.Boss()||B.Giant.IsValid()||B.Pursuit.Kind!=0;
   Mark(B.Pos,Major?4:3,Major?7:3);
  }
  if(const auto* Tide=Rainfront::Find(GetWorld());Tide&&!F->Practice){
   for(int J=0;J<Rainfront::Pools;++J){
    const auto Point=Tide->Sites.Lake[J];
    const auto Beat=Rainfront::Tide(Tide->Sites.Id,J,Tide->Time);
    const auto Tint=Tide->PlayerStep[J]==Beat.Step?Grey:Beat.Crest?Gold:Ice;
    const float X=A+float(Point.Y)*K,Y=M-float(Point.X)*K;
    Box(X-10,Y-10,20,20,Dark);
    Label(FString::FromInt(J+1),X,Y-9,14,Tint,true);
    Box(X-9,Y+8,18.f*float(Beat.Rise),2,Tint);
   }
  }
  if(const auto* Rail=Crossrail::Find(GetWorld());Rail&&!F->Practice){
   const float Left=A-float(Crossrail::Side)*K,Top=M-float(Crossrail::East)*K,Span=float(Crossrail::Side*2)*K;
   const float Tall=float(Crossrail::East-Crossrail::West)*K;
   const auto Frame=Rail->Run.Mode==Crossrail::Screen?Ice:Rail->Run.Mode==Crossrail::Brake?Gold:Grey;
   Box(Left,Top,Span,1,Frame);Box(Left,Top+Tall,Span,1,Frame);
   Box(Left,Top,1,Tall,Frame);Box(Left+Span,Top,1,Tall,Frame);
   for(int I=0;I<2;++I){
    const auto& At=Rail->Sites.Pads[I];
    const float X=A+At.Y*K,Y=M-At.X*K;
    const auto Tone=(Rail->Run.Ready()||Rail->Run.Mode==I+1)?(I?Ice:Gold):Grey;
    Box(X-10,Y-10,20,20,Tone);Box(X-8,Y-8,16,16,Dark);
    Label(Num(I+1),X,Y-9,16,Tone,true);
   }
  }
  if(const auto* Coast=Wildcoast::Find(GetWorld());Coast&&!F->Practice){
   for(int I=0;I<Wildcoast::Sites;++I){
    const auto& At=Coast->SitesPlan.Wells[I];
    const float X=A+At.Y*K,Y=M-At.X*K;
    const auto State=Wildcoast::State(I,Coast->Time);
    const auto Tone=State==Wildcoast::Surge?FLinearColor(1,.18f,.095f):State==Wildcoast::Warning?Gold:Coast->Run.PaidAt(I)?Grey:Ice;
    const auto Symbol=State==Wildcoast::Surge?FString(TEXT("X")):State==Wildcoast::Warning?FString(TEXT("!")):
     Coast->Run.PaidAt(I)?FString(TEXT("-")):FString(TEXT("W"));
    Box(X-10,Y-10,20,20,Tone);Box(X-8,Y-8,16,16,Dark);
    Label(Symbol,X,Y-9,16,Tone,true);
   }
  }
  if(const auto* Shore=Breakshore::Find(GetWorld());Shore&&!F->Practice){
   for(int J=0;J<Shore->Sites.Num;++J){
    const FVector& Pos=Shore->Sites.Pad[J];
    const float X=A+Pos.Y*K,Y=M-Pos.X*K;
    const FLinearColor Tone=Shore->Hue(J);
    Box(X-11,Y-11,22,22,Tone);Box(X-9,Y-9,18,18,Dark);
    Label(Num(J+1),X,Y-9,16,Tone,true);
   }
  }
  if(const auto* Bell=Causeway::Find(GetWorld());Bell&&!F->Practice){
   for(int I=0;I<3;++I){
    const auto& At=Bell->Sites.Bells[I];
    const float X=A+At.Y*K,Y=M-At.X*K;
    const bool Active=Bell->Run.Live(I);
    const auto Tone=Active?Gold:Grey;
    Box(X-11,Y-11,22,22,Tone);Box(X-9,Y-9,18,18,Dark);
    Label(Bell->Run.Bits&(1<<I)?FString(TEXT("+")):Num(I+1),X,Y-9,16,Tone,true);
   }
  }
  if(F->Trek.Crown.Active())F->Trek.Crown.Legend(*this,*F,*Canvas,C,M,U);
  F->Skiff.Map(*this,*F,*Canvas,A,M,K,U);
  F->Spillway.Map(*this,*F,*Canvas,A,M,K,U);
  if(F->Dungeon.Active())F->Dungeon.Map(*this,*F,*Canvas,A,M,K,U);
  FVector Loc=F->GetActorLocation(),Forward=F->GetControlRotation().Vector();
  if(!Baths||F->Sluice.Selected(*F,Loc)){Mark(Loc,0,6);Mark(Loc+Forward*310,0,3);}
  if(!Baths||F->Sluice.Ground(*F)){
   if(F->Courier.Visible())F->Courier.DrawChart(this,*F,Canvas);
   else F->LineOps.DrawChart(this,*F,Canvas);
  }else if(F->Courier.Visible())Label(TEXT("Relay run is on the lower level"),C-514,M+166,16,Gold);
  if(auto* Track=FluxRailhead(GetWorld()))Track->Draw(this,*F,Canvas,true);
  if(auto* Arch=FluxSkyvault(GetWorld()))Arch->Draw(this,*F,Canvas,true);
  if(auto* Frost=FluxWinter(GetWorld()))Frost->Chart(this,*F,Canvas);
  if(Baths)F->Sluice.Chart(*this,*F,*Canvas,*Baths,true);
  F->TrailHunt.Draw(this,*F,Canvas);
  F->Foundry.Chart(this,*F,Canvas);
  F->Soundings.Chart(this,*F,Canvas);
  if(!Baths||F->Sluice.Ground(*F))F->Cabinet.Chart(this,*F,Canvas);
  if(F->Dossier.Available(*F)){
   Box(C-335,M+314,670,31,Dark);
   Label(F->Trek.Mode(*F)?FString(TEXT("Down / L    Field dossier       then Y / H    Caravan hunts")):
     F->Dossier.MapHint(*P),C,M+319,17,Ice,true);
  }
  return;
 }
 if(F->ConfirmQuit){
  using Button=FluxTitle::EAction;
  const bool Failed=F->SaveFail,Locked=Failed&&F->P->ReadOnly();
  const float Height=Failed?290.f:234.f;
  Box(0,0,W,H,FLinearColor(.003f,.006f,.012f,.72f));
  Box(C-280,M-133,560,Height,Dark);Box(C-280,M-133,560,4,Failed?Gold:Ice);
  Label(Failed?(Locked?TEXT("Read-only session"):TEXT("Checkpoint failed")):TEXT("Exit Game?"),C,M-105,33,White,true);
  Label(Failed?(Locked?TEXT("Back up both saves. Restart on the latest version."):
   TEXT("Check disk space and access, then retry.")):TEXT("Save your progress and return to the desktop."),C,M-40,18,Grey,true);
  auto Action=[&](Button Id,const TCHAR* Legend,FLinearColor Tone){
   const auto R=FluxTitle::Bounds(Id);
   const float X=C-640+R.X,Y=M-360+R.Y;
   const bool Hot=F->Pointer.Is(Id);
   Box(X,Y,R.W,R.H,Hot?Tone:FLinearColor(.023f,.061f,.096f));
   Box(X,Y,3,R.H,Tone);
   Label(Legend,X+R.W*.5f,Y+R.H*.5f-11,18,Hot?Dark:Tone,true);
  };
  Action(Button::Stay,TEXT("B / ESC    Stay"),White);
  Action(Button::Save,Failed?TEXT("A / ENTER    Retry"):TEXT("A / ENTER    Save & exit"),Ice);
  if(Failed)Action(Button::Discard,TEXT("X / R    Quit without saving"),Gold);
  return;
 }
 if(!F->Ready){
  if(F->GateEnabled)F->Journey.DrawGate(*this,*F,*Canvas);
  else if(F->Journey.Screen.Open)F->Journey.Draw(*this,*F,*Canvas);
  else F->Deck.Draw(*this,*F,*Canvas);
  return;
 }
 if(F->KitBag.Active){F->KitBag.Draw(*this,*F,*Canvas);return;}
 if(F->BenchDesk.Active){F->BenchDesk.Draw(*this,*F,*Canvas);return;}
 if(F->Blades.Open){F->Blades.Draw(*this,*F,*Canvas);return;}
 if(F->TalentDesk.Active){F->TalentDesk.Draw(*this,*F,*Canvas);return;}
 if(F->PetDesk.Active){F->PetDesk.Draw(*this,*F,*Canvas);return;}
 if(F->Technique.Board){F->Technique.Draw(this,*F,Canvas);return;}
 if(F->Tree&&F->Node>=60){DrawSpellbook(this,F,Canvas);return;}
 const bool Teach=!F->Practice&&!F->Proof.Active&&F->Lighthouse.Book.Teaching(P->Wave);
 if(F->Tree){
  if(F->Craft.Desk.Open){F->Craft.Desk.Draw(*this,*F,*Canvas);return;}
  if(F->GunTrack.Desk.Open()){F->GunTrack.Draw(*this,*F,*Canvas);return;}
  DrawSkillTree(this,P,F->Node,Canvas->SizeX,Canvas->SizeY,Canvas,Teach);
  if(F->Node>=45&&F->Node<60)F->GunTrack.Button(*this,*F,*Canvas);
  else if(F->Node>=0&&F->Node<45){
   const bool Hot=F->Pointer.Over(613,580,300,42);
   Box(C-27,M+220,300,42,Hot?White:Ice);
   Label(TEXT("RS DOWN  /  L     Fieldcraft"),C+123,M+231,17,Dark,true);
  }
  F->TalentDesk.Badge(*this,*F,*Canvas);
  if(FPetDesk::Enabled(*F)){
   const auto Tint=F->Pointer.Over(1080,38,148,36)?White:Ice;
   Box(C+440,M-322,148,36,Tint);
   const int Id=P->PetSlot;
   const int Spare=FieldPet::Valid(Id)?FieldPet::Level(FieldPet::XP(*P,Id))-FieldPet::Spent(FieldPet::Code(*P,Id)):0;
   Label(Spare>0?FString::Printf(TEXT("RT / P   Pets +%d"),Spare):FString(TEXT("RT / P    Pets")),C+514,M-314,17,Dark,true);
  }
  return;
 }
 if(F->StyleView>=0){
  const int Id=P->Owned[F->Cursor],Pick=F->StyleView;
  if(Tideplate::Studio(*this,*F,*Canvas,Id,Pick))return;
  const auto& S=Enamel::Coats[Pick];
  const FLinearColor Accent=Enamel::RGB(S.Detail);
  Box(0,0,W,121,Dark);Box(0,119,W,3,Accent);
  for(int K=0;K<7;K++)for(int Side:{-1,1}){
   float X=C+Side*536;float Y=M-153+K*41;
   Box(X-3,Y,6,2,Accent);Box(X+Side*17-1,Y,2,20,FLinearColor(.16f,.23f,.30f));
  }
  Label(TEXT("FINISH STUDIO"),55,23,32,White);
  Label(P->Gun(Id).Name,55,70,20,Ice);
  Box(C-591,135,204,36,Dark);
  Label(TEXT("X / Z    3D showroom"),C-578,143,17,Ice);
  Label(S.Name,C,31,32,White,true);
  bool Owned=Enamel::Owned(P,Pick);
  const int TradeId=Pick-SkyRuns::OldCoats;
  const bool SignedFinish=Pick>=SkyRuns::Coats;
  const bool Sky=TradeId>=0&&!SignedFinish;
  if(Sky)FCircuit::Badge(this,TradeId,C-217,20,58,U);
  static const TCHAR* const Chambers[]={TEXT("Bellweather Rise"),TEXT("Ochre Falls"),TEXT("Neon Night Market"),TEXT("all three Passages")};
  const FString Lock=SignedFinish?FString::Printf(TEXT("Beat %s on Heroic    /    Departures > X or R"),Chambers[Pick-SkyRuns::Coats]):Sky?FString::Printf(TEXT("%s    /    %d of 2 routes    /    Launch to both decks"),
    FCircuit::Trade(TradeId),SkyRuns::Wins(P->SkyMap,TradeId)):
    FString::Printf(TEXT("%d / %d completed contracts"),P->Contracts,S.Need);
  Label(!Owned?Lock:Enamel::Index(P,Id)==Pick?TEXT("EQUIPPED"):TEXT("A / ENTER / CLICK    Apply finish"),C,78,17,Owned?Ice:Gold,true);
  Label(TEXT("D-PAD / ARROWS / WHEEL    Browse"),W-316,18,15,White);
  Label(TEXT("RS / A D / MOUSE    Rotate"),W-316,50,15,White);
  Label(TEXT("B / TAB / RMB    Armory"),W-316,81,15,Grey);
  const bool Fifth=Enamel::Styles(P)>SkyRuns::Coats;
  const float Height=Fifth?195.f:176.f;
  Box(0,H-Height,W,Height,Dark);
  for(int I=0;I<Enamel::Styles(P);I++){
   auto& Coat=Enamel::Coats[I];float X=C-551+278*(I%4),Y=H-Height+7+(I/4)*(Fifth?37.f:41.f);
   bool Chosen=I==Pick;
   Box(X,Y,268,36,Chosen?White:FLinearColor(.022f,.046f,.071f));
   if(I<SkyRuns::OldCoats||I>=SkyRuns::Coats||!FCircuit::Badge(this,I-SkyRuns::OldCoats,X+9,Y+2,32,U)){
    Box(X+9,Y+6,31,24,Enamel::RGB(Coat.Body));Box(X+26,Y+6,14,24,Enamel::RGB(Coat.Detail));
   }
   Label(Coat.Name,X+52,Y+8,17,Chosen?Dark:White);
   const FString Tag=Enamel::Index(P,Id)==I?FString(TEXT("ON")):Enamel::Owned(P,I)?FString():
     I>=SkyRuns::Coats?FString(TEXT("H")):I>=SkyRuns::OldCoats?FString::Printf(TEXT("%d/2"),SkyRuns::Wins(P->SkyMap,I-SkyRuns::OldCoats)):FString::Printf(TEXT("%d"),Coat.Need);
   Label(Tag,X+224,Y+9,15,Chosen?Dark:Gold);
  }
  return;
 }
 if(F->Quick.Active){F->Quick.Draw(this,*F,Canvas);return;}
 if(F->Brands.Active){F->Brands.Draw(*this,*F,*Canvas);return;}
 if(F->Patterns.Board.Active){F->Patterns.Draw(*this,*F,*Canvas);return;}
 if(F->Prism.Active){F->Prism.Draw(this,*F,Canvas);return;}
 if(F->Workshop.Active){F->Workshop.Draw(this,*F,Canvas);return;}
 if(F->ArmoryDesk.Active){F->ArmoryDesk.Draw(*this,*F,*Canvas);return;}
 if(F->Menu){DrawArmory(this,P,F->Cursor,F->LootSort,F->LootFilter,Canvas,F->Practice,F->ForgeRow,F->Proof.Active);if(F->TrainingDesk.Active)F->TrainingDesk.Draw(*this,*F,*Canvas);return;}
 if(F->Lifeline.Active()&&(F->Dead||F->Clear||F->Lifeline.Wheel())){F->Lifeline.Draw(*this,*F,*Canvas);return;}
 if(F->AfterAction.Draw(*this,*F,*Canvas))return;
 if(FluxKeepReport::Draw(*this,*F,*Canvas))return;
 // A regular retry has no live controls. Retire the previous aim, healing
 // prompt and damage overlay before showing a short cause and counter.
 // Dedicated activity results and second-chance prompts keep their own UI.
 if(F->Dead&&F->Wait>0&&F->LastImpact.Lethal&&!F->Practice&&!F->Proof.Active&&
    !F->Redoubt.Active()&&!F->Passage.Active()&&!F->Opera.Active()&&!F->Estuary.Active()&&
    !F->Lantern.Active()&&!F->Dungeon.Active()&&!F->Summit.Active()&&!F->Vigil.Active&&!F->Aviary.Active()){
  const auto& Impact=F->LastImpact;
  const bool Expedition=F->Trek.Mode(*F);
  const bool Seals=Expedition&&Driftbound::Signed(*P);
  const bool SwarmMode=FSwarmRun::Active(*F);
  const TCHAR* Mode=SwarmMode?TEXT("SWARM"):Expedition?TEXT("EXPEDITION"):TEXT("CAMPAIGN");
  const FString SourceText=FString(Impact.Boss?TEXT("BOSS "):TEXT(""))+Impact.Cause();
  const FString Tip=Impact.Advice();
  const float Span=564.f,X=C-Span*.5f,Ht=Seals?257.f:224.f,Y=M-Ht*.5f;
  const float Fraction=FMath::Clamp(1.f-F->Wait/2.6f,0.f,1.f);
  const float Count=FMath::CeilToInt(F->Wait*10.f)*.1f;
  Box(0,0,W,H,FLinearColor(.002f,.007f,.015f,.46f));
  Box(X-1,Y-1,Span+2,Ht+2,FLinearColor(.19f,.29f,.32f,.93f));
  Box(X,Y,Span,Ht,FLinearColor(.005f,.016f,.029f,.96f));
  Box(X,Y,4,45,Gold);
  Box(X+22,Y+44,Span-44,1,FLinearColor(.055f,.115f,.14f));
  Label(FString::Printf(TEXT("%s     /     %s %02d"),Mode,SwarmMode?TEXT("DISTRICT"):TEXT("SECTOR"),
    SwarmMode&&F->Swarm.District>0?F->Swarm.District:P->Wave),X+24,Y+12,17,Ice);
  const FString WaitText=FString::Printf(TEXT("%.1f s"),Count);
  Label(WaitText,X+Span-24-FluxTextWidth(WaitText,19),Y+11,19,White);
  Label(TEXT("REDEPLOYING"),C,Y+54,38,White,true);
  const bool LostStation=F->FieldPosts.Merit.Attempted();
  const FString Retained=F->SaveFail?TEXT("Gear and XP kept for this session"):TEXT("All gear and XP retained");
  Label(LostStation?Retained+TEXT("   /   Station goal reset"):Retained,C,Y+103,LostStation?17:19,Grey,true);
  if(Seals){
   const int Banked=Driftbound::Count(P->TrekSeals);
   Label(FString::Printf(TEXT("Retry room %d of 4    /    %d %s banked"),Driftbound::Step(P->Wave)+1,
    Banked,Banked==1?TEXT("seal"):TEXT("seals")),C,Y+135,17,Ice,true);
  }
  const float Band=Y+Ht-80;
  Box(X+22,Band,Span-44,58,FLinearColor(.026f,.056f,.079f,.96f));
  const float Gap=32.f;
  const float TextSize=FMath::Min(18.f,(Span-84.f-Gap)*18.f/FMath::Max(1.f,FluxTextWidth(SourceText,18)+FluxTextWidth(Tip,18)));
  const float Left=C-(FluxTextWidth(SourceText,TextSize)+Gap+FluxTextWidth(Tip,TextSize))*.5f;
  const float Axis=Left+FluxTextWidth(SourceText,TextSize)+Gap*.5f;
  Label(SourceText,Left,Band+28-TextSize*.5f,TextSize,Gold);
  Box(Axis,Band+18,1,22,Grey);
  Label(Tip,Axis+Gap*.5f,Band+28-TextSize*.5f,TextSize,White);
  Box(X,Y+Ht-4,Span,4,FLinearColor(.028f,.08f,.1f));
  Box(X,Y+Ht-4,Span*Fraction,4,Ice);
  if(F->SaveFail){
   Box(X,Y+Ht+12,Span,46,Dark);
   Label(P->ReadOnly()?TEXT("READ ONLY    Progress will be lost on exit"):TEXT("SAVE FAILED    Check free space"),C,Y+Ht+23,19,Gold,true);
  }
  return;
 }
 // The chest is already open. The receipt and earned bonuses own the screen
 // until the automatic return, even if the player was aiming at collection.
 const bool ChestReceipt=F->Wait>0&&F->Clear&&!F->Dead&&(F->Passage.Active()||F->Opera.Active());
 if(ChestReceipt){
  Box(0,0,W,H,FLinearColor(.006f,.014f,.024f,.34f));
  if(F->SaveFail){
   Box(C-258,78,516,54,Dark);
   Label(P->ReadOnly()?TEXT("READ ONLY    Progress will be lost on exit"):TEXT("SAVE FAILED    Check free space"),C,93,18,F->NoticeColor,true);
  }
 }else{
 auto OpticFrame=F->Optic.Read(*F,*this,*Canvas);
 F->Optic.Shade(*F,*Canvas,OpticFrame);
 if(F->Hurt>0){
  const float Wash=FluxOutput::Lamp(F->OutputCab.Applied.Flash);
  if(Wash>0)Box(0,0,W,H,FLinearColor(1,0,0,F->Hurt*.65f*Wash));
  if(Wash<1){
   const FLinearColor Edge(1,.13f,.05f,F->Hurt*1.5f*(1-Wash));
   Box(0,0,7,H,Edge);Box(W-7,0,7,H,Edge);
  }
 }
 const bool CompactHud=F->OutputCab.Applied.Compact&&!F->Practice&&!F->Proof.Active;
 if(F->Lifeline.Active()){ /* Squad objective owns this space. */ }
 else if(F->Aviary.Active())F->Aviary.Draw(*this,*F,*Canvas);
 else if(F->Proof.Active)F->Proof.DrawScore(this,*F,Canvas);else{
 Box(30,28,266,CompactHud?63.f:90.f,Dark);Box(30,28,4,CompactHud?63.f:90.f,Gold);
 // Advance() commits the next save while the previous sector is still visible.
 const int32 VisibleWave=F->Clear&&F->Wait>0&&!F->Practice&&!F->Trek.Mode(*F)?FMath::Max(1,P->Wave-1):P->Wave;
 const FString DistrictTitle=F->Trek.Mode(*F)?F->Trek.Brief(*F):FString::Printf(TEXT("%02d  /  %s"),VisibleWave,*F->BiomeLabel.ToUpper());
 FString LoomLabel=F->Loom.Status(*F);
 if(LoomLabel.IsEmpty()&&F->Trek.Mode(*F))LoomLabel=F->Inlay.Status(*F);
 if(!LoomLabel.IsEmpty())Label(LoomLabel,48,35,16,Ice);
 else Label(DistrictTitle,48,34,DistrictTitle.Len()>23?15.f:DistrictTitle.Len()>17?17.f:21.f,White);
 if(F->Trek.Mode(*F)&&!F->Dead&&!F->Clear){
  const auto& Trial=F->Trek.Progress;
  const float Part=F->Redoubt.Active()?F->Redoubt.Ratio():F->Passage.Active()?F->Passage.Ratio():F->Opera.Active()?F->Opera.Pass.Stage*.25f:F->Estuary.Active()?(F->Estuary.Chest?1.f:F->Estuary.Area<0?EstuaryBook::Total(P->EstuaryPaid)/3.f:F->Estuary.Done*.25f):F->Lantern.Active()?(F->Lantern.Ticket.Stage+(F->Lantern.Ticket.Stage==3?float(F->Lantern.Secured):float(F->Lantern.Puzzle.Cursor)/FMath::Max(1,F->Lantern.Puzzle.Size)))*.25f:F->Dungeon.Active()?F->Dungeon.Progress(*F):F->Summit.Active()?F->Summit.Progress():F->HasBoss?(Trial.OpenUntil-F->Age)/float(Driftbound::Seconds(Driftbound::Count(P->TrekSeals))):
   float(Trial.Score)/float(Driftbound::Need(F->Trek.Objective(*P)));
  Box(48,59,224,3,Grey*.22f);
  if(Part>0)Box(48,59,224*FMath::Min(1.f,Part),3,Ice);
 }
 const int WakeRemaining=F->Left+F->Bots.Num()+int(F->BossPending);
 const FString WakeLabel=F->Trek.Mode(*F)&&!F->Dead&&!F->Clear?F->Trek.Wake.Status(*F,WakeRemaining):FString();
 const auto& Siege=F->Opening.Siege;
 const FString WaveLine=Siege.Total&&F->BossPending?FString::Printf(TEXT("WAVE %d/%d   /   %d LEFT"),Siege.Round,Siege.Total,WakeRemaining-1):FString();
 if(FSwarmRun::Active(*F))F->Swarm.Draw(*this,*F,Canvas);
 else if(CompactHud){
  // Keep timed Wake directions and the tier marker. Reuse the count row only during an offer.
  const FString Encore=WakeLabel.IsEmpty()?F->Trek.EncorePrompt(*F):FString();
  if(!Encore.IsEmpty())Label(Encore,48,65,15,Gold);
  else if(!WaveLine.IsEmpty()&&WakeLabel.IsEmpty())Label(WaveLine,48,65,15,Gold);
  else
  Label(F->Redoubt.Active()?F->Redoubt.Progress():F->Passage.Active()?F->Passage.Progress():F->Opera.Active()?F->Opera.Progress():F->Estuary.Active()?F->Estuary.Progress():F->Lantern.Active()?F->Lantern.Progress():!WakeLabel.IsEmpty()?WakeLabel:F->Dungeon.Active()?F->Dungeon.Hint(*F):(F->Summit.Active()||F->Summit.Feedback(*F))?F->Summit.Hint(*F):FString::Printf(TEXT("%d LEFT  /  WARDEN %02d"),F->Left+F->Bots.Num()+int(F->BossPending),F->NextBoss),48,65,15,Gold);
  if(F->ChallengeTier>0)Label(FString::Printf(TEXT("T%d"),F->ChallengeTier),263,65,15,Ice);
 }else{
 Label(F->Redoubt.Active()?F->Redoubt.Progress():F->Passage.Active()?F->Passage.Progress():F->Opera.Active()?F->Opera.Progress():F->Estuary.Active()?F->Estuary.Progress():F->Lantern.Active()?F->Lantern.Progress():!WakeLabel.IsEmpty()?WakeLabel:!WaveLine.IsEmpty()?WaveLine:Num(WakeRemaining)+(WakeRemaining==1?TEXT("   HOSTILE REMAINS"):TEXT("   HOSTILES REMAIN")),48,66,16,Gold);
 Label(F->Trek.Mode(*F)?F->Trek.Hint(*F):FString::Printf(TEXT("WARDEN    /    SECTOR %02d"),F->NextBoss),48,89,15,Grey);
 if(F->ChallengeTier>0)Label(FString::Printf(TEXT("T%d"),F->ChallengeTier),249,88,15,Ice);
 }
 }
 auto Rail=CampaignHud::Measure(*F);
 // Protect small world tags from the timed guidance below the district card.
 if(F->Trek.Mode(*F)&&(F->Redoubt.Active()||F->Passage.Active()||F->Opera.Active()||F->Estuary.Active()||F->Lantern.Active()||F->Dungeon.Active()||F->Summit.Pair.Active()||
     CampaignHud::EventCard(*F)))
  Rail.LeftFloor=CompactHud?251:278;
 if(F->LineOps.Present||F->LineOps.Rewards>0){
  const auto Top=CampaignHud::RelayTop(CompactHud,F->Anomaly!=0,CampaignHud::EventCard(*F));
  const int Bottom=Top+(F->LineOps.Present&&F->LineOps.Claim<=0?36:60);
  if(Rail.LeftFloor<Bottom)Rail.LeftFloor=Bottom;
 }
 const bool Lesson=P->Wave<=3&&F->Lighthouse.Book.Showing!=BeaconGuide::Tip::None;
 const float HelpAlpha=CampaignHud::HelpFor(*F,Lesson);
 const auto Prompts=ControlHints::For(*F,Lesson);
 if(HelpAlpha>0.f){
  auto HintBox=[&](float X,float Y,float A,float B,FLinearColor Tint){Tint.A*=HelpAlpha;Box(X,Y,A,B,Tint);};
  auto HintText=[&](const FString& S,float X,float Y,float Size,FLinearColor Tint){
   Tint.A*=HelpAlpha;
   if(Rail.Scope)Size*=FMath::Min(1.f,(W-201.f-X)/FMath::Max(FluxTextWidth(S,Size),1.f));
   Label(S,X,Y,Size,Tint);
  };
  const bool GuideArmory=!F->Practice&&P->Wave==1&&P->Requests.Pending<0&&P->Requests.Paid==0;
  const bool WheelHint=P->QuickEnabled&&!F->Proof.Active;
  const auto SkillStep=Teach?FluxMentor::Route(*P,FMath::Clamp(F->Node/15,0,3),false):FluxMentor::Step{};
  const int PointsReady=Teach?(SkillStep.Available()?SkillStep.Balance:0):P->Points()+P->Points(15)+P->Points(30)+P->Points(45);
  const TCHAR* Topics[]={TEXT("Core"),TEXT("Asc"),TEXT("Picks"),TEXT("Arts")};
  const auto BookStep=Teach?FluxMentor::Inspect(*P,4,P->SpellSlot(0)):FluxMentor::Step{};
  const float GuideLeft=Rail.Scope?W-392.f:W-260.f;
  const float GuideWidth=Rail.Scope?198.f:230.f;
  const bool Short=Rail.Scope&&Rail.SideHold;
  if(Short){
   if(!F->Lighthouse.Tip(*this,*F,*Canvas,29.f)){
    HintBox(GuideLeft,28,GuideWidth,58,Dark);
    HintBox(GuideLeft,28,3,58,GuideArmory?Gold:Grey);
    HintText(GuideArmory?TEXT("MENU / Tab   Armory +"):TEXT("MENU / Tab   Armory"),GuideLeft+11,35,16,GuideArmory?Gold:White);
    HintText(FString::Printf(TEXT("UP / K   Skills %d    Book %d"),PointsReady,BookStep.Available()?BookStep.Balance:0),GuideLeft+11,59,15,Ice);
   }
  }else if(Prompts.Quiet){
   // Keep the panel inside its reserved rail. An alert or the compact
   // layout already owns the space below the first two rows.
   const bool BookReady=BookStep.Available();
   const bool Two=!Rail.Scope&&Rail.Tight&&PointsReady>0&&BookReady&&!Prompts.Air;
   const int Rows=Prompts.Air||Two?2:1+int(PointsReady>0)+int(BookReady);
   const float Left=Two?W-392:GuideLeft;
   HintBox(Left,28,Two?362:GuideWidth,10+24*Rows,Dark);
   HintBox(Left,28,3,10+24*Rows,GuideArmory?Gold:Grey);
   HintText(GuideArmory?TEXT("MENU / Tab   Armory +"):TEXT("MENU / Tab   Armory"),Left+14,35,16,GuideArmory?Gold:White);
   if(Prompts.Air)
    HintText(P->Spec==0?TEXT("A / Space    Sidejet"):P->Spec==1?TEXT("A / Space    Brake"):TEXT("A / Space    Lift"),Left+14,59,16,Ice);
   else{
    if(PointsReady>0)
     HintText(FString::Printf(TEXT("UP / K   %s +%d"),Teach?Topics[SkillStep.Board]:TEXT("Skills"),PointsReady),Left+14,59,15,Ice);
    if(BookReady)
     HintText(FString::Printf(TEXT("LT+UP / G   Book +%d"),BookStep.Balance),Left+(Two?174:14),PointsReady>0&&!Two?83:59,15,FLinearColor(.7f,.59f,1));
   }
  }else if(Rail.Tight&&Rail.Scope){
   HintBox(GuideLeft,28,GuideWidth,106,Dark);
   HintBox(GuideLeft,28,3,106,GuideArmory?Gold:Grey);
   HintText(GuideArmory?TEXT("MENU / Tab   Armory +"):TEXT("MENU / Tab   Armory"),GuideLeft+11,35,16,GuideArmory?Gold:White);
   HintText(PointsReady?FString::Printf(TEXT("UP / K   %s +%d"),Teach?Topics[SkillStep.Board]:TEXT("Skills"),PointsReady):FString(TEXT("UP / K   Skills")),GuideLeft+11,59,15,Ice);
  }else if(Rail.Tight){
   HintBox(W-392,28,362,58,Dark);
   HintBox(W-244,36,1,42,Grey);
   HintText(GuideArmory?TEXT("MENU/Tab Armory +"):TEXT("MENU/Tab Armory"),W-384,35,15,GuideArmory?Gold:White);
   HintText(PointsReady?FString::Printf(TEXT("UP / K  %s +%d"),Teach?Topics[SkillStep.Board]:TEXT("Skills"),PointsReady):
    FString(TEXT("UP / K  Skills")),W-384,59,15,Ice);
  }else{
   HintBox(GuideLeft,28,GuideWidth,Rail.Scope?156:164,Dark);
   HintText(GuideArmory?TEXT("MENU / Tab   Armory +"):TEXT("MENU / Tab    Armory"),GuideLeft+11,39,17,GuideArmory?Gold:White);
   if(F->AirStep.Hint())
    HintText(P->Spec==0?TEXT("A / Space    Sidejet"):P->Spec==1?TEXT("A / Space    Brake"):TEXT("A / Space    Lift"),GuideLeft+11,65,16,Ice);
   else HintText(TEXT("Y / Q    Switch gun"),GuideLeft+11,65,16,Grey);
   HintText(PointsReady?FString::Printf(TEXT("UP / K   Skills   %s +%d"),Teach?Topics[SkillStep.Board]:TEXT(""),PointsReady):
    FString(TEXT("UP / K   Skills")),GuideLeft+11,89,16,Ice);
   const bool LeftMelee=P->Edges.Layout==1;
   HintText(LeftMelee?(WheelHint?TEXT("LT+R3/J Crew   R3/V Wheel"):TEXT("R3/J Crew   LEFT/X Strike")):
    WheelHint?TEXT("LEFT/J  Crew   R3/V  Wheel"):P->Edges.Layout==2?TEXT("LEFT/J Crew    RB/X Strike"):TEXT("LEFT/J Crew    R3/X Strike"),GuideLeft+11,113,15,Grey);
  }
  const float RowTop=Rail.Scope?(Rail.Tight?82.f:132.f):Rail.Tight?35.f:137.f;
  if(!Short&&Prompts.Reference&&!F->Lighthouse.Tip(*this,*F,*Canvas,RowTop-5)){
   HintText(F->Proof.Active?FString(TEXT("RIGHT / M   Range desk")):F->Lifeline.Active()?FString(TEXT("RIGHT / M    Mission map")):F->Redoubt.Active()?FString(TEXT("RIGHT / M    Defense map")):F->Passage.Active()?FString(TEXT("RIGHT / M    Passage map")):F->Opera.Active()?FString(TEXT("RIGHT / M    Stage map")):F->Estuary.Active()?FString(TEXT("RIGHT / M    Ward map")):F->Lantern.Active()?FString(TEXT("RIGHT / M    Floor map")):F->Dungeon.Active()?FString(TEXT("RIGHT / M    Station map")):F->Summit.Pair.Active()?FString(TEXT("RIGHT / M    Team map")):F->Summit.Active()?FString(TEXT("RIGHT / M    Seal map")):Wildcoast::Find(GetWorld())&&!F->Practice?FString(TEXT("RIGHT / M    Well map")):Crossrail::Find(GetWorld())&&!F->Practice?FString(TEXT("RIGHT / M    Rail map")):Causeway::Find(GetWorld())&&!F->Practice?FString(TEXT("RIGHT / M    Bell map")):F->Roofline.Visible()?FString(TEXT("RIGHT / M    Gyre map")):F->Sluice.District>=0?FString(TEXT("RIGHT / M    Valve map")):F->Soundings.NavHint(*F),GuideLeft+12,RowTop,16,Grey);
   HintText(BookStep.Available()?FString::Printf(TEXT("LT+UP / G   Book   +%d"),BookStep.Balance):
     FString(TEXT("LT + UP / G    Spellbook")),GuideLeft+12,RowTop+24,16,FLinearColor(.7f,.59f,1));
  }
 }
 // The loot exclusion and the visible number must use the same anchor.
 auto DamagePoint=[&](const FFloatText& Hit){
  auto At=Project(Hit.Pos);
  At.Y-=58.f*U;
  if(At.Z>0&&F->Lifeline.Active())F->Lifeline.PlaceDamage(*this,*F,*Canvas,Hit,At);
  return At;
 };
 if(!F->Trails.IsEmpty()&&F->Aim<.18f){
  // Keep one line per impression, sorted with the most valuable in front.
  // The player has already received these. Never obscure the reticle, the
  // bottom combat controls or another receipt just to draw a fifth name.
  TArray<const FIntaglio::FReceipt*,TInlineAllocator<16>> Names;
  for(const auto& Ticket:F->Trails)
   if((Ticket.Shown||!FIntaglio::Enabled())&&Ticket.Life>0&&Ticket.Id>=0&&Ticket.Id<P->GunCount())Names.Add(&Ticket);
  Names.Sort([](const FIntaglio::FReceipt& A,const FIntaglio::FReceipt& B){
   return A.Tier==B.Tier?A.Serial>B.Serial:A.Tier>B.Tier;
  });
  // A damage number is time-critical. Keep loot below or above it, and
  // drop only the floating label if all four anchors are occupied.
  TArray<FVector2D,TInlineAllocator<24>> Digits;
  if(!Names.IsEmpty())for(const auto& Pop:F->Numbers){
   if(Pop.Life<.02f)continue;
   const FVector Point=DamagePoint(Pop);
   if(Point.Z>0)Digits.Add(FVector2D(Point.X/U,Point.Y/U));
  }
  const bool GuardCard=F->BossPact.Prompt(*F);
  TArray<FVector2D,TInlineAllocator<4>> Placed;
  const bool HuntReceipt=F->Age<F->Brands.NoticeUntil&&!F->Brands.Notice.IsEmpty();
  const float CenterFloor=HuntReceipt?232.f:(F->ToastTime>0||F->HasBoss||F->BossReportTime>0||F->SaveFail)?193.f:122.f;
  for(const auto* Name:Names){
   const auto& T=*Name;
   const FVector Q=Project(T.Location);
   if(Q.Z<=0||Q.X/U<16||Q.X/U>W-16||Q.Y/U<95||Q.Y/U>H-112)continue;
   const float X=FMath::Clamp(float(Q.X/U),129.f,W-129.f);
   for(float Offset:{-72.f,-99.f,77.f,104.f}){
    const float Y=float(Q.Y/U)+Offset;
    if(Y<122||Y>H-182||(FMath::Abs(X-C)<389&&Y<CenterFloor)||
       (FMath::Abs(X-C)<166&&FMath::Abs(Y+11-M)<52)||
       (Y<251&&X<420)||(Rail.Scope?(X+110>W-396&&Y<Rail.Bottom+4):(Y<251&&X>W-388)))continue;
    if(GuardCard&&FMath::Abs(X-C)<350&&Y>M+19&&Y<M+169)continue;
    bool Busy=false;
    for(const auto& Pos:Digits)
     if(FMath::Abs(X-Pos.X)<174.&&Y<Pos.Y+42.&&Y+27.>Pos.Y){Busy=true;break;}
    if(Busy)continue;
    for(const auto& Area:Placed)
     if(FMath::Abs(X-Area.X)<228.&&FMath::Abs(Y-Area.Y)<25.){Busy=true;break;}
    if(Busy)continue;
    const float Alpha=FMath::Clamp(FMath::Min(T.Span-T.Life,T.Life)*7.f,0.f,1.f);
    FLinearColor Tint=T.Tint;Tint.A=Alpha;
    const FString Title(P->Gun(T.Id).Name);
    const float Span=FMath::Clamp(Title.Len()*9.f+26.f,97.f,219.f);
    Box(X-Span*.5f,Y,Span,22,FLinearColor(.002f,.009f,.018f,.85f*Alpha));
    Box(X-Span*.5f,Y,3,22,Tint);
    Label(Title,X,Y+2,Title.Len()>23?13.f:16.f,Tint,true);
    Placed.Add({X,Y});
    break;
   }
   if(Placed.Num()>=FIntaglio::Pool)break;
  }
 }
 for(const auto& N:F->Numbers){
  const FVector Q=DamagePoint(N);
  if(Q.Z<=0)continue;
  const float Alpha=FMath::Clamp(N.Life*5.f,0.f,1.f);
  if(Rail.Scope&&Q.X/U+63>W-396&&Q.Y/U<Rail.Bottom+4)continue;
  const float Size=(N.Crit?25.f:20.f)+4*FMath::Max(0.f,(N.Life-.54f)/.11f);
  const FString Number=N.Amount>=1000000.f?FString::Printf(TEXT("%.2fM"),N.Amount*.000001f):
    N.Amount>=10000.f?FString::Printf(TEXT("%.1fk"),N.Amount*.001f):Num(FMath::RoundToInt(N.Amount));
  FLinearColor Ink=N.Crit?Gold:White;Ink.A=Alpha;
  Label(Number,Q.X/U+1.6f,Q.Y/U+1.9f,Size,FLinearColor(.001f,.009f,.02f,Alpha*.96f),true);
  Label(Number,Q.X/U,Q.Y/U,Size,Ink,true);
 }
 bool ClimbPrompt=false,ThreatShown=false;
 auto ShowClimb=[&](){
 // Point to a route only when the first jump is visible. Once feet land
 // on a step, leave both the sight picture and the threat strip clear.
 if(F->Ready&&!F->Menu&&!F->Dead&&!F->Clear&&F->Wait<=0&&F->Aim<.3f&&!F->Practice&&!F->Proof.Active){
  const auto& Trail=F->SkySteps;
  if(Trail.Held>0&&!Trail.Notice.IsEmpty()){
   const float Y=M+109.f;
   Box(C-174,Y,348,28,Dark);
   Label(Trail.Notice,C,Y+5,15,Trail.Tint,true);
  }else if(Trail.Routes.IsValidIndex(Trail.Active)){
   const auto& Route=Trail.Routes[Trail.Active];
   const auto Hue=Skystep::FTrail::Color(Route.Prize);
   const float Y=M+109.f;
   const bool Swift=Trail.Time<=Route.Par();
   Box(C-142,Y,284,43,Dark);
   Label(FString::Printf(TEXT("STEP %d / %d    %s"),Trail.Next,Route.Steps,Skystep::FTrail::Title(Route.Prize)),C,Y+3,15,Hue,true);
   for(int32 K=0;K<Route.Steps;++K)Box(C-129+K*37,Y+30,31,5,K<Trail.Next?Hue:FLinearColor(.13f,.2f,.23f));
   if(Swift)Label(FString::Printf(TEXT("+5   %.1fs"),Route.Par()-Trail.Time),C+88,Y+23,14,Gold,true);
   else Label(TEXT("KEEP GOING"),C+86,Y+23,13,White,true);
  }else if(Trail.Routes.IsValidIndex(Trail.Focus)&&F->Hurt<=.001f){
   const auto& Route=Trail.Routes[Trail.Focus];
   const auto Marker=Project(Route.At(0)+FVector(0,0,132));
   const float X=float(Marker.X/U);
   float Y=float(Marker.Y/U)-47;
   if(FMath::Abs(X-C)<155&&FMath::Abs(Y-M)<94)Y=M-100;
   if(Marker.Z>0&&X>136&&X<W-136&&Y>203&&Y<H-212){
    ClimbPrompt=true;
    const auto Hue=Skystep::FTrail::Color(Route.Prize);
    Box(X-120,Y,240,42,Dark);
    Box(X-120,Y,3,42,Hue);
    Label(FString::Printf(TEXT("%d STEPS   /   %s"),Route.Steps,Skystep::FTrail::Title(Route.Prize)),X,Y+3,16,Hue,true);
    Label(TEXT("A  /  SPACE     Jump each arrow"),X,Y+23,13,White,true);
   }
  }
 }
 };
 // Display the first reachable edge. A second wave can start before the
 // first jump lands. Keep the nearby blast alert on screen beside it.
 if(!F->Zones.IsEmpty()&&!F->Clear&&!F->Dead&&F->Ready){
  const FVector Here=F->GetActorLocation();
  float Ring=-1.f;
  const auto Alert=FluxContact::BlastCue(*F,Here);
  const float Blast=Alert.Life;
  const FVector Gap=Alert.Step;
  for(const auto& Z:F->Zones){
   if(!Z.Wave)continue;
   if(Z.Spent||F->Wait>0)continue;
   const float Lead=FluxTactics::QuakeLead(Z.Life,FVector::Dist2D(Here,Z.Pos));
   if(Lead>=0&&(Ring<0||Lead<Ring)&&FluxContact::GroundPath(F,Z.Pos,Here))Ring=Lead;
  }
  const bool Danger=Blast>=0;
  ThreatShown=Danger||Ring>=0;
  // Preserve the reticle at all times. Only the small zoom readout
  // yields its space to a simultaneous blast and quake countdown.
  OpticFrame.HideReadout=Danger&&Ring>=0;
  if(Danger){
   const float X=C+(Ring>=0?155.f:0.f);
   const bool Roll=F->DashCD<=0&&F->Evade<=0&&Blast<=.29f;
   Box(X-127,M+102,254,34,Dark);
   const FVector LocalGap=FRotator(0,F->GetControlRotation().Yaw,0).UnrotateVector(Gap);
   const TCHAR* Direction=FMath::Abs(LocalGap.Y)>=FMath::Abs(LocalGap.X)?
    (LocalGap.Y>0?TEXT("GAP   /   RIGHT"):TEXT("GAP   /   LEFT")):
    (LocalGap.X>0?TEXT("GAP   /   AHEAD"):TEXT("GAP   /   BEHIND"));
   const TCHAR* Cue=Roll?TEXT("EVADE   /   B or CTRL"):!Gap.IsNearlyZero()?Direction:
    F->Aim>.5f?TEXT("DROP AIM   /   MOVE"):TEXT("MOVE OUT");
   Label(Cue,X-27,M+107,16,Red,true);
   Label(FString::Printf(TEXT("%.1fs"),FMath::CeilToInt(Blast*10.f)*.1f),X+94,M+107,16,White,true);
   Bar(X-127,M+131,254,1.f-Blast,Red);
  }
  if(Ring>=0){
   const float X=C-(Danger?130.f:0.f);
   const bool Now=Ring<=FluxTactics::QuakeJump;
   const bool Air=F->GetCharacterMovement()->IsFalling()||Here.Z-Highline::Floor(F->Nav.Spans,Here)>=139;
   const bool Falling=Air&&F->GetVelocity().Z<-200.f;
   const bool Roll=Falling&&Ring<=.24f&&F->DashCD<=0&&F->Evade<=0;
   const FLinearColor Tint=Now?Gold:Ice;
   const TCHAR* Cue=!Now?TEXT("QUAKE   /   GET READY"):
     !Air?TEXT("JUMP   /   A or SPACE"):Roll?TEXT("EVADE   /   B or CTRL"):TEXT("QUAKE   /   IN AIR");
   Box(X-152,M+102,304,34,Dark);
   Label(Cue,X-29,M+107,16,Tint,true);
   Label(FString::Printf(TEXT("%.1fs"),FMath::CeilToInt(Ring*10.f)*.1f),X+113,M+107,16,White,true);
   Bar(X-152,M+131,304,1.f-Ring/FluxTactics::QuakeNotice,Tint);
   Box(X-152+304*(1.f-FluxTactics::QuakeJump/FluxTactics::QuakeNotice),M+129,2,9,White);
  }
 }
 // The projectile, ground wave and navigation warnings share a strip.
 // A live threat takes precedence. A harmless distant zone leaves it free.
 if(!ThreatShown)ShowClimb();
 if(F->Practice&&!F->Proof.Active){Box(30,122,266,29,Dark);Label(TEXT("GAUNTLET    /    PRACTICE"),48,128,16,Ice);}
 if(F->Anomaly){Box(30,CompactHud?96.f:122.f,266,29,Dark);Label(FluxRun::Event(F->Anomaly),48,CompactHud?102.f:128.f,16,Ice);}
 if(F->Lifeline.Active())F->Lifeline.Draw(*this,*F,*Canvas);
 else F->Rescue.Draw(*this,*F,*Canvas);
 F->Skiff.Draw(*this,*F,*Canvas);
 F->Spillway.Draw(*this,*F,*Canvas);
 if(F->Vigil.Active)F->Vigil.Hud(*this,*F,*Canvas);
 else if(F->Redoubt.Active())F->Redoubt.Guide(*this,*F,*Canvas);
 else if(F->Passage.Active())F->Passage.Guide(*this,*F,*Canvas);
 else if(F->Opera.Active())F->Opera.Guide(*this,*F,*Canvas);
 else if(F->Estuary.Active())F->Estuary.Guide(*this,*F,*Canvas);
 else if(F->Lantern.Active())F->Lantern.Guide(*this,*F,*Canvas);
 else if(F->Dungeon.Active())F->Dungeon.Guide(*this,*F,*Canvas);
 else if(F->Summit.Pair.Active())F->Summit.Pair.Hud(*this,*F,*Canvas);
 else if(F->Summit.Active()){
  const float Y=CompactHud?98.f:125.f;
  Box(30,Y,266,52,Dark);
  Label(P->Gun(F->Summit.Order.Weapon).Name,48,Y+6,16,White);
  Label(F->Summit.Promise(),48,Y+28,15,Gold);
 }else if(!F->Practice&&!F->Aviary.Active()&&!F->Lifeline.Active()){
  const bool Done=P->BountyWave==P->Wave;
  float Y=(F->Anomaly?159:125)-(CompactHud?27:0);
  Box(30,Y,266,52,Dark);
  Label(Done?(F->Trek.Mode(*F)?TEXT("BOUNTY COMPLETE"):TEXT("CONTRACT COMPLETE")):Enamel::Objective(F->Contract),48,Y+6,16,Done?Ice:White);
  Label(Done?(F->ContractFlash>0?TEXT("+35 ALLOY   /   HASTE"):TEXT("+35 ALLOY")):FString::Printf(TEXT("%d / %d    +35 ALLOY   /   OPTIONAL"),F->Counted,Enamel::Goal(F->Contract)),48,Y+28,14,Gold);
 }
 if(F->Bind>0||F->Turbo>0)Box(C-136,H-171,272,26,Dark);
 const bool RitesUser=P->Hero==Crew::Suri||P->Hero==Crew::Kest;
 const bool CharmUser=RitesUser||P->Hero==Crew::Rill||P->Hero==Crew::Orris;
 if(RitesUser)F->PilotRites.Draw(*this,*F,*Canvas);
 else if(CharmUser)F->Firefly.Draw(*this,*F,*Canvas);
 if(!CharmUser&&(F->PowerTime>0||F->Mobility.Launch))Box(30,H-222,310,27,Dark);
 if(F->Shield>0)Box(30,H-151,310,31,Dark);
 if(F->Relay>0)Box(W-342,H-151,312,31,Dark);
 if(F->Bind>0)Label(TEXT("BOUND   /   EVADE TO BREAK"),C,H-170,18,Red,true);
 else if(F->Turbo>0)Label(FString::Printf(TEXT("HASTE   %.1fs"),F->Turbo),C,H-170,17,Ice,true);
 if(!CharmUser&&(F->PowerTime>0||F->Mobility.Launch)){
  const FString Info=F->OperatorArt.Active()?F->OperatorArt.Status():F->Furnace.Active()?F->Furnace.Status():F->Sol.Active()?F->Sol.Status():F->After.Active()?F->After.Status():F->Constellation.Active()?F->Constellation.Status():F->Mobility.Status(*F);
  if(Info.IsEmpty())Label(FString::Printf(TEXT("%s   %.1fs"),Crew::Power(P->Hero),F->PowerTime),46,H-218,17,Gold);
  else Label(Info,44,H-218,15,F->Mobility.Deployed()&&!F->Mobility.Linked?Gold:Ice);
 }
 if(F->Relay>0)Label(FString::Printf(TEXT("+35%% POWER   %.1fs"),F->Relay),W-310,H-147,20,Gold);
 int32 StrikeMachine=INDEX_NONE;
 if(!F->Opening.Pressure.Machines.IsEmpty()&&F->Opening.Pressure.Machines.ContainsByPredicate(
     [&](const auto& Object){return !Object.Broken&&FVector::DistSquared2D(Object.Source,F->GetActorLocation())<515.*515.;})){
  const auto Swing=P->Edges.Stats(P->Edges.Worn(),P->Level);
  StrikeMachine=F->Opening.Pressure.BladeTarget(*F,F->GetPawnViewLocation(),F->GetControlRotation().Vector(),
     Swing.Reach,FMath::Cos(FMath::DegreesToRadians(Swing.Degrees)));
 }
 for(const auto& S:F->Supplies){
  if(S.Type==3&&F->HP>=P->MaxHP())continue;
  FVector D=S.Pos-F->GetPawnViewLocation();
  const bool CloseStrike=F->Supplies.IsValidIndex(StrikeMachine)&&F->Supplies[StrikeMachine].Actor==S.Actor;
  FVector Q=Project(S.Pos+FVector(0,0,CloseStrike?S.Height():S.Height()*2+24));
  if(Q.Z<=0 || D.Size()>(S.Type==4?2300:1300))continue;
  if(Rail.Scope&&S.Type>=3&&Q.X/U+(S.Type==4?52:16)>W-396&&Q.Y/U-23<Rail.Bottom+4)continue;
  bool Target=FMath::Abs(Q.X/U-C)<70 && FMath::Abs(Q.Y/U-M)<160;
  if(Target||CloseStrike||S.Type>=3){
   const TCHAR* Names[]={TEXT("FUEL"),TEXT("CRYO"),TEXT("OVERCHARGE"),TEXT("+"),TEXT("GEAR")};
   if(S.Type==4){
    Box(Q.X/U-52,Q.Y/U-23,104,27,Dark);
    Label(FString::Printf(TEXT("GEAR   %dm"),FMath::RoundToInt32(D.Size()/100)),Q.X/U,Q.Y/U-18,16,FLinearColor(.92f,.58f,1),true);
   }else if(const auto* Machine=F->Opening.Pressure.Caption(S.Actor)){
    if(!GetWorld()->LineTraceTestByChannel(F->GetPawnViewLocation(),S.Pos+FVector(0,0,S.Height()),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F))){
     // Keep the enemy behind a machine visible when lining up a shove.
     const float Side=Q.X/U<C?-1.f:1.f;
     const float TextX=Q.X/U+Side*173.f;
     const float TextY=FMath::Clamp(float(Q.Y/U-17),M-89.f,M+69.f);
     Box(TextX-108,TextY-4,216,26,Dark);Label(Machine,TextX,TextY,15,White,true);
     Box(TextX-Side*108.f-2.f,TextY-4,4,26,Gold);
     if(CloseStrike){
      const TCHAR* Key=P->QuickEnabled&&P->Edges.Layout==0?TEXT("LT + R3"):EdgeText::Layout(P->Edges.Layout);
      Box(TextX-108,TextY+22,216,22,Dark);
      Label(FString::Printf(TEXT("%s / X   Strike"),Key),TextX,TextY+23,14,Ice,true);
     }
    }
   }else Label(Names[S.Type],Q.X/U,Q.Y/U-18,S.Type==3?25:16,S.Type==3?FLinearColor(.2f,1,.46f):Ice,true);
  }
 }
 const bool SlimPower=Prompts.Quiet&&F->HeroCD<=0&&F->PowerTime<=0;
 Box(30,H-192,310,SlimPower?31:38,Dark);
 if(SlimPower)Box(30,H-192,3,31,Crew::Color(P->Hero));
 Label(SlimPower?FString(Crew::Power(P->Hero)):FString(Crew::Name(P->Hero))+TEXT("   /   ")+Crew::Power(P->Hero),
  44,H-(SlimPower?187:183),17,Crew::Color(P->Hero));
 Label(F->HeroCD>0?FString::Printf(TEXT("%.1fs"),F->HeroCD):TEXT("DOWN / Z"),246,H-(SlimPower?187:183),16,White);
 if(F->Shield>0) Label(TEXT("SHIELD   +")+Num(FMath::CeilToInt(F->Shield)),46,H-145,18,Ice);
 F->Pets.Draw(*this,*F,*Canvas);
 F->Calling.Draw(*this,*F,*Canvas);
 F->Arts.Draw(*this,*F,*Canvas);
 const bool CenterNotice=F->HasBoss||F->SaveFail||F->ToastTime>0||F->BossReportTime>0||
  (F->Age<F->Soundings.ShowUntil&&!F->Soundings.Receipt.IsEmpty());
 const bool SideAlert=FluxTides(GetWorld())||FluxTraffic(GetWorld())||FluxWinter(GetWorld())||FluxRailhead(GetWorld());
 auto TagY=[&](float X,float Y,float Radius,float Height,float Limit=56.f){
  return CampaignHud::Tag(Rail,W,H,X,Y,Radius,Height,CenterNotice,SideAlert,Limit);
 };
 bool ExpandedBoss=F->Aviary.Active();
 if(F->Pursuers.Warning()){
  Box(C-222,30,444,39,Dark);
  Label(FString(Thunder::Name(F->Pursuers.Kind))+(F->Pursuers.Convergence?TEXT("   /   CONVERGENCE"):F->Pursuers.Stormfront?TEXT("    /    STORMFRONT"):TEXT("    /    INBOUND")),C,38,18,Gold,true);
 }
 FVector Eye=F->GetPawnViewLocation();
 float RearProgress=-1,RearBearing=0;
 // One readable combat callout. A live tell gets priority over an idle
 // creature in the sights. Never label a contact behind a wall.
 const FHostile* Spotlight=nullptr;
 double Salience=0.;
 const auto FocusDir=F->GetControlRotation().Vector();
 for(const auto& Unit:F->Bots){
  if(!Unit.Maneuver.Custom()||Unit.HP<=0)continue;
  const auto Center=FluxLife::Lens(Unit);
  const auto Offset=Center-Eye;
  if(Offset.SizeSquared()>2770.*2770.)continue;
  const double Alignment=Offset.GetSafeNormal()|FocusDir;
  if(Alignment<.55)continue;
  const bool Alarm=Unit.Wind>0||Unit.Maneuver.Busy();
  const bool Shift=FluxLife::Deploying(Unit);
  if(!Alarm&&!Shift&&(Alignment<.975||CompactHud))continue;
  const double Priority=Alignment+(Alarm?3.:Shift?1.:0.);
  if(Priority<=Salience||F->GetWorld()->LineTraceTestByChannel(Eye,Center,ECC_Visibility,FCollisionQueryParams(NAME_None,false,F)))continue;
  Spotlight=&Unit;Salience=Priority;
 }
 for(auto& B:F->Bots){
  FVector D=B.Pos-Eye;
  float Angle=FMath::DegreesToRadians(D.Rotation().Yaw-F->GetControlRotation().Yaw);
  const float Arrival=B.Maneuver.Rear&&B.Maneuver.Grace>0&&FMath::Cos(Angle)<0?
   FMath::Clamp(1.f-B.Maneuver.Grace/FMath::Max(.1f,B.Maneuver.Approach),0.f,1.f):-1.f;
  const float Rear=B.RearTell?Blindside::Progress(true,FMath::Cos(Angle),B.Wind,B.WindMax,B.Stun):Arrival;
  if(Rear>=0&&RearProgress<0){RearProgress=Rear;RearBearing=Angle;}
  else if(!Rail.Scope)Box(C+FMath::Sin(Angle)*88-3,M-FMath::Cos(Angle)*88-3,6,6,B.Type==2?Gold:Red);
  if(B.Pursuit.Kind){
   ExpandedBoss=true;
   const auto& Hunt=B.Pursuit;
   const auto Accent=Hunt.Kind==Thunder::Furnaceback?Gold:Ice;
   Box(C-241,30,482,98,Dark);
   Label(FString(Thunder::Name(Hunt.Kind))+(Hunt.Convergence?TEXT("   /   CONVERGENCE"):Hunt.Stormfront?TEXT("    /    STORMFRONT"):Hunt.Enraged?TEXT("    /    ENRAGED"):TEXT("    /    HUNT")),C,40,Hunt.Stormfront?18:20,Accent,true);
   Bar(C-220,76,440,B.HP/B.Max,Red);
   if(Hunt.Relay>0)Bar(C-220,90,440,FMath::Min(1.f,Hunt.Relay/Thunder::EyeTime),Hunt.Grounded?Ice:Gold);
   else Bar(C-220,90,440,Hunt.Broken>0?Hunt.Broken:Hunt.Tell,Hunt.Broken>0?Ice:Gold);
   Label(Thunder::Prompt(B),C,101,15,White,true);
  }else if(B.Giant&&!F->Pursuers.Active()&&!F->Bots.ContainsByPredicate([](const FHostile& Other){return Other.Boss();})){
   ExpandedBoss=true;
   const auto& Fight=B.Giant->Drive;
   const auto Accent=Fight.Exposed>0?Ice:Gold;
   Box(C-241,30,482,94,Dark);
   Label(FString::Printf(TEXT("%s   /   STAGE %d"),ConvoyGiants::Name(Fight.Kind),Fight.Phase+1),C,34,19,Accent,true);
   Bar(C-220,62,440,B.HP/B.Max,Red);
   Box(C-71,61,3,11,Dark);Box(C+74,61,3,11,Dark);
   if(B.Giant->Davit&&Fight.Live)Bar(C-220,75,440,WakeEngines::Indicator(B),Accent);
   else if(Fight.Live||Fight.Exposed>0)Bar(C-220,75,440,Fight.Live?1.f-B.Wind/B.WindMax:Fight.Exposed/ConvoyGiants::Open(Fight.Kind),Accent);
   if(Fight.Live&&Fight.Kind==ConvoyGiants::EKind::Marshal&&B.Giant->Survey.Floor()&&B.WindMax>0){
    const auto& Survey=B.Giant->Survey;
    const float Lock=C-220+440*GlassMarshal::Second(Survey.Phase)/B.WindMax;
    Box(Lock-2,72,4,11,Survey.Folded?Ice:White);
   }
   Label(ConvoyGiants::Prompt(B),C,88,16,White,true);
  }else if(B.Boss()&&!B.Moon.Active){
   // Keep a constant, shaded instruction lane through the whole duel.
   // Some Warden variants use a host without an extra native attack bar.
   const bool HostCall=B.Island||(B.Type>=24&&B.Type<=26)||B.Type==DriftOrrery::Type||
       B.Chimes||B.Bloom||B.Mael||B.Beacon||B.CrownFight;
   ExpandedBoss=HostCall||B.Diadem.IsValid();
   Box(C-241,30,482,ExpandedBoss?98:66,Dark);
   if(B.CrownFight)Label(FString::Printf(TEXT("%s   /   PHASE %d"),B.CrownFight->Passage?(B.Type==33?TEXT("RIDGEHOOK"):B.Type==34?TEXT("THE GNOMON"):TEXT("RAINCUT")):B.CrownFight->Cantor?TEXT("CHOIRMOTHER"):B.CrownFight->Estuary?(B.Type==33?TEXT("TILLER"):B.Type==34?TEXT("NECTARION"):TEXT("THUNDERSILK")):B.CrownFight->Keeper?TEXT("PALINOR, THE BELL KEEPER"):*Highcourt::Name(B),B.CrownPhase+1),C,40,B.CrownFight->Keeper?17:21,Gold,true);
   else if(F->BossPact.Guard.Remaining(F->Age)>0&&F->BossPact.Target.Get()==B.Actor){
    const auto& Shell=F->BossPact.Guard;
    const int Count=Shell.Remaining(F->Age);
    Label(Highcourt::Name(B)+(B.HP<B.Max*.5f?TEXT("   /   ENRAGED"):TEXT("   /   WARDEN")),C-68,40,18,Gold,true);
    Box(C+76,37,144,31,FLinearColor(.035f,.145f,.20f));
    Label(FString::Printf(TEXT("%d %s   /   %.1fs"),Count,Count==1?TEXT("SIGIL"):TEXT("SIGILS"),Shell.Next(F->Age)),C+148,42,15,Ice,true);
   }
   else if(B.Island)Label(F->IsleRun.Boss().ToUpper()+TEXT("   /   BRASS ISLES"),C,40,21,Gold,true);
   else Label(Highcourt::Name(B)+(B.HP<B.Max*.5f?TEXT("   /   ENRAGED"):(F->HasBoss?TEXT("   /   WARDEN"):TEXT("   /   BOSS"))),C,40,21,Gold,true);
   Bar(C-220,76,440,B.HP/B.Max,Red);
   if(Highcourt::Exclusive(B)){
    const auto& Mark=B.Diadem->Run;
    const auto Hue=Mark.Open()?Ice:Gold;
    Bar(C-220,90,440,Highcourt::Meter(B),Hue);
    const auto ReplyLine=Highcourt::Coach(B,*F);
    const float Size=FMath::Min(16.f,440.f*16.f/FMath::Max(1.f,FluxTextWidth(ReplyLine,16)));
    Label(ReplyLine,C,101,Size,Hue,true);
   }else if(B.Diadem&&!HostCall){
    const auto Hint=FString(TEXT("NEXT COUNTER   /   "))+Highcourt::Counter(B.Diadem->Run.Id);
    Label(Hint,C,93,16,White,true);
   }else{
    if(B.Island){
     Bar(C-220,90,440,B.Wind>0?1.f-B.Wind/B.WindMax:FMath::Clamp(B.Exposure/2.42f,0.f,1.f),B.Exposure>0?Ice:Gold);
     Label(F->IsleRun.Status(B),C,101,16,White,true);
    }else if(B.Mael){
     const auto& Current=B.Surge;
     const float Progress=Current.Open>0?Current.Open/Maelstrom::Expose:
         Current.Travel>0?Current.Travel/Maelstrom::Stroke:Current.Charge;
     Bar(C-220,90,440,Progress,Current.Open>0?Ice:Gold);
     Label(Maelstrom::Hint(B),C,101,15,White,true);
    }else if(B.Beacon){
     const bool Lit=TitanBeam::Active(B);
     const float Burn=B.Beacon->Burn;
     const float TimeLeft=B.Exposure>0?B.Exposure/TitanBeam::Open:Burn>0?Burn/TitanBeam::Sweep:B.Wind>0?1.f-B.Wind/B.WindMax:0.f;
     Bar(C-220,86,440,FMath::Clamp(TimeLeft,0.f,1.f),B.Exposure>0?Ice:Burn>0?Red:Lit?Gold:Grey);
     if(B.Beacon->Lesson)Label(TEXT("DRILL"),C-183,47,13,Ice,true);
     Label(TitanBeam::Hint(B),C,101,16,White,true);
    }
    if(B.CrownFight){
     const auto& S=B.CrownFight->Beat;
     const float Meter=B.CrownOpen>0?1.f-S.U():B.CrownLit||S.Danger()?S.U():0.f;
     Bar(C-220,88,440,Meter,B.CrownOpen>0?Ice:B.CrownLit?Gold:Red);
     for(int I=0;I<2;++I){
      const int Flag=1<<I;
      const float X=C+(I?188.f:-207.f);
      Box(X,44,20,20,Grey);
      if(B.CrownBroken&Flag)Box(X+3,53,14,3,Ice);
      else if(B.CrownLit&Flag)Box(X+2,46,16,16,Gold);
      else Box(X+5,49,10,10,B.CrownOpen>0?Ice:Dark);
     }
     Label(SummitCombat::Hint(B),C,101,15,White,true);
    }
    if(B.Bloom){
     const auto& Marks=B.Bloom->Buds;
     const float Ratio=B.Exposure>0?B.Exposure/Rootwake::Open:B.Wind>0?1.f-B.Wind/B.WindMax:0.f;
     const bool Live=Rootwake::Active(B);
     Bar(C-220,86,440,FMath::Clamp(Ratio,0.f,1.f),B.Exposure>0?Ice:Live?Gold:Grey);
     for(int I=0;I<2;++I){
      const bool Broken=B.Exposure>0||(Live&&I>=Marks.Remaining());
      Box(C-217+I*21,50,16,8,Broken?Ice:Live?Gold:Grey);
      if(Broken)Box(C-213+I*21,53,8,2,Dark);
     }
     Label(Rootwake::Hint(B),C,101,16,White,true);
    }
    if(B.Chimes){
     const bool Counter=Carillon::Active(B);
     const float Ratio=B.Exposure>0?B.Exposure/Carillon::Expose:B.Wind>0?1.f-B.Wind/B.WindMax:0.f;
     Bar(C-220,86,440,FMath::Clamp(Ratio,0.f,1.f),B.Exposure>0?Ice:Counter?Gold:Grey);
     for(int I=0;I<3;++I){
      const bool Played=(B.Chimes->Phrase.Mask&(1<<I))!=0;
      const bool Current=Counter&&B.Chimes->Phrase.Selected==I;
      Box(C-218+I*18,52,13,5,Played||B.Exposure>0?Ice:Current?Gold:Grey);
     }
     Label(Carillon::Hint(B),C,101,16,White,true);
    }
    if(B.Type==DriftOrrery::Type){
     const bool Glint=FMeridian::Glint(B);
     const bool Beam=F->Meridian.Sweeping(B);
     const float Fraction=B.Exposure>0?B.Exposure/2.37f:Beam?F->Meridian.Remaining/FMeridian::SweepTime:B.Wind>0?1.f-B.Wind/B.WindMax:0.f;
     Bar(C-220,86,440,FMath::Clamp(Fraction,0.f,1.f),Glint||B.Exposure>0?Ice:Gold);
     {
      const TCHAR* Tag=B.Exposure>0?TEXT("DIAL BROKEN    /    +38% GUN DAMAGE"):
       Glint?TEXT("FLASH    /    SHOOT THE EYE NOW"):Beam?TEXT("HORIZON    /    JUMP THE BEAM"):
       B.Wind<=0?TEXT("HIT THE EYE WHEN IT FLASHES"):
       B.Pattern%3==0?TEXT("CROSSFIRE    /    STRAFE WIDE"):
       B.Pattern%3==1?TEXT("LOW SWEEP    /    READY TO JUMP"):TEXT("ORBIT    /    FIND THE GAP");
      Label(Tag,C,101,18,White,true);
     }
    }
    if(B.Type==25||B.Type==26){
     const bool Open=B.Exposure>0||B.Stun>0;
     const float Ratio=Open?FMath::Max(B.Exposure/2.45f,B.Stun/2.45f):B.Wind>0?1.f-B.Wind/B.WindMax:0.f;
     Bar(C-220,86,440,FMath::Clamp(Ratio,0.f,1.f),Open?Ice:Gold);
     {
      const TCHAR* Hint=B.Type==25?(Open?TEXT("SHELL OPEN    /    +40% GUN DAMAGE"):B.Wind>0&&B.Pattern%3==0?TEXT("RAM    /    STEP OFF THE LANE"):TEXT("SHELL    /    STUN OR BAIT A RAM")):
       (Open?TEXT("GROUNDED    /    +30% GUN DAMAGE"):B.Wind>0?(B.Discharges?TEXT("ONE MORE CRIT TO INTERRUPT"):TEXT("TWO CRITS TO INTERRUPT")):TEXT("BREAK THE CHARGE WITH CRITICAL HITS"));
      Label(Hint,C,101,18,White,true);
     }
    }
    if(B.Type==24){
     Bar(C-220,86,440,B.Armor>0?B.Armor:B.Exposure/5.f,B.Armor>0?Ice:Gold);
     Label(B.Armor>0?TEXT("CRITICAL HITS BREAK ARMOR"):TEXT("EXPOSED     +35%"),C,101,16,White,true);
    }
   }
  }
  const bool WaterCue=B.WaterReply&&B.WaterLock>F->Age+1.3f;
  const bool TacticCue=B.Ambush&&B.Wind>0&&B.Stun<=0&&(D|F->GetControlRotation().Vector())>0&&
   !F->GetWorld()->LineTraceTestByChannel(Eye,B.At(115),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F));
  const bool ExpandedCue=B.Maneuver.Standard||TacticCue;
  bool DrewTacticCaption=false;
  const bool Condition=ExpandedCue||B.Variant||B.Marked>0||B.Burn>0||B.SoakedUntil>F->Age||
                       WaterCue||B.Guard>0||B.Maneuver.ShelteredUntil>F->Age;
  if(Condition&&D.Size()<2700&&(D|F->GetControlRotation().Vector())>0){
   auto Q=Project(B.At(B.Maneuver.Standard?257.f:B.Maneuver.Custom()?FluxLife::RoomHeight(B)+14.f:237.f));
   const TCHAR* VariantNames[]={TEXT(""),TEXT("SWIFT"),TEXT("FRENZY"),TEXT("PLATED")};
   const float CaptionX=float(Q.X)/U,CaptionY=float(Q.Y)/U-21;
   const auto TagAt=ExpandedCue?
    CampaignHud::FAnchor{CaptionX,CampaignHud::Tag(Rail,W,H,CaptionX,CaptionY,65,24,CenterNotice,SideAlert)}:
    CampaignHud::Status(Rail,W,H,CaptionX,CaptionY,CenterNotice,SideAlert);
   const float TagTop=TagAt.Y;
   if(Q.Z>0&&TagTop>=0){
    // A one-line dark backing stays inside the same reserved area. Sea
    // foam and overcast skies otherwise erase the small cyan captions.
    auto Caption=[&](const TCHAR* Word,FLinearColor Color){
     const FString Text(Word);
     if(Text.IsEmpty())return;
     const float Width=FluxTextWidth(Text,14.f);
     const float Room=ExpandedCue?124.f:68.f;
     const float Size=14.f*FMath::Min(1.f,Room/FMath::Max(1.f,Width));
     const float Span=FMath::Min(Width,Room)+6.f;
     Box(TagAt.X-Span*.5f,TagTop,Span,16,FLinearColor(.002f,.008f,.016f,.96f));
     Label(Text,TagAt.X,TagTop+(16.f-Size)*.5f,Size,Color,true);
    };
    if(TacticCue){
     DrewTacticCaption=true;
     const auto Tint=B.Type==17?Ice:Gold;
     Box(TagAt.X-65,TagTop-2,130,24,Dark);
     Caption(BreakshoreSignals::Hint(B),Tint);
     Box(TagAt.X-63,TagTop+17,126*FMath::Clamp(B.Wind/B.WindMax,0.f,1.f),3,Tint);
    }else if(B.Maneuver.Standard){
     const bool Hot=FluxStandards::Charging(B);
     const auto Tint=FluxStandards::Light(B.Maneuver.Standard->Role);
     if(Hot){
      const auto& Banner=*B.Maneuver.Standard;
      const float Remaining=FMath::Clamp(Banner.Wind/FluxStandards::Warning(Banner.Role),0.f,1.f);
      Box(TagAt.X-65,TagTop-2,130,24,Dark);
      Box(TagAt.X-63,TagTop+17,126*Remaining,3,Tint);
     }
     if(Hot)Label(FluxStandards::Name(B),TagAt.X,TagTop,14,Gold,true);
     else Caption(B.Maneuver.ShelteredUntil>F->Age?TEXT("WARD ACTIVE"):FluxStandards::Name(B),Tint);
    }else if(WaterCue){
     Caption(B.WaterReply==Rainfront::Arc?TEXT("CONDUCT"):B.WaterReply==Rainfront::Freeze?TEXT("RIME"):TEXT("STEAM"),
      B.WaterReply==Rainfront::Steam?Gold:Ice);
    }else if(B.SoakedUntil>F->Age)Caption(TEXT("SOAKED"),Ice);
    else if(B.Marked>0)Caption(TEXT("MARKED"),Ice);
    else if(B.Burn>0)Caption(TEXT("BURN"),Gold);
    else if(B.Guard>0)Caption(TEXT("GUARD"),Ice);
    else if(B.Maneuver.ShelteredUntil>F->Age)Caption(TEXT("WARD"),Ice);
    else if(B.Variant>0&&B.Variant<=3)Caption(VariantNames[B.Variant],Ice);
   }
  }
  if(Wildhunt::New(B.Type)&&B.Wind>0&&B.Stun<=0&&B.Disrupt<=0){
   const bool Lock=B.Type==Wildhunt::Sentry&&B.Hunt.Locked;
   const FString Threat=B.Type==Wildhunt::Prism?(B.Hunt.Linked?TEXT("PRISM    /    BREAK THE LINK"):TEXT("PRISM    /    INCOMING BOLT")):
     B.Type==Wildhunt::Weevil?TEXT("WEEVIL    /    LEAVE THE RING"):Lock?TEXT("LOCKED    /    SIDESTEP"):TEXT("SENTRY    /    FIND COVER");
   const float LineY=M-147;
   Box(C-137,LineY,274,29,Dark);
   Label(Threat,C,LineY+3,16,Lock?Red:Gold,true);
   Box(C-137,LineY+26,274*FMath::Clamp(1.f-B.Wind/B.WindMax,0.f,1.f),3,Lock?Red:Gold);
   const float Arrow=FMath::Sin(Angle);
   Box(C+Arrow*88-4,M-FMath::Cos(Angle)*88-4,8,8,Gold);
  }else if(B.Maneuver.Custom()){
   if(Spotlight==&B&&!F->Pursuers.Active()&&!F->Pursuers.Warning()){
    const auto& Life=B.Maneuver;
    const auto K=Life.Kind;
    const auto Cue=Project(B.At(FluxLife::RoomHeight(B)+(Condition?39:7)));
    const auto At=FoldedCourt::Caption(Rail,W,H,float(Cue.X)/U,float(Cue.Y)/U-51,CenterNotice,SideAlert);
    if(At.Y>0&&Cue.Z>0){
     const bool Attack=B.Wind>0&&B.Stun<=0,Change=FluxLife::Deploying(B);
     const bool Metal=FluxLife::Machine(K);
     const auto Color=Attack?Gold:Ice;
     const float Half=FoldedCourt::HalfLabel;
     const TCHAR* Hint=Attack?FluxLife::Read(K,B.Pattern):B.Stun>0?TEXT("STAGGERED"):
       Change?TEXT("ARMOR OPEN"):Life.Busy()?TEXT("SIDESTEP"):
       Life.MachineRig?(Life.HoldOpen>0?TEXT("EXPOSED +21%"):Mech::Hint(FluxLife::MechIndex(K),B.Pattern)):
       Metal?(K==FluxLife::EKind::Crawler?TEXT("TWO LENS HITS"):TEXT("AIM AT LENS")):
       K==FluxLife::EKind::Rimehorn?TEXT("SIDESTEP THE RUSH"):
       (K==FluxLife::EKind::Slipfin||K==FluxLife::EKind::Forkfin)?TEXT("HIT THE EYE"):
       K==FluxLife::EKind::Dart?TEXT("HIT THE EYES"):K==FluxLife::EKind::Skitter?TEXT("EVADE THE LEAP"):TEXT("MOVE OFF THE MARKS");
     const float Ribbon=Attack?1.f-B.Wind/B.WindMax:Change?(Life.Open?Life.Fold:1.f-Life.Fold):B.HP/B.Max;
     Box(At.X-Half,At.Y,2*Half,FoldedCourt::LabelHeight,Dark);
     Label(FluxLife::Name(K),At.X,At.Y+1,15,Color,true);
     Label(Hint,At.X,At.Y+19,14,White,true);
     Box(At.X-Half+1,At.Y+39,(2*Half-2)*FMath::Clamp(Ribbon,0.f,1.f),3,Color);
    }
   }
  }else if(B.Shell){
   const auto& Shell=B.Shell->State;
   if((Shell.Telling||Shell.Open>0)&&D.SizeSquared()<2790.*2790.&&(D|F->GetControlRotation().Vector())>0&&
      !F->Pursuers.Active()&&!F->Pursuers.Warning()){
    const auto Cue=Project(B.At(Condition?300:256));
    const auto At=FoldedCourt::Caption(Rail,W,H,float(Cue.X)/U,float(Cue.Y)/U-51,CenterNotice,SideAlert);
    if(At.Y>0&&Cue.Z>0&&!F->GetWorld()->LineTraceTestByChannel(Eye,Wildhunt::Aim(B),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F))){
     const float Half=FoldedCourt::HalfLabel;
     const TCHAR* ShellHint=ShellBeasts::Hint(Shell);
     Box(At.X-Half,At.Y,2*Half,FoldedCourt::LabelHeight,Dark);
     Label(ShellBeasts::Name(Shell.Family),At.X,At.Y+1,15,Shell.Telling?Gold:Ice,true);
     Label(ShellHint,At.X,At.Y+19,14,White,true);
     const float Fraction=Shell.Telling?1.f-B.Wind/B.WindMax:Shell.Open/ShellBeasts::Exposure;
     Box(At.X-Half+1,At.Y+39,(2*Half-2)*FMath::Clamp(Fraction,0.f,1.f),3,Shell.Telling?Gold:Ice);
    }
   }
  }else if(B.Court.Kind){
   const auto& Badge=B.Court;
   if(!F->Pursuers.Active()&&!F->Pursuers.Warning()&&D.SizeSquared()<2790.*2790.&&(D|F->GetControlRotation().Vector())>0&&
      (Badge.Casting||((Badge.Broken>0||Badge.Ward>0)&&!F->Bots.ContainsByPredicate([](const FHostile& Peer){return Peer.Wind>0;})))){
    const auto Cue=Project(B.At(Condition?300:256));
    const auto At=FoldedCourt::Caption(Rail,W,H,float(Cue.X)/U,float(Cue.Y)/U-51,CenterNotice,SideAlert);
    if(At.Y>0&&Cue.Z>0&&!F->GetWorld()->LineTraceTestByChannel(Eye,FoldedCourt::Face(B),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F))){
     const float Half=FoldedCourt::HalfLabel;
     Box(At.X-Half,At.Y,2*Half,FoldedCourt::LabelHeight,Dark);
     Label(FoldedCourt::Name(Badge.Kind),At.X,At.Y+1,15,Badge.Casting?Gold:Ice,true);
     const FString Instruction=FString(Badge.Casting?TEXT("SHOOT MASK / "):TEXT(""))+FoldedCourt::Signal(B);
     Label(Instruction,At.X,At.Y+19,14,White,true);
     if(Badge.Casting)Box(At.X-Half+1,At.Y+39,(2*Half-2)*Badge.Tell,3,Gold);
    }
   }
  }else if(B.Caravan.Kind&&F->Age>=F->Convoy.QuietUntil&&D.Size()<2850&&(D|F->GetControlRotation().Vector())>0){
   const auto Cue=Project(B.At(Condition?290:244));
   const float Anchor=float(Cue.X)/U,Top=float(Cue.Y)/U-52;
   const bool Beside=Caravan::CloseTab(Anchor,Top,C)&&D.Size()<720;
   const float X=Beside?C+245:Anchor;
   const float Y=TagY(X,Beside?M-139:Caravan::LabelTop(X,Top,C,M),116,42,90);
   if(Cue.Z>0&&X>120&&X<W-120&&Y>115&&Y<H-236&&
      (FMath::Abs(X-C)>220||Y<M-133||Y>M+94)&&
      !F->GetWorld()->LineTraceTestByChannel(Eye,B.At(125),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F))){
    const bool Paid=P->ReadOnly()||P->CaravanPaid>=P->Wave;
    Box(X-116,Y,232,42,Dark);
    Label(Caravan::Header(*F,B),X,Y+1,14,B.Caravan.Earned?Ice:Gold,true);
    Label(Caravan::Prompt(B,Paid),X,Y+18,14,White,true);
    if(B.Wind>0)Box(X-115,Y+38,230*B.Caravan.Tell,3,Gold);
   }
  }else if(B.Patrol.Kind>=1&&B.Patrol.Kind<=4&&(B.Patrol.Telling||B.Patrol.Broken>0)){
   const auto& Elite=B.Patrol;
   const FVector Cue=Project(B.At(236));
   const float CueX=float(Cue.X)/U,CueY=TagY(CueX,float(Cue.Y)/U-47.f,98,24,78);
   if((D|F->GetControlRotation().Vector())>0&&Cue.Z>0&&CueX>103&&CueX<W-103&&CueY>120&&CueY<H-218&&
    (FMath::Abs(CueX-C)>158||CueY<M-85||CueY>M+62)&&
    !F->GetWorld()->LineTraceTestByChannel(Eye,B.At(110),ECC_Visibility,FCollisionQueryParams(NAME_None,false,F))){
    const TCHAR* CueText=Elite.Broken>0?TEXT("INTERRUPTED"):Elite.Bolts?TEXT("BOLTS    /    TAKE COVER"):
     Elite.Rank==1?TEXT("VESPER    /    HOP FENCE"):Elite.Rank==2?TEXT("PILEDRIVER    /    JUMP"):
     Elite.Rank==3?TEXT("HARRIER    /    SIDESTEP"):
     Elite.Kind==1?TEXT("LOOM    /    HOP FENCE"):Elite.Kind==2?TEXT("KILNBACK    /    JUMP"):
     Elite.Kind==3?TEXT("HAVEN    /    STUN HEAL"):TEXT("ZENITH    /    SIDESTEP");
    Box(CueX-98,CueY,196,24,Dark);
    Label(CueText,CueX,CueY+2,15,Elite.Broken>0?Ice:Gold,true);
   }
  }else if(!DrewTacticCaption&&!B.Moon.Active&&B.Wind>0&&B.Stun<=0&&(D|F->GetControlRotation().Vector())>0){
   FVector Q=Project(B.At(216));
   const float MarkY=TagY(float(Q.X)/U+46,float(Q.Y)/U-25,8,28);
   if(Q.Z>0&&MarkY>=0)Label(TEXT("!"),Q.X/U+46,MarkY,28,Gold,true);
  }
  if(!B.Giant&&!B.Boss()&&B.HP<B.Max && (D|F->GetControlRotation().Vector())>0){
   FVector Screen=Project(B.At(B.Maneuver.Custom()?FluxLife::RoomHeight(B):209.f));
   if(Screen.Z>0&&TagY(float(Screen.X)/U,float(Screen.Y)/U,31,5,0)>=0)Bar(Screen.X/U-31,Screen.Y/U,62,B.HP/B.Max,Red);
  }
 }
 // Leave the centre clear for the weapon reticle and hit confirmation.
 // This is the direction of the impact, even if its source has since moved.
 if(!F->Dead&&!F->Clear&&F->Wait<=0){
  ImpactCue::Draw(F->LastImpact,F->SinceHit,F->GetControlRotation().Yaw,
    CompactHud||F->OutputCab.Applied.Flash<100||F->Tune[6]<=.5f,
    [&](FVector2D A,FVector2D B,FLinearColor Tint,float Width){
     DrawLine(float(C+A.X)*U,float(M+A.Y)*U,float(C+B.X)*U,float(M+B.Y)*U,Tint,Width*U);
    });
 }
 if(RearProgress>=0){
  const float Dx=FMath::Sin(RearBearing),Dy=-FMath::Cos(RearBearing);
  Blindside::Chevron(RearProgress,CompactHud||F->OutputCab.Applied.Flash<100||F->Tune[6]<=.5f,
   [&](float R,float X,float S,float Y,float Width,int Ink){
    DrawLine((C+Dx*R-Dy*X)*U,(M+Dy*R+Dx*X)*U,(C+Dx*S-Dy*Y)*U,(M+Dy*S+Dx*Y)*U,
       Ink==1?Gold:Ink==2?White:Dark,Width*U);
   });
 }
 for(int I:{-1,1}){
  float Gap=FMath::Clamp(5.f+P->SpreadFor(P->Equipped)*3.6f,6.f,21.f)*(1-.49f*F->Aim)+F->Kick*8;
  if(OpticFrame.Alpha<.97){
   auto Lines=White;Lines.A*=float(1.-OpticFrame.Alpha);
   Box(C+Gap*I-(I<0?7:0),M-1,7,2,Lines);Box(C-1,M+Gap*I-(I<0?7:0),2,7,Lines);
  }
  if(F->Hit>0||F->ConfirmKill>0){
   const float D=F->ConfirmKill>0?8+F->ConfirmKill*28:7;
   for(int J:{-1,1})DrawLine((C+I*D)*U,(M+J*D)*U,(C+I*(D+7))*U,(M+J*(D+7))*U,F->ConfirmKill>0?Red:F->ConfirmCrit>0?Gold:Ice,3*U);
  }
 }
 // Retain the original aiming dot as the hood crosses the center of the HUD.
 if(OpticFrame.Alpha<.92){
  if(F->Aim>.12f&&!Gunplay::Classic())
   Box(C-2,M-2,4,4,FLinearColor(.003f,.008f,.014f,float(Gunplay::Dampen(F->Aim))));
  Box(C-1,M-1,2,2,Ice);
 }
 F->Optic.Draw(*F,*this,*Canvas,OpticFrame);
 F->Stitch.Draw(*this,*F,*Canvas,CompactHud);
 if(const auto* Tide=FluxTides(GetWorld())){
  int32 Which=INDEX_NONE;
  const double Range=Tide->Plan.Nearest(F->GetActorLocation(),Which);
  if(Range<1250.&&Which>=0&&F->Wait<=0){
   const bool Live=Tide->State==Undertow::EPhase::Live;
   const bool Alert=Tide->State==Undertow::EPhase::Charging;
   const float Remaining=float(Undertow::Left(Tide->Time));
   const FLinearColor Tint=Live?Ice:Alert?Gold:Grey;
   const float X=W-328,Y=M-62;
   const TCHAR* State=Tide->Riding?TEXT("SURFING  +56%"):Live?TEXT("CURRENT LIVE"):Alert?TEXT("CHARGING"):TEXT("NEXT CHARGE");
   Box(X,Y,299,84,Dark);
   Label(FString::Printf(TEXT("%s    %.1fs"),State,Remaining),X+13,Y+7,17,Tint);
   Label(TEXT("Sprint with arrows for speed"),X+13,Y+30,15,White);
   Label(TEXT("Live lanes stop bolts + stun mobs"),X+13,Y+52,15,Tint);
   Box(X,Y+80,299*FMath::Clamp(Remaining/float(Live?Undertow::Surge:Alert?Undertow::Charge:Undertow::Period-Undertow::Charge-Undertow::Surge),0.f,1.f),4,Tint);
  }
 }
 if(const auto* Train=FluxTraffic(GetWorld())){
  const FVector PawnPos=F->GetActorLocation();
  const int Which=PawnPos.X<0?1:0;
  const double Range=FVector::Dist2D(PawnPos,RelayTransit::FLine::Station(Which));
  if(Range<1550.&&F->Wait<=0){
   const bool In=Train->Within(PawnPos,Which);
   const bool Active=Train->Open(Which);
   const double Time=Train->Remaining(Which);
   const bool Warn=Active&&Time<.85;
   const FLinearColor Glow=Warn?Gold:Active?FLinearColor(.18f,1,.66f):Ice;
   const float X=W-307,Y=M-62;
   const TCHAR* State=Active?(In?(Warn?TEXT("SHIELD FADING"):TEXT("BOLT SHIELD ON")):TEXT("ENTER RING")):TEXT("SHIELD IN");
   Box(X,Y,278,66,Dark);
   Label(FString::Printf(TEXT("%s   %.1fs"),State,Time),X+13,Y+8,17,Glow);
   Label(In?TEXT("Only enemy bolts   /   360 deg"):FString::Printf(TEXT("S   /   Bolt shelter   %dm"),FMath::CeilToInt32(Range*.01)),X+13,Y+32,15,White);
   const float Span=Active?float(RelayTransit::Duration):float(Train->Route.Period()-RelayTransit::Duration);
   Box(X,Y+62,278*FMath::Clamp(float(Time)/Span,0.f,1.f),4,Glow);
  }
 }
 const FString LensHint=F->Technique.Hint(*F);
 const bool HasMark=FluxWaymark::Rank(P->Level)>0&&!F->Practice&&!F->Proof.Active;
 const bool Promoted=F->Classes.EarnedId==P->Calling()&&F->Age<F->Classes.EarnedUntil&&!F->Practice&&!F->Proof.Active;
 F->Blades.Status(*this,*F,*Canvas);
 F->BenchFX.Status(*this,*F,*Canvas);
 const bool Charged=HasMark&&F->Waymarks.Meter.Full(P->Level);
 const bool Notice=HasMark&&F->Waymarks.Used&&F->Waymarks.ReceiptUntil>F->Age;
 const float Trim=CompactHud&&LensHint.IsEmpty()&&!Charged&&!Notice&&!Promoted?22.f:0.f;
 const bool QuietGauges=F->Tune[6]<=.5f||F->OutputCab.Applied.Flash<100;
 const auto Vitals=CombatGauges::Vitals(F->HP,P->MaxHP(),F->Shield,F->LastImpact.PriorHP,
   F->LastImpact.PriorShield,F->SinceHit,QuietGauges);
 // Vital numbers never move when a long calling name or more XP digits fit.
 const FLinearColor Emergency(1.f,.28f,.18f),BarrierInk(.28f,.64f,1.f);
 const auto PulseInk=Vitals.Critical?Emergency:Ice;
 auto FitInside=[](const FString& LineText,float Size,float Width){
  return Size*FMath::Min(1.f,Width/FMath::Max(1.f,FluxTextWidth(LineText,Size)));
 };
 Box(30,H-116+Trim,312,88-Trim,Dark);
 const FString HealthLine=FString::Printf(TEXT("%d HP   /   LV %d   %s"),FMath::CeilToInt(FMath::Max(0.f,F->HP)),P->Level,*P->CallingName());
 Label(HealthLine,48,H-107+Trim,FitInside(HealthLine,20.f,273.f),Vitals.Critical?Emergency:White);
 const float HealthY=H-77+Trim;
 if(Vitals.Critical){
  Box(36,HealthY-23,4,12,Emergency);
  Box(36,HealthY-8,4,4,White);
 }
 Bar(48,HealthY,274,Vitals.Health,PulseInk);
 if(Vitals.Damage>0){
  Box(48+274*Vitals.Health,HealthY,274*Vitals.Damage,5,FLinearColor(1.f,.68f,.27f,Vitals.Opacity));
 }
 // Even a broken barrier leaves a short trace on its own blue line.
 if(Vitals.Barrier>0||Vitals.Absorbed>0){
  if(Vitals.Barrier>0)Box(48,HealthY+6,274*Vitals.Barrier,3,BarrierInk);
  if(Vitals.Absorbed>0)Box(48+274*Vitals.Barrier,HealthY+6,274*Vitals.Absorbed,3,
     FLinearColor(.69f,.91f,1.f,Vitals.Opacity));
 }
 // Keep the full health bar visible as the escape window runs out.
 if(F->LastImpact.Protected&&F->Evade>0&&!F->Dead&&!F->Clear&&F->SinceHit<1.25f){
  const float Grace=FMath::Min(F->Evade,1.25f-F->SinceHit);
  Box(48,H-84+Trim,274,3,Dark);
  Box(48,H-84+Trim,274*FMath::Clamp(Grace/1.25f,0.f,1.f),3,Gold);
 }
 // Last Stand is ready for a boss hit at or above 80% HP.
 // Use the same boundary as damage resolution, including exact equality.
 if(F->Opening.Siege.Enabled&&F->HasBoss&&F->Ready&&!F->Clear&&!F->Dead){
  const bool Armed=FluxSiege::BraceReady(F->HP,P->MaxHP());
  const float GateX=48.f+274.f*.8f;
  Box(GateX-2.5f,H-80+Trim,5,11,Dark);
  Box(GateX-1.5f,H-79+Trim,3,9,Armed?White:Gold);
 }
 if(!LensHint.IsEmpty())Label(LensHint,48,H-67,15,F->Technique.Ready(*F)?Gold:F->Technique.Live(*F)?Ice:White);
 else if(Promoted)Label(FString::Printf(TEXT("CLASS RANK %d    /    %d points free"),P->ClassRank(),P->ClassPoints()-FluxClasses::Spent(P->CallingBuild())),48,H-67,15,Gold);
 else if(Charged)Label(TEXT("WAYMARK    /    Heal or Nova"),48,H-67,15,Gold);
 else if(Notice)Label(F->Waymarks.Used==1?TEXT("SHELTER    /    Shield + evade"):TEXT("SURGE    /    Mana + recovery"),48,H-67,15,Ice);
 else if(!CompactHud){
  const FString XpText=FString::Printf(TEXT("%d / %d XP"),P->XP,P->NextXP());
  Label(XpText,48,H-67,15,Grey);
  if(HasMark)Label(FString::Printf(TEXT("WM %d    %d/%d"),FluxWaymark::Rank(P->Level),F->Waymarks.Meter.Progress,FluxWaymark::Target(P->Level)),188,H-67,14,Ice);
 }
 Bar(48,H-44,274,float(P->XP)/P->NextXP(),Gold);
 if(HasMark)Box(48,H-34,274*FMath::Min(1.f,float(F->Waymarks.Meter.Progress)/FluxWaymark::Target(P->Level)),2,Charged?Gold:Ice);
 F->Ward.Status(this,*F,Canvas);
 F->Paths.Status(this,*F,Canvas);
 F->Constellation.Draw(*this,*F,*Canvas);
 F->After.Draw(*this,*F,*Canvas);
 F->Vault.Status(this,*F,Canvas);
 DrawCasting(this,F,Canvas);
 if(!ThreatShown&&F->SkySteps.Active<0&&F->SkySteps.Held<=0&&
   !(ClimbPrompt&&F->Guideway.Goal==FBreadcrumbs::EGoal::Ascent)&&
   !F->Redoubt.Active()&&!F->Passage.Active()&&!F->Opera.Active()&&!F->Estuary.Active()&&!F->Lantern.Active()&&!F->Dungeon.Active())F->Guideway.Draw(*this,*F,*Canvas,false);
 F->LineOps.Draw(this,*F,Canvas);
 F->Courier.Draw(this,*F,Canvas);
 F->TrailHunt.Draw(this,*F,Canvas);
 if(auto* Track=FluxRailhead(GetWorld()))Track->Draw(this,*F,Canvas,false);
  if(auto* Arch=FluxSkyvault(GetWorld()))Arch->Draw(this,*F,Canvas,false);
 if(auto* Frost=FluxWinter(GetWorld()))Frost->Draw(this,*F,Canvas);
 F->Orders.Draw(this,*F,Canvas);
 F->Soundings.Draw(this,*F,Canvas);
 F->Cabinet.Draw(this,*F,Canvas);
 F->Sluice.Draw(*this,*F,*Canvas);
 F->Foundry.Draw(this,*F,Canvas);
 F->Slip.Draw(this,*F,Canvas);
 if(Rail.Scope)ScopeMap::Draw(*this,*F,*Canvas);
 if(Brassline::Handles(P->Gun().Model))F->Brass.Draw(this,*F,Canvas);
 if(AuroraBook::Handles(P->Gun().Model))F->Aurora.Draw(this,*F,Canvas);
 else if(Lodestar::Handles(P->Gun().Model))F->Lode.Draw(this,*F,Canvas);
 else if(Nightglass::Handles(P->Gun().Model))F->Glass.Draw(this,*F,Canvas);
 else if(KilnFire::Handles(P->Gun().Model))F->Kiln.Draw(this,*F,Canvas);
 else if(P->Gun().Model>=26){
  const auto& Mechanism=F->Vector;
  if(Mechanism.Charging){
   const float Q=Mechanism.Charge;
   Box(C-71,M+53,142,8,Dark);Box(C-69,M+55,138*Q,4,Q>=.9f?Gold:Ice);
  }else if(Mechanism.Feedback>0){
   Box(C-77,M+47,154,25,Dark);Label(Mechanism.Cue,C,M+51,15,Ice,true);
  }
 }
 const int GunId=P->Equipped;
 const int64 Mk=P->GunLevel(GunId),FromXP=10*(Mk-1)*(Mk+6);
 const int32 Remaining=FMath::Max(0,P->GunNextXP(GunId)-(P->GunXP.IsValidIndex(GunId)?P->GunXP[GunId]:0));
 const bool StormPanel=Highwater::SharedRig(P->Gun().Model);
 Box(W-342,H-116,312,88,StormPanel?FLinearColor(.004f,.012f,.023f,.98f):Dark);
 const FLinearColor Rarity=P->LootColor(GunId);
 Bar(W-322,H-34,270,1-float(Remaining)/FMath::Max(1.f,float(P->GunNextXP(GunId)-FromXP)),Rarity);
 if(F->Relay<=0){
  const FString Fitting=F->Prism.Status(*F);
  const FString CharmLine=BenchText::TokenNote(*F);
  const bool ShowCharm=!CharmLine.IsEmpty()&&(!CompactHud||F->BenchFX.Pendant.Until>F->Age||F->Reload>0);
  const bool ModeHint=F->Age>=F->Prism.ReceiptUntil&&F->LineOps.Hint>0&&FFluxVectorRig::Handles(P->Gun().Model);
  const bool DrillHint=!F->Practice&&!F->Proof.Active&&P->Drill.Until>F->Age&&P->Drill.Active>=0&&
                       BrassBook::Family(GunId)==P->Drill.Active;
  // Time-limited loot receipts and active charms keep priority over station
  // status. A passive charm counter must not hide the interaction prompt.
  const auto PostTip=F->Age<F->Prism.ReceiptUntil?FString{}:F->FieldPosts.Hint(*F);
  const bool ActiveCharm=F->BenchFX.Pendant.Until>F->Age||F->Reload>0;
  if((HelpAlpha>0&&Prompts.Weapon)||ModeHint||!Fitting.IsEmpty()||DrillHint||ShowCharm||!PostTip.IsEmpty()){
   const float CardFade=ModeHint||!Fitting.IsEmpty()||DrillHint||ShowCharm||!PostTip.IsEmpty()?1.f:HelpAlpha;
   FLinearColor Face=Dark;Face.A*=CardFade;
   Box(W-342,H-150,312,30,Face);
   if(ShowCharm&&F->Age>=F->Prism.ReceiptUntil&&(!DrillHint||F->BenchFX.Pendant.Until>F->Age)&&
      (PostTip.IsEmpty()||(ActiveCharm&&!F->FieldPosts.Decision.Entered())))
    Label(CharmLine,W-186,H-144,15,F->BenchFX.Pendant.Until>F->Age?Gold:Ice,true);
   else if(!PostTip.IsEmpty())Label(PostTip,W-186,H-144,FMath::Min(15.f,4290.f/FMath::Max(1.f,FluxTextWidth(PostTip,15))),Ice,true);
   else if(ModeHint)Label(P->WeaponBehavior(GunId),W-186,H-144,15,Ice,true);
   else if(!Fitting.IsEmpty())Label(Fitting,W-322,H-144,15,Ice);
   else if(DrillHint)Label(FString::Printf(TEXT("DRILL    %d/3    CRIT OR TECH KILLS"),P->Drill.Counts[P->Drill.Active]),W-322,H-144,15,Gold);
   else Label(FString(P->RarityName(GunId)).ToUpper()+FString::Printf(TEXT("   /   T%d   /   %d XP TO MK"),P->SignatureTier(GunId),Remaining),W-322,H-144,15,FLinearColor(Rarity.R,Rarity.G,Rarity.B,Rarity.A*CardFade));
  }
 }
 if(P->Gun().Model==21)Bar(W-322,H-119,270,F->Heat,Gold);
 const FLinearColor TitleInk=StormPanel?FLinearColor(.84f*Rarity.R+.16f,.84f*Rarity.G+.16f,.84f*Rarity.B+.16f):Rarity;
 const FString WeaponTitle=FString(P->Gun().Name)+TEXT("    /    MK ")+Num(P->GunLevel(P->Equipped));
 Label(WeaponTitle,W-322,H-106,FitInside(WeaponTitle,StormPanel?18.f:20.f,270.f),TitleInk);
 const int Capacity=P->Magazine();
 const auto Meter=CombatGauges::Weapon(F->Ammo,Capacity,F->Reload,P->ReloadTime());
 const bool Cycling=Meter.State==CombatGauges::EReserve::Cycling;
 const bool Dry=Meter.State==CombatGauges::EReserve::Empty;
 const bool WarningAmmo=Meter.State==CombatGauges::EReserve::Low||Dry;
 const bool LivePattern=F->Patterns.Live(*F);
 const bool Special=StormPanel&&!Cycling;
 const bool SharedCartridge=Special||LivePattern;
 const auto AmmoTint=Cycling?Ice:WarningAmmo?Emergency:White;
 // Keep the secondary weapon instrument, rank progress and reload timer
 // in their own lanes, including triple-digit magazines on ultrawide.
 const FString CountLine=Cycling?FString::Printf(TEXT("RELOAD  %d.%ds"),Meter.Tenths/10,Meter.Tenths%10):
   FString::Printf(TEXT("%02d  /  %d"),F->Ammo,Capacity);
 const float AmmoRoom=Special?118.f:LivePattern?146.f:WarningAmmo?171.f:269.f;
 const float NumberSize=FitInside(CountLine,Cycling?23.f:SharedCartridge?28.f:32.f,AmmoRoom);
 Label(CountLine,W-322,H-62-NumberSize*.54f,NumberSize,AmmoTint);
 if(Special)F->Afterstorm.Draw(this,*F,Canvas);
 else if(LivePattern){
  const FString StatusLine=F->Patterns.Status();
  Label(StatusLine,W-109,H-73,FitInside(StatusLine,15.f,112.f),FWeaponPatterns::Ink(F->Patterns.Press.Die),true);
 }else if(WarningAmmo){
  Label(Dry?TEXT("EMPTY"):TEXT("LOW"),W-98,H-73,16,Emergency,true);
 }
 const float MagazineY=H-44;
 Bar(W-322,MagazineY,270,Meter.Fill,Cycling?Ice:WarningAmmo?Emergency:Gold);
 if(WarningAmmo){
  Box(W-335,MagazineY-21,4,12,Emergency);
  Box(W-335,MagazineY-6,4,4,White);
 }
 if(Meter.Notch>0){
  const float AmmoMark=W-322+270*Meter.Notch;
  Box(AmmoMark-2,MagazineY-2,4,9,Dark);
  Box(AmmoMark-1,MagazineY-2,2,9,WarningAmmo?White:Gold);
 }
 const auto LegacyNote=F->GunTrack.Cue(*F);
 if(!LegacyNote.IsEmpty()){
  const auto LegacyInk=F->GunTrack.Ink();
  Box(W-342,H-27,312,23,Dark);
  Box(W-342,H-6,312*F->GunTrack.Progress(),2,LegacyInk);
  Label(LegacyNote,W-186,H-25,15,LegacyInk,true);
 }
 // Keep the central threat and evade lanes clear when a boss drops multiple awards.
 const bool Winnings=!F->Proof.Active&&F->Age<F->Vault.ReceiptUntil&&!F->Vault.Receipt.IsEmpty();
 // Reuse the notification space only while no receipt, warning or boss owns it.
 if(F->PadLink.Status.Warn(F->Clock)&&(F->Age>=F->Soundings.ShowUntil||F->Soundings.Receipt.IsEmpty())&&F->ToastTime<=0&&!F->SaveFail&&!Winnings&&F->BossReportTime<=0&&
    !F->Menu&&!F->Practice&&!F->Dead&&!F->Clear&&F->Wait<=0&&!F->HasBoss&&!F->Cabinet.Near&&
    !F->Bots.ContainsByPredicate([](const FHostile& Enemy){return Enemy.Boss();})){
  Box(C-228,108,456,36,Dark);
  Label(F->PadLink.Simulated?TEXT("SIM   /   Pad lost. Tab opens inventory."):TEXT("Pad lost. Reconnect or use mouse and keys."),C,116,17,Gold,true);
 }
 if(F->ToastTime>0||F->SaveFail){
  const bool Detail=!F->SaveFail&&F->BossReportTime<=0&&!F->Cabinet.DropLine.IsEmpty();
  const float Y=ExpandedBoss?132.f:Winnings?(F->BossReportTime>0?122.f:85.f):108.f;
  const float NoticeSize=F->SaveFail?17.f:FMath::Min(17.f,451.f*17.f/FMath::Max(1.f,FluxTextWidth(F->Toast,17)));
  Box(C-237,Y,474,Detail?57:42,Dark);Label(F->SaveFail?(P->ReadOnly()?TEXT("READ ONLY    Progress will be lost on exit"):TEXT("SAVE FAILED    Check free space")):F->Toast,C,Y+9,NoticeSize,F->NoticeColor,true);
  if(Detail)Label(F->Cabinet.DropLine,C,Y+32,FMath::Min(15.f,451.f*15.f/FMath::Max(1.f,FluxTextWidth(F->Cabinet.DropLine,15))),White,true);
 }
 if(F->BossReportTime>0){
  const float Y=Winnings?85.f:156.f;
  Box(C-246,Y,492,33,Dark);Label(F->BossReport,C,Y+6,17,Ice,true);
 }
 } // live combat HUD
 F->Brands.Combat(*this,*F,*Canvas);
 F->BossPact.Draw(*this,*F,*Canvas);
 F->Craft.Hud(*this,*F,*Canvas);
 if(F->Wait>0&&(F->Dead||F->Clear)){
  const bool InlayBoard=F->Opera.Active()||F->Estuary.Active()||F->Lantern.Active()||F->Dungeon.Active()||F->Summit.Active();
  if(InlayBoard&&!F->Dead&&F->Trek.Mode(*F)&&!F->Inlay.Reward.IsEmpty()){
   Box(C-220,M+162,440,39,Dark);Label(F->Inlay.Reward,C,M+171,18,Ice,true);
  }
  if(F->Redoubt.Active()){F->Redoubt.Results(*this,*F,*Canvas);F->Trek.BonusCard.Draw(*this,*F,*Canvas);return;}
  if(F->Passage.Active()){F->Passage.Results(*this,*F,*Canvas);F->Trek.BonusCard.Draw(*this,*F,*Canvas);return;}
  if(F->Opera.Active()){F->Opera.Results(*this,*F,*Canvas);F->Trek.BonusCard.Draw(*this,*F,*Canvas);return;}
  if(F->Estuary.Active()){F->Estuary.Results(*this,*F,*Canvas);return;}
  if(F->Lantern.Active()){F->Lantern.Results(*this,*F,*Canvas);F->Trek.BonusCard.Draw(*this,*F,*Canvas);return;}
  if(F->Dungeon.Active()){F->Dungeon.Results(*this,*F,*Canvas);F->Trek.BonusCard.Draw(*this,*F,*Canvas);return;}
  Box(0,M-80,W,160,Dark);
  if(F->Summit.Active()){
   const bool Fail=F->Dead;
   F->Trek.BonusCard.Draw(*this,*F,*Canvas);
   Label(Fail?TEXT("RETRYING SUMMIT"):F->Summit.Paid?TEXT("SUMMIT CLEARED"):TEXT("JUNCTION"),C,M-58,41,Fail?Gold:Ice,true);
   Label(Fail?(F->Summit.Pair.Active()?TEXT("Gear and XP kept. Your team will regroup."):TEXT("Gear and XP kept. Unfinished seals reset.")):F->Summit.Outcome(),C,M+3,19,White,true);
   Label(Fail?TEXT("B / Esc    Return to junction instead"):TEXT("Returning to your route"),C,M+39,18,Ice,true);
   if(!Fail&&!F->Trek.Receipt.IsEmpty()){
    Box(C-440,M+90,880,42,Dark);Label(F->Trek.Receipt,C,M+100,17,Gold,true);
   }
   return;
  }
  if(!F->Dead&&!F->IsleRun.Receipt.IsEmpty()){
   Box(C-435,M-166,870,36,Dark);Label(F->IsleRun.Receipt,C,M-159,18,Gold,true);
  }
  if(!F->Dead&&F->Opening.Giants.Settled){
   const FString Won=ConvoyGiants::Receipt(F->Opening.Giants);
   if(!Won.IsEmpty()){
    Box(C-347,M-122,694,34,Dark);Label(Won,C,M-116,17,Ice,true);
   }
  }
  if(!F->Dead&&!F->Soundings.Receipt.IsEmpty())Label(F->Soundings.Receipt,C,M-78,17,Ice,true);
  Label(F->Dead?TEXT("REDEPLOYING"):(F->Trek.Mode(*F)&&F->HasBoss?(F->Trek.Plan.Start==10?TEXT("CHAPTER CLEAR"):TEXT("KEEP SECURED")):TEXT("SECTOR CLEAR")),C,M-54,46,F->Dead?Gold:Ice,true);
  if(!F->Dead&&F->FinalBounty>0)Label(FString::Printf(TEXT("TIER %d    /    +%d SPARKS"),F->ChallengeTier,F->FinalBounty),C,M+13,22,Gold,true);
  else if(!F->Dead&&F->HasBoss&&F->Trek.Mode(*F)&&F->Trek.Room>=4&&F->Trek.Room<=16&&
          F->Trek.Room==4*SpellLoom::Keeps(*P)&&!F->Trek.Receipt.IsEmpty())
   Label(FString::Printf(TEXT("Spell Loom    %d / 9 pieces    /    Next board    Menu / M  >  LT / L  >  Loadouts  >  R3 / G"),SpellLoom::Count(SpellLoom::Keeps(*P))),C,M+13,18,White,true);
  else Label(F->Dead?TEXT("All gear and XP retained"):F->Trek.Mode(*F)&&F->HasBoss?
   TEXT("Returning to the contract board"):TEXT("Entering next sector"),C,M+13,22,White,true);
  if(F->Dead&&F->Trek.Mode(*F)&&Driftbound::Signed(*P)){
   const int Banked=Driftbound::Count(P->TrekSeals);
   Label(FString::Printf(TEXT("Retry room %d of 4    /    %d %s banked"),Driftbound::Step(P->Wave)+1,
    Banked,Banked==1?TEXT("seal"):TEXT("seals")),C,M+46,17,Ice,true);
  }
  if(!F->Dead&&!F->Dossier.Receipt.IsEmpty()){
   Box(C-320,M+82,640,35,Dark);Label(F->Dossier.Receipt,C,M+89,17,Gold,true);
  }
  if(!F->Dead){
   FString Jewelry=F->Trek.Mode(*F)?F->Inlay.Reward:FString();
   FString Receipt=F->Ward.Receipt;
   if(!Jewelry.IsEmpty()){if(!Receipt.IsEmpty())Receipt+=TEXT("     /     ");Receipt+=Jewelry;}
   if(!Receipt.IsEmpty())Label(Receipt,C,M+46,Receipt.Len()>54?16:18,Ice,true);
  }
  if(F->Vigil.Active)F->Vigil.Results(*this,*F,*Canvas);
  if(!F->Dead&&F->Trek.Mode(*F)&&!F->Trek.Receipt.IsEmpty()){
   Box(C-424,M+124,848,39,Dark);
   Label(F->Trek.Receipt,C,M+132,18,Gold,true);
   if(!F->Trek.Wake.Prize.IsEmpty()){
    Box(C-424,M+163,848,33,Dark);
    Label(F->Trek.Wake.Prize,C,M+167,17,Ice,true);
   }else if(F->Trek.Arch.Award>0){
    Box(C-424,M+163,848,33,Dark);
    Label(FString::Printf(TEXT("GATES  %d/3    /    +%d GUNSMITH SPRINGS"),F->Trek.Arch.Run.Count(),F->Trek.Arch.Award),C,M+167,17,Ice,true);
   }
  }
 }
}
