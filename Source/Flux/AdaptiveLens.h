#pragma once

// The three negative scale codes are explicit target rates. Retain zero and
// every positive code so a user-selected fixed scale survives an upgrade.
namespace FluxLens
{
    constexpr bool Automatic(int Scale) {return Scale==-60||Scale==-90||Scale==-120;}
    constexpr int Target(int Scale,int Cap)
    {
        if(!Automatic(Scale))return 0;
        return Cap>0&&Cap<-Scale?Cap:-Scale;
    }
    constexpr int BudgetMicros(int Scale,int Cap)
    {
        const int Hz=Target(Scale,Cap);
        return Hz?(1000000+Hz/2)/Hz:0;
    }
    // Preserve a high floor on smaller displays. Very wide windows are
    // classified by their shorter side so a 1080p ultrawide stays legible.
    constexpr int Floor(int Width,int Height,int Scale)
    {
        if(!Automatic(Scale))return 100;
        const int Side=Width<Height?Width:Height;
        if(Side>0&&Side<=800)return 90;
        const bool Sharp=Scale==-60;
        if(Side<=1100)return Sharp?84:78;
        if(Side<=1600)return Sharp?76:70;
        return Sharp?67:60;
    }
    // Some worlds start before the first viewport has a size. Stay armed
    // across minimization and resize only when a real size changes band.
    struct FScaleBand
    {
        int Applied=0;
        constexpr void Track(int Width,int Height,int Scale)
        {
            Applied=Automatic(Scale)?(Width>0&&Height>0?Floor(Width,Height,Scale):-1):0;
        }
        constexpr bool Changed(int Width,int Height,int Scale) const
        {
            return Applied!=0&&Automatic(Scale)&&Width>0&&Height>0&&
                   Floor(Width,Height,Scale)!=Applied;
        }
    };
    constexpr int EdgeChoice(int Selected,int Scale)
    {
        return Selected==0&&Automatic(Scale)?3:Selected;
    }
    // Avoid a permanent low-resolution fallback when frame timings are unavailable.
    constexpr int Fallback(int Width,int Height,int Scale)
    {
        const int Limit=Floor(Width,Height,Scale);
        return Limit>=84?100:Limit>=76?90:85;
    }
}

static_assert(FluxLens::Target(-90,75)==75&&FluxLens::Target(-60,-1)==60&&FluxLens::Target(67,60)==0);
static_assert(FluxLens::BudgetMicros(-60,0)==16667&&FluxLens::BudgetMicros(-120,0)==8333);
static_assert(FluxLens::Floor(3840,2160,-60)==67&&FluxLens::Floor(2560,1080,-90)==78);
