// Production movement and terrain, with a measured shoulder camera and
// an ordinary box occluding the selected lane. No GPU or engine needed.
void ShoulderFixture()
{
 using namespace PetNative;
 FFluxNav N;N.Blocked.Init(0,N.W*N.W);N.Update({});
 const Obstructions Empty;
 int courses=0,deflected=0,visible=0,transitions=0,positions=0;
 for(int Id=1;Id<=FieldPet::Count;++Id)
 for(int Hz:{20,30,60,120})
 for(int Side:{-1,1})
 {
  FSense X;
  X.Dt=1./Hz;
  X.Eye={0,0,161};X.Look={1,0,0};X.Target={1050,0,168};
  FCourse D;
  auto Tick=[&](const Obstructions& Blocks){
   TGround<World> W(N,Id,Blocks);
   const bool Placed=D.Placed;
   const auto Start=D.Feet;
   W.HeadingNow=D.Yaw;
   D.Tick(W,X,Id);
   if(Placed&&D.Placed){
    assert(FVector::Dist2D(Start,D.Feet)<=1511.*X.Dt);
    assert(W.Shape(Start,D.Feet));
    ++positions;
   }
   if((X.Armed||X.Focusing)&&D.Shown){
    auto Lens=Sky(Id)?D.Root:D.Feet+Lift(EyeHeight(Id));
    assert(!InSightline(Lens,X.Eye,X.Look,Clearance(Id)+12.));
   }
  };
  Tick(Empty);
  assert(D.Placed&&D.Route.Side==-1);
  assert(std::abs(D.Route.Relative.Y+(Sky(Id)?179.:164.))<.001);
  // A stationary operator swaps twice, then returns to the original
  // view. Each companion must walk the change without a new spawn.
  for(int Camera:{Side,-Side,0})
  {
   X.CameraSide=Camera;
   for(int Frame=0;Frame<Hz*2;++Frame)Tick(Empty);
   assert(D.Placed&&D.Shown&&D.Recoveries==0&&D.Route.Side==(Camera?Camera:-1));
   assert(std::abs(D.Feet.Y-D.Route.Relative.Y)<12.);
   if(Camera)
   {
    // Compare projected centres with the game camera at 84 degrees.
    const double Normalized=(D.Feet.Y*Camera-76.)/(D.Feet.X+299.);
    const double Actor=-76./299.;
    const double Focal=640./std::tan(42.*.01745329252);
    assert(Normalized*Focal>106.&&(Normalized-Actor)*Focal>240.);
    assert(Normalized*Focal<491.);
    ++visible;
   }
   ++transitions;
  }
  Obstructions Blocks;
  Blocks.Add({{207.,Side*115.,146.},{46.,66.,162.}});
  D={};X.CameraSide=Side;
  Tick(Blocks);
  assert(D.Placed&&D.Route.Side==-Side&&D.Route.Choice==1);
  ++deflected;
  // Pass the end of the wall while aiming. Allow the fallback lane to
  // unlock before checking that the visible street has been reacquired.
  for(int Frame=1;Frame<=6*Hz;++Frame)
  {
   const double Time=Frame*X.Dt;
   X.Travel={Time<=3.?425.:0.,0,0};
   X.Floor.X=std::min(3.,Time)*425.;
   X.Eye=X.Floor+Lift(161.);
   X.Armed=Time<=4.;
   Tick(Blocks);
  }
  assert(D.Placed&&D.Shown&&D.Route.Side==Side&&D.Recoveries==0);
  ++courses;
 }
 std::cout<<"Shoulders "<<FieldPet::Count<<" species, "<<courses<<" courses, "<<deflected<<" cover detours, "
  <<transitions<<" view changes, "<<visible<<" clear sightlines, "<<positions<<" swept moves"<<std::endl;
}
