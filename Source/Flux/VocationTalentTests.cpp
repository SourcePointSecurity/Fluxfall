#include "VocationTalents.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxClassTalents,"Flux.Classes.Talents",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxClassTalents::RunTest(const FString&)
{
 namespace C=FluxClasses;
 namespace T=FluxTalents;
 using K=T::EKind;
 using W=T::EWhen;
 using S=T::EStat;
 auto Fail=[this](int Id,int N,int R,const TCHAR* Issue){
  AddError(FString::Printf(TEXT("Class %d  Node %d  Rank %d  %s"),Id,N,R,Issue));
  return false;
 };
 TSet<FString> Branches,Skills;
 int Checks=0,Reactions=0;
 for(int Id=0;Id<C::Count;++Id){
  for(int Col=0;Col<C::Cols;++Col){
   Branches.Add(ANSI_TO_TCHAR(T::Branch(Id,Col)));
   if(!*T::Strategy(Id,Col))return Fail(Id,Col,0,TEXT("Missing branch advice"));
  }
  int MaxStats[int(S::Count)]{};
  for(int N=0;N<C::Nodes;++N){
   const auto& Skill=T::Node(Id,N);
   FString Label=ANSI_TO_TCHAR(Skill.Name);
   if(Label.IsEmpty()||Label.Len()>17||!*T::Tag(Id,N))return Fail(Id,N,0,TEXT("Short labels required"));
   Skills.Add(Label);
   if(Skill.Stat!=S::None)MaxStats[int(Skill.Stat)]+=Skill.Bonus(2);
   for(int R=1;R<=C::Caps[N/C::Cols];++R){
    const auto D=T::Description(Id,N,R);
    if(D.empty()||D.size()>120||(R>1&&D==T::Description(Id,N,1)))return Fail(Id,N,R,TEXT("Description did not reflect rank"));
    ++Checks;
    C::Code V=0;
    for(int P=1;P<=C::Budget&&C::Rank(V,N)!=R;++P)V=C::Plan(N%C::Cols,P);
    if(C::Rank(V,N)!=R)return Fail(Id,N,R,TEXT("No route to this rank"));
    T::FTree Model;
    Model.Bind(Id,V);
    if(Skill.Stat!=S::None){
     const auto Axis=Skill.Stat;
     const int Passive=Model.Value(Axis),Active=Model.Value(Axis,true);
     if(Active<Skill.Bonus(R)||Passive!=T::Stat(Id,V,Axis)||Active!=T::Stat(Id,V,Axis,true)||
        (Skill.Kind==K::Bridge&&Active<Passive+Skill.Bonus(R)))
      return Fail(Id,N,R,TEXT("Stats in preview and combat differ"));
    }
    if(Skill.Kind==K::Body||Skill.Kind==K::Signature)continue;
    const unsigned Mask=1u<<N;
    const bool Linked=Skill.Kind==K::Chain;
    const W Complete=Linked?Skill.Then:Skill.First;
    if(Linked){
     if(Model.Signal(Complete,true).Triggered&Mask)return Fail(Id,N,R,TEXT("Backwards combo"));
     Model.Signal(Skill.First,true);
     Model.Tick(5.01f);
     if(Model.Signal(Complete,true).Triggered&Mask)return Fail(Id,N,R,TEXT("Expired combo"));
     Model.Signal(Skill.First,true);
     Model.Tick(4.99f);
     Model.Bind(Id,V);
    }
    if(Skill.Kind==K::Apex&&(Model.Signal(Skill.First,false).Triggered&Mask))
     return Fail(Id,N,R,TEXT("Inactive apex fired"));
    const auto Award=Model.Signal(Complete,true);
    if(!Award.Any()||!(Award.Triggered&Mask)||Model.Rest[N]<=0)
     return Fail(Id,N,R,TEXT("Missing trigger or cooldown"));
    Model.Tick(0.f);
    Model.Tick(-1.f);
    if(Linked)Model.Signal(Skill.First,true);
    if(Model.Signal(Complete,true).Triggered&Mask)return Fail(Id,N,R,TEXT("Repeated during timeout"));
    const auto Other=C::Plan((N+1)%C::Cols,20);
    Model.Bind((Id+1)%C::Count,Other);
    for(int I=0;I<C::Cols;++I){
     if(Model.Rest[N/C::Cols*C::Cols+I]<=0||Model.Window[I]!=0)
      return Fail(Id,N,R,TEXT("Build change carried a combo or reset a timer"));
    }
    Model.Bind(Id,V);
    Model.Tick(30.f);
    if(Linked)Model.Signal(Skill.First,true);
    if(!(Model.Signal(Complete,true).Triggered&Mask))return Fail(Id,N,R,TEXT("Cooldown never recovered"));
    ++Reactions;
   }
  }
  for(int A=1;A<int(S::Count);++A)if(MaxStats[A]>T::Limit(S(A)))return Fail(Id,A,0,TEXT("Wasted stat ranks"));
 }
 TestEqual(TEXT("Named play styles"),Branches.Num(),C::Count*C::Cols);
 TestEqual(TEXT("Unique trained talents"),Skills.Num(),C::Count*C::Nodes);
 TestEqual(TEXT("Visible ranks"),Checks,C::Count*C::Cols*10);
 TestEqual(TEXT("Triggered ranks"),Reactions,C::Count*C::Nodes);
 T::FTree M;
 M.Bind(C::Gunner,C::Plan(0,12));
 TestTrue(TEXT("Feed belt can fire an apex and critical refund on the same contact"),
  M.Signal(W::Crit,true).Ammo==22);
 M.Bind(C::Gunner,3);
 TestTrue(TEXT("Damaged tree cannot award any grants or stats"),
  !M.Signal(W::Crit,true).Any()&&M.Value(S::Rate,true)==0);
 return true;
}
#endif
