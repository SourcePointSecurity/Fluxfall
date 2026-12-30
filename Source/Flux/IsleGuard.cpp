#include "IsleRun.h"
#include "IsleSockets.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact {bool Path(AField* F,FVector A,FVector B);}
namespace BrassIsles
{
 struct FJoint
 {
  TWeakObjectPtr<USceneComponent> Socket;
  TWeakObjectPtr<UMaterialInstanceDynamic> Jewel;
 };
 struct FRig
 {
  TArray<FJoint> Bones;
  int Kind=0,Cast=-1,Phase=0,Spent=0,Progress=0;
  float Time=0,Gait=0,Threat=0,Alarm=0;
  bool Valid(int Index)const{return Bones.IsValidIndex(Index)&&Bones[Index].Socket.IsValid();}
  FVector Point(const FHostile& B,int Index,const FVector& Local)const
  {
   return Valid(Index)?Bones[Index].Socket->GetComponentTransform().TransformPosition(Local):B.At(107);
  }
 };
 // Each lens follows its animated socket. A hidden or destroyed joint falls
 // back to the torso rather than a point at the origin of the level.
 Wildhunt::FBodySample Sample(const FHostile& B,int Index)
 {
  if(!B.Island||Index<0||Index>=8)return {B.At(105),28.f*B.Scale,false};
  struct FSphere {int Joint;float X,Y,Z,Radius;};
  constexpr FSphere Sites[3][8]={
   {{0,-63,0,2,36},{0,-20,0,1,39},{1,10,0,8,32},{2,14,0,4,27},
    {6,0,0,-21,22},{8,0,0,-21,22},{10,0,0,-21,22},{12,0,0,-21,22}},
   {{0,-31,0,-10,48},{0,14,0,-16,46},{1,0,0,23,46},{2,19,0,4,34},
    {4,32,0,1,31},{7,32,0,1,31},{0,2,-47,-13,34},{0,2,47,-13,34}},
   {{0,-60,0,0,31},{0,-14,0,0,44},{1,9,0,7,31},{2,17,0,4,32},
    {12,0,37,23,25},{16,0,-37,23,25},{4,-17,0,0,26},{6,-14,0,0,22}}
  };
  const auto& R=*B.Island;
  const auto& T=Sites[R.Kind][Index];
  return {R.Point(B,T.Joint,FVector(T.X,T.Y,T.Z)),T.Radius*B.Scale,Index==3};
 }
 static FLinearColor Tint(int K)
 {
  return K==Hart?FLinearColor(.06f,1,.64f):K==Crab?FLinearColor(1,.22f,.024f):FLinearColor(.11f,.69f,1);
 }
 static int Sound(int Kind,int Event){return 1460+Kind*4+Event;}
 static void Flash(AField& F,FHostile& B,int K,float Radius)
 {
  const FVector Site=Sample(B,3).Center;
  const float Gain=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
  if(Gain>.05f)F.Flare(Site,Tint(K)*(.95f+1.25f*Gain),Radius*Gain,.22f,1,1.9f);
  if(F.Tune[6]>.5f)F.Burst(Site,9,K!=Crab);
 }
 FString FRun::Boss()const{return Active()?FString(ANSI_TO_TCHAR(Names[Kind()])):FString();}
 bool FRun::Recruit(AField& F,FHostile& B)
 {
  if(!Active()||F.BossPending||Engaged||!B.Principal()||B.Type!=F.BossType||B.Type!=Body[Kind()]||!B.Actor)return false;
  const int K=Kind();
  auto R=MakeShared<FRig>();
  R->Kind=K;
  R->Bones.Reserve(Sizes[K]);
  auto* Root=B.Actor->GetRootComponent();
  if(!Root)return false;
  // Build as a temporary subtree. A failed asset read falls through to
  // the standard enemy, without leaving a partial body in the arena.
  TArray<USceneComponent*> Built;
  for(int J=0;J<Sizes[K];++J){
   const auto& Part=Parts[K][J];
   auto* Node=NewObject<USceneComponent>(B.Actor);
   Node->SetupAttachment(Part.Parent<0?Root:R->Bones[Part.Parent].Socket.Get());
   Node->RegisterComponent();Built.Add(Node);
   auto* Skin=NewObject<UProceduralMeshComponent>(B.Actor);
   Skin->SetupAttachment(Node);
   Skin->SetRelativeScale3D(FVector(Part.Size,Part.Mirror?-Part.Size:Part.Size,Part.Size));
   auto* Light=RailArt::Load(Skin,FString(ANSI_TO_TCHAR(Part.Model)),Tint(K)*1.6f,0,true);
   if(!Skin->GetNumSections()){
    Skin->DestroyComponent();
    for(int N=Built.Num()-1;N>=0;--N)Built[N]->DestroyComponent();
    return false;
   }
   Skin->RegisterComponent();Built.Add(Skin);
   R->Bones.Add({Node,Light});
  }
  Engaged=true;
  B.Island=R;B.Attack=1.63f;
  B.Scale=K==Crab?1.59f:K==Hart?1.76f:1.68f;
  B.Actor->SetActorScale3D(FVector(B.Scale));
  B.Lift=K==Drake?148:0;
  B.HP=B.Max=B.Max*(K==Drake?1.69f:K==Hart?1.79f:1.93f);
  B.Core=R->Bones[2].Socket.Get();
  Animate(F,B,0,0);
  FluxWorldSound(F.GetWorld(),Sound(K,0),B.At(125),.65f,7200);
  return true;
 }
 FString FRun::Status(const FHostile& B)const
 {
  if(!B.Island||!Active())return {};
  const auto& R=*B.Island;
  if(B.Exposure>0)return FString::Printf(TEXT("Broken   /   +25%% damage   /   %.1f s"),B.Exposure);
  if(B.Wind>0&&R.Cast>=0){
   if(!(R.Spent&(1<<R.Phase)))return FString::Printf(TEXT("%s   /   Hit the lens  %d / 2"),ANSI_TO_TCHAR(Tells[R.Cast]),R.Progress);
   constexpr const char* Dodge[]={"Slip between the rays","Dodge the marked line","Step inside the ring",
     "Stay between claws","Change direction","Leave the center","Clear the storm line","Dodge sideways","Move across the wind"};
   return FString::Printf(TEXT("%s   /   %s"),ANSI_TO_TCHAR(Tells[R.Cast]),ANSI_TO_TCHAR(Dodge[R.Cast]));
  }
  return FString::Printf(TEXT("Phase %d / 3    /    %d breaks    /    %s"),Stage(R.Kind,B.HP/B.Max)+1,Breaks,
     (R.Spent&(1<<Stage(R.Kind,B.HP/B.Max)))?TEXT("Watch the next tell"):TEXT("Break during charge"));
 }
 void FRun::WindUp(AField& F,FHostile& B)
 {
  if(!B.Island)return;
  auto& R=*B.Island;
  R.Phase=Stage(R.Kind,B.HP/B.Max);
  R.Cast=Pattern(R.Kind,B.Pattern,R.Phase);
  R.Threat=R.Alarm=0;R.Progress=0;
  B.Wind=B.WindMax=FMath::Max(B.WindMax,Wind(R.Cast,R.Phase));
  FluxWorldSound(F.GetWorld(),Sound(R.Kind,1),Sample(B,3).Center,.56f,6800);
 }
 void FRun::Enrage(AField& F,FHostile& B)
 {
  // No extra unsignalled attack on a health threshold.
  if(B.Island){Flash(F,B,B.Island->Kind,156);B.Lane=-B.Lane;}
 }
 void FRun::Wound(AField& F,FHostile& B,float Lost,bool Critical)
 {
  if(!B.Island||Lost<=0||!FMath::IsFinite(Lost))return;
  auto& R=*B.Island;
  if(B.HP<=0){
   Defeated=true;
   FluxWorldSound(F.GetWorld(),Sound(R.Kind,3),B.At(109),.68f,7200);
   Flash(F,B,R.Kind,250);
   return;
  }
  if(B.Wind<=0||R.Cast<0||(R.Spent&(1<<R.Phase)))return;
  // Precision twice, or ~5 percent damage from a blade, pet or spell.
  // One interruption per phase. The next pattern proceeds even on a break.
  R.Threat+=Lost/B.Max;
  R.Progress+=Critical?1:0;
  if(R.Progress<2&&R.Threat<.05f)return;
  R.Spent|=1<<R.Phase;Breaks++;R.Cast=-1;
  B.Wind=B.Readiness=0;B.Stun=.74f;B.Exposure=2.42f;B.Attack=2.59f;B.Pattern++;
  FluxWorldSound(F.GetWorld(),Sound(R.Kind,3),B.At(106),.52f,6600);
  Flash(F,B,R.Kind,177);
 }
 void FRun::Fire(AField& F,FHostile& B)
 {
  if(!B.Island)return;
  auto& R=*B.Island;
  const int Action=R.Cast,Phase=R.Phase,K=R.Kind;
  if(Action<0){B.Attack=1.4f;return;}
  ++Shots;++B.Pattern;
  R.Cast=-1;B.Strike=.34f;B.Attack=(K==Crab?2.19f:1.88f)-.18f*Phase;
  const FVector Mouth=Sample(B,3).Center;
  const FVector Aim=B.Lock;
  const FVector Front=(Aim-B.Pos).GetSafeNormal2D();
  const FVector Across(-Front.Y,Front.X,0);
  const FVector Center=B.At(118);
  const FVector From=FluxContact::Path(&F,Center,Mouth)?Mouth:Center;
  FluxWorldSound(F.GetWorld(),Sound(K,2),From,.62f,7100);
  Flash(F,B,K,125);
  if(Front.IsNearlyZero()||!FluxContact::Path(&F,From,Aim))return;
  auto Pool=[&](FVector P,float Radius,float Delay,float Power){
   if(F.Zones.Num()>=42||!F.Nav.Walkable(P)||!FluxContact::Path(&F,Aim,P)||!FluxContact::Path(&F,From,P))return;
   F.Zone(P,Radius,Power,Delay);
   if(K!=Hart&&!F.Zones.IsEmpty())F.Zones.Last().Element=K==Crab?Sunforge::EMark::Fire:Sunforge::EMark::Storm;
  };
  auto Ray=[&](const FVector& Origin,FVector Mark,float Speed,float Force){
   if(F.Bolts.Num()>=68||!FluxContact::Path(&F,From,Origin))return;
   F.Bolt(Origin,Mark,Speed,Force);
   // FVolley::Thunder belongs to pursuit encounters. Their cleanup
   // discards every tagged shot while the pursuing pack is absent.
   if(K==Drake&&F.Tune[6]>.5f){
    const FVector Forward=(Mark-Origin).GetSafeNormal();
    F.TraceLight(Origin,Origin+Forward*87.,1,3.8f,.16f);
   }
  };
  switch(Action){
   case 0:{
    const double Range=FMath::Max(880.,FVector::Dist2D(From,Aim));
    const int N=2+Phase;
    for(int I=-N;I<=N;++I)Ray(From,Aim+Across*(I*Range*.171),810+44*Phase,13);
    break;
   }
   case 1:
    for(int I=-1;I<=1+Phase;++I)Pool(Aim+Front*(370*I),175,1.08f+.14f*(I+1),19);
    break;
   case 2:
    for(int I=0;I<6;++I)Pool(Aim+Front.RotateAngleAxis(60*I+22*Phase,FVector::UpVector)*420,156,.96f+I*.102f,16);
    if(Phase)Ray(From,Aim,830,13);
    break;
   case 3:
    for(int S:{-1,1}){
     Pool(Aim+Across*(S*352),242,1.12f,24);
     Ray(From+Across*(S*96.),Aim+Across*(S*132.),610+70*Phase,12);
    }
    break;
   case 4:
    for(int I=-1;I<=2+Phase;++I)Pool(Aim+Across*(B.Lane*I*322),153,.89f+.19f*(I+1),18);
    break;
   case 5:
    Pool(Aim,260,1.14f,24);
    for(int I=0;I<4+Phase;++I)Pool(Aim+Front.RotateAngleAxis(360.*I/(4+Phase),FVector::UpVector)*563,193,1.78f,18);
    break;
   case 6:
    for(int I=-2;I<=2;++I)Ray(From+Across*(I*107.),Aim+Across*(I*182.),895-42*FMath::Abs(I),12);
    if(Phase)Pool(Aim,167,1.16f,17);
    break;
   case 7:
    if(FluxContact::Path(&F,B.At(110),Aim))B.Dash=.44f+.065f*Phase;
    Pool(Aim,222,1.06f,21);
    break;
   case 8:
    for(int S:{-1,1})for(int I=0;I<2+Phase;++I){
     Ray(From+Across*(S*(121.+I*41.)),Aim+Across*(165*S*I),1050-127*I,11);
    }
    break;
   default:break;
  }
 }
 void FRun::Animate(AField& F,FHostile& B,float Dt,float Speed)
 {
  if(!B.Island||!IsValid(B.Actor))return;
  auto& R=*B.Island;
  const int K=R.Kind;
  const bool Motion=F.Tune[6]>.5f;
  B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/219.f,0.f,1.f),Dt,9);
  R.Time+=Dt;R.Gait+=Dt*Speed*.044f/FMath::Max(.8f,B.Scale);
  const float A=R.Time*(Motion?3.35f:1.35f),Breathe=FMath::Sin(2*A);
  const float Charge=B.Wind>0&&B.WindMax>0?FMath::SmoothStep(0.f,1.f,1.f-B.Wind/B.WindMax):0;
  const float Snap=FMath::SmoothStep(.0f,.34f,B.Strike);
  const float Broken=FMath::SmoothStep(0.f,.5f,B.Exposure);
  const float Gain=FluxOutput::Signal(F.OutputCab.Applied.Flash);
  const float Angle=((B.Wind>0||B.Dash>0?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw;
  B.Turn=Dt>0?FMath::FixedTurn(B.Turn,Angle,Dt*(B.Stun>0?61:305)):Angle;
  B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
  const FLinearColor Hot=FLinearColor(1,.085f,.033f)*(1.35f+Gain);
  const FLinearColor Cold=Tint(K)*(.97f+Gain*(.35f+.14f*Breathe));
  const FLinearColor Hue=Broken>.05f?FLinearColor(.18f,.7f,1.1f):
    FMath::Lerp(Cold,Hot,FMath::Max(Charge,FMath::Clamp(B.Flash/.14f,0.f,1.f)*Gain));
  for(int J=0;J<Sizes[K];++J){
   if(!R.Valid(J))continue;
   auto& Bone=R.Bones[J];
   const auto& C=Parts[K][J];
   const int Side=C.Mirror?-1:1,I=C.Index;
   float P=C.Pitch,Y=C.Yaw,L=C.Roll,H=C.Z;
   switch(C.Drive){
    case EDrive::Breath:H+=1.2f*Breathe+6*B.Stride*FMath::Abs(FMath::Sin(R.Gait))+3*Charge-5*Broken;break;
    case EDrive::Neck:P+=3*FMath::Sin(A)+14*Charge-20*Snap-15*Broken;Y+=5*FMath::Cos(.46f*A);break;
    case EDrive::Gaze:P+=-4*FMath::Sin(A)-17*Charge+19*Snap-8*Broken;Y-=6*FMath::Cos(.46f*A);break;
    case EDrive::Rake:L+=Side*(-3*FMath::Sin(A)-12*Charge);break;
    case EDrive::Spin:if(K==Hart)L+=R.Time*(Motion?34.f:6.f)+47*Charge;else Y+=R.Time*10+40*Charge;break;
    case EDrive::Trot:case EDrive::Knee:{
     const float Offset=Side*(FMath::Abs(I)==1?1:-1)*FMath::Sin(R.Gait);
     P+=(C.Drive==EDrive::Trot?Offset*23:FMath::Min(Offset,0.f)*17)*B.Stride+2*Breathe;
     break;
    }
    case EDrive::Bellow:H+=2*Breathe+4*Charge-7*Broken;break;
    case EDrive::Reach:P+=6*FMath::Sin(A)-13*Broken;L-=Side*(6*FMath::Sin(A)+Charge*29-Snap*21-Broken*16);break;
    case EDrive::Pinch:P+=8*Breathe+31*Charge-45*Snap;break;
    case EDrive::Snap:P+=-4-6*FMath::Sin(A)-34*Charge+19*Snap;break;
    case EDrive::Scuttle:case EDrive::Hook:{
     const float Foot=R.Gait+I*2.47f;
     L+=Side*(4*FMath::Sin(A)+FMath::Sin(Foot)*B.Stride*12)*(C.Drive==EDrive::Hook?1:-1);
     Y+=Side*8*FMath::Cos(Foot)*B.Stride;
     break;
    }
    case EDrive::Soar:H+=9*Breathe+6*Charge-9*Snap-24*Broken;L+=B.Strafe*4;break;
    case EDrive::Roar:P+=-4+3*FMath::Sin(A)-Charge*28-17*Snap;break;
    case EDrive::Tail:P+=7*FMath::Sin(A*.8f-.46f*I)+3;Y+=10*FMath::Cos(.44f*A-.38f*I);break;
    case EDrive::Fan:L-=Side*(13*FMath::Sin(A)+13*Charge-28*Snap-15*Broken);Y+=Side*7*Breathe;break;
    case EDrive::Feather:L-=Side*(18*FMath::Sin(A-1)+19*Charge-33*Snap);break;
    case EDrive::Grab:P+=-9+9*FMath::Sin(A+FMath::Abs(I))+32*Snap;break;
   }
   Bone.Socket->SetRelativeLocationAndRotation(FVector(C.X,C.Y,H),FRotator(P,Y,L));
   if(auto* Mat=Bone.Jewel.Get())Mat->SetVectorParameterValue(TEXT("Color"),Hue);
  }
  R.Alarm-=Dt;
  if(B.Wind<=0||R.Cast<0||R.Alarm>0)return;
  R.Alarm=.095f;
  const FVector Lens=Sample(B,3).Center;
  // Keep the line of fire and the interrupt target legible at minimum flash.
  const FVector Basis=B.Actor->GetActorRightVector(),Up=FVector::UpVector;
  const float Radius=FMath::Lerp(48.f,18.f,Charge)*B.Scale;
  const bool OpenLens=!(R.Spent&(1<<R.Phase));
  for(int I=0;I<8;I++){
   const float T=(I+.5f)*PI*.25f;
   auto Point=[&](float AngleRad){return Lens+Radius*(Basis*FMath::Cos(AngleRad)+Up*FMath::Sin(AngleRad));};
   F.TraceLight(Point(T),Point(T+.50f),OpenLens?1:0,3.2f,.126f);
  }
  if(!Motion)return;
  for(int S:{-1,1}){
   const FVector Tip=K==Hart?R.Point(B,S>0?3:4,FVector(10,57*S,89)):
    K==Crab?R.Point(B,S>0?7:4,FVector(79,-8*S,12)):R.Point(B,S>0?17:13,FVector(-55,84*S,20));
   for(int N=0;N<3;N++){
    const FVector Offset=Up*FMath::Sin(A*6+N)*26+Basis*S*11*N;
    const FVector V=K==Crab?FVector(-26,0,177+N*24):(Lens-Tip)*.72+Offset;
    F.Particle(Tip+Offset,V,FVector(11,3,3),.25f,K!=Crab);
   }
   if(K==Drake&&Gain>.18f){
    const FVector Mid=(Tip+Lens)*.5+Up*FMath::Sin(9*A)*44.;
    F.TraceLight(Tip,Mid,1,3.f,.09f);F.TraceLight(Mid,Lens,1,3.f,.09f);
   }
  }
 }
}
