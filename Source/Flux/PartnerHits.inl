// Included in PetTeam.cpp. Combat geometry and the posed muzzle use the
// existing visibility checks. All optional accents share the bounded FX pool.
namespace PetSupport
{
 static bool Detail(const AField& F)
 {
  return !F.OutputCab.Applied.Compact&&F.Tune[6]>=.5f&&F.OutputCab.Applied.Flash>25;
 }
 static void TracePartner(AField& F,int Id,FVector Start,FVector End,bool Bond)
 {
  const auto Up=FVector::UpVector;
  const auto Wing=F.Eye->GetRightVector();
  const int Tone=(PartnerCombat::Fires(Id)||Id==FieldPet::Chit||Id==FieldPet::Pogo)?2:
   (Id==FieldPet::Rime||Id==FieldPet::Skip)?1:
   (PartnerCombat::Conducts(Id)||Id==FieldPet::Rasp||Id==FieldPet::Flit||Id==FieldPet::Nacre)?4:Id==FieldPet::Mica?0:3;
  if(F.OutputCab.Applied.Flash<=0)return;
  if(!Detail(F)){F.TraceLight(Start,End,Tone,1.20f,.13f);return;}
  const float Weight=Bond?2.8f:1.9f;
  F.Flare(End,FPetTeam::Ink(Id),Bond?109.f:80.f,.16f,1);
  switch(Id){
   case FieldPet::Nacre:case FieldPet::Ora:case FieldPet::Pogo:{
    const bool Dome=Id==FieldPet::Nacre,Shock=Id==FieldPet::Pogo;
    F.TraceLight(Start,End,Shock?2:4,Weight,.17f);
    // Flattened pearl shield, trailing jelly tentacles or a shock ring.
    const int Segments=Dome?6:10;
    const double Size=Bond?72.:47.;
    FVector Last=End+Wing*Size;
    for(int I=1;I<=Segments;++I){
     const double A=2.*PI*I/Segments;
     const auto Point=End+Wing*(Size*FMath::Cos(A))+Up*(Size*(Dome?.82:1.)*FMath::Sin(A));
     F.TraceLight(Last,Point,Shock?I%2?2:4:Dome?4:3,Weight,.13f+.012f*I);Last=Point;
     if(!Dome&&!Shock&&I%2==1)
      F.TraceLight(Point,Point-Up*48.+Wing*(I*5.-25.),4,1.6f,.23f);
    }
    if(Shock)F.Pyro.Arc(F,Start,End,.74f,false);
    break;
   }
   case FieldPet::Rasp:case FieldPet::Chit:{
    // Reverse the jaw orientation for the hammerhead and pincer.
    const auto Across=Id==FieldPet::Rasp?Up:Wing;
    const auto Axis=Id==FieldPet::Rasp?Wing:Up;
    F.TraceLight(Start,End,Tone,Weight,.13f);
    for(int Side:{-1,1}){
     const auto Jaw=End+Across*(Side*(Bond?66.:48.));
     for(int Edge:{-1,1}){
      const auto Corner=Jaw+Axis*(Edge*59.);
      F.TraceLight(Jaw,Corner,Tone,Weight,.19f);
      F.TraceLight(Corner,Corner-Across*(Side*34.),2,Weight,.23f);
     }
    }
    break;
   }
   case FieldPet::Flit:case FieldPet::Skip:{
    const bool Sky=Id==FieldPet::Flit;
    const auto Arc=FMath::Lerp(Start,End,.58)+Up*(Sky?156.:-63.);
    if(Clear(F,Start,Arc)&&Clear(F,Arc,End)){
     F.TraceLight(Start,Arc,4,Weight,.12f);
     F.TraceLight(Arc,End,Sky?3:1,Weight,.20f);
    }else F.TraceLight(Start,End,4,Weight,.16f);
    for(int Side:{-1,1})for(int I=0;I<3;++I){
     const auto Root=End+Up*(I*13.);
     const auto Tip=Root+(Wing*Side+Up*(Sky?.51:.25))*(64.-13.*I);
     F.TraceLight(Root,Tip,Sky?4:1,Weight,.14f+.037f*I);
    }
    break;
   }
   case FieldPet::Coil:{
    FVector Prev=End;
    for(int I=1;I<=16;++I){
     const double U=I/16.;
     const auto Next=FMath::Lerp(End,Start,U)+(Up*FMath::Sin(4.*PI*U)+Wing*FMath::Cos(4.*PI*U))*(49.*FMath::Sin(PI*U));
     F.TraceLight(Prev,Next,(I%4<2)?3:4,Weight,.08f+.012f*I);Prev=Next;
    }
    break;
   }
   case FieldPet::Burr:
    F.Pyro.Fire(F,End,Bond?49.f:36.f,Up,false);
    F.TraceLight(Start,End,2,Weight,.15f);
    for(int I=1;I<=7;++I){
     const auto Stem=FMath::Lerp(Start,End,I/8.);
     F.TraceLight(Stem,Stem+Up*(16.+6.*I)+Wing*(I%2?24.:-24.),2,Weight,.09f+.013f*I);
    }
    break;
   case FieldPet::Silt:
    F.Pyro.Arc(F,Start,End,Bond?1.12f:.88f,false);
    for(int I=0;I<3;++I){
     const auto Node=End+Up*(57.*FMath::Cos(I*2.*PI/3.))+Wing*(57.*FMath::Sin(I*2.*PI/3.));
     F.TraceLight(End,Node,4,Weight,.19f);
    }
    break;
   case FieldPet::Rime:{
    // A low arch ends in three splayed claw marks. If a low ceiling
    // blocks that arc, use the already validated straight line.
    const double H=FMath::Min(190.,.23*FVector::Dist(Start,End));
    FVector Steps[7];Steps[0]=Start;
    for(int I=1;I<=6;++I){
     const double U=I/6.;
     Steps[I]=FMath::Lerp(Start,End,U)+Up*(4.*U*(1.-U)*H);
     if(!Clear(F,Steps[I-1],Steps[I])){F.TraceLight(Start,End,Tone,Weight,.17f);return;}
    }
    for(int I=1;I<=6;++I)F.TraceLight(Steps[I-1],Steps[I],Tone,Weight,.10f+.022f*I);
    for(int I=-1;I<=1;++I){
     const auto Tip=End+Wing*(I*18.);
     F.TraceLight(Tip+Up*(62.-I*8.)-Wing*12.,Tip-Up*23.+Wing*10.,4,2.8f,.24f);
    }
    break;
   }
   case FieldPet::Brim:
    F.TraceLight(Start,End,2,Weight,.18f);F.Pyro.Fire(F,End,42.f,Up,false);
    break;
   case FieldPet::Fin:
    F.Pyro.Arc(F,Start,End,Bond?1.05f:.76f,false);
    for(int Sign:{-1,1}){
     FVector Prev=End;
     for(int I=1;I<=4;++I){
      const auto Next=End+Wing*(Sign*I*19.)+Up*(8.*I*(4-I));
      F.TraceLight(Prev,Next,4,Weight,.17f);Prev=Next;
     }
    }
    break;
   case FieldPet::Mica:{
    // Closely spaced dust rings describe the rolling drill's path.
    for(int I=1;I<=6;++I){
     const auto L=FMath::Lerp(Start,End,I/6.);
     const auto Ground=F.Nav.OnFloor(L)+Up*14.;
     if(FMath::Abs(Ground.Z-L.Z)>245.)continue;
     for(int Side:{-1,1}){
      const auto Edge=Wing*(Side*17.);
      F.TraceLight(Ground,Ground+Edge+Up*22.,0,Weight,.08f+.027f*I);
      F.Particle(Ground+Edge,Edge*4.+Up*165.,FVector(9,3,3),.25f,false);
     }
    }
    F.TraceLight(End-Up*78.,End+Up*50.,2,Weight*1.35f,.18f);
    break;
   }
   case FieldPet::Lux:{
    // Paired ribbons return to the moth, away from the reticle.
    for(int Side:{-1,1}){
     FVector Prev=End;
     for(int I=1;I<=8;++I){
      const double U=I/8.;
      const auto Twist=Wing*FMath::Cos(2.*PI*U)+Up*FMath::Sin(2.*PI*U);
      const auto Next=FMath::Lerp(End,Start,U)+Twist*(Side*27.*FMath::Sin(PI*U));
      F.TraceLight(Prev,Next,Side<0?3:4,Weight,.10f+.016f*I);Prev=Next;
     }
    }
    break;
   }
   default:break;
  }
 }
 static void Flame(AField& F,FVector Start,FVector End,int Beat)
 {
  if(F.OutputCab.Applied.Flash<=0)return;
  const int N=Detail(F)?5:2;
  for(int I=0;I<N;++I){
   const auto At=FMath::Lerp(Start,End,(I+.3+.1*(Beat%3))/N);
   const auto Ground=F.Nav.OnFloor(At)+FVector::UpVector*15.;
   if(FMath::Abs(Ground.Z-At.Z)>245.||!Clear(F,At,Ground))continue;
   if(Detail(F))F.Pyro.Fire(F,Ground,42.f);
   else F.TraceLight(Ground,Ground+FVector::UpVector*32.,2,1.8f,.19f);
  }
 }
}

