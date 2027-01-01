#include "Cistern.h"
#include "Field.h"
#include "Hero.h"
#include "Engine/Engine.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
void AField::ExpeditionTest(float Previous){
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto* PC=CastChecked<APlayerController>(Controller);
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Expedition FAILED %s"),What);}
  else UE_LOG(LogTemp,Display,TEXT("Expedition OK %s"),What);
 };
 auto Shot=[&](FString Id){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSurvey"))){
  // Summit arenas can hide a card on successive draws. On the test seed
  // they replace Prayer of Glass at 189 and 652. Its next visit is 1347.
  // Cover three complete decks, through the end of the 16-sector chapter.
  constexpr int SurveyCount=((3*FluxDistrictCount+15)/16)*16;
  static_assert(SurveyCount==1360,"Update the survey receipt and district guide for this deck.");
  static TSet<uint32> Layouts;
  static TSet<FString> Plans;
  static int Rooms=0,Caches=0,Wardens=0,SitesTested=0,LargeRooms=0;
  static int WithSteps=0,Flights=0,CheckedTreads=0,Links=0;
  if(TrialStep==0){
   Check(TempestRoutes::Eligible({8000.001,-4000.,0.})&&TempestRoutes::Eligible({4000.,-8000.001,0.})&&
     !TempestRoutes::Eligible({8000.1,4000.,0.})&&!TempestRoutes::Eligible({-4000.,-8001.,0.}),
     TEXT("rotated relay edge precision"));
   // Disposable survey profile. Never inherit a current-sector cache mask.
   P->RainfrontWave=P->WildcoastWave=P->CausewayWave=P->ZephyrWave=P->CanopyWave=P->CisternWave=P->SkyvaultWave=P->RailheadWave=P->WhitecapWave=P->LongreachWave=P->UndertowWave=P->RelayfallWave=P->DriftWave=P->HighlineWave=P->DistrictWave=P->StormRosterWave=P->CacheWave=P->CacheMask=0;
  }
  if(TrialStep==SurveyCount){
   UE_LOG(LogTemp,Display,TEXT("Skystep survey maps=%d flights=%d pads=%d links=%d"),WithSteps,Flights,CheckedTreads,Links);
   const bool Pass=!TrialFail&&WithSteps>0&&Flights>=WithSteps&&CheckedTreads>=2*Flights&&Links>0&&Layouts.Num()==SurveyCount&&Plans.Num()==FluxDistrictCount+3&&
    Wardens==SurveyCount/4&&SitesTested==SurveyCount*5&&LargeRooms>=16;
   UE_LOG(LogTemp,Display,TEXT("FluxSurvey %s maps=%d plans=%d rooms=%d caches=%d wardens=%d sites=%d atria=%d"),
    Pass?TEXT("PASS"):TEXT("FAIL"),Layouts.Num(),Plans.Num(),Rooms,Caches,Wardens,SitesTested,LargeRooms);
   FPlatformMisc::RequestExit(false);TrialStep++;return;
  }
  if(TrialStep>SurveyCount)return;
  P->Wave=++TrialStep;
  Sector();
  Ready=false;
  Wardens+=int(HasBoss);
  Plans.Add(District);
  Nav.Update(FVector::ZeroVector);
#if !UE_BUILD_SHIPPING
  if(!Skystep::Inspect(*this)){
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FluxSurvey FAILED platform access or collision in %d"),P->Wave);
  }
  WithSteps+=int(!SkySteps.Routes.IsEmpty());
  for(const auto& R:SkySteps.Routes){++Flights;CheckedTreads+=R.Steps;Links+=R.Bridge;}
#endif
  auto Route=[&](FVector At){
   if(!Nav.Walkable(At))return false;
   for(int Iteration=0;Iteration<2900&&At.SizeSquared2D()>95.*95.;++Iteration){
    const FVector Step=Nav.OnFloor(At+Nav.Direction(At)*16.);
    if(!Highline::LegalRise(At,Step))return false;
    At=Step;
    if(!Nav.Walkable(At))return false;
   }
   return At.SizeSquared2D()<=95.*95.;
  };
  const auto Sites=FluxObjectiveSites(GetWorld());
  bool Accessible=Sites.Num()==5&&Sites[0].Size2D()<2500.;
  if(const auto* Stacked=FluxCistern(GetWorld())){
   for(const auto& Pnt:Stacked->Sites)Accessible&=Route(Pnt);
   for(const auto& Ramp:Stacked->Ramps)Accessible&=Route(Ramp.Low)&&Route(Ramp.High);
  }else for(const auto& Span:Nav.Spans){
   Accessible&=Route(Span.At(0,0,Highline::Rise));
   for(int Sign:{-1,1})Accessible&=Route(Span.At(Sign*211.,-Sign*334.,Highline::Rise));
  }
  const auto Detours=FluxSurveySites(GetWorld());
  Accessible&=Detours.Num()==3;
  for(const auto& At:Detours)Accessible&=Route(At);
  int Flanks=0;
  for(int I=0;I<Sites.Num();++I){
   const FVector Point=Sites[I];
   if(I)Flanks|=1<<((Point.X>0?1:0)+(Point.Y>0?2:0));
   Accessible&=!Highline::Reserved(Nav.Spans,Point,280.)&&Route(Point);
   ++SitesTested;
  }
  for(int I=0;I<24;++I){
   const FVector Entry=FluxSpawn(GetWorld(),I);
   Accessible&=Nav.Walkable(Entry);
   if(I/4==TrialStep%6)Accessible&=Route(Entry);
  }
  const auto Fork=TempestRoutes::Pick(Sites,LayoutSeed,Sites.IndexOfByPredicate([&](const FVector& Spot){
   return FVector::DistSquared2D(LineOps.Site,Spot)<64.*64.;
  }));
  if(!Fork.Valid()||Fork.Alternate==INDEX_NONE||Fork.Seconds<20.f||Fork.Seconds>105.f){
   TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxSurvey FAILED route selection in %d (%d/%d/%d/%d, %.2fs)"),P->Wave,Fork.Start,Fork.Via,Fork.Alternate,Fork.Finish,Fork.Seconds);
  }
  const int SummitType=FluxRun::SummitSlot(Seed,P->Wave);
  const FString WantedName=SummitType>=0?FluxSummitName(SummitType-33):FluxFreshDistrictName(Seed,P->Wave);
  if(!Accessible||Flanks!=15||District!=WantedName){
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FluxSurvey FAILED routes in sector %d (%s), sites=%d flanks=%d"),P->Wave,*District,Sites.Num(),Flanks);
  }
  uint32 Key=0;int Buildings=0,Gear=0;
  for(auto& R:FluxMap(GetWorld())){
   Buildings+=R.Kind==2;
   LargeRooms+=R.Kind==2&&R.Half.X>1700&&R.Half.Y>1700;
   Key=HashCombine(Key,GetTypeHash(R.Center));
  }
  int Quadrants=0;
  for(auto& Item:Supplies)if(Item.Type==4){
   Gear++;
   Quadrants|=1<<((Item.Pos.X>=0?1:0)+(Item.Pos.Y>=0?2:0));
  }
  if(Gear>=4&&FPlatformMath::CountBits64(uint64(Quadrants))<3){
   TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxSurvey FAILED cache distribution in %d"),P->Wave);
  }
  if(!Buildings||!Gear||!Nav.Walkable(FVector::ZeroVector)||Bots.Num()!=1||
     HasBoss!=Bots[0].Boss()||BossPending==HasBoss||BossType!=FluxRun::FieldWarden(Seed,P->Wave)){
   TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxSurvey FAILED sector %d rooms=%d caches=%d"),P->Wave,Buildings,Gear);
  }
  Rooms+=Buildings;Caches+=Gear;Layouts.Add(Key);
  if(P->Wave%6==0)GEngine->ForceGarbageCollection(true);
  return;
 }
 Ready=true;Spawn=100;HP=P->MaxHP();
 Button(.2f,EKeys::Gamepad_DPad_Left);
 Button(.39f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(.55f)){Check(HeroPage&&Crew::Rank(P,0)==1,TEXT("hero purchase"));Shot(TEXT("Operator"));}
 Button(.69f,EKeys::Gamepad_FaceButton_Top);
 Button(.87f,EKeys::Gamepad_FaceButton_Right);
 Button(1.03f,EKeys::Gamepad_FaceButton_Right);
 Button(1.21f,EKeys::Gamepad_DPad_Down);
 if(Tap(1.35f))Check(P->Hero==1&&Shield>=55&&HeroCD>20,TEXT("Moss sanctuary"));
 Button(1.5f,EKeys::Gamepad_DPad_Right);
 if(Tap(1.65f)){Check(Chart,TEXT("map"));Shot(TEXT("District"));}
 Button(1.81f,EKeys::Gamepad_FaceButton_Right);
 Button(2,EKeys::Gamepad_Special_Left);
 Button(2.17f,EKeys::Gamepad_DPad_Right);
 if(Tap(2.32f)){Check(Settings&&Tune[0]>1,TEXT("sensitivity"));Shot(TEXT("Controls"));}
 Button(2.45f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(2.6f)){
  P->Hero=0;HeroCD=0;Ammo=0;HeroCast();
  Check(Ammo==P->Magazine()&&HeroCD==20,TEXT("Vega quickdraw"));
  P->Hero=2;HeroCD=0;PowerTime=0;BadgeSwap();
  Bots[0].Pos=FVector(905,0,0);Bots[0].HP=5000;HeroCast();
  Check(Bots[0].Stun>0&&Bots[0].Pos.X<900,TEXT("Lux gravity"));
 }
 auto Cache=[&](){return Supplies.IndexOfByPredicate([](const FSupply& S){return S.Type==4;});};
 if(Tap(2.95f)){
  int I=Cache();Check(I>=0,TEXT("indoor cache"));
  if(I>=0){
   FVector At=Supplies[I].Pos;
   for(int J=0;J<8;J++){
    FVector Spot=At+FVector(320,0,95).RotateAngleAxis(45*J,FVector::UpVector);
    if(!Nav.Walkable(Spot))continue;
    SetActorLocation(Spot);PC->SetControlRotation((At-Spot).Rotation());break;
   }
  }
 }
 if(Tap(3.35f))Shot(TEXT("Inside"));
 if(Tap(3.48f)&&Cache()>=0)SetActorLocation(Supplies[Cache()].Pos+FVector(0,0,95));
 if(Tap(3.63f)){
  Check(P->CacheMask!=0&&!Trails.IsEmpty(),TEXT("cache pickup"));TrialStep=Supplies.Num();Sector();
  Check(Supplies.Num()==TrialStep,TEXT("no repeat loot"));
 }
 for(int I=0;I<4;I++){
  float Start=4+I*1.4f;
  if(Tap(Start)){
   P->Wave=I+1;Sector();Spawn=100;
   for(auto& B:Bots)B.Actor->Destroy();
   Bots.Reset();Left=10;BossPending=false;
   AddBot(11+I);Bots[0].Pos=FVector(920,0,0);Bots[0].Attack=7;
   AddBot(7+I);Bots[1].Pos=FVector(805,-370,0);Bots[1].Stun=.6f;
   PC->SetControlRotation(FRotator(4,0,0));
  }
  if(Tap(Start+.45f)){
   Check(Bots[0].Core&&Bots[1].Core,TEXT("animated cores"));
   Shot(FString::Printf(TEXT("Warden%d"),I+1));
   Signature(Bots[0]);
   Check(I==3?Bolts.Num()>0:Zones.Num()>0,TEXT("signature attack"));
  }
  if(Tap(Start+.93f))Shot(FString::Printf(TEXT("Strike%d"),I+1));
 }
 if(Tap(9.8f)){
  EnterGauntlet();Tree=false;LootFilter=0;LootSort=0;
  int Best=0;
  for(int I=1;I<P->Owned.Num();I++)if(P->Rarity(P->Owned[I])>=P->Rarity(P->Owned[Best]))Best=I;
  Cursor=Best;
 }
 Button(9.96f,EKeys::Gamepad_LeftShoulder);
 Button(10.13f,EKeys::Gamepad_LeftShoulder);
 if(Tap(10.3f)){
  Check(Menu&&Practice&&LootSort==2&&P->Owned.Num()==P->GunCount()&&P->Rarity(P->Owned[Cursor])>=4,TEXT("full collection rarity sort"));
  Shot(TEXT("Collection"));
 }
 Button(10.44f,EKeys::Gamepad_DPad_Right);
 Button(10.6f,EKeys::Gamepad_DPad_Down);
 if(Tap(10.77f)){
  Check(LootFilter==1&&P->Owned.IsValidIndex(Cursor),TEXT("filter class and navigate"));
  TrialStep=P->Owned[Cursor];
 }
 Button(10.92f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(11.11f)){
  Check(!Menu&&P->Equipped==TrialStep,TEXT("equip filtered gun"));
  ReturnHome();
  Check(!Practice&&P->Owned.Num()<P->GunCount()&&P->Hero==2,TEXT("restore story profile"));
 }
 if(Tap(11.25f)){
  UE_LOG(LogTemp,Display,TEXT("Expedition complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
