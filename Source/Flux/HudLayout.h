#pragma once

// Logical pixels at 1280 x 720. Anchor at the right edge across aspect ratios.
// Reserve the approach to a shelter or current at y >= M - 62 (298 or lower).
namespace CampaignHud
{
    // Interpolate on the existing aim curve, independent of simulation rate.
    // The right column keeps its reserved rectangle for pickups and alerts.
    constexpr float Help(float Aim,bool Enabled,bool Playing,bool Lesson)
    {
        if(!Enabled||!Playing||Lesson||!(Aim>.08f))return 1.f;
        if(Aim>=.79f)return 0.f;
        const float T=(Aim-.08f)/.71f;
        return 1.f-T*T*(3.f-2.f*T);
    }
    template<class Field>
    float HelpFor(const Field& F,bool Lesson)
    {
        return Help(F.Aim,F.OutputCab.Applied.SightFocus!=0,
            F.Ready&&!F.Dead&&!F.Clear&&!F.Menu&&!F.Proof.Active&&!F.Practice&&F.Wait<=0,Lesson);
    }
    // The relay can coexist with an Expedition event. Reserve its row under
    // the event, then push world-space labels below both active cards.
    constexpr int RelayTop(bool Compact,bool Hazard,bool Event)
    {
        return (Event?278:Hazard?215:181)-(Compact?27:0);
    }
    template<class Field>
    bool EventCard(const Field& F){
        return F.Trek.Mode(F)&&F.BossPending&&
          (F.Skiff.VisibleEvent()||F.Rescue.Body.IsValid()||F.Spillway.Panel());
    }
    struct FStack
    {
        int Navigation, HoldTop, TomeTop, AwardTop, Bottom;
        bool Tight;
        int LeftFloor=216;
        // 158 x 156 at W-188,28. The left 198 pixels hold reminders.
        bool Scope=false,SideHold=false;
    };
    constexpr FStack Stack(bool Compact, int Hold, bool Tome, bool Award)
    {
        const int Extra=(Hold?Hold+4:0)+(int(Tome)+int(Award))*52;
        const bool Tight=Compact||28+164+Extra>294;
        const int Height=Tight?58:164;
        const int H=28+Height+4;
        const int T=H+(Hold?Hold+4:0);
        return {Height,H,T,T+(Tome?52:0),H+Extra-4,Tight};
    }

    constexpr FStack Scoped(bool Compact,int Hold,bool Tome,bool Award)
    {
        const int Cards=52*(int(Tome)+int(Award));
        // Two receipts can coexist with an active 99 px foundry timer.
        // Fold that timer under the two-row prompt, beside the map.
        const bool Side=Hold>0&&184+Hold+4+Cards>294;
        const int Base=Side?90:188;
        const int Bottom=Base+Hold;
        const int T=Hold&&Bottom>184?Bottom+4:188;
        return {156,Base,T,T+(Tome?52:0),T+Cards-4,Compact||Side,216,true,Side};
    }
    template<class Field>
    FStack Measure(const Field& F)
    {
        const auto& Job=F.Foundry;
        const bool Campaign=!F.Practice&&!F.Proof.Active;
        const bool Running=Campaign&&!F.Clear&&!F.Dead;
        const bool Available=Running&&F.Ready&&!F.Menu&&F.Wait<=0;
        const bool Intro=Available&&F.Age<6.5f&&F.P->Wave<=2&&Job.Eligible(F);
        const int Hold=!Available?0:Job.Heat.Busy()?99:(Job.Notice>0||Intro)?51:0;
        const bool Award=F.Rituals.Until>F.Age||(Running&&(F.Bonds.Flash||F.Insignia.Notice));
        if(Available)
            return Scoped(F.OutputCab.Applied.Compact!=0,Hold,F.TomeTime>0,Award);
        return Stack(Campaign&&F.OutputCab.Applied.Compact,Hold,F.TomeTime>0,Award);
    }
}

namespace CampaignHud
{
    // Retain a world-space tag's horizontal anchor. A short vertical nudge
    // clears a panel edge. A tag deep beneath a panel must not point at the
    // next enemy across the room. The underlying world effects are unchanged.
    inline float Tag(const FStack& S,float W,float H,float X,float Y,float Half,float Height,
                     bool CenterNotice,bool RightWarning,float Limit=56.f)
    {
        if(!(X>Half&&X<W-Half&&Y>0&&Y+Height<H))return -1.f;
        const float L=X-Half,R=X+Half;
        float Top=4.f;
        if(L<301.f)Top=float(S.LeftFloor);
        if(CenterNotice&&L<W*.5f+249.f&&R>W*.5f-249.f&&Top<194.f)Top=194.f;
        if(R>W-((S.Scope||S.Tight)?396.f:264.f)&&Top<float(32+S.Navigation))Top=float(32+S.Navigation);
        if(S.Bottom>28+S.Navigation&&R>W-396.f&&Top<float(S.Bottom+4)
            &&(Y+Height>float(S.HoldTop-4)||Top+Height>float(S.HoldTop-4)))Top=float(S.Bottom+4);
        float Fit=Y<Top?Top:Y;
        if(RightWarning&&R>W-332.f&&Fit+Height>H*.5f-66.f&&Fit<H*.5f+26.f)
        {
            const float Above=H*.5f-66.f-Height;
            const float Below=H*.5f+26.f;
            Fit=Above>=Top&&Y-Above<=Below-Y?Above:Below;
        }
        if(Fit>Y+Limit||Fit<Y-Limit||Fit+Height>H-120.f)return -1.f;
        if(Fit!=Y&&L<W*.5f+64.f&&R>W*.5f-64.f&&Fit<H*.5f+64.f&&Fit+Height>H*.5f-64.f)return -1.f;
        return Fit;
    }
    struct FAnchor { float X,Y; };
    inline FAnchor Status(const FStack& S,float W,float H,float X,float Y,bool CenterNotice,bool SideAlert)
    {
        const float Top=Tag(S,W,H,X,Y,37,16,CenterNotice,SideAlert);
        if(Top>=0)return {X,Top};
        // At the edge of the tutorial, keep a close tag beside its owner
        // rather than obscuring the movement or firing instructions.
        const float Left=W-((S.Scope||S.Tight)?434.f:302.f);
        if(X>Left&&X-Left<=54.f&&Y<28.f+float(S.Navigation))
            return {Left,Tag(S,W,H,Left,Y,37,16,CenterNotice,SideAlert,0)};
        return {X,-1};
    }
}
