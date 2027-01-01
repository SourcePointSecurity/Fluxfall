#include "VocationKeys.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPathKeys,"Flux.Classes.Input.PathGestures",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPathKeys::RunTest(const FString&)
{
 using namespace FluxPathKeys;
 int N=0;
 for(int HZ:{20,30,60,90,120,144,240})for(int Mask=0;Mask<8;++Mask)for(int T:{0,1,2,5,10,25})for(int Mode=0;Mode<4;++Mode){
  FGrip G;
  int Cast=0,Swap=0,Sig=0,Eaten=0;
  for(int I=0;I<T+3;++I){
   const bool Buttons=I==T;
   FluxPathKeys::FFrame In;
   In.Delta=1.f/HZ;In.Available=!(Mode==1&&I==T+1);
   In.TopPressed=I==0;In.TopHeld=I<=T;In.TopReleased=I==T+1&&Mode!=3;
   In.Left=Buttons&&(Mask&1);In.Middle=Buttons&&(Mask&2);In.Right=Buttons&&(Mask&4);
   In.Aiming=Mode==2;
   const auto K=G.Step(In);
   Cast+=K.Branch>=0;Sig+=K.Signature;Swap+=K.Swap;Eaten+=K.Mask;
   if(K.Branch>=0&&Mask!=(1<<K.Branch))return TestTrue(TEXT("Wrong chord"),false);
  }
  if(Cast!=int(Mode!=2&&(Mask==1||Mask==2||Mask==4))||Sig!=int(Mode==2)||G.Open()||
     Swap!=int(!Mask&&!Mode&&T*1.f/HZ<FGrip::Reveal)||Eaten!=int(Mode!=2&&Mask)){
    AddError(FString::Printf(TEXT("Input %dHz mask=%d time=%d mode=%d cast=%d swap=%d sig=%d"),HZ,Mask,T,Mode,Cast,Swap,Sig));
    return false;
  }
  ++N;
 }
 FGrip G;
 const auto Tap=G.Step({true,true,false,true});
 const auto Left=G.Step({true,true,true,false,false,true});
 const auto Middle=G.Step({true,false,true,false,false,false,true});
 const auto Right=G.Step({true,false,false,true,false,false,false,true});
 TestTrue(TEXT("A single poll can contain both edges"),Tap.Swap&&Left.Branch==0&&Middle.Branch==1&&Right.Branch==2&&!Right.Swap&&!G.Open());
 TestEqual(TEXT("Tap, hold, disconnect, signature, conflict permutations"),N,1344);
 for(int Flags=0;Flags<32;++Flags){
  const bool Live=LivePad(!(Flags&1),(Flags&2)!=0,(Flags&4)!=0,(Flags&8)!=0,(Flags&16)!=0);
  for(int Chord=-1;Chord<3;++Chord){
   FGrip Cut;
   Cut.Step({true,true,true});
   const auto Edge=Cut.Step({Live,false,false,true,false,Chord==0,Chord==1,Chord==2});
   if(Cut.Armed||Edge.Swap!=(Flags==0&&Chord<0)||Edge.Branch!=(Flags?-1:Chord)||
      Edge.Mask!=(Flags==0&&Chord>=0)||Edge.Signature)
    return TestTrue(TEXT("Lost-packet release must not execute an action or switch firearms"),false);
   if(Cut.Step({true,false,false,true}).Swap||!Cut.Step({true,true,false,true}).Swap)
    return TestTrue(TEXT("Only a fresh top-button tap may switch firearms"),false);
  }
 }
 return true;
}
#endif
