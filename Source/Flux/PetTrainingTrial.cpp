#include "Field.h"
#include "PetTrainingChecks.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetTrainingTest,"Flux.Pets.Training",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetTrainingTest::RunTest(const FString&)
{
 if(!TestEqual(TEXT("Route, debt, timing and saturation checks"),PetTraining::Checks::Verify(),0))return false;
 // Legacy layouts carry only XP, two-bit ranks and medals. The new combat
 // state is recomputed for every profile and cannot leak into a save.
 for(int Pair=0;Pair<3;++Pair){
  auto* P=NewObject<UFluxSave>();
  FieldPet::Repair(*P);
  P->PetMedals={0,1,8,48,100};P->PetSlot=Pair+1;
  PetLaurel::Repair(*P);
  for(int Id=1;Id<=FieldPet::Count;++Id){
   P->PetXP[Id-1]=FieldPet::MaxXP;
   P->PetTrees[Id-1]=PetLaurel::Plan(Id,Pair,12);
  }
  TArray<uint8> Record;
  if(!UGameplayStatics::SaveGameToMemory(P,Record))return false;
  auto* Saved=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Record));
  if(!Saved)return false;
  FieldPet::Repair(*Saved);
  for(int Id=1;Id<=FieldPet::Count;++Id){
   PetTraining::FPractice Loaded;
   const int Code=FieldPet::Code(*Saved,Id);
   Loaded.Select(Id,Code,FieldPet::Level(FieldPet::XP(*Saved,Id)));
   if(!Loaded.Knows(Pair)||!Loaded.Knows((Pair+1)%3)||Loaded.Knows((Pair+2)%3))return false;
   const auto& Rule=PetTraining::Rule(Id,Pair);
   Loaded.Offer(PetTraining::Checks::Action(Rule.Start));
   Loaded.Offer(PetTraining::Checks::Action(Rule.End));
   if(!Loaded.Take(Pair))return false;
   if(Saved->PetSlot!=P->PetSlot||Saved->PetTrees!=P->PetTrees||Saved->PetXP!=P->PetXP||
      Saved->PetMedals!=P->PetMedals)return false;
   PetTraining::FPractice NewSlot;
   NewSlot.Select(Id,Code,12);
   if(!NewSlot.Tracks[Pair].Ready()||NewSlot.Tracks[Pair].Left||NewSlot.Boost().Any())return false;
  }
  TArray<uint8> After;
  if(!UGameplayStatics::SaveGameToMemory(Saved,After)||Record!=After)return false;
 }
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxPetTrainingTrial(AField& F,float Previous)
{
 struct FCase
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Original,Loan;
  TArray<uint8> Story,Parked;
  int Checks=0,Views=0,Routes=0;
  bool Done=false;
 };
 static FCase Run;
 if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
 if(Run.Done)return;
 const auto* Flags=FCommandLine::Get();
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& Team=F.Pets;
 auto& R=F.Proof;
 auto Finish=[&](bool OK){
  F.TrialFail|=!OK;Run.Done=true;
  UE_LOG(LogTemp,Display,TEXT("FluxPetTraining %s checks=%d views=%d routes=%d saves=0 t=%.2f"),
      F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Checks,Run.Views,Run.Routes,F.Clock);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Showcase||F.TrialFail||!PC||!F.P||
    F.P->ReadOnly()||F.P->SaveRevision()||F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxPetTraining"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))||F.Clock>6.f+.21f*FieldPet::Count*FieldPet::Trees){Finish(false);return;}
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("FluxPetTraining FAIL %s time=%.3f pet=%d mask=%d route=%d menu=%d desk=%d pairs=%d"),
          Text,F.Clock,Team.Id,Team.Training.Mask,Run.Routes,F.Menu,F.PetDesk.Active,F.PetDesk.Pairs);
   Finish(false);
  }
  return OK;
 };
 auto At=[&](float T){return Previous<T&&F.Clock>=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,float T){
  if(At(T)||At(T+.066f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Snap=[&](const TCHAR* Name){
  ++Run.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
      (FString(TEXT("Training"))+Name+TEXT(".png")),false,false);
 };
 auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
 if(At(.16f)){
  Run.Original=F.P.Get();Run.Story=Bytes(F.P.Get());
  R.Enter(F,true);
  if(!Check(R.Active&&R.Console&&R.Loan&&F.P!=F.Story&&!Run.Story.IsEmpty(),TEXT("loan")))return;
  Run.Loan=F.P.Get();Run.Parked=Bytes(F.P.Get());
 }
 Key(EKeys::G,.34f);
 if(At(.51f)){
  if(!Check(R.GardenActive()&&R.Console&&F.P.Get()!=Run.Loan.Get()&&F.P.Get()!=Run.Original.Get()&&
            R.Garden.Draft.Pet==FieldPet::Nori,TEXT("detached Garden")))return;
  R.Garden.Draft.Layout=1;
 }
 Key(EKeys::Gamepad_FaceButton_Bottom,.60f);
 Key(EKeys::K,.85f);Key(EKeys::P,1.06f);Key(EKeys::Gamepad_LeftThumbstick,1.29f);
 if(At(1.51f)){
  if(!Check(F.PetDesk.Pairs&&F.PetDesk.Pair==0&&!Team.Training.Mask,TEXT("preview only")))return;
  Snap(TEXT("Pairs"));
 }
 Key(EKeys::Gamepad_FaceButton_Bottom,1.62f);
 if(At(1.85f)){
  if(!Check(!F.PetDesk.Pairs&&F.PetDesk.Active&&Team.Training.Mask==3&&
           FieldPet::Code(*F.P,FieldPet::Nori)==PetLaurel::Plan(FieldPet::Nori,0,12),TEXT("two finishers")))return;
  F.PetDesk.Index=9;
  Snap(TEXT("Node"));
 }
 Key(EKeys::Tab,2.f);
 if(At(2.23f)){
  if(!Check(Team.Playing(F)&&F.Bots.Num()==SpellGarden::Targets&&!R.Current.Started,TEXT("unscored line")))return;
  Team.Reset(F);F.Magic.Mana=F.Magic.MaxMana;
 }
 Key(EKeys::One,2.37f);
 if(At(2.55f)){
  if(!Check(F.Magic.Casts[0]==1&&Team.Training.Tracks[1].Left>0,TEXT("cast primes river song")))return;
  Snap(TEXT("Armed"));
 }
 Key(EKeys::Two,2.71f);
 if(At(2.91f)){
  const auto& T=Team.Training.Tracks[1];
  if(!Check(F.Magic.Casts[1]==1&&!T.Pending&&T.Rest>11&&T.Notice>0,TEXT("different school spent")))return;
  Snap(TEXT("Spent"));
 }
 // Force only the external contact event and assist timer. Effects still
 // go through the real guard, hit resolver and safe partner tick.
 constexpr int Routes=FieldPet::Count*FieldPet::Trees;
 for(int Index=0;Index<Routes;++Index){
  if(!At(3.21f+.21f*Index))continue;
  using E=PetTraining::EStep;
  using S=FieldPet::EStat;
  const int Pet=Index/3+1,Tree=Index%3;
  if(!Check(R.GardenActive()&&!F.Bots.IsEmpty()&&F.P.Get()!=Run.Loan.Get()&&F.P!=F.Story,TEXT("isolated route")))return;
  auto& P=*F.P;
  P.PetSlot=Pet;
  P.PetTrees[Pet-1]=PetLaurel::Plan(Pet,Tree,12);
  Team.Reset(F);Team.Cooldown=6.f;
  F.HP=P.MaxHP();F.Shield=0;
  F.Heal=F.Pulse=F.DashCD=8.f;F.Ammo=0;F.Swap=0;F.Magic.Mana=0;
  for(auto& B:F.Bots)B.Stun=0;
  const auto& Skill=PetTraining::Rule(Pet,Tree);
  const auto& T=Team.Training.Tracks[Tree];
  const auto& Gain=Skill.Gain;
  auto Event=[&](E Step){
   if(Step==E::Melee&&!F.Bots.IsEmpty())Team.Strike(F,F.Bots[0].Actor,Wildhunt::Body(F.Bots[0]));
   else if(Step==E::Assist){
    Team.Cooldown=0;Team.Tick(F,.01f);Team.Tick(F,.36f);
   }else if(Step==E::Cast||Step==E::Other)Team.LinkCast(F,Step==E::Other?7:1);
   else if(!F.Bots.IsEmpty()){
    TGuardValue<float> Aim(F.Aim,Step==E::Aim?1.f:0.f);
    Team.Shot(F,F.Bots[0],Step==E::Crit,0);
   }
  };
  Event(Skill.Start);
  if(!Check(T.Left>0&&!T.Pending&&Team.Training.Knows((Tree+1)%3),TEXT("two-skill opener")))return;
  Event(Skill.End);
  if(!Check(T.Pending&&!T.Left&&T.Rest==PetTraining::Recovery,TEXT("one pending reward")))return;
  const float Mana=F.Magic.Mana,Before=Team.Cooldown,PriorShield=F.Shield;
  const float Overflow=FMath::Min(PriorShield+P.MaxHP()*.01f*Gain.Gift.Read(S::Cure),P.MaxHP()*.24f);
  Team.Tick(F,.01f);
  if(!Check(!T.Pending&&T.Rest>11&&T.Loaded==Gain.Next.Any()&&
            (Gain.Gift.Read(S::Mana)<=0||F.Magic.Mana>Mana)&&
            (Gain.Gift.Read(S::Rounds)<=0||(F.Ammo>0&&F.Ammo<=P.Magazine()))&&
            (Gain.Gift.Read(S::Guard)<=0||F.Shield>0)&&(!Gain.Surplus||(F.Shield+.001f>=Overflow&&F.Shield<=P.MaxHP()*.24f+.001f))&&
            (Gain.Gift.Read(S::Evade)<=0||F.DashCD<8.f)&&
            (Gain.Gift.Read(S::Nova)<=0||F.Pulse<8.f)&&(Gain.Gift.Read(S::Mend)<=0||F.Heal<8.f)&&
            (Gain.Advance<=0||Team.Cooldown<Before-.1f)&&
            (Gain.Stagger<=0||F.Bots.ContainsByPredicate([&](const FHostile& B){return B.Stun>=Gain.Stagger;}))&&
            (Gain.Mark<=0||(Team.Marked.IsValid()&&Team.MarkScale>=Gain.Mark)),TEXT("effects applied within caps")))return;
  if(T.Loaded){
   // Burr's first attack can schedule a delayed echo. Let that hit resolve
   // before asking for another primary. It must leave the next boost intact.
   if(Team.Follow>0){
    const int BeforeEcho=Team.Contacts;
    Team.Tick(F,Team.Follow+.001f);
    if(!Check(Team.Follow<=0&&T.Loaded&&Team.Training.Boost().Any()&&Team.Contacts>BeforeEcho,
              TEXT("echo lands without spending primary boost")))return;
    UE_LOG(LogTemp,Display,TEXT("FluxPetTraining echo PASS pet=%d tree=%d"),Pet,Tree);
   }
   const int BeforePrimary=Team.Contacts;
   Event(E::Assist);
   if(!Check(!T.Loaded&&Team.Contacts>BeforePrimary&&!Team.Training.Boost().Any(),TEXT("primary boost spent once")))return;
  }
  P.PetSlot=0;Team.Sync(F);P.PetSlot=Pet;Team.Sync(F);
  if(!Check(Team.Training.Tracks[Tree].Rest>10&&!Team.Training.Tracks[Tree].Left,TEXT("dismiss cannot erase debt")))return;
  ++Run.Routes;
 }
 constexpr float Leave=3.45f+.21f*Routes;
 Key(EKeys::M,Leave);Key(EKeys::G,Leave+.24f);
 if(At(Leave+.49f)){
  if(!Check(!R.GardenActive()&&R.Console&&!Team.Training.Mask&&!R.Current.Started&&!F.ProofPending&&
             F.P.Get()==Run.Loan.Get()&&Bytes(F.P.Get())==Run.Parked&&
             F.Story.Get()==Run.Original.Get()&&Bytes(F.Story.Get())==Run.Story,TEXT("loan and campaign unchanged")))return;
  Finish(Run.Routes==Routes&&Run.Views==4);
 }
}
#endif
