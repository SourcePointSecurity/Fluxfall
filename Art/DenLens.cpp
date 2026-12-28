// Tiny offline triangle rasterizer for repeated pose review without a GPU.
// Read one stream of packed float xyz corners and RGBX per face. Camera depth
// increases away from the eye. An RGBA response includes coverage.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

struct Vertex {float X,Y,Z;};
struct Face {Vertex Q[3];uint32_t Ink;};
static_assert(sizeof(Face)==40);
int main()
{
#if defined(_WIN32)
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    std::vector<float> Depth;
    std::vector<uint32_t> Screen;
    std::vector<Face> Tri;
    int Head[3];
    while(std::fread(Head,sizeof(int),3,stdin)==3)
    {
        const int W=Head[0],H=Head[1],N=Head[2];
        if(W<1||H<1||W>2048||H>2048||N<1||N>42000)return 1;
        Depth.assign(W*H,1.e30f);Screen.assign(W*H,0);
        Tri.resize(N);
        if(std::fread(Tri.data(),sizeof(Face),N,stdin)!=size_t(N))return 2;
        for(const Face& T:Tri)
        {
            const Vertex A=T.Q[0],B=T.Q[1],C=T.Q[2];
            const float U=B.X-A.X,V=B.Y-A.Y,X=C.X-A.X,Y=C.Y-A.Y;
            const float Det=U*Y-V*X;
            if(std::abs(Det)<.00001f)continue;
            const float R=1.f/Det;
            const int Left=std::max(0,int(std::floor(std::min({A.X,B.X,C.X}))));
            const int Right=std::min(W-1,int(std::ceil(std::max({A.X,B.X,C.X}))));
            const int Top=std::max(0,int(std::floor(std::min({A.Y,B.Y,C.Y}))));
            const int Bottom=std::min(H-1,int(std::ceil(std::max({A.Y,B.Y,C.Y}))));
            for(int I=Top;I<=Bottom;++I)
            {
                const float dy=float(I)+.5f-A.Y;
                for(int J=Left;J<=Right;++J)
                {
                    const float dx=float(J)+.5f-A.X;
                    const float P=(dx*Y-dy*X)*R,Q=(dy*U-dx*V)*R;
                    if(P<-.00001f||Q<-.00001f||P+Q>1.00001f)continue;
                    const float Z=A.Z+P*(B.Z-A.Z)+Q*(C.Z-A.Z);
                    const int K=I*W+J;
                    if(Z>=Depth[K])continue;
                    Depth[K]=Z;Screen[K]=T.Ink|0xff000000u;
                }
            }
        }
        if(std::fwrite(Screen.data(),sizeof(uint32_t),W*H,stdout)!=size_t(W*H))return 3;
        std::fflush(stdout);
    }
}
