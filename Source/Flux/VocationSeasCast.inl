// The primary branch can still be firing, moving its actor or guarding while
// either additional button press is resolved. These are auxiliary contacts.
// They never spend the primary seal or advance its pulses or focus events.
bool FPathCast::FollowUp(AField& F)
{
 using D=FluxSeas::EStep;
 if(!FollowReady()||F.Calling.Resolving||!F.Eye)return false;
 const int Stage=Sea.Spend(Plan.Icon,Elapsed,Art().Span);
 if(Stage<0)return false;
 const auto& Pattern=FluxSeas::Read(Plan.Icon);
 const D Move=Pattern.Move(Stage);
 const bool LastStep=Stage==1;
 const float Scale=Sea.Force(Stage);
 const float Size=LastStep&&Sea.Charged?1.19f:1.f;
 // A learned echo still earns both of its chosen effects on the first
 // repeated press. No extra button and no second cooldown are necessary.
 if(!LastStep&&Armed())Recast(F);
 TGuardValue<bool> MarkAuxiliary(Auxiliary,true);
 const int Before=FocusHits;
 auto Buff=Status();
 const FVector UpAxis=FVector::UpVector;
 const FVector Eye=F.Eye->GetComponentLocation();
 const FVector Facing=F.GetControlRotation().Vector();
 const FVector Right=FVector::CrossProduct(UpAxis,Facing).GetSafeNormal();
 const FVector UpView=FVector::CrossProduct(Facing,Right).GetSafeNormal();
 const FVector Here=F.GetActorLocation();
 const int Lead=F.Calling.Look(F,2450.f,.86f,Eye);
 const auto Clip=[&](FVector Start,FVector End){
  const FVector Dir=(End-Start).GetSafeNormal();
  const double Range=FVector::Distance(Start,End);
  if(F.Squad.PanelHit(Start,Dir,float(Range))>=0)return Start;
  FHitResult Wall;
  FCollisionQueryParams Query(NAME_None,false,&F);
  return F.GetWorld()->LineTraceSingleByChannel(Wall,Start,End,ECC_Visibility,Query)?
    Start+Dir*FMath::Max(0.,double(Wall.Distance)-17.):End;
 };
 const FVector Position=Lead>=0?Wildhunt::Body(F.Bots[Lead]):Clip(Eye,Eye+Facing*1210.);
 FVector Direction=(Position-Eye).GetSafeNormal();
 if(Direction.IsNearlyZero())Direction=Facing;
 const double Span=Size*262.;
 switch(Move){
  case D::Cross:{
   for(int Sign:{-1,1}){
    const FVector Cut=(Right+UpView*(.68*Sign)).GetSafeNormal()*Span;
    const FVector Start=Clip(Position,Position-Cut);
    if(F.Calling.Visible(F,Eye,Start))Beam(F,Start,Position+Cut,Scale*.58f,Buff,93.f,4);
    else Beam(F,Eye,Position+Cut*.16,Scale*.51f,Buff,101.f,2);
   }
   Impact(F,Position,Size);break;
  }
  case D::Volley:{
   for(int J=-1;J<=1;++J){
    const FVector AimDir=Direction.RotateAngleAxis(J*14.5,UpAxis);
    Beam(F,Eye,Eye+AimDir*2190.,Scale*(J?.52f:.86f),Buff,69.f,2);
   }
   break;
  }
  case D::Orbit:
   Buff.Impulse=1.17f;
   Ring(F,Here,441*Size,11,8,296);
   Ring(F,Here+UpAxis*84.,358*Size,9,178,281);
   Burst(F,Here,583*Size,Scale,Buff,-1,7);
   break;
  case D::Shield:
   F.Calling.Aegis=FMath::Max(F.Calling.Aegis,LastStep?1.46f:.97f);
   F.Calling.Recover(F,0,LastStep?.21f:.13f);
   Buff.Impulse=2.15f;
   Burst(F,Here,612*Size,Scale*.72f,Buff,.16f,6);
   Ring(F,Here,237,8,float(F.GetControlRotation().Yaw)-74.f,148);
   Ring(F,Here+UpAxis*97.,214,8,float(F.GetControlRotation().Yaw)-74.f,148);
   break;
  case D::Pillar:{
   Buff.Stun=.38f;
   const auto Bottom=Clip(Position,Position-UpAxis*164.);
   Ring(F,Bottom,207*Size,7);
   Beam(F,Bottom,Position+UpAxis*492.,Scale*1.19f,Buff,224*Size,4);
   Impact(F,Position,Size);break;
  }
  case D::Wake:{
   const bool Travelled=FVector::DistSquared2D(Here,Origin)>280.*280.;
   const FVector End=Travelled?Here+(Origin-Here).GetClampedToMaxSize(1870.):Here+Direction*1150.;
   Buff.Soak=3.6f;
   const auto Clear=Clip(Here,End);
   Beam(F,Here,Clear,Scale,Buff,211*Size,7);
   for(int J=1;J<=3;++J)Ring(F,FMath::Lerp(Here,Clear,.27*J),62+38*J,6,34*J,216);
   break;
  }
  case D::Spray:
   Buff.Soak=4.f;
   Burst(F,Here,1120*Size,Scale*.91f,Buff,.71f,8);
   for(int J=-2;J<=2;++J){
    const FVector End=Eye+Facing.RotateAngleAxis(21.*J,UpAxis)*795.;
    Link(F,Eye,Clip(Eye,End),1.05f);
   }
   break;
  case D::Tow:
   Buff.Impulse=-2.1f;Buff.Stun=.24f;
   if(Lead<0||!Touch(F,Lead,Eye,Scale*1.16f,Buff))Link(F,Eye,Position);
   Ring(F,Position,105,7);
   Link(F,Here+Right*63.,Position,.91f);
   break;
  case D::Mend:
   F.Calling.Recover(F,LastStep?.065f:.039f,0);
   Burst(F,Here,527*Size,Scale*.57f,Buff,-1,5);
   Ring(F,Here,253,8);Ring(F,Here+UpAxis*69.,136,7);
   Impact(F,Here+Facing*170.,Size*.77f);
   break;
  case D::Lance:
   Beam(F,Eye,Eye+Direction*3580.,Scale*1.12f,Buff,94*Size,7);
   Impact(F,Position,.9f);break;
  case D::Crush:
   Buff.Impulse=-1.39f;Buff.Stun=.31f;
   Ring(F,Position,398*Size,10);Ring(F,Position,171,8);
   Burst(F,Position,414*Size,Scale*.94f,Buff,-1,6);
   Impact(F,Position,Size*1.15f);
   break;
  case D::Chain:{
   int Used[3]={-1,-1,-1};
   FVector From=Eye;
   int Chosen=Lead;
   if(Chosen<0)Link(F,From,Position);
   for(int Beat=0;Beat<3&&Chosen>=0;++Beat){
    if(!Touch(F,Chosen,From,Scale*(1.f-.15f*Beat),Buff))break;
    From=Wildhunt::Body(F.Bots[Chosen]);
    Used[Beat]=Chosen;
    Impact(F,From,.66f);
    if(Beat==2)break;
    Chosen=-1;
    double Best=821.*821.;
    for(int I=0;I<F.Bots.Num();++I){
     const auto& Bot=F.Bots[I];
     if(!Bot.Actor||Bot.HP<=0||Bot.Pos.Z< -1400||I==Used[0]||I==Used[1])continue;
     const auto Spot=Wildhunt::Body(Bot);
     const double Sq=FVector::DistSquared(Spot,From);
     if(Sq<Best&&F.Calling.Visible(F,From,Spot,Bot.Actor)){Chosen=I;Best=Sq;}
    }
   }
   break;
  }
  default:return false;
 }
 Sea.Contact(Stage,FocusHits-Before);
 F.Calling.Signal(F,LastStep?FluxTalents::EWhen::Finisher:FluxTalents::EWhen::Answer);
 F.Hands.Cue(LastStep?FFluxHandRig::CastOpen:FFluxHandRig::Point,Spellhand::Operator);
 FluxSoundAtGain(F.GetWorld(),FluxSeas::Sound(Plan.Icon,Stage),LastStep?.69f:.58f);
 Signal=.34f;
 F.Arts.Recent=Plan.Col;F.Arts.Notice=LastStep?1.14f:1.48f;
 F.Arts.Tip=ANSI_TO_TCHAR(Pattern.Title(Stage));
 if(LastStep&&Sea.Charged)F.Arts.Tip+=TEXT("   +");
 if(!LastStep&&!FollowOffer().Pending())F.Arts.Tip+=TEXT("   /   Reply only");
 return true;
}
