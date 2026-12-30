// WebAssembly binding for the exact class rehearsal renderer used by Flux.
// No WASI entry points, file access, profile inputs or mutable simulation clock.
#if defined(__wasm__)
#define _LIBCPP_VERBOSE_ABORT(...) __builtin_trap()
#endif
#include "VocationCinema.cpp"

namespace
{
 namespace Film=CallingCinema;
 alignas(16) unsigned char Pixels[Film::Bytes];
 char Key[10];
}

#if defined(__wasm__)
// The native painter allocates exactly one depth buffer per frame. Back
// that allocation with a fixed arena, with no heap growth during playback.
namespace
{
 alignas(16) unsigned char Depth[Film::Bytes];
 bool Allocated=false;
}
void* operator new(std::size_t Amount)
{
 if(Allocated||Amount>sizeof(Depth))__builtin_trap();
 Allocated=true;
 return Depth;
}
void operator delete(void* Pointer) noexcept
{
 if(Pointer==nullptr)return;
 if(Pointer!=Depth||!Allocated)__builtin_trap();
 Allocated=false;
}
void operator delete(void* Pointer,std::size_t) noexcept{::operator delete(Pointer);}
extern "C" int memcmp(const void* Left,const void* Right,std::size_t N)
{
 auto A=static_cast<const unsigned char*>(Left);
 auto B=static_cast<const unsigned char*>(Right);
 for(std::size_t I=0;I<N;++I)if(A[I]!=B[I])return int(A[I])-int(B[I]);
 return 0;
}
#endif

extern "C" char* clip_key(){return Key;}
extern "C" unsigned char* render_frame(int Length,int Frame,int Width)
{
 if(Length<6||Length>=int(sizeof(Key))||(Width!=Film::TileWidth&&Width!=Film::Width))return nullptr;
 const auto Take=Film::Find(std::string_view(Key,Length));
 const auto Bytes=Width==Film::Width?Film::Bytes:Film::TileBytes;
 if(!Film::Render(Take,Frame,Pixels,Bytes))return nullptr;
 // Unreal textures use BGRA. A browser ImageData surface expects RGBA.
 for(std::size_t I=0;I<Bytes;I+=4)std::swap(Pixels[I],Pixels[I+2]);
 return Pixels;
}
