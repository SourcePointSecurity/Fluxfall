// An independent world-space sign attached to the escort's visual lifetime.
// The source actor may be off camera while a valid Cirrus prey is in view.
static bool ShowArt(AField& F,FEscortRuntime& R)
{
 const auto& Move=F.Pets.Art;
 const int Id=R.Species;
 if((!Move.Active()&&!Move.Meter.Ready())||F.OutputCab.Applied.Flash<=0)return false;
 const bool Forward=Move.Paid&&(Id==FieldPet::Gasket||Id==FieldPet::Cirrus||Id==FieldPet::Tock||
    Id==FieldPet::Rime||Id==FieldPet::Brim||Id==FieldPet::Fin||Id==FieldPet::Mica||FieldPet::Shore(Id));
 const bool Still=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
 if(!Forward&&(R.Hidden||R.Mouth.IsNearlyZero()||F.Aim>.32f))return false;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Aim=F.Eye->GetForwardVector();
 const auto Right=F.Eye->GetRightVector();
 const auto Up=FVector::UpVector;
 const double Lens=FMath::Tan(FMath::DegreesToRadians(.5*F.Eye->FieldOfView));
 const auto Open=[&](FVector P){
  const auto Ray=P-Eye;
  return (Aim|Ray)>115.&&F.Squad.PanelHit(Eye,Ray.GetSafeNormal(),float(Ray.Size()))<0&&
   !F.GetWorld()->LineTraceTestByChannel(Eye,P,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 };
 const auto Fits=[&](FVector Point){
  const auto Sight=Point-Eye;
  const double Along=Aim|Sight;
  return (Sight-Aim*Along).Size()>=Along*Lens*.059&&Open(Point);
 };
 const double Time=Move.Time;
 const double Pulse=Still?0.:FMath::Sin(PI*FMath::Clamp(Move.Cue/.32,0.,1.));
 FVector At=R.Mouth+Up*(Id==FieldPet::Tock?61.:49.);
 if(Forward)
 {
  const auto Anchor=Move.Last;
  if(!Open(Anchor))return false;
  double High=129.;
  if(Id==FieldPet::Cirrus)
  {
   const auto* Live=F.Bots.FindByPredicate([&](const auto& B){return B.Actor&&B.Actor==Move.Subject.Get()&&B.HP>0&&!B.Cloaked;});
   if(!Live&&Move.Confirmed<0)return false;
   if(Live)High=FMath::Max(92.,113.*Live->Scale);
  }
  // At wide fields of view a low crest can sit behind the reticle. Keep
  // the windup outside it, including the downward part of the dive cue.
  const double Safe=(Aim|(Anchor-Eye))*Lens*.078;
  const double Low=(Anchor-Eye)|F.Eye->GetUpVector();
  const double Raise=FMath::Clamp(Safe-Low-High+(Id==FieldPet::Cirrus?26.:0.),0.,92.);
  At=Anchor+Up*(High+Raise+(Id==FieldPet::Cirrus?-26.:9.)*Pulse);
  if(!Fits(At))
  {
   const auto Offset=Right*FMath::Max(108.,Safe);
   At=Anchor+Offset+Up*36.;
   if(!Fits(At))At=Anchor-Offset+Up*36.;
  }
 }
 else if(!Still)At+=Up*(3.2*FMath::Sin(Time*6.1)+7.*Pulse);
 if(!Fits(At))return false;
 const auto Look=At-Eye;
 const double Depth=Aim|Look;
 const double Scale=Depth*Lens;
 if(!R.Emblem.IsValid())
 {
  static const TCHAR* Names[]={TEXT("bond_faro"),TEXT("bond_gasket"),TEXT("bond_nori"),TEXT("bond_cirrus"),TEXT("bond_tock"),
    TEXT("bond_rime"),TEXT("bond_brim"),TEXT("bond_fin"),TEXT("bond_mica"),TEXT("bond_lux"),
    TEXT("bond_nacre"),TEXT("bond_ora"),TEXT("bond_skip"),TEXT("bond_rasp"),TEXT("bond_chit"),TEXT("bond_flit"),TEXT("bond_pogo"),TEXT("bond_coil"),TEXT("bond_burr"),TEXT("bond_silt")};
  static_assert(UE_ARRAY_COUNT(Names)==FieldPet::Count);
  auto* Piece=NewObject<UProceduralMeshComponent>(&F);
  Piece->SetAbsolute(true,true,true);
  Piece->SetMobility(EComponentMobility::Movable);
  Piece->SetCanEverAffectNavigation(false);Piece->SetCastShadow(false);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);Piece->SetGenerateOverlapEvents(false);
  Piece->SetReceivesDecals(false);Piece->ComponentTags.Add(TEXT("PartnerSign"));
  FluxLoadMesh(Piece,Names[Id-1]);
  Piece->RegisterComponent();R.Emblem=Piece;
 }
 auto* M=R.Emblem.Get();
 if(!M||!M->GetNumSections())return false;
 FRotator Orientation=(-Aim).Rotation();
 if(!Still)
 {
  Orientation.Yaw+=14.*FMath::Sin(5.2*Time);
  Orientation.Roll=Id==FieldPet::Gasket?Time*128.:Id==FieldPet::Tock?19.*FMath::Sin(14*Time):
   Id==FieldPet::Mica?-Time*109.:Id==FieldPet::Fin?11.*FMath::Sin(Time*5.):Id==FieldPet::Lux?7.*FMath::Sin(Time*13.):
   Id==FieldPet::Coil?-Time*93.:Id==FieldPet::Pogo?24.*FMath::Sin(Time*14.):
   Id==FieldPet::Flit?16.*FMath::Sin(Time*9.):Id==FieldPet::Rime?4.*FMath::Sin(Time*4.):5.*FMath::Sin(Time*8.);
 }
 double Size=Move.Active()?1.+.16*Pulse:.57;
 if(!Still&&Move.Active())Size*=FMath::SmoothStep(0.,.18,Time)*FMath::SmoothStep(0.,.21,Move.Life()-Time);
 Size*=FMath::Min(Forward?2.8:1.2,FMath::Max(.18,Scale*(Forward?.00236:.00193)));
 if(Size<.08)return false;
 M->SetWorldTransform(FTransform(Orientation,At,FVector(Size)));
 M->SetVisibility(true);
 return true;
}
