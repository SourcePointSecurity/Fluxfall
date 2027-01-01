#include "AdaptiveLens.h"
#include "OutputRules.h"
#include <cassert>
#include <cstdio>
int main()
{
    int checks=0;
    using namespace FluxLens;
    for(int s=-300;s<=300;++s)for(int cap=-1;cap<=240;++cap)
    {
        if(cap!=0&&!FluxOutput::CapSupported(cap))continue;
        const int f=Target(s,cap),us=BudgetMicros(s,cap);
        if(Automatic(s))
        {
            assert(f>0&&f<=-s&&(cap<=0||f<=cap));
            assert(us*f-1000000<=f/2&&1000000-us*f<=f/2);
            assert(EdgeChoice(0,s)==3);
        }
        else assert(!us&&!f&&EdgeChoice(0,s)==0);
        for(int aa=1;aa<4;++aa)assert(EdgeChoice(aa,s)==aa);
        ++checks;
    }
    for(int scale=-120;scale<=-60;scale+=30)
    {
        FScaleBand view;
        assert(!view.Changed(1920,1080,scale));
        view.Track(0,0,scale);
        assert(!view.Changed(1920,0,scale)&&view.Changed(1280,720,scale));
        view.Track(1280,720,scale);
        assert(!view.Changed(0,0,scale)&&!view.Changed(1680,720,scale));
        assert(view.Changed(1920,1080,scale));
        view.Track(0,0,scale);
        int last=100;
        for(int h=240;h<=4320;++h)
        {
            const int floor=Floor(h*4,h,scale);
            assert(floor>=60&&floor<=last&&floor==Floor(h,4*h,scale));
            assert(Fallback(h*4,h,scale)>=floor&&Fallback(h*4,h,scale)<=100);
            assert(h>800||floor>=90);
            assert(view.Changed(4*h,h,scale)==(floor!=last));
            if(view.Changed(4*h,h,scale))view.Track(4*h,h,scale);
            assert(view.Applied==floor&&!view.Changed(h,4*h,scale));
            last=floor;
            ++checks;
        }
    }
    // A fixed selection cancels any pending Auto update.
    FScaleBand manual;
    manual.Track(1920,1080,-120);
    manual.Track(1920,1080,75);
    assert(!manual.Applied&&!manual.Changed(1280,720,-120));
    std::printf("Adaptive display PASS checks=%d targets=3 heights=4081 externalAA=3\n",checks);
}
