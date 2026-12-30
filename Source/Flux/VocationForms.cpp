#include "VocationCast.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

float FPathCast::Guard(AField& F)
{
 if(!Up)return 1;
 if(Form()==EForm::Ward&&FVector::DistSquared(Origin,F.GetActorLocation())<FMath::Square(double(Art().Radius))&&
  F.Calling.Visible(F,F.GetActorLocation(),Origin)){
  ++Blocks;Signal=.23f;
  if(GuardTime<=0){
   GuardTime=.4f;Ring(F,Origin,Art().Radius*.64f,6);
  }
  return Tone()==ETone::Steel?.54f:.68f;
 }
 if(Form()!=EForm::Retaliate||Count>=Art().Count||GuardTime>0)return 1;
 ++Blocks;++Deflect;
 GuardTime=.32f;
 Fire(F,Count++);Next=Elapsed+FMath::Max(.45f,(Art().Span-Elapsed)/(Art().Count-Count+.56f));
 if(Hits>0)Trigger(F,EBeat::Impact);
 return Plan.Icon==54?.22f:.44f;
}
void FPathCast::Travel(AField& F,float Dt,float Was)
{
 const auto Here=F.GetActorLocation();
 const auto UpAxis=FVector::UpVector;
 if(Form()==EForm::Evade||Form()==EForm::Recall){
  const bool Return=Form()==EForm::Recall;
  if(Return&&!Dismiss)return;
  const float Distance=Return?float(FVector::Dist2D(Origin,Here)):Art().Reach;
  const FVector Delta=Return?(Origin-Here).GetSafeNormal2D():Course;
  if((Return&&(Distance>Art().Reach||Distance<55||FMath::Abs(Origin.Z-Here.Z)>90.||!F.Calling.Visible(F,Here,Origin)))||
    F.Slip.Traveling()||F.Slip.IsTethered()||F.Mobility.Launch||F.Mobility.Airborne||F.Mobility.Deployed()){
   Dismiss=false;return;
  }
  const float TargetDistance=Return?Distance:Distance*FMath::SmoothStep(0.f,.29f,Elapsed);
  float Step=Return?Distance:TargetDistance-Stride;
  if(!Return&&Was>.29f)return;
  for(int I=0;Step>.05f&&I<42;++I){
   const float Move=FMath::Min(38.f,Step);
   const auto Current=F.GetActorLocation();
   const auto Ground=F.Nav.OnFloor(Current),End=F.Nav.OnFloor(Current+Delta*Move);
   if(!F.Nav.Walkable(End)||FMath::Abs(End.Z-Ground.Z)>27||!F.Calling.Visible(F,Current,Current+Delta*Move))break;
   FHitResult Contact;
   F.AddActorWorldOffset(Delta*Move,true,&Contact);
   Step-=Move;
   if(Contact.bBlockingHit)break;
  }
  if(Return){
   // A blocked first sweep must leave the anchor available for a retry.
   if(FVector::DistSquared2D(Here,F.GetActorLocation())<9.)return;
   Link(F,Here,F.GetActorLocation(),2.f);Impact(F,F.GetActorLocation(),.66f);
   F.Evade=FMath::Max(F.Evade,.15f);Dismiss=false;Stride=1.f;
   if(Armed())Recast(F);
  }else Stride=TargetDistance;
  return;
 }
 if(Form()==EForm::Summon){
  int I=F.Calling.Find(Lock,F);
  if(I<0||FVector::DistSquared(Here,F.Bots[I].Pos)>FMath::Square(double(Art().Reach)))
   I=Pick(F,Here,Art().Reach);
  const auto Focus=I<0?Here+Forward*312.:F.Bots[I].Pos;
  const bool Air=Plan.Icon==5||Plan.Icon==31;
  const auto Base=Plan.Icon==5?Here+Forward*246.:Focus;
  const auto Offset=Forward.RotateAngleAxis(Elapsed*(Air?131.:53.)+92.,UpAxis)*(Air?213.:156.);
  const auto Goal=F.Nav.OnFloor(Base+Offset);
  const auto Direction=(Goal-Post).GetSafeNormal2D();
  const auto NextP=F.Nav.OnFloor(Post+Direction*FMath::Min(double(Dt)*(Air?1050.:713.),FVector::Dist2D(Goal,Post)));
  const double Lift=Air?(Plan.Icon==5?171.:145.)+FMath::Sin(Elapsed*4.8)*52.:0.;
  const FVector NewPoint=NextP+UpAxis*(Lift+8.);
  if(F.Nav.Walkable(NextP)&&F.Calling.Visible(F,Post+UpAxis*48.,NewPoint+UpAxis*48.)){
   Stride=float(FMath::Clamp(FVector::Dist2D(NewPoint,Post)/FMath::Max(.1,double(Dt)*750.),0.,1.));
   Post=NewPoint;
  }else Stride=0;
  if(I>=0){Target=Wildhunt::Body(F.Bots[I]);Lock=F.Bots[I].Actor;}
 }
 if(Form()==EForm::Orbit)
  Post=Here+Side.RotateAngleAxis(Elapsed*227.,UpAxis)*184.+UpAxis*(34.+FMath::Sin(5.*Elapsed)*35.);
}
void FPathCast::Fire(AField& F,int Part)
{
 using FormType=EForm;
 const auto& D=Art();
 const auto Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
 const auto Axis=F.GetControlRotation().Vector(),UpAxis=FVector::UpVector;
 const int ID=Plan.Icon;
 const FVector Hand=Eye+Axis*107.-F.Eye->GetRightVector()*41.-UpAxis*38.;
 FGrant Buff=Status();
 Signal=.23f;Wind=.19f;++Fired;++Discharges;
 const auto Fixed=Seat+UpAxis*66.;
 const float Scale=D.Scale;
 FVector PointHit=Last;
 bool Flash=false;
 auto Shoot=[&](int I,FVector From,float Strength,bool Draw=true){
  if(!Touch(F,I,From,Strength,Buff,Draw))return false;
  PointHit=Last;Flash=true;return true;
 };
 auto Wave=[&](FVector At,float Radius,float Factor,float Facing=-1.f){
  Burst(F,At,Radius,Factor,Buff,Facing);PointHit=At;Flash=true;
 };
 switch(Form()){
 case FormType::Volley:{
  // Track live aim so the player can sweep a firing lane across a crowd.
  const int I=Pick(F,Eye,D.Reach,{},true);
  if(!Shoot(I,Eye,Scale,false))Link(F,Hand,Eye+Axis*D.Reach);
  else{
   Link(F,Hand,Last,ID==30?1.7f:1.15f);
   if(ID==45&&Part%2)Burst(F,Last,194,Scale*.26f,Buff,-1,3);
   if(ID==30)Beam(F,Last,Last+Axis*339.,Scale*.21f,Buff,73,2);
  }
  break;
 }
 case FormType::Ricochet:{
  const auto From=Part?Last:Eye;
  int I=Pick(F,From,Part?D.Radius:D.Reach,Prior,Part==0);
  if(I<0)I=Pick(F,Eye,D.Reach,Prior);
  if(I<0)I=Pick(F,Eye,D.Reach);
  const bool Return=I>=0&&!F.Calling.Visible(F,From,Wildhunt::Body(F.Bots[I]),F.Bots[I].Actor);
  if(!Shoot(I,Return?Eye:From,Scale))Link(F,Hand,Aim);
  break;
 }
 case FormType::Summon:case FormType::Turret:{
  const bool Summon=Form()==EForm::Summon;
  const bool Air=ID==5||ID==31;
  const FVector From=Post+UpAxis*(Air?9.:Summon?61.:ID==27?127.:103.);
  const int I=Pick(F,From,D.Reach,Part%3==2?Prior:FTarget{});
  if(!Shoot(I,From,Scale))Shoot(Pick(F,From,D.Reach),From,Scale);
  if(ID==5){F.Calling.Recover(F,.016f);Link(F,From,Here+UpAxis*7.,.7f);}
  if(ID==16&&Part%2==1)Link(F,From+Side*13.,Last,1.22f);
  if(ID==53&&Flash)Burst(F,Last,193,Scale*.19f,Buff,-1,3);
  if(ID==25&&Flash){Buff.Impulse=-.49f;Burst(F,Last,187,0,Buff);}
  break;
 }
 case FormType::Ward:{
  if(FVector::DistSquared(Here,Origin)<FMath::Square(double(D.Radius))&&F.Calling.Visible(F,Here,Origin))
   F.Calling.Recover(F,0,ID==28?.115f:.078f);
  Wave(Fixed,D.Radius,Scale);
  Ring(F,Fixed,D.Radius);break;
 }
 case FormType::Evade:{
  const auto Source=Part==0?Origin:Here;
  const auto Dir=(Here-Trail).GetSafeNormal2D();
  if(Part==1&&FVector::Dist2D(Trail,Here)>60.)Beam(F,Trail,Here,Scale*.53f,Buff,D.Radius*.61f);
  if(ID==55)Shoot(Pick(F,Eye,1950,{},true),Eye,Scale);
  Wave(Source,D.Radius,Scale);
  Link(F,Source-Side*79.,Source+Side*79.+(Dir.IsNearlyZero()?Course:Dir)*96.);
  Trail=Here;break;
 }
 case FormType::Orbit:{
  const auto From=Part?Post:Here+Side*107.;
  const FVector OriginRay=F.Calling.Visible(F,Here,From)?From:Here;
  const int I=Pick(F,OriginRay,D.Reach);
  if(!Shoot(I,OriginRay,Scale))Link(F,OriginRay,Hand);
  Ring(F,Here,185,6,Elapsed*227,121);
  if(ID==10)F.Calling.Recover(F,0,.063f);
  break;
 }
 case FormType::Retaliate:{
  const bool Answer=GuardTime>0;
  const int I=Pick(F,Eye,D.Reach,{},true);
  const float Response=Scale*(Answer?1.41f:.74f);
  const auto To=I>=0?I:Pick(F,Eye,D.Reach);
  if(Shoot(To,Eye,Response,false))Link(F,Hand,Last,1.56f);
  else Link(F,Hand,Aim);
  if(Answer)Burst(F,Here,D.Radius,Scale*.36f,Buff);
  break;
 }
 case FormType::Bombard:{
  const auto Base=Spots[FMath::Clamp(Part,0,4)]+UpAxis*63.;
  FVector Top=Base+UpAxis*970.-Forward*133.;
  FHitResult Roof;
  if(F.GetWorld()->LineTraceSingleByChannel(Roof,Base,Top,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
   Top=Roof.ImpactPoint-UpAxis*11.;
  Link(F,Top,Base,2.3f);
  Wave(Base,D.Radius,Scale);Ring(F,Base,D.Radius*.82f);break;
 }
 case FormType::Field:{
  if(ID==39&&FVector::DistSquared(Here,Fixed)<FMath::Square(double(D.Radius))&&F.Calling.Visible(F,Here,Fixed))
   F.Calling.Recover(F,.024f);
  if(ID==8)Buff.Impulse=-.82f;
  if(ID==56)Buff.Stun=.24f;
  Wave(Fixed,D.Radius,Scale);break;
 }
 case FormType::Spiral:{
  const auto Orbit=Forward.RotateAngleAxis(137.5*Part,UpAxis)*(D.Radius*(.16+.56*Part/D.Count));
  auto Center=Fixed+Orbit;
  if(!F.Calling.Visible(F,Fixed,Center))Center=Fixed;
  Link(F,Part?Trail:Fixed,Center,1.36f);
  Wave(Center,D.Radius*.84f,Scale);Trail=Center;break;
 }
 case FormType::Mines:{
  const auto Mine=Spots[FMath::Clamp(Part,0,4)]+UpAxis*47.;
  Wave(Mine,D.Radius,Scale);
  Ring(F,Mine,D.Radius*.62f,6);break;
 }
 case FormType::Gate:{
  const auto Right=Side*D.Radius*.71;
  const auto Base=Fixed+UpAxis*(21+59*FMath::Sin(Part*2.5));
  const auto Ray=Part%2?Right:-Right;
  const auto A=Base-Ray,B=Base+Ray;
  if(F.Calling.Visible(F,Base,A))Beam(F,A,B,Scale,Buff,D.Radius*.56f);
  else Beam(F,Base,B,Scale,Buff,D.Radius*.56f);
  PointHit=Base;Flash=true;break;
 }
 case FormType::Blade:{
  const auto Center=Here+Axis.GetSafeNormal2D()*72.;
  const float Arc=ID==21?216.f:ID==20?96.f:151.f;
  Wave(Center,D.Reach,Scale,FMath::Cos(FMath::DegreesToRadians(Arc*.5f)));
  const float Heading=float(Axis.Rotation().Yaw-Forward.Rotation().Yaw);
  Ring(F,Center,D.Reach*.71f,9,Heading-Arc*.5f,Arc);
  if(ID==52)Ring(F,Center+UpAxis*44.,D.Reach*.57f,8,Heading-Arc*.5f,Arc);
  if(ID==11)Link(F,Center+UpAxis*231.,Center+Forward*191.-UpAxis*42.,2.17f);
  break;
 }
 case FormType::Trap:{
  Buff.Stun=FMath::Max(.87f,Buff.Stun);
  Wave(Fixed,D.Radius,Scale);
  for(int N=-1;N<=1;++N){
   const auto V=Fixed+Forward*(N*D.Radius*.45);
   if(F.Calling.Visible(F,V-Side*D.Radius,V+Side*D.Radius))Link(F,V-Side*D.Radius,V+Side*D.Radius);
  }
  break;
 }
 case FormType::Shatter:{
  const float R=D.Radius*(.56f+.44f*(Part+1)/D.Count);
  Wave(Fixed,R,Scale*(Part==D.Count-1?1.32f:1.f));
  for(int J=0;J<6;++J){
   const auto To=Fixed+Forward.RotateAngleAxis(60.*J+Part*19.,UpAxis)*R+UpAxis*(J%2?88.:13.);
   if(F.Calling.Visible(F,Fixed,To))Link(F,Fixed,To);
  }
  break;
 }
 case FormType::Tether:{
  int I=F.Calling.Find(Lock,F);
  if(I<0||FVector::DistSquared(F.Bots[I].Pos,Here)>FMath::Square(double(D.Reach))||
     !F.Calling.Visible(F,Eye,Wildhunt::Body(F.Bots[I]),F.Bots[I].Actor))I=Pick(F,Eye,D.Reach);
  if(Shoot(I,Eye,Scale,false)){
   Lock=F.Bots[I].Actor;const auto Focus=Last;Link(F,Hand,Focus,1.25f);
   const int J=Pick(F,Focus,D.Radius,Lock);
   if(J>=0&&ID!=3)Touch(F,J,Focus,Scale*.52f,Buff);
   if(ID==47&&F.Pets.Playing(F))Link(F,F.Pets.Source(F),Focus,.8f);
  }else Link(F,Hand,Aim);
  break;
 }
 case FormType::Recall:{
  if(!Shoot(Pick(F,Origin,D.Reach),Origin,Scale))
   Ring(F,Origin,D.Radius*.52f,8);
  Link(F,Here,Origin,.92f);break;
 }
 default:break;
 }
 if(Flash)Impact(F,PointHit);
}
