// Portable field fitting exporter. Build against Source/Flux as C++17.
// No game save, renderer, external asset library or engine is needed.
#include "AttireRules.h"
#include "FieldSuitPose.h"
#include <cmath>
#include <cstring>
#include <iostream>
#include <cstdlib>
#include <array>

namespace A=FluxAttire;
namespace R=FieldSuitRig;
using std::cout;
static void Check(bool Ok,const char* What)
{
 if(!Ok){std::cerr<<"Armorer check failed for "<<What<<"\n";std::exit(1);}
}
template<class T,size_t N>
static void Field(const char* Name,const T (&Items)[N]){
 cout<<Name;
 for(auto Entry:Items)cout<<'\t'<<Entry;
 cout<<'\n';
}
static void Catalog()
{
 Field("arts",A::Arts);Field("cast",A::Actions);Field("rest",A::CapeRest);Field("mapped",A::StatForSet);
 Field("slot",A::Location);Field("series",A::Sets);Field("bands",A::BandNames);
 Field("finish",A::Finish);Field("paint",A::Swatches);Field("rarity",A::Grade);Field("hue",A::Hue);
 Field("names",A::StatNames);Field("track",A::TrackNames);Field("trackInfo",A::TrackText);
 Field("perk",A::Bonuses);Field("amount",A::SetAmount);Field("gates",A::Gates);Field("xp",A::XP);
 cout<<"cap";
 for(int J=0;J<A::Stats;++J){A::FBenefits B;B.Value[J]=10000;cout<<'\t'<<B.Get(J);}
 cout<<"\nbudget";
 for(int X:A::XP)cout<<'\t'<<A::Limit(X);
 cout<<"\n";
 for(int Ring=0;Ring<2;++Ring){
  const int Id=Ring?A::FirstRing:0;
  cout<<(Ring?"ringPrice":"gearPrice");
  for(int T=0;T<A::Tiers;++T)cout<<'\t'<<A::Cost(Id,T);
  cout<<'\n';
  for(int V=0;V<64;++V){
   A::FBenefits Plain,Raised;
   Plain.Add(Id,0,A::XP[A::MaxLevel-1],0);
   Raised.Add(Id,0,A::XP[A::MaxLevel-1],V);
   cout<<(Ring?"ringUpgrade":"gearUpgrade")<<'\t'<<V<<'\t'<<(A::Legal(V,A::Points)?A::Spent(V):-1);
   for(int J=0;J<A::Stats;++J)cout<<'\t'<<Raised.Value[J]-Plain.Value[J];
   cout<<'\n';
  }
 }
 for(int K=0;K<A::Places;++K){
  cout<<"list\t"<<K;
  for(int J=0;J<A::Options(K);++J)cout<<'\t'<<A::Item(K,J);
  cout<<'\n';
 }
 for(int Id=0;Id<A::Count;++Id){
  cout<<"item\t"<<Id<<'\t'<<A::Set(Id);
  for(int T=0;T<A::Tiers;++T)for(int X:A::XP){
   A::FBenefits B;B.Add(Id,T,X,0);
   for(int Value:B.Value)cout<<'\t'<<Value;
  }
  cout<<'\n';
 }
 cout<<"joints";
 for(int D=0;D<5;++D)cout<<'\t'<<R::Width(D)<<'\t'<<R::Length(D);
 cout<<'\n';
}
// Quantized world transforms. The interpolation in the planner samples the
// same 8 s cycle and checks quaternion signs before blending orientations.
static void Poses()
{
 for(int Hero=0;Hero<60;++Hero)for(int I=0;I<32;++I){
  const auto P=R::Sample(Hero,R::Seconds*I/32.,true);
  for(const auto& Frame:P.World){
   const auto V=Frame.Origin,G=Frame.Facing.Imag;
   Check(std::abs(Frame.Facing.Sq()-1.)<.000005,"joint orientation");
   for(double X:{V.X*128.,V.Y*128.,V.Z*128.,G.X*32000.,G.Y*32000.,G.Z*32000.,Frame.Facing.W*32000.}){
    Check(std::isfinite(X)&&std::abs(X)<32767.,"pose range");
    cout<<std::lround(X)<<' ';
   }
   cout<<'\n';
  }
 }
}
static void Fixtures(bool Write)
{
 int Checked=0;
 for(int Sample=0;Sample<384;++Sample){
  A::FBenefits B;
  int Slots[A::Places]{};
  for(int K=0;K<A::Places;++K){
   const unsigned Draw=A::Mix(unsigned(K*197+Sample*65537));
   if(Sample%17!=0&&Draw%11==0){if(Write)cout<<"0,";continue;}
   const int Cut=K>=A::Body?(K-A::Body+Sample)%A::Bands:
     Sample%17==0?(Sample/17)%A::Cuts:int(Draw%A::Cuts);
   const int Id=A::Item(K,Cut),Tier=int((Draw>>7)%A::Tiers);
   const int L=int((Draw>>11)%A::MaxLevel);
   const int Dye=int((Draw>>16)%A::Dyes);
   int V=int((Draw>>18)&63);
   while(!A::Legal(V,A::Limit(A::XP[L])))--V;
   Slots[K]=A::Pack(Id,Dye,V);
   Check(A::Shape(K,Slots[K])&&A::DyeOf(Slots[K])==Dye&&A::Unpack(Slots[K])==Id&&A::Tree(Slots[K])==V,"canonical shape");
   B.Add(Id,Tier,A::XP[L],V);
   if(Write)cout<<Slots[K]<<':'<<Tier<<':'<<L<<',';
   ++Checked;
  }
  Check(A::ValidKit(Slots,A::Places),"unique kit");
  if(Write){
   cout<<'\t'<<B.Worn;
   for(int J=0;J<A::Stats;++J)cout<<'\t'<<B.Get(J);
   for(int J=0;J<A::Cuts;++J)cout<<'\t'<<B.Pieces[J]<<'\t'<<B.Bonus(J);
   cout<<'\n';
  }
 }
 if(!Write)cout<<"Armorer PASS 384 mixed outfit fixtures / "<<Checked<<" legal equipment records\n";
}
int main(int argc,char** argv){
 static_assert(A::Count==320&&A::Places==24&&A::FirstRing==112&&R::Count==39);
 if(argc>1&&!std::strcmp(argv[1],"--catalog"))Catalog();
 else if(argc>1&&!std::strcmp(argv[1],"--poses"))Poses();
 else if(argc>1&&!std::strcmp(argv[1],"--fixtures"))Fixtures(true);
 else{
  int Rules=0;
  for(int Id=0;Id<A::Count;++Id)for(int T=0;T<A::Tiers;++T)for(int X:A::XP){
   A::FBenefits Base;
   Base.Add(Id,T,X,0);
   for(int N=0;N<64;++N){
    A::FBenefits B;B.Add(Id,T,X,N);
    const bool Ok=A::Legal(N,A::Limit(X));
    Check(B.Worn==int(Ok),"budget");
    if(!Ok)continue;
    A::FBenefits Raw,Reference;
    const int Family=A::Ring(Id)?A::FirstRing:0;
    Raw.Add(Family,0,A::XP[A::MaxLevel-1],0);
    Reference.Add(Family,0,A::XP[A::MaxLevel-1],N);
    for(int J=0;J<A::Stats;++J)
     Check(B.Value[J]==Base.Value[J]+Reference.Value[J]-Raw.Value[J],"native contribution table");
    ++Rules;
   }
  }
  cout<<Rules<<" native item, rarity, level and track combinations\n";
  Fixtures(false);
 }
 return 0;
}
