#include "DistrictWarm.h"
#include "DistrictProbe.h"
#include "Field.h"
#include "Campaign.h"
#include "CarillonScore.h"
#include "DriftOrrery.h"
#include "RootwakeRules.h"
#include "TitanBeamRules.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace DistrictWarm
{
namespace
{
// The exact CPU-side section names requested by these district finales.
// No materials, actors, PMCs or high-resolution inspector assets are made.
template<typename Visit>
bool WalkFinale(int Type,int& Cursor,bool DedicatedOnly,Visit&& PieceName)
{
    static const TCHAR* const Root[]={TEXT("rootwake_hull"),TEXT("rootwake_ring"),TEXT("rootwake_eye"),
        TEXT("rootwake_petal"),TEXT("rootwake_arm"),TEXT("rootwake_whip"),TEXT("rootwake_leg"),TEXT("rootwake_foot")};
    static const TCHAR* const Chimes[]={TEXT("carillon_hull"),TEXT("carillon_spire"),TEXT("carillon_crown"),
        TEXT("carillon_pendulum"),TEXT("carillon_plate"),TEXT("carillon_bell"),TEXT("carillon_arm_l"),
        TEXT("carillon_arm_r"),TEXT("carillon_leg"),TEXT("carillon_foot")};
    static const TCHAR* const Lamps[]={TEXT("beacon_hull"),TEXT("beacon_leg"),TEXT("beacon_arm"),
        TEXT("beacon_fist"),TEXT("beacon_lamp"),TEXT("beacon_lens")};
    static const TCHAR* const Orrery[]={TEXT("orrery_hull"),TEXT("orrery_eye"),TEXT("orrery_thigh"),
        TEXT("orrery_shin"),TEXT("orrery_boot"),TEXT("orrery_lance"),TEXT("orrery_port"),
        TEXT("orrery_starboard"),TEXT("orrery_iris"),TEXT("orrery_horizon"),TEXT("orrery_orbit")};
    auto Read=[&](auto& Names)
    {
        while(Cursor<int(UE_ARRAY_COUNT(Names)))if(PieceName(Names[Cursor++]))return true;
        return false;
    };
    if(Type==Rootwake::Type)return Read(Root);
    if(Type==Carillon::Type)return Read(Chimes);
    if(Type==DriftOrrery::Type)return Read(Orrery);
    if(Type==TitanBeam::Type)
    {
        static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan"));
        return !Old&&Read(Lamps);
    }
    if(DedicatedOnly||(Type!=6&&(Type<22||Type>26)))return false;
    static const TCHAR* const Prefix[]={TEXT("regent"),TEXT("eclipse"),TEXT("citadel"),TEXT("carapace"),TEXT("nimbus")};
    static const TCHAR* const Limb[]={TEXT("_leg"),TEXT("_arm"),TEXT("_body"),TEXT("_core")};
    const TCHAR* Base=Type==6?TEXT("seraph"):Prefix[Type-22];
    while(Cursor<(Type==6?3:4))if(PieceName(*(FString(Base)+Limb[Cursor++])))return true;
    return false;
}

bool Finale(int Type,int& Cursor)
{
    return WalkFinale(Type,Cursor,false,Piece);
}

bool Ordinary(const AField& F)
{
    if(!F.P||!F.Ready||!F.BossPending||F.HasBoss||F.Dead||F.HP<=0||F.Clear||F.Menu||F.Chart||
       F.Wait>0||F.Age<.2f||F.Showcase||F.Practice||F.Story||F.Proof.Active||F.Automation)return false;
    if(F.P->Wave==1)return !F.Vigil.Active&&!F.Dungeon.Active()&&!F.Aviary.Active()&&!F.Summit.Active()&&
        !F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&!F.Redoubt.Active()&&!F.Passage.Active()&&
        (F.P->JourneyId==0||(F.P->JourneyId==1&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==1));
    return Thunder::Eligible(F);
}

void Spend(FOrder& Order,const AField& F)
{
    const auto& P=*F.P;
    const int W=P.Wave;
    const bool Signed=P.JourneyId==1;
    const bool Horde=P.JourneyId==2;
    const int Total=Horde?Endless::Quota(W,1):FOpeningRanks::Regulars(W);
    const int Draw=Horde?F.Swarm.Clock.Issued:Total-F.Left;
    if(!Horde&&F.Left<=3&&F.Bots.Num()<12)
    {
        Finale(F.BossType,Order.Final);
        return;
    }
    if(F.Pursuers.Active()||F.Foundry.Heat.Work()||F.Skiff.IsRunning()||F.Rescue.Run.Escort())return;

    // Forecast the two appointments without rolling or mutating the roster.
    // Do not speculate on random elites, hidden AI or the next sector.
    if(Signed&&W>=5)
    {
        for(int I=0;I<2;++I)
        {
            const int At=I?Total/2:5;
            const int Until=I?Total-5:Total/2-1;
            if(Draw+4<At||Draw>Until||(F.Convoy.Offered&(1<<I)))continue;
            const int K=Caravan::KindFor(uint32(P.CampaignSeed),W,I);
            if(NextEscort(K,Order.Escort[I]))return;
        }
    }
    if(W<2||F.Pursuers.State==3||Draw+6<Thunder::Window(W,Total))return;
    const int Base=((W-1)/8)*8;
    const int First=Signed?4:FluxRun::NextBoss(F.Seed,Base+1)-Base;
    const int K=Thunder::Scheduled(uint32(P.CampaignSeed),W,First);
    if(!K||NextHunt(K,Order.Hunt[K-1]))return;
    if(Thunder::Converges(uint32(P.CampaignSeed),W,First,P.JourneyId))NextHunt(3-K,Order.Hunt[2-K]);
}
}

void DedicatedParts(int Type,TArray<FString>& Names)
{
    check(IsInGameThread());
    Names.Reset();
    int Cursor=0;
    WalkFinale(Type,Cursor,true,[&Names](const TCHAR* Name){Names.Emplace(Name);return false;});
}

void FOrder::Tick(const AField& F,float Dt,double Since)
{
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ColdDistricts"));
    if(Legacy||!Ordinary(F))return;
    const double Begin=FPlatformTime::Seconds();
    if(!Quota.Ready(Dt,(Begin-Since)*1000.))return;
#if !UE_BUILD_SHIPPING
    DistrictProbe::FScope Cost(DistrictProbe::Prep);
#endif
    Spend(*this,F);
    Quota.Charge((FPlatformTime::Seconds()-Begin)*1000.);
}
}
