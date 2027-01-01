// Emit compact native rehearsal samples for Art/ClassesCinemaTest.py.
// No Unreal runtime, input data or profile is needed.
#include "VocationCinema.cpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace
{
 namespace V=CallingCinema;
 unsigned char Pixels[V::Bytes];

 bool Sample(const char* Tag,int Index,int Pad,int Frame,int Width)
 {
  char Key[16]{};
  std::snprintf(Key,sizeof(Key),"%s%0*d",Tag,Pad,Index);
  const auto Plan=V::Find(Key);
  const auto Bytes=Width==V::Width?V::Bytes:V::TileBytes;
  if(!V::Render(Plan,Frame,Pixels,Bytes))return false;
  // 8 by 4 cells of RGB means plus a full-frame checksum. Cross-engine
  // trigonometry may slightly change a triangle's edge or a low bit.
  std::array<std::uint32_t,96> Sum{};
  std::uint32_t Check=2166136261u;
  const int Height=Width*9/16;
  for(int Y=0;Y<Height;++Y){
   for(int X=0;X<Width;++X){
    const auto* P=Pixels+4*(X+Width*Y);
    if(P[3]!=255)return false;
    const auto Cell=(X*8/Width+8*(Y*4/Height))*3;
    Sum[Cell]+=P[2];Sum[Cell+1]+=P[1];Sum[Cell+2]+=P[0];
    const std::uint32_t RGBA=P[2]+256u*P[1]+65536u*P[0]+0xff000000u;
    Check=(Check^RGBA)*16777619u;
   }
  }
  std::printf("%s %d %d %u",Key,Frame,Width,Check);
  for(const auto N:Sum)std::printf(" %u",N);
  std::putchar('\n');
  return true;
 }
}
int main()
{
 int Count=0;
 for(int Id=V::C::Original;Id<V::C::Count;++Id){
  constexpr int Marker=V::Cue+1;
  if(!Sample("power",Id,2,Marker,V::TileWidth))return 1;
  ++Count;
  for(int Col=0;Col<V::C::Cols;++Col){
   if(!Sample("path",Id*3+Col,2,Marker,V::TileWidth))return 1;
   ++Count;
   for(int J=0;J<2;++J){
    if(!Sample("form",Id*6+Col*2+J,3,Marker,V::TileWidth))return 1;
    ++Count;
   }
   for(int N=0;N<6;++N){
    if(!Sample("skill",Id*18+3*N+Col,3,Marker,V::TileWidth))return 1;
    ++Count;
   }
   for(int N=0;N<5;++N){
    if(!Sample("echo",Id*15+3*N+Col,3,Marker,V::TileWidth))return 1;
    ++Count;
   }
  }
 }
 if(Count!=4171)return 1;
 // Exercise the full export and the first and last entries in each bank.
 for(int Frame:{0,20,45,60,83}){
  for(int Id:{23,24,25,26,72,79,95,96,100,119})if(!Sample("power",Id,2,Frame,V::Width))return 1;
  for(int N:{69,287,288,359})if(!Sample("path",N,2,Frame,V::Width))return 1;
  for(int N:{138,575,576,719})if(!Sample("form",N,3,Frame,V::Width))return 1;
  for(int N:{414,1727,1728,2159})if(!Sample("skill",N,3,Frame,V::Width))return 1;
  for(int N:{345,1439,1440,1799})if(!Sample("echo",N,3,Frame,V::Width))return 1;
 }
 return 0;
}
