// Reproduce the socket table with Rounds/CheckStudio.py.
#include "../Source/Flux/ConcourseLayout.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace FluxConcourse;
int main()
{
    int count=0;
    auto emit=[&](int style,int big,int side,const FMount& a)
    {
        assert(a.Unit>=0&&a.Unit<Count&&a.Face>=0&&a.Face<4);
        assert(a.W>0&&a.H>0&&a.Z>0&&a.Depth>.5&&a.Depth*18.5<17.1);
        ++count;
        std::printf("%d,%d,%d,%d,%d,%g,%g,%g,%g,%g,%g\n",style,big,side,int(a.Unit),a.Face,a.X,a.Y,a.Z,a.W,a.H,a.Depth);
    };
    for(int i=0;i<=10;++i)Inside(i,[&](const FMount& a)
    {
        if(i==0)
            assert(a.Z>=253||std::abs(a.X)-a.W*.5>368.5);
        if(i==1)
            assert(a.Z>=362.||std::abs(a.Y)+a.W*.5<218.);
        if(i==2)
            assert(a.Z>326.&&a.X*a.Y>0.);
        emit(i,-1,0,a);
    });
    for(int n=0;n<6;++n)
    for(int j:{0,1})
    {
        const bool major=j==1;
        const double W=major?3710:2690,D=major?1720:719,T=major?775:620,B=major?2160:1550;
        Hall(n,major,[&](const FMount& a,bool outside)
        {
            const auto x=std::abs(a.X),y=std::abs(a.Y),r=a.W*.5;
            assert(a.Z+a.H<=T);
            if(a.Face%2==0)
            {
                assert(x==W&&!outside&&y+r<D);
                assert((y-r>241&&a.Z+a.H<377)||(a.Z>409.5)||(y-r>306.5));
            }
            else if(y==D+(outside?64.:0.))
            {
                assert(x+r<W);
                assert((x+r<=625)||(x-r>=B+241)||(a.Z>332.5&&x+r<=B-241)||(a.Z>455.5));
            }
            else
            {
                assert(major&&!outside&&a.Z+a.H<429.);
                if(a.Unit==Tag)
                {
                    assert((a.Z>=283&&a.Z+a.H<438)||a.Z+a.H<66.5);
                    assert(a.W<(x<900.?532.:721.)*.25);
                }
                else assert((a.Z+a.H<66.5)||(a.Z+a.H<250.5&&a.Unit==Desk));
            }
            emit(n,j,int(outside),a);
        });
    }
    assert(Trade(0)==3&&Trade(1)==1&&Trade(2)==4&&Trade(3)==0);
    std::fprintf(stderr,"PASS %d socket placements\n",count);
}


