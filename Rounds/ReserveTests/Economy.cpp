/* Read-only analytical harness for Expedition progression. All game rules stay in the project.
   Extract.py imports the actual methods and constants into a standalone C++ TU. */
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#define REQUIRE(x) do {if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';std::exit(1);}}while(false)
using int32=int;
using uint32=std::uint32_t;
using int64=std::int64_t;
using TCHAR=char;
#define TEXT(x) x
#define GENERATED_BODY()
#define UPROPERTY(...)
#define UE_ARRAY_COUNT(x) static_cast<int>(std::size(x))
constexpr int MAX_int32=2147483647,INDEX_NONE=-1;
namespace FMath {
template<class T>constexpr T Min(T a,T b){return std::min(a,b);}
template<class T>constexpr T Max(T a,T b){return std::max(a,b);}
template<class T>constexpr T Max3(T a,T b,T c){return Max(a,Max(b,c));}
template<class T>constexpr T Clamp(T x,T a,T b){return std::clamp(x,a,b);}
inline double Sqrt(double v){return std::sqrt(v);}
inline int FloorToInt(double v){return int(std::floor(v));}
}
#include "TempestRules.h"
#include "WakeRules.h"
#include "VigilRules.h"
#include "SoundingRules.h"
#include "CaravanLaw.h"
#include "KilnGrowth.h"
#include "Core.inl"
#include "TalentRules.h"
#include "ReserveRules.h"
#include "KeepTempo.h"
#include "PrizewindRules.h"
#include "WardenCrest.h"
#include "Encore.h"

struct FRandomStream {
    uint32 s;
    explicit FRandomStream(int seed):s(uint32(seed)){}
    float FRand(){s=s*196314165u+907633515u;return std::bit_cast<float>(0x3f800000u|(s>>9))-1.f;}
    int RandRange(int a,int b){REQUIRE(b>=a);return a+int(FRand()*float(b-a+1));}
};
template<int N> struct TInlineAllocator {};
template<typename T,typename Alloc=void> struct TArray:std::vector<T>{
    using std::vector<T>::vector;
    int Num()const{return int(this->size());}
    bool IsEmpty()const{return this->empty();}
    void Reset(){this->clear();}
    bool Contains(const T& val)const{return std::find(this->begin(),this->end(),val)!=this->end();}
    template<typename Fn>bool ContainsByPredicate(Fn f)const{return std::any_of(this->begin(),this->end(),f);}
    bool IsValidIndex(int i)const{return i>=0&&i<Num();}
    void Add(T x){this->push_back(x);}
    void SetNumZeroed(int n){this->resize(n);}
};
#include "VaultRules.h"
using Loot=VaultTrail::ESource;
struct Receipt {
    int Id=0,Wave=0;
    Loot Source=Loot::Normal;
    bool Fresh=false,Order=false;
    int Old=0,Grade=0,First=0,Second=0,A=0,B=0,X=0,Y=0,Gain=0,Metal=0,Spark=0;
};
struct Ledger {
    int Rolls=0,Drops=0,Change=0,Grade=0,KeepGain=0,Starters=0;
    void Push(Receipt r){
        bool better=r.Old<r.Grade||r.First<r.A||r.Second<r.B;
        if(r.Source==Loot::Keep){KeepGain+=int(better);return;}
        ++Rolls;Drops+=int(r.Fresh);Change+=int(better);Grade+=int(r.Old<r.Grade);
        Starters+=int(!r.Id);
    }
};
struct StudySlot {int Experience=0;};
// Accept the production rule's integer expression only when it fits the
// saved byte. Keep /W4 /WX on, including narrowing diagnostics elsewhere.
struct CrestByte {
    std::uint8_t Value=0;
    operator int()const{return Value;}
    CrestByte& operator=(int bits){
        REQUIRE(bits>=0&&bits<=WardenCrest::Mask);
        Value=std::uint8_t(bits);
        return *this;
    }
};
struct UFluxSave {
    static constexpr int MaxTier=16;
    int Level=1,JourneyId=1,XP=0,Kills=0,Wave=1,CampaignSeed=1,Equipped=0,DryKills=0,LootSerial=0;
    TArray<int> Owned{0,1},GunXP,WakeStudy;
    TArray<FFluxRoll> Rolls;
    TArray<StudySlot> Spellbooks;
    int CacheMask=0,CacheWave=0,HonorClaims=0,TrekPaid=0,TrekLane=0,TrekHall=0,TrekSeals=0,TrekGun=-1;
    int TrekReserve=0;
    int EliteRewardWave=0,CrestThrough=0;
    TArray<CrestByte> WardenCrests;
    int WakeTrack=1,WakeWorn=0,Alloy=0,Sparks=0,FocusGun=-1,FocusProgress=0;
    struct {
        bool JustFilled=false;
        int Pending=-1;
        void Route(UFluxSave&,int,int,int&,bool&){std::abort();}
    } Requests;
    bool LastWasNew=false;
    int LastCaseDrop=0,LastCaseA=0,LastCaseB=0,LastCaseGrade=0,LastCaseXP=0,LastCaseAlloy=0;
    Ledger Findings;
    FVigilRecord VigilRecord;
    Tempest::FDraft StormState;
    UFluxSave():GunXP(GunCount()),WakeStudy(3),Rolls(GunCount()),Spellbooks(8){}
    const char* RarityName(int)const{return "";}
    void Normalize(){std::abort();}
    void TrekRepair(){Driftbound::Repair(*this);Wakecraft::Repair(*this);
    ReserveStudy::Repair(*this);
    WardenCrest::Repair(*this);
    }
    bool ReadOnly()const{return false;}
    Tempest::FDraft TempestDraft()const{return StormState;}
    void WriteTempest(const Tempest::FDraft& D){StormState=D;Sparks=D.Sparks;}
    int GrantStudySparks(int);
    int SpellSlot(int i)const{return i;}
    void TempestDrop(bool Unchanged){
        Tempest::Duplicate(StormState,{Level,StormState.ActiveWave,false},LootSerial,Unchanged);
        Sparks=StormState.Sparks;
    }
    int SpellMK(int32) const;
    void AwardSpellXP(int32,int32);
    static int GunCount();
    static const FFluxGun& Gun(int);
    int NextXP()const;
    int GunLevel(int)const;
    int ArtBudget(int)const;
    static int TierLevel(int);
    int SignatureTier(int)const;
    void GrantAlloy(int);
    void AwardMastery(int);
    int RollLoot(bool,Loot,int=0);
    int Kill();
    int Advance();
    bool CanFind(int)const;
    int TrekPay(int&,int&,bool&);
};
struct FVigil{static int Award(UFluxSave&,int,bool,int&,int&,int&);};
#include "Methods.inl"

