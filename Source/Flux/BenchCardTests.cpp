#include "BenchCard.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "BenchGuide.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBenchCardTest,"Flux.Gunsmith.DesignCards",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBenchCardTest::RunTest(const FString&)
{
 using namespace BenchRules;
 using namespace FluxFitting;
 UFluxSave* P=NewObject<UFluxSave>();
 auto& B=P->Bench;
 auto Record=[](UFluxSave* Save){TArray<uint8> Buffer;UGameplayStatics::SaveGameToMemory(Save,Buffer);return Buffer;};
 auto Original=Record(P);
 const int64 Pattern=Set(Set(Set(Set(Set(0,Optic,2),Magazine,2),Reticle,7),Charm,8),Barrel,3);
 int64 Out=-1;
 const auto Key=Write(Pattern);
 TestTrue(TEXT("Forward code order and groups"),Key.StartsWith(TEXT("FF2-03020-02000-00000-708-"))&&Key.Len()==28);
 TestTrue(TEXT("Released codes retain their exact value"),ReadCard(TEXT("FF1-03020-02000-708-84"),Out)&&Out==Pattern);
 TestTrue(TEXT("Case independent, allows whitespace"),ReadCard(TEXT(" \r\n")+Key.ToLower()+TEXT("\t"),Out)&&Out==Pattern);
 TestTrue(TEXT("Bad input"),Write(-1).IsEmpty()&&Write(9).IsEmpty()&&
   !ReadCard(Key+Key,Out)&&!ReadCard(Key.LeftChop(1),Out)&&!ReadCard(TEXT("FF1-03020-02000-708-xx"),Out)&&
   !ReadCard(FString::ChrN(2048,' ')+Key,Out)&&Out==Pattern);
 const auto Short=Match(*P,0,Pattern);
 TestTrue(TEXT("Only owned parts and free reticles"),Short.Missing==2&&Short.First==Barrel&&
  Short.Code==Set(Set(Pattern,Barrel,0),Charm,0)&&B.CanFit(*P,0,Short.Code));
 for(int K=0;K<Key.Len();++K){
  FString Bad=Key;
  Bad[K]=Key[K]=='0'?'1':'0';
  if(ReadCard(Bad,Out)||Out!=Pattern)return TestTrue(TEXT("Reject single errors"),false);
 }
 for(int N=0;N<3072;++N){
  int64 V=0;
  for(int S=0;S<Sockets;++S)V=Set(V,S,Noise(119,N,S)%(Items+1));
  const auto A=Match(*P,0,V);
  if(!ReadCard(Write(V),Out)||V!=Out||!B.CanFit(*P,0,A.Code)||Spend(A.Code)>B.Capacity(*P,0)||
   Read(A.Code,Reticle)!=Read(V,Reticle)||Read(A.Code,Tint)!=Read(V,Tint))
   return TestTrue(TEXT("Legal suggestions and round trip"),false);
  for(int S=0;S<Sockets;++S)if(Read(A.Code,S)&&Read(A.Code,S)!=Read(V,S))
   return TestTrue(TEXT("No unrequested parts"),false);
 }
 TestTrue(TEXT("Cards alone do not mutate a save"),Original==Record(P));
 B.Range();
 const auto Full=Match(*P,0,Pattern);
 TestTrue(TEXT("No changes in loan kit"),Full.Code==Pattern&&!Full.Missing&&!Full.Omitted);
 const auto All=Match(*P,0,0x8888888888888LL);
 TestTrue(TEXT("Point ceiling in loan kit"),!All.Missing&&All.Omitted==6&&Spend(All.Code)==12&&Read(All.Code,Charm)==8);
 int64 Rich=0;
 for(int S=0;S<Sockets;++S)Rich=Set(Rich,S,8);
 const auto Extra=Match(*P,0,Rich);
 TestTrue(TEXT("Extended code respects all sockets"),!Extra.Missing&&Extra.Omitted==11&&Spend(Extra.Code)==12&&
   Read(Extra.Code,Charm)==8&&Read(Extra.Code,Tint)==8&&Read(Extra.Code,Reticle)==8);
 for(int G=0;G<P->GunCount();++G){
  P->Owned.AddUnique(G);
  const int64 Base=Set(Set(0,Tint,8),Reticle,3);
  const float Mag=P->MagazineBase(G);
  for(int Role=0;Role<BenchGuide::Roles;++Role){
   B.Fit(*P,G,0);
   const int64 V=BenchGuide::Suggest(*P,G,Role,Base);
   if(!B.Fit(*P,G,Set(0,Magazine,2))||V!=BenchGuide::Suggest(*P,G,Role,Base)||P->MagazineBase(G)!=Mag||
     Match(*P,G,V).Code!=V)
    return TestTrue(*FString::Printf(TEXT("Existing capacity may not change suggestions gun %d role %d"),G,Role),false);
  }
 }
 return true;
}
#endif
