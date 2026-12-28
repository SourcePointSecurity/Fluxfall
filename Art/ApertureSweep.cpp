#include "CabinetRules.h"
#include "ApertureRules.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>
// Compile with the project's output headers. No Unreal state is required.
int main()
{
    using namespace OutputDesk;
    static_assert(Count==8);
    unsigned shifts=0,drafts=0,presets=0;
    for(int row=0;row<Count;++row)for(int position=0;position<Steps(row);++position)
    {
        FBoard b{};
        b.Applied.*Keys[row]=At(row,position);
        b.Open();
        b.Row=row;
        assert(!b.Changed());
        for(int turn:{-1,1}){
            FBoard x=b;
            FKeys k{};
            k.Right=turn>0;k.Left=turn<0;
            x.Step(k,0);
            const bool moves=position+turn>=0&&position+turn<Steps(row);
            assert(x.Changed()==moves);
            assert(Get(x.Draft,row)==At(row,position+(moves?turn:0)));
            FKeys cancel{};cancel.Accept=cancel.Cancel=true;
            assert(x.Step(cancel,1)==EAction::Cancel&&!x.Changed());
            ++shifts;
        }
    }
    for(int a=-4;a<=7;++a)for(int d=-4;d<=7;++d)
        for(int cap=0;cap<Steps(Limit);++cap)for(int v=0;v<Steps(Sync);++v)
            for(int scale=0;scale<Steps(Scale);++scale)for(int l=0;l<=1;++l)
                for(int f=0;f<=100;f+=25){
                    FBoard b{};
                    b.Applied={85,95,f,Caps[cap],v,Scales[scale],l,a,d};
                    b.Open();
                    const auto& cfg=b.Applied;
                    assert(cfg.Cap==Caps[cap]&&cfg.Scale==Scales[scale]&&cfg.Sync==v&&cfg.Flash==f&&cfg.Compact==l);
                    assert(cfg.Edges==FluxAperture::Style(a)&&cfg.Lighting==FluxAperture::Style(d));
                    assert(!b.Changed());
                    FKeys k{};k.Up=true;
                    b.Step(k,0);assert(b.Row==Scale);
                    b.Step(k,0);assert(b.Row==Sync);
                    b.Step(k,0);assert(b.Row==Limit);
                    b.Step(k,0);assert(b.Row==Lighting);
                    b.Step(k,0);assert(b.Row==Edges);
                    FKeys draft{};draft.Defaults=true;b.Step(draft,1);assert(b.Changed());
                    FKeys ok{};ok.Accept=true;
                    assert(b.Step(ok,2)==EAction::Apply&&!b.Changed()&&b.Applied.Lighting==0&&!b.Applied.Edges);
                    ++drafts;
                }
    using namespace FluxAperture;
    const FShot standard{3,15900,3,.1f,0,false};
    for(int i=-100;i<=100;++i){
        const int aa=FluxAperture::Edges(i);
        assert(aa==(i==1?1:i==2?2:i==3?4:-1));
        auto s=Sample(i,standard);
        assert(s.Volume==(i==3)&&s.Span>7900&&s.Splits>=2&&s.Splits<=4&&s.Contact>=0&&s.Contact<.01f);
        if(Style(i)==0)assert(s.Span==15900&&s.Exponent==3);
        for(int density=0;density<=1000;++density){
            const auto fog=Gain(.0001f*density);
            assert(fog>=.30f&&fog<=.60f);
            assert(NearFog(density*3.f)>=1170&&NearFog(density*3.f)+Fade<FogExtent);
            ++presets;
        }
    }
    std::printf("Aperture PASS | %u boundary shifts | %u mixed controller drafts | %u lighting cases\n",shifts,drafts,presets);
}
