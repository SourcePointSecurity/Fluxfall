#include "FieldMotion.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "FieldSpecies.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLineMotionCheck,"Flux.Arena.ArrivalsAndLeaps",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLineMotionCheck::RunTest(const FString&)
{
 using namespace LineMotion;
 int Entries[4]={},Sizes[16]={},Earlier=0;
 for(int N=0;N<24000;++N){
  const unsigned T=Ticket(1378u*unsigned(N),N%1200+1,N%12,N%20,N%5);
  const int Route=Formation(T,true);
  const int Build=Size(T);
  if(Build<0||Build>15||Route<0||Route>3||Formation(T,false)==3||
    Delay(T,1)<2.69f||Delay(T,2)>4.81f||T!=Ticket(1378u*unsigned(N),N%1200+1,N%12,N%20,N%5)){
   AddError(TEXT("An enemy lost its seed, warning window or chase delay"));return false;
  }
  ++Entries[Route];++Sizes[Build];Earlier+=T!=Ticket(1378u*unsigned(N),N%1200+1,N%12+1,N%20,N%5);
 }
 TestTrue(TEXT("New reinforcement wave changes each unit"),Earlier>=23999);
 for(int I=0;I<4;++I)TestTrue(TEXT("Enough action on every bearing"),Entries[I]>4200&&Entries[I]<7200);
 for(int I=0;I<16;++I)TestTrue(TEXT("Appearance distribution"),Sizes[I]>1120&&Sizes[I]<1800);
 for(int Lane=0;Lane<4;++Lane)for(int J=0;J<=40;++J){
  const float Yaw=ApproachAngle(Lane,J);
  if((Lane==3&&Yaw<156)||(Lane!=3&&FMath::Abs(Yaw)>103)){AddError(TEXT("Unannounced rear entry"));return false;}
 }
 for(int A=40;A<=178;++A){
  const float Span=FMath::Sqrt(float(8*A)/1790.f);
  if(Vertical(0,A,Span)<=0||Vertical(1,A,Span)>=0||Height(.5f,A)!=A||Height(-.3f,A)!=0||Height(1.27f,A)!=0){
   AddError(TEXT("Jump has an invalid takeoff, apex or landing"));return false;
  }
  for(int Tick=0;Tick<120;++Tick){
   const float P=Tick/120.f;
   if(Height(P,A)<0||Height(P,A)>A+.01f||Ease(P)<0||Ease(P)>1||Ease(P)>Ease(P+1.f/120)){
    AddError(TEXT("A movement blend overshoots"));return false;
   }
  }
 }
 TestTrue(TEXT("Small units close faster"),Run(0)>Run(15)&&Health(0)<Health(15)&&Scale(0)<Scale(15));
 TestTrue(TEXT("Heavy troops stay grounded"),Pace(2)==0&&Pace(7)==0&&Pace(15)==0);
 int AllKinds=0;
 for(int Stage=1;Stage<=1200;++Stage){
  int Latest=0,Prior=0,Total=0;
  for(int I=0;I<44;++I){
   const auto K=FluxLife::Pick(unsigned(Stage*701),Stage,2,I,Total,I%5,false,I<4,Prior);
   if(K==FluxLife::EKind::Regular)continue;
   const int Kind=FluxLife::Number(K);
   const auto Style=FluxLife::Profile(K,1.f);
   if(Kind>FluxLife::MaxKind(Stage)||Kind==Prior||Style.Speed<=0||Style.Reach<500.f||
      FluxLife::Windup(K,I)<.5f||FluxLife::Reload(K,I)<1.f||
      (FluxLife::Winged(K)&&(FluxLife::Machine(K)||FluxLife::Lunges(K)))||
      (I<4&&I!=3)){AddError(TEXT("New contact violated its arrival or attack profile"));return false;}
   Latest=Kind;Prior=Kind;AllKinds|=1<<Kind;++Total;
  }
  if(Latest<1||Total<2){AddError(TEXT("Failed to mix contacts across this district"));return false;}
 }
 TestTrue(TEXT("Two aerial hunters, six-legged crawler and two machines"),AllKinds==62);
 TestTrue(TEXT("Armour exposes the moving hinge"),FluxLife::DamageWindow(.5f,false)>FluxLife::DamageWindow(1.f,false));
 return !HasAnyErrors();
}
#endif