bool FPetTeam::Deliver(AField& F,int Index,float Amount,FVector From,PartnerCombat::FImpact Impact,bool Bond)
{
 if(!F.Bots.IsValidIndex(Index)||!Playing(F)||!(Amount>0.f)||!FMath::IsFinite(Amount))return false;
 const auto& TargetBot=F.Bots[Index];
 const TWeakObjectPtr<AActor> Who=TargetBot.Actor;
 const auto End=Wildhunt::Body(TargetBot);
 const float Before=TargetBot.HP;
 const int Pet=Id;
 const float DPS=Impact.Pulses>0?FMath::Max(1.f,F.P->DPSFor(F.P->Equipped)):0.f;
 const bool Plated=PetSupport::Surface(F,TargetBot).Armor;
 PetSupport::TracePartner(F,Pet,From,End,Bond);
 {
  TGuardValue<bool> Scoped(Releasing,true);
  F.Damage(Index,Amount);
 }
 // Never apply a debuff or siphon from a blocked hit. A kill may already
 // have moved another enemy to Index. Range dummies refill HP after hits.
 const int Live=PetSupport::Locate(F,Who);
 if(Live>=0&&F.Bots[Live].HP>=Before&&(!F.Proof.Active||F.Proof.Exercise.Enabled))return false;
 if(Id!=Pet||!Playing(F))return true;
 if(Live>=0){
  auto& B=F.Bots[Live];
  if(Impact.Chill>0){B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+Impact.Chill);++FrostHits;}
  if(Impact.Soak>0){B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+Impact.Soak);++SoakedHits;}
  if(Impact.Arc>0)B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+Impact.Arc);
  if(Impact.Mark>0){
   Paint(B.Actor,Impact.Mark,Impact.Time);
   if(PartnerCombat::Splits(Pet)&&Plated)++ArmoredHits;
  }
  if(PetSupport::Surface(F,B).Ordinary){
   if(Impact.Stun>0)B.Stun=FMath::Max(B.Stun,Impact.Stun);
   if(Impact.Blind>0){
    // Blind suppresses the current aim and delays a new attack. The
    // target can still move, unlike a frozen enemy.
    B.Disrupt=FMath::Max(B.Disrupt,Impact.Blind);
    B.Attack=FMath::Max(B.Attack,Impact.Blind*(B.Variant==2?1.42f:1.f));
    B.Wind=B.Readiness=0;B.OrderWind=false;
    ++Blinded;
   }
  }
 }
 if(Impact.Pulses>0){
  auto& Lane=Trails[int(Bond)];
  Lane.Fire.Start(Impact.Pulses);
  Lane.To=End;Lane.From=End+(From-End).GetClampedToMaxSize(PartnerCombat::Length);
  Lane.DPS=DPS;
  PetSupport::Flame(F,Lane.From,End,0);
 }
 if(Impact.Drain>0){
  const float Health=F.HP;
  F.HP=FMath::Min(F.P->MaxHP(),Health+F.P->MaxHP()*Impact.Drain*.01f);
  Siphoned+=FMath::Max(0.f,F.HP-Health);
 }
 if(Bond)Benefit(F,Impact.Aid);
 return true;
}

