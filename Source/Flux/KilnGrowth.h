#pragma once
#include "AuroraBook.h"
#include "HighwaterBook.h"

// Stable, append-only family groups. The drill never consumes a normal roll.
namespace BrassBook
{
    constexpr int First=336,Models=4,Variants=16,End=First+Models*Variants;
    constexpr bool Gun(int Id){return Id>=First&&Id<End;}
    constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
    constexpr int Start(int F){return First+F*Variants;}
    constexpr int Bit(int F){return F>=0&&F<Models?1<<F:0;}
    constexpr int Need=3;
    constexpr int Affix[]={5,3,2,1};
    constexpr bool Reserve(int Serial){return Serial>0&&Serial%5==1&&Serial%3!=0;}
    constexpr bool Switch(int Id,int Rank){return Gun(Id)&&Rank==5;}
    // The mark belongs to a live target. No global projectile or actor lookup.
    struct Mark
    {
        int Id=-1;
        float Until=0;
        void Stamp(int Weapon,float T,bool Qualified){
            if(Gun(Weapon)&&Qualified){Id=Weapon;Until=T+4.f;}
        }
        int Read(int Active,float T)const{return Id==Active&&T<Until?Id:-1;}
    };
    struct Card
    {
        int Counts[Models]={},Active=-1;
        float Until=0;
        void Reset(){Active=-1;Until=0;for(int& N:Counts)N=0;}
        // Paid is the award lock. Saving a ready blueprint is an award too.
        int Record(int Id,int Wave,int& Paid,int& Bank,float Now){
            const int F=Family(Id);
            if(F<0||Wave<=Paid||(Bank&Bit(F)))return -1;
            Active=F;Until=Now+1.75f;
            if(++Counts[F]<Need)return -1;
            Paid=Wave;Bank|=Bit(F);return F;
        }
    };
}


namespace Glassworks
{
    constexpr int First=224, Models=4, Variants=12, End=First+Models*Variants;
    constexpr bool Gun(int Id){return Id>=First&&Id<End;}
    constexpr float TimeCut=.5f;
    // One school only, stable ties by school index. Active spell durations never change.
    inline bool Recharge(float* Timers,int Count)
    {
        if(!Timers)return false;
        int Best=-1;
        for(int I=0;I<Count;++I)
            if(Timers[I]>0&&(Best<0||Timers[I]>Timers[Best]))Best=I;
        if(Best<0)return false;
        Timers[Best]=Timers[Best]>TimeCut?Timers[Best]-TimeCut:0.f;
        return true;
    }
}

// A partner school is fixed by frame. Either live affix can tune it.
namespace StarKit
{
    constexpr int First=Glassworks::End, Models=4, Variants=16, End=First+Models*Variants;
    constexpr bool Gun(int Id){return Id>=First&&Id<End;}
    constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
    constexpr int Schools[]={1,2,3,0};
    constexpr int Stats[][2]={{4,5},{0,7},{1,3},{2,6}};
    constexpr int School(int Id){return Gun(Id)?Schools[Family(Id)]:-1;}
    constexpr bool Fits(int Id,int Stat){
        return Gun(Id)&&(Stat==Stats[Family(Id)][0]||Stat==Stats[Family(Id)][1]);
    }
    constexpr bool Switch(int Id,int Rank){
        return ((AuroraBook::Gun(Id)||AfterstormBook::Gun(Id)||Highwater::Gun(Id)||Archipelago::Gun(Id)||Arsenal::Gun(Id))&&Rank==5)||BrassBook::Switch(Id,Rank)||(Rank<=5&&((Gun(Id)&&Rank>=3)||(Glassworks::Gun(Id)&&Rank==5)));
    }
    constexpr float Cut(int Rank,bool Matched){
        return Rank>=3&&Rank<=5?.12f*Rank+(Matched?.2f:0.f):0.f;
    }
    inline bool Channel(int Id,int Rank,bool Matched,float* Timers){
        const int Slot=School(Id);
        const float Delta=Cut(Rank,Matched);
        if(!Timers||Slot<0||Timers[Slot]<=0||Delta<=0)return false;
        Timers[Slot]=Timers[Slot]>Delta?Timers[Slot]-Delta:0.f;
        return true;
    }
}

