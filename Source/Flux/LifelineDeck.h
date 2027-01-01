#pragma once
#include "BreakshoreRules.h"
#include "LifelineRules.h"

namespace LifelineOps
{
namespace Road
{
constexpr int Coast(int Id)
{
    if(!Breakshore::Present(Id))return 0;
    const int Region=Breakshore::Region(Id);
    return Region==0?1:Region==4?2:Region==8?3:0;
}
constexpr bool Seaward(int Wave)
{
    return Slot(Wave)==2||Slot(Wave)==7||(Front(Wave)%2==1&&Slot(Wave)==5);
}
constexpr int Earlier(int Wave)
{
    return Front(Wave)*2+Front(Wave)/2+int(Slot(Wave)>2)+
        int(Front(Wave)%2==1&&Slot(Wave)>5)+int(Slot(Wave)>7);
}
struct FDraw
{
    unsigned Layout;
    int Selector,Area;
};
// Take a stable subsequence of the physical district deck. A save always
// reopens the same terrain and cache order. A failure rerolls just the jobs.
inline FDraw Draw(unsigned Campaign,int Wave)
{
    const unsigned Spine=Campaign+unsigned(Cycle(Wave))*0x8d12a02bu;
    const int Before=Earlier(Wave);
    const int Want=Seaward(Wave)?Before:Stage(Wave)-1-Before;
    int At=0;
    for(int I=1;I<=Breakshore::Count;++I)
    {
        const unsigned Layout=Spine+unsigned(I)*7919u;
        const int Area=Breakshore::Card(Layout,I);
        if((Coast(Area)>0)==Seaward(Wave)&&At++==Want)return {Layout,I,Area};
    }
    // A future deck with fewer shore plans still has a safe ordinary draw.
    return {Spine+7919u,1,Breakshore::Card(Spine+7919u,1)};
}
}
}
