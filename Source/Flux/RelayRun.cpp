#include "RelayRun.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FluxCourier {
 constexpr float CaptureRadius=277.f,Dwell=.5f;
 const FLinearColor Cyan(.11f,1,.84f),Amber(1,.59f,.16f),Grey(.62f,.78f,.87f),Ink(.004f,.012f,.023f,.92f);
 const TCHAR* AwardLabel(int32 Credited){
  return Credited==2?TEXT("+2 SPARKS"):Credited==1?TEXT("+1 SPARK"):TEXT("WALLET FULL");
 }
 bool LastObjective(const AField& F){
  return !F.BossPending && !F.Left && F.Bots.IsEmpty();
 }
 bool Connected(const AField& F,FVector A,FVector B){
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 TArray<FVector2D> Glyph(int Points,float Radius){
  TArray<FVector2D> Nodes;
  const int Steps=Points==5?10:Points;
  for(int J=0;J<Steps;J++){
   const float A=J*2.f*UE_PI/Steps+(Points==4?UE_PI*.25f:0.f);
   const double Length=Radius*(Points==5&&J%2?.53:1.);
   Nodes.Add(FVector2D(FMath::Sin(A)*Length,-FMath::Cos(A)*Length));
  }
  return Nodes;
 }
 void Place(AFluxHUD* HUD,FVector2D Screen,int Sides,float Size,FLinearColor Tint,float U){
  auto G=Glyph(Sides,Size);
  for(int I=0;I<G.Num();I++){
   const FVector2D A=Screen+G[I],B=Screen+G[(I+1)%G.Num()];
   HUD->DrawLine(A.X*U,A.Y*U,B.X*U,B.Y*U,Ink,5*U);
   HUD->DrawLine(A.X*U,A.Y*U,B.X*U,B.Y*U,Tint,2.6f*U);
  }
 }
 void AddPad(AField& F,FRelayRun& Run,int Index,int Sides){
  if(!Run.Stops.IsValidIndex(Index))return;
  auto* Disc=NewObject<UProceduralMeshComponent>(&F);
  Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Disc->SetCanEverAffectNavigation(false);Disc->SetCastShadow(false);
  Disc->SetWorldLocation(Run.Stops[Index]+FVector(0,0,4));Disc->RegisterComponent();
  TArray<FVector> V,Normals;TArray<int32> I;
  for(int Pass=0;Pass<2;Pass++){
   const auto G=Glyph(Pass==0?32:Sides,Pass==0?CaptureRadius:163.f);
   for(int J=0;J<G.Num();J++){
    if(Pass==0&&J%4==3)continue;
    const int K=V.Num();
    for(int S=0;S<2;S++){
     const FVector2D A=G[(J+S)%G.Num()];
     V.Add(FVector(-A.Y,A.X,0));V.Add(FVector(-A.Y,A.X,0)*(Pass==0?.958:.84));
    }
    I.Append({K,K+1,K+2,K+2,K+1,K+3});
   }
  }
  Normals.Init(FVector::UpVector,V.Num());
  Disc->CreateMeshSection(0,V,I,Normals,{},{},{},false);
  Disc->SetMaterial(0,F.Paints[Sides==4?0:1].Get());
  Run.Pads.Add(Disc);
 }
 FString Bearing(const AField& F,FVector P){
  const auto& Other=F.Guideway.Other;
  const auto& Path=Other.Legs.Num()>1&&(Other.Legs.Last()-P).Size2D()<50.?Other:F.Guideway.Path;
  const bool Routed=Path.Legs.Num()>1&&(Path.Legs.Last()-P).Size2D()<50.;
  const FVector D=(Routed?Path.Legs[1]:P)-F.GetActorLocation();
  const float Angle=FRotator::NormalizeAxis(D.Rotation().Yaw-F.GetControlRotation().Yaw);
  const TCHAR* Where=FMath::Abs(Angle)<18?TEXT("AHEAD"):FMath::Abs(Angle)>149?TEXT("BEHIND"):Angle>0?TEXT("RIGHT"):TEXT("LEFT");
  return FString::Printf(TEXT("%dm   %s"),FMath::CeilToInt32((Routed?Path.Length:D.Size2D())*.01),Where);
 }
}

