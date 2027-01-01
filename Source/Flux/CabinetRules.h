#pragma once
#include "OutputSettings.h"

namespace OutputDesk
{
    enum ERow { Main, Effects, Flash, Edges, Lighting, Limit, Sync, Scale, Count };
    constexpr int32 FOutputSettings::* Keys[Count]={&FOutputSettings::Master,&FOutputSettings::Effects,
        &FOutputSettings::Flash,&FOutputSettings::Edges,&FOutputSettings::Lighting,&FOutputSettings::Cap,&FOutputSettings::Sync,&FOutputSettings::Scale};
    inline int Get(const FOutputSettings& Config,int I) { return Config.*Keys[I]; }
    inline constexpr int Caps[]={0,30,45,60,75,90,120,144,165,240,-1};
    inline constexpr int Scales[]={0,50,67,75,85,100,-60,-90,-120};
    inline int Steps(int I)
    {
        if(I==Limit) return sizeof(Caps)/sizeof(Caps[0]);
        if(I==Scale) return sizeof(Scales)/sizeof(Scales[0]);
        if(I==Sync) return 3;
        if(I==Edges||I==Lighting) return 4;
        return I==Flash?5:21;
    }
    inline int At(int I,int Step)
    {
        if(I==Limit)return Caps[Step];
        if(I==Scale)return Scales[Step];
        return Step*(I==Sync||I==Edges||I==Lighting?1:I==Flash?25:5);
    }
    inline int Index(int I,int Value)
    {
        for(int J=0;J<Steps(I);++J) if(At(I,J)==Value)return J;
        return -1;
    }
    inline void Sanitize(FOutputSettings& Config)
    {
        for(int I=0;I<Count;++I)
            if(Index(I,Get(Config,I))<0)Config.*Keys[I]=Get(FOutputSettings{},I);
        if(Config.Compact!=1)Config.Compact=0;
        if(Config.SightFocus!=0)Config.SightFocus=1;
        if(Config.NorthUp!=1)Config.NorthUp=0;
        if(Config.BoldMap!=1)Config.BoldMap=0;
    }
    // HUD choices are drawn from Applied directly. Only the eight rows
    // above require a sound, lighting or display update.
    inline bool BackendDifferent(const FOutputSettings& A,const FOutputSettings& B)
    {
        for(int I=0;I<Count;++I) if(Get(A,I)!=Get(B,I))return true;
        return false;
    }
    inline bool Different(const FOutputSettings& A,const FOutputSettings& B)
    {
        return BackendDifferent(A,B)||A.Compact!=B.Compact||A.SightFocus!=B.SightFocus||
            A.NorthUp!=B.NorthUp||A.BoldMap!=B.BoldMap;
    }
    enum class EAction { None, Cancel, Preview, Apply };
    struct FKeys
    {
        bool Cancel=false,Up=false,Down=false,Left=false,Right=false;
        bool Defaults=false,Sample=false,Accept=false,HoldLeft=false,HoldRight=false,Layout=false,Sight=false;
        bool NorthUp=false;
        bool BoldMap=false;
    };
    struct FBoard
    {
        FOutputSettings Applied,Draft;
        bool Active=false;
        int Row=0,Repeat=0;
        float Again=0,LastSample=-100;
        bool Changed() const { return Different(Applied,Draft); }
        void Open()
        {
            Sanitize(Applied);
            Active=true;Draft=Applied;Row=0;Repeat=0;
        }
        EAction Step(const FKeys& K,float Now)
        {
            if(!Active)return EAction::None;
            if(K.Cancel)
            {
                Active=false;Repeat=0;Draft=Applied;
                return EAction::Cancel;
            }
            const int Prior=Repeat;
            Repeat=0;
            if(K.Sight){Draft.SightFocus=Draft.SightFocus?0:1;return EAction::None;}
            if(K.Layout){Draft.Compact=Draft.Compact?0:1;return EAction::None;}
            if(K.NorthUp){Draft.NorthUp=Draft.NorthUp?0:1;return EAction::None;}
            if(K.BoldMap){Draft.BoldMap=Draft.BoldMap?0:1;return EAction::None;}
            if(K.Up||K.Down)
            {
                Row=(Row+int(K.Down)-int(K.Up)+Count)%Count;
                return EAction::None;
            }
            if(K.Defaults){Draft={};return EAction::None;}
            if(K.Left||K.Right||((K.HoldLeft||K.HoldRight)&&Prior))
            {
                int Dir=int(K.Right)-int(K.Left);
                if(!K.Right&&!K.Left)
                {
                    if(Prior!=int(K.HoldRight)-int(K.HoldLeft))return EAction::None;
                    Repeat=Prior;
                    if(Now<Again)return EAction::None;
                    Dir=Prior;
                }
                const int J=Index(Row,Get(Draft,Row))+Dir;
                if(!Dir||J<0||J>=Steps(Row))return EAction::None;
                Draft.*Keys[Row]=At(Row,J);
                if(Row<=Effects)
                {
                    Repeat=Dir;
                    Again=Now+((K.Left||K.Right)?.39f:.095f);
                }
                return EAction::None;
            }
            if(K.Sample)
            {
                if(Now-LastSample<.35f)return EAction::None;
                LastSample=Now;
                return EAction::Preview;
            }
            if(K.Accept)
            {
                const bool Change=Changed();
                Sanitize(Draft);
                Applied=Draft;Active=false;
                return Change?EAction::Apply:EAction::Cancel;
            }
            return EAction::None;
        }
    };
}
