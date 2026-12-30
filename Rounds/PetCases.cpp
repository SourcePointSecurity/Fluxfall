#include "PetTraits.h"
#include <array>
#include <vector>
#include <set>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cmath>

using namespace FieldPet;
static unsigned long long Tests=0;
#define CHECK(Expr) do{++Tests;if(!(Expr)){std::fprintf(stderr,"PetCases FAIL at %d: %s\n",__LINE__,#Expr);std::exit(1);}}while(false)
struct FArray:std::vector<int>{
 bool IsValidIndex(int I)const{return I>=0&&I<Num();}
 int Num()const{return int(size());}
 void SetNumZeroed(int N){resize(N);}
};
struct FProfile{
 int PetSlot=0;
 FArray PetXP,PetTrees;
};
static void CheckBuild(int Code,int Budget){
 CHECK(Spent(Code)<=Budget);
 CHECK(Canon(Code,Budget)==Code);
 for(int I=0;I<Nodes;I++){
  CHECK(Rank(Code,I)<=Cap(I));
  CHECK(Rank(Code,I)==0||Available(Code,I));
  const int Up=Upgrade(Code,Budget,I);
  CHECK((Up!=Code)==(Gate(Code,Budget,I)==EGate::Ready));
  CHECK(Up==Code||Spent(Up)==Spent(Code)+1);
  CHECK(Canon(Up,Budget)==Up);
  const int Down=Refund(Code,Budget,I);
  CHECK((Down!=Code)==(Rank(Code,I)!=0));
  CHECK(Spent(Down)<=Spent(Code));
  CHECK(Canon(Down,Budget)==Down);
  if(Up!=Code)CHECK(Refund(Up,Budget,I)==Code);
  const int Wipe=Refund(Code,Budget,I,true);
  CHECK(Spent(Wipe)==Spent(Code)-Spent(Code,Branch(I)));
  CHECK(!Spent(Wipe,Branch(I)));
 }
}
int main(){
 std::array<bool,int(EWhen::Total)> Triggers{};
 std::array<bool,int(EStat::Total)> Effects{};
 std::set<std::string> Labels;
 for(int Id=1;Id<=Count;Id++){
  CHECK(Valid(Id)&&Call(Id).Range>0&&Call(Id).Period>=5);
  CHECK(Pick(Pick(Id,1),-1)==Id&&Pick(Id,Count)==Id);
  for(int I=0;I<Nodes;I++){
   CHECK(Navigate(Navigate(I,1,0),-1,0)==I);
   CHECK(Navigate(Navigate(I,0,-1),0,1)==I);
   const auto& Skill=Talent(Id,I);
   CHECK(Labels.insert(Skill.Label).second);
   CHECK(Skill.Value>0&&*Skill.Label);
   Triggers[int(Skill.When)]=true;
   Effects[int(Skill.Effect)]=true;
   bool Live=false,Dormant=false;
   const int Head=Branch(I)*Rows;
   int Model=Write(0,Head,2);
   Model=Write(Model,I==Head+2?Head+2:Head+1,2);
   Model=Write(Write(Model,Head+3,1),Head+4,1);
   CHECK(Spent(Model)==6&&Canon(Model,6)==Model);
   const int Lesser=Refund(Model,6,I);
   // A single skill delta with valid ancestors, no dependents mixed in.
   const int Higher=Upgrade(Lesser,6,I);
   CHECK(Spent(Higher)==Spent(Lesser)+1);
   for(int Bits=0;Bits<512;Bits++){
    for(int K=0;K<3;K++){
     const FSignal S{bool(Bits&1),bool(Bits&2),bool(Bits&4),bool(Bits&8),bool(Bits&16),
      bool(Bits&32),bool(Bits&64),bool(Bits&128),K==0?.1f:K==1?.7f:1.f,K==0?.3f:.7f,
      K==0?.1f:.7f,K==0?.1f:.8f,K==0?3.f:K==1?10.f:17.f,bool(Bits&256)};
     const auto A=Prepare(Id,Higher,S),B=Prepare(Id,Lesser,S);
     const bool On=S.Check(Skill.When);
     CHECK(bool(A.Enabled&(1<<I))==On);
     CHECK(std::fabs(A.Read(Skill.Effect)-B.Read(Skill.Effect)-(On?Skill.Value:0.f))<.0001f);
     CHECK(A.Strength(Id)>0&&A.Period(Id)>=3.2f&&A.Hits()<=4);
     Live|=On;Dormant|=!On;
    }
   }
   CHECK(Live&&(Dormant||Skill.When==EWhen::Always));
  }
 }
 for(bool Flag:Triggers)CHECK(Flag);
 for(bool Flag:Effects)CHECK(Flag);
 // Exhaust every legal branch and every combination of three branches. No
 // random sampling of refunds, forks, progression, resets or point budgets.
 std::vector<int> Choices;
 for(int Code=0;Code<(1<<(2*Rows));Code++){
  const int Clean=Canon(Code,MaxBond);
  CHECK(Canon(Clean,MaxBond)==Clean);
  if(Code==Clean)Choices.push_back(Code);
 }
 int Builds=0;
 for(int A:Choices)for(int B:Choices)for(int C:Choices){
  const int Code=A|(B<<10)|(C<<20);
  if(Spent(Code)>MaxBond)continue;
  ++Builds;
  for(int Budget=Spent(Code);Budget<=MaxBond;Budget++)CheckBuild(Code,Budget);
 }
 uint32_t X=357u;
 for(int I=0;I<120000;I++){
  X=X*1664525u+1013904223u;
  const int Budget=int(X%13u);
  const int Model=Canon(int(X),Budget);
  CHECK(Spent(Model)<=Budget&&Canon(Model,Budget)==Model);
 }
 CHECK(Canon(INT_MIN,INT_MAX)==0&&!Node(-1)&&!Node(Nodes));
 CHECK(Refund(0,3,INT_MIN)==0&&Upgrade(0,2,Nodes)==0);
 CHECK(Threshold(1)==0&&Level(INT_MIN)==1&&Level(INT_MAX)==MaxBond);
 CHECK(Award(-1,INT_MAX)==MaxXP&&Award(MaxXP,-1)==MaxXP);
 for(int N=1;N<=MaxBond;N++){
  CHECK(Level(Threshold(N))==N);
  if(N>1)CHECK(Level(Threshold(N)-1)==N-1);
 }
 FProfile P;
 CHECK(!Credit(P,false).Gain&&P.PetXP.empty());
 P.PetSlot=-9;P.PetXP.assign({INT_MIN,INT_MAX,192,-1,0,51,70});P.PetTrees.assign({INT_MAX,6,-7,3});
 Repair(P);
 CHECK(!P.PetSlot&&P.PetTrees.Num()==Count&&P.PetXP.Num()==Count&&P.PetXP[0]==0&&P.PetXP[1]==MaxXP);
 CHECK(!P.PetTrees[2]&&P.PetTrees[3]==1);
 for(int Id=1;Id<=Count;Id++){
  P={};P.PetSlot=Id;
  int Levels=0;
  for(int I=0;I<240;I++){
   auto Up=Credit(P,I%9==8);
   if(Up.Promotion())Levels+=Up.After-Up.Before;
   CHECK(Up.Gain>=0&&Up.Gain<=(I%9==8?40:8));
  }
  CHECK(Levels==11&&XP(P,Id)==MaxXP);
  for(int K=1;K<=Count;K++)if(K!=Id)CHECK(XP(P,K)==Threshold(4));
  P.PetSlot=Pick(Id,1);Credit(P,true);
  CHECK(XP(P,Id)==MaxXP);
 }
 std::printf("PetCases PASS builds=%d talents=%d checks=%llu\n",Builds,int(Labels.size()),Tests);
}
