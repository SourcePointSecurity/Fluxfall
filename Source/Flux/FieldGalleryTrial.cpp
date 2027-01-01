#include "Field.h"
#include "BreakshoreCrestRules.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Engine/Texture2D.h"

void FluxGuideGalleryTrial(AField& F,APlayerController& PC,float Before)
{
 struct FReview { TArray<uint8> Bytes;int Checks=0,Serial=0,Foes=0,Classes=0,Paths=0;bool Done=false,Muted=false; };
 static FReview R;
 if(Before<=0)R={};
 if(R.Done)return;
 const auto Args=FCommandLine::Get();
 auto& G=F.Lighthouse;auto& Book=G.Book;auto& Video=F.Reel;
 constexpr int Last=FluxClasses::Count-1;
 constexpr float Stride=.19f,SheetTour=2.2f;
 constexpr int Contacts=BreakshoreCrest::FirstFilm+BreakshoreCrest::Kinds;
 constexpr float CoastTour=(Contacts-5)*.57f;
 constexpr float Added=4*Stride*(FluxClasses::Count-FluxClasses::Original);
 float Offset=0;
 const auto At=[&](float T){return Before<T+Offset&&F.Clock>=T+Offset;};
 auto Tap=[&](FKey Key,float T){
  if(At(T)||At(T+.058f))
   PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float T,float X,float Y){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;
 };
 auto End=[&](bool OK,const TCHAR* Reason){
  R.Done=true;F.TrialFail|=!OK;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("GuideGallery FAIL %s t=%.2f gate=%d menu=%d page=%d ready=%d id=%d power=%d foe=%d player=%d paused=%d playing=%s at=%d cue=%d"),
    Reason,F.Clock,F.GateEnabled,F.Menu,Book.Page,F.Ready,G.Browse,G.Ability,G.Foe,Video.Active,Video.Paused,*Video.Playing.ToString(),Video.Frame,Video.Cue);
  }
  UE_LOG(LogTemp,Display,TEXT("GuideGallery complete %s classes=%d paths=%d enemies=%d checks=%d changed=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),R.Classes,R.Paths,R.Foes,R.Checks,F.P?int(F.P->SaveRevision()):-1);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool Check,const TCHAR* Reason){
  ++R.Checks;if(!Check)End(false,Reason);return Check;
 };
 const bool Render=FApp::CanEverRender();
 auto Reel=[&](FName K,bool Mark=false){
  return !Render||(Video.Playing==K&&Video.Surface.IsValid()&&Video.Frame>=0&&Video.Count()>=20&&(!Mark||Video.Cue>=0));
 };
 auto Snap=[&](const TCHAR* Name){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 if(!Test(F.Test&&F.TrialMode&&!F.Automation&&!F.TrialFail&&!F.SaveFail&&F.P&&!F.P->SaveRevision()&&F.Clock<36+Added+SheetTour+CoastTour&&
   FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad")),TEXT("isolated trial")))return;
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Down=EKeys::Gamepad_DPad_Down;
 const auto Right=EKeys::Gamepad_RightShoulder,Left=EKeys::Gamepad_LeftShoulder;
 if(At(.35f)){
  if(!Test(F.GateEnabled&&!F.GatePage&&!F.Ready&&!F.Menu&&!Book.Active(),TEXT("title")))return;
  UGameplayStatics::SaveGameToMemory(F.P.Get(),R.Bytes);Snap(TEXT("GateGuide"));
 }
 Tap(EKeys::Gamepad_LeftThumbstick,.55f);
 if(At(.78f)&&!Test(F.Menu&&Book.Page==0&&!F.Ready&&!F.Proof.Active,TEXT("stick shortcut")))return;
 Tap(Left,.90f);
 for(int I=0;I<Contacts;++I){
  const float Start=1.03f+.57f*I;
  if(I>0)Tap(I%2?Down:EKeys::Down,Start);
  if(At(Start+.19f)){
   if(!Test(G.Foe==I&&Book.Page==BeaconGuide::EnemyPage&&Reel(FReel::Foe(I),true),TEXT("enemy video")))return;
   ++R.Foes;Snap(*FString::Printf(TEXT("GuideFoe%d"),I));
  }
 }
 Offset=CoastTour;
 Tap(A,3.98f);Tap(Right,4.24f);
 if(At(4.45f)){
  if(!Test(Video.Active&&Video.Chosen==FReel::Foe(Contacts-1)&&(!Render||(Video.Paused&&FMath::Min(Video.Cue+1,Video.Count()-1)==Video.Frame))&&Book.Page==BeaconGuide::EnemyPage,TEXT("attack marker")))return;
  Snap(TEXT("GuideFreeze"));
 }
 Tap(B,4.61f);Tap(Left,4.93f);
 if(At(5.13f)&&!Test(!Video.Active&&Book.Page==BeaconGuide::ArtsPage&&G.Ability==0,TEXT("back to guide then powers")))return;
 // Traverse every class, changing rows via D-pad and keyboard. Advance
 // from bottom to bottom in the next class, then return the opposite way.
 for(int Id=0;Id<FluxClasses::Count;++Id){
  for(int J=0;J<4;++J){
   const float T=5.30f+Stride*(4*Id+J);
   const int N=(Id%2)?3-J:J;
   if(J==0){if(Id)Tap(Id%2?EKeys::E:EKeys::Gamepad_RightTrigger,T);}
   else Tap(Id%2?EKeys::Up:Down,T);
   if(At(T+.129f)){
    const auto K=N==0?FReel::Signature(Id):FReel::Path(Id,N-1);
    if(!Test(Book.Page==BeaconGuide::ArtsPage&&G.Browse==Id&&G.Ability==N&&Reel(K,N>0),TEXT("class preview")))return;
    if(N)++R.Paths;else ++R.Classes;
    if(Id==0&&N==0)Snap(TEXT("GuidePower"));
    if(Id==9&&N==1)Snap(TEXT("GuideSummon"));
    if(Id==22&&N==3)Snap(TEXT("GuideDemo"));
    if(Id==Last&&N==2)Snap(TEXT("GuideShipwright"));
   }
  }
 }
 Offset=Added+CoastTour;
 // An even roster ends on row zero. Wrap to the third path for the title inspection.
 if(Last%2)Tap(EKeys::Up,22.87f);
 Tap(EKeys::Enter,23.12f);
 if(At(23.34f)&&!Test(Video.Active&&Video.Chosen==FReel::Path(Last,2),TEXT("keyboard expand")))return;
 const auto& Inspector=G.Inspector;
 auto Want=[&](float T,FName Key,int N){
  return !At(T)||Test(Video.Active&&Inspector.Active&&Inspector.Editing&&!F.Classes.Active&&
    Book.Page==BeaconGuide::ArtsPage&&!F.Ready&&F.GateEnabled&&G.Browse==Last&&G.Ability==3&&
    !Inspector.Dirty()&&Video.ClipNode==N&&Video.Chosen==Key&&Reel(Key,N>=0),TEXT("read-only guide action"));
 };
 Tap(Down,23.52f);
 if(!Want(23.75f,FReel::Skill(Last,2),2))return;
 Click(23.85f,910,596);
 if(!Want(24.12f,FReel::Echo(Last,2,4),32))return;
 Tap(EKeys::Gamepad_RightTrigger,24.22f);
 if(!Want(24.46f,FReel::Form(Last,2,1),8))return;
 Tap(EKeys::E,24.56f);
 if(!Want(24.79f,FReel::Form(Last,2,2),14))return;
 if(At(24.81f))Snap(TEXT("GuideForms"));
 Click(24.88f,1029,410);
 if(!Want(25.11f,FReel::Form(Last,2,1),8))return;
 Tap(EKeys::Gamepad_LeftTrigger,25.20f);
 if(!Want(25.46f,FReel::Path(Last,2),2))return;
 Tap(EKeys::Escape,25.56f);
 if(At(25.77f)&&!Test(!Video.Active&&!Inspector.Active&&G.Ability==3&&G.Browse==Last,TEXT("preserved title row")))return;
 if(At(25.77f))R.Muted=Book.Muted;
 for(int I=0;I<3;++I){
  const float T=25.89f+.74f*I;
  const auto Button=I==0?Left:I==1?EKeys::Gamepad_FaceButton_Left:Right;
  Tap(EKeys::Gamepad_FaceButton_Top,T+(I==1?.033f:0.f));
  Tap(Button,T+(I==1?0.f:.033f));
  if(!Want(T+.28f,FReel::Path(Last,I),I))return;
  if(I==1&&At(T+.32f))Snap(TEXT("GuideActions"));
  Tap(B,T+.43f);
 }
 Tap(EKeys::Three,28.16f);
 if(!Want(28.39f,FReel::Signature(Last),INDEX_NONE))return;
 Tap(EKeys::Four,28.54f);
 if(!Want(28.76f,FReel::Path(Last,0),0))return;
 Tap(B,28.86f);
 Click(29.23f,492,398);
 if(!Want(29.50f,FReel::Path(Last,1),1))return;
 Tap(B,29.62f);
 if(At(29.90f)&&!Test(!Video.Active&&!Inspector.Active&&Book.Muted==R.Muted&&G.Browse==Last&&G.Ability==3,
   TEXT("no mute, page flip, class change or draft")))return;

 Tap(EKeys::PageUp,30.02f);
 if(At(30.24f)&&!Test(G.Browse==Last-FluxClasses::PageSize&&G.Ability==3,TEXT("sheet via keyboard")))return;
 Click(30.37f,476,147);
 if(At(30.55f)&&!Test(G.Browse==Last&&G.Ability==3,TEXT("sheet via pointer")))return;
 const float Tour=F.Clock-Offset;
 if(Tour>=30.64f&&Tour<31.92f){
  const float Axis=Tour<30.76f?0.f:Tour<31.17f?-.94f:Tour<31.42f?0.f:Tour<31.73f?.94f:0.f;
  PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_RightX,
   Axis,F.Clock-Before,1,FPlatformTime::Cycles64()));
 }
 if(At(31.26f)&&!Test(G.Browse==Last-FluxClasses::PageSize&&G.Ability==3,TEXT("held stick turns one sheet")))return;
 if(At(31.99f)&&!Test(G.Browse==Last&&G.Ability==3&&!Video.Active,TEXT("return without opening a replay")))return;
 Offset+=SheetTour;
 Click(30.20f,1050,95);
 if(At(30.38f)&&!Test(!Video.Active&&Book.Page==5&&G.Foe==Contacts-1,TEXT("click enemy tab and retain selection")))return;
 Click(30.44f,543,485);
 if(At(30.55f)&&!Test(G.Foe==0,TEXT("last page wraps to first entry")))return;
 Click(30.59f,258,146);
 Click(30.74f,710,235);
 if(At(30.97f)&&!Test(Video.Active&&Video.Chosen==FReel::Foe(0),TEXT("click enemy clip")))return;
 Tap(B,31.13f);Tap(B,31.39f);
 if(At(31.60f)&&!Test(!F.Menu&&F.GateEnabled&&!F.Ready&&!Book.Active()&&!F.ConfirmQuit,TEXT("back to launch gate")))return;
 Click(31.76f,197,613);
 if(At(31.98f)&&!Test(F.Menu&&Book.Page==0&&!F.Proof.Active,TEXT("guide tile")))return;
 Tap(EKeys::L,32.15f);Tap(EKeys::L,32.45f);
 if(At(32.64f)&&!Test(F.Menu&&Book.Page==0,TEXT("L shortcut")))return;
 Tap(B,32.85f);
 if(At(33.09f)){
  TArray<uint8> Final;UGameplayStatics::SaveGameToMemory(F.P.Get(),Final);
  if(!Test(!F.Menu&&!Video.Active&&!F.Ready&&!F.ConfirmQuit&&!F.GatePage&&Final==R.Bytes&&R.Classes==FluxClasses::Count&&R.Paths==FluxArts::Count&&R.Foes==Contacts,TEXT("byte-identical title record")))return;
  End(true,TEXT("complete"));
 }
}
#endif
