#include "IsleTargets.h"
#include "IsleRun.h"
#include "Field.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
namespace FluxArmory
{
 int32 Group(int32);
 const TCHAR* FilterName(int32);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTargetListProof,"Flux.Expedition.WeaponFinder",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTargetListProof::RunTest(const FString&)
{
 using namespace BrassIsles;
 using Desk=FTargetList;
 UFluxSave* P=NewObject<UFluxSave>();
 P->JourneyId=1;
 Desk R;
 if(!TestTrue(TEXT("Fresh profile without a pin"),P->Isles.Pin==-1&&P->Owned.Num()>=2))return false;
 const int GunId=P->Equipped,Count=P->GunCount();
 P->Rolls[GunId].Favorite=true;
 P->Isles.Pin=Count-1;
 for(int Level:{1,2,16,24,60,110,345,966,1200,5000}){
  P->Level=Level;
  R.Show(*P,P->Equipped);
  if(!TestTrue(TEXT("Ready plus locked covers every id exactly"),R.Current()==GunId&&R.Open&&
    R.Totals[Desk::ReadyNow]+R.Totals[Desk::Locked]==Count&&
    R.Totals[Desk::Missing]+R.Totals[Desk::Owned]==R.Totals[Desk::ReadyNow]&&
    R.Totals[Desk::Owned]==P->Owned.Num()&&R.Totals[Desk::Stars]==1))return false;
  for(int Mode=0;Mode<Desk::Count;++Mode){
   R.View(*P,Mode,GunId);
   if(R.Results.Num()!=R.Totals[Mode])return TestTrue(TEXT("Counts stay current"),false);
   TSet<int> Seen;
   int Prev=-1;
   for(int Id:R.Results){
    if(Id<0||Id>=Count||Seen.Contains(Id)||P->CanFind(Id)==(Mode==Desk::Locked)||
       P->Gun(Id).Unlock<Prev||(Mode==Desk::Stars&&Id!=GunId)||
       (Mode==Desk::Island&&!Archipelago::Gun(Id)))return TestTrue(TEXT("Invalid sorted result"),false);
    Prev=P->Gun(Id).Unlock;
    Seen.Add(Id);
   }
   const int Number=R.Results.Num();
   R.Index=0;R.Scroll(-1);
   if(!TestTrue(TEXT("Backwards wraps"),R.Index==FMath::Max(0,Number-1)))return false;
   R.Scroll(1);R.Jump(-1);
   if(!TestTrue(TEXT("Page to the final row then wrap"),R.Index==FMath::Max(0,Number-1)/Desk::Rows*Desk::Rows))return false;
   R.Jump(1);
   if(!TestTrue(TEXT("Page returns to first result"),R.Index==0))return false;
  }
 }
 if(!TestTrue(TEXT("Eligible new catalog and protected first finds"),R.Totals[Desk::Island]==48&&R.Totals[Desk::Locked]==3))return false;
 R.View(*P,Desk::ReadyNow,-1);
 const auto Cells=R.Families;
 const auto FilterSizes=R.Counts;
 const int Expected=R.Results.Num();
 int Found=0;
 for(int Index=1;Index<Cells.Num();++Index){
  R.Family=Cells[Index];
  R.List(*P,-1);
  if(!TestTrue(TEXT("Grid and results agree"),R.Results.Num()==FilterSizes[Index]&&R.Results.Num()>0))return false;
  for(int Id:R.Results){
   if(FluxArmory::Group(P->Gun(Id).Model)!=R.Family)return TestTrue(TEXT("Mixed family grid"),false);
   ++Found;
  }
 }
 if(!TestEqual(TEXT("Family filters partition all eligible guns"),Found,Expected))return false;
 R.Find(*P,P->Isles.Pin);
 if(!TestTrue(TEXT("Jump to last ID"),R.Current()==Count-1&&R.Family==0&&R.Lens==Desk::ReadyNow))return false;
 for(int ClassId=0;ClassId<FluxClasses::Count;++ClassId){
  if(!P->ChooseCalling(ClassId,0))return TestTrue(TEXT("Select real class"),false);
  R.View(*P,Desk::Match,-1);
  if(!TestTrue(TEXT("Each class has eligible firearms"),R.Results.Num()>0))return false;
  for(int Id=0;Id<Count;++Id){
   if(R.Results.Contains(Id)!=(P->CanFind(Id)&&FluxMastery::Gun(ClassId,P->Gun(Id).Model)))
     return TestTrue(TEXT("No false class matches or omissions"),false);
  }
 }
 R.Find(*P,GunId);
 R.Query=TEXT("aK47");R.List(*P,-1);
 if(!TestTrue(TEXT("Search ignores case and hyphens"),R.Results.ContainsByPredicate([&](int Id){
  return FCString::Stricmp(P->Gun(Id).Name,TEXT("AK-47"))==0;
 })))return false;
 R.Query=TEXT("qzyxw998816551");R.List(*P,GunId);R.Scroll(-1);R.Jump(1);
 if(!TestTrue(TEXT("No hidden selection in empty results"),R.Current()==-1&&R.Index==0&&R.Families.Num()==1))return false;
 R.Find(*P,MAX_int32);
 if(!TestTrue(TEXT("Damaged pin falls back safely"),R.Current()>=0&&P->Equipped==GunId&&P->Isles.Pin==Count-1&&P->Isles.Target==-1))return false;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 UFluxSave* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 return TestTrue(TEXT("Pinned goal survives independently of the signed target"),Copy&&Copy->Isles.Pin==Count-1&&
    Copy->Isles.Target==-1&&!Copy->Isles.Hall&&Copy->Equipped==GunId);
}
#endif

#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"

void FluxTargetListTrial(AField& F,float Old)
{
 using namespace BrassIsles;
 using Book=FTargetList;
 struct FReader
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int HeldGun=0,Before=0,Pin=-1,Chosen=-1,Visits=0,Frames=0,Views=0,Checks=0;
  bool Ended=false;
 };
 static FReader R;
 if(R.Owner.Get()!=&F||Old<=0){R=FReader{};R.Owner=&F;R.Profile=F.P.Get();}
 if(R.Ended)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& Isle=F.IsleRun;
 auto& D=Isle.Finder;
 const float T=F.Clock;
 auto Check=[&](bool OK,const TCHAR* Message){
  ++R.Checks;
  if(!OK){
   R.Ended=F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("WeaponFinder FAIL %s t=%.2f open=%d/%d lens=%d active=%d rows=%d family=%d grid=%d query=%s typing=%d"),
     Message,T,Isle.Open,D.Open,D.Lens,D.Current(),D.Results.Num(),D.Family,D.Picking,*D.Query,D.Typing);
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&PC&&F.P&&R.Profile.Get()==F.P.Get()&&!F.P->SaveRevision()&&!F.Automation&&!F.Practice&&
     !F.Dead&&!F.Story&&!F.Proof.Active&&T<22.f&&FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&
     FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("private test")))return;
 auto At=[&](float A){return Old<A&&T>=A;};
 auto Hit=[&](float A,FKey Key){
  if(At(A)||At(A+.063f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
    At(A)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float A,float X,float Y){
  if(!At(A))return;
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1024;F.Pointer.Height=768;
  F.Pointer.Px=.8f*X;F.Pointer.Py=96+.8f*Y;
 };
 auto View=[&](const FString& Label){
  ++R.Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Finder")+Label+TEXT(".png")),false,false);
 };
 auto& P=*F.P;
 if(At(.13f)){
  F.Menu=false;F.Ready=true;P.JourneyId=1;P.Level=185;P.Wave=1;P.TrekPaid=P.TrekHall=0;
  P.Isles={};P.CampaignSeed=F.Seed=775;P.QuickEnabled=false;P.Edges.Layout=0;
  F.Sector();F.Spawn=999;
  R.HeldGun=P.Equipped;R.Before=P.Owned.Num();
 }
 if(T>.21f&&!Check(P.Equipped==R.HeldGun&&P.Owned.Num()==R.Before&&!P.TrekHall&&!Isle.Selected&&
      !F.Reel.Active&&F.Trek.Pending,TEXT("preview changes no contract or equipment")))return;
 Hit(.41f,EKeys::I);
 Hit(.71f,EKeys::Gamepad_LeftThumbstick);
 if(At(1.19f)){
  if(!Check(D.Open&&D.Neutral&&D.Lens==Book::ReadyNow&&D.Results.Num()>160&&F.Reel.Playing==
    FReel::Gun(P.Gun(D.Current()).Model)&&F.Reel.Count()==72&&F.Reel.Frame>=0,TEXT("rendered example")))return;
  R.Frames=F.Reel.Frame;View(TEXT("Ready"));
 }
 if(At(1.43f)&&!Check(F.Reel.Frame!=R.Frames,TEXT("preview animates")))return;
 Hit(1.54f,EKeys::Gamepad_DPad_Right);Hit(1.79f,EKeys::Gamepad_DPad_Down);
 if(At(1.96f)&&!Check(D.Index==8,TEXT("select by page and direction")))return;
 Hit(2.04f,EKeys::Gamepad_RightShoulder);Hit(2.28f,EKeys::Gamepad_RightShoulder);
 if(At(2.65f)){
  if(!Check(D.Lens==Book::Match&&D.Current()>=0&&FluxMastery::Gun(P.Calling(),P.Gun(D.Current()).Model),TEXT("class match")))return;
  View(TEXT("Match"));++R.Visits;
 }
 Hit(2.83f,EKeys::Gamepad_FaceButton_Top);
 Hit(3.11f,EKeys::Gamepad_DPad_Right);
 if(At(3.29f)){
  if(!Check(D.Picking&&D.Cell==1,TEXT("open family picker")))return;
  View(TEXT("Family"));
 }
 Hit(3.48f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(3.75f)){
  if(!Check(D.Family>0&&!D.Picking&&D.Results.Num()>0,TEXT("family filter")))return;
  ++R.Visits;
 }
 Hit(3.93f,EKeys::Gamepad_RightThumbstick);
 Hit(4.18f,EKeys::Slash);
 Hit(4.38f,EKeys::A);Hit(4.58f,EKeys::K);Hit(4.78f,EKeys::Four);Hit(4.98f,EKeys::Seven);
 if(At(5.37f)){
  if(!Check(D.Typing&&D.Query==TEXT("AK47")&&D.Current()>=0&&
      FCString::Stricmp(P.Gun(D.Current()).Name,TEXT("AK-47"))==0,TEXT("punctuation-insensitive search")))return;
  View(TEXT("Search"));++R.Visits;
 }
 Hit(5.51f,EKeys::Z);
 if(At(5.69f)){
  if(!Check(D.Typing&&D.Current()==INDEX_NONE,TEXT("nothing selected on no results")))return;
  View(TEXT("Empty"));
 }
 Hit(5.8f,EKeys::BackSpace);Hit(6.0f,EKeys::Enter);
 if(At(6.2f)&&!Check(D.Current()>=0&&!D.Typing&&D.Open&&D.Query==TEXT("AK47"),TEXT("Enter concludes search only")))return;
 Click(6.34f,1198,68);Click(6.61f,1135,137);
 Hit(6.86f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(7.03f)){
  if(!Check(D.Open&&D.Query.IsEmpty()&&D.Lens==Book::Locked&&D.Current()>=0&&!Ready(P,Gun,D.Current()),TEXT("locked cannot apply")))return;
  R.Pin=D.Current();
 }
 Hit(7.17f,EKeys::Gamepad_FaceButton_Left);
 if(At(7.44f)){
  if(!Check(P.Isles.Pin==R.Pin&&D.Open,TEXT("pin a future target")))return;
  View(TEXT("Pin"));++R.Visits;
 }
 Click(7.65f,965,138);
 if(At(7.94f)&&!Check(D.Lens==Book::Island&&D.Current()>=0&&Archipelago::Gun(D.Current()),TEXT("archipelago tab")))return;
 Click(8.07f,646,61);
 if(At(8.31f)&&!Check(D.Lens==Book::Locked&&D.Current()==R.Pin,TEXT("jump to pin by mouse")))return;
 Hit(8.45f,EKeys::Gamepad_FaceButton_Right);
 if(At(8.62f)&&!Check(!D.Open&&Isle.Open&&P.Isles.Pin==R.Pin&&!P.Isles.Hall,TEXT("cancel leaves explicit pin only")))return;
 Click(8.8f,1052,531);Click(9.18f,947,138);Click(9.4f,191,248);
 if(At(9.87f)){
  if(!Check(D.Open&&D.Index==1&&D.Current()>=0&&Archipelago::Gun(D.Current())&&
     F.Reel.Playing==FReel::Gun(P.Gun(D.Current()).Model)&&F.Reel.Frame>=0,TEXT("show new family film")))return;
  View(TEXT("Isles"));R.Chosen=D.Current();++R.Visits;
 }
 Click(10.09f,155,660);
 if(At(10.32f)){
  if(!Check(!D.Open&&Isle.Open&&Isle.PickTrack==Gun&&Isle.PickTarget==R.Chosen&&P.Isles.Pin==R.Pin&&
    !F.P->SaveRevision()&&!P.Isles.Hall,TEXT("draft, not equipped or signed")))return;
  View(TEXT("Draft"));++R.Visits;
 }
 if(At(10.54f)){
  R.Ended=true;
  UE_LOG(LogTemp,Display,TEXT("WeaponFinder complete PASS guns=%d filters=%d visits=%d replay=2 checks=%d views=%d writes=%d"),
    P.GunCount(),int(Book::Count),R.Visits,R.Checks,R.Views,int(P.SaveRevision()));
  FPlatformMisc::RequestExit(false);
 }
}
#endif
