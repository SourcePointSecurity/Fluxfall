namespace PetNative
{
struct Dummy{
 FVector Pos;double HP=100;bool Cloaked=false;double Scale=1;
 FVector At(double z)const{return Pos+Lift(z*Scale);}
 bool Boss()const{return Scale>1.;}
};
struct Crowd :World{
 using World::World;
 struct FEnemies{TArray<Dummy> Bots;} F;
 FVector Eye,View;
 // AWARENESS
};
struct Probe{
 int Total=0,Hidden=0,Poses=0;double Peak=0,Carry=0;
 std::vector<double> Loss;
 void Solve(FCourse& D,int Id){
  auto& P=D.Pose;
  ++Poses;
  if(Sky(Id)){
   auto V=SkyPetMotion::Solve(Id,P,float(D.Pitch),float(D.Roll));
   for(int i=0;i<SkyPetMotion::Count(Id);++i){
    auto Q=V.Place(Id,i);assert(std::isfinite(Q.X+Q.Y+Q.Z));
    Carry+=Q.X+Q.Y*.1+Q.Z*.01;
   }
  }else{
   using namespace GroundKinetics;
   GroundKinetics::Frame Z;
   GroundKinetics::Solve(Z,P);
   for(int i=0;i<GroundKinetics::Count(Id);++i){
    auto& J=Z.Parts[i];
    assert(std::isfinite(J.At.X+J.At.Y+J.At.Z+J.Yaw+J.Roll+J.Pitch+J.SX));
    Carry+=J.SX;
   }
   for(int i=0;i<Feet(Id);++i){
     auto& V=Z.Parts[8+i*3];float L=Length(Id,i<2);
     assert((V.Place(L)-Z.Parts[8+i*3+1].At).Len()<.01);
   }
   assert(Z.Tip.Len()>1&&Z.Tip.Len()<175.);
  }
 }
};
constexpr int rates[]={20,24,30,45,60,90,120,144,165,240};
void TestInput(FFluxNav& N,const Obstructions& B){
 int shots=0,Checks=0;
 for(int Id=1;Id<=5;++Id)
 for(int rate:rates)
 for(double fraction:{.68,.80,.94}){
  FSense X;
  FCourse D;
  X.Look={1,0,0};
  double V=0;X.Dt=1./rate;
  bool Rest=false,Walk=false,Wind=false,Hit=false,Far=false,Reset=false;
  bool Shift=false;
  for(int frame=0;frame<rate*6;++frame){
   double t=frame*X.Dt;
   V=Approach(V,t>=1.50&&t<2.92?660.*fraction:0.,2050.*X.Dt);
   X.Floor.X+=V*X.Dt;
   X.Travel={V,0,0};
   X.Wind=float(t>3.2&&t<3.53?(t-3.2)/.33:0.);
   X.Strike=float(Bound(1.-(t-3.53)/.32,0.,1.)*(t>=3.53));
   X.Joy=float(t<4.05?0.:Bound(1.-(t-4.05)/.78,0.,1.));
   X.Focusing=X.Wind+X.Strike>0;
   X.Target={2020,30,111};
   if(!Shift&&t>=4.84){X.Floor.X-=std::min(610.,X.Floor.X+50.);Shift=true;}
   X.Eye=X.Floor+Lift(161.);
   TGround<Crowd> W(N,Id,B);W.F.Bots.Add({{2020,30,0}});W.Eye=X.Eye;W.View=X.Look;
   D.Tick(W,X,Id);
   if(t>=1.22&&t<=1.36){Rest|=D.Shown&&D.Pose.Settle>.87;}
   if(t>=2.45&&t<=2.60){Walk|=D.Shown&&D.Speed>115;}
   if(t>=3.38&&t<=3.50){Wind|=D.Shown&&D.Pose.Wind>.1;}
   if(t>=3.65&&t<=3.76){Hit|=D.Shown&&D.Pose.Strike>0;}
   if(t>=4.89&&t<=4.96)Far|=D.Pose.Low;
   if(t>=5.69&&t<=5.79)Reset|=D.Shown&&!D.Pose.Low;
  }
  ++Checks;
  if(!(Rest&&Walk&&Wind&&Hit&&Far&&Reset)){
   std::cerr<<"input fixture "<<Id<<" hz "<<rate<<" stick "<<fraction<<" flags "<<Rest<<Walk<<Wind<<Hit<<Far<<Reset<<std::endl;
  }else ++shots;
 }
 assert(shots==Checks);
 std::cout<<"Avatar rest/walk/charge/assist/distance/return "<<shots<<"/"<<Checks<<std::endl;
}
void Stress(FFluxNav& N,const Obstructions& B){
 Probe P;
 int checks=0,pivots=0,settled=0,masks=0,obstacles=0;
 auto start=std::chrono::steady_clock::now();
 for(int Id=1;Id<=5;++Id)
 for(int hz:rates)
 for(bool Low:{true,false}){
  FCourse D;FSense X;X.Dt=1./hz;X.Reduced=Low;X.Look=Face(0);X.Floor={480,0,0};
  X.Target={1990,0,115};
  TGround<Crowd> W(N,Id,B);
  for(int i=0;i<16;++i)W.F.Bots.Add({{3000.,(i-8)*160.,0}});
  W.F.Bots[0].Scale=1.8;
  W.F.Bots[5].Cloaked=true;
  for(int frame=0;frame<13*hz;++frame){
    double t=double(frame)/hz;
    X.Focusing=t>5&&t<5.65;
    X.Wind=t>5&&t<5.33?float((t-5)/.33):0;
    X.Strike=t>5.33&&t<5.65?float(1-(t-5.33)/.32):0;
    X.Armed=t>5;
    X.Yaw=t<3?0:165*std::sin((t-3)*2.4);
    X.Look=Face(X.Yaw);
    if(t>3&&t<8)X.Travel={420.*std::cos(t*2.4),-300.*std::sin(t*2.),0};
    else X.Travel={};
    X.Floor+=X.Travel*X.Dt;X.Eye=X.Floor+Lift(165.);
    if(t>4.5)W.F.Bots[1].Pos={820.,460.*std::sin(t*3.1),0};
    W.View=X.Look;W.Eye=X.Eye;W.Budget=15;W.Queries=0;
    bool prior=D.Placed;
    auto Last=D.Feet;
    const double Old=D.Stride;
    D.Tick(W,X,Id);
    ++P.Total;
    if(!D.Shown)++P.Hidden;
    if(!D.Placed)continue;
    P.Solve(D,Id);
    if(t>1.5&&t<2.3)assert(D.Pose.Settle>.9);
    if(D.Pose.Pivot!=0&&D.Speed<1&&!Sky(Id))++pivots;
    const auto Center=Sky(Id)?D.Root:D.Feet+Lift(EyeHeight(Id));
    if(prior){
      assert(FVector::Dist2D(D.Feet,Last)<1511.*X.Dt);
      assert(std::fmod((D.Stride-Old)+1.,1.)<=4.10*X.Dt+.001);
    }
    if(D.Shown){
      assert(!W.Obscures(Center,Clearance(Id)+12.));
      if(X.Armed)assert(!InSightline(Center,X.Eye,X.Look,Clearance(Id)+12.));
    }
    if(frame==hz*2){
      const auto H=X.Eye;
      X.Armed=true;X.Look=(Center-H).GetSafeNormal();W.View=X.Look;
      assert(!D.Tick(W,X,Id));++masks;
    }
    assert(D.Speed<=1511.&&std::abs(D.Pose.Pivot)<=1.001);
    ++checks;
  }
  FCourse J;X.Floor={400,0,0};X.Armed=X.Focusing=false;X.Yaw=0;X.Look=Face(0);X.Eye=X.Floor+Lift(160.);
  Obstructions Gate;
  for(int i=0;i<hz*4;++i){
   TGround<World> A(N,Id,Gate);
   if(i==hz){Gate.Add({J.Feet+Lift(115.),{61.,56.,135.}});}
   J.Tick(A,X,Id);
   if(i==hz-1){assert(J.Shown&&J.Placed);++settled;}
  }
  assert(J.Recoveries>=1&&J.Placed);++obstacles;
  J.Previous=X.Floor;X.Floor.X+=950.;
  TGround<World> C(N,Id,Gate);
  assert(!J.Tick(C,X,Id)&&!J.Placed);
 }
 double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"Stress ticks "<<P.Total<<" poses "<<P.Poses<<" masked frames "<<P.Hidden<<" pivots "<<pivots<<" shutters "<<obstacles<<" ADS "<<masks<<" us/tick "<<sec*1e6/P.Total<<" hash "<<P.Carry<<std::endl;
}
}
