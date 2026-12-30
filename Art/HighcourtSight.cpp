// Optional accelerated CPU z buffer for the portable art sightline review.
// Only pre-transformed triangles and caller-owned depth buffers cross the ABI.
#include <algorithm>
#include <cmath>
#if defined(_WIN32)
#define FLUX_HC_REVIEW __declspec(dllexport)
#else
#define FLUX_HC_REVIEW
#endif
extern "C" FLUX_HC_REVIEW void Sight(const double* verts,int n,int w,int h,float* depth,int* label)
{
    for(int j=0;j<n;++j){
        const double* a=verts+9*j;
        const double* b=a+3;
        const double* c=b+3;
        const double ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2];
        const double vx=c[0]-a[0],vy=c[1]-a[1],vz=c[2]-a[2];
        const double area=ux*vy-uy*vx;
        if(area<=0.)continue;
        const int x0=std::max(0,int(std::min({a[0],b[0],c[0]})));
        const int y0=std::max(0,int(std::min({a[1],b[1],c[1]})));
        const int x1=std::min(w-1,int(std::max({a[0],b[0],c[0]})));
        const int y1=std::min(h-1,int(std::max({a[1],b[1],c[1]})));
        for(int y=y0;y<=y1;++y){
            const double q=y+.5-a[1];
            for(int x=x0;x<=x1;++x){
                const double p=x+.5-a[0];
                const double r=p*vy-q*vx,s=q*ux-p*uy;
                if(r<0||s<0||r+s>area)continue;
                const float z=float(a[2]+(r*uz+s*vz)/area);
                const int i=y*w+x;
                if(z>=depth[i]){label[i]=j;depth[i]=z;}
            }
        }
    }
}