// A Temper mark is a confirmed weapon technique on a live enemy.
// One shot can meet the second signature condition on a later pellet.
// It cannot cross its own rank threshold and cash out on the same shot.
namespace KilnGrowth
{
    constexpr int First=184, Models=5, Variants=8, End=First+Models*Variants;
    constexpr int Steps[]={0,5,20,60,150,360};
    constexpr int Ranks=5;
    constexpr float Lock=1.25f;
    constexpr bool Gun(int Id){return Id>=First&&Id<End;}
    constexpr int Clean(int Hits){return Hits<0?0:Hits>Steps[Ranks]?Steps[Ranks]:Hits;}
    constexpr int Rank(int Hits){
        int Result=0;
        for(int I=1;I<=Ranks;++I)if(Hits>=Steps[I])Result=I;
        return Result;
    }
    constexpr int Next(int Hits){
        const int At=Rank(Hits);
        return At<Ranks?Steps[At+1]:Steps[Ranks];
    }
    struct FContact
    {
        int Id,SnapshotId,SnapshotRank;
        bool Technique,Linked,Active,Campaign,Live;
        float Time;
        bool Refract=false,Matched=false;
    };
    struct FShot
    {
        int Owner=-1,AtFire=0;
        bool Paid=false,UsesTime=false,Resonant=false;
        // Return true only on a milestone, so ordinary pellets never request
        // checkpoint writes. Remaining progress travels with campaign saves.
        bool Resolve(FContact C,int& Hits,float& Mana,float MaxMana,float& ReadyAt,float* Timers=nullptr,int* Ammo=nullptr,int Capacity=0,int TimerCount=4)
        {
            if((!Gun(C.Id)&&!Glassworks::Gun(C.Id)&&!StarKit::Gun(C.Id)&&!BrassBook::Gun(C.Id)&&!AuroraBook::Gun(C.Id)&&!AfterstormBook::Gun(C.Id)&&!Highwater::Gun(C.Id)&&!Archipelago::Gun(C.Id)&&!Arsenal::Gun(C.Id))||C.Id!=C.SnapshotId||!C.Technique||!C.Campaign||!C.Live)return false;
            bool Promoted=false;
            if(Owner<0){
                Owner=C.Id;
                AtFire=C.SnapshotRank>=0&&C.SnapshotRank<=Ranks?C.SnapshotRank:0;
                const int Prior=Rank(Hits);
                if(AtFire>Prior)AtFire=Prior;
                UsesTime=StarKit::Switch(C.Id,AtFire)&&C.Refract;
                Resonant=C.Matched;
                Hits=Clean(Hits);
                if(Hits<Steps[Ranks])++Hits;
                Promoted=Rank(Hits)>Prior;
            }
            if(Owner==C.Id&&C.Active&&C.Linked&&!Paid&&AtFire>0&&C.Time>=ReadyAt){
                if(UsesTime){
                    if(BrassBook::Gun(Owner)){
                        if(!Ammo||*Ammo<0||*Ammo>=Capacity)return Promoted;
                        ++*Ammo;
                    }else if(StarKit::Gun(Owner)){
                        if(!StarKit::Channel(Owner,AtFire,Resonant,Timers))return Promoted;
                    }else if(!Glassworks::Recharge(Timers,TimerCount))return Promoted;
                }else{
                    if(Mana>=MaxMana)return Promoted;
                    Mana=Mana+AtFire>MaxMana?MaxMana:Mana+AtFire;
                }
                Paid=true;ReadyAt=C.Time+Lock;
            }
            return Promoted;
        }
    };
}
