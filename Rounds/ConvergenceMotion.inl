namespace FurnacebackVisual{
bool Bind(AField& F,FHostile&){return !F.Scene.Failed;}
bool Full=false;
template<class V> FVector Point(const FHostile& B,V L){
 auto X=FRotator(0,B.Turn,0).Vector(),Y=FVector(-X.Y,X.X,0.);
 return B.At(L.Z)+X*L.X+Y*L.Y;
}
void Pose(AField& F,FHostile& B,float Dt,float Speed){
 if(!Full)return;
 if(B.Pursuit.Kind==1)
 {
  auto X=FRotator(0,B.Turn,0).Vector();
  auto D=(B.Pos-B.Prev).GetSafeNormal2D();
  auto& M=B.Drive;M.Time+=Dt;
  M.State=B.Pursuit;M.Forward=Speed*float(X.X*D.X+X.Y*D.Y);M.Right=Speed*float(X.X*D.Y-X.Y*D.X);
  M.Turn=Dt>.00001&&B.Pursuit.Arrival<.98f?std::clamp(FMath::FindDeltaAngleDegrees(B.Prior,B.Turn)*FurnacebackDrive::Rad*FurnacebackDrive::TurnArc/Dt,-255.f,255.f)*std::clamp(1-Speed/164.f,0.f,1.f):0;
  B.Prior=B.Turn;
  if(B.Pursuit.Tell>0)M.Interrupted=B.Pursuit.Tell;else if(B.Pursuit.Broken<=0)M.Interrupted=0;
  M.MotionScale=F.Tune[6]<.5f?.28f:1.f;
  M.Cycle=FurnacebackDrive::Loop(M.Cycle+Dt*std::min(2.6f,(Speed+std::abs(M.Turn))/FurnacebackDrive::Stride));
  FurnacebackDrive::Frame R;
  FurnacebackDrive::Solve(R,M);
  for(int i=0;i<6;i++)B.Pieces[i]=Point(B,R.Centers[i]);
  for(int i=0;i<3;i++)B.Port[i]=Point(B,R.Tip[i]);
 }
 else{
  RayvoltMotion::FInput I{B.Pursuit,Dt,B.Turn,Speed,float(F.OutputCab.Applied.Flash)*.01f,F.Tune[6]<.5f};
  B.Wings.Step(I);
  auto P=RayvoltMotion::Solve(B.Wings,I);
  for(int i=0;i<6;i++)B.Pieces[i]=Point(B,P.Body(i));
  for(int i=0;i<3;i++)B.Port[i]=Point(B,P.Tip(i));
 }
}
void Release(FHostile&){}
FVector Tip(const FHostile& B,int Side){
 if(Full)return B.Port[Side];
 auto Axis=FRotator(0,B.Turn,0).Vector(),Right=FVector(-Axis.Y,Axis.X,0.);
 const bool Forge=B.Type==13;
 return B.At(Side&&Forge?48.:156.)+Axis*(Forge?82.:91.)+Right*((Forge?42.:110.)*(Side==0?0:Side==1?-1:1));
}
bool Body(const FHostile& B,int I,FVector& At,float& R){
 if(!Full){At=Tip(B,I);R=24;return true;}
 At=B.Pieces[I];R=B.Pursuit.Kind==1?FurnacebackDrive::Radius(I):RayvoltMotion::Targets[I].Radius;
 return true;
}
}
namespace RayvoltVisual {using namespace FurnacebackVisual;}
