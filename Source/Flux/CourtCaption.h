#pragma once
#include "HudLayout.h"

namespace FoldedCourt
{
constexpr float HalfLabel=108.f,LabelHeight=43.f;
// The reticle arc reaches 92px. If a panel is over this specific unit or
// if the enemy fills the screen, tuck the legend alongside its silhouette.
inline CampaignHud::FAnchor Caption(const CampaignHud::FStack& S,float W,float H,float X,float Y,bool Notice,bool Alert)
{
    constexpr float Half=HalfLabel;
    const float C=W*.5f,M=H*.5f;
    const auto Slot=[&](float A,float B)
    {
        if(A<Half+12||A>W-Half-12||B<=0)return -1.f;
        const float Fit=CampaignHud::Tag(S,W,H,A,B,Half,LabelHeight,Notice,Alert,69.f);
        if(Fit<112||Fit+LabelHeight>H-247)return -1.f;
        if(A>C-Half-105&&A<C+Half+105&&Fit+LabelHeight>M-105&&Fit<M+105)return -1.f;
        return Fit;
    };
    if(X<0||Y>H||X>W)return {-1,-1};
    float Fit=Slot(X,Y);
    if(Fit>=0&&Fit<=Y+5)return {X,Fit};
    if(X<C-163||X>C+163)return {-1,-1};
    const float Beside=232.f*(X<C?-1:1);
    for(int I=0;I<2;++I)
    {
        const float A=C+(I?-Beside:Beside);
        if(I&&(X<C-22||X>C+22))continue;
        Fit=Slot(A,M-113);
        if(Fit>0)return {A,Fit};
    }
    return {-1,-1};
}
}
