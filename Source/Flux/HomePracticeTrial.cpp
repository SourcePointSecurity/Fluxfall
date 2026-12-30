#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// Exercise title navigation and both layers of temporary builds. The visited
// operator and the parked profile intentionally belong to different modes.
void FluxTrainSlotTrial(AField& F,APlayerController& PC,float Before)
{
 namespace C=FluxClasses;
 struct FRun{
  TWeakObjectPtr<UFluxSave> Parked,Guest;
  TArray<uint8> ParkedData,GuestData;
  int32 Checks=0,Shots=0;
  bool Done=false;
 };
 static FRun R;
 if(R.Done)return;
 const auto Args=FCommandLine::Get();
 auto Finish=[&](bool OK){
  F.TrialFail|=!OK;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("TrainSlot complete %s checks=%d views=%d"),OK?TEXT("PASS"):TEXT("FAIL"),R.Checks,R.Shots);
  FPlatformMisc::RequestExit(false);
 };
 auto& Desk=F.Proof;
 auto Check=[&](bool OK,const TCHAR* Name){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("TrainSlot FAIL %s t=%.3f gate=%d page=%d mode=%d slot=%d journey=%d hero=%d class=%d active=%d console=%d loan=%d lab=%d pending=%d menu=%d"),
    Name,F.Clock,F.GateEnabled,F.GatePage,F.GateMode,F.GateSlot,F.P->JourneyId,F.P->Hero,F.P->Calling(),Desk.Active,Desk.Console,Desk.Loan,Desk.Lab.Active,F.SavePending,F.Menu);
   Finish(false);
  }
  return OK;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||F.P->SaveRevision()||F.Clock>16||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Finish(false);return;}
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Tap=[&](FKey K,float Time){
  if(At(Time)||At(Time+.065f))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
     At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float T,float X,float Y){if(At(T)){F.Pointer.Synthetic=true;F.Pointer.Inject=true;F.Pointer.Px=X;F.Pointer.Py=Y;}};
 auto Shot=[&](const TCHAR* Name){
  ++R.Shots;
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Train"))+Name+TEXT(".png")),false,false);
 };
 auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
 auto Unchanged=[&](){return R.Guest.IsValid()&&R.Parked.IsValid()&&Bytes(R.Guest.Get())==R.GuestData&&Bytes(R.Parked.Get())==R.ParkedData;};
 auto SameGuest=[&](UFluxSave* Copy){
  return Copy&&Copy!=R.Parked.Get()&&Copy!=R.Guest.Get()&&Copy->JourneyId==FluxJourney::Expedition&&Copy->ProfileSlot==2&&
   Copy->Hero==9&&Copy->Level==225&&Copy->Calling()==C::Necromancer&&Copy->CallingBuild()==R.Guest->CallingBuild()&&
   Copy->CallingFocus()==R.Guest->CallingFocus()&&!Copy->Bench.Loan;
 };
 auto Home=[&](int Page){return F.GateEnabled&&F.GatePage==Page&&!F.Ready&&!F.Practice&&!F.Menu&&!Desk.Active&&
  !F.Story&&!F.ProofKits.Num()&&F.P.Get()==R.Parked.Get()&&!F.Journey.DeletePrompt&&Unchanged();};
 auto Training=[&](){return Desk.FromHome&&F.Practice&&F.Menu&&Desk.Active&&Desk.Console&&!Desk.Loan&&!F.GateEnabled&&
  F.Story.Get()==R.Parked.Get()&&Desk.SavedBuild(F)==R.Guest.Get()&&SameGuest(F.P.Get())&&Unchanged();};
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 if(At(.25f)){
  if(!Check(F.GateEnabled&&!F.GatePage&&!F.Ready&&!F.Story&&F.P->GetOuter()==GetTransientPackage(),TEXT("isolated title")))return;
  R.Parked=F.P.Get();R.Guest=F.PreviewSlot(FluxJourney::Expedition,2);
  if(!Check(R.Guest.IsValid()&&R.Guest.Get()!=R.Parked.Get()&&!R.Guest->CampaignSeed,TEXT("independent guest")))return;
  auto* P=R.Guest.Get();
  P->Hero=9;P->CampaignSeed=29473;P->Level=225;
  if(!Check(P->ChooseCalling(C::Necromancer,C::Plan(1,P->ClassPoints(C::Necromancer)),C::PutPin(0,1,0)),TEXT("guest class")))return;
  R.ParkedData=Bytes(R.Parked.Get());R.GuestData=Bytes(P);
  if(!Check(!R.ParkedData.IsEmpty()&&!R.GuestData.IsEmpty(),TEXT("baseline")))return;
 }
 if(At(.75f))Shot(TEXT("Title"));
 Tap(Y,.92f);
 if(At(1.12f)&&!Check(Home(2)&&!F.GateMode,TEXT("training picker")))return;
 Tap(EKeys::Gamepad_DPad_Right,1.23f);Tap(A,1.48f);
 if(At(1.7f)){
  if(!Check(Home(2)&&F.GateSlot==1&&!F.PreviewSlot(0,1)->CampaignSeed&&!F.Journey.Notice.IsEmpty(),TEXT("empty slot stays empty")))return;
  Shot(TEXT("Empty"));
 }
 Tap(EKeys::Gamepad_RightShoulder,1.88f);
 if(At(2.12f)){
  if(!Check(Home(2)&&F.GateMode==1&&F.GateSlot==2,TEXT("find occupied slot")))return;
  Shot(TEXT("Picker"));
 }
 Tap(X,2.23f);Tap(EKeys::Delete,2.45f);
 if(At(2.64f)&&!Check(Home(2)&&!F.DeleteSlot(1,2)&&Unchanged(),TEXT("deletion unavailable")))return;
 Tap(A,2.79f);
 if(At(3.17f)){
  if(!Check(Training(),TEXT("training copy")))return;
  Shot(TEXT("Desk"));
  F.P->Hero=6;
  F.P->Level=226;
 }
 Tap(EKeys::Gamepad_Special_Right,3.36f);
 if(At(3.77f)){
  if(!Check(Desk.ClassLabActive()&&F.ProofKits.Num()==7&&SameGuest(F.ProofKits[4].Get())&&SameGuest(F.ProofKits[6].Get())&&
     F.ProofKits[4]!=F.ProofKits[6]&&F.ProofKits[2]->Hero==6&&Unchanged(),TEXT("class lab reads guest independently")))return;
  F.ProofKits[6]->Hero=7;
  if(!Check(SameGuest(F.ProofKits[4].Get())&&Unchanged(),TEXT("A and B independent")))return;
  Shot(TEXT("ClassLab"));
 }
 Tap(EKeys::C,3.97f);
 if(At(4.34f)&&!Check(!Desk.ClassLabActive()&&Desk.Console&&F.P->Hero==6&&F.P->Level==226&&Unchanged(),TEXT("resume disposable edit")))return;
 Tap(EKeys::BackSpace,4.54f);
 if(At(4.94f)){
  if(!Check(Home(2)&&F.GateSlot==2&&F.GateMode==1,TEXT("return to training picker")))return;
  Shot(TEXT("Return"));
 }
 Tap(EKeys::E,5.13f);Tap(EKeys::Q,5.41f);Tap(B,5.72f);
 if(At(5.95f)&&!Check(Home(0)&&F.GateMode==1,TEXT("return home")))return;
 Tap(A,6.08f);Tap(EKeys::Gamepad_DPad_Down,6.31f);
 if(At(6.5f)){
  if(!Check(Home(1)&&F.GateSlot==2,TEXT("normal selection")))return;
  Shot(TEXT("Slot"));
 }
 Tap(EKeys::R,6.67f);
 if(At(7.03f)&&!Check(Training(),TEXT("keyboard training")))return;
 Tap(EKeys::Gamepad_Special_Left,7.24f);
 if(At(7.6f)&&!Check(Home(1)&&F.GateSlot==2,TEXT("return to slot")))return;
 Tap(EKeys::Escape,7.78f);Click(8.13f,654,607);Click(8.41f,223,287);
 if(At(8.78f)&&!Check(Training(),TEXT("mouse training")))return;
 Tap(EKeys::BackSpace,8.96f);Tap(B,9.37f);Tap(X,9.65f);
 if(At(10.13f)&&!Check(Desk.FromHome&&Desk.Active&&Desk.Console&&Desk.Loan&&F.P->Bench.Loan&&
     !Desk.Visitor.IsValid()&&F.Story.Get()==R.Parked.Get()&&Unchanged(),TEXT("loan independent")))return;
 Tap(EKeys::BackSpace,10.31f);
 if(At(10.73f)){
  if(!Check(Home(0)&&F.PreviewSlot(1,2)==R.Guest.Get()&&!F.PreviewSlot(0,1)->CampaignSeed,TEXT("complete profile isolation")))return;
  Finish(true);
 }
}
#endif