void FRelayRun::RemovePads(){
 for(auto& Pad:Pads)if(Pad.IsValid())Pad->DestroyComponent();
 Pads.Reset();
}
void FRelayRun::Reset(AField& F){
 RemovePads();*this=FRelayRun{};
}
bool FRelayRun::Inside(AField& F,int32 Index)const{
 if(F.Slip.Traveling()||!Stops.IsValidIndex(Index)||F.HP<=0)return false;
 const FVector Here=F.GetActorLocation(),P=Stops[Index];
 return FVector::DistSquared2D(Here,P)<=FluxCourier::CaptureRadius*FluxCourier::CaptureRadius
  && FMath::Abs(Here.Z-P.Z)<190 && FluxCourier::Connected(F,Here,P+FVector(0,0,65));
}
void FRelayRun::Refresh(AField& F){
 RemovePads();
 if(Step==EStep::Offer)FluxCourier::AddPad(F,*this,Path.Start,6);
 if(Step==EStep::Fork){
  FluxCourier::AddPad(F,*this,Path.Via,3);FluxCourier::AddPad(F,*this,Path.Alternate,4);
 }
 if(Step==EStep::Finish)FluxCourier::AddPad(F,*this,Path.Finish,5);
}
void FRelayRun::Offer(AField& F){
 if(Step!=EStep::Hidden||F.Practice||F.HasBoss||F.P->BeaconWave!=F.P->Wave||F.P->RouteRewardWave==F.P->Wave)return;
 Stops=FluxObjectiveSites(F.GetWorld());
 const int Origin=Stops.IndexOfByPredicate([&](const FVector& Point){return FVector::DistSquared2D(F.LineOps.Site,Point)<64.*64.;});
 Path=TempestRoutes::Pick(Stops,F.LayoutSeed,Origin);
 if(!Path.Valid())return;
 Limit=FMath::CeilToFloat(Path.Seconds)+(F.P->Wave<=3?6.f:0.f)+(F.Anomaly==2?5.f:0.f);
 Step=EStep::Offer;Refresh(F);
}
void FRelayRun::Stop(AField& F){
 Step=EStep::Offer;Hold=Clock=0;Branch=INDEX_NONE;
 Refresh(F);
}
bool FRelayRun::ChartInput(AField& F,bool Accept,bool Abandon){
 if(Running()&&Abandon){
  Stop(F);F.Message(FluxCourier::LastObjective(F)?TEXT("RELAY RUN   /   ENDED"):TEXT("RELAY RUN   /   ABANDONED"),12);return true;
 }
 if(Step!=EStep::Offer||!Accept||!Inside(F,Path.Start))return false;
 F.LineOps.Rewards=0;Clock=Limit;Step=EStep::Fork;Hold=0;Refresh(F);
 F.Message(Path.Alternate<0?TEXT("RUN   /   HEAD FOR THE TRIANGLE"):TEXT("RUN   /   CHOOSE A GATE"),32);
 F.LineOps.Feedback(F,.33f,.075f);return true;
}
void FRelayRun::Tick(AField& F,float Dt){
 Banner=FMath::Max(Banner-Dt,0.f);
 if(!Visible()||F.HP<=0)return;
 if(F.P->Wave==F.P->RouteRewardWave||F.Practice||F.HasBoss){Reset(F);return;}
 if(!Running())return;
 const float Then=Clock;Clock-=Dt;
 if(Clock<=0){
  Stop(F);F.Message(FluxCourier::LastObjective(F)?TEXT("RELAY RUN   /   TIME UP"):TEXT("TIME UP   /   RETRY AT START"),12);return;
 }
 if(FMath::CeilToInt(Then)!=FMath::CeilToInt(Clock)&&Clock<=5){
  F.LineOps.Feedback(F,.38f,.06f);FluxSound(F.GetWorld(),32);
 }
 const int Target=Step==EStep::Finish?Path.Finish:Inside(F,Path.Via)?Path.Via:Path.Alternate;
 if(!Inside(F,Target)){
  Hold=0;
  if(Step==EStep::Fork)Branch=INDEX_NONE;
  return;
 }
 if(Step==EStep::Fork)Branch=Target;
 Hold+=Dt;
 if(Hold<FluxCourier::Dwell)return;
 Hold=0;
 const FVector At=Stops[Target]+FVector(0,0,21);
 F.Flare(At,FLinearColor(.31f,1.6f,1.12f),173,.32f,1,2.3f,true);
 F.Burst(At,13,true);
 if(Step==EStep::Fork){
  Step=EStep::Finish;Refresh(F);F.Message(TEXT("GATE LINKED   /   FIND THE STAR"),32);
  F.LineOps.Feedback(F,.34f,.08f);return;
 }
 RemovePads();Step=EStep::Won;
 const int32 BeforeAward=F.P->TempestDraft().Sparks;
 if(!F.P->GrantRouteReward(F.Practice))return;
 Credited=F.P->TempestDraft().Sparks-BeforeAward;
 F.SavePending=true;Banner=4.2f;
 F.LineOps.Feedback(F,.48f,.12f,true);FluxSound(F.GetWorld(),27);
}