void FPetTeam::Embers(AField& F,float Dt)
{
 using namespace PartnerCombat;
 // Bounded snapshots prevent both stale enemy references and double
 // contacts when a burn defeats an enemy and the array swaps its tail.
 for(auto& Lane:Trails){
  Lane.Fire.Advance(Dt);
  for(int Beat=Lane.Fire.Take();Beat>=0;Beat=Lane.Fire.Take()){
   if(!Playing(F)||!PartnerCombat::Fires(Id))return;
   const auto Ray=Lane.To-Lane.From;
   const double Span=Ray.SizeSquared();
   TArray<PetSupport::FHit,TInlineAllocator<16>> Cast;
   for(const FHostile& B:F.Bots){
    if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked||B.StitchProtected||
       (B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave))continue;
    const auto At=Wildhunt::Body(B);
    const auto Closest=Lane.From+Ray*Along(Span,(At-Lane.From)|Ray);
    const double Distance=FVector::DistSquared(At,Closest);
    if(Distance<=Radius*Radius&&PetSupport::Within(F,B,FieldPet::Call(Id).Range)&&
       PetSupport::Clear(F,Closest,At,B.Actor))Cast.Add(PetSupport::FHit{B.Actor,Distance});
   }
   Cast.StableSort([](const auto& A,const auto& B){return A.Range<B.Range;});
   PetSupport::Flame(F,Lane.From,Lane.To,Beat+1);
   TGuardValue<bool> Scoped(Releasing,true);
   int Counted=0;
   for(const auto& Recipient:Cast){
    if(!Playing(F)||!PartnerCombat::Fires(Id)||Counted>=TrailTargets)break;
    const int I=PetSupport::Locate(F,Recipient.Actor);
    if(I==INDEX_NONE)continue;
    const auto& B=F.Bots[I];
    if(B.Cloaked||B.StitchProtected||PetSupport::Protected(F,B))continue;
    const float Amount=Heat(Lane.DPS,B.Max,!PetSupport::Ordinary(B));
    if(Amount>0){++Counted;++Scorched;F.Damage(I,Amount);}
   }
  }
 }
}
