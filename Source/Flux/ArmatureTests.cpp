#include "BladeView.h"
#include "EdgeLocker.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "EdgeTabs.h"
#include "GearRehearsal.h"
#include "VocationMastery.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace TackleView
{
 FTransform Solve(int Id,double Phase,int Combo,bool Heavy,double Motion,bool Impact);
 FTransform Sleeve(const FTransform& Pose,double Motion);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArmatureLocker,"Flux.Arsenal.Armature.Locker",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArmatureLocker::RunTest(const FString&)
{
 // Recreate the arrays serialized by a fully collected twelve-family save.
 FFluxEdgeLocker B;
 for(int Id=0;Id<144;++Id){
  B.Stock.Add(1+Id%11);
  B.Tune.Add(Id%6);
 }
 for(int K=0;K<12;++K){
  B.Forms.Add(1<<(2*((K%3)*4)));
  B.XP.Add(3920+K);B.Techniques.Add(21*K);
 }
 B.Equipped=143;B.Repeat=false;B.Layout=2;
 const auto Old=B;
 B.Repair();
 B.Repair();
 if(!TestTrue(TEXT("Old locker grows once and keeps the current build"),B.Total()==162&&
  B.Worn()==143&&!B.Repeat&&B.Layout==2&&B.Stock.Num()==EdgeLaw::Count&&B.Tune.Num()==EdgeLaw::Count&&
  B.XP.Num()==EdgeLaw::Families&&B.Forms.Num()==EdgeLaw::Families&&B.Techniques.Num()==EdgeLaw::Families))return false;
 for(int Id=0;Id<144;++Id){
  const int K=EdgeLaw::Family(Id);
  if(!TestTrue(TEXT("Every original quantity, upgrade, fork and skill is retained"),
   B.Copies(Id)==Old.Copies(Id)&&B.Temper(Id)==Old.Temper(Id)&&
   B.Marks(K)==Old.Marks(K)&&B.Skill(K)==Old.Skill(K)&&B.ArtChoice(K)==Old.ArtChoice(K)))return false;
 }
 for(int Id=144;Id<EdgeLaw::Count;++Id){
  const int K=EdgeLaw::Family(Id);
  if(!TestTrue(TEXT("Only the new first styles are gifted"),B.Copies(Id)==int(Id%12==0)&&
   !B.Temper(Id)&&!B.Marks(K)&&!B.Skill(K)&&!B.ArtChoice(K)))return false;
 }
 TSet<int> Found;
 for(int K=0;K<198;++K){
  const int Id=B.Award(K+1,1000,591,true);
  if(!TestTrue(TEXT("Each gated style drops before duplicates"),EdgeLaw::Armature(Id)&&
    !EdgeLaw::Starter(Id)&&!Found.Contains(Id)))return false;
  Found.Add(Id);
 }
 if(!TestTrue(TEXT("All new gear can be collected"),B.Total()==EdgeLaw::Count&&Found.Num()==198))return false;
 int Links[EdgeLaw::Families]={};
 for(int Id=0;Id<FluxClasses::Count;++Id){
  const int K=FluxMastery::Armature(Id);
  if(!TestTrue(TEXT("New class affinity supplements both older families"),
     EdgeLaw::Mechanical(K)&&FluxMastery::Edge(Id,K)&&FluxMastery::Edge(Id,FluxMastery::Companion(Id))&&
     FluxMastery::Edge(Id,FluxMastery::Kits[Id].Edge)))return false;
  const int Tide=FluxMastery::TideBlade(Id);
  if(!TestTrue(TEXT("Fourth class affinity"),Tide>=EdgeLaw::Shunt&&Tide<EdgeLaw::Families&&FluxMastery::Edge(Id,Tide)))return false;
  ++Links[Tide];++Links[K];
 }
 for(int K=12;K<EdgeLaw::Families;++K){
  const int Id=K*12+11;
  if(!TestTrue(TEXT("Even affinity and reel distribution"),Links[K]==int(FluxClasses::Count)/(K<EdgeLaw::Shunt?12:6)&&
     EdgeLaw::Family(GearRehearsal::Example(GearRehearsal::Models+K))==K&&EdgeTabs::Jump(K,0,-1)==K-12))return false;
  int Alloy=2000;
  if(!TestTrue(TEXT("Locked choice fails without consuming the last fitted build"),
     !B.Recall(Id,0,127)&&B.Equip(Id)&&B.Adapt(Id,Alloy)&&B.Gain(Id,3900)))return false;
  for(int N=0;N<EdgeLaw::Nodes;++N){
   B.Forms[K]=0;
   for(int P=N-N%4;P<N;++P)if(!B.Learn(K,P)||!B.Learn(K,P))return TestTrue(TEXT("Skill prerequisite"),false);
   for(int L=0;L<EdgeLaw::Cap(N);++L)if(!B.Learn(K,N))return TestTrue(TEXT("Skill rank"),false);
   if(!TestTrue(TEXT("Reach all skill caps"),!B.Learn(K,N)&&EdgeLaw::Rank(B.Skill(K),N)==EdgeLaw::Cap(N)))return false;
  }
  const int Code=B.Skill(K);
  for(int Bits=0;Bits<256;++Bits){
   if(!TestTrue(TEXT("Recall every unlocked branch and opt-out combination"),
     B.Recall(Id,Code,Bits)&&B.Worn()==Id&&B.Skill(K)==Code&&B.ArtChoice(K)==Bits))return false;
  }
 }
 B.Repair();
 TestEqual(TEXT("Highest item survives repair"),B.Worn(),359);
 TestEqual(TEXT("Highest fork survives repair"),B.ArtChoice(29),255);
 TestEqual(TEXT("Last reel"),GearRehearsal::Count,198);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArmaturePoses,"Flux.Arsenal.Armature.Poses",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArmaturePoses::RunTest(const FString&)
{
 const FString Root=FPaths::ProjectContentDir();
 auto Bytes=[&](const FString& Relative){return IFileManager::Get().FileSize(*(Root/Relative));};
 TSet<FString> Names;
 auto Model=[&](const FString& Name){
  if(Names.Contains(Name)||Bytes(TEXT("Models")/(Name+TEXT(".tri")))<12000)return false;
  Names.Add(Name);return true;
 };
 auto Vector=[](Armature::FPoint P){return FVector(P.X,P.Y,P.Z);};
 int Samples=0;
 for(int Id=144;Id<EdgeLaw::Count;++Id){
  const int Kind=EdgeLaw::Family(Id);
  const auto& D=Armature::Layout(Id);
  if(!TestTrue(TEXT("Card, complete studio model and playable core"),
    Bytes(FString::Printf(TEXT("Portraits/Tackle%d.png"),Id))>4096&&Model(FFluxBladeView::Asset(Id))&&
    Model(FString::Printf(TEXT("armbody%d"),Id))))return false;
  for(int J=0;J<D.Links;++J)if(!TestTrue(TEXT("Distinct rigid part"),
     Model(FString::Printf(TEXT("armjoint%d_%d"),Id,J))))return false;
  for(int Combo=0;Combo<3;++Combo)for(const bool Heavy:{false,true})
  for(const double Motion:{0.,.5,1.})for(const bool Impact:{false,true}){
   const auto H=FFluxBladeView::Contact(Heavy);
   const auto Hand=TackleView::Solve(Id,H,Combo,Heavy,Motion,Impact);
   const auto Moving=Armature::Drive(Id,H,Combo,Heavy,Motion,Impact);
   const auto Contact=Hand.TransformPosition(Vector(Moving.Tip));
   if(!TestTrue(TEXT("Moving socket meets the reticle exactly on the gameplay frame"),
     Contact.X>52.&&FMath::Abs(Contact.Y)<.002&&FMath::Abs(Contact.Z)<.002))return false;
   for(int N=0;N<=100;++N){
    const auto T=N/100.;
    const auto Pose=TackleView::Solve(Id,T,Combo,Heavy,Motion,Impact);
    const auto Arm=TackleView::Sleeve(Pose,Motion);
    const auto Links=Armature::Drive(Id,T,Combo,Heavy,Motion,Impact);
    const auto Joint=Pose.TransformPosition(FVector(-.42,6.27,-2.42));
    if(Pose.ContainsNaN()||Arm.ContainsNaN()||!Pose.GetRotation().IsNormalized()||
       !Arm.GetRotation().IsNormalized()||!Arm.GetLocation().Equals(Joint,.0001)||
       !Arm.TransformPosition(FVector(42.,0.,0.)).Equals(FVector(12.,24.,-39.),.0001)||
       Links.Count!=D.Links||Pose.TransformPosition(Vector(Links.Tip)).X<6.){
     AddError(FString::Printf(TEXT("Invalid armature transform %d combo %d phase %d"),Id,Combo,N));return false;
    }
    for(int J=0;J<D.Links;++J){
     const auto& M=Links.Link[J];
     const FVector Anchor(M.X,M.Y,M.Z);
     if(Anchor.ContainsNaN()||!FRotator(M.Pitch,M.Yaw,M.Roll).Quaternion().IsNormalized())
      return TestTrue(TEXT("Finite rigid link"),false);
     if(Kind==EdgeLaw::Flail&&J&&!Vector(Links.Link[J-1].Forward((D.Tip-D.Pole-D.Width)/(D.Links-1))).Equals(Anchor,.0001))
      return TestTrue(TEXT("No open chain link"),false);
     if(Kind==EdgeLaw::Claw&&J>=3&&!Vector(Links.Link[J-3].Forward(.49*(D.Tip-D.Pole))).Equals(Anchor,.0001))
      return TestTrue(TEXT("No open knuckle"),false);
    }
    ++Samples;
   }
  }
 }
 for(int I=EdgeLaw::Classic;I<EdgeLaw::Families;++I)for(int J=0;J<4;++J){
  const int N=EdgeLaw::Sound(I,false)+J;
  const auto Length=Bytes(FString::Printf(TEXT("Audio/%d.pcm"),N));
  if(!TestTrue(TEXT("Short mono strike cue"),Length>12000&&Length<96000&&!(Length%2)))return false;
 }
 TestEqual(TEXT("Independent assemblies, bodies and links"),Names.Num(),1269);
 TestEqual(TEXT("Animation samples"),Samples,785376);
 TestTrue(TEXT("Out of range returns no model"),!*FFluxBladeView::Asset(360));
 TestTrue(TEXT("Shunt requires a close first heavy contact"),
  Armature::Punch(EdgeLaw::Shunt,2,0,157.,false,false,130.f,150.f)>1.3f&&
  Armature::Punch(EdgeLaw::Shunt,2,1,157.,false,false,130.f,150.f)==1.f);
 TestTrue(TEXT("Gaff and scythe reward different openings"),
  Armature::Punch(EdgeLaw::Gaff,0,0,332.,false,false,83.f,150.f)>1.27f&&
  Armature::Punch(EdgeLaw::Reaper,0,0,157.,false,false,83.f,150.f)==1.f&&
  Armature::Punch(EdgeLaw::Reaper,0,0,157.,false,false,145.f,150.f)>1.22f);
 TestEqual(TEXT("Boss cap"),Armature::Power(60.f,1000.f,true),12.f);
 TestEqual(TEXT("Ordinary damage"),Armature::Power(60.f,1000.f,false),60.f);
 TestEqual(TEXT("Five targets restore sixteen"),Armature::Mana(EdgeLaw::Chime,5),16.f);
 TestTrue(TEXT("Narrow blade clears the tighter angle"),Armature::SweepWidth(EdgeLaw::Foil)<Armature::SweepWidth(EdgeLaw::Gale));
 return !HasAnyErrors();
}
#endif