void FRelayRun::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const{
 using namespace FluxCourier;
 if(!Visible()&&Banner<=0)return;
 if(F.LineOps.Rewards>0)return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){HUD->DrawRect(Tint,X*U,Y*U,W*U,H*U);};
 auto Label=[&](FString Text,float X,float Y,FLinearColor Tint,bool Center=false){FluxText(Canvas,Text,X*U,Y*U,15.5f*U,Tint,Center);};
 const float Top=F.Anomaly?215:181;
 if(Banner>0){
  Box(30,Top,266,52,Ink);
  Label(FString::Printf(TEXT("LINKED   /   %s"),AwardLabel(Credited)),47,Top+5,Cyan);
  Label(FString::Printf(TEXT("%d RUNS   /   %d HELD"),F.P->RoutesWon,F.P->TempestDraft().Sparks),47,Top+26,Amber);
  return;
 }
 auto Point=[&](int I,int GlyphSize,FLinearColor Color,const TCHAR* Tag,float Y){
  if(!Stops.IsValidIndex(I))return;
  const FVector Where=Stops[I]+FVector(0,0,207);
  Place(HUD,{53,Y+10},GlyphSize,9,Color,U);
  Label(FString(Tag)+TEXT("   ")+Bearing(F,Where),72,Y,Color);
  const FVector Q=HUD->Project(Where);
  const float C=Canvas->SizeX*.5f;
  if(Q.Z<=0||Q.X<99*U||Q.X>Canvas->SizeX-99*U||Q.Y<282*U||Q.Y>Canvas->SizeY-200*U||
      (FMath::Abs(Q.X-C)<85*U&&FMath::Abs(Q.Y-Canvas->SizeY*.5f)<79*U)||
      !Connected(F,F.GetPawnViewLocation(),Where))return;
  Place(HUD,{Q.X/U,Q.Y/U},GlyphSize,14,Color,U);
 };
 if(Step==EStep::Offer){
  Box(30,Top,266,57,Ink);
  const auto* Pay=AwardLabel(Tempest::PreviewGrant(F.P->TempestDraft(),2));
  Label(Inside(F,Path.Start)?FString(TEXT("MAP   /   A OR ENTER TO START")):
      FString::Printf(TEXT("RELAY RUN   /   %s"),Pay),47,Top+6,Grey);
  Point(Path.Start,6,Cyan,TEXT("START"),Top+29);return;
 }
 const FLinearColor TimeTint=Clock<=5?FLinearColor(1,.24f,.09f):Grey;
 const float Height=Step==EStep::Fork?94:69;
 Box(30,Top,266,Height,Ink);
 Label(FString::Printf(TEXT("GATE  %d / 3         %.1fs"),Step==EStep::Fork?2:3,Clock),46,Top+5,TimeTint);
 Box(47,Top+27,227,3,FLinearColor(.1f,.21f,.24f));Box(47,Top+27,227*Clock/Limit,3,TimeTint);
 if(Step==EStep::Fork){
  Point(Path.Via,3,Cyan,TEXT("A"),Top+35);
  Point(Path.Alternate,4,Amber,TEXT("B"),Top+58);
 }else Point(Path.Finish,5,Cyan,TEXT("FINISH"),Top+35);
 if(Hold>0)Box(47,Top+Height-6,227*Hold/Dwell,4,Cyan);
}
void FRelayRun::DrawChart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const{
 using namespace FluxCourier;
 if(!Visible())return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f),C=.5f*Canvas->SizeX/U,M=.5f*Canvas->SizeY/U;
 const float K=548.f/(FluxWorldHalf*2.f);
 auto At=[&](int I){return FVector2D(C+220+Stops[I].Y*K,M-Stops[I].X*K);};
 auto Connect=[&](int A,int B,FLinearColor Color){
  const FVector2D Start=At(A),Dir=At(B)-Start;
  const int Steps=FMath::Clamp(FMath::RoundToInt(Dir.Size()/13.),3,48);
  Color.A=.7f;
  for(int I=1;I<Steps-1;I++){
   FVector2D P=Start+Dir*(double(I)/Steps),Q=Start+Dir*((I+.65)/Steps);
   HUD->DrawLine(U*P.X,U*P.Y,U*Q.X,U*Q.Y,Color,2*U);
  }
 };
 auto Label=[&](FString T,float Y,FLinearColor Tint){FluxText(Canvas,T,(C-514)*U,(M+Y)*U,17*U,Tint,false);};
 auto Road=[&](int I,int Figure,FLinearColor Tint){
  if(!Stops.IsValidIndex(I)||(Step==EStep::Finish&&I!=Branch))return;
  if(Running()&&!F.Guideway.Classic&&F.Guideway.Mode!=FBreadcrumbs::EFocus::Off&&F.Guideway.Path.Legs.Num()>1)
  {
   Place(HUD,At(I),Figure,13,Tint,U);return;
  }
  if(Step!=EStep::Finish)Connect(Path.Start,I,Tint);
  Connect(I,Path.Finish,Tint);Place(HUD,At(I),Figure,13,Tint,U);
 };
 Road(Path.Via,3,Cyan);Road(Path.Alternate,4,Amber);
 Place(HUD,At(Path.Start),6,13,Cyan,U);Place(HUD,At(Path.Finish),5,15,Grey,U);
 const auto* Pay=AwardLabel(Tempest::PreviewGrant(F.P->TempestDraft(),2));
 Label(FString::Printf(TEXT("RELAY RUN   /   %.0fs   /   %s"),Running()?Clock:Limit,Pay),128,Cyan);
 Label(Step==EStep::Offer?(Path.Alternate<0?TEXT("Start at the hexagon. Reach A."):TEXT("Start at the hexagon. Choose A or B.")):Step==EStep::Fork?(Path.Alternate<0?TEXT("Reach the triangle. Hold 0.5s."):TEXT("Reach the triangle or square. Hold 0.5s.")):TEXT("Hold the star for 0.5s to finish."),159,Grey);
 if(Running())Label(LastObjective(F)?TEXT("X / R    Abandon and finish sector"):
     TEXT("X / R    Abandon and retry later"),199,Amber);
 else if(Inside(F,Path.Start))Label(TEXT("A / ENTER    Start the clock"),199,Amber);
 else Label(FString(TEXT("Start    /    "))+Bearing(F,Stops[Path.Start]),199,Amber);
}
