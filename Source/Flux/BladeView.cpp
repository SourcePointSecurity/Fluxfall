#include "BladeView.h"
#include "ArsenalBudget.h"
#include "ChasingFinish.h"
#include "Field.h"
#include "OutputRules.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace TackleView
{
// Same swatches as Art/TackleForge.py. The first row tags each material slot
// in the 36 authored silhouettes. Each of the four finishes keeps its own
// contrasting edge, cuts, strap, bevel and powered inlays.
constexpr uint32 Dyes[4][10]={
 {0x101524,0x21283b,0x3b4759,0x19365f,0x3473ad,0x98b5d0,0xc9d6e1,0xf4faff,0xdda854,0x59eaff},
 {0x16101a,0x30212a,0x51444a,0x652722,0xc25821,0xdd8d56,0xe4ae82,0xfff4d3,0xeabb61,0xff8937},
 {0x0a1721,0x1a3338,0x345258,0x12555a,0x248673,0x71c8ac,0xb8ded4,0xeaffee,0xe6be77,0x62ffcf},
 {0x100e22,0x29233e,0x454260,0x513174,0x8c53bf,0xb499f1,0xc3c6eb,0xf9edff,0xf2b67d,0xec84ff}
};
constexpr int Families=12,Total=Families*12;
constexpr bool Valid(int Id){return EdgeLaw::Valid(Id);}
FLinearColor Swatch(int Id,int K)
{
 if(EdgeLaw::Armature(Id))return Armature::Dye(Id,K);
 const uint32 C=Dyes[Id%4][K];
 return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
}
UMaterialInstanceDynamic* Finish(UProceduralMeshComponent* Mesh,int Id)
{
 UMaterialInstanceDynamic* Glow=nullptr;
 for(int I=0;I<Mesh->GetNumSections();++I){
  auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I));
  if(!Mat)continue;
  const FLinearColor Ink=Mat->K2_GetVectorParameterValue(TEXT("Color"));
  for(int K=0;K<10;++K){
   const float Strength=K==9?4.f:1.f;
   if(!Ink.Equals(Swatch(0,K)*Strength,.001f))continue;
   Mat->SetVectorParameterValue(TEXT("Color"),Swatch(Id,K)*Strength);
   if(K==9)Glow=Mat;
   else{
    if(EdgeLaw::Armature(Id))Armature::Prepare(Mesh,I,Id);
    const bool Finished=FluxChasing::Coat(Mesh,I,Swatch(Id,K),K);
    if(Finished&&EdgeLaw::Armature(Id))Armature::Stamp(Mesh,I,Id,K);
   }
   break;
  }
 }
 return Glow;
}
UProceduralMeshComponent* Piece(AField& Field)
{
 auto* Item=NewObject<UProceduralMeshComponent>(&Field);
 Item->SetupAttachment(Field.Eye);
 // Match the depth scale of the hand rig during swings near walls.
 if(Field.Weapon&&Field.Weapon->IsFirstPersonRelevant())
  Item->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
 Item->SetCastShadow(false);
 Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Item->SetGenerateOverlapEvents(false);
 Item->SetCanEverAffectNavigation(false);
 Item->SetVisibility(false);
 Item->RegisterComponent();
 return Item;
}
struct FStrike
{
 double Reach,Offset,Size,Sweep,Drop;
};
// The striking point is independent of the artwork origin. A hammer lands on
// its face and a sickle on the hook, rather than centering their shafts.
constexpr FStrike Cuts[][3]={
 {{61,1,.72,49,20},{61,-2,.72,49,20},{64,-1,.72,49,20}},
 {{44,-13,.81,38,33},{44,-15,.81,38,33},{44,-16,.81,38,33}},
 {{56,0,.78,46,17},{59,0,.78,46,17},{58,0,.78,46,17}},
 {{51,-16,.72,46,29},{51,-18,.72,46,29},{51,-20,.72,46,29}},
 {{98,0,.58,13,7},{94,0,.58,13,7},{101,0,.58,13,7}},
 {{49,-17,.81,52,17},{51,-19,.81,52,17},{52,-20,.81,52,17}},
 {{33,0,.93,16,6},{35,0,.93,16,6},{31,0,.93,16,6}},
 {{96,0,.61,45,32},{94,0,.61,45,32},{99,0,.61,45,32}},
 {{57,-4,.73,47,16},{61,7,.71,47,16},{60,-6,.72,47,16}},
 {{81,0,.655,40,19},{87,0,.638,40,19},{86,0,.65,40,19}},
 {{36,0,.81,13,6},{37,0,.81,13,6},{38,0,.81,13,6}},
 {{54,-19,.79,52,26},{57,-21,.76,52,26},{60,-21,.74,52,26}}
};
static_assert(UE_ARRAY_COUNT(Cuts)==Families);
FStrike ShapeFor(int Id){
 if(EdgeLaw::Armature(Id)){
  const auto& D=Armature::Layout(Id);
  const auto& P=Armature::Profile(Id);
  return {D.Tip,0.,D.Scale,P.Sweep,P.Drop};
 }
 return Cuts[Id/12][(Id%12)/4];
}
double Ease(double A,double B,double Time)
{
 const double S=FMath::Clamp((Time-A)/(B-A),0.,1.);
 return S*S*(3.-2.*S);
}
// Fractions of one swing, distances in cm, twists in degrees. The charge
// and the return are separate. Heavy blows acquire more vertical leverage.
struct FAction
{
 double Lead,Follow,Push,Wind,Settle,Side,Roll,Bank,Brake;
};
constexpr FAction Actions[]={
 {.221,.203,10,5,4,.56,52,18,.23}, // Cutlass, sweeping guard
 {.243,.268,13,7,7,.31,17,29,.52}, // Maul, high arc and rebound
 {.173,.186,10,4,3,.69,61,31,.26}, // Baton, flick
 {.218,.257,13,6,7,.38,28,21,.36}, // Axe, descending draw
 {.212,.214,24,8,3,.77,21,18,.34}, // Spear, extended thrust
 {.204,.252,11,5,4,.81,65,39,.22}, // Sickle, pull across the body
 {.167,.191,23,7,3,.66,31,47,.46}, // Gauntlet, corkscrew
 {.251,.259,12,6,6,.34,36,22,.41}, // Prism sword, overhead cut
 {.219,.213,14,6,5,.81,54,29,.34}, // Dawnwheel, banking forehand
 {.236,.248,16,6,4,.48,46,29,.27}, // Censer, swinging censer cage
 {.184,.253,24,8,5,.46,27,23,.53}, // Rook, carry through the brace
 {.249,.319,16,7,6,.85,59,32,.24}  // Tide lash, delayed return
};
static_assert(UE_ARRAY_COUNT(Actions)==Families);
FTransform Solve(int Id,double Phase,int Combo,bool Heavy,double Motion,bool Impact)
{
 if(EdgeLaw::Armature(Id)){
  const auto A=Armature::Handle(Id,Phase,Combo,Heavy,Motion,Impact);
  return FTransform(FRotator(A.Pitch,A.Yaw,A.Roll),FVector(A.X,A.Y,A.Z),FVector(Armature::Layout(Id).Scale));
 }
 const auto& Shape=ShapeFor(Id);
 const auto& A=Actions[Id/12];
 const bool Thrust=Id/12==4||Id/12==6||Id/12==10;
 const double Sign=((Combo&1)!=0)?-1.:1.;
 const double Hit=FFluxBladeView::Contact(Heavy);
 const double Lead=A.Lead*(Heavy?1.12:1.);
 const double Follow=A.Follow*(Heavy?1.07:1.);
 const double Out=Ease(.023,Hit-Lead*.64,Phase);
 const double Home=Ease(Hit+Follow*.41,1.,Phase);
 const double InView=Out*(1.-Home);
 const double Wind=Ease(.02,Hit-Lead,Phase)*(1.-Ease(Hit-Lead,Hit,Phase));
 const double Recovery=Ease(Hit,Hit+Follow*.62,Phase)*(1.-Ease(Hit+Follow*.62,1.,Phase));
 // A landed blow bleeds speed for a short section of recovery. Misses
 // flow through the target plane. The gameplay clock is never slowed.
 double U=FMath::Clamp((Phase-Hit)/(Phase<Hit?Lead:Follow),-1.,1.);
 const double Press=Impact&&U>0.?A.Brake*Motion:0.;
 U-=Press*U*(1.-U)*(1.-U)*1.84;
 const double Slice=U*(1.5-.5*U*U);
 const double Brake=Press*Ease(Hit,Hit+.066,Phase)*(1.-Ease(Hit+.066,Hit+.19,Phase));
 const double Drive=Ease(Hit-Lead*1.04,Hit,Phase)*(1.-Ease(Hit+.035,Hit+Follow,Phase));
 const double Side=Heavy?A.Side:1.;
 const double Travel=.57+.43*Motion;
 const double Amplitude=(Heavy?1.16:1.)*Travel;
 const double GripX=36.+A.Push*Drive+7.*(1.-InView)-Motion*(A.Wind*Wind+A.Settle*Recovery)-Brake*5.;
 const double GripY=(Thrust?4.:10.)+Travel*(5.*Slice*Slice-Sign*Slice*(Thrust?8.:14.)*Side);
 const double GripZ=Thrust?-3.-Slice*Slice*5.:-9.-Travel*(Heavy?10.:Sign*5.)*Slice;
 const FVector Handle(GripX,FMath::Lerp(33.,GripY,InView),FMath::Lerp(-36.,GripZ,InView));
 // Resolve the authored striking socket to the exact sightline at contact,
 // regardless of combo, accessibility scale, frame rate or hit confirmation.
 const FVector Strike(Shape.Reach,0,Shape.Offset);
 const double Radius=Strike.Size()*Shape.Size;
 const double Forward=FMath::Sqrt(FMath::Max(1.,Radius*Radius-GripY*GripY-GripZ*GripZ));
 FRotator Direction=FVector(Forward,-GripY,-GripZ).Rotation();
 Direction.Yaw+=-Slice*Sign*Shape.Sweep*Side*Amplitude;
 Direction.Pitch+=-Slice*(Heavy?1.:Sign)*Shape.Drop*Amplitude+Brake*6.;
 Direction.Yaw=FMath::Lerp(31.,Direction.Yaw,InView);
 Direction.Pitch=FMath::Lerp(-42.,Direction.Pitch,InView);
 Direction.Roll=Sign*A.Roll*(Heavy?.56:1.)+Motion*(A.Bank*Slice+Sign*(Recovery*9.-Wind*13.));
 const FQuat Align=FQuat::FindBetweenNormals(Strike.GetSafeNormal(),FVector::ForwardVector);
 return FTransform(Direction.Quaternion()*Align,Handle,FVector(Shape.Size));
}
FTransform Swing(int Id,double Phase,int Combo,bool Heavy)
{
 return Solve(Id,Phase,Combo,Heavy,1.,false);
}
FTransform Sleeve(const FTransform& Pose,double Motion)
{
 // A shared ball joint. Follow a fraction of the wrist twist so the arm
 // doesn't somersault when the fist rolls through a backhand.
 const FVector Wrist=Pose.TransformPosition(FVector(-.42,6.27,-2.42));
 const FVector Arm=FVector(12.,24.,-39.)-Wrist;
 auto R=Arm.Rotation();
 const auto Up=R.UnrotateVector(Pose.GetRotation().GetAxisZ());
 R.Roll=Motion*.44*FMath::RadiansToDegrees(FMath::Atan2(Up.Y,FMath::Max(.36,Up.Z)));
 const double Scale=Pose.GetScale3D().X;
 return FTransform(R,Wrist,FVector(Arm.Size()/42.,Scale,Scale));
}
const TCHAR* Hand(int Id,bool Cuff)
{
 static const TCHAR* const Gloves[]={TEXT("tackle_fist"),TEXT("tackle_fist_1"),TEXT("tackle_fist_2"),TEXT("tackle_fist_3")};
 static const TCHAR* const Sleeves[]={TEXT("tackle_cuff"),TEXT("tackle_cuff_1"),TEXT("tackle_cuff_2"),TEXT("tackle_cuff_3")};
 return Cuff?Sleeves[Id%4]:Gloves[Id%4];
}
}
const TCHAR* FFluxBladeView::Asset(int32 Id)
{
 static const TCHAR* const Files[]={
  TEXT("tackle00"),TEXT("tackle01"),TEXT("tackle02"),TEXT("tackle03"),TEXT("tackle04"),TEXT("tackle05"),
  TEXT("tackle06"),TEXT("tackle07"),TEXT("tackle08"),TEXT("tackle09"),TEXT("tackle10"),TEXT("tackle11"),
  TEXT("tackle12"),TEXT("tackle13"),TEXT("tackle14"),TEXT("tackle15"),TEXT("tackle16"),TEXT("tackle17"),
  TEXT("tackle18"),TEXT("tackle19"),TEXT("tackle20"),TEXT("tackle21"),TEXT("tackle22"),TEXT("tackle23"),
  TEXT("tackle24"),TEXT("tackle25"),TEXT("tackle26"),TEXT("tackle27"),TEXT("tackle28"),TEXT("tackle29"),
  TEXT("tackle30"),TEXT("tackle31"),TEXT("tackle32"),TEXT("tackle33"),TEXT("tackle34"),TEXT("tackle35")};
 static_assert(UE_ARRAY_COUNT(Files)*4==TackleView::Total);
 if(EdgeLaw::Armature(Id))return Armature::Preview(Id);
 return TackleView::Valid(Id)?Files[Id/4]:TEXT("");
}
bool FFluxBladeView::Bind(AField& Field,int32 Id,bool OnePiece)
{
 if(!Field.Eye||!Field.Weapon||!TackleView::Valid(Id))return false;
 if(Current==Id&&Body.IsValid()&&Fist.IsValid()&&Cuff.IsValid()&&Wake.IsValid()&&Links.Ready(Id))return true;
 if(Preparing!=Id){
  // An interrupted preparation invalidates the whole hidden assembly.
  // Never keep a hand from a partially prepared, differently dyed item.
  ReplaceHands=!Fist.IsValid()||!Cuff.IsValid()||Current<0||Current%4!=Id%4||
    EdgeLaw::Armature(Id)||EdgeLaw::Armature(Current);
  Preparing=Id;PrepareStep=0;Current=INDEX_NONE;
 }
 if(PrepareStep==0){
  const bool Joint=!Links.Ready(Id)&&EdgeLaw::Armature(Id);
  if(!Links.Bind(Field,Id,OnePiece))return false;
  PrepareStep=ReplaceHands?1:3;
  if(OnePiece&&Joint)return false;
 }
 if(PrepareStep==1){
  if(!Fist.IsValid())Fist=TackleView::Piece(Field);
  FluxLoadMesh(Fist.Get(),TackleView::Hand(Id,false));
  GloveLight=TackleView::Finish(Fist.Get(),Id);
  PrepareStep=2;
  if(OnePiece)return false;
 }
 if(PrepareStep==2){
  if(!Cuff.IsValid())Cuff=TackleView::Piece(Field);
  FluxLoadMesh(Cuff.Get(),TackleView::Hand(Id,true));
  CuffLight=TackleView::Finish(Cuff.Get(),Id);
  PrepareStep=3;
  if(OnePiece)return false;
 }
 if(!Body.IsValid())Body=TackleView::Piece(Field);
 if(!Wake.IsValid())Wake=TackleView::Piece(Field);
 if(EdgeLaw::Armature(Id))FluxLoadMesh(Body.Get(),FString::Printf(TEXT("armbody%d"),Id));
 else FluxLoadMesh(Body.Get(),Asset(Id));
 Lamp=TackleView::Finish(Body.Get(),Id);
 Preparing=INDEX_NONE;PrepareStep=0;
 if(!Body->GetNumSections()||!Fist->GetNumSections()||!Cuff->GetNumSections())return false;
 if(!Trail.IsValid()){
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
  if(Base)Trail=UMaterialInstanceDynamic::Create(Base,Wake.Get());
  if(Trail.IsValid())Wake->SetMaterial(0,Trail.Get());
 }
 Current=Id;
 return true;
}
void FFluxBladeView::Prepare(AField& Field,float Dt)
{
 if(Dt<=0.f||!Field.P||!Field.Ready||Field.Dead||Field.Clear||Field.HP<=0||Field.Wait>0||
    Field.Menu||Field.Quick.Active||Field.Proof.Console||Field.Swap>0||Field.Reload>0||
    Field.Firing||Field.Fire>0||Field.Aim>.05f||Field.Blades.Active()||Drawn||Dt>.052f)return;
#if !UE_BUILD_SHIPPING
 static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicBladeDraw"));
 if(Classic)return;
#endif
 const int32 Id=Field.P->Edges.Worn();
 if(Watch!=Id){
  Watch=Id;Quiet=0;
  if(Preparing!=INDEX_NONE&&Preparing!=Id){
   Preparing=INDEX_NONE;PrepareStep=0;
#if !UE_BUILD_SHIPPING
   ++Cancelled;
#endif
  }
 }
 if(Current==Id||!TackleView::Valid(Id))return;
 Quiet+=Dt;
 if(Quiet<.075f)return;
#if !UE_BUILD_SHIPPING
 const double Start=ArsenalBudget::Measure()?FPlatformTime::Seconds():0.;
#endif
 Bind(Field,Id,true);
#if !UE_BUILD_SHIPPING
 if(Start>0){PrepareMS=(FPlatformTime::Seconds()-Start)*1000.;++Prepared;}
#endif
}
void FFluxBladeView::RestoreWeapon(AField& Field)
{
 // Respect an intervening reset, model swap or animation owned elsewhere.
 if(auto* Gun=Lowered.Get();Gun&&Gun==Field.Weapon.Get()&&Gun->GetRelativeTransform().Equals(Presented,.0001))
  Gun->SetRelativeTransform(Baseline);
 Lowered.Reset();
}
void FFluxBladeView::ShowWeapon()
{
 for(auto& Part:Hidden)if(Part.IsValid())Part->SetHiddenInGame(false);
 Hidden.Reset();
}
void FFluxBladeView::Hide(AField& Field)
{
 if(!Drawn)return;
 RestoreWeapon(Field);
 ShowWeapon();
 Links.Hide();
 for(auto* Part:{Body.Get(),Fist.Get(),Cuff.Get(),Wake.Get()})if(Part)Part->SetVisibility(false);
 Drawn=false;
}
void FFluxBladeView::Stow(AField& Field,float Phase,float Motion,bool Continue)
{
 // Never raise a gun for a single frame between buffered strikes.
 const double Sink=Linked?1.:TackleView::Ease(0.,.155,Phase);
 const double Return=Continue?0.:TackleView::Ease(.817,1.,Phase);
 const double Lower=Sink*(1.-Return);
 if(Motion>.01f&&Lower<.9999){
  ShowWeapon();
  auto* Gun=Field.Weapon.Get();
  Baseline=Gun->GetRelativeTransform();
  const FRotator Offset(-25.*Lower*Motion,8.*Lower*Motion,13.*Lower*Motion);
  const FVector Slide(-3.*Motion*Lower,11.*Motion*Lower,-54.*Lower);
  const FTransform Display(Offset.Quaternion()*Baseline.GetRotation(),Baseline.GetLocation()+Slide,Baseline.GetScale3D());
  Gun->SetRelativeTransform(Display);
  Presented=Gun->GetRelativeTransform();
  Lowered=Gun;
  return;
 }
 if(!Holstered()){
  // Only restore the components that were visible to this rig on entry.
  TArray<USceneComponent*> Tree;
  Field.Weapon->GetChildrenComponents(true,Tree);
  Tree.Add(Field.Weapon.Get());
  for(auto* Node:Tree)if(IsValid(Node)&&!Node->bHiddenInGame){
   Hidden.Add(Node);Node->SetHiddenInGame(true);
  }
 }
 // Reassert only nodes this swing hid. Leave independent view settings alone.
 for(const auto& Ref:Hidden)if(auto* Node=Ref.Get())if(!Node->bHiddenInGame)Node->SetHiddenInGame(true);
}
void FFluxBladeView::RenderWake(int32 Id,float Phase,int32 Combo,bool Heavy,float Motion,float Flash,bool Impact)
{
 const float Hit=Contact(Heavy);
 if(Motion<=.01f||Flash<=.001f||!Trail.IsValid()||Phase<=Hit-.16f||Phase>=Hit+.22f){
  Wake->SetVisibility(false);return;
 }
 const auto Cut=TackleView::ShapeFor(Id);
 const bool Moving=EdgeLaw::Armature(Id);
 const bool Thrust=Moving?Armature::Profile(Id).Thrust:Id/12==4||Id/12==6||Id/12==10;
 const auto* Player=Cast<AField>(Wake->GetOwner());
 const double Envelope=TackleView::Ease(Hit-.16f,Hit-.05f,Phase)*(1.-TackleView::Ease(Hit+.06f,Hit+.22f,Phase));
 constexpr int Count=11;
 const bool New=Wake->GetNumSections()==0;
 TArray<FVector> V;
 TArray<int32> Indices;
 V.Reserve(Count*4);
 if(New)Indices.Reserve((Count-1)*24);
 // Both traces share each pose. Keep the strips separate, so uneven frame
 // rates cannot draw a line from the end of the previous combo.
 for(int K=0;K<Count;++K){
  const double U=double(K)/(Count-1);
  const double Time=Phase-(1.-U)*(Heavy?.121:.093)*Motion;
  const auto Core=TackleView::Solve(Id,Time,Combo,Heavy,Motion,Impact);
  const auto Pose=Player?Player->Blades.Arts.Pose(Core,Id,Time,Motion):Core;
  // Reconstruct both animated tips at every history sample. A chain
  // draws the path of the weight instead of a rigid line from the grip.
  const auto Tip=Moving?Armature::Drive(Id,Time,Combo,Heavy,Motion,Impact).Tip:Armature::FPoint{};
  for(int Track=0;Track<2;++Track){
   const double Width=.024+Envelope*U*(Heavy?1.11:.66)*(Track?.36:1.)*Motion;
   const FVector Center=Moving?FVector(Tip.X*(Track?.844:1.),Tip.Y+(Thrust?(Track?-1.74:1.74):0.),Tip.Z):
    Thrust?FVector(Cut.Reach*.87,Track?-2.1:2.1,.24):
    FVector((Track?.81:1.)*Cut.Reach,0,Cut.Offset+(Track?2.5:0.));
   const FVector Span=Thrust?FVector(0,0,Width):FVector(Width,0,0);
   const int N=V.Num();
   V.Add(Pose.TransformPosition(Center-Span));V.Add(Pose.TransformPosition(Center+Span));
   if(K&&New)Indices.Append({N-4,N-3,N,N,N-3,N+1,N,N-3,N-4,N+1,N-3,N});
  }
 }
 if(New)Wake->CreateMeshSection(0,V,Indices,{},{},{},{},false);
 else Wake->UpdateMeshSection(0,V,{},{},{},{});
 const float Intensity=float(Envelope*(Heavy?2.77:1.79))*Flash*Motion;
 Trail->SetVectorParameterValue(TEXT("Color"),TackleView::Swatch(Id,9)*Intensity);
 Wake->SetVisibility(true);
}
void FFluxBladeView::Tick(AField& Field,float Dt,int32 Id,float Playback,int32 ComboIndex,bool Heavy,bool Active)
{
 if(!Active){
  Hide(Field);
  Prepare(Field,Dt);
  return;
 }
#if !UE_BUILD_SHIPPING
 const double BindStart=ArsenalBudget::Measure()?FPlatformTime::Seconds():0.;
#endif
 if(!Field.Ready||Field.Dead||Field.Clear||Field.Menu||!Field.Weapon||
    (!Drawn&&!Field.Weapon->IsVisible())||!FMath::IsFinite(Playback)||!Bind(Field,Id)){
  Hide(Field);return;
 }
 const auto& Strike=Field.Blades;
 if(!Drawn||Strike.Serial!=Serial){
#if !UE_BUILD_SHIPPING
  if(BindStart>0)FirstMS=(FPlatformTime::Seconds()-BindStart)*1000.;
#endif
  Linked=Drawn;
  FirstHits=Strike.Hits;
  Serial=Strike.Serial;
  ContactSampled=false;
  Body->SetVisibility(true);Fist->SetVisibility(true);Cuff->SetVisibility(true);
  Drawn=true;
 }
 const float Motion=FMath::Clamp(Field.Tune[6],0.f,1.f);
 const float Flash=FluxOutput::Lamp(Field.OutputCab.Applied.Flash);
 const float Ambient=FluxOutput::Signal(Field.OutputCab.Applied.Flash);
 const bool Impact=Strike.Contacted&&(Strike.Hits>FirstHits||Strike.WallContact);
 const bool Chain=Strike.Buffered>0.f||(Strike.Repeating&&Field.P&&Field.P->Edges.Repeat);
 float Phase=FMath::Clamp(Playback,0.f,1.f);
 Stow(Field,Phase,Motion,Chain);
 // Render the exact contact pose on the gameplay hit frame, including at
 // low frame rates. After a long hitch prioritize the recovery and draw.
 const float Hit=Contact(Heavy);
 if(!ContactSampled&&Phase>=Hit){
  ContactSampled=true;
  if(Phase-Hit<.115f)Phase=Hit;
 }
 const auto Core=TackleView::Solve(Id,Phase,ComboIndex,Heavy,Motion,Impact);
 const auto Pose=Strike.Arts.Pose(Core,Id,Phase,Motion);
 Body->SetRelativeTransform(Pose);
 Fist->SetRelativeTransform(Pose);
 Cuff->SetRelativeTransform(TackleView::Sleeve(Pose,Motion));
 const float Pulse=FMath::Clamp(1.f-FMath::Abs(Phase-Hit)/.145f,0.f,1.f)*Flash*Motion;
 Links.Tick(Pose,Phase,ComboIndex,Heavy,Motion,Impact,Pulse,Ambient);
 const auto Ink=TackleView::Swatch(Id,9);
 if(Lamp.IsValid())Lamp->SetVectorParameterValue(TEXT("Color"),Ink*(2.15f*Ambient+Pulse*(Heavy?3.65f:1.96f)));
 if(GloveLight.IsValid())GloveLight->SetVectorParameterValue(TEXT("Color"),Ink*(1.28f*Ambient+Pulse*.77f));
 if(CuffLight.IsValid())CuffLight->SetVectorParameterValue(TEXT("Color"),Ink*(1.06f*Ambient+(Impact?Pulse*1.75f:0.f)));
 RenderWake(Id,Phase,ComboIndex,Heavy,Motion,Flash,Impact);
}
#if !UE_BUILD_SHIPPING
bool FFluxBladeView::CheckArmature(int Id,bool Shaded)const
{
 if(!Drawn||Current!=Id||!Links.Check(Id,Shaded))return false;
 for(auto* Mesh:{Body.Get(),Fist.Get(),Cuff.Get()}){
  if(!Mesh||!Mesh->IsVisible()||Mesh->GetRelativeTransform().ContainsNaN()||
     (Shaded&&!Armature::Dressed(Mesh,Id)))return false;
 }
 const auto Grip=Body->GetRelativeTransform();
 const auto Joint=Grip.TransformPosition(FVector(-.42,6.27,-2.42));
 const auto Coat=Cuff->GetRelativeTransform();
 return Grip.Equals(Fist->GetRelativeTransform(),.0001)&&Coat.GetTranslation().Equals(Joint,.0001)&&
  Coat.TransformPosition(FVector(42.,0.,0.)).Equals(FVector(12.,24.,-39.),.0001);
}
#endif