#include "Recovery.inl"
#include "Settlement.inl"

constexpr int Kinds=57,Guns=AfterstormBook::End,Normal=Guns-AuroraBook::Vaults;
int XPAt(int mk){return 10*(mk-1)*(mk+6);}

struct Case {
    const char* Label;
    int Lane,Seals,Warden;
    bool Scored=false,Second=false,Craft=false,Focus=false;
    int Reserve=0;
};
constexpr Case Tests[]={
    {"Discovery",1,3,4},
    {"Long",1,0,16},
    {"Mastery",2,3,4},
    {"Vigil",2,3,4,true,false,false,true},
    {"Portfolio",2,3,4,true,true},
    {"Forge",2,3,4,true,false,true,true},
    {"Rotate",1,3,4,false,false,false,false,1},
    {"Pinned",1,3,4,false,false,false,false,2},
    {"Unsealed",1,0,16,false,false,false,false,1},
};
struct Trial {
    UFluxSave P;
    int FirstFull=0,LastFind=0,FamiliesAt=0,Tier16=0,QualityAt=0,PointAt=0;
    int EmptyCards=0,Training=0,LevelFinds=0,TotalStudied=0,Improvements=0,Perfect=0;
    int XPFromShop=0,Crafts=0,MainChoice=0;
    int Reserved=0,Bonus=0,Choices=0,AddedTiers=0,Crossed=0,Offered=0,Both=0;
    bool Seen[Guns]{};
    int CountModels(){
        bool family[Kinds]{};
        for(int i:P.Owned)family[P.Gun(i).Model]=true;
        return int(std::count(family,family+Kinds,true));
    }
    int NextReserve(){
        for(int i=1;i<Guns;++i)
            if(P.Owned.Contains(i)&&P.GunLevel(i)<40)return i;
        return 0;
    }
    void Log(const Case& r,int seed,int w,int empty,int fresh,int kept,int gain,std::ofstream& file){
        int m9=0,m12=0,m40=0,m540=0,q11=0,qcap=0,potential=0,mk1=0;
        int m7=0,m20=0,m45=0;
        for(int i:P.Owned){
            int mk=P.GunLevel(i);
            const auto& a=P.Rolls[i];
            m7+=int(mk>=7);m20+=int(mk>=20);m45+=int(mk>=45);
            mk1+=int(mk==1);m9+=int(mk>=9);m12+=int(mk>=12);
            m40+=int(P.ArtBudget(i)>=15);m540+=int(mk>=540);
            q11+=int(a.Quality==11);qcap+=int(a.Quality==11&&a.FirstValue>=30&&a.SecondValue>=30);
        }
        for(int i=0;i<Guns;++i)potential+=int(P.CanFind(i));
        const auto& a=P.Rolls[0];
        const auto& d=P.Findings;
        file<<r.Label<<','<<seed<<','<<w<<','<<P.Kills<<','<<P.Level<<','<<P.Owned.Num()<<','<<potential<<','<<CountModels()
            <<','<<mk1<<','<<m9<<','<<m12<<','<<m40<<','<<m540<<','<<q11<<','<<qcap
            <<','<<P.GunXP[0]<<','<<P.GunLevel(0)<<','<<P.ArtBudget(0)<<','<<P.SignatureTier(0)
            <<','<<a.Quality<<','<<a.FirstValue<<','<<a.SecondValue<<','<<a.ItemLevel
            <<','<<P.Spellbooks[0].Experience<<','<<P.SpellMK(0)<<','<<P.Alloy<<','<<P.Sparks
            <<','<<d.Rolls<<','<<d.Drops<<','<<d.Change<<','<<d.Grade<<','<<d.Starters
            <<','<<empty<<','<<fresh<<','<<kept<<','<<gain<<','<<MainChoice
            <<','<<EmptyCards<<','<<Training<<','<<Improvements<<','<<TotalStudied<<','<<XPFromShop
            <<','<<FirstFull<<','<<LastFind<<','<<FamiliesAt<<','<<Tier16<<','<<PointAt<<','<<QualityAt
            <<','<<Crafts<<','<<P.VigilRecord.Crowns
            <<','<<m7<<','<<m20<<','<<m45<<','<<Offered<<','<<Reserved<<','<<Choices<<','<<AddedTiers
            <<','<<Crossed<<','<<Bonus<<','<<Both<<','<<P.GunLevel(1)<<','<<P.GunXP[1]<<'\n';
    }
    void Run(const Case& r,int seed,int until,std::ofstream& file){
        P.CampaignSeed=seed;P.FocusGun=r.Focus?0:-1;
        for(int entry=1;entry<=until;entry+=4){
            REQUIRE(P.Wave==entry);
            P.TrekRepair();
            const int find=Driftbound::Scout(P);
            const bool empty=find<0;
            EmptyCards+=empty;
            const bool collection=r.Lane==Driftbound::Collection;
            int chosen=collection?(empty?0:find):r.Second?NextReserve():0;
                        int reserve=-1;
            if(r.Reserve==2)P.Rolls[1].Favorite=true;
            if(r.Reserve&&empty){
                ReserveStudy::FHand offer;
                offer.Deal(P,find);
                if(offer.Count&&offer.Toggle()){
                    reserve=offer.Pick();Offered+=offer.Count;
                    REQUIRE(ReserveStudy::Sign(P,reserve));
                    REQUIRE(P.TrekGun==0&&P.Equipped==0);
                }
            }
            if(reserve<0)
            {REQUIRE(Driftbound::Book(P,r.Lane,chosen));}
            if(r.Scored)REQUIRE(ZenithRun::Begin(P.VigilRecord,P.Wave,true,entry==1?1:2,0));
            for(int i=0;i<4;++i){
                const int w=entry+i;
                REQUIRE(P.Wave==w);
                bool final=i==3;
                int n=final?std::min(r.Warden,6+std::min(w,10)):1+(r.Scored?8+2*std::min(26,w):Regulars(w));
                P.StormState.SelectedTier=r.Scored?Tempest::Highest(P.Level):0;
                Tempest::Begin(P.StormState,{P.Level,w,false},P.LootSerial);
                // Hold timing fixed across seeds. Four through sixteen kills in the warden room,
                // including its boss. The two endpoints bound support appearance and dismissal.
                for(int k=0;k<n;++k){
                    bool boss=final?k==n-4:k==n-1;
                    if(boss&&final&&Driftbound::Hall(w)>6)P.AwardMastery(120);
                    P.Kill();
                    if(boss)P.RollLoot(true,Loot::Warden);
                }
                // Two casts from each of two schools per sector, held across routes.
                for(int j=0;j<2;++j)P.AwardSpellXP(j,40);
                if(w%12==0){P.GrantAlloy(90);P.AwardMastery(300);}
                bool discovery=false;
                int prize=-1,gain=0,improve=0;
                if(!final){
                    REQUIRE(Driftbound::Record(P,i<r.Seals)==(i<r.Seals));
                    if(r.Scored)REQUIRE(ZenithRun::Bank(P.VigilRecord,w,true,true,true,false)>=0);
                }else{
                    const int before=P.Findings.KeepGain;
                    int metal=0;
                                        const int old=reserve<0?0:P.GunXP[reserve];
                    const int initial=reserve<0?0:ReserveStudy::Budget(P.GunLevel(reserve));
                    prize=P.TrekPay(gain,metal,discovery);
                    REQUIRE(P.TrekReserve==0);
                    if(reserve>=0){
                        const int delta=P.GunXP[reserve]-old;
                        REQUIRE(delta==ReserveStudy::XP(r.Seals)&&reserve!=prize&&P.Equipped==0);
                        int tiers=ReserveStudy::Budget(P.GunLevel(reserve))-initial;
                        REQUIRE(tiers>=0&&tiers<=4);
                        ++Reserved;Bonus+=delta;AddedTiers+=tiers;Crossed+=int(tiers>0);
                        if(!Seen[reserve]){Seen[reserve]=true;++Choices;}
                        Both+=int(discovery);
                    }
                    REQUIRE(prize>=0);
                    MainChoice+=int(prize==0);
                    if(collection&&!discovery){++Training;TotalStudied+=100;}
                    if(r.Scored){
                        int v=0,c=0,s=0;
                        const int points=FVigil::Award(P,prize,true,v,c,s);
                        REQUIRE(points==(entry==1?800:1000));
                        gain+=v;
                    }
                    improve=int(P.Findings.KeepGain>before);Improvements+=improve;
                }
                P.Advance();
                if(w%12==0)P.RollLoot(true,Loot::Chapter);
                Tempest::Clear(P.StormState,{P.Level,w,false});P.Sparks=P.StormState.Sparks;
                // Extreme bound. Spend every 240 Alloy directly at MK 12+ on one gun.
                if(r.Craft&&P.GunLevel(0)>=12&&P.SignatureTier(0)<16)
                    while(P.Alloy>=240&&P.SignatureTier(0)<16){
                        P.Alloy-=240;P.AwardMastery(1200);XPFromShop+=1200;++Crafts;
                    }
                if(!FirstFull&&P.Owned.Num()==Normal)FirstFull=w;
                if(!FamiliesAt&&CountModels()==Kinds)FamiliesAt=w;
                if(!Tier16&&P.SignatureTier(0)==16)Tier16=w;
                if(!PointAt&&P.ArtBudget(0)==15)PointAt=w;
                if(!QualityAt&&P.Rolls[0].Quality==11)QualityAt=w;
                if(final){
                    if(discovery)LastFind=w;
                    Log(r,seed,w,empty,discovery,improve,gain,file);
                }
            }
        }
        REQUIRE(P.Wave==until+1&&P.Owned.Num()<=Normal);
        REQUIRE(P.Findings.Rolls==P.LootSerial);
        for(int i:P.Owned)REQUIRE(AuroraBook::Zone(i)<0);
    }
};
int main(int argc,char** argv){
    Recovery();
    Settlement();
    REQUIRE(argc==3);
    int seeds=std::atoi(argv[1]),until=std::atoi(argv[2]);
    REQUIRE(seeds>0&&seeds<=500&&until>0&&until%4==0&&until<=10000);
    REQUIRE(UFluxSave::GunCount()==480&&Normal==477);
    UFluxSave T;
    int maxGate=0;
    for(int i=0;i<Guns;++i)if(AuroraBook::Zone(i)<0)maxGate=std::max(maxGate,T.Gun(i).Unlock);
    std::cout<<Normal<<" general guns, "<<Kinds<<" families, last unlock level "<<maxGate<<'\n';
    for(int mk=2;mk<=540;++mk){
        T.GunXP[0]=XPAt(mk)-1;REQUIRE(T.GunLevel(0)==mk-1);
        T.AwardMastery(1);REQUIRE(T.GunLevel(0)==mk);
    }
    std::ofstream file("Keeps.csv");
    file<<"path,seed,wave,kills,level,owned,eligible,families,mk1,mk9,mk12,mk40,mk540,q11,qcap,xp,rank,arts,tier,grade,a,b,item,spellxp,spellmk,alloy,sparks,rolls,drops,change,upgrades,repeats,empty,fresh,gain,keepxp,main,empties,studies,improved,studyxp,craftxp,fullat,lastfind,allat,topat,artsat,rarely,crafts,perfect,mk7,mk20,mk45,offered,reserve,trained,benefit,crossed,extra,both,pinmk,pinxp\n";
    for(const auto& r:Tests){
        for(int i=0;i<seeds;++i){Trial t;t.Run(r,757+104729*i,until,file);}
        std::cout<<r.Label<<" done\n";
    }
    file.close();
    REQUIRE(file.good());
    std::cout<<seeds*int(std::size(Tests))*until/4<<" simulated full keeps. PASS\n";
}
