// Same translation unit as PetArts.inl. Always reevaluate visibility after a
// shot. The bot array and equipped gun can change during damage resolution.
void FPetTeam::Observe(AField& F,PetTraining::FEvent Event,AActor* Contact,FVector Point)
{
 if(!Training.Mask||Training.Id!=Id||!PetSupport::Allowed(F,*this))return;
 const int Fired=Training.Offer(Event);
 if(!Fired)return;
 for(int I=0;I<FieldPet::Trees;++I){
  if(!(Fired&(1<<I)))continue;
  auto& Hit=TrainingHit[I];
  Hit.Actor=Contact;
  // Preserve the impact for area effects even when the initial blow
  // defeated its target. Marks still require a live, visible actor.
  Hit.Point=Point;
 }
}

void FPetTeam::Paint(AActor* Actor,float Scale,float Seconds)
{
 // Same foe, keep the stronger mark. Never stack two damage multipliers.
 if(Marked.Get()==Actor&&MarkTime>0){
  MarkTime=FMath::Max(MarkTime,Seconds);
  MarkScale=FMath::Max(MarkScale,Scale);
 }else{
  Marked=Actor;MarkTime=Seconds;MarkScale=Scale;
 }
}

void FPetTeam::TrainingStep(AField& F)
{
 if(!PetSupport::Allowed(F,*this)){Training.Cancel();return;}
 bool Played=false;
 for(int I=0;I<FieldPet::Trees;++I){
  if(!Training.Take(I))continue;
  const auto& Gain=PetTraining::Rule(Id,I).Gain;
  const auto Hit=TrainingHit[I];TrainingHit[I]={};
  if(Gain.Surplus){
   const float MaxHP=F.P->MaxHP();
   const float Spare=MaxHP*Gain.Gift.Read(FieldPet::EStat::Cure)*.01f-FMath::Max(0.f,MaxHP-F.HP);
   if(Spare>0)F.Shield+=FMath::Min(Spare,FMath::Max(0.f,MaxHP*.24f-F.Shield));
  }
  Benefit(F,Gain.Gift);
  if(Gain.Advance>0)Cooldown=FMath::Max(0.f,Cooldown-Gain.Advance);
  if(Gain.Mark>0){
   const int Found=PetSupport::Locate(F,Hit.Actor);
   if(Found>=0&&PetSupport::Within(F,F.Bots[Found],FieldPet::Call(Id).Range))
    Paint(F.Bots[Found].Actor,Gain.Mark,Gain.Duration);
  }
  if(Gain.Radius>0){
   const FVector Center=Gain.AtTarget?Hit.Point:F.Eye->GetComponentLocation();
   int Applied=0;
   for(auto& B:F.Bots){
    if(!PetSupport::Ordinary(B)||!IsValid(B.Actor)||B.HP<=0||B.Cloaked)continue;
    const FVector End=Wildhunt::Body(B);
    if(FVector::DistSquared(Center,End)>FMath::Square(Gain.Radius*100.)||
       !PetSupport::Within(F,B,FieldPet::Call(Id).Range)||!PetSupport::Clear(F,Center,End,B.Actor))continue;
    B.Stun=FMath::Max(B.Stun,Gain.Stagger);
    if(!F.OutputCab.Applied.Compact&&F.Tune[6]>=.5f&&F.OutputCab.Applied.Flash>0)
     F.TraceLight(End-FVector(0,0,20),End+FVector(0,0,28),Id==FieldPet::Tock?3:0,1.35f,.14f);
    if(++Applied>=5)break;
   }
  }
  Played=true;
 }
 if(Played){
  Joy=.62f;
  const FVector At=Source(F);
  FluxWorldSound(F.GetWorld(),Voice(Id,3),At,.29f,1900);
  PetSupport::Flourish(F,Id,At,false);
 }
}
