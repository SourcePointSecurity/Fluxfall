#include "VocationSeas.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "VocationKeys.h"
#include "VocationShapes.h"
#include "VocationCinema.h"
#include "VocationAspects.h"
#include "Vocation.h"
#include "Kismet/GameplayStatics.h"
#include "Progress.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSeaBranches,"Flux.Classes.HighSeas",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxSeaBranches::RunTest(const FString&)
{
 namespace C=FluxClasses;
 namespace S=FluxSeas;
 static_assert(S::First==C::Helmsman&&S::First+S::Count==C::Count&&S::FirstPath+S::Paths==FluxArts::Count);
 TSet<int32> Audio,Combinations;
 TSet<FString> Names;
 int32 Sessions=0;
 int32 Failures=0;
 int32 Labels=0,ClockErrors=0;
 // Every live path and alternate form shares the 84-frame player. The
 // default seek lands on the reply, and stepping across the two cue
 // boundaries must select the same move as the 3D rehearsal.
 static_assert(CallingCinema::Frames==84);
 for(int Icon=0;Icon<FluxArts::Count;++Icon){
  for(int Frame=CallingCinema::Frames-1;Frame>=0;--Frame){
   const int Label=S::PreviewStep(Icon,Frame,CallingCinema::Frames);
   if(!S::Path(Icon)){ClockErrors+=int(Label!=-1);continue;}
   const int Expected=Frame<39?0:Frame<59?1:2;
   ClockErrors+=int(Label!=Expected||Label!=S::Rehearsal(float(Frame)/83.f));
   if(Label>0)ClockErrors+=int(!S::Read(Icon).Title(Label-1)[0]||!S::Effect(S::Read(Icon).Move(Label-1))[0]);
   ++Labels;
  }
 }
 TestEqual(TEXT("All High Seas cue frames in reverse"),Labels,S::Paths*CallingCinema::Frames);
 TestEqual(TEXT("Find effect opens on the second input"),S::PreviewStep(S::FirstPath,CallingCinema::Cue+1,CallingCinema::Frames),1);
 TestTrue(TEXT("No path caption outside the rehearsal"),S::PreviewStep(359,-1,84)<0&&S::PreviewStep(359,84,84)<0&&
  S::PreviewStep(360,0,84)<0&&S::PreviewStep(359,0,1)<0);
 for(int Id=S::First;Id<C::Count;++Id){
  for(int J=0;J<4;++J)Audio.Add(FluxAspects::Cue(Id,J));
  for(int Col=0;Col<3;++Col){
   const int K=FluxArts::Icon(Id,Col);
   const auto& Pair=S::Read(K);
   Names.Add(ANSI_TO_TCHAR(Pair.Second));Names.Add(ANSI_TO_TCHAR(Pair.Third));
   Audio.Add(S::Sound(K,0));Audio.Add(S::Sound(K,1));
   Combinations.Add(10000*int(FluxArts::Art(Id,Col).Form)+100*int(Pair.Action)+int(Pair.End));
   for(int Mode=0;Mode<3;++Mode){
    const auto& Art=FluxEvolution::Read(Id,Col,Mode);
    // A very late second input still earns its own action, but its
    // recovery must never offer a third press beyond the active span.
    for(float Left:{.001f,.1f,.27f,.281f,.4f,.6f}){
     S::FWindow Window;
     const float At=Art.Span-Left;
     const auto Offer=Window.Offer(K,At,Art.Span);
     const bool CanFinish=Left>.28f;
     ClockErrors+=int(!Offer.Ready()||Offer.Press!=2||Offer.Left<=0||Offer.ReplyOnly()==CanFinish);
     ClockErrors+=int(Window.Spend(K,At,Art.Span)!=0);
     Window.Contact(0,1);
     const auto Next=Window.Offer(K,At,Art.Span);
     ClockErrors+=int(Next.Ready()||Next.Pending()!=CanFinish||Next.Charged!=CanFinish);
     if(CanFinish)ClockErrors+=int(Next.Wait!=3||Next.Press!=3);
     const auto Finish=Window.Offer(K,Window.Next,Art.Span);
     ClockErrors+=int(Finish.Ready()!=CanFinish||Finish.Charged!=CanFinish);
     ClockErrors+=int((Window.Spend(K,Window.Next,Art.Span)==1)!=CanFinish);
     ClockErrors+=int(Window.Offer(K,Art.Span,Art.Span).Pending());
    }
    for(int Rate:{20,30,60,90,120,240}){
     for(bool Contact:{false,true}){
      FluxPathKeys::FGrip Grip;
      S::FWindow Window;
      const float Delta=1.f/Rate;
      int Accepted=0;
      for(int Tick=0;Tick<=Rate;++Tick){
       FluxPathKeys::FFrame Pad;
       Pad.Available=true;
       Pad.TopPressed=Tick==0;Pad.TopHeld=Tick<Rate;Pad.TopReleased=Tick==Rate;
       const bool Tap=Tick==0||Tick==Rate/4||Tick==Rate*2/3||Tick==Rate-1;
       Pad.Left=Tap&&Col==0;Pad.Middle=Tap&&Col==1;Pad.Right=Tap&&Col==2;
       Pad.Delta=Delta;
       const auto Report=Grip.Step(Pad);
       Failures+=int(Report.Swap||Report.Signature||(Report.Branch>=0)!=Tap);
       const auto Offer=Window.Offer(K,Tick*Delta,Art.Span);
       ClockErrors+=int(Offer.Ready()!=Window.Open(K,Tick*Delta,Art.Span));
       if(Offer.Pending()){
        const float Difference=Offer.Left*.1f-(Art.Span-Tick*Delta);
        ClockErrors+=int(Difference<-.0001f||Difference>.1001f||Offer.Left<=0||
         Offer.Press!=Window.Done+2||Offer.Charged!=Window.Charged);
       }
       if(!Tap)continue;
       Failures+=int(Report.Branch!=Col||!Report.Mask);
       const int Step=Window.Spend(K,Tick*Delta,Art.Span);
       if(Step<0)continue;
       Failures+=int(Step!=Accepted++);
       Window.Contact(Step,Contact?1:0);
       Failures+=int(Window.Open(K,Tick*Delta,Art.Span));
      }
      Failures+=int(Accepted!=2||Window.Done!=2||Grip.Open()||Grip.Armed||Window.Charged!=Contact);
      Failures+=int((Window.Force(1)>.4f)!=Contact);
      Window={};
      Failures+=int(Window.Open(K,Art.Span,Art.Span)||Window.Open(K,.179f,Art.Span)||
       Window.Open(S::FirstPath-1,.18f,Art.Span)||Window.Open(FluxArts::Count,.18f,Art.Span));
      ++Sessions;
     }
    }
   }
  }
 }
 TestEqual(TEXT("All opener, reply and finisher combinations"),Combinations.Num(),72);
 TestEqual(TEXT("Distinct manual moves"),Names.Num(),144);
 TestEqual(TEXT("Signature and follow-up effects"),Audio.Num(),240);
 TestEqual(TEXT("Six rates, three forms, hit or miss"),Sessions,2592);
 TestEqual(TEXT("Held Y, fresh edges, expiry and single award"),Failures,0);
 TestEqual(TEXT("Preview, countdown, charge and legal final input"),ClockErrors,0);
 auto* P=NewObject<UFluxSave>(GetTransientPackage());
 P->Level=225;
 for(int Id=0;Id<S::First;++Id){
  P->Vocation.Gain(Id,FluxMastery::Full);
  if(!P->ChooseCalling(Id,C::CompletePath(Id%3,C::Budget,C::MaxEcho),C::PutShape(0,Id%3,1)))
   return TestTrue(TEXT("Prepare a fully trained 96-class save"),false);
 }
 auto& V=P->Vocation;
 V.Experience.SetNum(S::First);V.Focus.SetNum(S::First);V.Training.SetNum(S::First);
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return TestTrue(TEXT("Save legacy roster"),false);
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Legacy roster round trip"),Q))return false;
 auto& Current=Q->Vocation;
 Current.Repair(Q->Spec,Q->Level);
 for(int Id=0;Id<C::Count;++Id)if(Current.XP(Id)!=V.XP(Id)||Current.Code(Id)!=V.Code(Id)||Current.FocusOf(Id)!=V.FocusOf(Id))
  return TestTrue(TEXT("Migration must not change any skill, rank or pin"),false);
 TestEqual(TEXT("Keep last legacy class"),Current.Selected,int32(C::Shipwright));
 auto Damaged=V;
 Damaged.Selected=C::Stormpilot;Damaged.Repair(C::Medic,225);
 TestEqual(TEXT("Invalid legacy choice uses its foundation"),Damaged.Selected,int32(C::Medic));
 TestTrue(TEXT("Select the new last class"),Q->ChooseCalling(C::Stormpilot,0));
 Current.Repair(Q->Spec,Q->Level);
 TestEqual(TEXT("Keep a new last-class selection"),Current.Selected,int32(C::Stormpilot));
 return !HasAnyErrors();
}
#endif
