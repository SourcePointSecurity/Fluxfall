#include "VocationCinema.cpp"
#include "VocationPages.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>

namespace V=CallingCinema;
using Key=V::ETrack;

std::string Number(int N,int Width)
{
 auto Text=std::to_string(N);
 while(int(Text.size())<Width)Text.insert(Text.begin(),'0');
 return Text;
}
int main(int Count,char** Args)
{
 int Tests=0,Keys=0,Rendered=0;
 std::vector<unsigned char> Pixels(V::Bytes+32,0xf3);
 auto* Out=Pixels.data()+16;
 std::set<std::uint64_t> Results;
 std::map<std::uint64_t,std::string> Examples;
 std::string Name;
 double SampleMs=0.;
 {
  const auto Begin=std::chrono::steady_clock::now();
  for(int F=0;F<V::Frames;++F){
   if(!V::Render(V::Find("power24"),F,Out,V::TileBytes))return 1;
   for(int I=0;I<16;++I)if(Pixels[I]!=0xf3||Out[V::TileBytes+I]!=0xf3)return 1;
  }
  SampleMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Begin).count()/V::Frames;
 }
 const auto Clock=std::chrono::steady_clock::now();
 bool Thorough=Count>1&&std::string(Args[1])=="--all";
 #define REQUIRE(Expr) do{++Tests;if(!(Expr)){std::fprintf(stderr,"Cinema error on line %d, %s\n",__LINE__,#Expr);return 1;}}while(0)
 if(Count==5&&std::string(Args[1])=="--paint"){
  const auto Take=V::Find(Args[2]);
  const int Index=std::stoi(Args[3]);
  REQUIRE(Take.Valid()&&V::Render(Take,Index,Out,V::Bytes));
  std::ofstream File(Args[4],std::ios::binary);
  REQUIRE(File.write(reinterpret_cast<const char*>(Out),V::Bytes).good());
  return 0;
 }
 REQUIRE(CallingPages::Audit());
 for(const char* Bad:{"","power01","power22","form137","path68","skill413","echo344","power96",
    "path288","form576","skill1728","echo1440","pilot47","power023","echo34","power-23","power99.ffr",
    "power23/","echo1e5","Power24","path+78","formt45","../power24"})REQUIRE(!V::Find(Bad).Valid());
 const auto Example=V::Find("power24");
 REQUIRE(!V::Render({},0,Out,V::Bytes)&&!V::Render(Example,-1,Out,V::Bytes)&&!V::Render(Example,84,Out,V::Bytes));
 REQUIRE(!V::Render(Example,0,nullptr,V::Bytes)&&!V::Render(Example,0,Out,V::Bytes-1));
 REQUIRE(!V::Render({Key::Form,85,2,3},0,Out,V::Bytes));
 REQUIRE(!V::Render({Key::Skill,87,2,6},0,Out,V::Bytes));
 auto Frame=[&](V::FTake Take,int N){
  if(!V::Render(Take,N,Out,V::Bytes))return false;
  ++Rendered;
  for(int I=0;I<16;++I)if(Pixels[I]!=0xf3||Out[V::Bytes+I]!=0xf3)return false;
  std::uint64_t Signature=0;
  int Lit=0,Shade=0;
  for(std::size_t I=0;I<V::Bytes;I+=4){
   if(Out[I+3]!=255)return false;
   if(I%12)continue;
   int L=Out[I]+Out[I+1]+Out[I+2];
   Lit+=int(L>475);Shade+=int(L<180);
   Signature=Signature*131u+unsigned(L);
  }
  if(Lit<40||Shade<1500)return false;
  Results.insert(Signature);
  if(Thorough&&!Name.empty()){
   const auto Same=Examples.find(Signature);
   if(Same!=Examples.end())std::printf("Common %s %s\n",Name.c_str(),Same->second.c_str());
   else Examples.emplace(Signature,Name);
  }
  return true;
 };
 for(int Id=V::C::Original;Id<V::C::Count;++Id){
  auto Movie=[&](std::string Label,Key Kind,int Column,int Variant){
   auto Entry=V::Find(Label);
   if(!Entry.Valid()||Entry.Id!=Id||Entry.Track!=Kind||Entry.Col!=Column||Entry.Variant!=Variant)return false;
   ++Keys;Name=Label;
   if(Thorough||Kind==Key::Power)return Frame(Entry,V::Cue+1);
   return true;
  };
  REQUIRE(Movie("power"+Number(Id,2),Key::Power,-1,-1));
  for(int C=0;C<3;++C){
   REQUIRE(Movie("path"+Number(Id*3+C,2),Key::Path,C,0));
   for(int N=0;N<2;++N)REQUIRE(Movie("form"+Number(Id*6+C*2+N,3),Key::Form,C,N+1));
   for(int R=0;R<6;++R)REQUIRE(Movie("skill"+Number(Id*18+3*R+C,3),Key::Skill,C,R));
   for(int R=0;R<5;++R)REQUIRE(Movie("echo"+Number(Id*15+3*R+C,3),Key::Echo,C,R));
  }
 }
 REQUIRE(Keys==3139&&Results.size()==(Thorough?3139u:73u));
 Name.clear();
 const int Unique=int(Results.size());
 REQUIRE(Frame(Example,45));
 auto Copy=Pixels;
 for(int N=0;N<84;++N)REQUIRE(Frame(Example,N));
 REQUIRE(Frame(Example,45)&&Pixels==Copy);
 const double MS=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Clock).count();
 std::printf("Live rehearsal PASS %d keys, %d frames, %d distinct effect views, %d checks, %.2fms/frame including readback\n",
   Keys,Rendered,Unique,Tests,MS/Rendered);
 std::printf("Tile %dx%d %.2fms, detailed view %dx%d\n",V::TileWidth,V::TileHeight,SampleMs,V::Width,V::Height);
 return 0;
}
