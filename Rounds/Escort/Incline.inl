void InclineFixture(){
 using namespace PetNative;
 int tests=0;
 for(int wave:{30,35}){
  FYard yard(nullptr,757+wave*7919,Biome(757,wave),false,false,false,false,true,false,false,wave);
  yard.Layout();yard.Perimeter();
  FFluxNav N;N.Spans=yard.Spans;N.Blocked.Init(0,N.W*N.W);
  Obstructions Boxes;
  for(auto& [style,batch]:yard.Batches)if((style&Solid)&&!(style&HighDeck))for(auto& t:batch){
   N.MarkCover(t);
   const auto ext=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
   if(t.P.Z+ext.Z>1.)Boxes.Add({t.P,ext});
  }
  assert(N.Spans.size()==2);
  const auto& Span=N.Spans[0];
  N.Update(Span.At(0,0,360.));
  for(int Id=1;Id<=5;++Id)for(int rate:rates)for(int Speed:{310,540,690}){
    double u=-Span.Outer()-205;
    FCourse M;
    FSense Sense;Sense.Yaw=Span.Vertical?90.:0.; Sense.Look=Face(Sense.Yaw);
    Sense.Dt=1./rate;
    double SpeedNow=0;
    int Climb=0,Peak=0,Drop=0,Checks=0;
    do{
     TGround<World> W(N,Id,Boxes);
     Sense.Travel=Sense.Look*SpeedNow;
     Sense.Floor=N.OnFloor(Span.At(u,0,0)); Sense.Eye=Sense.Floor+Lift(162.);
     M.Tick(W,Sense,Id);
     if(M.Shown){
      auto Q=Span.Local(M.Feet);
      if(Q.Z>120&&Q.Z<264&&Q.X<0&&(M.Pitch>3||Sky(Id)))++Climb;
      if(Q.Z>348&&std::abs(Q.X)<250)++Peak;
      if(Q.Z>95&&Q.Z<258&&Q.X>0&&(M.Pitch< -3||Sky(Id)))++Drop;
      ++Checks;
      assert(std::abs(N.OnFloor(M.Feet).Z-M.Feet.Z)<.01);
     }
     SpeedNow=Approach(SpeedNow,double(Speed),2048./rate);
     u+=SpeedNow/rate;
    }while(u<Span.Outer()+80.);
    if(!(Climb>1&&Peak>1&&Drop>1)){
      std::cerr<<"Ramp "<<wave<<" id "<<Id<<" rate "<<rate<<" speed "<<Speed<<" slope "<<Climb<<"/"<<Peak<<"/"<<Drop<<" seen "<<Checks<<" rec "<<M.Recoveries<<std::endl;
    }else ++tests;
  }
 }
 assert(tests==300);
 std::cout<<"Ramp acceptance "<<tests<<"/300"<<std::endl;
}
