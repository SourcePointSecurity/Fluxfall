#include "Progress.h"
#include "TalentDeck.h"
#include "SpellEvolutionRules.h"
#include "SpellVerseRules.h"

namespace FluxBook
{
    constexpr int32 NodesPerBook=9;
    constexpr int32 MaxPoints=12;
    constexpr int32 Pity=20;
    constexpr int32 Legendary=3;
    // Only tome drops live on a school. High bits from older profiles are not elite unlocks.
    constexpr int32 CatalystBits=31;
    constexpr bool Valid(int32 School) { return School>=0 && School<UFluxSave::SchoolCount; }
    constexpr int32 Local(int32 Id)
    {
        if (Id>=60 && Id<69) return Id-60;
        return Id>=0 && Id<NodesPerBook?Id:INDEX_NONE;
    }

    constexpr const TCHAR* Names[]={TEXT("Chain Lightning"),TEXT("Fireball"),TEXT("Ice Storm"),TEXT("Spirit Wolf"),TEXT("Undertide"),TEXT("Moon Gate"),TEXT("Thornwake"),TEXT("Sun Lens")};
    constexpr FFluxSpellNode Nodes[][NodesPerBook]={
        {
            {TEXT("High Voltage"),TEXT("+10% damage")},
            {TEXT("Arc Span"),TEXT("+1.2 m jump range")},
            {TEXT("Grounding"),TEXT("-6% mana cost")},
            {TEXT("Flash Coil"),TEXT("-8% cooldown")},
            {TEXT("Forked Bolt"),TEXT("+2 targets")},
            {TEXT("Thunderclap"),TEXT("+0.22s stun")},
            {TEXT("Aftershock"),TEXT("Hits repeat for 50% damage")},
            {TEXT("Short Circuit"),TEXT("+60% damage below 35% enemy HP")},
            {TEXT("Recharge"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Cinder"),TEXT("+10% damage")},
            {TEXT("Heat Wave"),TEXT("+0.65 m blast radius")},
            {TEXT("Kindling"),TEXT("-6% cooldown")},
            {TEXT("Slow Burn"),TEXT("-8% mana cost")},
            {TEXT("Split Flame"),TEXT("+1 shot, -15% damage per shot")},
            {TEXT("Warmth"),TEXT("Heal 4% of max HP on cast")},
            {TEXT("Reignite"),TEXT("Hits repeat for 50% damage")},
            {TEXT("Ashes"),TEXT("+60% damage below 35% enemy HP")},
            {TEXT("Devour"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Black Ice"),TEXT("+9% pulse damage")},
            {TEXT("Whiteout"),TEXT("+1.1 m storm radius")},
            {TEXT("Permafrost"),TEXT("-5% cooldown")},
            {TEXT("Hailstorm"),TEXT("-8% time between pulses")},
            {TEXT("Deep Winter"),TEXT("+2 pulses")},
            {TEXT("Ice Armor"),TEXT("Gain 5% max HP as shield on cast")},
            {TEXT("Mirror Ice"),TEXT("Hits repeat for 50% damage")},
            {TEXT("Brittle"),TEXT("+60% damage below 35% enemy HP")},
            {TEXT("Meltwater"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Fangs"),TEXT("+8% bite damage")},
            {TEXT("Frenzy"),TEXT("-6% time between bites")},
            {TEXT("Pact"),TEXT("-6% mana cost")},
            {TEXT("Long Hunt"),TEXT("+2s wolf duration")},
            {TEXT("Wolf Pack"),TEXT("+1 wolf, -15% damage per wolf")},
            {TEXT("Keen Scent"),TEXT("+2.5 m hunting range")},
            {TEXT("Twin Fang"),TEXT("Hits repeat for 50% damage")},
            {TEXT("Blood Moon"),TEXT("+60% damage below 35% enemy HP")},
            {TEXT("Soul Bond"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Hydraulic"),TEXT("+9% wave damage per rank")},
            {TEXT("Shoal"),TEXT("+55 cm wave radius per rank")},
            {TEXT("Siphon"),TEXT("-6% mana cost per rank")},
            {TEXT("Springtide"),TEXT("-8% cooldown per rank")},
            {TEXT("Undercurrent"),TEXT("+3.5 m travel per rank")},
            {TEXT("Shipwreck"),TEXT("+0.12 s stagger per rank")},
            {TEXT("Ebb"),TEXT("Return through foes for 55% damage")},
            {TEXT("Split Sea"),TEXT("Fan out 18 degrees each side, -16% damage")},
            {TEXT("Lifeline"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Silver Edge"),TEXT("+8% blade damage per rank")},
            {TEXT("High Orbit"),TEXT("+3 m launch reach, +65 cm orbit radius")},
            {TEXT("Waxing"),TEXT("-6% mana cost per rank")},
            {TEXT("Transit"),TEXT("-8% cooldown per rank")},
            {TEXT("Satellite"),TEXT("+1 blade and +2 launches per rank")},
            {TEXT("Night Watch"),TEXT("+0.8 s uptime per rank")},
            {TEXT("Dark Moon"),TEXT("Auto slash nearby at 62%, no launches")},
            {TEXT("Moon Ward"),TEXT("First 2 returns shield 5% each, -20% damage")},
            {TEXT("Blood Price"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Needlepoint"),TEXT("+10% burst damage per rank")},
            {TEXT("Taproot"),TEXT("+36 cm blast radius per rank")},
            {TEXT("Water table"),TEXT("-6% mana cost per rank")},
            {TEXT("Spring bud"),TEXT("-7% cooldown per rank")},
            {TEXT("Seed drill"),TEXT("+1 pod along the line per rank")},
            {TEXT("Coppice"),TEXT("+1.2 s on patrol per rank")},
            {TEXT("Furrow"),TEXT("Plant forward. +50% echo after 0.42s")},
            {TEXT("Barkguard"),TEXT("Wide catch. Intercepts shield 4% each")},
            {TEXT("Heartwood"),TEXT("Heal 1% per hit, 5% per cast max")}
        },
        {
            {TEXT("Sunspot"),TEXT("+9% beam damage per rank")},
            {TEXT("Aperture"),TEXT("+8 cm beam and +32 cm bloom radius")},
            {TEXT("Sundial"),TEXT("-6% mana cost per rank")},
            {TEXT("Quick silver"),TEXT("-8% cooldown per rank")},
            {TEXT("Facet"),TEXT("+1 beam per rank")},
            {TEXT("Fast shutter"),TEXT("-12% time to full power per rank")},
            {TEXT("Lighthouse"),TEXT("Auto-fire at full charge for 75% damage")},
            {TEXT("Starburst"),TEXT("First hit explodes. 60% area damage")},
            {TEXT("Bright blood"),TEXT("Heal 1% per hit, 5% per cast max")}
        }
    };
    static_assert(UE_ARRAY_COUNT(Names)==UFluxSave::SchoolCount && UE_ARRAY_COUNT(Nodes)==UFluxSave::SchoolCount);

    constexpr const TCHAR* Catalysts[]={TEXT("Unbound"),TEXT("Emberglass"),TEXT("Wellspring"),TEXT("Clockwork"),TEXT("Starshard"),
        TEXT("Arc Stitch"),TEXT("Furnace"),TEXT("Mercy"),TEXT("Skytrace")};
    constexpr const TCHAR* Effects[]={
        TEXT("No catalyst bonus"),TEXT("+18% damage, +10% mana cost"),TEXT("-22% mana cost, -8% damage"),
        TEXT("-17% cooldown, -8% radius"),TEXT("+12% damage, +15% radius, 4% ward")
        ,TEXT("Spell hit then crit to stun nearby foes"),TEXT("Spell hit then hit within 10 m to refill"),
        TEXT("Spell hit then shoot two foes to recover"),TEXT("Spell hit then fire midair or hit at 16 m+")
    };
    static_assert(UE_ARRAY_COUNT(Catalysts)==UFluxSave::CatalystCount && UE_ARRAY_COUNT(Effects)==UFluxSave::CatalystCount);
}

void UFluxSave::NormalizeSpells()
{
    const int32 Previous=FMath::Clamp(Spellbooks.Num(),4,SchoolCount);
    Spellbooks.SetNum(SchoolCount);
    EquippedSpells.SetNumZeroed(2);
    if (EquippedSpells[0]>=Previous || !FluxBook::Valid(EquippedSpells[0])) EquippedSpells[0]=0;
    if (EquippedSpells[1]>=Previous || !FluxBook::Valid(EquippedSpells[1]) || EquippedSpells[1]==EquippedSpells[0])
        EquippedSpells[1]=EquippedSpells[0]==0?1:0;
    TomeSerial=FMath::Max<int64>(0,TomeSerial);
    DryTomes=FMath::Clamp(DryTomes,0,FluxBook::Pity-1);
    EliteCycle=FMath::Clamp(EliteCycle,0,3);
    NormalizeRituals();
    const auto Shelf=SigilShelf();SigilKnown=Shelf.Known;SigilEtched=Shelf.Etched;SigilWave=Shelf.Paid;
    LastTomeSchool=INDEX_NONE;
    LastTomeGrade=0;
    for(int32 School=0;School<SchoolCount;++School)
    {
        auto& Book=Spellbooks[School];
        Book.Experience=FMath::Max(0,Book.Experience);
        Book.Evolution=SpellEvo::Clean(Book.Evolution,EvolutionMK(School));
        Book.Incantation=FluxVerses::Clean(Book.Incantation,VerseMK(School));
        Book.Grade=FMath::Clamp(Book.Grade,0,FluxBook::Legendary);
        Book.BookRank=FMath::Max(Book.Grade?1:0,Book.BookRank);
        if (Book.BookRank && !Book.Grade) Book.Grade=1;
        Book.CatalystMask=(Book.CatalystMask & FluxBook::CatalystBits)|1;
        if (Book.Grade==FluxBook::Legendary) Book.CatalystMask|=1<<4;
        if (!CatalystOwned(School,Book.ActiveCatalyst)) Book.ActiveCatalyst=0;
        Book.Ranks.SetNumZeroed(FluxBook::NodesPerBook);
        ValidateSpells(School);
    }
    WriteBond(Bond());
}

const TCHAR* UFluxSave::SpellName(int32 School)
{
    return FluxBook::Valid(School)?FluxBook::Names[School]:TEXT("Unknown");
}

const FFluxSpellNode& UFluxSave::SpellNode(int32 School,int32 NodeId)
{
    static const FFluxSpellNode Invalid={TEXT("Unknown"),TEXT("Unavailable")};
    const int32 Index=FluxBook::Local(NodeId);
    return FluxBook::Valid(School) && Index>=0?FluxBook::Nodes[School][Index]:Invalid;
}

int32 UFluxSave::SpellMax(int32 NodeId)
{
    const int32 Index=FluxBook::Local(NodeId);
    return Index<0?0:3-Index/3;
}

int32 UFluxSave::SpellRank(int32 School,int32 NodeId) const
{
    const int32 Index=FluxBook::Local(NodeId);
    return Spellbooks.IsValidIndex(School) && Spellbooks[School].Ranks.IsValidIndex(Index)?
        Spellbooks[School].Ranks[Index]:0;
}

// MK 2 needs two casts, MK 3 another three, etc. At MK M the cumulative
// requirement is 10*(M-1)*(M+2). XP and damage can grow beyond the tree budget.
int32 UFluxSave::SpellMK(int32 School) const
{
    if (!Spellbooks.IsValidIndex(School)) return 0;
    return FMath::FloorToInt((FMath::Sqrt(9.0+.4*Spellbooks[School].Experience)-1.0)*.5);
}

int32 UFluxSave::SpellProgress(int32 School) const
{
    const int64 Mk=SpellMK(School);
    return Mk?int32(Spellbooks[School].Experience-10*(Mk-1)*(Mk+2)):0;
}

int32 UFluxSave::SpellNeed(int32 School) const
{
    return Spellbooks.IsValidIndex(School)?20*(SpellMK(School)+1):0;
}

void UFluxSave::AwardSpellXP(int32 School,int32 Amount)
{
    if (!Spellbooks.IsValidIndex(School) || Amount<=0) return;
    auto& Value=Spellbooks[School].Experience;
    Value+=FMath::Min(Amount,MAX_int32-Value);
}

int32 UFluxSave::SpellPoints(int32 School) const
{
    if (!Spellbooks.IsValidIndex(School)) return 0;
    int32 Available=FMath::Min(SpellMK(School),FluxBook::MaxPoints);
    for(uint8 Spent:Spellbooks[School].Ranks) Available-=Spent;
    return Available;
}

FString UFluxSave::SpellRequirement(int32 School,int32 NodeId) const
{
    const int32 Index=FluxBook::Local(NodeId);
    if (!Spellbooks.IsValidIndex(School) || !Spellbooks[School].Ranks.IsValidIndex(Index)) return TEXT("Unknown spell skill");
    if (SpellRank(School,Index)>=SpellMax(Index)) return TEXT("Fully ranked");
    if (Index>=6 && (SpellRank(School,6)||SpellRank(School,7)||SpellRank(School,8))) return TEXT("Refund other capstone first");
    if (Index>=3 && !SpellRank(School,Index-3)) return FString(TEXT("Requires "))+SpellNode(School,Index-3).Name;
    int32 Need=Index<3?0:Index<6?3:7;
    for(int32 I=0;I<Index/3*3;++I) Need-=SpellRank(School,I);
    if (Need>0) return FString::Printf(TEXT("Spend %d more above"),Need);
    if (SpellPoints(School)<=0) return SpellMK(School)>=FluxBook::MaxPoints?
        FString(TEXT("Refund a point to continue")):FString::Printf(TEXT("Next point at MK %d"),SpellMK(School)+1);
    return {};
}

bool UFluxSave::SpellLearn(int32 School,int32 NodeId)
{
    if (!SpellRequirement(School,NodeId).IsEmpty()) return false;
    ++Spellbooks[School].Ranks[FluxBook::Local(NodeId)];
    return true;
}

void UFluxSave::ValidateSpells(int32 School)
{
    auto& Current=Spellbooks[School].Ranks;
    uint8 Prior[FluxBook::NodesPerBook];
    for(int32 I=0;I<FluxBook::NodesPerBook;++I)
    {
        Prior[I]=Current[I];
        Current[I]=0;
    }
    // Top-down replay restores only affordable ranks whose ancestors survived.
    for(int32 I=0;I<FluxBook::NodesPerBook;++I)
        for(int32 J=0;J<Prior[I];++J)
            if (!SpellLearn(School,I)) break;
}

bool UFluxSave::SpellRefund(int32 School,int32 NodeId)
{
    if (!SpellRank(School,NodeId)) return false;
    --Spellbooks[School].Ranks[FluxBook::Local(NodeId)];
    ValidateSpells(School);
    return true;
}

bool UFluxSave::SpellReset(int32 School)
{
    if (!Spellbooks.IsValidIndex(School) || SpellPoints(School)==FMath::Min(SpellMK(School),FluxBook::MaxPoints)) return false;
    Spellbooks[School].Ranks.Init(0,FluxBook::NodesPerBook);
    return true;
}

int32 UFluxSave::SpellSlot(int32 SlotIndex) const
{
    return SlotIndex<2 && EquippedSpells.IsValidIndex(SlotIndex) && FluxBook::Valid(EquippedSpells[SlotIndex])?EquippedSpells[SlotIndex]:INDEX_NONE;
}

bool UFluxSave::EquipSpell(int32 SlotIndex,int32 School)
{
    if (SlotIndex>=2 || EquippedSpells.Num()!=2 || !EquippedSpells.IsValidIndex(SlotIndex) || !FluxBook::Valid(School) || SpellSlot(SlotIndex)==School) return false;
    if (SpellSlot(1-SlotIndex)==School) Swap(EquippedSpells[0],EquippedSpells[1]);
    else EquippedSpells[SlotIndex]=School;
    return true;
}

int32 UFluxSave::TomeGrade(int32 School) const
{
    return Spellbooks.IsValidIndex(School)?Spellbooks[School].Grade:0;
}

int32 UFluxSave::TomeRank(int32 School) const
{
    return Spellbooks.IsValidIndex(School)?Spellbooks[School].BookRank:0;
}

int32 UFluxSave::Catalyst(int32 School) const
{
    return Spellbooks.IsValidIndex(School) && CatalystOwned(School,Spellbooks[School].ActiveCatalyst)?Spellbooks[School].ActiveCatalyst:0;
}

bool UFluxSave::CatalystOwned(int32 School,int32 Id) const
{
    return Spellbooks.IsValidIndex(School) && Id>=0 && Id<CatalystCount && (Id!=4 || TomeGrade(School)==FluxBook::Legendary) &&
        (Id>=5?SigilShelf().Has(VanguardInk::KindOf(Id)):(Spellbooks[School].CatalystMask & (1<<Id))!=0);
}

bool UFluxSave::CycleCatalyst(int32 School)
{
    const int32 Current=Catalyst(School);
    for(int32 Step=1;Step<CatalystCount;++Step)
    {
        const int32 Next=(Current+Step)%CatalystCount;
        if (CatalystOwned(School,Next))
        {
            Spellbooks[School].ActiveCatalyst=Next;
            return true;
        }
    }
    return false;
}

const TCHAR* UFluxSave::CatalystName(int32 Id)
{
    return FluxBook::Catalysts[Id>=0 && Id<CatalystCount?Id:0];
}

const TCHAR* UFluxSave::CatalystText(int32 Id)
{
    return FluxBook::Effects[Id>=0 && Id<CatalystCount?Id:0];
}

FString UFluxSave::RollTome(bool Elite)
{
    LastTomeSchool=INDEX_NONE;
    LastTomeGrade=0;
    // Independent stream: rolling a book never changes the next firearm drop.
    const bool First=TomeSerial==0;
    if (TomeSerial<MAX_int64) ++TomeSerial;
    const uint32 Key=uint32(TomeSerial) ^ uint32(TomeSerial>>32)*0x7feb352du;
    FRandomStream Dice(int32(uint32(CampaignSeed) ^ Key*0x9e3779b9u ^ 0xbb67ae85u));
    if (Elite) EliteCycle=(EliteCycle+1)%4;
    if (!First && !Elite && ++DryTomes<FluxBook::Pity && Dice.RandRange(0,99)>=6) return {};
    DryTomes=0;
    const int32 RollValue=Dice.RandRange(0,99);
    if (First) LastTomeGrade=1;
    else if ((Elite && !EliteCycle) || RollValue<(Elite?12:3)) LastTomeGrade=3;
    else LastTomeGrade=RollValue<(Elite?50:20)?2:1;
    // Fill empty books first. For legendary finds, complete all eight distinct
    // legendary tomes before offering duplicates. Ordinary drops still matter.
    int32 Choices[SchoolCount];
    int32 Available=0;
    for(int32 I=0;I<SchoolCount;++I)
        if (TomeGrade(I)<(LastTomeGrade==3?3:1)) Choices[Available++]=I;
    const int32 School=Available?Choices[Dice.RandRange(0,Available-1)]:Dice.RandRange(0,SchoolCount-1);
    LastTomeSchool=School;
    auto& Book=Spellbooks[School];
    const bool FirstForSchool=!Book.Grade;
    Book.Grade=FMath::Max(Book.Grade,LastTomeGrade);
    const int32 Gain=1<<(LastTomeGrade-1);
    Book.BookRank+=FMath::Min(Gain,MAX_int32-Book.BookRank);
    // Every tome also binds a catalyst. Lower-grade drops favor unowned ones.
    int32 Trinket=4;
    if (LastTomeGrade<3)
    {
        Available=0;
        for(int32 I=1;I<=3;++I) if (!CatalystOwned(School,I)) Choices[Available++]=I;
        Trinket=Available?Choices[Dice.RandRange(0,Available-1)]:Dice.RandRange(1,3);
    }
    const bool Found=!CatalystOwned(School,Trinket);
    Book.CatalystMask|=1<<Trinket;
    if (FirstForSchool&&Book.ActiveCatalyst<5) Book.ActiveCatalyst=Trinket;
    static const TCHAR* Grades[]={TEXT(""),TEXT("RARE"),TEXT("EPIC"),TEXT("LEGENDARY")};
    return FString::Printf(TEXT("%s   /   %s +%d%s%s"),Grades[LastTomeGrade],SpellName(School),Gain,
        Found?TEXT("   /   "):TEXT(""),Found?CatalystName(Trinket):TEXT(""));
}

FFluxSpellStats UFluxSave::Spell(int32 School) const
{
    return SpellWith(School,Catalyst(School));
}
FFluxSpellStats UFluxSave::PreviewSigil(int32 School) const
{
    return SpellWith(School,0);
}
FFluxSpellStats UFluxSave::SpellWith(int32 School,int32 Gear) const
{
    FFluxSpellStats S;
    if (!FluxBook::Valid(School) || !Spellbooks.IsValidIndex(School)) return S;
    const auto RankAt=[&](int32 Index){return SpellRank(School,Index);};
    if(School>=4) S.Mode=RankAt(6)?1:RankAt(7)?2:0;
    const int32 Split=RankAt(4);
    switch(School)
    {
        case 0:
            S.Cost=22.f*(1-.06f*RankAt(2));
            S.Damage=72.f*(1+.10f*RankAt(0));
            S.Cooldown=6.f*(1-.08f*RankAt(3));
            S.Radius=760.f+120*RankAt(1);
            S.Count=4+2*Split;
            S.Interval=.14f;
            S.Duration=S.Interval*S.Count+.19f;
            S.Stun=.4f+.22f*RankAt(5);
            break;
        case 1:
            S.Cost=30.f*(1-.08f*RankAt(3));
            S.Damage=130.f*(1+.10f*RankAt(0))*(1-.15f*Split);
            S.Cooldown=8.f*(1-.06f*RankAt(2));
            S.Radius=480.f+65*RankAt(1);
            S.Count=1+Split;
            S.Interval=.12f;
            S.Duration=2.5f;
            S.Stun=.15f;
            S.Heal=.04f*RankAt(5)*MaxHP();
            break;
        case 2:
            S.Cost=36.f;
            S.Damage=29.f*(1+.09f*RankAt(0));
            S.Cooldown=12.f*(1-.05f*RankAt(2));
            S.Radius=720.f+110*RankAt(1);
            S.Count=7+2*Split;
            S.Interval=.70f*(1-.08f*RankAt(3));
            S.Duration=S.Count*S.Interval;
            S.Stun=.65f;
            S.Shield=.05f*RankAt(5)*MaxHP();
            break;
        case 3:
            S.Form=WolfForm();S.Gift=WolfGift();
            S.Cost=38.f*(1-.06f*RankAt(2));
            S.Damage=50.f*(1+.08f*RankAt(0))*(1-.15f*Split);
            S.Cooldown=15.f;
            S.Radius=1900.f+250*RankAt(5);
            S.Duration=10.f+2*RankAt(3);
            S.Interval=.78f*(1-.06f*RankAt(1));
            S.Stun=.22f;
            S.Count=1+Split;
            break;
        case 4:
            S.Cost=32.f*(1-.06f*RankAt(2));
            S.Damage=94.f*(1+.09f*RankAt(0))*(S.Mode==2?.84f:1.f);
            S.Cooldown=9.f*(1-.08f*RankAt(3));
            S.Radius=290.f+55*RankAt(1);
            S.Reach=1600.f+350*Split;
            S.Pull=180.f;
            S.Stun=.28f+.12f*RankAt(5);
            S.Duration=1.25f; S.Interval=.1f; S.Count=1;
            break;
        case 5:
            S.Cost=36.f*(1-.06f*RankAt(2));
            S.Damage=58.f*(1+.08f*RankAt(0))*(S.Mode==1?.62f:S.Mode==2?.8f:1.f);
            S.Cooldown=14.f*(1-.08f*RankAt(3));
            S.Count=2+Split; S.Budget=4+2*S.Count;
            S.Radius=390.f+65*RankAt(1);
            S.Reach=2400.f+300*RankAt(1);
            S.Duration=6.f+.8f*RankAt(5);
            S.Interval=S.Mode==1?.70f:.58f;
            break;
        case 6:
            S.Cost=34.f*(1-.06f*RankAt(2));
            S.Damage=95.f*(1+.10f*RankAt(0));
            S.Cooldown=13.f*(1-.07f*RankAt(3));
            S.Count=3+Split;
            S.Radius=310.f+36*RankAt(1);
            S.Reach=1750.f;
            S.Duration=6.5f+1.2f*RankAt(5);
            S.Interval=.42f;
            S.Stun=.48f;
            break;
        case 7:
            S.Cost=32.f*(1-.06f*RankAt(2));
            S.Damage=138.f*(1+.09f*RankAt(0))*(S.Mode==1?.75f:1.f);
            S.Cooldown=15.f*(1-.08f*RankAt(3));
            S.Count=2+Split;
            S.Radius=33.f+8*RankAt(1);
            S.Reach=8200.f;
            S.Duration=8.5f;
            S.Interval=1.16f*(1-.12f*RankAt(5));
            S.Stun=.16f;
            break;
    }
    S.Echo=School<4 && RankAt(6)>0;
    S.Execute=School<4 && RankAt(7)>0;
    S.Leech=RankAt(8)>0;
    S.Damage*=1.f+.044f*(Level-1);
    if(FluxMastery::Spell(Calling(),School))S.Damage*=1.f+.01f*FluxMastery::Affinity(ClassRank());
    S.Damage*=1.f+.06f*FMath::Sqrt(float(SpellMK(School)-1));
    S.Damage*=1.f+.05f*TomeGrade(School)+.045f*FMath::Log2(1.f+TomeRank(School));
    if (Spec==2) { S.Cost*=.85f; S.Cooldown*=.8f; }
    switch (Gear)
    {
        case 1: S.Damage*=1.18f; S.Cost*=1.10f; break;
        case 2: S.Damage*=.92f; S.Cost*=.78f; break;
        case 3: S.Cooldown*=.83f; S.Radius*=.92f; break;
        case 4: S.Damage*=1.12f; S.Radius*=1.15f; S.Shield+=.04f*MaxHP(); break;
    }
    // Launch builds trade reach where the orbit build trades radius.
    if(School==5&&S.Mode!=1)S.Reach*=Gear==3?.92f:Gear==4?1.15f:1.f;
    S.Focused=RitualSlot==School && RitualOwned(School);
    if(S.Focused)
    {
        switch(School)
        {
            case 0: S.Damage*=.85f; S.Radius*=1.30f; break;
            case 1: S.Damage*=1.20f; S.Radius*=.80f; break;
            case 2: S.Radius*=.70f; S.Interval/=1.20f; S.Duration=S.Interval*S.Count; break;
            case 3: S.Damage*=.80f; S.Radius*=1.35f; break;
            case 4: S.Pull*=1.75f; S.Duration=1.05f; S.Damage*=.86f; break;
            case 5: S.Interval*=.78f; S.Damage*=.88f; break;
            case 6: S.Reach=650.f; S.Radius*=1.30f; S.Damage*=.82f; break;
            case 7: S.Interval*=.63f; S.Damage*=.80f; break;
        }
    }
    FluxTalent::School(*this,School,S);
    S.Damage*=Attire.Current.Gain(FluxAttire::Spell);
    S.Cooldown/=Attire.Current.Gain(FluxAttire::Haste);
    S.Cost*=Attire.Current.Reduce(FluxAttire::Focus);
    return S;
}
