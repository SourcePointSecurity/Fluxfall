#include "Progress.h"
#include "TrainingMap.h"
#include "OutlandsLines.h"
#include "LootLens.h"
#include "GunLegacyRules.h"
#include "WaymarkRules.h"
#include "WardrobeRules.h"
#include "TalentDeck.h"
#include "FieldPrizes.h"
#include "PrizewindRules.h"
#include "CaravanRules.h"
#include "PetLaw.h"
#include "PetLaurel.h"
#include "PrecisionScore.h"
#include "ConfluenceRules.h"
#include "EstuaryBook.h"
#include "Playbill.h"
#include "PassageBook.h"
#include "RedoubtBank.h"
#include "Honors.h"
#include "ZenithRules.h"
#include "BeaconBook.h"
#include "Circuit.h"
#include "PatternLaw.h"
#include "Dossier.h"
#include "OperatorPaths.h"
#include "Campaign.h"
#include "CrewRules.h"
#include "InlayRules.h"
#include "Kismet/GameplayStatics.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "SkillUI.h"
#include "LootUI.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMasteryTest,"Flux.Mastery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxMasteryTest::RunTest(const FString& Parameters)
{
    UFluxSave* P=NewObject<UFluxSave>();
    P->Doctrines.Reset();
    P->Normalize();
    TestTrue(TEXT("Legacy rows default to empty"),P->Doctrines.Num()==15 && !P->Learn(30));
    TestEqual(TEXT("Doctrine navigation"),MoveSkill(30,-1,-1),44);
    TestEqual(TEXT("Calibration navigation"),MoveForge(9,-1,-1),17);
    for (int32 Row=0;Row<5;++Row)
    {
        P->Level=9+20*Row;
        TestFalse(TEXT("Row not yet open"),P->Learn(30+3*Row));
        ++P->Level;
        TestTrue(TEXT("Free swap is exclusive"),P->Learn(30+3*Row) && P->Learn(31+3*Row) &&
            P->Rank(30+3*Row)==0 && P->Points(30)==0);
    }
    TestTrue(TEXT("Independent refund"),P->Refund(31) && P->Rank(43)==1 && P->Points(30)==1);
    P->Learn(0);
    TestTrue(TEXT("Independent reset"),P->Respec(30) && P->Rank(0)==1 && P->Points(30)==5);
    P->GrantAlloy(190);
    TestFalse(TEXT("Frame locked before MK 2"),P->Forge(0,9));
    TestTrue(TEXT("Training grants MK 3"),P->Forge(0,17) && P->GunLevel(0)==3 && P->Alloy==130);
    const float Base=P->Damage(),Delay=P->IntervalFor(0);
    const int32 Mag=P->Magazine();
    TestTrue(TEXT("Heavy tradeoff"),P->Forge(0,9) && P->Damage()>Base && P->IntervalFor(0)>Delay);
    TestTrue(TEXT("Rapid tradeoff"),P->Forge(0,10) && P->Damage()<Base && P->IntervalFor(0)<Delay);
    TestTrue(TEXT("Drum capacity"),P->Forge(0,11) && P->Magazine()>Mag);
    TestTrue(TEXT("Return to standard"),P->Forge(0,11) && P->Magazine()==Mag && P->Alloy==85);
    const int32 Primary=P->SignaturePercent(0,false),Secondary=P->SignaturePercent(0,true);
    TestTrue(TEXT("Primary tuning"),P->Forge(0,12) && P->SignaturePercent(0,false)>Primary && P->SignaturePercent(0,true)<Secondary);
    TestTrue(TEXT("Secondary tuning"),P->Forge(0,13) && P->SignaturePercent(0,false)<Primary && P->SignaturePercent(0,true)>Secondary);
    TestTrue(TEXT("Link tuning"),P->Forge(0,14) && P->Alloy==0 && !P->Forge(0,17));
    TestTrue(TEXT("Link activation"),FMath::IsNearlyEqual(P->HitBonus(true,false,false,.8f,1,800,1),1.18f+.01f*(Primary+Secondary),.0001f));
    for (P->Spec=0;P->Spec<3;++P->Spec)
    {
        for (int32 Col=0;Col<3;++Col)
        {
            P->Respec(30);
            for (int32 Row=0;Row<4;++Row) TestTrue(TEXT("All choices reachable"),P->Learn(30+3*Row+Col));
            const auto S=P->Skills();
            TestTrue(TEXT("Positive multipliers"),S.Incoming>0 && S.Delay>0 && P->Damage()>0 && P->ReloadTime()>0);
            auto Sample=[&](){
                return P->HitBonus(true,true,true,P->Spec==1 && Col==1?.3f:P->Spec==0?.4f:.9f,
                    P->Spec==0?0.f:1.f,1200,Col==1?P->Magazine()-1:0);
            };
            const float Before=Sample();
            TestTrue(TEXT("Capstone bonus"),P->Learn(42+Col) && Sample()>Before);
        }
    }
    P->Spec=0;
    for(int32 Id=0;Id<P->GunCount();++Id) P->Owned.AddUnique(Id);
    P->Forge(1,15);P->Forge(47,15);P->Cycle(1);P->Cycle(1);
    TestEqual(TEXT("Pinned cycle"),P->Equipped,47);
    P->Forge(77,16);P->RollLoot(false);P->RollLoot(false);
    TestEqual(TEXT("Duplicate progress"),P->FocusProgress,2);
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(P,Bytes)) return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Memory profile restored"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("Persist mastery choices"),Copy->Doctrines==P->Doctrines && Copy->Roll(47).Favorite &&
        Copy->Roll(0).Frame==4 && Copy->Roll(0).Tuning==3 && Copy->FocusProgress==2);
    TestTrue(TEXT("Third duplicate recovered after reload"),Copy->RollLoot(true)==77 && Copy->FocusProgress==0);
    Copy->FocusGun=99;Copy->Normalize();
    TestEqual(TEXT("Newly valid catalog focus survives"),Copy->FocusGun,99);
    Copy->FocusGun=Copy->GunCount();Copy->Doctrines.Init(7,21);Copy->Normalize();
    TestTrue(TEXT("Repair corrupt choices"),Copy->FocusGun==-1 && Copy->Points(30)==5);
    auto& Broken=Copy->Rolls[0];
    Broken.Primary=Broken.Secondary=4;
    Broken.FirstValue=Broken.SecondValue=26;
    Broken.Quality=9;
    auto& Plain=Copy->Rolls[1];
    Plain.Primary=Plain.Secondary=Plain.FirstValue=Plain.SecondValue=0;
    const int SerialBefore=Copy->LootSerial;
    Copy->Normalize();
    Copy->Normalize();
    TestTrue(TEXT("Malformed spread fixed once, no free rolls or bonus values"),
             Broken.Primary==4 && Broken.Secondary==5 && Broken.FirstValue==26 && Broken.SecondValue==26 &&
             Copy->SpreadFor(0)>0 && Copy->LootSerial==SerialBefore && !Plain.Secondary);
    Broken.Primary=Broken.Secondary=7;
    Broken.SecondValue=0;
    Copy->Normalize();
    TestTrue(TEXT("Inactive second trait distinct before Rare"),Broken.Primary==7 && !Broken.Secondary && !Broken.SecondValue);
    return true;
}
#endif

namespace FluxProgress
{
    //                              model  dmg    sec   cone  reload mag hit lvl
    constexpr FFluxGun Catalog[] = {
        {TEXT("Kestrel AR"),          0,  24.f, .103f, .82f, 1.72f, 30, 1, 1},
        {TEXT("P9 Courier"),          1,  39.f, .180f, .48f, 1.12f, 15, 1, 1},
        {TEXT("Breach 12"),           2,  17.f, .580f, 5.0f, 2.14f,  8, 9, 1},
        {TEXT("AK-47"),               6,  30.f, .115f, 1.1f, 1.91f, 30, 1, 1},
        {TEXT("Viper PDW"),           4,  16.f, .061f, 1.6f, 1.43f, 40, 1, 2},
        {TEXT("Atlas LMG"),           3,  22.f, .089f, 1.4f, 3.55f, 90, 1, 2},
        {TEXT("Lynx DMR"),            5,  96.f, .395f, .17f, 2.05f, 12, 1, 3},
        {TEXT("Hailstorm AR"),        0,  20.f, .075f, 1.1f, 1.80f, 36, 1, 3},
        {TEXT("Hammer .50"),          1,  82.f, .315f, .52f, 1.29f,  9, 1, 4},
        {TEXT("Sirocco Auto"),        2,  11.f, .258f, 5.8f, 2.75f, 16, 7, 4},
        {TEXT("Rook 7.62"),           6,  38.f, .136f, .72f, 1.97f, 28, 1, 5},
        {TEXT("Anvil GPMG"),          3,  32.f, .116f, 1.2f, 4.05f,110, 1, 5},
        {TEXT("Osprey AR"),           0,  27.f, .094f, .51f, 1.62f, 32, 1, 6},
        {TEXT("Pulse 45"),            4,  22.f, .071f, 1.3f, 1.16f, 34, 1, 7},
        {TEXT("Long Night"),          5, 220.f, .760f, .06f, 2.45f,  7, 1, 8},
        {TEXT("Sable AK"),            6,  32.f, .104f, .83f, 1.88f, 42, 1, 9},
        {TEXT("Comet 10"),            2,  23.f, .680f, 3.7f, 2.40f, 10,10,10},
        {TEXT("Reactor LMG"),         3,  21.f, .068f, 1.7f, 4.55f,160, 1,11},
        {TEXT("Stratos AR"),          0,  26.f, .081f, .65f, 1.45f, 38, 1,12},
        {TEXT("Quasar 6.8"),          0,  41.f, .122f, .39f, 1.68f, 30, 1,15},
        {TEXT("Spur .44"),            7,  74.f, .265f, .36f, 1.44f,  6, 1, 2},
        {TEXT("Riptide"),            11,  17.f, .064f, 1.2f, 1.51f, 36, 1, 3},
        {TEXT("Flint 8"),             8,  16.f, .445f, 5.4f, 2.31f,  8, 8, 4},
        {TEXT("Pilgrim"),             9, 162.f, .564f, .10f, 2.06f,  6, 1, 5},
        {TEXT("Redshift"),           12,  33.f, .115f, .66f, 1.82f, 34, 1, 6},
        {TEXT("Bulldozer"),          10,  17.f, .063f, 2.1f, 4.61f,140, 1, 7},
        {TEXT("Fang 9"),              1,  35.f, .112f, .64f, 1.18f, 18, 1, 8},
        {TEXT("Gold Rush"),           7, 115.f, .351f, .25f, 1.56f,  6, 1, 9},
        {TEXT("Dredge"),              8,  12.f, .319f, 5.1f, 2.44f, 14, 9,10},
        {TEXT("Wintermute"),          5, 145.f, .433f, .14f, 1.96f, 10, 1,11},
        {TEXT("Vortex"),             11,  19.f, .056f, 1.5f, 1.33f, 50, 1,12},
        {TEXT("Corona"),             12,  24.f, .071f, .81f, 1.72f, 48, 1,13},
        {TEXT("Atlas Prime"),         3,  38.f, .114f, .94f, 3.60f, 96, 1,14},
        {TEXT("Supercell"),           9, 245.f, .656f, .07f, 2.16f,  8, 1,16},
        {TEXT("Rolling Thunder"),    10,  21.f, .060f, 1.7f, 4.90f,180, 1,18},
        {TEXT("Knell"),               7, 163.f, .414f, .21f, 1.46f,  7, 1,20},
        {TEXT("Gravitas"),            6,  48.f, .131f, .84f, 1.79f, 36, 1,22},
        {TEXT("Afterburn"),          11,  23.f, .061f, 1.1f, 1.52f, 44, 1,24},
        {TEXT("North Star"),         12,  37.f, .098f, .38f, 1.62f, 39, 1,27},
        {TEXT("Basilisk"),            8,  23.f, .562f, 3.8f, 2.57f, 12,10,30},
        {TEXT("Remnant"),             0,  36.f, .094f, .41f, 1.48f, 42, 1,34},
        {TEXT("Black Rain"),         10,  23.f, .059f, 1.4f, 4.66f,200, 1,38},
        {TEXT("Sky Needle"),          9, 292.f, .682f, .05f, 2.32f, 10, 1,42},
        {TEXT("Red Saint"),           7, 151.f, .343f, .19f, 1.34f,  8, 1,47},
        {TEXT("Wild Hunt"),           8,  16.f, .369f, 4.3f, 2.29f, 18,10,52},
        {TEXT("Antimatter"),         12,  50.f, .121f, .45f, 1.64f, 40, 1,58},
        {TEXT("Singularity"),         9, 376.f, .829f, .04f, 2.18f,  9, 1,65},
        {TEXT("Crown of Ash"),       10,  25.f, .056f, 1.2f, 4.21f,240, 1,75},
        {TEXT("Needlepoint"),        13, 142.f, .560f, .08f, 1.80f,  7, 1,  3},
        {TEXT("Quarry 12"),          14,  21.f, .720f, 4.8f, 1.84f,  6,10,  4},
        {TEXT("Razorfin"),           15,  17.f, .058f, 1.4f, 1.28f, 40, 1,  5},
        {TEXT("Dynamo"),             16,  55.f, .188f, 1.2f, 3.46f, 70, 1,  6},
        {TEXT("Daybreak"),           17,  29.f, .098f, .51f, 1.77f, 33, 1,  7},
        {TEXT("Blue Meridian"),      13, 213.f, .668f, .12f, 2.21f,  9, 1, 10},
        {TEXT("Bell Tower"),         14,  25.f, .620f, 3.9f, 2.07f,  8, 8, 12},
        {TEXT("Adder"),              15,  20.f, .060f, 1.2f, 1.33f, 44, 1, 14},
        {TEXT("Oxide"),              16,  48.f, .142f, 1.5f, 3.14f, 75, 1, 17},
        {TEXT("Polar Light"),        17,  34.f, .099f, .57f, 1.60f, 34, 1, 19},
        {TEXT("Lighthouse"),         13, 169.f, .451f, .13f, 1.97f, 12, 1, 21},
        {TEXT("Brass Knuckle"),      14,  19.f, .461f, 5.1f, 2.26f,  9,10, 23},
        {TEXT("Rattler"),            15,  26.f, .070f, .97f, 1.19f, 48, 1, 26},
        {TEXT("Tectonic"),           16,  68.f, .186f, 1.3f, 3.59f, 72, 1, 29},
        {TEXT("Mirage"),             17,  31.f, .083f, .46f, 1.44f, 42, 1, 32},
        {TEXT("Albatross"),          13, 311.f, .754f, .05f, 2.10f,  6, 1, 36},
        {TEXT("Heavy Weather"),      14,  30.f, .719f, 3.1f, 2.20f, 10,10, 41},
        {TEXT("Flicker"),            15,  24.f, .060f, 1.1f, 1.16f, 51, 1, 45},
        {TEXT("Ironclad"),           16,  51.f, .126f, .83f, 3.11f, 90, 1, 50},
        {TEXT("Halo Glass"),         17,  45.f, .110f, .39f, 1.63f, 40, 1, 56},
        {TEXT("Cloud Pierce"),       13, 261.f, .595f, .09f, 1.80f, 11, 1, 62},
        {TEXT("Pressure Drop"),      14,  29.f, .524f, 4.2f, 2.10f, 12, 8, 68},
        {TEXT("Firefly"),            15,  27.f, .062f, .89f, 1.20f, 58, 1, 73},
        {TEXT("Monolith"),           16,  84.f, .190f, 1.2f, 3.13f, 85, 1, 78},
        {TEXT("Chromatic"),          17,  40.f, .091f, .48f, 1.44f, 48, 1, 83},
        {TEXT("Parallax"),           13, 358.f, .758f, .04f, 1.97f,  9, 1, 88},
        {TEXT("Jackhammer"),         14,  34.f, .726f, 3.5f, 2.11f, 12,10, 93},
        {TEXT("Silvertip"),          15,  28.f, .062f, .80f, 1.12f, 56, 1, 98},
        {TEXT("Black Foundry"),      16,  74.f, .162f, .82f, 3.02f,104, 1,103},
        {TEXT("First Dawn"),         17,  54.f, .117f, .32f, 1.37f, 43, 1,109},
        {TEXT("Sun Needle"),         13, 414.f, .825f, .03f, 1.72f, 10, 1,115},
        {TEXT("Final Orbit"),        17,  44.f, .093f, .29f, 1.42f, 51, 1,120},
        {TEXT("Vortex AR"),           18, 30.f, 0.091f, 0.72f, 1.69f, 36, 1,4},
        {TEXT("Breaker"),             19, 22.f, 0.560f, 4.90f, 2.31f, 8, 9,7},
        {TEXT("Needle"),              20, 213.f, 0.580f, 0.11f, 2.14f, 9, 1,10},
        {TEXT("Cyclone"),             21, 23.f, 0.065f, 1.43f, 3.41f, 110, 1,13},
        {TEXT("Bonfire"),             18, 26.f, 0.074f, 0.80f, 1.51f, 46, 1,17},
        {TEXT("Grizzly"),             19, 31.f, 0.788f, 4.20f, 2.06f, 6, 10,22},
        {TEXT("Ice Pick"),            20, 330.f, 0.836f, 0.07f, 1.99f, 7, 1,27},
        {TEXT("Turbine"),             21, 20.f, 0.051f, 1.76f, 3.81f, 126, 1,33},
        {TEXT("Rook P12"),            1, 74.f, 0.182f, 0.70f, 1.05f, 21, 1,40},
        {TEXT("Mako"),                15, 24.f, 0.059f, 1.09f, 1.16f, 48, 1,47},
        {TEXT("Dark Ribbon"),         9, 214.f, 0.482f, 0.12f, 1.87f, 14, 1,54},
        {TEXT("Copperhead"),          6, 45.f, 0.103f, 0.65f, 1.60f, 39, 1,61},
        {TEXT("Black Violet"),        18, 37.f, 0.084f, 0.39f, 1.64f, 46, 1,69},
        {TEXT("Furnace"),             19, 29.f, 0.616f, 3.90f, 2.18f, 11, 10,77},
        {TEXT("Sea Lance"),           20, 258.f, 0.551f, 0.06f, 1.84f, 12, 1,85},
        {TEXT("Jet Engine"),          21, 27.f, 0.059f, 1.06f, 3.27f, 128, 1,93},
        {TEXT("Switchblade"),         11, 31.f, 0.063f, 0.74f, 1.28f, 52, 1,101},
        {TEXT("Javelin"),             13, 291.f, 0.588f, 0.08f, 1.86f, 13, 1,109},
        {TEXT("Comet Tail"),          8, 38.f, 0.586f, 3.20f, 2.03f, 12, 8,117},
        {TEXT("Resonance"),           17, 56.f, 0.112f, 0.31f, 1.54f, 45, 1,125},
        {TEXT("Tidecaller"),          18, 46.f, 0.090f, 0.41f, 1.61f, 54, 1,132},
        {TEXT("Pile Driver"),         19, 42.f, 0.720f, 3.01f, 2.07f, 11, 9,139},
        {TEXT("Annihilator"),         20, 411.f, 0.770f, 0.04f, 1.95f, 11, 1,146},
        {TEXT("Dust Storm"),          21, 32.f, 0.061f, 1.04f, 3.10f, 130, 1,153},
        {TEXT("Maxwell"),             7, 169.f, 0.314f, 0.39f, 1.08f, 11, 1,160},
        {TEXT("Dust Devil"),          4, 29.f, 0.054f, 0.96f, 1.24f, 53, 1,167},
        {TEXT("Firestorm AR"),        0, 54.f, 0.099f, 0.35f, 1.40f, 46, 1,174},
        {TEXT("Planetfall"),          16, 111.f, 0.199f, 0.84f, 3.17f, 96, 1,181},
        {TEXT("Spectral Ray"),        18, 41.f, 0.074f, 0.38f, 1.36f, 52, 1,187},
        {TEXT("Haymaker"),            19, 38.f, 0.526f, 2.93f, 2.09f, 14, 8,193},
        {TEXT("Solar Wind"),          20, 348.f, 0.604f, 0.03f, 1.77f, 14, 1,199},
        {TEXT("Sky Grinder"),         21, 36.f, 0.063f, 0.90f, 2.94f, 143, 1,205},
        {TEXT("Morningstar"),         12, 64.f, 0.110f, 0.39f, 1.51f, 48, 1,211},
        {TEXT("Marauder"),            3, 50.f, 0.086f, 0.72f, 2.88f, 109, 1,217},
        {TEXT("Frost Fang"),          15, 35.f, 0.059f, 0.81f, 1.13f, 54, 1,223},
        {TEXT("Afterburner"),         6, 70.f, 0.116f, 0.51f, 1.49f, 45, 1,229},
        {TEXT("Velvet Storm"),        18, 53.f, 0.087f, 0.35f, 1.29f, 57, 1,235},
        {TEXT("Earthquake"),          19, 45.f, 0.726f, 3.21f, 1.95f, 12, 10,241},
        {TEXT("Polar Crown"),         20, 474.f, 0.766f, 0.03f, 1.69f, 12, 1,247},
        {TEXT("Overdrive"),           21, 34.f, 0.055f, 0.85f, 3.06f, 148, 1,253},
        {TEXT("Outrider"),            5, 372.f, 0.589f, 0.04f, 1.56f, 14, 1,259},
        {TEXT("City Lights"),         2, 44.f, 0.618f, 3.61f, 1.82f, 13, 9,265},
        {TEXT("Tribunal"),            7, 213.f, 0.333f, 0.35f, 1.07f, 14, 1,271},
        {TEXT("Eternal Night"),       17, 60.f, 0.092f, 0.32f, 1.34f, 58, 1,277},
        {TEXT("Aurora Prime"),        18, 49.f, 0.075f, 0.31f, 1.35f, 58, 1,283},
        {TEXT("Tempest 12"),          19, 46.f, 0.642f, 2.75f, 1.84f, 14, 9,289},
        {TEXT("Zenith Rail"),         20, 532.f, 0.806f, 0.02f, 1.62f, 11, 1,295},
        {TEXT("Terminus"),            21, 38.f, 0.058f, 0.76f, 2.77f, 160, 1,300},
        // Breakline keeps every existing ID and introduces six tiers of each family.
        {TEXT("Relay B3"),            22, 29.f, 0.099f, 0.46f, 1.65f, 30, 1,2},
        {TEXT("Silo Six"),            23, 115.f, 0.345f, 0.84f, 2.13f, 6, 1,4},
        {TEXT("Blue Arc"),            24, 13.f, 0.059f, 0.34f, 1.80f, 62, 1,6},
        {TEXT("Trawl Hook"),          25, 89.f, 0.287f, 0.22f, 1.49f, 12, 1,8},
        {TEXT("Axiom 39"),            22, 26.f, 0.082f, 0.65f, 1.39f, 39, 1,13},
        {TEXT("Salt Mine"),           23, 148.f, 0.410f, 0.52f, 1.96f, 5, 1,18},
        {TEXT("Signal Glass"),        24, 17.f, 0.074f, 0.15f, 1.39f, 45, 1,23},
        {TEXT("Ice Anchor"),          25, 105.f, 0.305f, 0.16f, 1.62f, 15, 1,28},
        {TEXT("Gambit BX"),           22, 42.f, 0.112f, 0.31f, 1.28f, 27, 1,36},
        {TEXT("Gatecrash"),           23, 113.f, 0.238f, 1.28f, 2.01f, 10, 1,46},
        {TEXT("Copper Sun"),          24, 17.f, 0.057f, 0.38f, 2.23f, 86, 1,56},
        {TEXT("Rope Dart"),           25, 103.f, 0.242f, 0.37f, 1.23f, 13, 1,66},
        {TEXT("High Step"),           22, 40.f, 0.083f, 0.57f, 1.52f, 45, 1,77},
        {TEXT("Iron Quay"),           23, 208.f, 0.329f, 0.58f, 1.65f, 7, 1,90},
        {TEXT("Star Thread"),         24, 26.f, 0.076f, 0.09f, 1.49f, 55, 1,105},
        {TEXT("Cold Tow"),            25, 147.f, 0.282f, 0.21f, 1.42f, 16, 1,120},
        {TEXT("Cadence IX"),          22, 59.f, 0.101f, 0.27f, 1.26f, 33, 1,135},
        {TEXT("Redoubt"),             23, 206.f, 0.272f, 0.92f, 1.86f, 11, 1,155},
        {TEXT("Solar Loom"),          24, 21.f, 0.051f, 0.31f, 1.75f, 91, 1,175},
        {TEXT("Dreadwake"),           25, 188.f, 0.319f, 0.11f, 1.47f, 18, 1,195},
        {TEXT("Polyrhythm"),          22, 50.f, 0.075f, 0.41f, 1.28f, 51, 1,220},
        {TEXT("Furnace Key"),         23, 287.f, 0.334f, 0.41f, 1.46f, 8, 1,245},
        {TEXT("Horizon Wire"),        24, 30.f, 0.064f, 0.12f, 1.32f, 70, 1,270},
        {TEXT("Black Tide"),          25, 175.f, 0.247f, 0.17f, 1.32f, 21, 1,298},
        // Vector (152..183). Preserve all earlier item and mastery IDs.
        {TEXT("Ash Finch"), 26, 121.f, 0.440f, 0.18f, 1.36f, 7, 1, 3},
        {TEXT("Bastion R5"), 27, 85.f, 0.290f, 2.20f, 1.80f, 12, 1, 5},
        {TEXT("Keel Spark"), 28, 86.f, 0.360f, 0.51f, 1.57f, 9, 1, 7},
        {TEXT("Skipjack"), 29, 55.f, 0.200f, 0.69f, 1.41f, 15, 1, 9},
        {TEXT("Pin Feathers"), 26, 139.f, 0.470f, 0.12f, 1.24f, 8, 1, 15},
        {TEXT("Portcullis"), 27, 103.f, 0.330f, 1.91f, 2.07f, 15, 1, 19},
        {TEXT("Lumen Rod"), 28, 115.f, 0.430f, 0.34f, 1.48f, 8, 1, 24},
        {TEXT("Orbit Nine"), 29, 78.f, 0.260f, 0.32f, 1.61f, 14, 1, 29},
        {TEXT("Silk Road"), 26, 156.f, 0.490f, 0.09f, 1.31f, 10, 1, 37},
        {TEXT("Brickhouse"), 27, 89.f, 0.240f, 2.68f, 1.74f, 18, 1, 43},
        {TEXT("Flywheel"), 28, 101.f, 0.320f, 0.65f, 1.57f, 12, 1, 51},
        {TEXT("Topspin"), 29, 68.f, 0.190f, 0.84f, 1.49f, 20, 1, 61},
        {TEXT("White Crane"), 26, 153.f, 0.410f, 0.11f, 1.20f, 12, 1, 72},
        {TEXT("Flood Wall"), 27, 151.f, 0.380f, 1.45f, 2.10f, 15, 1, 86},
        {TEXT("High Voltage"), 28, 172.f, 0.480f, 0.21f, 1.52f, 10, 1, 98},
        {TEXT("Corkscrew"), 29, 115.f, 0.290f, 0.44f, 1.46f, 16, 1, 111},
        {TEXT("Nine Tails"), 26, 207.f, 0.520f, 0.06f, 1.40f, 9, 1, 124},
        {TEXT("North Gate"), 27, 127.f, 0.280f, 1.80f, 1.88f, 20, 1, 139},
        {TEXT("Seebeck"), 28, 150.f, 0.370f, 0.40f, 1.22f, 12, 1, 157},
        {TEXT("Carom King"), 29, 102.f, 0.220f, 0.37f, 1.38f, 22, 1, 173},
        {TEXT("Slipstream XV"), 26, 176.f, 0.370f, 0.15f, 1.18f, 12, 1, 194},
        {TEXT("Cornerstone"), 27, 156.f, 0.300f, 1.55f, 1.94f, 22, 1, 209},
        {TEXT("Bright Anvil"), 28, 212.f, 0.460f, 0.26f, 1.34f, 11, 1, 224},
        {TEXT("Night Rally"), 29, 106.f, 0.180f, 0.71f, 1.62f, 21, 1, 239},
        {TEXT("String Theory"), 26, 272.f, 0.540f, 0.05f, 1.31f, 10, 1, 257},
        {TEXT("Red Keep"), 27, 136.f, 0.220f, 2.08f, 1.67f, 24, 1, 271},
        {TEXT("Loadstone"), 28, 169.f, 0.310f, 0.58f, 1.28f, 15, 1, 284},
        {TEXT("Double Dutch"), 29, 158.f, 0.280f, 0.25f, 1.33f, 26, 1, 299},
        {TEXT("Starling Fall"), 26, 266.f, 0.450f, 0.08f, 1.14f, 14, 1, 320},
        {TEXT("Last Parapet"), 27, 196.f, 0.310f, 1.39f, 1.82f, 26, 1, 345},
        {TEXT("Silent Dynamo"), 28, 261.f, 0.490f, 0.16f, 1.39f, 12, 1, 375},
        {TEXT("Event Horizon"), 29, 139.f, 0.210f, 0.34f, 1.29f, 27, 1, 410},
        // Kiln: five consecutive eight-item families. Never reorder these IDs.
        {TEXT("Meter .45"), 30, 85.f, 0.405f, 0.34f, 1.28f, 8, 1, 2},
        {TEXT("Goldfinch"), 30, 85.f, 0.365f, 0.48f, 1.17f, 10, 1, 14},
        {TEXT("Pendulum"), 30, 140.f, 0.470f, 0.26f, 1.31f, 7, 1, 38},
        {TEXT("Grand Staff"), 30, 121.f, 0.390f, 0.35f, 1.42f, 14, 1, 81},
        {TEXT("Timekeeper"), 30, 188.f, 0.498f, 0.17f, 1.23f, 9, 1, 149},
        {TEXT("Blue Tallis"), 30, 161.f, 0.373f, 0.41f, 1.12f, 12, 1, 243},
        {TEXT("Dead Letter"), 30, 278.f, 0.532f, 0.10f, 1.28f, 7, 1, 348},
        {TEXT("Vesper .50"), 30, 240.f, 0.444f, 0.18f, 1.12f, 10, 1, 452},
        {TEXT("Firegrate"), 31, 24.f, 0.108f, 1.22f, 2.85f, 65, 1, 4},
        {TEXT("Dust Mill"), 31, 31.f, 0.125f, 0.91f, 2.64f, 72, 1, 22},
        {TEXT("Forgehand"), 31, 32.f, 0.096f, 1.35f, 2.38f, 58, 1, 50},
        {TEXT("Fallow Field"), 31, 40.f, 0.116f, 0.86f, 2.60f, 84, 1, 94},
        {TEXT("Firebrick"), 31, 44.f, 0.102f, 1.08f, 2.79f, 94, 1, 168},
        {TEXT("Red Chimney"), 31, 59.f, 0.115f, 0.68f, 2.64f, 83, 1, 267},
        {TEXT("Cloud Boiler"), 31, 56.f, 0.099f, 0.95f, 2.50f, 104, 1, 374},
        {TEXT("Caldera M9"), 31, 77.f, 0.127f, 0.56f, 2.36f, 90, 1, 485},
        {TEXT("Tin Snips"), 32, 14.f, 0.417f, 3.95f, 1.65f, 9, 8, 6},
        {TEXT("Hacksaw"), 32, 10.f, 0.329f, 4.72f, 1.87f, 12, 10, 26},
        {TEXT("Dovetail"), 32, 18.f, 0.527f, 3.44f, 1.75f, 6, 12, 59},
        {TEXT("Split Rock"), 32, 18.f, 0.416f, 4.30f, 1.59f, 10, 10, 108},
        {TEXT("Limestone"), 32, 22.f, 0.324f, 4.06f, 1.86f, 14, 8, 184},
        {TEXT("Gallows Gate"), 32, 29.f, 0.548f, 3.32f, 1.73f, 8, 12, 286},
        {TEXT("Iron Shears"), 32, 26.f, 0.367f, 3.77f, 1.67f, 13, 10, 398},
        {TEXT("Two Winters"), 32, 30.f, 0.479f, 3.61f, 1.57f, 9, 12, 520},
        {TEXT("Rowan C3"), 33, 31.f, 0.125f, 0.63f, 1.58f, 27, 1, 8},
        {TEXT("Tuning Fork"), 33, 33.f, 0.114f, 0.83f, 1.64f, 36, 1, 30},
        {TEXT("Ridge Runner"), 33, 54.f, 0.144f, 0.42f, 1.42f, 21, 1, 64},
        {TEXT("Long Division"), 33, 56.f, 0.128f, 0.54f, 1.49f, 30, 1, 119},
        {TEXT("Brass Rose"), 33, 57.f, 0.117f, 0.67f, 1.35f, 39, 1, 196},
        {TEXT("Ice Harbor"), 33, 93.f, 0.149f, 0.25f, 1.46f, 24, 1, 308},
        {TEXT("Triangulum"), 33, 71.f, 0.108f, 0.65f, 1.52f, 42, 1, 432},
        {TEXT("Meridian 3"), 33, 93.f, 0.136f, 0.29f, 1.23f, 33, 1, 558},
        {TEXT("Coal Tar"), 34, 127.f, 0.559f, 0.70f, 1.74f, 6, 1, 10},
        {TEXT("Palm Resin"), 34, 129.f, 0.474f, 0.96f, 2.09f, 9, 1, 34},
        {TEXT("Wax Seal"), 34, 228.f, 0.668f, 0.41f, 1.79f, 5, 1, 73},
        {TEXT("Nettle Mine"), 34, 204.f, 0.531f, 0.74f, 1.84f, 8, 1, 131},
        {TEXT("Cinderblock"), 34, 320.f, 0.715f, 0.36f, 1.70f, 6, 1, 213},
        {TEXT("Night Sap"), 34, 238.f, 0.486f, 0.62f, 1.74f, 12, 1, 327},
        {TEXT("Gold Lacquer"), 34, 341.f, 0.636f, 0.31f, 1.47f, 8, 1, 446},
        {TEXT("End of Summer"), 34, 330.f, 0.587f, 0.39f, 1.54f, 10, 1, 600},
        // Glassworks. Four append-only families, twelve variants each.
        {TEXT("Side by Side"), 35, 35.f, 0.152f, 1.75f, 1.56f, 20, 1, 2},
        {TEXT("Pocket Watch"), 35, 51.f, 0.172f, 0.75f, 1.38f, 16, 1, 13},
        {TEXT("Teal Jack"), 35, 41.f, 0.119f, 2.10f, 1.65f, 30, 1, 33},
        {TEXT("West Twins"), 35, 81.f, 0.185f, 0.62f, 1.47f, 14, 1, 67},
        {TEXT("Blue Pyrite"), 35, 60.f, 0.141f, 1.31f, 1.37f, 26, 1, 111},
        {TEXT("Cut and Run"), 35, 59.f, 0.126f, 1.77f, 1.61f, 34, 1, 168},
        {TEXT("Pair of Crows"), 35, 79.f, 0.164f, 0.87f, 1.08f, 22, 1, 233},
        {TEXT("Stave Nine"), 35, 71.f, 0.134f, 1.25f, 1.32f, 30, 1, 305},
        {TEXT("Bay Windows"), 35, 108.f, 0.182f, 0.59f, 1.28f, 18, 1, 383},
        {TEXT("Coin Toss"), 35, 72.f, 0.122f, 1.74f, 1.24f, 32, 1, 474},
        {TEXT("Red and Black"), 35, 95.f, 0.153f, 1.08f, 1.35f, 26, 1, 569},
        {TEXT("Last Waltz"), 35, 74.f, 0.117f, 1.52f, 1.28f, 36, 1, 674},
        {TEXT("Roundhouse"), 36, 209.f, 1.045f, 0.38f, 1.94f, 5, 1, 5},
        {TEXT("Blue Granite"), 36, 331.f, 1.230f, 0.26f, 2.16f, 4, 1, 18},
        {TEXT("Sundial Gun"), 36, 268.f, 0.964f, 0.27f, 1.86f, 7, 1, 43},
        {TEXT("Jackstone"), 36, 276.f, 0.882f, 0.63f, 1.74f, 8, 1, 79},
        {TEXT("Quarry Giant"), 36, 504.f, 1.297f, 0.18f, 2.04f, 4, 1, 127},
        {TEXT("Door Knocker"), 36, 480.f, 1.192f, 0.37f, 1.86f, 5, 1, 186},
        {TEXT("Copper Arch"), 36, 480.f, 1.078f, 0.48f, 1.61f, 6, 1, 249},
        {TEXT("Drift Quarry"), 36, 395.f, 0.910f, 0.57f, 1.67f, 8, 1, 324},
        {TEXT("Fallen Spire"), 36, 669.f, 1.316f, 0.16f, 1.89f, 4, 1, 407},
        {TEXT("Mill Race"), 36, 496.f, 1.027f, 0.41f, 1.69f, 7, 1, 497},
        {TEXT("Town Crier"), 36, 627.f, 1.204f, 0.17f, 1.70f, 5, 1, 592},
        {TEXT("Fault Hammer"), 36, 464.f, 0.940f, 0.33f, 1.43f, 9, 1, 702},
        {TEXT("Glass Thorns"), 37, 68.f, 0.369f, 1.70f, 1.52f, 12, 1, 8},
        {TEXT("Keen Frost"), 37, 104.f, 0.458f, 0.77f, 1.64f, 9, 1, 25},
        {TEXT("Street Fan"), 37, 82.f, 0.338f, 2.20f, 1.70f, 18, 1, 52},
        {TEXT("Silver Teeth"), 37, 115.f, 0.421f, 1.10f, 1.42f, 12, 1, 92},
        {TEXT("Snow Petal"), 37, 116.f, 0.392f, 1.40f, 1.56f, 15, 1, 143},
        {TEXT("Clear Cut"), 37, 157.f, 0.497f, 0.51f, 1.28f, 9, 1, 202},
        {TEXT("Velvet Briars"), 37, 116.f, 0.356f, 1.80f, 1.41f, 18, 1, 270},
        {TEXT("Window Frost"), 37, 158.f, 0.450f, 0.72f, 1.32f, 12, 1, 346},
        {TEXT("Fine China"), 37, 147.f, 0.397f, 1.40f, 1.48f, 15, 1, 429},
        {TEXT("Mosaic"), 37, 129.f, 0.343f, 1.60f, 1.60f, 21, 1, 521},
        {TEXT("Razor Pines"), 37, 183.f, 0.472f, 0.63f, 1.36f, 12, 1, 620},
        {TEXT("Paper Moon"), 37, 148.f, 0.373f, 1.25f, 1.28f, 18, 1, 710},
        {TEXT("Torchlight"), 38, 53.f, 0.228f, 0.61f, 1.32f, 16, 1, 11},
        {TEXT("Day Lantern"), 38, 53.f, 0.195f, 0.94f, 1.46f, 24, 1, 29},
        {TEXT("Sea Crown"), 38, 102.f, 0.295f, 0.54f, 1.43f, 12, 1, 61},
        {TEXT("Red Oracle"), 38, 76.f, 0.204f, 0.60f, 1.37f, 20, 1, 103},
        {TEXT("Lilac Fire"), 38, 101.f, 0.249f, 0.41f, 1.20f, 16, 1, 155},
        {TEXT("Guiding Bell"), 38, 83.f, 0.188f, 0.88f, 1.57f, 28, 1, 218},
        {TEXT("Milk Glass"), 38, 157.f, 0.318f, 0.33f, 1.26f, 12, 1, 288},
        {TEXT("Evening Star"), 38, 135.f, 0.275f, 0.39f, 1.08f, 16, 1, 368},
        {TEXT("Mist Scepter"), 38, 108.f, 0.215f, 0.68f, 1.12f, 24, 1, 452},
        {TEXT("Frost Ring"), 38, 177.f, 0.311f, 0.23f, 1.19f, 12, 1, 546},
        {TEXT("North Vessel"), 38, 107.f, 0.191f, 0.72f, 1.45f, 32, 1, 646},
        {TEXT("Midnight Sun"), 38, 138.f, 0.245f, 0.45f, 1.08f, 24, 1, 720},
        {TEXT("Sundog"), 39, 32.f, 0.122f, 0.41f, 1.25f, 28, 1, 4},
        {TEXT("Salt Mirror"), 39, 42.f, 0.140f, 0.58f, 1.54f, 24, 1, 22},
        {TEXT("Warm Front"), 39, 33.f, 0.101f, 0.76f, 1.38f, 40, 1, 40},
        {TEXT("Sunbit"), 39, 48.f, 0.131f, 0.41f, 1.67f, 36, 1, 64},
        {TEXT("Marigold"), 39, 44.f, 0.114f, 0.58f, 1.50f, 32, 1, 96},
        {TEXT("Burnt Quartz"), 39, 39.f, 0.099f, 0.76f, 1.33f, 44, 1, 136},
        {TEXT("Crow Glass"), 39, 73.f, 0.149f, 0.41f, 1.63f, 20, 1, 184},
        {TEXT("Arc Lamp"), 39, 58.f, 0.103f, 0.58f, 1.46f, 24, 1, 234},
        {TEXT("Chrome Iris"), 39, 58.f, 0.125f, 0.76f, 1.29f, 48, 1, 289},
        {TEXT("Red Shift"), 39, 71.f, 0.136f, 0.41f, 1.59f, 32, 1, 344},
        {TEXT("Summer Ice"), 39, 62.f, 0.113f, 0.58f, 1.42f, 40, 1, 412},
        {TEXT("Halation"), 39, 87.f, 0.153f, 0.76f, 1.25f, 24, 1, 486},
        {TEXT("Zenith Run"), 39, 82.f, 0.119f, 0.41f, 1.54f, 28, 1, 572},
        {TEXT("Phantom Sun"), 39, 64.f, 0.101f, 0.58f, 1.38f, 52, 1, 668},
        {TEXT("Snowblind"), 39, 95.f, 0.142f, 0.76f, 1.67f, 32, 1, 774},
        {TEXT("Perihelion"), 39, 87.f, 0.124f, 0.41f, 1.50f, 36, 1, 888},
        {TEXT("Chasm"), 40, 16.f, 0.550f, 2.12f, 0.57f, 2, 8, 8},
        {TEXT("Sleetlock"), 40, 18.f, 0.465f, 2.91f, 0.86f, 2, 8, 26},
        {TEXT("Two Below"), 40, 23.f, 0.624f, 3.70f, 0.69f, 2, 8, 44},
        {TEXT("Ice Axe"), 40, 21.f, 0.540f, 2.12f, 0.53f, 2, 8, 68},
        {TEXT("Twin Rifts"), 40, 24.f, 0.480f, 2.91f, 0.82f, 2, 8, 100},
        {TEXT("Crag Splitter"), 40, 28.f, 0.598f, 3.70f, 0.65f, 2, 8, 140},
        {TEXT("Dry Snow"), 40, 31.f, 0.533f, 2.12f, 0.95f, 2, 8, 188},
        {TEXT("Hollow Berg"), 40, 30.f, 0.472f, 2.91f, 0.78f, 2, 8, 238},
        {TEXT("Polar Night"), 40, 34.f, 0.586f, 3.70f, 0.61f, 2, 8, 293},
        {TEXT("Blue Basin"), 40, 40.f, 0.610f, 2.12f, 0.90f, 2, 8, 348},
        {TEXT("Serrated Ice"), 40, 36.f, 0.514f, 2.91f, 0.74f, 2, 8, 416},
        {TEXT("Breakwater"), 40, 36.f, 0.571f, 3.70f, 0.57f, 2, 8, 490},
        {TEXT("Deep Freeze"), 40, 42.f, 0.489f, 2.12f, 0.86f, 2, 8, 576},
        {TEXT("Crevasse"), 40, 48.f, 0.625f, 2.91f, 0.69f, 2, 8, 672},
        {TEXT("Cold Divide"), 40, 37.f, 0.500f, 3.70f, 0.53f, 2, 8, 778},
        {TEXT("Last Glacier"), 40, 50.f, 0.558f, 2.12f, 0.82f, 2, 8, 892},
        {TEXT("Bellvine"), 41, 121.f, 0.620f, 0.27f, 1.45f, 8, 1, 12},
        {TEXT("Green Hush"), 41, 117.f, 0.543f, 0.36f, 1.75f, 10, 1, 30},
        {TEXT("Red Clover"), 41, 180.f, 0.687f, 0.45f, 1.58f, 6, 1, 48},
        {TEXT("Hedgerow"), 41, 167.f, 0.615f, 0.27f, 1.41f, 8, 1, 72},
        {TEXT("Hawthorn"), 41, 225.f, 0.708f, 0.36f, 1.71f, 5, 1, 104},
        {TEXT("Graft Knife"), 41, 162.f, 0.550f, 0.45f, 1.54f, 12, 1, 144},
        {TEXT("Spring Rain"), 41, 199.f, 0.632f, 0.27f, 1.37f, 8, 1, 192},
        {TEXT("Thistle Down"), 41, 172.f, 0.497f, 0.36f, 1.66f, 14, 1, 242},
        {TEXT("Hemlock Bud"), 41, 262.f, 0.652f, 0.45f, 1.50f, 7, 1, 297},
        {TEXT("Nettle Sting"), 41, 236.f, 0.610f, 0.27f, 1.79f, 10, 1, 352},
        {TEXT("Sweet Briar"), 41, 210.f, 0.509f, 0.36f, 1.62f, 12, 1, 420},
        {TEXT("Rowan Rod"), 41, 320.f, 0.719f, 0.45f, 1.45f, 6, 1, 494},
        {TEXT("Iron Root"), 41, 287.f, 0.586f, 0.27f, 1.75f, 9, 1, 580},
        {TEXT("Heartwood"), 41, 323.f, 0.624f, 0.36f, 1.58f, 8, 1, 676},
        {TEXT("Jade Spire"), 41, 355.f, 0.690f, 0.45f, 1.41f, 6, 1, 782},
        {TEXT("First Forest"), 41, 294.f, 0.541f, 0.27f, 1.71f, 10, 1, 896},
        {TEXT("Krait"), 42, 28.f, 0.112f, 0.65f, 1.85f, 60, 1, 16},
        {TEXT("Cloud Kite"), 42, 27.f, 0.103f, 0.84f, 2.14f, 84, 1, 34},
        {TEXT("Copper Tail"), 42, 39.f, 0.120f, 0.45f, 1.97f, 48, 1, 52},
        {TEXT("Rainmaker"), 42, 38.f, 0.116f, 0.65f, 1.80f, 72, 1, 76},
        {TEXT("Storm Ribbon"), 42, 45.f, 0.125f, 0.84f, 2.10f, 54, 1, 108},
        {TEXT("Wire Snake"), 42, 36.f, 0.097f, 0.45f, 1.93f, 90, 1, 148},
        {TEXT("Black Coil"), 42, 55.f, 0.130f, 0.65f, 1.76f, 42, 1, 196},
        {TEXT("Storm Reel"), 42, 49.f, 0.110f, 0.84f, 2.06f, 78, 1, 246},
        {TEXT("Plasma Drum"), 42, 44.f, 0.095f, 0.45f, 1.89f, 108, 1, 301},
        {TEXT("Flash Flood"), 42, 54.f, 0.114f, 0.65f, 1.72f, 66, 1, 356},
        {TEXT("Forked Sky"), 42, 71.f, 0.128f, 0.84f, 2.01f, 48, 1, 424},
        {TEXT("Copper Fang"), 42, 51.f, 0.099f, 0.45f, 1.85f, 96, 1, 498},
        {TEXT("Thunder Road"), 42, 73.f, 0.115f, 0.65f, 2.14f, 54, 1, 584},
        {TEXT("Ball Lightning"), 42, 66.f, 0.106f, 0.84f, 1.97f, 78, 1, 680},
        {TEXT("Monsoon"), 42, 73.f, 0.119f, 0.45f, 1.80f, 60, 1, 786},
        {TEXT("Sky Cathedral"), 42, 72.f, 0.107f, 0.65f, 2.10f, 72, 1, 900},
        // Brassline. Stable IDs 336 through 399.
        {TEXT("Bobbin"), 43, 49.f, 0.207f, 0.34f, 1.31f, 18, 1, 2},
        {TEXT("Lace Cutter"), 43, 51.f, 0.188f, 0.45f, 1.60f, 20, 1, 15},
        {TEXT("Gold Thread"), 43, 73.f, 0.230f, 0.56f, 1.44f, 14, 1, 29},
        {TEXT("Knotsman"), 43, 72.f, 0.197f, 0.34f, 1.73f, 18, 1, 50},
        {TEXT("Threadbare"), 43, 62.f, 0.176f, 0.45f, 1.56f, 22, 1, 77},
        {TEXT("Silver Twill"), 43, 83.f, 0.214f, 0.56f, 1.39f, 16, 1, 112},
        {TEXT("Pull Cord"), 43, 99.f, 0.224f, 0.34f, 1.69f, 14, 1, 159},
        {TEXT("Herringbone"), 43, 92.f, 0.198f, 0.45f, 1.52f, 18, 1, 216},
        {TEXT("Jacquard"), 43, 90.f, 0.189f, 0.56f, 1.35f, 20, 1, 282},
        {TEXT("Silent Mill"), 43, 123.f, 0.237f, 0.34f, 1.65f, 14, 1, 352},
        {TEXT("Red Spindle"), 43, 115.f, 0.211f, 0.45f, 1.48f, 16, 1, 441},
        {TEXT("Broken Weft"), 43, 111.f, 0.221f, 0.56f, 1.31f, 20, 1, 532},
        {TEXT("Crossweave"), 43, 110.f, 0.184f, 0.34f, 1.60f, 22, 1, 627},
        {TEXT("Warp Drive"), 43, 128.f, 0.190f, 0.45f, 1.44f, 16, 1, 733},
        {TEXT("Crown Loom"), 43, 134.f, 0.205f, 0.56f, 1.73f, 18, 1, 842},
        {TEXT("Twin Suns"), 43, 153.f, 0.221f, 0.34f, 1.56f, 16, 1, 962},
        {TEXT("Ratchet"), 44, 15.f, 0.492f, 2.88f, 1.55f, 10, 8, 4},
        {TEXT("Dog Clutch"), 44, 16.f, 0.466f, 3.74f, 1.85f, 12, 8, 17},
        {TEXT("Swing Gate"), 44, 20.f, 0.519f, 4.61f, 1.68f, 10, 8, 31},
        {TEXT("Half Cock"), 44, 24.f, 0.544f, 2.88f, 1.51f, 8, 8, 52},
        {TEXT("Breech Pin"), 44, 19.f, 0.438f, 3.74f, 1.80f, 12, 8, 79},
        {TEXT("Counterweight"), 44, 25.f, 0.485f, 4.61f, 1.64f, 8, 8, 114},
        {TEXT("Pawl"), 44, 28.f, 0.538f, 2.88f, 1.93f, 10, 8, 161},
        {TEXT("Split Jaw"), 44, 27.f, 0.461f, 3.74f, 1.76f, 10, 8, 218},
        {TEXT("Trestle"), 44, 26.f, 0.429f, 4.61f, 1.59f, 12, 8, 284},
        {TEXT("Vise Grip"), 44, 34.f, 0.506f, 2.88f, 1.89f, 8, 8, 354},
        {TEXT("Curb Stop"), 44, 34.f, 0.516f, 3.74f, 1.72f, 10, 8, 443},
        {TEXT("Heel Plate"), 44, 32.f, 0.499f, 4.61f, 1.55f, 12, 8, 534},
        {TEXT("Hammer Mill"), 44, 37.f, 0.465f, 2.88f, 1.85f, 10, 8, 629},
        {TEXT("Keystone"), 44, 44.f, 0.523f, 3.74f, 1.68f, 8, 8, 735},
        {TEXT("Lockmaster"), 44, 34.f, 0.445f, 4.61f, 1.51f, 12, 8, 844},
        {TEXT("Last Foundry"), 44, 42.f, 0.486f, 2.88f, 1.80f, 10, 8, 964},
        {TEXT("Accord"), 45, 24.f, 0.105f, 0.74f, 1.94f, 80, 1, 6},
        {TEXT("Kick Drum"), 45, 25.f, 0.098f, 0.94f, 2.24f, 92, 1, 19},
        {TEXT("Beat Keeper"), 45, 35.f, 0.118f, 1.14f, 2.07f, 68, 1, 33},
        {TEXT("Downbeat"), 45, 33.f, 0.104f, 0.74f, 1.90f, 84, 1, 54},
        {TEXT("Half Step"), 45, 31.f, 0.094f, 0.94f, 2.20f, 100, 1, 81},
        {TEXT("Snare Roll"), 45, 42.f, 0.114f, 1.14f, 2.03f, 76, 1, 116},
        {TEXT("Field March"), 45, 41.f, 0.109f, 0.74f, 1.86f, 80, 1, 163},
        {TEXT("Steel Choir"), 45, 52.f, 0.119f, 0.94f, 2.15f, 68, 1, 220},
        {TEXT("Full Chorus"), 45, 43.f, 0.093f, 1.14f, 1.99f, 96, 1, 286},
        {TEXT("Parade Ground"), 45, 54.f, 0.115f, 0.74f, 2.28f, 72, 1, 356},
        {TEXT("Bass Section"), 45, 53.f, 0.106f, 0.94f, 2.11f, 80, 1, 445},
        {TEXT("Wall of Sound"), 45, 48.f, 0.096f, 1.14f, 1.94f, 96, 1, 536},
        {TEXT("Staccato"), 45, 72.f, 0.122f, 0.74f, 2.24f, 64, 1, 631},
        {TEXT("Counterpoint"), 45, 68.f, 0.111f, 0.94f, 2.07f, 72, 1, 737},
        {TEXT("Battle Hymn"), 45, 58.f, 0.102f, 1.14f, 1.90f, 92, 1, 846},
        {TEXT("Grand Finale"), 45, 64.f, 0.100f, 0.74f, 2.20f, 88, 1, 966},
        {TEXT("Shrike"), 46, 130.f, 0.610f, 0.47f, 1.32f, 7, 1, 8},
        {TEXT("Chickadee"), 46, 137.f, 0.574f, 0.59f, 1.61f, 8, 1, 21},
        {TEXT("Waxwing"), 46, 191.f, 0.693f, 0.35f, 1.44f, 6, 1, 35},
        {TEXT("Red Kite"), 46, 182.f, 0.615f, 0.47f, 1.27f, 7, 1, 56},
        {TEXT("Sooty Tern"), 46, 213.f, 0.660f, 0.59f, 1.57f, 6, 1, 83},
        {TEXT("Nighthawk"), 46, 187.f, 0.551f, 0.35f, 1.40f, 8, 1, 118},
        {TEXT("Peregrine"), 46, 215.f, 0.627f, 0.47f, 1.23f, 7, 1, 165},
        {TEXT("Vulture"), 46, 207.f, 0.519f, 0.59f, 1.53f, 9, 1, 222},
        {TEXT("Scissor Tail"), 46, 287.f, 0.652f, 0.35f, 1.36f, 6, 1, 288},
        {TEXT("Diving Swift"), 46, 250.f, 0.603f, 0.47f, 1.19f, 7, 1, 358},
        {TEXT("Sparrowhawk"), 46, 269.f, 0.579f, 0.59f, 1.48f, 8, 1, 447},
        {TEXT("Hunting Owl"), 46, 331.f, 0.701f, 0.35f, 1.32f, 6, 1, 538},
        {TEXT("Night Heron"), 46, 294.f, 0.562f, 0.47f, 1.61f, 9, 1, 633},
        {TEXT("Kite String"), 46, 341.f, 0.624f, 0.59f, 1.44f, 8, 1, 739},
        {TEXT("Thunderbird"), 46, 369.f, 0.680f, 0.35f, 1.27f, 6, 1, 848},
        {TEXT("Dawn Chorus"), 46, 369.f, 0.604f, 0.47f, 1.57f, 7, 1, 968},
        {TEXT("Fanlight"), 47, 187.00f, 0.674f, 0.19f, 1.36f, 7, 1, 2},
        {TEXT("Opal Wing"), 47, 184.14f, 0.593f, 0.26f, 1.60f, 9, 1, 13},
        {TEXT("Daybreak Quill"), 47, 260.96f, 0.755f, 0.11f, 1.17f, 6, 1, 35},
        {TEXT("Iris Mirror"), 47, 242.75f, 0.634f, 0.21f, 1.41f, 8, 1, 89},
        {TEXT("Gable Rose"), 47, 344.84f, 0.816f, 0.13f, 1.14f, 6, 1, 191},
        {TEXT("Helios Reed"), 47, 291.30f, 0.627f, 0.24f, 1.65f, 9, 1, 332},
        {TEXT("Salt Rosette"), 47, 360.11f, 0.708f, 0.17f, 1.25f, 6, 1, 510},
        {TEXT("Sunspoke"), 47, 374.19f, 0.674f, 0.14f, 1.36f, 8, 1, 690},
        {TEXT("Tapper"), 48, 17.00f, 0.489f, 4.64f, 1.90f, 10, 8, 3},
        {TEXT("Knockout Cup"), 48, 21.31f, 0.548f, 2.78f, 1.63f, 8, 8, 18},
        {TEXT("Boilerplate"), 48, 19.91f, 0.460f, 5.20f, 1.98f, 11, 8, 46},
        {TEXT("Velvet Knuckle"), 48, 28.41f, 0.592f, 3.29f, 1.60f, 8, 8, 108},
        {TEXT("Steam Mallet"), 48, 24.09f, 0.455f, 5.80f, 2.30f, 14, 8, 206},
        {TEXT("Copper Tap"), 48, 29.90f, 0.513f, 4.04f, 1.75f, 9, 8, 378},
        {TEXT("Crankshaft"), 48, 31.18f, 0.489f, 4.64f, 1.90f, 10, 8, 562},
        {TEXT("Soda Hammer"), 48, 34.02f, 0.489f, 3.34f, 1.90f, 11, 8, 844},
        {TEXT("Stoker"), 49, 23.00f, 0.084f, 0.33f, 1.57f, 54, 1, 5},
        {TEXT("Red Kilowatt"), 49, 24.19f, 0.079f, 0.37f, 1.63f, 59, 1, 25},
        {TEXT("Leadlight"), 49, 34.68f, 0.102f, 0.23f, 1.32f, 44, 1, 62},
        {TEXT("Lava Seam"), 49, 29.54f, 0.078f, 0.41f, 1.90f, 73, 1, 132},
        {TEXT("Hot Rivet"), 49, 36.80f, 0.088f, 0.29f, 1.44f, 49, 1, 240},
        {TEXT("Furnace Waltz"), 49, 38.53f, 0.084f, 0.33f, 1.57f, 54, 1, 401},
        {TEXT("Flux Torch"), 49, 37.12f, 0.074f, 0.45f, 1.85f, 69, 1, 620},
        {TEXT("Counterflow"), 49, 46.02f, 0.084f, 0.24f, 1.57f, 58, 1, 750},
        {TEXT("Longspur"), 50, 154.00f, 0.544f, 0.16f, 1.75f, 8, 1, 7},
        {TEXT("Switchgrass"), 50, 208.51f, 0.658f, 0.11f, 1.47f, 7, 1, 33},
        {TEXT("Juniper Spike"), 50, 178.45f, 0.506f, 0.20f, 2.12f, 11, 1, 75},
        {TEXT("Saddle Finch"), 50, 223.31f, 0.571f, 0.14f, 1.61f, 7, 1, 155},
        {TEXT("Dry Mesquite"), 50, 234.70f, 0.544f, 0.16f, 1.75f, 8, 1, 292},
        {TEXT("Iron Spur"), 50, 227.00f, 0.479f, 0.22f, 2.06f, 10, 1, 462},
        {TEXT("Plains Song"), 50, 316.33f, 0.609f, 0.10f, 1.50f, 7, 1, 705},
        {TEXT("Wild Ledger"), 50, 308.15f, 0.544f, 0.12f, 1.75f, 9, 1, 887},
        {TEXT("Cicada"), 51, 25.00f, 0.094f, 0.76f, 2.47f, 84, 1, 9},
        {TEXT("Grasshopper"), 51, 26.02f, 0.087f, 0.95f, 2.99f, 113, 1, 39},
        {TEXT("Silk Spinner"), 51, 32.71f, 0.099f, 0.66f, 2.27f, 76, 1, 87},
        {TEXT("Paper Hornet"), 51, 34.52f, 0.094f, 0.76f, 2.47f, 84, 1, 172},
        {TEXT("Royal Swarm"), 51, 33.53f, 0.083f, 1.03f, 2.91f, 108, 1, 310},
        {TEXT("Lattice Moth"), 51, 46.90f, 0.105f, 0.46f, 2.12f, 71, 1, 484},
        {TEXT("Chorus Line"), 51, 43.10f, 0.088f, 0.85f, 2.57f, 92, 1, 720},
        {TEXT("Lockwing"), 51, 50.03f, 0.094f, 0.55f, 2.47f, 91, 1, 810},
        {TEXT("Tine"), 52, 49.00f, 0.177f, 0.60f, 1.30f, 18, 1, 12},
        {TEXT("Votive Spark"), 52, 57.57f, 0.186f, 0.52f, 1.20f, 16, 1, 48},
        {TEXT("Choral Fork"), 52, 61.05f, 0.177f, 0.60f, 1.30f, 18, 1, 98},
        {TEXT("Silver Echo"), 52, 59.55f, 0.156f, 0.81f, 1.53f, 24, 1, 200},
        {TEXT("Tuning Key"), 52, 83.64f, 0.198f, 0.36f, 1.12f, 16, 1, 333},
        {TEXT("Siren Pair"), 52, 77.15f, 0.166f, 0.67f, 1.35f, 20, 1, 506},
        {TEXT("Bright Chord"), 52, 108.74f, 0.214f, 0.43f, 1.09f, 16, 1, 737},
        {TEXT("Octave Split"), 52, 98.05f, 0.177f, 0.43f, 1.30f, 20, 1, 926},
#include "AfterstormCatalog.inl"
#include "HighwaterCatalog.inl"
#include "ArchipelagoCatalog.inl"
#include "ArsenalCatalog.inl"
    };

    static_assert(Glassworks::First==KilnGrowth::End);
    static_assert(BrassBook::End==AuroraBook::First&&AuroraBook::End==AfterstormBook::First&&UE_ARRAY_COUNT(Catalog)==Arsenal::End);

    const TCHAR* Slot(int64 Revision)
    {
        return (Revision & 1) ? TEXT("Flux_A") : TEXT("Flux_B");
    }
}

UFluxSave::UFluxSave()
{
    Vocation.Repair(Spec,Level);
    Edges.Repair();
    DungeonReceipts.SetNumZeroed(AuroraBook::Vaults);
    RepairArmor();
    FLoadoutRules::Repair(*this);
    Owned = {0, 1};
    MasteryPaths.SetNumZeroed(GunCount());
    HuntRanks.Init(0,2);
    HuntFitted.Init(0,GunCount());
    RepairLens();
    PrismRepair();
    RepairQuick();
    GunXP.SetNumZeroed(GunCount());
    Rolls.SetNum(GunCount());
    Skins.SetNumZeroed(GunCount());
    HeroRanks.SetNumZeroed(Crew::RankSlots);
    OutfitIds.Init(0,Crew::Count);
    HeroPaths.SetNumZeroed(Crew::Count);
    HeroChoices.SetNumZeroed(Crew::ChoiceSlots);
    SkillRanks.SetNumZeroed(Nodes * 3);
    AdvancedRanks.SetNumZeroed(Nodes * 3);
    Doctrines.SetNumZeroed(15);
    WeaponRanks.SetNumZeroed(GunCount()*Nodes);
    NormalizeSpells();
    FluxTalent::Repair(*this);
    Bench.Repair(*this);Kits.Repair(*this);
}

int32 UFluxSave::GunCount() { return UE_ARRAY_COUNT(FluxProgress::Catalog); }

const FFluxGun& UFluxSave::Gun(int32 Id)
{
    return FluxProgress::Catalog[Id >= 0 && Id < GunCount() ? Id : 0];
}

void UFluxSave::Normalize()
{
    // Repair missing fields after catalog expansions without taking existing guns away.
    Level = FMath::Clamp(Level, 1, 100000000);
    XP = FMath::Clamp(XP, 0, NextXP() - 1);
    Wave = FMath::Max(1, Wave);
    FieldPrizes::Repair(*this);
    CaravanPaid=Caravan::Restore(JourneyId,Wave,CaravanPaid);
    FieldPet::Repair(*this);
    PetLaurel::Repair(*this);
    if(JourneyId!=1||Wave<8||MoonsailWave<8||MoonsailWave%4!=0)MoonsailWave=0;
    else MoonsailWave=FMath::Min(MoonsailWave,Wave-Wave%4);
    SwarmPaidWave = FMath::Clamp(SwarmPaidWave, 0, Wave);
    SwarmBest = FMath::Clamp(SwarmBest, 0, SwarmPaidWave);
    BrassPaid=FMath::Clamp(BrassPaid,0,Wave);
    if(BrassBank<0||BrassBank>15||!BrassPaid)BrassBank=0;
    RepairSurvey();
    RepairSluice();
    HonorClaims=Heirloom::Repair(HonorClaims,Wave,CacheWave,CacheMask,CaseSector,CaseFind==GalleryCase::Claimed);
    RepairCase();
    if(TrailWave!=Wave)TrailWave=TrailTier=0;
    else TrailTier=FMath::Clamp(TrailTier,0,3);
    if(FoundryWave!=Wave||FoundryTier<1||FoundryTier>3)FoundryWave=FoundryTier=0;
    Kills = FMath::Max(0, Kills);
    BossKills = FMath::Clamp(BossKills, 0, MAX_int32 - 1);
    LastRewardedBossWave = FMath::Clamp(LastRewardedBossWave, 0, Wave);
    // Old saves can be inside a warden sector with the reward already in inventory.
    if (!LastRewardedBossWave && CampaignSeed && BossKills && FluxRun::NextBoss(CampaignSeed,Wave)==Wave)
    {
        const int32 WardenNumber=(Wave-1)/8*2+(Wave%8==0 ? 2 : 1);
        if (BossKills >= WardenNumber) LastRewardedBossWave=Wave;
    }
    // Older profiles recorded only warden rewards. Preserve a newer district
    // claim and never mark an unrecorded district as already rewarded.
    if (EliteRewardWave>Wave) EliteRewardWave=0;
    EliteRewardWave=FMath::Max(EliteRewardWave,LastRewardedBossWave);
    RepairRelics();
    Spec = FMath::Clamp(Spec, 0, 2);
    Vocation.Repair(Spec,Level);
    SkillRanks.SetNumZeroed(Nodes * 3);
    AdvancedRanks.SetNumZeroed(Nodes * 3);
    Doctrines.SetNumZeroed(15);
    WeaponRanks.SetNumZeroed(GunCount()*Nodes);
    for(int32 I=0;I<15;++I)
        if (I%5>=DoctrineBudget() || Doctrines[I]<0 || Doctrines[I]>3) Doctrines[I]=0;
    const int32 Active = Spec;
    for (Spec = 0; Spec < 3; ++Spec) { ValidateTree(); ValidateTree(Nodes); }
    Spec = Active;
    DryKills = FMath::Clamp(DryKills, 0, 12);
    TArray<int32> Valid = {0, 1};
    const int32 PriorCapacity=Rolls.Num()==GunXP.Num()&&
        (Rolls.Num()==AuroraBook::First||Rolls.Num()==AfterstormBook::First||Rolls.Num()==Highwater::First||Rolls.Num()==Archipelago::First||Rolls.Num()==Arsenal::First||Rolls.Num()==Arsenal::Tide)?Rolls.Num():GunCount();
    for (const int32 Id : Owned)
    {
        if (Id >= 0 && Id < PriorCapacity) Valid.AddUnique(Id);
    }
    Owned = MoveTemp(Valid);
    // Version 1.0 profiles have neither table. Keep every other weapon field
    // intact. A corrupt stamp cannot license a brand or pay an old hunt again.
    PursuitWave=PursuitWave<2?0:FMath::Min(PursuitWave,Wave);
    HuntRanks.SetNumZeroed(2);
    for(auto& Rank:HuntRanks)Rank=PursuitWave>=2?FMath::Clamp(Rank,0,3):0;
    HuntFitted.SetNumZeroed(GunCount());
    for(int32 I=0;I<HuntFitted.Num();++I){
        const int32 K=HuntFitted[I];
        if(K>2||(K>0&&(!HuntRanks[K-1]||!Owned.Contains(I))))HuntFitted[I]=0;
    }
    if (!Owned.Contains(Equipped)) Equipped = 0;
    TrekRepair();
    RepairDungeons();
    BeaconBook::Repair(*this);
    EstuaryBook::Repair(*this);
    Playbill::Repair(*this);
    RedoubtBank::Repair(*this);
    if (!Owned.Contains(FocusGun)) FocusGun=-1;
    FocusProgress=FocusGun<0?0:FMath::Clamp(FocusProgress,0,2);
    GunXP.SetNumZeroed(GunCount());
    for (int32& Value : GunXP) Value = FMath::Max(0, Value);
    RepairGunLegacies();
    FieldStudy.Repair();
    Priorities.Repair();
    FTrainingMap::Repair(*this);
    PatternLaw::Repair(*this);
    Rolls.SetNum(GunCount());
    Skins.SetNumZeroed(GunCount());
    StyleBits|=1;
    PassageBook::Repair(*this);
    FCircuit::Repair(*this);
    Hero=FMath::Clamp(Hero,0,Crew::Count-1);
    FluxWardrobe::Repair(OutfitIds);
    FBattleDossier::Repair(*this);
    Shards=FMath::Clamp(Shards,0,MAX_int32-1);
    if (!Shards && BossKills>0) Shards=FMath::Min(BossKills,9);
    HeroRanks.SetNumZeroed(Crew::RankSlots);
    HeroChoices.SetNumZeroed(Crew::ChoiceSlots);
    FOperatorPaths::Repair(*this);
    for(int32 H=0;H<Crew::Count;++H)
    {
        // Older campaigns can predate shard accounting. Preserve their earned
        // allocations. New operators always obey the current shard budget.
        int32 Remaining=H>=Crew::Lyra?Crew::Budget(Shards):9;
        for(int32 N=0;N<Crew::Nodes;++N)
        {
            int32& Value=HeroRanks[H*Crew::Nodes+N];
            if(H>=Crew::Lyra&&N>=2&&!HeroRanks[H*Crew::Nodes+N-2])Value=0;
            Value=FMath::Clamp(Value,0,FMath::Min(2,Remaining));
            Remaining-=Value;
        }
        for(int32 Row=0;Row<Crew::Rows;++Row)
        {
            int32& Pick=HeroChoices[H*Crew::Rows+Row];
            Pick=Crew::ChoiceValue(Shards,Row,Pick);
        }
    }
    Alloy=FMath::Max(0,Alloy);
    BountyWave=FMath::Clamp(BountyWave,0,Wave);
    DistrictWave=FMath::Clamp(DistrictWave,0,Wave);
    if(HighlineWave<0||HighlineWave>Wave)HighlineWave=0;
    if(DriftWave<0||DriftWave>Wave)DriftWave=0;
    if(RelayfallWave<0||RelayfallWave>Wave)RelayfallWave=0;
    if(UndertowWave<0||UndertowWave>Wave)UndertowWave=0;
    if(LongreachWave<0||LongreachWave>Wave)LongreachWave=0;
    if(WhitecapWave<0||WhitecapWave>Wave)WhitecapWave=0;
    if(RailheadWave<0||RailheadWave>Wave)RailheadWave=0;
    if(SkyvaultWave<0||SkyvaultWave>Wave)SkyvaultWave=0;
    if(CanopyWave<0||CanopyWave>Wave)CanopyWave=0;
    if(ZephyrWave<0||ZephyrWave>Wave||CanopyWave!=ZephyrWave)ZephyrWave=0;
    if(CausewayWave<0||CausewayWave>Wave||ZephyrWave!=CausewayWave)CausewayWave=0;
    if(WildcoastWave<0||WildcoastWave>Wave||CausewayWave!=WildcoastWave)WildcoastWave=0;
    if(RainfrontWave<0||RainfrontWave>Wave||WildcoastWave!=RainfrontWave)RainfrontWave=0;
    if(BreakshoreWave<0||BreakshoreWave>Wave||RainfrontWave!=BreakshoreWave)BreakshoreWave=0;
    LifelineFreight=FMath::Clamp(LifelineFreight,0,1000000000);
    LifelineLosses=FMath::Clamp(LifelineLosses,0,1000000000);
    if(OutlandsSite<0||OutlandsSite>=50)OutlandsSite=12;
    OutlandsTaken&=0x0003FFFFFFFFFFFFLL;
    OutlandsRivals&=OutlandsTaken;
    OutlandsLines=Outland::Lines::Normalize(OutlandsLines,OutlandsTaken);
    OutlandsSeen=(OutlandsSeen|OutlandsTaken)&0x0003FFFFFFFFFFFFLL;
    OutlandsSalvage&=0x0003FFFFFFFFFFFFLL;
    OutlandsCycle=FMath::Clamp(OutlandsCycle,0,9999);
    if(OutlandsJobs.Num()>50)OutlandsJobs.SetNum(50);
    for(int32& Job:OutlandsJobs)Job=FMath::Clamp(Job,0,7);
    if(OutlandsReach!=1)OutlandsReach=0;
    if(!Outland::Valid(OutlandsOtherSite))OutlandsOtherSite=Outland::Home;
    OutlandsOtherCycle=Outland::Region(OutlandsOtherCycle);
    OutlandsOtherTaken=Outland::Bits(OutlandsOtherTaken);
    OutlandsOtherSeen=Outland::Bits(OutlandsOtherSeen)|OutlandsOtherTaken;
    OutlandsOtherRivals&=OutlandsOtherTaken;
    OutlandsOtherLines=Outland::Lines::Normalize(OutlandsOtherLines,OutlandsOtherTaken);
    OutlandsOtherSalvage=Outland::Bits(OutlandsOtherSalvage);
    if(OutlandsOtherJobs.Num()>Outland::Sites)OutlandsOtherJobs.SetNum(Outland::Sites);
    for(int32& Job:OutlandsOtherJobs)Job=FMath::Clamp(Job,0,7);
    if(DockPath<0||DockPath>2)DockPath=0;
    if(DockXP.Num()>3)DockXP.SetNum(3);
    for(int32& Value:DockXP)Value=FMath::Clamp(Value,0,9000);
 if(CisternWave<0||CisternWave>Wave)CisternWave=0;
    if(GyreSector<=0||GyreSector!=Wave||GyreMask<=0||GyreMask>15)GyreSector=GyreMask=0;
    BeaconWave=FMath::Clamp(BeaconWave,0,Wave);
    BeaconCount=FMath::Max(0,BeaconCount);
    Contracts=FMath::Max(0,Contracts);
    LootSerial = FMath::Max(0,LootSerial);
    Priorities.LastCredit=FMath::Clamp(Priorities.LastCredit,0,LootSerial);
    for (FFluxRoll& R : Rolls)
    {
        R.Frame=FMath::Clamp(R.Frame,0,4);
        R.Tuning=FMath::Clamp(R.Tuning,0,3);
        R.Quality=FMath::Clamp(R.Quality,0,MaxRarity);
        R.Engraving=FMath::Clamp(R.Engraving,0,6);
        R.EngravingRank=R.Engraving?FMath::Clamp(R.EngravingRank,1,5):0;
        R.Refinement=FMath::Clamp(R.Refinement,0,10);
        R.PrecisionXP=FMath::Clamp(R.PrecisionXP,0,5000);
        R.ItemLevel=FMath::Clamp(R.ItemLevel,1,100000000);
        R.Primary=FMath::Clamp(R.Primary,0,7);
        R.Secondary=FMath::Clamp(R.Secondary,0,7);
        const int ValueLimit=R.Quality>9?8+2*R.Quality:26;
        R.FirstValue=FMath::Clamp(R.FirstValue,0,ValueLimit);
        R.SecondValue=FMath::Clamp(R.SecondValue,0,ValueLimit);
        // A rolled weapon always has two distinct trait IDs, even before Rare.
        // Repair malformed legacy pairs without advancing loot or changing values.
        if ((R.FirstValue || R.SecondValue) && R.Primary==R.Secondary)
            R.Secondary=(R.Primary+1)%8;
        R.Serial=FMath::Clamp(R.Serial,0,LootSerial);
        R.ChipA=FMath::Clamp(R.ChipA,0,3);
        R.ChipB=FMath::Clamp(R.ChipB,0,3);
        R.RankA=R.ChipA?FMath::Clamp(R.RankA,1,4):0;
        R.RankB=R.ChipB?FMath::Clamp(R.RankB,1,4):0;
    }
    const int32 Restore=Equipped;
    for (int32 GunId:Owned)
    {
        Equipped=GunId;
        ValidateTree(45);
    }
    Equipped=Restore;
    NormalizeSpells();
    for(int32 I=0;I<Rolls.Num();++I)
    {
        FFluxRoll& Item=Rolls[I];
        Item.TemperHits=CanTemper(I)&&Owned.Contains(I)?KilnGrowth::Clean(Item.TemperHits):0;
        Item.Refract=StarKit::Switch(I,KilnGrowth::Rank(Item.TemperHits))&&Item.Refract;
    }
    NormalizeTempest();
    Rankbook::Repair(*this);
    Requests.Repair(*this);
    for(int F=0;F<4;++F)if(BrassBank&BrassBook::Bit(F)){
        const bool Earned=Owned.ContainsByPredicate([F](int Id){return BrassBook::Family(Id)==F;});
        if(!Earned||BrassNext(BrassBook::Start(F))==INDEX_NONE)BrassBank&=~BrassBook::Bit(F);
    }
    PrismRepair();
    RepairQuick();
    RepairArmor();
    FluxTalent::Repair(*this);
    Filigree::Repair(*this,Crew::Count);
    RepairLens();
    Edges.Repair();
    Bench.Repair(*this);Kits.Repair(*this);
    FLoadoutRules::Repair(*this);
    Confluence::Repair(*this);
    if(WornHonor)WornHonor=Heirloom::Inspect(*this).Validate(WornHonor);
}

const TCHAR* UFluxSave::SpecName() const
{
    return Spec == 0 ? TEXT("Gunner") : Spec == 1 ? TEXT("Medic") : TEXT("Arcanist");
}

const TCHAR* UFluxSave::SpecBonus() const
{
    return Spec == 0 ? TEXT("+15% weapon damage") : Spec == 1 ? TEXT("+35% max health") : TEXT("Heal/Nova -30% CD");
}

void UFluxSave::CycleSpec() { Spec = (Spec + 1) % 3; Vocation.Selected=Spec; }

namespace FluxProgress
{
    constexpr int32 TierCost[] = {0, 2, 5, 9, 14};
    constexpr int32 TierRanks[] = {3, 3, 2, 2, 1};
    constexpr int32 AdvancedCost[] = {0, 2, 5, 8, 12};
    constexpr int32 AdvancedRanksPerTier[] = {3, 2, 2, 1, 1};
    const TCHAR* const Paths[][3] = {
        {TEXT("MARKSMAN"), TEXT("SUPPRESSION"), TEXT("VANGUARD")},
        {TEXT("BASTION"), TEXT("TRIAGE"), TEXT("COMBAT SURGEON")},
        {TEXT("RUPTURE"), TEXT("CONTROL"), TEXT("CONDUIT")},
        {TEXT("OVERWATCH"), TEXT("BREACH"), TEXT("BOSS HUNTER")},
        {TEXT("FIELD GUARD"), TEXT("RECOVERY"), TEXT("RESCUE")},
        {TEXT("LIGHTNING"), TEXT("GRAVITY"), TEXT("CHANNELING")},
        {TEXT("VOLUME"), TEXT("PRECISION"), TEXT("SKIRMISH")},
        {TEXT("DEFENSE"), TEXT("SURGERY"), TEXT("RESPONSE")},
        {TEXT("RADIANCE"), TEXT("STASIS"), TEXT("CONVERSION")},
        {TEXT("FIRE SUPPORT"), TEXT("SUSTAIN"), TEXT("PLASMA")},
        {TEXT("BREACH"), TEXT("PURSUIT"), TEXT("HUNTER")},
        {TEXT("SCOUT"), TEXT("GUNSMITH"), TEXT("RANGE")}
    };

    // Save IDs are row-major. Keep the text with the effect for each rank.
    const FFluxNode Trees[][UFluxSave::Nodes] = {
        {
            {TEXT("Steady Hand"), TEXT("-10% weapon spread"), [](FFluxSkills& S,int32 R){ S.Spread-=.10f*R; }},
            {TEXT("Deep Belt"), TEXT("+10% magazine size"), [](FFluxSkills& S,int32 R){ S.Capacity+=.10f*R; }},
            {TEXT("Footwork"), TEXT("+5% movement speed"), [](FFluxSkills& S,int32 R){ S.Speed+=.05f*R; }},
            {TEXT("Cold Bore"), TEXT("+8% headshot damage"), [](FFluxSkills& S,int32 R){ S.Crit+=.08f*R; }},
            {TEXT("Fast Hands"), TEXT("-7% reload time"), [](FFluxSkills& S,int32 R){ S.Reload-=.07f*R; }},
            {TEXT("Hard Plate"), TEXT("-5% damage taken"), [](FFluxSkills& S,int32 R){ S.Incoming-=.05f*R; }},
            {TEXT("Clean Exit"), TEXT("+15% gun damage against targets below 40% HP"), [](FFluxSkills& S,int32 R){ S.Finisher+=.15f*R; }},
            {TEXT("Overdrive"), TEXT("-6% time between shots"), [](FFluxSkills& S,int32 R){ S.Interval-=.06f*R; }},
            {TEXT("Second Wind"), TEXT("Kills restore 2% of your max HP"), [](FFluxSkills& S,int32 R){ S.Life+=.02f*R; }},
            {TEXT("Hot Load"), TEXT("+6% weapon damage"), [](FFluxSkills& S,int32 R){ S.Power+=.06f*R; }},
            {TEXT("Scavenger"), TEXT("Kills put 2 rounds back in your magazine"), [](FFluxSkills& S,int32 R){ S.Rounds+=2*R; }},
            {TEXT("Adrenaline"), TEXT("+20% gun damage while below 40% HP"), [](FFluxSkills& S,int32 R){ S.LowHP+=.20f*R; }},
            {TEXT("Dead Center"), TEXT("+35% headshot damage and -25% weapon spread"), [](FFluxSkills& S,int32){ S.Crit+=.35f; S.Spread-=.25f; }},
            {TEXT("Hurricane"), TEXT("-16% time between shots and +40% magazine size"), [](FFluxSkills& S,int32){ S.Interval-=.16f; S.Capacity+=.40f; }},
            {TEXT("Last Stand"), TEXT("Always take 15% less damage. Deal +60% gun damage below 40% HP"), [](FFluxSkills& S,int32){ S.Incoming-=.15f; S.LowHP+=.60f; }}
        },
        {
            {TEXT("Fortify"), TEXT("+7% maximum HP"), [](FFluxSkills& S,int32 R){ S.Health+=.07f*R; }},
            {TEXT("First Aid"), TEXT("Heal restores an extra 8% of max HP"), [](FFluxSkills& S,int32 R){ S.Heal+=.08f*R; }},
            {TEXT("Rapid Response"), TEXT("+4% movement speed"), [](FFluxSkills& S,int32 R){ S.Speed+=.04f*R; }},
            {TEXT("Trauma Guard"), TEXT("-5% damage taken"), [](FFluxSkills& S,int32 R){ S.Incoming-=.05f*R; }},
            {TEXT("Field Kit"), TEXT("-5% cooldown on both spells"), [](FFluxSkills& S,int32 R){ S.Delay-=.05f*R; }},
            {TEXT("Surgical Aim"), TEXT("-9% weapon spread"), [](FFluxSkills& S,int32 R){ S.Spread-=.09f*R; }},
            {TEXT("Emergency"), TEXT("+25% gun damage while below 40% HP"), [](FFluxSkills& S,int32 R){ S.LowHP+=.25f*R; }},
            {TEXT("Transfusion"), TEXT("Kills restore 3% of your max HP"), [](FFluxSkills& S,int32 R){ S.Life+=.03f*R; }},
            {TEXT("Anatomy"), TEXT("+12% headshot damage"), [](FFluxSkills& S,int32 R){ S.Crit+=.12f*R; }},
            {TEXT("Stabilizer"), TEXT("+20% Nova stun duration"), [](FFluxSkills& S,int32 R){ S.Stun+=.20f*R; }},
            {TEXT("Recycle"), TEXT("Kills shave another 0.25s off both spell timers"), [](FFluxSkills& S,int32 R){ S.Recovery+=.25f*R; }},
            {TEXT("Excision"), TEXT("+20% gun damage against targets below 40% HP"), [](FFluxSkills& S,int32 R){ S.Finisher+=.20f*R; }},
            {TEXT("Iron Heart"), TEXT("+25% maximum HP and -12% damage taken"), [](FFluxSkills& S,int32){ S.Health+=.25f; S.Incoming-=.12f; }},
            {TEXT("Full Recovery"), TEXT("Heal fully restores HP. Kills restore an extra 4% of max HP"), [](FFluxSkills& S,int32){ S.Heal=1.f; S.Life+=.04f; }},
            {TEXT("Blood Price"), TEXT("+20% gun damage. Kills restore 3 rounds and 3% of max HP"), [](FFluxSkills& S,int32){ S.Power+=.20f; S.Rounds+=3; S.Life+=.03f; }}
        },
        {
            {TEXT("Spark"), TEXT("+10% Nova damage"), [](FFluxSkills& S,int32 R){ S.NovaDamage+=.10f*R; }},
            {TEXT("Expand"), TEXT("+8% Nova radius"), [](FFluxSkills& S,int32 R){ S.NovaRadius+=.08f*R; }},
            {TEXT("Feedback"), TEXT("Kills shave another 0.15s off both spell timers"), [](FFluxSkills& S,int32 R){ S.Recovery+=.15f*R; }},
            {TEXT("Live Wire"), TEXT("-4% time between shots"), [](FFluxSkills& S,int32 R){ S.Interval-=.04f*R; }},
            {TEXT("Static Lock"), TEXT("+15% Nova stun duration"), [](FFluxSkills& S,int32 R){ S.Stun+=.15f*R; }},
            {TEXT("Capacitor"), TEXT("+8% magazine size"), [](FFluxSkills& S,int32 R){ S.Capacity+=.08f*R; }},
            {TEXT("Shock Trauma"), TEXT("+20% gun damage against stunned enemies"), [](FFluxSkills& S,int32 R){ S.Stunned+=.20f*R; }},
            {TEXT("Slipstream"), TEXT("+7% movement speed"), [](FFluxSkills& S,int32 R){ S.Speed+=.07f*R; }},
            {TEXT("Phase Feed"), TEXT("-10% reload time"), [](FFluxSkills& S,int32 R){ S.Reload-=.10f*R; }},
            {TEXT("Fault Line"), TEXT("+18% gun damage against targets below 40% HP"), [](FFluxSkills& S,int32 R){ S.Finisher+=.18f*R; }},
            {TEXT("Ward"), TEXT("-7% damage taken"), [](FFluxSkills& S,int32 R){ S.Incoming-=.07f*R; }},
            {TEXT("Reweave"), TEXT("Heal restores an extra 12% of max HP"), [](FFluxSkills& S,int32 R){ S.Heal+=.12f*R; }},
            {TEXT("Supernova"), TEXT("+55% Nova damage and +20% Nova radius"), [](FFluxSkills& S,int32){ S.NovaDamage+=.55f; S.NovaRadius+=.20f; }},
            {TEXT("Time Fracture"), TEXT("+50% stun duration and +50% gun damage against stunned enemies"), [](FFluxSkills& S,int32){ S.Stun+=.50f; S.Stunned+=.50f; }},
            {TEXT("Arc Battery"), TEXT("-20% spell cooldown. Kills restore 3 rounds and 2% of max HP"), [](FFluxSkills& S,int32){ S.Delay-=.20f; S.Rounds+=3; S.Life+=.02f; }}
        },
        {
            {TEXT("Giant Killer"), TEXT("+6% gun damage vs bosses"), [](FFluxSkills& S,int32 R){S.BossBonus+=.06f*R;}},
            {TEXT("Breach Team"), TEXT("+5% gun damage inside 9 m"), [](FFluxSkills& S,int32 R){S.NearBonus+=.05f*R;}},
            {TEXT("First Contact"), TEXT("+5% gun damage against enemies above 80% HP"), [](FFluxSkills& S,int32 R){S.FreshBonus+=.05f*R;}},
            {TEXT("Long Sight"), TEXT("+7% gun damage beyond 16 m"), [](FFluxSkills& S,int32 R){S.FarBonus+=.07f*R;}},
            {TEXT("Snap Shot"), TEXT("+6% hip-fire damage"), [](FFluxSkills& S,int32 R){S.HipBonus+=.06f*R;}},
            {TEXT("Field Repairs"), TEXT("Kills restore 1% of maximum health"), [](FFluxSkills& S,int32 R){S.Life+=.01f*R;}},
            {TEXT("Rangefinder"), TEXT("+4% damage when aiming"), [](FFluxSkills& S,int32 R){S.AimBonus+=.04f*R;}},
            {TEXT("Light Rig"), TEXT("+4% movement speed and -3% reload time"), [](FFluxSkills& S,int32 R){S.Speed+=.04f*R;S.Reload-=.03f*R;}},
            {TEXT("Weak Point"), TEXT("+8% headshot damage"), [](FFluxSkills& S,int32 R){S.Crit+=.08f*R;}},
            {TEXT("Glass Lens"), TEXT("-12% spread and +8% headshot damage"), [](FFluxSkills& S,int32){S.Spread-=.12f;S.Crit+=.08f;}},
            {TEXT("Ammo Pack"), TEXT("+15% capacity. Kills restore two rounds."), [](FFluxSkills& S,int32){S.Capacity+=.15f;S.Rounds+=2;}},
            {TEXT("Hard Target"), TEXT("-7% incoming damage and +10% maximum health"), [](FFluxSkills& S,int32){S.Incoming-=.07f;S.Health+=.10f;}},
            {TEXT("High Ground"), TEXT("+35% gun damage on aimed headshots beyond 16 m"), [](FFluxSkills&,int32){}},
            {TEXT("Close Quarters"), TEXT("+35% hip-fire damage inside 9 m"), [](FFluxSkills&,int32){}},
            {TEXT("Kingbreaker"), TEXT("+40% gun damage to bosses below half health"), [](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Flak Vest"), TEXT("-3% damage taken"), [](FFluxSkills& S,int32 R){S.Incoming-=.03f*R;}},
            {TEXT("Bedside"), TEXT("+4% maximum health"), [](FFluxSkills& S,int32 R){S.Health+=.04f*R;}},
            {TEXT("Courier"), TEXT("+3% movement speed"), [](FFluxSkills& S,int32 R){S.Speed+=.03f*R;}},
            {TEXT("Hold Fast"), TEXT("+7% gun damage inside 9 m"), [](FFluxSkills& S,int32 R){S.NearBonus+=.07f*R;}},
            {TEXT("Fast Triage"), TEXT("-4% cooldown on both spells"), [](FFluxSkills& S,int32 R){S.Delay-=.04f*R;}},
            {TEXT("Air Cover"), TEXT("+7% gun damage beyond 16 m"), [](FFluxSkills& S,int32 R){S.FarBonus+=.07f*R;}},
            {TEXT("Pain Relief"), TEXT("+12% gun damage when below 40% HP"), [](FFluxSkills& S,int32 R){S.LowHP+=.12f*R;}},
            {TEXT("Plasma Bank"), TEXT("Kills restore 1% HP and reduce both timers by 0.1s"), [](FFluxSkills& S,int32 R){S.Life+=.01f*R;S.Recovery+=.1f*R;}},
            {TEXT("Triage Shot"), TEXT("+8% gun damage to enemies below 40% HP"), [](FFluxSkills& S,int32 R){S.Finisher+=.08f*R;}},
            {TEXT("Anchor Point"), TEXT("+10% health. Kills restore two rounds."), [](FFluxSkills& S,int32){S.Health+=.1f;S.Rounds+=2;}},
            {TEXT("Defibrillator"), TEXT("+15% Nova damage and +10% Nova radius"), [](FFluxSkills& S,int32){S.NovaDamage+=.15f;S.NovaRadius+=.1f;}},
            {TEXT("Field Tools"), TEXT("-12% reload time and +8% magazine size"), [](FFluxSkills& S,int32){S.Reload-=.12f;S.Capacity+=.08f;}},
            {TEXT("Front Line"), TEXT("+30% gun damage to stunned targets inside 9 m"), [](FFluxSkills&,int32){}},
            {TEXT("Pulse Check"), TEXT("+35% gun damage to stunned targets above 40% HP"), [](FFluxSkills&,int32){}},
            {TEXT("Extraction"), TEXT("+40% gun damage against enemies below 25% HP"), [](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Static Field"), TEXT("+4% Nova damage"), [](FFluxSkills& S,int32 R){S.NovaDamage+=.04f*R;}},
            {TEXT("Tidal Force"), TEXT("+4% Nova radius"), [](FFluxSkills& S,int32 R){S.NovaRadius+=.04f*R;}},
            {TEXT("Siphon Coil"), TEXT("Kills remove another 0.08s from both spell timers"), [](FFluxSkills& S,int32 R){S.Recovery+=.08f*R;}},
            {TEXT("Charged Aim"), TEXT("+5% gun damage when aiming"), [](FFluxSkills& S,int32 R){S.AimBonus+=.05f*R;}},
            {TEXT("Eventide"), TEXT("+6% gun damage inside 9 m"), [](FFluxSkills& S,int32 R){S.NearBonus+=.06f*R;}},
            {TEXT("Distant Star"), TEXT("+6% gun damage beyond 16 m"), [](FFluxSkills& S,int32 R){S.FarBonus+=.06f*R;}},
            {TEXT("Thunderhead"), TEXT("+7% gun damage against stunned enemies"), [](FFluxSkills& S,int32 R){S.Stunned+=.07f*R;}},
            {TEXT("Slow Time"), TEXT("+10% Nova stun duration"), [](FFluxSkills& S,int32 R){S.Stun+=.10f*R;}},
            {TEXT("Magnetism"), TEXT("+8% magazine size. Kills return one round."), [](FFluxSkills& S,int32 R){S.Capacity+=.08f*R;S.Rounds+=R;}},
            {TEXT("Overload"), TEXT("+12% headshot damage and -8% weapon spread"), [](FFluxSkills& S,int32){S.Crit+=.12f;S.Spread-=.08f;}},
            {TEXT("Dark Matter"), TEXT("-8% damage taken and +6% movement speed"), [](FFluxSkills& S,int32){S.Incoming-=.08f;S.Speed+=.06f;}},
            {TEXT("Starfall"), TEXT("+12% gun damage vs bosses and -6% spell cooldown"), [](FFluxSkills& S,int32){S.BossBonus+=.12f;S.Delay-=.06f;}},
            {TEXT("Chain Strike"), TEXT("+45% headshot damage against stunned targets"), [](FFluxSkills&,int32){}},
            {TEXT("Gravity Well"), TEXT("+30% gun damage to stunned enemies within 16 m"), [](FFluxSkills&,int32){}},
            {TEXT("Zenith"), TEXT("+35% damage on aimed shots in the last half of a magazine"), [](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Lead Sling"),TEXT("-12% shot interval, +16% spread"),[](FFluxSkills& S,int32){S.Interval*=.88f;S.Spread*=1.16f;}},
            {TEXT("Long Barrel"),TEXT("+16% aimed damage, -10% hip fire"),[](FFluxSkills& S,int32){S.AimBonus+=.16f;S.HipBonus-=.10f;}},
            {TEXT("Point Man"),TEXT("+16% hip fire, -10% aimed damage"),[](FFluxSkills& S,int32){S.HipBonus+=.16f;S.AimBonus-=.10f;}},
            {TEXT("Box Feed"),TEXT("+28% capacity, +12% reload time"),[](FFluxSkills& S,int32){S.Capacity*=1.28f;S.Reload*=1.12f;}},
            {TEXT("Fast Strip"),TEXT("-22% reload time, -14% capacity"),[](FFluxSkills& S,int32){S.Reload*=.78f;S.Capacity*=.86f;}},
            {TEXT("Forager"),TEXT("Kills restore 3 rounds and 1% HP"),[](FFluxSkills& S,int32){S.Rounds+=3;S.Life+=.01f;}},
            {TEXT("Overbore"),TEXT("+12% damage, +20% spread"),[](FFluxSkills& S,int32){S.Power*=1.12f;S.Spread*=1.2f;}},
            {TEXT("Bullseye"),TEXT("+24% headshot damage, -5% gun damage"),[](FFluxSkills& S,int32){S.Crit*=1.24f;S.Power*=.95f;}},
            {TEXT("Wildfire"),TEXT("+20% damage inside 9 m, -12% beyond 16 m"),[](FFluxSkills& S,int32){S.NearBonus+=.2f;S.FarBonus-=.12f;}},
            {TEXT("Iron Hide"),TEXT("-12% damage taken, -6% speed"),[](FFluxSkills& S,int32){S.Incoming*=.88f;S.Speed*=.94f;}},
            {TEXT("Bunker Shot"),TEXT("+25% damage beyond 16 m, -10% inside 9 m"),[](FFluxSkills& S,int32){S.FarBonus+=.25f;S.NearBonus-=.10f;}},
            {TEXT("Unbound"),TEXT("+13% speed, -7% maximum HP"),[](FFluxSkills& S,int32){S.Speed*=1.13f;S.Health*=.93f;}},
            {TEXT("Bullet Storm"),TEXT("+36% damage in the last quarter of a magazine"),[](FFluxSkills&,int32){}},
            {TEXT("Cold Start"),TEXT("+48% damage on the first shot of each magazine"),[](FFluxSkills&,int32){}},
            {TEXT("Crossfire"),TEXT("+28% damage on hip-fired shots against wounded foes below 60% HP"),[](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Plate Carrier"),TEXT("+15% maximum HP, -6% speed"),[](FFluxSkills& S,int32){S.Health*=1.15f;S.Speed*=.94f;}},
            {TEXT("Blood Pact"),TEXT("Kills restore 3% HP. Lose 8% maximum HP."),[](FFluxSkills& S,int32){S.Life+=.03f;S.Health*=.92f;}},
            {TEXT("Roving Medic"),TEXT("+10% speed, -10% reload time"),[](FFluxSkills& S,int32){S.Speed*=1.1f;S.Reload*=.9f;}},
            {TEXT("Defiance"),TEXT("+35% gun damage while below 40% HP"),[](FFluxSkills& S,int32){S.LowHP*=1.35f;}},
            {TEXT("Cold Storage"),TEXT("-10% spell cooldown, -10% Nova damage"),[](FFluxSkills& S,int32){S.Delay*=.9f;S.NovaDamage*=.9f;}},
            {TEXT("Rescue Pack"),TEXT("Kills restore 2 rounds and shave 0.2s off both spell timers"),[](FFluxSkills& S,int32){S.Rounds+=2;S.Recovery+=.2f;}},
            {TEXT("Reinforced"),TEXT("-12% damage taken, +12% reload time"),[](FFluxSkills& S,int32){S.Incoming*=.88f;S.Reload*=1.12f;}},
            {TEXT("Grim Duty"),TEXT("+18% damage to targets under 40% HP"),[](FFluxSkills& S,int32){S.Finisher*=1.18f;}},
            {TEXT("Medic Carbine"),TEXT("+9% gun damage, -8% capacity"),[](FFluxSkills& S,int32){S.Power*=1.09f;S.Capacity*=.92f;}},
            {TEXT("Bulwark"),TEXT("+20% capacity and +10% maximum HP"),[](FFluxSkills& S,int32){S.Capacity*=1.2f;S.Health*=1.1f;}},
            {TEXT("Stasis Foam"),TEXT("+30% stun time, -10% Nova radius"),[](FFluxSkills& S,int32){S.Stun*=1.30f;S.NovaRadius*=.90f;}},
            {TEXT("Suppression"),TEXT("+18% damage to bosses and -14% spread"),[](FFluxSkills& S,int32){S.BossBonus+=.18f;S.Spread*=.86f;}},
            {TEXT("Shield Wall"),TEXT("+30% damage to bosses within 16 m"),[](FFluxSkills&,int32){}},
            {TEXT("Heartstopper"),TEXT("+42% gun damage to stunned foes below 60% HP"),[](FFluxSkills&,int32){}},
            {TEXT("Air Lift"),TEXT("+27% gun damage to enemies above 80% HP beyond 9 m"),[](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Flare Core"),TEXT("+20% Nova damage, -10% radius"),[](FFluxSkills& S,int32){S.NovaDamage*=1.2f;S.NovaRadius*=.9f;}},
            {TEXT("Shock Ring"),TEXT("+20% Nova radius, -10% damage"),[](FFluxSkills& S,int32){S.NovaRadius*=1.2f;S.NovaDamage*=.9f;}},
            {TEXT("Arc Rifle"),TEXT("+12% gun damage, -10% Nova damage"),[](FFluxSkills& S,int32){S.Power*=1.12f;S.NovaDamage*=.9f;}},
            {TEXT("Arc Shell"),TEXT("-10% incoming damage and +8% maximum HP"),[](FFluxSkills& S,int32){S.Incoming*=.9f;S.Health*=1.08f;}},
            {TEXT("Dead Zone"),TEXT("+28% stun duration, +8% spell cooldown"),[](FFluxSkills& S,int32){S.Stun*=1.28f;S.Delay*=1.08f;}},
            {TEXT("Ion Drive"),TEXT("-13% reload time and +7% speed"),[](FFluxSkills& S,int32){S.Reload*=.87f;S.Speed*=1.07f;}},
            {TEXT("Pinpoint"),TEXT("+20% aimed damage, -14% hip fire"),[](FFluxSkills& S,int32){S.AimBonus+=.2f;S.HipBonus-=.14f;}},
            {TEXT("Discharge"),TEXT("+22% gun damage to stunned foes"),[](FFluxSkills& S,int32){S.Stunned*=1.22f;}},
            {TEXT("Arc Leech"),TEXT("Kills restore 2% HP and reduce both timers by 0.2s"),[](FFluxSkills& S,int32){S.Life+=.02f;S.Recovery+=.2f;}},
            {TEXT("Star Burst"),TEXT("+30% Nova damage, -7% gun damage"),[](FFluxSkills& S,int32){S.NovaDamage*=1.30f;S.Power*=.93f;}},
            {TEXT("Quick Pulse"),TEXT("-12% spell cooldown, -10% stun duration"),[](FFluxSkills& S,int32){S.Delay*=.88f;S.Stun*=.9f;}},
            {TEXT("Overflow"),TEXT("+18% capacity and +15% headshot damage"),[](FFluxSkills& S,int32){S.Capacity*=1.18f;S.Crit*=1.15f;}},
            {TEXT("Solar Flare"),TEXT("+36% gun damage to stunned enemies above half health"),[](FFluxSkills&,int32){}},
            {TEXT("Eclipse"),TEXT("+30% damage to bosses while aiming"),[](FFluxSkills&,int32){}},
            {TEXT("Resonator"),TEXT("+32% gun damage when both signature conditions trigger"),[](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Tight Bore"),TEXT("-8% spread"),[](FFluxSkills& S,int32 R){S.Spread*=1-.08f*R;}},
            {TEXT("Supply Belt"),TEXT("+8% magazine capacity"),[](FFluxSkills& S,int32 R){S.Capacity*=1+.08f*R;}},
            {TEXT("Spark Plug"),TEXT("+5% Nova damage"),[](FFluxSkills& S,int32 R){S.NovaDamage*=1+.05f*R;}},
            {TEXT("Fire Lane"),TEXT("+6% gun damage beyond 16 m"),[](FFluxSkills& S,int32 R){S.FarBonus+=.06f*R;}},
            {TEXT("Auto Feed"),TEXT("Kills return one round"),[](FFluxSkills& S,int32 R){S.Rounds+=R;}},
            {TEXT("Charge Tap"),TEXT("Kills remove 0.12s from spell timers"),[](FFluxSkills& S,int32 R){S.Recovery+=.12f*R;}},
            {TEXT("Hard Scope"),TEXT("+12% damage when aiming"),[](FFluxSkills& S,int32){S.AimBonus+=.12f;}},
            {TEXT("Flywheel"),TEXT("-9% shot interval"),[](FFluxSkills& S,int32){S.Interval*=.91f;}},
            {TEXT("Ground Loop"),TEXT("+15% damage to stunned enemies"),[](FFluxSkills& S,int32){S.Stunned*=1.15f;}},
            {TEXT("Twin Lens"),TEXT("+15% headshot damage"),[](FFluxSkills& S,int32){S.Crit*=1.15f;}},
            {TEXT("Speed Loader"),TEXT("-16% reload time"),[](FFluxSkills& S,int32){S.Reload*=.84f;}},
            {TEXT("Pulse Cell"),TEXT("-8% spell cooldown"),[](FFluxSkills& S,int32){S.Delay*=.92f;}},
            {TEXT("Kill Zone"),TEXT("+28% aimed damage from 9 to 25 m"),[](FFluxSkills&,int32){}},
            {TEXT("Overrun"),TEXT("+32% damage in the middle third of a magazine"),[](FFluxSkills&,int32){}},
            {TEXT("Arc Driver"),TEXT("+35% damage to stunned targets when aiming"),[](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Door Guard"),TEXT("+6% damage inside 9 m"),[](FFluxSkills& S,int32 R){S.NearBonus+=.06f*R;}},
            {TEXT("Fast Draw"),TEXT("-6% reload time"),[](FFluxSkills& S,int32 R){S.Reload*=1-.06f*R;}},
            {TEXT("Tendon Cut"),TEXT("+6% damage vs stunned enemies"),[](FFluxSkills& S,int32 R){S.Stunned*=1+.06f*R;}},
            {TEXT("Back Alley"),TEXT("+6% hip fire damage"),[](FFluxSkills& S,int32 R){S.HipBonus+=.06f*R;}},
            {TEXT("Wind Sprint"),TEXT("+4% movement speed"),[](FFluxSkills& S,int32 R){S.Speed*=1+.04f*R;}},
            {TEXT("Blood Draw"),TEXT("Kills restore 1% max HP"),[](FFluxSkills& S,int32 R){S.Life+=.01f*R;}},
            {TEXT("Full Choke"),TEXT("-16% spread"),[](FFluxSkills& S,int32){S.Spread*=.84f;}},
            {TEXT("Stowage"),TEXT("+18% magazine capacity"),[](FFluxSkills& S,int32){S.Capacity*=1.18f;}},
            {TEXT("Blindside"),TEXT("+14% damage vs enemies above 80% HP"),[](FFluxSkills& S,int32){S.FreshBonus+=.14f;}},
            {TEXT("Scatter Cell"),TEXT("+16% Nova radius"),[](FFluxSkills& S,int32){S.NovaRadius*=1.16f;}},
            {TEXT("Flash Drum"),TEXT("Kills return two rounds"),[](FFluxSkills& S,int32){S.Rounds+=2;}},
            {TEXT("Last Breath"),TEXT("+20% damage against enemies below 40% HP"),[](FFluxSkills& S,int32){S.Finisher*=1.2f;}},
            {TEXT("Contact Shot"),TEXT("+34% hip fire damage inside 6 m"),[](FFluxSkills&,int32){}},
            {TEXT("Fresh Clip"),TEXT("+29% damage from the first third of a magazine"),[](FFluxSkills&,int32){}},
            {TEXT("Coup de Grace"),TEXT("+36% damage vs wounded bosses under 60% HP"),[](FFluxSkills&,int32){}}
        },
        {
            {TEXT("Lens Guard"),TEXT("+6% aimed damage"),[](FFluxSkills& S,int32 R){S.AimBonus+=.06f*R;}},
            {TEXT("Rechamber"),TEXT("-7% reload time"),[](FFluxSkills& S,int32 R){S.Reload*=1-.07f*R;}},
            {TEXT("Far Field"),TEXT("+6% damage beyond 16 m"),[](FFluxSkills& S,int32 R){S.FarBonus+=.06f*R;}},
            {TEXT("Vital Sign"),TEXT("+7% headshot damage"),[](FFluxSkills& S,int32 R){S.Crit*=1+.07f*R;}},
            {TEXT("Needlepoint"),TEXT("-10% spread"),[](FFluxSkills& S,int32 R){S.Spread*=1-.10f*R;}},
            {TEXT("Giant Step"),TEXT("+7% damage to bosses"),[](FFluxSkills& S,int32 R){S.BossBonus+=.07f*R;}},
            {TEXT("Spotting"),TEXT("+14% damage to targets above 80% HP"),[](FFluxSkills& S,int32){S.FreshBonus+=.14f;}},
            {TEXT("Drill Press"),TEXT("-10% shot interval"),[](FFluxSkills& S,int32){S.Interval*=.90f;}},
            {TEXT("Anchor Shot"),TEXT("+17% Nova stun duration"),[](FFluxSkills& S,int32){S.Stun*=1.17f;}},
            {TEXT("Steady Nerve"),TEXT("+16% gun damage below 40% personal HP"),[](FFluxSkills& S,int32){S.LowHP*=1.16f;}},
            {TEXT("Spare Clip"),TEXT("+20% magazine capacity"),[](FFluxSkills& S,int32){S.Capacity*=1.20f;}},
            {TEXT("Final Cut"),TEXT("+17% damage to targets below 40% HP"),[](FFluxSkills& S,int32){S.Finisher*=1.17f;}},
            {TEXT("Deep Strike"),TEXT("+38% damage to healthy targets above 80% HP beyond 16 m"),[](FFluxSkills&,int32){}},
            {TEXT("Bookends"),TEXT("+38% gun damage on the first or last round"),[](FFluxSkills&,int32){}},
            {TEXT("Astral Sight"),TEXT("+40% damage on headshots beyond 25 m"),[](FFluxSkills&,int32){}}
        }
    };
    static_assert(UE_ARRAY_COUNT(Trees)==12);
    constexpr int32 ArtCosts[]={0,2,4,7,10};
    constexpr int32 ArtLevels[]={2,3,4,5,6,7,8,9,10,11,12,13,20,30,40};
}

int32 UFluxSave::DoctrinePick(int32 Row) const
{
    const int32 Index=Spec*5+Row;
    return Row>=0 && Row<DoctrineBudget() && Doctrines.IsValidIndex(Index)?Doctrines[Index]:0;
}

int32 UFluxSave::ArtFamily(int32 Id)
{
    constexpr int32 Groups[]={0,2,1,0,1,2,0,2,1,2,0,1,0,2,1,1,0,0,0,1,2,0,0,1,0,2,2,1,2,0,2,0,1,0,1,1,2,1,0,0,1,2,0,2,1,0,2,2,1,1,2,0,0,0,2,2,1,0,2,2,1,0,2,2,1,0,2,
        0,2,1,2,0,0,1,0,2,1,2,0,2,2,0,1,1,2,0,0,1,2,0,2,1,0,1,0,0,2,1,2,1,
        1,0,0,2,2,1,2,0,0,0,2,1,0,1,1,2,2,0,2,0,1,2,0,2,1,1,0,0,2,1,0,0,1,
        2,
        0,2,0,2,0,2,1,0,1,1,2,1,2,0,0,0,2,0,2,0,0,0,1,2,2,1,1,0,1,2,0,1,0,2};
    static_assert(UE_ARRAY_COUNT(Groups)==Highwater::ModelCount);
    return Groups[Gun(Id).Model];
}

int32 UFluxSave::ArtBudget(int32 Id) const
{
    const int32 LevelNow=GunLevel(Id);
    int32 Available=0;
    for(int32 Gate:FluxProgress::ArtLevels) Available+=LevelNow>=Gate;
    return Available;
}

int32 UFluxSave::ArtRank(int32 Id,int32 Index) const
{
    if (Id<0 || Id>=GunCount() || Index<0 || Index>=Nodes) return 0;
    const int32 Key=Id*Nodes+Index;
    return WeaponRanks.IsValidIndex(Key)?WeaponRanks[Key]:0;
}

int32 UFluxSave::ArtPoints(int32 Id) const
{
    int32 Free=ArtBudget(Id);
    for(int32 I=0;I<Nodes;++I) Free-=ArtRank(Id,I);
    return Free;
}

const FFluxNode& UFluxSave::Node(int32 Id) const
{
    Id=FMath::Clamp(Id,0,Nodes*4-1);
    if (Id>=45) return FluxProgress::Trees[9+ArtFamily(Equipped)][Id%Nodes];
    return FluxProgress::Trees[Spec+3*(Id/Nodes)][Id%Nodes];
}
const TCHAR* UFluxSave::Branch(int32 Column,int32 PageNode) const
{
    if (PageNode>=45) return FluxProgress::Paths[9+ArtFamily(Equipped)][FMath::Clamp(Column,0,2)];
    return FluxProgress::Paths[Spec+3*FMath::Clamp(PageNode/Nodes,0,2)][FMath::Clamp(Column,0,2)];
}
int32 UFluxSave::Rank(int32 Id) const
{
    if (Id<0 || Id>=Nodes*4) return 0;
    if (Id>=45) return ArtRank(Equipped,Id-45);
    if (Id>=30) return DoctrinePick((Id-30)/3)==1+Id%3;
    const auto& R=Id>=Nodes?AdvancedRanks:SkillRanks;
    const int32 Key=Spec*Nodes+Id%Nodes;
    return R.IsValidIndex(Key)?R[Key]:0;
}

int32 UFluxSave::MaxRank(int32 Id) const
{
    if (Id<0 || Id>=Nodes*4) return 0;
    if (Id>=45) return Id<51?2:1;
    if (Id>=30) return 1;
    return Id>=Nodes?FluxProgress::AdvancedRanksPerTier[(Id-Nodes)/3]:FluxProgress::TierRanks[Id/3];
}

int32 UFluxSave::AscensionBudget() const { return FMath::Clamp((Level-23)/2,0,18); }

int32 UFluxSave::Points(int32 PageNode) const
{
    if (PageNode>=45) return ArtPoints(Equipped);
    if (PageNode>=30)
    {
        int32 Count=0;
        for (int32 Row=0;Row<DoctrineBudget();++Row) Count+=!DoctrinePick(Row);
        return Count;
    }
    const int32 Offset=PageNode>=Nodes?Nodes:0;
    int32 Available = Offset?AscensionBudget():FMath::Min(Budget,Level);
    for (int32 I=0; I<Nodes; ++I) Available -= Rank(Offset+I);
    return Available;
}

FString UFluxSave::Requirement(int32 Id) const
{
    if (Id<0 || Id>=Nodes*4) return TEXT("Unknown skill");
    if (Id>=45)
    {
        const int32 Index=Id-45;
        if (!ArtBudget(Equipped)) return TEXT("Opens at weapon MK 2");
        if (Rank(Id)>=MaxRank(Id)) return TEXT("Fully ranked");
        if (Index>=12 && (Rank(57)||Rank(58)||Rank(59))) return TEXT("Refund this gun's capstone first");
        if (Index>=3 && !Rank(Id-3)) return FString(TEXT("Requires "))+Node(Id-3).Name;
        if (Index>=12)
        {
            const int32 Other=51+(Index+1)%3;
            if (!Rank(Other)) return FString(TEXT("Also requires "))+Node(Other).Name;
        }
        int32 Need=FluxProgress::ArtCosts[Index/3];
        for (int32 I=0;I<Index/3*3;++I) Need-=ArtRank(Equipped,I);
        if (Need>0) return FString::Printf(TEXT("Spend %d more in earlier tiers"),Need);
        if (ArtPoints(Equipped)<=0)
        {
            const int32 BudgetNow=ArtBudget(Equipped);
            if (BudgetNow<15) return FString::Printf(TEXT("Next point at weapon MK %d"),FluxProgress::ArtLevels[BudgetNow]);
            return TEXT("Refund a point to continue");
        }
        return {};
    }
    if (Id>=30)
    {
        const int32 Row=(Id-30)/3;
        if (Row>=DoctrineBudget()) return FString::Printf(TEXT("Opens at level %d"),10+20*Row);
        if (Rank(Id)) return TEXT("Active doctrine");
        return {};
    }
    const int32 Offset=Id>=Nodes?Nodes:0;
    const int32 Index=Id%Nodes;
    if (Offset && !AscensionBudget()) return TEXT("Opens at operator level 25");
    if (Rank(Id) >= MaxRank(Id)) return TEXT("Fully ranked");
    if (Index>=12 && (Rank(Offset+12) || Rank(Offset+13) || Rank(Offset+14))) return TEXT("Refund your other capstone first");
    if (Index>=3 && !Rank(Id-3)) return FString(TEXT("Requires ")) + Node(Id-3).Name;
    if (Offset && Index>=12)
    {
        const int32 Link=Offset+6+(Index+1)%3;
        if (!Rank(Link)) return FString(TEXT("Also requires "))+Node(Link).Name;
    }
    int32 Need = Offset?FluxProgress::AdvancedCost[Index/3]:FluxProgress::TierCost[Index/3];
    for (int32 I=0; I<Index/3*3; ++I) Need -= Rank(I+Offset);
    if (Need > 0) return FString::Printf(TEXT("Spend %d more in earlier tiers"),Need);
    if (Points(Id)<=0)
    {
        if (Offset && AscensionBudget()<18) return FString::Printf(TEXT("Next point at level %d"),25+AscensionBudget()*2);
        return Level<Budget?TEXT("Level up or refund a point"):TEXT("Refund a point to continue");
    }
    return {};
}

bool UFluxSave::Learn(int32 Id)
{
    if (!Requirement(Id).IsEmpty()) return false;
    if (Id>=45) {++WeaponRanks[Equipped*Nodes+Id-45]; return true;}
    if (Id>=30) { Doctrines[Spec*5+(Id-30)/3]=1+Id%3; return true; }
    auto& R=Id>=Nodes?AdvancedRanks:SkillRanks;
    ++R[Spec*Nodes+Id%Nodes];
    return true;
}

void UFluxSave::ValidateTree(int32 PageNode)
{
    if (PageNode>=45)
    {
        int32 OldRanks[Nodes];
        for(int32 I=0;I<Nodes;++I)
        {
            OldRanks[I]=FMath::Min(ArtRank(Equipped,I),MaxRank(45+I));
            WeaponRanks[Equipped*Nodes+I]=0;
        }
        for(int32 I=0;I<Nodes;++I)
            for(int32 J=0;J<OldRanks[I];++J)
                if (!Learn(I+45)) break;
        return;
    }
    // Replay top-down so a removed prerequisite also refunds its descendants.
    const int32 Start = Spec * Nodes;
    const int32 Offset=PageNode>=Nodes?Nodes:0;
    auto& R=Offset?AdvancedRanks:SkillRanks;
    int32 Old[Nodes];
    for (int32 I=0; I<Nodes; ++I)
    {
        Old[I] = FMath::Clamp(Rank(I+Offset), 0, MaxRank(I+Offset));
        R[Start+I] = 0;
    }
    for (int32 I=0; I<Nodes; ++I)
        for (int32 J=0; J<Old[I]; ++J)
            if (!Learn(I+Offset)) break;
}

bool UFluxSave::Refund(int32 Id)
{
    if (!Rank(Id)) return false;
    if (Id>=45)
    {
        --WeaponRanks[Equipped*Nodes+Id-45];
        ValidateTree(45);
        return true;
    }
    if (Id>=30) { Doctrines[Spec*5+(Id-30)/3]=0; return true; }
    auto& R=Id>=Nodes?AdvancedRanks:SkillRanks;
    --R[Spec*Nodes+Id%Nodes];
    ValidateTree(Id);
    return true;
}

bool UFluxSave::Respec(int32 PageNode)
{
    if (PageNode>=45)
    {
        const bool Changed=ArtPoints(Equipped)!=ArtBudget(Equipped);
        for(int32 I=0;I<Nodes;++I) WeaponRanks[Equipped*Nodes+I]=0;
        return Changed;
    }
    if (PageNode>=30)
    {
        const bool Changed=Points(30)!=DoctrineBudget();
        for(int32 I=0;I<5;++I) Doctrines[Spec*5+I]=0;
        return Changed;
    }
    if (Points(PageNode) == (PageNode>=Nodes?AscensionBudget():FMath::Min(Level,Budget))) return false;
    auto& R=PageNode>=Nodes?AdvancedRanks:SkillRanks;
    for (int32 I=0; I<Nodes; ++I) R[Spec*Nodes+I] = 0;
    return true;
}

FFluxSkills UFluxSave::Skills() const { return SkillsFor(Equipped); }

FFluxSkills UFluxSave::SkillsFor(int32 Id) const
{
    FFluxSkills Result;
    for (int32 I=0; I<Nodes*2; ++I)
        if (const int32 R = Rank(I)) Node(I).Apply(Result,R);
    for(int32 Row=0;Row<4;++Row)
        if (const int32 Col=DoctrinePick(Row)) Node(30+3*Row+Col-1).Apply(Result,1);
    const auto& Arts=FluxProgress::Trees[9+ArtFamily(Id)];
    for (int32 I=0;I<12;++I)
        if (const int32 R=ArtRank(Id,I)) Arts[I].Apply(Result,R);
    FluxTalent::Passive(*this,Id,Result);
    ApplyClass(Id,Result);
    Result.Health*=Attire.Current.Gain(FluxAttire::Health);
    Result.Power*=Attire.Current.Gain(FluxAttire::Power);
    Result.Reload/=Attire.Current.Gain(FluxAttire::Reload);
    return Result;
}

bool UFluxSave::Equip(int32 Id)
{
    if (!Owned.Contains(Id)) return false;
    Equipped = Id;
    return true;
}

void UFluxSave::Cycle(int32 Delta)
{
    Equipped=CycleId(Delta);
}

int32 UFluxSave::CycleId(int32 Delta) const
{
    const int32 Count = Owned.Num();
    if (Count == 0) return Equipped;
    TArray<int32,TInlineAllocator<Arsenal::End>> Pinned;
    for (int32 Id:Owned) if (Roll(Id).Favorite) Pinned.Add(Id);
    if (Pinned.Num()>=2)
    {
        const int32 At=Pinned.IndexOfByKey(Equipped);
        return At<0?Pinned[0]:Pinned[(At+Pinned.Num()+Delta%Pinned.Num())%Pinned.Num()];
    }
    return Owned[(Owned.IndexOfByKey(Equipped) + Count + Delta % Count) % Count];
}

int32 UFluxSave::NextXP() const { return FluxWaymark::Cost(Level); }

int32 UFluxSave::GunLevel(int32 Id) const
{
    // Total XP to earn n promotions = 10 n (n + 7). First rank takes four kills.
    const int32 Value = GunXP.IsValidIndex(Id) ? GunXP[Id] : 0;
    return 1 + FMath::FloorToInt((FMath::Sqrt(49.0 + 0.4 * Value) - 7.0) / 2.0);
}

int32 UFluxSave::GunNextXP(int32 Id) const
{
    const int64 N = GunLevel(Id);
    return int32(FMath::Min<int64>(MAX_int32, 10 * N * (N + 7)));
}

float UFluxSave::MaxHP() const { return (100.f + 4.f * (Level - 1)) * (Spec == 1 ? 1.35f : 1.f) * Skills().Health; }
float UFluxSave::Cooldown() const { return (Spec == 2 ? .7f : 1.f) * Skills().Delay; }

float UFluxSave::Damage() const { return DamageFor(Equipped); }
int32 UFluxSave::Magazine() const { return MagazineFor(Equipped); }
float UFluxSave::ReloadTime() const { return ReloadFor(Equipped); }

float UFluxSave::DamageFor(int32 Id) const
{
    // Keep the operator's growth on every gun. Item level adds a gentle, uncapped
    // curve so an old favorite never becomes unusable just for missing drops.
    const float ItemScale = FMath::Pow(1.f+.06f*(Roll(Id).ItemLevel-1),.065f);
    return Bench.Stats(Id).Damage() * Gun(Id).Power * AuroraBook::Attunement(JourneyId,Id,Level) * (1.f + .035f * (Level - 1) + .04f * (GunLevel(Id) - 1))
        * (Spec == 0 ? 1.15f : 1.f) * SkillsFor(Id).Power * ItemScale * (1.f+.032f*Rarity(Id)+Bonus(Id,0))
        * (1.f+.015f*Roll(Id).Refinement)
        * (Roll(Id).Frame==1?1.18f:Roll(Id).Frame==2?.92f:1.f)
        * (Roll(Id).ChipA==1 ? 1.f+.04f*Roll(Id).RankA : 1.f)
        * GunLegacy::Direct(LegacyCode(Id));
}

float UFluxSave::MagazineBase(int32 Id) const
{
    const int32 Base = Gun(Id).Mag + (Gun(Id).Model==40?FMath::Min((GunLevel(Id)-1)/8,1):FMath::Min((GunLevel(Id) - 1) / 2, 6)) * FMath::Max(1, Gun(Id).Mag / 12);
    return Base * (Roll(Id).Frame==3?1.35f:1.f) * SkillsFor(Id).Capacity * (1.f+1.7f*Bonus(Id,3));
}

int32 UFluxSave::MagazineFor(int32 Id) const
{
    return FMath::Max(1,FMath::CeilToInt(Bench.Stats(Id).CapacityScale() * MagazineBase(Id) - .0001f));
}

float UFluxSave::ReloadFor(int32 Id) const
{
    return Bench.Stats(Id).Recovery() * Gun(Id).Reload * (Roll(Id).Frame==3?1.15f:1.f) * FMath::Max(.65f, 1.f - .025f * (GunLevel(Id) - 1)) * SkillsFor(Id).Reload * (1.f-Bonus(Id,1))
        * (Roll(Id).ChipA==3 ? 1.f-.06f*Roll(Id).RankA : 1.f);
}

float UFluxSave::IntervalFor(int32 Id) const
{
    return Bench.Stats(Id).Interval()*Gun(Id).Interval*(Roll(Id).Frame==1?1.12f:Roll(Id).Frame==2?.83f:1.f)*SkillsFor(Id).Interval/(1.f+Bonus(Id,2))/(Roll(Id).ChipA==2 ? 1.f+.04f*Roll(Id).RankA : 1.f);
}

float UFluxSave::SpreadFor(int32 Id) const
{
    return Bench.Stats(Id).Spread()*Gun(Id).Spread*SkillsFor(Id).Spread*(1.f-2.f*Bonus(Id,4));
}

float UFluxSave::DPSFor(int32 Id) const
{
    const int32 Count=MagazineFor(Id);
    return DamageFor(Id)*Count*Gun(Id).Pellets/(Count*IntervalFor(Id)+ReloadFor(Id));
}

namespace FluxProgress
{
    enum ETrigger : uint8 { Precision, Warden, Shock, Execute, Fresh, Scoped, Hip, Close, Far, Opener, Last, Volley,
                            Middle, Upper, Wounded, Edge, Distant, PointBlank, OpeningThird, MiddleThird, Triplet, Airburst, LowCell, Snared, Pierced, Choked, Charged, Banked,
                            OnBeat, SpunUp, Converged, FullBurst, Attached, PairHit, GroundSkip, FullFan, Crowned, FanLink, IceBreak, Thorn, Sixth, LinkedPair, SlugStrike, Crossfire, AirPop, Nocked, Repump, Weld, Lever, Flak, ForkShot, Flywheel, Hammerfall, Railcut, Borefan, ArcFork, AnchorBurst, IceLance, DrumSalvo,
                            RatchetRound, FreshSail, CompassRail, SplitLink, SteamVent, TineStrike,
                            AtelierBeat,AtelierRun,AtelierFocus,AtelierRest,AtelierRepeat,
                            AtelierChange,AtelierRise,AtelierFade,AtelierBurst,AtelierLow,
                            AtelierOpening,AtelierHit,AtelierCrit,AtelierVolley,AtelierVent,
                            AtelierForward,AtelierBack,AtelierBrace,AtelierLand,AtelierReverse,
                            AtelierHitch,AtelierTack,AtelierHaul,AtelierReef,AtelierGlide,AtelierThaw,AtelierScull,AtelierCrack };
    struct FSignature { const TCHAR* Name; ETrigger First, Second; };
    constexpr FSignature Signs[] = {
        {TEXT("Fire Control"),Scoped,Precision}, {TEXT("Quick Draw"),Hip,Opener},
        {TEXT("Door Kick"),Close,Hip}, {TEXT("Red Line"),Volley,Execute},
        {TEXT("Bite"),Close,Shock}, {TEXT("Anchor"),Volley,Warden},
        {TEXT("Spotter"),Far,Precision}, {TEXT("Cloudburst"),Scoped,Volley},
        {TEXT("Knockout"),Execute,Precision}, {TEXT("Floodgate"),Close,Volley},
        {TEXT("Checkmate"),Precision,Warden}, {TEXT("Trench Fire"),Volley,Shock},
        {TEXT("Silent Flight"),Scoped,Fresh}, {TEXT("Sidewinder"),Hip,Shock},
        {TEXT("Moonrise"),Far,Fresh}, {TEXT("Sickle"),Last,Execute},
        {TEXT("Meteor"),Close,Fresh}, {TEXT("Fission"),Warden,Shock},
        {TEXT("Jetstream"),Scoped,Far}, {TEXT("Critical Mass"),Precision,Execute},
        {TEXT("First Light"),Opener,Precision}, {TEXT("Tidal Surge"),Hip,Volley},
        {TEXT("Hammerfall"),Close,Last}, {TEXT("Wayfinder"),Far,Opener},
        {TEXT("Afterglow"),Shock,Scoped}, {TEXT("Steamroller"),Volley,Close},
        {TEXT("Undercover"),Hip,Execute}, {TEXT("Nugget"),Opener,Warden},
        {TEXT("Undertow"),Close,Execute}, {TEXT("Cold Snap"),Far,Shock},
        {TEXT("Whirlwind"),Volley,Hip}, {TEXT("Sunspot"),Shock,Precision},
        {TEXT("Siege"),Warden,Volley}, {TEXT("Lightning Rod"),Precision,Shock},
        {TEXT("Drum Roll"),Volley,Last}, {TEXT("Final Bell"),Last,Precision},
        {TEXT("Takedown"),Execute,Warden}, {TEXT("Fuel Dump"),Last,Hip},
        {TEXT("True Bearing"),Scoped,Warden}, {TEXT("Petrify"),Shock,Close},
        {TEXT("Reclaim"),Fresh,Scoped}, {TEXT("Downpour"),Volley,Precision},
        {TEXT("Skyfall"),Precision,Far}, {TEXT("Penance"),Opener,Execute},
        {TEXT("Hounds"),Close,Warden}, {TEXT("Event Horizon"),Warden,Scoped},
        {TEXT("Collapse"),Far,Warden}, {TEXT("Dynasty"),Warden,Execute},
        {TEXT("Fine Line"),Upper,Precision}, {TEXT("Split Stone"),Close,Wounded},
        {TEXT("Crosscurrent"),Hip,Middle}, {TEXT("High Voltage"),Wounded,Volley},
        {TEXT("Early Bird"),Upper,Scoped}, {TEXT("Headwind"),Precision,Upper},
        {TEXT("Chimes"),Close,Edge}, {TEXT("Venom"),Hip,Wounded},
        {TEXT("Corrosion"),Wounded,Warden}, {TEXT("Aurora"),Middle,Scoped},
        {TEXT("Guiding Beam"),Upper,Far}, {TEXT("Heavy Hand"),Edge,Close},
        {TEXT("Side Step"),Middle,Hip}, {TEXT("Aftershock"),Wounded,Shock},
        {TEXT("Double Vision"),Scoped,Middle}, {TEXT("Wingspan"),Far,Upper},
        {TEXT("Squall"),Upper,Close}, {TEXT("Fade"),Edge,Volley},
        {TEXT("Siege Tower"),Warden,Wounded}, {TEXT("Refraction"),Upper,Shock},
        {TEXT("Stratosphere"),Precision,Wounded}, {TEXT("Vacuum"),Wounded,Close},
        {TEXT("Fire Dance"),Upper,Hip}, {TEXT("Stone Wall"),Volley,Wounded},
        {TEXT("Blue Hour"),Middle,Precision}, {TEXT("Depth Gauge"),Far,Wounded},
        {TEXT("Break Point"),Edge,Execute}, {TEXT("Quick Silver"),Middle,Volley},
        {TEXT("Crucible"),Edge,Warden}, {TEXT("East Wind"),Scoped,Upper},
        {TEXT("Zenith"),Wounded,Precision}, {TEXT("Gravity Well"),Warden,Edge},
        {TEXT("Blue Current"),Middle,OpeningThird},
        {TEXT("Crackdown"),PointBlank,Fresh},
        {TEXT("Pinhole"),Distant,Precision},
        {TEXT("Wind Wall"),Warden,MiddleThird},
        {TEXT("Emberline"),Close,OpeningThird},
        {TEXT("Bear Trap"),PointBlank,Wounded},
        {TEXT("Clear Skies"),Distant,Fresh},
        {TEXT("Jet Wash"),MiddleThird,Shock},
        {TEXT("Midnight"),OpeningThird,Hip},
        {TEXT("Gut Punch"),PointBlank,Hip},
        {TEXT("Black Ice"),Warden,Distant},
        {TEXT("Sunspotter"),MiddleThird,Scoped},
        {TEXT("Rip Current"),Fresh,OpeningThird},
        {TEXT("Iron Teeth"),Shock,PointBlank},
        {TEXT("Daybreak"),Opener,Distant},
        {TEXT("Cyclonic"),Execute,MiddleThird},
        {TEXT("Cutaway"),OpeningThird,PointBlank},
        {TEXT("High Water"),Distant,Upper},
        {TEXT("Chin Check"),Edge,PointBlank},
        {TEXT("Cathedral"),MiddleThird,Warden},
        {TEXT("Wavecrest"),Scoped,OpeningThird},
        {TEXT("Shock Cone"),PointBlank,Precision},
        {TEXT("Apogee"),Distant,Wounded},
        {TEXT("Sand Blast"),MiddleThird,Hip},
        {TEXT("Big Draw"),OpeningThird,Precision},
        {TEXT("Ambush"),Hip,PointBlank},
        {TEXT("Indigo"),OpeningThird,Warden},
        {TEXT("Ground Zero"),MiddleThird,Middle},
        {TEXT("Slip Tide"),OpeningThird,Wounded},
        {TEXT("Body Blow"),PointBlank,Execute},
        {TEXT("Heliopause"),Distant,Edge},
        {TEXT("Mountaintop"),MiddleThird,Far},
        {TEXT("First Watch"),OpeningThird,Far},
        {TEXT("Heavy Metal"),MiddleThird,Wounded},
        {TEXT("Bloodrush"),PointBlank,Upper},
        {TEXT("Barrel Heat"),OpeningThird,Shock},
        {TEXT("Violet Hour"),OpeningThird,Middle},
        {TEXT("Underground"),Warden,PointBlank},
        {TEXT("True North"),Precision,Distant},
        {TEXT("Eye of Storm"),MiddleThird,Precision},
        {TEXT("Scout"),Distant,Scoped},
        {TEXT("Urban Legend"),PointBlank,Warden},
        {TEXT("Quick Justice"),Opener,PointBlank},
        {TEXT("Lunar Veil"),Warden,OpeningThird},
        {TEXT("Sunrise"),OpeningThird,Fresh},
        {TEXT("Thunderclap"),PointBlank,Edge},
        {TEXT("Pale Moon"),Distant,Warden},
        {TEXT("Final Hour"),MiddleThird,Execute},
        {TEXT("Sync Point"),Triplet,Scoped},
        {TEXT("Shell Game"),Airburst,Fresh},
        {TEXT("Deep Current"),LowCell,Warden},
        {TEXT("Haul In"),Snared,Hip},
        {TEXT("Ratcheting"),Triplet,Hip},
        {TEXT("Blowback"),Airburst,Execute},
        {TEXT("Spectroscope"),LowCell,Scoped},
        {TEXT("Hull Breach"),Snared,Wounded},
        {TEXT("Set Piece"),Triplet,Precision},
        {TEXT("Door Charge"),Airburst,Shock},
        {TEXT("Short Circuit"),LowCell,Shock},
        {TEXT("Running Knot"),Snared,Precision},
        {TEXT("Drum Major"),Triplet,Warden},
        {TEXT("Pressure Wave"),Airburst,Warden},
        {TEXT("Far Spectrum"),LowCell,Distant},
        {TEXT("Winch Brake"),Snared,LowCell},
        {TEXT("Cross Rhythm"),Triplet,Airburst},
        {TEXT("Crosswind"),Airburst,LowCell},
        {TEXT("Burn Through"),LowCell,Execute},
        {TEXT("Sea Change"),Snared,Edge},
        {TEXT("Overtone"),Triplet,LowCell},
        {TEXT("Shock Front"),Airburst,Edge},
        {TEXT("Cut Wire"),LowCell,Precision},
        {TEXT("Riptide"),Snared,Triplet},
        {TEXT("Throughline"),Pierced,Fresh},
        {TEXT("Sight Rail"),Choked,Close},
        {TEXT("Capacitor"),Charged,Warden},
        {TEXT("Side Pocket"),Banked,Hip},
        {TEXT("Second Wind"),Far,Pierced},
        {TEXT("Wicket"),OpeningThird,Choked},
        {TEXT("Cold Start"),Fresh,Charged},
        {TEXT("Rim Strike"),Precision,Banked},
        {TEXT("Needlework"),Pierced,Precision},
        {TEXT("Drawbridge"),Choked,Shock},
        {TEXT("Stored Heat"),Charged,Wounded},
        {TEXT("Cross Table"),Banked,Middle},
        {TEXT("Long Thread"),Scoped,Pierced},
        {TEXT("Revetment"),Fresh,Choked},
        {TEXT("Live Terminal"),Precision,Charged},
        {TEXT("Blind Corner"),Shock,Banked},
        {TEXT("Shuttle"),Pierced,Wounded},
        {TEXT("Bell Metal"),Choked,Warden},
        {TEXT("Blow Fuse"),Charged,Shock},
        {TEXT("Bank Vault"),Banked,Warden},
        {TEXT("Back Rank"),Warden,Pierced},
        {TEXT("Sally Port"),Middle,Choked},
        {TEXT("Hard Reset"),Far,Charged},
        {TEXT("Cut Angle"),Far,Banked},
        {TEXT("Skewer"),Pierced,Shock},
        {TEXT("Lockstep"),Choked,MiddleThird},
        {TEXT("Deep Cycle"),Charged,LowCell},
        {TEXT("Kiss Shot"),Banked,Fresh},
        {TEXT("Arrow Storm"),Edge,Pierced},
        {TEXT("Final Stand"),Execute,Choked},
        {TEXT("Arc Furnace"),Edge,Charged},
        {TEXT("Return Ticket"),Wounded,Banked},
        {TEXT("Backbeat"),OnBeat,Scoped},
        {TEXT("Downstroke"),Fresh,OnBeat},
        {TEXT("Snap Count"),OnBeat,Hip},
        {TEXT("Bridge Solo"),Shock,OnBeat},
        {TEXT("Cold Reading"),OnBeat,Precision},
        {TEXT("Ghost Note"),Wounded,OnBeat},
        {TEXT("Crown Beat"),OnBeat,Warden},
        {TEXT("Last Measure"),Execute,OnBeat},
        {TEXT("Fire Watch"),SpunUp,Upper},
        {TEXT("Flying Sparks"),Volley,SpunUp},
        {TEXT("Heat Bath"),SpunUp,Close},
        {TEXT("Simmer"),MiddleThird,SpunUp},
        {TEXT("Slipstream"),SpunUp,Hip},
        {TEXT("Cinder Trap"),Shock,SpunUp},
        {TEXT("Blast Valve"),SpunUp,Warden},
        {TEXT("Black Steam"),Precision,SpunUp},
        {TEXT("Crosscut"),Converged,Close},
        {TEXT("First Cut"),Fresh,Converged},
        {TEXT("Pinch Point"),Converged,Shock},
        {TEXT("Twin Edge"),PointBlank,Converged},
        {TEXT("Deep Score"),Converged,Wounded},
        {TEXT("Blindside"),Warden,Converged},
        {TEXT("Tear Line"),Converged,Edge},
        {TEXT("Frostbite"),Execute,Converged},
        {TEXT("Threefold"),FullBurst,Scoped},
        {TEXT("Rose Thorn"),Middle,FullBurst},
        {TEXT("Range Card"),FullBurst,Far},
        {TEXT("Nine Lives"),OpeningThird,FullBurst},
        {TEXT("Briar Patch"),FullBurst,Shock},
        {TEXT("Nail Driver"),Precision,FullBurst},
        {TEXT("Raking Fire"),FullBurst,Warden},
        {TEXT("Final Chord"),Wounded,FullBurst},
        {TEXT("Grip Coat"),Attached,Middle},
        {TEXT("Hard Set"),Fresh,Attached},
        {TEXT("Sticking Point"),Attached,Wounded},
        {TEXT("Barb Wire"),Shock,Attached},
        {TEXT("Fault Line"),Attached,Warden},
        {TEXT("Tar Pit"),LowCell,Attached},
        {TEXT("Polished Brass"),Attached,Precision},
        {TEXT("Sunset Clause"),Execute,Attached},
        {TEXT("Mirror step"),PairHit,Hip},
        {TEXT("Split time"),Scoped,PairHit},
        {TEXT("Door prize"),PairHit,PointBlank},
        {TEXT("Glass jaw"),Precision,PairHit},
        {TEXT("Slip knot"),PairHit,Wounded},
        {TEXT("Twin stamp"),Last,PairHit},
        {TEXT("Second glance"),PairHit,Upper},
        {TEXT("Double bind"),Shock,PairHit},
        {TEXT("Reflection"),PairHit,Middle},
        {TEXT("Lucky break"),Execute,PairHit},
        {TEXT("Card sharp"),PairHit,Close},
        {TEXT("Bolero"),Warden,PairHit},
        {TEXT("Stone step"),GroundSkip,Middle},
        {TEXT("Basalt vein"),Warden,GroundSkip},
        {TEXT("Sunken lane"),GroundSkip,Scoped},
        {TEXT("Tilt table"),Hip,GroundSkip},
        {TEXT("Pressure bed"),GroundSkip,Shock},
        {TEXT("First breach"),Opener,GroundSkip},
        {TEXT("Skin fracture"),GroundSkip,Wounded},
        {TEXT("Broken tile"),LowCell,GroundSkip},
        {TEXT("Landing stone"),GroundSkip,Far},
        {TEXT("Stonecutter"),Execute,GroundSkip},
        {TEXT("Rampart fall"),GroundSkip,Fresh},
        {TEXT("Quake drum"),Volley,GroundSkip},
        {TEXT("Lacework"),FullFan,Close},
        {TEXT("Cold cut"),Scoped,FullFan},
        {TEXT("Streetlight fold"),FullFan,Hip},
        {TEXT("Gleaming edge"),Fresh,FullFan},
        {TEXT("Thin ice"),FullFan,Shock},
        {TEXT("Broken crown"),Precision,FullFan},
        {TEXT("Rosewater"),FullFan,MiddleThird},
        {TEXT("Cracked pane"),Wounded,FullFan},
        {TEXT("Porcelain"),FullFan,Last},
        {TEXT("Prismatic cut"),Warden,FullFan},
        {TEXT("Pine needle"),FullFan,Middle},
        {TEXT("Ribbon cut"),Execute,FullFan},
        {TEXT("Blue spark"),Crowned,Scoped},
        {TEXT("Sight reader"),Hip,Crowned},
        {TEXT("Coral reef"),Crowned,Middle},
        {TEXT("Cinder lens"),Warden,Crowned},
        {TEXT("Fade to white"),Crowned,Execute},
        {TEXT("Beacon fire"),Upper,Crowned},
        {TEXT("Wax moth"),Crowned,Shock},
        {TEXT("Distant choir"),Far,Crowned},
        {TEXT("Pale shadow"),Crowned,LowCell},
        {TEXT("Clear mind"),Precision,Crowned},
        {TEXT("Vapor trail"),Crowned,Wounded},
        {TEXT("Last light"),Volley,Crowned},
        {TEXT("Arc Prism"),FanLink,Scoped},
        {TEXT("Mirror Logic"),Middle,FanLink},
        {TEXT("Sunglint"),FanLink,Hip},
        {TEXT("Scatterpoint"),Execute,FanLink},
        {TEXT("Petal Ray"),FanLink,Warden},
        {TEXT("Lateral Fire"),Far,FanLink},
        {TEXT("Crystal Step"),FanLink,Precision},
        {TEXT("Searing Eye"),Upper,FanLink},
        {TEXT("Sun Skim"),FanLink,Shock},
        {TEXT("Red Horizon"),Close,FanLink},
        {TEXT("Warm Breath"),FanLink,Wounded},
        {TEXT("Split Beam"),LowCell,FanLink},
        {TEXT("Bright Crown"),FanLink,Fresh},
        {TEXT("Crosslight"),Airburst,FanLink},
        {TEXT("Ghost Ray"),FanLink,Volley},
        {TEXT("Solar Perigee"),Distant,FanLink},
        {TEXT("Flash Rime"),IceBreak,Close},
        {TEXT("Permafrost"),Scoped,IceBreak},
        {TEXT("Two Cracks"),IceBreak,Hip},
        {TEXT("Glacial Edge"),Distant,IceBreak},
        {TEXT("Pressure Ice"),IceBreak,Execute},
        {TEXT("White Shard"),Middle,IceBreak},
        {TEXT("Avalanche"),IceBreak,Wounded},
        {TEXT("Frozen Wake"),PointBlank,IceBreak},
        {TEXT("First Snow"),IceBreak,Warden},
        {TEXT("Glacial Wall"),Shock,IceBreak},
        {TEXT("Pack Ice"),IceBreak,Airburst},
        {TEXT("Snowfall"),Volley,IceBreak},
        {TEXT("Cold Front"),IceBreak,Precision},
        {TEXT("Shifting Ice"),Fresh,IceBreak},
        {TEXT("Twin Peaks"),IceBreak,LowCell},
        {TEXT("Winter Heart"),Edge,IceBreak},
        {TEXT("Thornkiss"),Thorn,Middle},
        {TEXT("Quiet Wood"),Scoped,Thorn},
        {TEXT("Third Leaf"),Thorn,Hip},
        {TEXT("Living Fence"),Close,Thorn},
        {TEXT("Hook Thorn"),Thorn,Wounded},
        {TEXT("Hive Stitch"),Fresh,Thorn},
        {TEXT("Thirsty Soil"),Thorn,Shock},
        {TEXT("Wind Drift"),Upper,Thorn},
        {TEXT("Night Seed"),Thorn,Execute},
        {TEXT("Nettle Rash"),Warden,Thorn},
        {TEXT("Briar Grip"),Thorn,Airburst},
        {TEXT("Garden Ward"),Far,Thorn},
        {TEXT("Deep Roots"),Thorn,LowCell},
        {TEXT("Wild Pulse"),Precision,Thorn},
        {TEXT("Forest Vein"),Thorn,OpeningThird},
        {TEXT("Ancient Oak"),Volley,Thorn},
        {TEXT("Rattle Chain"),Sixth,Scoped},
        {TEXT("Kite Strike"),Middle,Sixth},
        {TEXT("Tail Lash"),Sixth,Precision},
        {TEXT("Loud Rain"),Warden,Sixth},
        {TEXT("Sky Stitch"),Sixth,Hip},
        {TEXT("Live Coil"),Upper,Sixth},
        {TEXT("Static River"),Sixth,Wounded},
        {TEXT("Spool Up"),Far,Sixth},
        {TEXT("Charge Beat"),Sixth,Execute},
        {TEXT("Cloud Wall"),Shock,Sixth},
        {TEXT("Forked Tongue"),Sixth,Close},
        {TEXT("Static Fang"),LowCell,Sixth},
        {TEXT("Storm Belt"),Sixth,Airburst},
        {TEXT("Thunder Cell"),Volley,Sixth},
        {TEXT("Electric Dusk"),Sixth,Distant},
        {TEXT("Sky Hammer"),MiddleThird,Sixth},
        {TEXT("Twin Wire"),LinkedPair,Scoped},
        {TEXT("Canvas Rip"),Precision,LinkedPair},
        {TEXT("Braid Mark"),LinkedPair,Middle},
        {TEXT("Sail Stitch"),Execute,LinkedPair},
        {TEXT("Barb Knot"),LinkedPair,Warden},
        {TEXT("Hush Cloth"),Far,LinkedPair},
        {TEXT("Last Hem"),LinkedPair,MiddleThird},
        {TEXT("Chain Loop"),Upper,LinkedPair},
        {TEXT("Eyelet"),LinkedPair,Shock},
        {TEXT("Millstone"),Close,LinkedPair},
        {TEXT("Tailor Cut"),LinkedPair,Wounded},
        {TEXT("Silk Route"),LowCell,LinkedPair},
        {TEXT("Doublet"),LinkedPair,Fresh},
        {TEXT("Woven Sky"),Airburst,LinkedPair},
        {TEXT("Crown Wire"),LinkedPair,Volley},
        {TEXT("Sun Stitch"),Distant,LinkedPair},
        {TEXT("Crimp Line"),SlugStrike,Close},
        {TEXT("Heel Hook"),Scoped,SlugStrike},
        {TEXT("Gate Snap"),SlugStrike,Hip},
        {TEXT("Spring Lock"),Distant,SlugStrike},
        {TEXT("Extractor"),SlugStrike,Execute},
        {TEXT("Plumb Bob"),Middle,SlugStrike},
        {TEXT("Click Stop"),SlugStrike,Wounded},
        {TEXT("Pipe Cut"),PointBlank,SlugStrike},
        {TEXT("Box Frame"),SlugStrike,Warden},
        {TEXT("Vice Bite"),Shock,SlugStrike},
        {TEXT("Curb Kick"),SlugStrike,Airburst},
        {TEXT("Shoe Nail"),Volley,SlugStrike},
        {TEXT("Mill Crush"),SlugStrike,Precision},
        {TEXT("Lintel"),Fresh,SlugStrike},
        {TEXT("Master Key"),SlugStrike,LowCell},
        {TEXT("Foundry Heat"),Edge,SlugStrike},
        {TEXT("Drumline"),Crossfire,Middle},
        {TEXT("Pulse Check"),Scoped,Crossfire},
        {TEXT("Tempo Mark"),Crossfire,Hip},
        {TEXT("Low Beat"),Close,Crossfire},
        {TEXT("Perfect Fifth"),Crossfire,Wounded},
        {TEXT("Rim Shot"),Fresh,Crossfire},
        {TEXT("Marching Fire"),Crossfire,Shock},
        {TEXT("Choir Loft"),Upper,Crossfire},
        {TEXT("Crescendo"),Crossfire,Execute},
        {TEXT("Double Time"),Warden,Crossfire},
        {TEXT("Bass Drop"),Crossfire,Airburst},
        {TEXT("Resonator"),Far,Crossfire},
        {TEXT("Offbeat"),Crossfire,LowCell},
        {TEXT("Strong Chord"),Precision,Crossfire},
        {TEXT("Battle Cry"),Crossfire,OpeningThird},
        {TEXT("Coda Fire"),Volley,Crossfire},
        {TEXT("Needle Beak"),AirPop,Scoped},
        {TEXT("Feather Cut"),Middle,AirPop},
        {TEXT("Wing Clasp"),AirPop,Distant},
        {TEXT("Red Ribbon"),Warden,AirPop},
        {TEXT("Sea Nest"),AirPop,Hip},
        {TEXT("Silent Dive"),Upper,AirPop},
        {TEXT("Talon Guard"),AirPop,Wounded},
        {TEXT("Sky Watch"),Far,AirPop},
        {TEXT("Tailwind"),AirPop,Execute},
        {TEXT("Wing Sweep"),Shock,AirPop},
        {TEXT("Swoop"),AirPop,Close},
        {TEXT("Black Pinion"),LowCell,AirPop},
        {TEXT("Long Flight"),AirPop,Airburst},
        {TEXT("Wing Thread"),Volley,AirPop},
        {TEXT("Storm Beak"),AirPop,PointBlank},
        {TEXT("Dawn Song"),MiddleThird,AirPop},
        {TEXT("Glass String"),Nocked,Precision},
        {TEXT("Winter Ray"),Warden,Nocked},
        {TEXT("Bent Halo"),Nocked,Fresh},
        {TEXT("Caustic Line"),Middle,Nocked},
        {TEXT("Suncatcher"),Nocked,Far},
        {TEXT("Facet Dust"),Upper,Nocked},
        {TEXT("Ray Transfer"),Nocked,Wounded},
        {TEXT("Daylight Aperture"),Distant,Nocked},
        {TEXT("Return Stroke"),Repump,Close},
        {TEXT("Double Boiler"),Warden,Repump},
        {TEXT("Valve Crush"),Repump,PointBlank},
        {TEXT("Brass Flange"),Hip,Repump},
        {TEXT("Strike Pin"),Repump,Scoped},
        {TEXT("Steam Lock"),Upper,Repump},
        {TEXT("Jet Hammer"),Repump,Wounded},
        {TEXT("Capstan"),Shock,Repump},
        {TEXT("Solder Line"),Weld,Close},
        {TEXT("Spot Weld"),Warden,Weld},
        {TEXT("Induction"),Weld,PointBlank},
        {TEXT("Bright Wick"),Hip,Weld},
        {TEXT("Cautery"),Weld,Scoped},
        {TEXT("Core Sample"),Upper,Weld},
        {TEXT("Heat Sink"),Weld,Wounded},
        {TEXT("Kiln Draw"),Shock,Weld},
        {TEXT("High Saddle"),Lever,Precision},
        {TEXT("Sage Trail"),Warden,Lever},
        {TEXT("Dust Cap"),Lever,Fresh},
        {TEXT("Hold Fast"),Middle,Lever},
        {TEXT("Copper Spur"),Lever,Far},
        {TEXT("Trackside"),Upper,Lever},
        {TEXT("Twilight Bell"),Lever,Wounded},
        {TEXT("Long Throw"),Distant,Lever},
        {TEXT("Summer Drone"),Flak,Precision},
        {TEXT("Cane Song"),Warden,Flak},
        {TEXT("Vane Shift"),Flak,Fresh},
        {TEXT("Kite Hunter"),Middle,Flak},
        {TEXT("Hatching"),Flak,Far},
        {TEXT("Summer Thunder"),Upper,Flak},
        {TEXT("Field Chorus"),Flak,Wounded},
        {TEXT("Flight Deck"),Hip,Flak},
        {TEXT("Branched Root"),ForkShot,Precision},
        {TEXT("Five Notes"),Warden,ForkShot},
        {TEXT("Low Harmony"),ForkShot,Fresh},
        {TEXT("Dual Sight"),Middle,ForkShot},
        {TEXT("Tine Shift"),ForkShot,Far},
        {TEXT("Side Band"),Upper,ForkShot},
        {TEXT("Chime Point"),ForkShot,Wounded},
        {TEXT("Fork Lightning"),Hip,ForkShot},
        {TEXT("Spindle rush"),Flywheel,Hip},
        {TEXT("Wound tight"),Warden,Flywheel},
        {TEXT("Plumb spring"),Flywheel,Close},
        {TEXT("Running mill"),Wounded,Flywheel},
        {TEXT("Outer race"),Flywheel,Shock},
        {TEXT("Whirling lock"),Volley,Flywheel},
        {TEXT("Drive wheel"),Flywheel,Upper},
        {TEXT("Turning tide"),Precision,Flywheel},
        {TEXT("Gilded rim"),Hammerfall,Scoped},
        {TEXT("Flick draw"),Precision,Hammerfall},
        {TEXT("Chamber choir"),Hammerfall,Warden},
        {TEXT("Loaded oath"),Execute,Hammerfall},
        {TEXT("Gavel return"),Hammerfall,Fresh},
        {TEXT("Crown hammer"),Last,Hammerfall},
        {TEXT("Greased palm"),Hammerfall,Hip},
        {TEXT("Gavel strike"),Middle,Hammerfall},
        {TEXT("Rivet line"),Railcut,Warden},
        {TEXT("Through fare"),Distant,Railcut},
        {TEXT("Glint rail"),Railcut,Scoped},
        {TEXT("Freight route"),Fresh,Railcut},
        {TEXT("Midnight bridge"),Railcut,Precision},
        {TEXT("High ballast"),OpeningThird,Railcut},
        {TEXT("Signal spike"),Railcut,Shock},
        {TEXT("Hammer mile"),Far,Railcut},
        {TEXT("Hearth gate"),Borefan,Close},
        {TEXT("Fan baffle"),Warden,Borefan},
        {TEXT("Final barricade"),Borefan,Hip},
        {TEXT("Open gate"),Last,Borefan},
        {TEXT("Blast screen"),Borefan,Middle},
        {TEXT("Falling column"),Scoped,Borefan},
        {TEXT("Rough cut"),Borefan,Snared},
        {TEXT("Lane sweep"),PointBlank,Borefan},
        {TEXT("Pier lightning"),ArcFork,Scoped},
        {TEXT("Channel jump"),Precision,ArcFork},
        {TEXT("Loose wire"),ArcFork,Warden},
        {TEXT("Quiet spark"),Fresh,ArcFork},
        {TEXT("Shore lead"),ArcFork,Middle},
        {TEXT("Rapid circuit"),Close,ArcFork},
        {TEXT("Night crossing"),ArcFork,Shock},
        {TEXT("Fault finder"),Far,ArcFork},
        {TEXT("Drag chain"),AnchorBurst,Close},
        {TEXT("Mooring line"),Fresh,AnchorBurst},
        {TEXT("Chain ring"),AnchorBurst,Middle},
        {TEXT("Chain tension"),Precision,AnchorBurst},
        {TEXT("Anchor watch"),AnchorBurst,Warden},
        {TEXT("Safe harbor"),Scoped,AnchorBurst},
        {TEXT("Harbor master"),AnchorBurst,Hip},
        {TEXT("Seabed echo"),Execute,AnchorBurst},
        {TEXT("Icebound"),IceLance,Scoped},
        {TEXT("Frost wake"),Fresh,IceLance},
        {TEXT("Perennial ice"),IceLance,Far},
        {TEXT("Wind chill"),Precision,IceLance},
        {TEXT("Cold horizon"),IceLance,Distant},
        {TEXT("Drift lens"),Middle,IceLance},
        {TEXT("Needle frost"),IceLance,OpeningThird},
        {TEXT("White corona"),Warden,IceLance},
        {TEXT("Rake the deck"),DrumSalvo,Hip},
        {TEXT("Sound barrier"),Close,DrumSalvo},
        {TEXT("Stern sweep"),DrumSalvo,Warden},
        {TEXT("Heavy cargo"),Wounded,DrumSalvo},
        {TEXT("Salt abrasion"),DrumSalvo,Middle},
        {TEXT("Shingle shore"),PointBlank,DrumSalvo},
        {TEXT("Keelhaul"),DrumSalvo,Scoped},
        {TEXT("Last tide"),Execute,DrumSalvo},
#include "ArchipelagoSigns.inl"
#include "ArsenalSigns.inl"
    };
    static_assert(UE_ARRAY_COUNT(Signs)==UE_ARRAY_COUNT(Catalog));
    constexpr const TCHAR* Targets[]={TEXT("headshots"),TEXT("vs bosses"),TEXT("vs stunned"),
        TEXT("target below 40% HP"),TEXT("target above 80% HP"),TEXT("aiming"),TEXT("hip fire"),
        TEXT("within 9 m"),TEXT("beyond 16 m"),TEXT("first round"),TEXT("last 25% of mag"),TEXT("second half of mag"),
        TEXT("at 9 to 16 m"),TEXT("first half of mag"),TEXT("target below 60% HP"),TEXT("first or last round"),
        TEXT("beyond 25 m"),TEXT("inside 6 m"),TEXT("first third of mag"),TEXT("middle third of mag"),
        TEXT("every third mag slot"),TEXT("at 6 to 15 m"),TEXT("last third of mag"),TEXT("stunned inside 10 m"),
        TEXT("after piercing"),TEXT("aimed slug"),TEXT("at full charge"),TEXT("after banking"),
        TEXT("on beat"),TEXT("at full spin"),TEXT("with both fans focused"),TEXT("on triple finish"),TEXT("on a direct stick"),
        TEXT("on a linked pair"),
        TEXT("after ground skip"),
        TEXT("on a full fan"),
        TEXT("on a crowned hit"),
        TEXT("on the fourth hit"),TEXT("on perfect release"),TEXT("on direct seed stick"),TEXT("on sixth hit or reset"),
        TEXT("on linked second shot"),TEXT("on primed slug"),TEXT("on a transfer"),TEXT("on manual blast"),
        TEXT("with aimed nock"),TEXT("on pressure hit"),TEXT("on heat surge"),TEXT("on lever return"),TEXT("on tracking lock"),TEXT("on a fork hit"),
        TEXT("at full wind"),TEXT("on a charged round"),TEXT("on a rail strike"),TEXT("on a core pellet"),
        TEXT("on arc discharge"),TEXT("on anchor burst"),TEXT("on ice lance"),TEXT("on tight salvo"),
        TEXT("on third round"),TEXT("on target switch"),TEXT("on rested rail"),
        TEXT("on mode link"),TEXT("on hot round"),TEXT("on tine or skewer"),
        TEXT("on timed shot"),TEXT("after strafing"),TEXT("on steady aim"),TEXT("after resting"),
        TEXT("on repeat hit"),TEXT("on target swap"),TEXT("after hip hit"),TEXT("after aimed hit"),
        TEXT("on burst end"),TEXT("at mag end"),TEXT("on full mag"),TEXT("on hit chain"),
        TEXT("after a crit"),TEXT("after pellet fan"),TEXT("on vent"),TEXT("on advance"),
        TEXT("on retreat"),TEXT("when braced"),TEXT("after landing"),TEXT("after reversing"),
        TEXT("after braking"),TEXT("on diagonal"),TEXT("on return"),TEXT("on aimed strafe"),
        TEXT("on air strafe"),TEXT("after unscoping"),TEXT("on double swap"),TEXT("leaving brace")};
    static_assert(UE_ARRAY_COUNT(Targets)==AtelierCrack+1);
    int32 Percent(ETrigger Trigger,int32 Tier,bool Secondary)
    {
        if (Secondary && Tier<2) return 0;
        const int32 Base=Secondary?Tier*3:5+Tier*3;
        return Trigger==Opener?3*Base:Trigger==Last||Trigger==Shock||Trigger==Edge||Trigger==Triplet||Trigger==Snared||Trigger==Pierced||Trigger==Banked||Trigger==FullBurst||Trigger==Crowned||Trigger==FanLink||Trigger==Sixth||Trigger==Crossfire?2*Base:Base;
    }
}

int32 UFluxSave::TierLevel(int32 Tier)
{
    constexpr int32 Thresholds[]={0,1,3,7,12,20,32,48,68,96,128,160,200,250,320,420,540};
    static_assert(UE_ARRAY_COUNT(Thresholds)==MaxTier+1);
    return Thresholds[FMath::Clamp(Tier,0,MaxTier)];
}

int32 UFluxSave::SignatureTier(int32 Id) const
{
    const int32 Mk=GunLevel(Id);
    for(int32 Tier=MaxTier;Tier>1;--Tier) if (Mk>=TierLevel(Tier)) return Tier;
    return 1;
}

const TCHAR* UFluxSave::SignatureName(int32 Id) const
{
    return FluxProgress::Signs[FMath::Clamp(Id,0,GunCount()-1)].Name;
}

const TCHAR* UFluxSave::WeaponBehavior(int32 Id)
{
    static constexpr const TCHAR* Behaviors[]={
        TEXT("Three-round burst"),
        TEXT("45% base splash within 4.5 m"),
        TEXT("Hold one target for up to +50%"),
        TEXT("Pull and stagger light ground units"),
        TEXT("Pierces 2 more foes at 80% / 64%"),
        TEXT("Aim for +20% and a tighter slug"),
        TEXT("Hold 0.65 s for a 2.8x shot"),
        TEXT("Bank once off a wall for +40%"),
        TEXT("Re-tap in rhythm for +45%"),
        TEXT("Aim 0.43 s to spin. Fire holds +27% RPM"),
        TEXT("Aim to converge both fans for +12%"),
        TEXT("3 per tap. Same foe +50% on third"),
        TEXT("Stick a foe for +20%. Fuse 0.67 s"),
        TEXT("Pair one foe within 0.64s for +24%"),
        TEXT("Skip on ground for +35%. Blast 3.6 m"),
        TEXT("Hold 0.48s for 3 blades at +19%"),
        TEXT("3 hits prime +35% and 2 arcs"),
        TEXT("4th hit fans two 40% shards"),
        TEXT("Hold 0.50-0.68s for perfect ice"),
        TEXT("Stick a seed to heal on bloom"),
        TEXT("6 on one foe. Rest 0.15-0.45s to arc"),
        TEXT("Pair hits. Aim both or crit first for +32%"),
        TEXT("4 pellets prime foe for +30% slug for 2s"),
        TEXT("Swap after 3 hits or kill. Boss every 8"),
        TEXT("Hold 0.18s then release for airburst"),
        TEXT("Aim 0.32s for +18% and split on impact"),
        TEXT("Tap again during pump for +32%"),
        TEXT("12 m beam. Release in amber for a pulse"),
        TEXT("Aim during lever return for +28%"),
        TEXT("4 hits lock. Flyers count twice"),
        TEXT("Second round arcs after a pair hits")};
    if(Arsenal::Gun(Id))return Arsenal::Effect(Id);
    if(Archipelago::Gun(Id))return Archipelago::Effect(Id);
    if(Highwater::Gun(Id))return Highwater::Effect(Id);
    if(AfterstormBook::Gun(Id))return AfterstormBook::Effect(Id);
    const int32 Index=Gun(Id).Model-22;
    return Index>=0 && Index<int32(UE_ARRAY_COUNT(Behaviors)) ? Behaviors[Index] : TEXT("");
}

int32 UFluxSave::SignaturePercent(int32 Id,bool Secondary) const
{
    const auto& Sign=FluxProgress::Signs[FMath::Clamp(Id,0,GunCount()-1)];
    const int32 Base=FluxProgress::Percent(Secondary?Sign.Second:Sign.First,SignatureTier(Id),Secondary);
    const int32 Tuning=Roll(Id).Tuning;
    if (Tuning==1 || Tuning==2) return Tuning==1+int32(Secondary)?(Base*3+1)/2:Base/2;
    return Base;
}

FString UFluxSave::SignatureText(int32 Id,bool Secondary) const
{
    const auto& Sign=FluxProgress::Signs[FMath::Clamp(Id,0,GunCount()-1)];
    const auto Condition=Secondary?Sign.Second:Sign.First;
    const int32 Value=SignaturePercent(Id,Secondary);
    return Value ? FString::Printf(TEXT("+%d%% %s"),Value,FluxProgress::Targets[Condition]) :
        FString::Printf(TEXT("MK 3   +%d%% %s"),FluxProgress::Percent(Condition,2,true),FluxProgress::Targets[Condition]);
}

bool UFluxSave::SwapTemper(int32 Id)
{
    if(!Rolls.IsValidIndex(Id)||!Owned.Contains(Id)||!StarKit::Switch(Id,TemperRank(Id)))return false;
    Rolls[Id].Refract=!Rolls[Id].Refract;
    return true;
}

FString UFluxSave::ConduitText(int32 Id) const
{
    if(!StarKit::Gun(Id))return {};
    static const TCHAR* Traits[]={TEXT("spread / headshot"),TEXT("damage / finisher"),TEXT("reload / capacity"),TEXT("rate / vs bosses")};
    const int RankNow=TemperRank(Id);
    const int Preview=FMath::Max(RankNow,3);
    const bool Match=Attuned(Id);
    return FString::Printf(TEXT("%s    %s -%.2fs    %s    %s"),RankNow<3?TEXT("At 60 hits"):Roll(Id).Refract?TEXT("Conduit"):TEXT("Preview"),
        SpellName(StarKit::School(Id)),StarKit::Cut(Preview,Match),Traits[StarKit::Family(Id)],Match?TEXT("+0.2s included"):TEXT("+0.2s if matched"));
}

FString UFluxSave::TemperText(int32 Id) const
{
    if(!CanTemper(Id))return {};
    const int32 Value=KilnGrowth::Clean(Roll(Id).TemperHits),RankNow=TemperRank(Id);
    if(BrassBook::Gun(Id)&&Roll(Id).Refract&&RankNow==5)
        return TEXT("Both    +1 round / 1.25s");
    if(StarKit::Gun(Id)&&Roll(Id).Refract&&RankNow>=3)
        return FString::Printf(TEXT("Both    %s -%.2fs / 1.25s"),SpellName(StarKit::School(Id)),StarKit::Cut(RankNow,Attuned(Id)));
    if(!RankNow)return FString::Printf(TEXT("Temper %d / 5 hits    Next +1 mana on both"),Value);
    if(RankNow==KilnGrowth::Ranks&&(GlassGun(Id)||AuroraBook::Gun(Id)||AfterstormBook::Gun(Id)||Highwater::Gun(Id)||Archipelago::Gun(Id)||Arsenal::Gun(Id))&&Roll(Id).Refract)
        return TEXT("Temper MAX    Both -0.5s CD / 1.25s");
    if(RankNow==KilnGrowth::Ranks)return TEXT("Temper MAX    Both +5 mana / 1.25s");
    return FString::Printf(TEXT("Temper %d/%d    Both +%d mana / 1.25s"),Value,KilnGrowth::Next(Value),RankNow);
}

FFluxOffense UFluxSave::Offense() const
{
    FFluxOffense O;
    const auto& R=Roll(Equipped);
    O.Id=Equipped; O.S=Skills(); O.Mag=Magazine(); O.FireClass=Calling();
    O.Tier=SignatureTier(Equipped); O.LinkTuned=R.Tuning==3;
    O.Temper=TemperRank(Equipped);
    O.Refract=StarKit::Switch(Equipped,O.Temper)&&R.Refract;
    O.Matched=StarKit::Gun(Equipped)&&Attuned(Equipped);
    O.First=SignaturePercent(Equipped,false); O.Second=SignaturePercent(Equipped,true);
    O.ChipB=R.ChipB; O.RankB=R.RankB;
    O.Spec=Spec; O.PathA=Rank(27)!=0; O.PathB=Rank(28)!=0; O.PathC=Rank(29)!=0;
    O.Precision=PrecisionRank(Equipped); O.Engraving=R.Engraving; O.Power=EngravingPower(Equipped);
    const int32 ArtCap=Rank(57)?0:Rank(58)?1:Rank(59)?2:-1;
    O.Art=ArtCap<0?-1:ArtFamily(Equipped)*3+ArtCap;
    const int32 Pick=DoctrinePick(4);
    O.Doctrine=Pick?Spec*3+Pick-1:-1;
    O.CritTrait=Bonus(Equipped,5); O.BossTrait=Bonus(Equipped,6); O.ExecuteTrait=Bonus(Equipped,7);
    O.Refund=Spec==0 && Rank(12); O.Chain=Relic==2; O.Hero=Hero; O.Level=Level;
    return O;
}

float UFluxSave::HitBonus(bool Crit,bool Boss,bool Stunned,float TargetHP,float Aim,float Range,int32 Ammo,bool Technique) const
{
    return Offense().HitBonus(Crit,Boss,Stunned,TargetHP,Aim,Range,Ammo,Technique);
}

float FFluxOffense::HitBonus(bool Crit,bool Boss,bool Stunned,float TargetHP,float Aim,float Range,int32 Ammo,bool Technique,bool* LinkedOut) const
{
    const auto& Sign=FluxProgress::Signs[Id];
    const bool On[]={Crit,Boss,Stunned,TargetHP<.4f,TargetHP>.8f,Aim>=.5f,Aim<.5f,Range<900,Range>1600,
                     Ammo==Mag-1,Ammo*4<Mag,Ammo*2<Mag,Range>=900&&Range<=1600,Ammo*2>=Mag,
                     TargetHP<.6f,Ammo==0||Ammo==Mag-1,Range>2500,Range<600,
                     Ammo*3>=2*Mag,Ammo*3<2*Mag && Ammo*3>=Mag,
                     Ammo<Mag && (Mag-Ammo)%3==0,Range>=600 && Range<=1500,Ammo*3<Mag,Stunned && Range<1000};
    // Each technique trigger after the common conditions uses the actual
    // firing path's per-contact result. Only inspect this gun's two triggers.
    static_assert(UE_ARRAY_COUNT(On)==FluxProgress::Pierced);
    const auto Active=[&](FluxProgress::ETrigger Trigger)
    {
        return Trigger<FluxProgress::Pierced?On[Trigger]:Technique;
    };
    const bool FirstOn=Active(Sign.First),SecondOn=Active(Sign.Second);
    const bool Linked=Tier>=2 && FirstOn && SecondOn;
    if(LinkedOut)*LinkedOut=Linked;
    const int32 Percent=(FirstOn?First:0)+(SecondOn?Second:0)+(Linked && LinkTuned?18:0);
    const float Chip=(ChipB==1 && Crit?.08f:ChipB==2 && Boss?.10f:ChipB==3 && Stunned?.12f:0.f)*RankB;
    float Advanced=(Boss?S.BossBonus:0)+(Range<900?S.NearBonus:Range>1600?S.FarBonus:0)+
                   (TargetHP>.8f?S.FreshBonus:0)+(Aim>=.5f?S.AimBonus:S.HipBonus);
    if(Linked)Advanced+=S.LinkBonus;
    if((S.TrainedFamily==1&&Ammo*3<Mag)||(S.TrainedFamily==2&&Range<900&&Aim<.5f)||
       (S.TrainedFamily==3&&Range>1600&&Crit&&Aim>=.5f))Advanced+=.09f;
    if (Spec==0)
    {
        if (PathA && Aim>=.5f && Range>1600 && Crit) Advanced+=.35f;
        if (PathB && Aim<.5f && Range<900) Advanced+=.35f;
        if (PathC && Boss && TargetHP<.5f) Advanced+=.40f;
    }
    else if (Spec==1)
    {
        if (PathA && Stunned && Range<900) Advanced+=.30f;
        if (PathB && Stunned && TargetHP>.4f) Advanced+=.35f;
        if (PathC && TargetHP<.25f) Advanced+=.40f;
    }
    else
    {
        if (PathA && Stunned && Crit) Advanced+=.45f;
        if (PathB && Stunned && Range<=1600) Advanced+=.30f;
        if (PathC && Aim>=.5f && Ammo*2<Mag) Advanced+=.35f;
    }
    if (Range>1600) Advanced+=.02f*Precision;
    const bool Engraved[]={false,Range<900,Range>=900 && Range<=1600,Range>1600,
        Linked,Boss && TargetHP<=.5f,Crit && Stunned};
    if (Engraved[Engraving]) Advanced+=.01f*Power*(Engraving>=4?2:1);
    switch (Art)
    {
        case 0: if (Aim>=.5f && Range>=900 && Range<=2500) Advanced+=.28f; break;
        case 1: if (On[FluxProgress::MiddleThird]) Advanced+=.32f; break;
        case 2: if (Aim>=.5f && Stunned) Advanced+=.35f; break;
        case 3: if (Aim<.5f && Range<600) Advanced+=.34f; break;
        case 4: if (On[FluxProgress::OpeningThird]) Advanced+=.29f; break;
        case 5: if (Boss && TargetHP<.6f) Advanced+=.36f; break;
        case 6: if (Range>1600 && TargetHP>.8f) Advanced+=.38f; break;
        case 7: if (Ammo==0 || Ammo==Mag-1) Advanced+=.38f; break;
        case 8: if (Range>2500 && Crit) Advanced+=.40f; break;
    }
    switch (Doctrine)
    {
        case 0: if (Ammo*4<Mag) Advanced+=.36f; break;
        case 1: if (Ammo==Mag-1) Advanced+=.48f; break;
        case 2: if (Aim<.5f && TargetHP<.6f) Advanced+=.28f; break;
        case 3: if (Boss && Range<=1600) Advanced+=.30f; break;
        case 4: if (Stunned && TargetHP<.6f) Advanced+=.42f; break;
        case 5: if (TargetHP>.8f && Range>900) Advanced+=.27f; break;
        case 6: if (Stunned && TargetHP>.5f) Advanced+=.36f; break;
        case 7: if (Boss && Aim>=.5f) Advanced+=.30f; break;
        case 8: if (Linked) Advanced+=.32f; break;
    }
    return 1.f+Advanced+Chip+.01f*Percent+(Crit?1.5f*CritTrait:0)+(Boss?2.f*BossTrait:0)+
           (TargetHP<.4f?2.f*ExecuteTrait:0);
}

const FFluxRoll& UFluxSave::Roll(int32 Id) const
{
    static const FFluxRoll Empty;
    return Rolls.IsValidIndex(Id)?Rolls[Id]:Empty;
}

int32 UFluxSave::Rarity(int32 Id) const { return Roll(Id).Quality; }

const TCHAR* UFluxSave::RarityName(int32 Id) const
{
    return GradeText(Rarity(Id));
}

const TCHAR* UFluxSave::GradeText(int32 Grade)
{
    static const TCHAR* Names[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary"),TEXT("Mythic"),TEXT("Astral"),TEXT("Eclipse"),TEXT("Zenith"),TEXT("Polaris"),TEXT("Aurum"),TEXT("Aurora")};
    return Names[FMath::Clamp(Grade,0,MaxRarity)];
}

FLinearColor UFluxSave::LootColor(int32 Id) const
{
    return GradeColor(Rarity(Id));
}

FLinearColor UFluxSave::GradeColor(int32 Grade)
{
    static const FLinearColor Colors[]={{.65f,.74f,.8f},{.3f,.96f,.46f},{.16f,.62f,1.f},
        {.72f,.37f,1.f},{1.f,.52f,.08f},{1.f,.18f,.32f},{.27f,.98f,.89f},{1.f,.81f,.30f},{1.f,.46f,.79f},{.75f,.94f,1.f},{1.f,.82f,.23f},{.38f,1.f,.82f}};
    return Colors[FMath::Clamp(Grade,0,MaxRarity)];
}

float UFluxSave::Bonus(int32 Id, int32 Stat) const
{
    const auto& R=Roll(Id);
    return .01f*((R.Primary==Stat ? R.FirstValue : 0)+(R.EffectiveSecondary()==Stat ? R.SecondValue : 0));
}

FString UFluxSave::AffixText(int32 Id, bool Secondary) const
{
    const auto& R=Roll(Id);
    const int32 Value=Secondary ? R.SecondValue : R.FirstValue;
    const int32 Stat=Secondary ? R.EffectiveSecondary() : R.Primary;
    if (!Value) return Secondary?TEXT("Second trait at Rare"):TEXT("Find a duplicate to refine");
    return FormatAffix(Stat,Value);
}
FString UFluxSave::FormatAffix(int32 Stat,int32 Value)
{
    if(Stat<0||Stat>=8)return TEXT("No trait");
    static const TCHAR* Names[]={TEXT("damage"),TEXT("reload time"),TEXT("fire rate"),TEXT("capacity"),
                                 TEXT("spread"),TEXT("headshot damage"),TEXT("vs bosses"),TEXT("vs targets under 40% HP")};
    static constexpr float Scales[]={1,-1,1,1.7f,-2,1.5f,2,2};
    const float Amount=Value*Scales[Stat];
    return FMath::IsNearlyEqual(Amount,FMath::RoundToFloat(Amount)) ?
        FString::Printf(TEXT("%+.0f%% %s"),Amount,Names[Stat]) : FString::Printf(TEXT("%+.1f%% %s"),Amount,Names[Stat]);
}

FString UFluxSave::LootNotice(int32 Id) const
{
    if(Requests.JustFilled&&Requests.Received==Id)return FString::Printf(TEXT("REQUEST    /    %s    /    %s"),RarityName(Id),Gun(Id).Name);
    return FString::Printf(TEXT("%s    /    %s    /    %s"),LastWasNew?TEXT("NEW"):TEXT("UPGRADE"),RarityName(Id),Gun(Id).Name);
}

void UFluxSave::GrantAlloy(int32 Amount)
{
    if (Amount>0) Alloy+=FMath::Min(MAX_int32-Alloy,Amount);
}

namespace FluxProgress
{
    constexpr int32 PrecisionGoals[]={0,10,30,70,140,260,480,900,1600,2800,5000};
    constexpr int32 EngravingGates[]={5,10,18,28,42};
    constexpr int32 EngravingPrices[]={75,100,155,215,305};
}

int32 UFluxSave::PrecisionRank(int32 Id) const
{
    const int32 Score=Roll(Id).PrecisionXP;
    for (int32 RankNow=10;RankNow>0;--RankNow)
        if (Score>=FluxProgress::PrecisionGoals[RankNow]) return RankNow;
    return 0;
}

void UFluxSave::AwardPrecision(bool Headshot,float Range,int32* Earlier)
{
    if (!Rolls.IsValidIndex(Equipped)) return;
    auto& R=Rolls[Equipped];
    const int32 Gain=Earlier?FluxPrecision::Improve(*Earlier,Headshot,Range):FluxPrecision::Score(Headshot,Range);
    R.PrecisionXP=FMath::Min(5000,R.PrecisionXP+Gain);
}

FString UFluxSave::PrecisionText(int32 Id) const
{
    const int32 RankNow=PrecisionRank(Id);
    if (RankNow==10) return TEXT("Precision 10    /    MAX");
    return FString::Printf(TEXT("Precision %d    /    %d of %d"),RankNow,Roll(Id).PrecisionXP,
        FluxProgress::PrecisionGoals[RankNow+1]);
}

int32 UFluxSave::EngravingPower(int32 Id) const
{
    // Preview the first rank even before purchase. The combat gate requires a fitted engraving.
    const auto& R=Roll(Id);
    return 2+3*FMath::Max(1,R.EngravingRank)+FMath::Max(0,R.Quality-4);
}

const TCHAR* UFluxSave::EngravingName(int32 Index)
{
    static const TCHAR* Names[]={TEXT("None"),TEXT("Scorch"),TEXT("Corona"),TEXT("Comet"),
        TEXT("Confluence"),TEXT("Extinction"),TEXT("Shatter")};
    return Names[FMath::Clamp(Index,0,6)];
}

FString UFluxSave::EngravingText(int32 Id,int32 Index) const
{
    if (Index<1 || Index>6) return TEXT("No engraving");
    static const TCHAR* Texts[]={TEXT("inside 9 m"),TEXT("at 9 to 16 m"),TEXT("beyond 16 m"),
        TEXT("both signatures"),TEXT("boss at 50% or less"),TEXT("stunned headshots")};
    return FString::Printf(TEXT("+%d%% %s"),EngravingPower(Id)*(Index>=4?2:1),Texts[Index-1]);
}

int32 UFluxSave::ForgeCost(int32 Id,int32 Row) const
{
    if (!Owned.Contains(Id) || Row<0 || Row>26) return 0;
    const auto& R=Roll(Id);
    if (Row==26) return 240;
    if (Row==25) return R.Refinement>=10?0:90+35*R.Refinement;
    if (Row==24) return R.EngravingRank>=5 || !R.Engraving?0:FluxProgress::EngravingPrices[R.EngravingRank];
    if (Row>=18) return R.Engraving?0:FluxProgress::EngravingPrices[0];
    if (Row>=15) return Row==17?60:0;
    if (Row>=12) return R.Tuning?0:85;
    if (Row>=9) return R.Frame?0:45;
    constexpr int32 Upgrade[]={0,35,80,150,0};
    constexpr int32 Promote[]={30,60,110,200,350,525,800,1100,1450,2100,2950,0};
    if (Row<3) return R.ChipA?0:10;
    if (Row<6) return R.ChipB?0:15;
    if (Row==8) return Promote[R.Quality];
    return Upgrade[Row==6?R.RankA:R.RankB];
}

FString UFluxSave::ForgeLock(int32 Id,int32 Row) const
{
    if (!Owned.Contains(Id) || !Rolls.IsValidIndex(Id) || Row<0 || Row>26) return TEXT("Unavailable");
    const auto& R=Rolls[Id];
    if (Row>=18 && Row<=24)
    {
        if (Row==24 && !R.Engraving) return TEXT("Select an engraving first");
        if (Row==24 && R.EngravingRank>=5) return TEXT("Maximum engraving rank");
        if (Row<24 && R.Engraving==Row-17) return TEXT("Already engraved");
        const int32 Need=FluxProgress::EngravingGates[Row==24?R.EngravingRank:0];
        if (GunLevel(Id)<Need) return FString::Printf(TEXT("Requires weapon MK %d"),Need);
    }
    if (Row==25)
    {
        if (R.Refinement>=10) return TEXT("Fully refined");
        const int32 Need=12+8*R.Refinement;
        if (GunLevel(Id)<Need) return FString::Printf(TEXT("Requires weapon MK %d"),Need);
    }
    if (Row==26 && GunLevel(Id)<12) return TEXT("Requires weapon MK 12");
    if (Row==26 && GunXP[Id]>MAX_int32-1200) return TEXT("Maximum mastery reached");
    if (Row>=9 && Row<=11 && GunLevel(Id)<2) return TEXT("Requires weapon MK 2");
    if (Row>=12 && Row<=14 && GunLevel(Id)<3) return TEXT("Requires weapon MK 3");
    if (Row>=12 && Row<=14 && R.Tuning==Row-11) return TEXT("Already fitted");
    if (Row==17 && GunXP[Id]>MAX_int32-200) return TEXT("Maximum mastery reached");
    if (Row<6 && (Row<3?R.ChipA:R.ChipB)==1+Row%3) return TEXT("Already fitted");
    if (Row==6 || Row==7)
    {
        const int32 RankNow=Row==6?R.RankA:R.RankB;
        if (!RankNow) return TEXT("Fit a chip in this slot first");
        if (RankNow>=4) return TEXT("Maximum rank reached");
        constexpr int32 Need[]={0,3,7,12};
        if (GunLevel(Id)<Need[RankNow]) return FString::Printf(TEXT("Requires weapon MK %d"),Need[RankNow]);
    }
    if (Row==8)
    {
        if (R.Quality>=MaxRarity) return TEXT("Already Aurora");
        constexpr int32 Need[]={1,2,4,8,12,24,40,60,90,125,175};
        if (GunLevel(Id)<Need[R.Quality]) return FString::Printf(TEXT("Requires weapon MK %d"),Need[R.Quality]);
    }
    const int32 Cost=ForgeCost(Id,Row);
    if (Cost>Alloy) return FString::Printf(TEXT("Need %d more Alloy"),Cost-Alloy);
    return {};
}

bool UFluxSave::Forge(int32 Id,int32 Row)
{
    if (!ForgeLock(Id,Row).IsEmpty()) return false;
    Alloy-=ForgeCost(Id,Row);
    auto& R=Rolls[Id];
    if (Row==26) GunXP[Id]+=1200;
    else if (Row==25) ++R.Refinement;
    else if (Row==24) ++R.EngravingRank;
    else if (Row>=18) { R.Engraving=Row-17; R.EngravingRank=FMath::Max(1,R.EngravingRank); }
    else if (Row==17) GunXP[Id]+=200;
    else if (Row==16) {FocusGun=FocusGun==Id?-1:Id;FocusProgress=0;}
    else if (Row==15) R.Favorite=!R.Favorite;
    else if (Row>=12) R.Tuning=Row-11;
    else if (Row>=9) R.Frame=R.Frame==Row-8?4:Row-8;
    else if (Row<3) {R.ChipA=Row+1;R.RankA=FMath::Max(1,R.RankA);}
    else if (Row<6) {R.ChipB=Row-2;R.RankB=FMath::Max(1,R.RankB);}
    else if (Row==6) ++R.RankA;
    else if (Row==7) ++R.RankB;
    else
    {
        ++R.Quality;
        // Starter gear may have no rolls. Give it a reproducible pair on first promotion.
        if (!R.FirstValue)
        {
            FRandomStream RNG(int32(uint32(CampaignSeed)^uint32(Id+1)*0x632be59bu));
            R.Primary=RNG.RandRange(0,7);
            R.Secondary=(R.Primary+RNG.RandRange(1,7))%8;
        }
        R.FirstValue=FMath::Max(R.FirstValue,3+2*R.Quality);
        if (R.Quality>=2) R.SecondValue=FMath::Max(R.SecondValue,2+2*R.Quality);
        R.ItemLevel=FMath::Max(R.ItemLevel,Level);
    }
    return true;
}

int32 UFluxSave::RollLoot(bool Elite,VaultTrail::ESource Source,int32 BossFloor)
{
    if(Elite&&Source==VaultTrail::ESource::Cache&&CacheWave==Wave&&CacheMask>0&&CacheMask<=255)HonorClaims|=1;
    Requests.JustFilled=false;
    int32 Guaranteed=INDEX_NONE;
    if (Owned.IsEmpty() || Rolls.Num()!=GunCount()) Normalize();
    if (LootSerial < MAX_int32) ++LootSerial;
    FRandomStream RNG(int32(uint32(CampaignSeed) ^ uint32(LootSerial)*0x9e3779b9u ^ uint32(Kills)*0x85ebca6bu));
    TArray<int32,TInlineAllocator<Arsenal::End>> Pool;
    bool Collected[Arsenal::End]{},HaveModel[Arsenal::ModelCount]{};
    for(const int32 Existing:Owned)
        if(Existing>=0&&Existing<Arsenal::End){
            Collected[Existing]=true;
            HaveModel[Gun(Existing).Model]=true;
        }
    for (int32 Id=0;Id<GunCount();++Id)
        if (!Collected[Id]&&AuroraBook::Eligible(JourneyId,Id,false,Level,Gun(Id).Unlock)) Pool.Add(Id);
    // Preserve Breakline family priority. Next, introduce missing Vector mechanisms.
    // Owned models include ordinary drops and late variants. No separate save flags.
    // Check ownership, not a separate flag, so migrated profiles get the same guarantee.
    if (Elite)
    {
        constexpr int32 Starters[]={128,129,130,131,152,153,154,155};
        for (int32 First:Starters)
        {
            if (Gun(First).Unlock>Level) continue;
            const int32 Model=Gun(First).Model;
            if (!Owned.ContainsByPredicate([Model](int32 Id){return UFluxSave::Gun(Id).Model==Model;}))
            {
                Pool.Reset();
                Pool.Add(First);
                Guaranteed=First;
                break;
            }
        }
    }
    LastWasNew=Pool.Num()>0 && (Owned.Num()==2 || (Elite && Pool.Num()==1) || RNG.FRand()<(Elite?.85f:.67f));
    int32 Pick=LastWasNew ? Pool[RNG.RandRange(0,Pool.Num()-1)] :
        RNG.FRand()<.15f ? Equipped : Owned[RNG.RandRange(0,Owned.Num()-1)];
    // Draw stock selection first so an order never rerolls quality.
    if (Elite && Requests.Pending>=0) Requests.Route(*this,Pool.Num(),Guaranteed,Pick,LastWasNew);
    // Replace only an unclaimed new-item draw, after compulsory families,
    // reservations and focus. Never turn a duplicate into a discovery.
    if(Elite && LastWasNew && Guaranteed==INDEX_NONE && !Requests.JustFilled)
    {
        const auto FirstMissing=[this,&HaveModel](int32 From,int32 Until,int32 Step)
        {
            for(int32 First=From;First<Until;First+=Step)
            {
                if(Gun(First).Unlock>Level)continue;
                const int32 Family=Gun(First).Model;
                if(!HaveModel[Family])
                    return First;
            }
            return int32(INDEX_NONE);
        };
        int32 Missing=FirstMissing(KilnGrowth::First,KilnGrowth::End,KilnGrowth::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(Glassworks::First,Glassworks::End,Glassworks::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(StarKit::First,StarKit::End,StarKit::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(BrassBook::First,BrassBook::End,BrassBook::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(AuroraBook::First,AuroraBook::End,AuroraBook::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(AfterstormBook::First,AfterstormBook::End,AfterstormBook::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(Highwater::First,Highwater::End,Highwater::Variants);
        if(Missing==INDEX_NONE)Missing=FirstMissing(Archipelago::First,Archipelago::End,Archipelago::Variants);
        constexpr int32 BreakAt=Arsenal::First+Arsenal::Wide;
        if(Missing==INDEX_NONE)Missing=FirstMissing(Arsenal::First,BreakAt,9);
        if(Missing==INDEX_NONE)Missing=FirstMissing(BreakAt,Arsenal::Tide,8);
        constexpr int32 TideBreak=Arsenal::Tide+Arsenal::TideRows*9;
        if(Missing==INDEX_NONE)Missing=FirstMissing(Arsenal::Tide,TideBreak,9);
        if(Missing==INDEX_NONE)Missing=FirstMissing(TideBreak,Arsenal::End,8);
        if(Missing!=INDEX_NONE)Pick=Missing;
    }
    // Prefer a new mechanism from the drawn atelier. The older family
    // guarantees below keep priority when one of their slots comes due.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&Arsenal::Gun(Pick)&&Arsenal::Discovery(LootSerial)){
        const int32 House=Arsenal::Rule(Pick).House;
        const int32 Start=Arsenal::HouseStart[House];
        const int32 Size=Arsenal::HouseStart[House+1]-Start;
        for(int32 Offset=0;Offset<Size;++Offset){
            const int32 Row=Start+(Arsenal::Family(Pick)-Start+Offset)%Size;
            const int32 Id=Arsenal::FirstIn(Row);
            if(!HaveModel[Row+Arsenal::FirstModel]&&CanFind(Id)){Pick=Id;break;}
        }
    }
    // One in three ordinary stock positions can introduce a missing element.
    // Only a new-gun result qualifies. Never disturb elite orders or focus.
    if(!Elite && LastWasNew && LootSerial%3==0)
    {
        for(int32 I=StarKit::First;I<StarKit::End;I+=StarKit::Variants)
        {
            if(Gun(I).Unlock>Level)break;
            const int32 Model=Gun(I).Model;
            if(!Owned.ContainsByPredicate([Model](int32 Id){return UFluxSave::Gun(Id).Model==Model;})){Pick=I;break;}
        }
    }
    // A separate ordinary discovery cadence never preempts an elite request,
    // a duplicate, the starter order, or a reserved Lodestar position.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&BrassBook::Reserve(LootSerial)){
        for(int F=0;F<BrassBook::Models;++F){
            const int I=BrassBook::Start(F);
            if(Gun(I).Unlock>Level)break;
            if(!Owned.ContainsByPredicate([F](int Id){return BrassBook::Family(Id)==F;})){Pick=I;break;}
        }
    }
    // Separate discovery positions leave the earlier elemental and belt guarantees intact.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&(LootSerial%15==2||LootSerial%15==7||LootSerial%15==13)){
        for(int First=AuroraBook::First;First<AuroraBook::End;First+=AuroraBook::Variants){
            if(!CanFind(First))break;
            const int Model=Gun(First).Model;
            if(!Owned.ContainsByPredicate([Model](int Id){return Gun(Id).Model==Model;})){Pick=First;break;}
        }
    }
    // Two slots per fifteen keep these families discoverable without
    // pre-empting older reservations. Palisade opens before Crosstie.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&(LootSerial%15==4||LootSerial%15==14)){
        for(int Family:{0,1,3,2}){
            const int I=AfterstormBook::First+Family*AfterstormBook::Variants;
            if(!CanFind(I))continue;
            if(!Owned.ContainsByPredicate([Family](int Id){return AfterstormBook::Family(Id)==Family;})){Pick=I;break;}
        }
    }
    // Only new discoveries can fill a Highwater family gap. The fifth and
    // tenth positions are distinct from all older ordinary reservations.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&Highwater::Reserve(LootSerial)){
        for(int I=Highwater::First;I<Highwater::End;I+=Highwater::Variants){
            if(!CanFind(I))continue;
            const int Model=Gun(I).Model;
            if(!Owned.ContainsByPredicate([Model](int Id){return Gun(Id).Model==Model;})){Pick=I;break;}
        }
    }
    // The eighth position never overlaps the earlier family cadences.
    // Only an existing, non-elite new item may introduce a missing model.
    if(!Elite&&LastWasNew&&Owned.Num()>2&&Archipelago::Reserve(LootSerial)){
        for(int I=Archipelago::First;I<Archipelago::End;I+=Archipelago::Variants){
            if(!CanFind(I))continue;
            const int Model=Gun(I).Model;
            if(!Owned.ContainsByPredicate([Model](int Id){return Gun(Id).Model==Model;})){Pick=I;break;}
        }
    }
    if(!CanFind(Pick))return INDEX_NONE;
    const int PriorAlloy=Alloy;
    if (LastWasNew) Owned.Add(Pick);
    else
    {
        GrantAlloy(Elite?8:3);
        if (FocusGun>=0 && Owned.Contains(FocusGun) && ++FocusProgress>=3)
        {
            Pick=FocusGun;
            FocusProgress=0;
        }
    }
    FFluxRoll& R=Rolls[Pick];
    const int32 PreviousQuality=R.Quality,PreviousFirst=R.FirstValue,PreviousSecond=R.SecondValue;
    LastCaseDrop=Pick;LastCaseA=R.FirstValue;LastCaseB=R.SecondValue;LastCaseGrade=R.Quality;
    LastCaseXP=GunXP[Pick];LastCaseAlloy=Alloy-PriorAlloy;
    const int32 Chance=RNG.RandRange(0,99)+(Elite?17:0)+FMath::Min(30,Level/2);
    const int32 Quality=Level>=900&&Chance>=146?11:Level>=750&&Chance>=145?10:Level>=500 && Chance>=144?9:Level>=300 && Chance>=139?8:Level>=180 && Chance>=129?7:Level>=90 && Chance>=127?6:Chance>=125?5:Chance>=109?4:Chance>=88?3:Chance>=62?2:Chance>=30?1:0;
    const int32 Floor=AuroraBook::Zone(Pick)>=0&&JourneyId==1?2:Gun(Pick).Unlock>=650?9:Gun(Pick).Unlock>=420?8:Gun(Pick).Unlock>=280?7:Gun(Pick).Unlock>=200?6:Gun(Pick).Unlock>=130?5:Gun(Pick).Unlock>=58?4:Gun(Pick).Unlock>=30?3:Elite?2:0;
    // Use the normal order, focus and duplicate routing. Apply the court minimum
    // before trait ceilings and the Vault receipt, never as an after-the-fact reroll.
    const int32 CourtFloor=JourneyId!=1||!Elite?0:Source==VaultTrail::ESource::Suncrest?4:
        Source==VaultTrail::ESource::MoonCourt?3:0;
    const bool Hunt=Source==VaultTrail::ESource::Furnaceback||Source==VaultTrail::ESource::Rayvolt;
    // The single chapter-ending Warden roll receives the optional two-stamp minimum.
    // This raises neither the Chapter bonus roll nor the Keep contract roll.
    const int32 WindCap=Elite&&Source==VaultTrail::ESource::Warden&&BossFloor>4&&
        Prizewind::Milestone(*this)?Prizewind::Floor(Level,2):4;
    const int32 PactFloor=Elite&&(Source==VaultTrail::ESource::Warden||Hunt)?FMath::Clamp(BossFloor,0,Hunt?(JourneyId==1&&Wave>=128?8:7):WindCap):0;
    const bool Lesson=Source==VaultTrail::ESource::Masks||Source==VaultTrail::ESource::Sliprace;
    const int32 LessonFloor=Elite&&Lesson?FMath::Clamp(BossFloor,0,JourneyId==1?6:5):0;
    R.Quality=FMath::Max3(R.Quality,Quality,FMath::Max3(Floor,CourtFloor,FMath::Max(PactFloor,LessonFloor)));
    R.ItemLevel=FMath::Max(FMath::Min(100000000,R.ItemLevel+int32(!LastWasNew)),Level);
    R.Serial=LootSerial;
    // A weapon keeps its first pair of traits forever. Future rolls only improve
    // their values, preserving both build identity and invested weapon mastery.
    if (!R.FirstValue)
    {
        R.Primary=RNG.RandRange(0,7);
        R.Secondary=(R.Primary+RNG.RandRange(1,7))%8;
    }
    const int32 Ceiling=Sounding::Cap(R.Quality,Level);
    auto Improve=[&](int32 Old){return FMath::Max(Old,FMath::Max(RNG.RandRange(2+R.Quality,Ceiling),FMath::Min(Ceiling,Old+1)));};
    R.FirstValue=Improve(R.FirstValue);
    if (R.Quality>=2) R.SecondValue=Improve(R.SecondValue);
    if (!LastWasNew && Level>=10)
    {
        const int32 XPBonus=Elite?80:40;
        GunXP[Pick]=FMath::Min(MAX_int32-XPBonus,GunXP[Pick])+XPBonus;
    }
    LastCaseXP=GunXP[Pick]-LastCaseXP;
    const int SparksBefore=Sparks;
    TempestDrop(!LastWasNew && R.Quality==PreviousQuality && R.FirstValue==PreviousFirst && R.SecondValue==PreviousSecond);
    if(Elite&&Source==VaultTrail::ESource::Normal)Source=VaultTrail::ESource::Elite;
    const bool Cleared=Source==VaultTrail::ESource::Sector||Source==VaultTrail::ESource::Chapter;
    VaultTrail::FEntry Receipt{Pick,Cleared&&Wave>1?Wave-1:Wave,Source,LastWasNew,Requests.JustFilled,
        PreviousQuality,R.Quality,PreviousFirst,PreviousSecond,R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),
        LastCaseXP,LastCaseAlloy,Sparks-SparksBefore};
    Receipt.RollNo=LootSerial;
    FluxLootLens::Share(*this,Receipt);
    Findings.Push(Receipt);
    DryKills=0;
    return Pick;
}

int32 UFluxSave::BrassNext(int32 Id)const
{
    const int F=BrassBook::Family(Id);
    if(F<0)return INDEX_NONE;
    const int First=BrassBook::Start(F);
    for(int I=First;I<First+BrassBook::Variants;++I)if(!Owned.Contains(I))return I;
    return INDEX_NONE;
}

int32 UFluxSave::BrassDown(int32 Tagged,bool Campaign,float Now)
{
    using namespace BrassBook;
    if(!Campaign||Wave<1||Rolls.Num()!=GunCount()||GunXP.Num()!=GunCount())return INDEX_NONE;
    const int Fresh=Tagged==Equipped&&BrassBook::Gun(Tagged)&&Owned.Contains(Tagged)?
        Drill.Record(Tagged,Wave,BrassPaid,BrassBank,Now):-1;
    if(Fresh<0&&!BrassBank)return INDEX_NONE;
    // One receipt per down. An earlier, earned level gate can open even
    // while another gun is equipped, but can never spawn an unearned card.
    for(int Pass=0;Pass<=Models;++Pass)
    {
        const int F=Pass?Pass-1:Fresh;
        if(F<0||!(BrassBank&Bit(F))||(Pass&&F==Fresh))continue;
        const int FirstId=Start(F);
        const int Id=BrassNext(FirstId);
        if(Id<0)
        {
            BrassBank&=~Bit(F);
            // A completed shelf trains its tagged weapon. Never pay XP
            // for a repaired stale card, including synthetic banked bits.
            if(F==Fresh){
                const int Before=GunXP[Tagged];
                AwardMastery(120);BrassGain=GunXP[Tagged]-Before;
                BrassReceipt=Tagged;BrassStatus=3;
                return Tagged;
            }
            continue;
        }
        const auto& G=UFluxSave::Gun(Id);
        if(G.Unlock>Level){
            if(F==Fresh){BrassReceipt=Id;BrassStatus=2;return INDEX_NONE;}
            continue;
        }
        BrassBank&=~Bit(F);
        Owned.Add(Id);
        auto& R=Rolls[Id];
        const int Floor=G.Unlock>=650?9:G.Unlock>=420?8:G.Unlock>=280?7:G.Unlock>=200?6:
                        G.Unlock>=130?5:G.Unlock>=58?4:G.Unlock>=30?3:2;
        R.Quality=FMath::Max(R.Quality,Floor);
        R.ItemLevel=FMath::Max(R.ItemLevel,Level);
        R.Primary=Affix[F];
        R.Secondary=(R.Primary+1+int((uint32(CampaignSeed)^uint32(Id)*0x9e3779b9u)%7u))%8;
        R.FirstValue=FMath::Max(R.FirstValue,3+2*R.Quality);
        R.SecondValue=FMath::Max(R.SecondValue,2+2*R.Quality);
        Findings.Push({Id,Wave,VaultTrail::ESource::Drill,true,false,0,R.Quality,0,0,R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary()});
        BrassReceipt=Id;BrassStatus=1;
        return Id;
    }
    return INDEX_NONE;
}

FString UFluxSave::BrassHint(int32 Id)const
{
    const int F=BrassBook::Family(Id);
    if(F<0)return {};
    const int Next=BrassNext(Id);
    if(BrassBank&BrassBook::Bit(F))
        return Next<0?TEXT("Complete set"):FString::Printf(TEXT("Banked    %s    /    LV %d"),Gun(Next).Name,Gun(Next).Unlock);
    if(BrassPaid==Wave)return TEXT("Drill done    /    Next sector to repeat");
    if(Next<0)return FString::Printf(TEXT("%d/3 crit or tech kills    /    +120 MK XP"),Drill.Counts[F]);
    return FString::Printf(TEXT("%d/3 crit or tech kills    %s   /   LV %d"),Drill.Counts[F],Gun(Next).Name,Gun(Next).Unlock);
}

void UFluxSave::AwardMastery(int32 Amount)
{
    if (Amount <= 0) return;
    if (!GunXP.IsValidIndex(Equipped)) Normalize();
    int32& Value = GunXP[Equipped];
    Value += FMath::Min(Amount, MAX_int32 - Value);
}

int32 UFluxSave::Kill(bool Melee)
{
    if(!Melee)AwardMastery(20);
    GrantAlloy(1);
    if (Kills < MAX_int32) ++Kills;
    XP += 20;
    if (XP >= NextXP())
    {
        XP -= NextXP();
        if (Level < 100000000) ++Level;
    }
    DryKills = FMath::Min(6, DryKills + 1);
    FRandomStream RNG(int32(uint32(CampaignSeed)^uint32(Kills)*0x27d4eb2du));
    return (DryKills == 6 || RNG.FRand() < .22f) ? RollLoot(false,VaultTrail::ESource::Foe) : INDEX_NONE;
}

int32 UFluxSave::Advance()
{
    GrantAlloy(10);
    if (Wave < MAX_int32) ++Wave;
    return RollLoot(false,VaultTrail::ESource::Sector);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEclipseLootTest,"Flux.EclipseLoot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxEclipseLootTest::RunTest(const FString& Parameters)
{
    auto* P=NewObject<UFluxSave>();
    P->Hero=5;P->HeroRanks.SetNum(36);P->HeroRanks[35]=2;
    P->Owned.Add(79);P->GunXP.SetNum(80);P->GunXP[79]=1980;
    P->Rolls.SetNum(80);P->Skins.SetNum(80);P->Skins[79]=3;
    P->Rolls[79].Quality=5;P->Rolls[79].Favorite=true;
    P->WeaponRanks.Reset();P->Normalize();
    TestTrue(TEXT("Prior save keeps all old fields"),P->HeroRanks.Num()==Crew::RankSlots && P->HeroRanks[35]==2 &&
        P->Rarity(79)==5 && P->Roll(79).Favorite && P->GunLevel(79)==12 && P->Skins[79]==3 &&
        P->GunXP.Num()==Arsenal::End && P->Rolls.Num()==Arsenal::End && P->WeaponRanks.Num()==Arsenal::End*15);
    TestTrue(TEXT("New data starts neutral"),!P->Rank(45) && P->ArtPoints(79)==11 && !P->Learn(45) &&
        !P->Learn(60) && !P->Roll(79).EngravingRank && !P->Roll(79).Refinement);
    TestTrue(TEXT("New panels wrap within page"),MoveSkill(45,-1,-1)==59 && MoveForge(18,-1,-1)==26);
    TestTrue(TEXT("Training and engraving gates"),!P->Forge(0,18) && !P->Forge(0,26));
    TSet<FString> Names,Signs;
    for(int32 Id=0;Id<P->GunCount();++Id)
    {
        Names.Add(FString(P->Gun(Id).Name));Signs.Add(FString(P->SignatureName(Id)));
        P->Owned.AddUnique(Id);
        if(Id>=80 && Id<84) TestEqual(TEXT("New model order"),P->Gun(Id).Model,18+Id-80);
        if(!TestTrue(TEXT("Valid trigger pair and style"),P->ArtFamily(Id)>=0 && P->ArtFamily(Id)<3 &&
            P->Gun(Id).Unlock<=1200 && P->SpreadFor(Id)>0 && P->DPSFor(Id)>0)) return false;
    }
    TestTrue(TEXT("Unique catalog"),Names.Num()==Arsenal::End && Signs.Num()==Arsenal::End && P->Gun(127).Unlock==300);
    for(int32 Id:{80,81,82})
    {
        P->Equip(Id);
        TestEqual(TEXT("Art family by model"),P->ArtFamily(Id),Id-80);
        for(int32 Tier=2;Tier<=UFluxSave::MaxTier;++Tier)
        {
            const int32 Mk=P->TierLevel(Tier);
            P->GunXP[Id]=10*(Mk-1)*(Mk+6)-1;
            TestEqual(TEXT("Not early"),P->SignatureTier(Id),Tier-1);
            P->AwardMastery(1);
            TestEqual(TEXT("New mastery tier"),P->SignatureTier(Id),Tier);
        }
        for (int32 Col=0;Col<3;++Col)
        {
            P->Respec(45);
            TestEqual(TEXT("Per-weapon budget"),P->Points(45),15);
            TestFalse(TEXT("No skipping rows"),P->Learn(57+Col));
            for(int32 I=45;I<48;++I){P->Learn(I);P->Learn(I);}
            for(int32 I=48;I<54;++I) P->Learn(I);
            P->Learn(54+Col);
            const int32 Link=51+(Col+1)%3;
            TestTrue(TEXT("Cross-link protected"),P->Refund(Link) && !P->Learn(57+Col) && P->Learn(Link));
            const int32 Mag=P->Magazine();
            auto Probe=[&](){
                const int32 Ammo=Id==80?Mag/2:Mag-1;
                return P->HitBonus(true,true,true,Id==82?.95f:.3f,Id==81?0.f:1.f,Id==81?400.f:Id==80?1100.f:2800.f,Ammo);
            };
            const float Before=Probe();
            TestTrue(TEXT("Family capstone applies"),P->Learn(57+Col) && Probe()>Before);
            TestTrue(TEXT("Dependent ranks refunded"),P->Refund(Link) && !P->Rank(57+Col));
            P->Learn(Link);P->Learn(57+Col);
        }
        P->CycleSpec();
        TestTrue(TEXT("Specialization independent"),P->Rank(59)==1 && P->Points(45)==1);
    }
    P->Equip(80);
    const int32 ArtMag=P->Magazine();
    P->Equip(83);
    TestTrue(TEXT("Stats use each weapon's own tree"),P->MagazineFor(80)==ArtMag && !P->Rank(59));
    P->GrantAlloy(10000);
    P->GunXP[83]=100000;
    const float Base=P->Damage();
    for(int32 I=0;I<10;++I) TestTrue(TEXT("Endgame refine"),P->Forge(83,25));
    TestTrue(TEXT("Refinement cap and cost"),!P->Forge(83,25) && P->Alloy==7525 &&
        FMath::IsNearlyEqual(P->Damage()/Base,1.15f,.0001f));
    for (int32 I=0;I<7;++I) TestTrue(TEXT("Rarity path"),P->Forge(83,8));
    P->GunXP[83]=30000;
    TestTrue(TEXT("Eclipse promotion below MK 60"),P->Rarity(83)==7 && !P->Forge(83,8) && P->Alloy==5450);
    P->GunXP[83]=100000;
    TestFalse(TEXT("Cannot deepen empty engraving"),P->Forge(83,24));
    TestTrue(TEXT("First engraving"),P->Forge(83,18));
    for(int32 I=0;I<4;++I) TestTrue(TEXT("Deepen"),P->Forge(83,24));
    TestTrue(TEXT("Engraving grade and cap"),P->EngravingPower(83)==20 && !P->Forge(83,24) && P->Alloy==4600);
    for(int32 Row=19;Row<24;++Row) TestTrue(TEXT("Free swap keeps rank"),P->Forge(83,Row) &&
        P->Roll(83).EngravingRank==5 && P->Alloy==4600);
    const float BeforeShatter=P->HitBonus(true,false,true,.9f,0,900,1);
    P->Forge(83,20);
    TestTrue(TEXT("Shatter only on stunned headshots"),FMath::IsNearlyEqual(BeforeShatter-
        P->HitBonus(true,false,true,.9f,0,900,1),.4f,.0001f));
    P->AwardPrecision(false,1600);P->AwardPrecision(true,2500);P->AwardPrecision(true,2501);
    TestEqual(TEXT("Precision distance boundaries"),P->Roll(83).PrecisionXP,5);
    const float BeforeRange=P->HitBonus(false,false,false,.5f,1,2600,0);
    for(int32 I=0;I<1700;++I) P->AwardPrecision(true,2700);
    TestTrue(TEXT("Distance track cap"),P->PrecisionRank(83)==10 && P->Roll(83).PrecisionXP==5000 &&
        FMath::IsNearlyEqual(P->HitBonus(false,false,false,.5f,1,2600,0)-BeforeRange,.2f,.0001f));
    TestTrue(TEXT("Masterclass training"),P->Forge(83,26) && P->GunXP[83]==101200);
    P->Hero=7;P->HeroRanks[47]=2;
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(P,Bytes)) return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Decode Eclipse profile"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("Full weapon build persists"),Copy->Hero==7 && Copy->HeroRanks[47]==2 &&
        Copy->WeaponRanks==P->WeaponRanks && Copy->Rarity(83)==7 && Copy->Roll(83).EngravingRank==5 &&
        Copy->Roll(83).Engraving==3 && Copy->Roll(83).Refinement==10 && Copy->PrecisionRank(83)==10);
    Copy->WeaponRanks.Init(255,Arsenal::End*15);Copy->Rolls[83].Engraving=999;Copy->Rolls[83].Quality=99;
    Copy->Normalize();
    TestTrue(TEXT("Reject excess ranks"),Copy->Points(45)>=0 && Copy->Rarity(83)==11 && Copy->Roll(83).Engraving<=6);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxProgressTest, "Flux.Progression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxProgressTest::RunTest(const FString& Parameters)
{
    UFluxSave* P = NewObject<UFluxSave>();
    TestEqual(TEXT("Two starter weapons"), P->Owned.Num(), 2);
    TestFalse(TEXT("Cannot equip a locked weapon"), P->Equip(2));
    P->Cycle(-1);
    TestEqual(TEXT("Backwards wrap"), P->Equipped, 1);
    P->Cycle(1);
    TestEqual(TEXT("Forwards wrap"), P->Equipped, 0);
    const float StarterDamage = P->Damage();
    for (int32 I = 0; I < 4; ++I) P->Kill();
    TestEqual(TEXT("First promotion"), P->GunLevel(0), 2);
    TestEqual(TEXT("Weapon XP stays separate"), P->GunLevel(1), 1);
    TestTrue(TEXT("Mastery increases damage"), P->Damage() > StarterDamage);
    TestTrue(TEXT("Mastery reduces reload"), P->ReloadTime() < P->Gun().Reload);
    TestEqual(TEXT("Next mastery threshold"), P->GunNextXP(0), 180);
    for (int32 I = 4; I < 13; ++I) P->Kill();
    TestEqual(TEXT("Operator promotion trails early weapon mastery"), P->Level, 1);
    for (int32 I = 13; I < 16; ++I) P->Kill();
    TestEqual(TEXT("Operator reached level two"), P->Level, 2);
    TestEqual(TEXT("Surplus XP carried over"), P->XP, 40);
    TestTrue(TEXT("Magazine increased"), P->Magazine() > P->Gun().Mag);
    const float BaseHP = P->MaxHP();
    const float GunnerDamage = P->Damage();
    P->CycleSpec();
    TestTrue(TEXT("Medic trades firepower for HP"), P->MaxHP() > BaseHP && P->Damage() < GunnerDamage);
    P->CycleSpec();
    TestTrue(TEXT("Arcanist regenerates spells faster"), P->Cooldown() < 1.f);

    for (int32 I = 0; I < 400; ++I)
    {
        const int32 Before = P->Owned.Num();
        const int32 Prize = P->Kill();
        if (Prize != INDEX_NONE)
        {
            TestTrue(TEXT("New weapon eligible"), P->Gun(Prize).Unlock <= P->Level);
            TestTrue(TEXT("New drop or upgrade"), P->Owned.Contains(Prize) &&
                (P->Owned.Num()==Before+1 || P->Owned.Num()==Before));
        }
        if (I % 10 == 9) P->Advance();
    }
    TestEqual(TEXT("Wave persisted through progression"), P->Wave, 41);
    P->Level=1200;
    for(int32 I=0; I<2*P->GunCount() && P->Owned.Num()<P->GunCount(); ++I) P->RollLoot(true);
    TestEqual(TEXT("Full armory"), P->Owned.Num(), P->GunCount());
    TestTrue(TEXT("Sector upgrades continue"), P->Advance()>=0);
    TestEqual(TEXT("No duplicate rows"), P->Owned.Num(), P->GunCount());
    for (int32 Id = 0; Id < P->GunCount(); ++Id)
    {
        TestTrue(TEXT("Each unique weapon is usable"), P->Equip(Id));
        TestTrue(TEXT("Valid weapon values"), P->Magazine() > 0 && P->ReloadTime() > 0.f &&
            P->Damage() > 0.f && P->Gun().Interval > 0.f && P->Gun().Pellets >= 1);
    }
    // Exercise Unreal's actual serializer without touching either player slot.
    P->CampaignSeed = 192837;
    P->BossKills = 4;
    P->LastRewardedBossWave = 16;
    P->EliteRewardWave = 39;
    P->Relic = 3;
    const int32 OldXP = P->XP, OldKills = P->Kills, OldMastery = P->GunXP[P->Equipped], OtherXP=P->GunXP[1];
    P->AwardMastery(120);
    P->AwardMastery(-120);
    TestEqual(TEXT("Bonus applies only positive mastery"), P->GunXP[P->Equipped], OldMastery+120);
    TestTrue(TEXT("Bonus does not award operator XP or kills"), P->XP==OldXP && P->Kills==OldKills);
    TestEqual(TEXT("Other gun unaffected by bonus"), P->GunXP[1], OtherXP);
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Save to memory"), UGameplayStatics::SaveGameToMemory(P, Bytes))) return false;
    UFluxSave* Restored = Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Restored profile"), Restored)) return false;
    TestTrue(TEXT("All inventory and ranks survived"), P->Owned == Restored->Owned && P->GunXP == Restored->GunXP);
    TestTrue(TEXT("All operator stats survived"), P->Level == Restored->Level && P->XP == Restored->XP &&
        P->Kills == Restored->Kills && P->Wave == Restored->Wave && P->Spec == Restored->Spec &&
        P->Equipped == Restored->Equipped);
    TestTrue(TEXT("Campaign and rewards restored"), P->CampaignSeed == Restored->CampaignSeed &&
        P->BossKills == Restored->BossKills && P->Relic == Restored->Relic &&
        P->LastRewardedBossWave == Restored->LastRewardedBossWave && Restored->EliteRewardWave==39);
    Restored->AwardMastery(MAX_int32);
    TestEqual(TEXT("Mastery cannot overflow"), Restored->GunXP[Restored->Equipped], MAX_int32);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLootTest, "Flux.Loot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxLootTest::RunTest(const FString& Parameters)
{
    UFluxSave* P=NewObject<UFluxSave>();
    P->CampaignSeed=8817;
    P->Owned={0,1,7,18};
    P->Equipped=18;
    P->Rolls.Reset();
    P->GunXP.SetNum(20);
    P->GunXP[18]=1200;
    P->Normalize();
    TestTrue(TEXT("Legacy inventory survives"),P->Equipped==18 && P->GunXP[18]==1200 &&
        P->Owned.Num()==4 && P->Rolls.Num()==P->GunCount() && P->GunXP.Num()==P->GunCount());
    P=NewObject<UFluxSave>();
    P->CampaignSeed=757;
    int32 Last=0,Count=0;
    for (int32 I=1;I<=4800;++I)
    {
        const int32 Id=P->Kill();
        if (Id>=0)
        {
            if (!TestTrue(TEXT("Eligible and timely"),I-Last<=6 && P->Gun(Id).Unlock<=P->Level &&
                P->Roll(Id).FirstValue>0)) return false;
            Last=I;
            ++Count;
        }
    }
    // Truncated geometric waiting time with a guaranteed sixth drop.
    const double Expected=4800.*.22/(1.-FMath::Pow(.78,6.));
    AddInfo(FString::Printf(TEXT("Weapon rolls in 4800 kills: %d (expected %.1f)"),Count,Expected));
    TestTrue(TEXT("Weapon frequency with six-kill guarantee"),FMath::Abs(double(Count)-Expected)<120.);
    // Sweep the actual unlock schedule. Detect both early drops and any
    // missing families after a generous window of eligible rolls.
    int32 FinalGate=1;
    for(int32 I=0;I<P->GunCount();++I) FinalGate=FMath::Max(FinalGate,P->Gun(I).Unlock);
    if(!TestTrue(TEXT("New progression continues to level 1200"),FinalGate==1200))return false;
    int32 LastUnlock=INDEX_NONE,EndKills=0;
    for(int32 L=1;L<FinalGate;++L)EndKills+=FluxWaymark::Cost(L)/20;
    for(int32 I=4801;I<=EndKills+400;++I)
    {
        const int32 Award=P->Kill();
        if(Award!=INDEX_NONE && P->Gun(Award).Unlock>P->Level)
            return TestTrue(TEXT("Late roll respects the unlock level"),false);
        if((I%2000)==0)
            for(int32 Id=0;Id<P->GunCount();++Id)
                if(P->Gun(Id).Unlock+10<=P->Level&&!P->Owned.Contains(Id))
                    return TestTrue(TEXT("Existing and new unlocks arrive promptly"),false);
        if(I==EndKills-1 && !TestEqual(TEXT("Final unlock still locked one kill early"),P->Level,FinalGate-1))return false;
        if(I==EndKills && !TestEqual(TEXT("Final unlock level"),P->Level,FinalGate))return false;
        if(P->Owned.Num()==P->GunCount()){LastUnlock=I;break;}
    }
    TestTrue(TEXT("Full collection follows final unlock"),LastUnlock>=EndKills && LastUnlock<=EndKills+400);
    TestEqual(TEXT("Every permanent weapon collected"),P->Owned.Num(),P->GunCount());
    UE_LOG(LogTemp,Display,TEXT("Loot sweep seed=757 killsAtComplete=%d found=%d"),LastUnlock,P->Owned.Num());
    TSet<int32> TriggerPairs;
    for (int32 I=0;I<P->GunCount();++I)
    {
        const auto& Skill=FluxProgress::Signs[I];
        TriggerPairs.Add(100*Skill.First+Skill.Second);
        TestTrue(TEXT("Distinct traits on advanced guns"),P->Rarity(I)<2 ||
            (P->Roll(I).Primary!=P->Roll(I).Secondary && P->Roll(I).SecondValue>0));
        TestTrue(TEXT("Valid class and effective stats"),P->Gun(I).Model<Highwater::ModelCount &&
            P->DPSFor(I)>0 && P->SpreadFor(I)>0 && P->IntervalFor(I)>0);
    }
    TestEqual(TEXT("Every signature is distinct"),TriggerPairs.Num(),P->GunCount());
    bool FoundMythic=false;
    for(int32 I=0;I<250;++I)
    {
        const auto Old=P->Rolls;
        const auto OldXP=P->GunXP;
        const int32 Id=P->RollLoot(true);
        const auto& R=P->Roll(Id);
        if (!TestTrue(TEXT("Elite rolls never remove bonuses"),R.Quality>=2 && R.Quality>=Old[Id].Quality &&
            R.ItemLevel>Old[Id].ItemLevel && R.FirstValue>=Old[Id].FirstValue &&
            R.SecondValue>=Old[Id].SecondValue && P->GunXP[Id]>OldXP[Id])) return false;
        FoundMythic|=R.Quality>=5;
    }
    TestTrue(TEXT("Mythic prizes available late"),FoundMythic);
    for (int32 Sort=0;Sort<5;++Sort)
    {
        const int32 Cursor=MoveLoot(P,0,Sort,0,1);
        TestEqual(TEXT("Sorting preserves inventory index"),MoveLoot(P,Cursor,Sort,0,-1),0);
    }
    TestTrue(TEXT("Filter to sidearms"),P->Gun(P->Owned[MoveLoot(P,0,0,2,0)]).Model==1);
    P->Hero=1;P->HeroRanks[0]=1;P->HeroRanks[1]=2;P->HeroRanks[2]=1;P->Shards=3;
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Serialize loot"),UGameplayStatics::SaveGameToMemory(P,Bytes))) return false;
    UFluxSave* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Deserialize loot"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("Crew retained"),Copy->Hero==P->Hero && Copy->Shards==P->Shards && Copy->HeroRanks==P->HeroRanks);
    for (int32 I=0;I<P->GunCount();++I)
    {
        const auto& A=P->Roll(I);
        const auto& B=Copy->Roll(I);
        if (!TestTrue(TEXT("Complete roll restored"),A.Primary==B.Primary && A.Secondary==B.Secondary &&
            A.FirstValue==B.FirstValue && A.SecondValue==B.SecondValue && A.Serial==B.Serial &&
            A.Quality==B.Quality && A.ItemLevel==B.ItemLevel)) return false;
    }
    TestEqual(TEXT("Resume deterministic rolls"),Copy->RollLoot(true),P->RollLoot(true));
    P=NewObject<UFluxSave>();
    const float Idle=P->HitBonus(false,false,false,.5f,0,1000,3);
    const float Scoped=P->HitBonus(false,false,false,.5f,1,1000,3);
    TestTrue(TEXT("First signature condition"),Scoped>Idle && P->HitBonus(true,false,false,.5f,0,1000,3)==Idle);
    P->AwardMastery(180);
    TestTrue(TEXT("Secondary trigger at MK3"),P->SignatureTier(0)==2 && P->HitBonus(true,false,false,.5f,0,1000,3)>Idle);
    P->AwardMastery(600);
    TestEqual(TEXT("MK7 enhanced"),P->SignatureTier(0),3);
    P->AwardMastery(1200);
    TestEqual(TEXT("MK12 signature"),P->SignatureTier(0),4);
    P->AwardMastery(2960);
    TestEqual(TEXT("MK20 signature"),P->SignatureTier(0),5);
    P->AwardMastery(6840);
    TestEqual(TEXT("MK32 signature"),P->SignatureTier(0),6);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAscensionTest, "Flux.Ascension",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxAscensionTest::RunTest(const FString& Parameters)
{
    auto* P=NewObject<UFluxSave>();
    TestEqual(TEXT("New catalog size"),P->GunCount(),Arsenal::End);
    TestTrue(TEXT("Starter guns unchanged"),P->Owned.Num()==2 && P->Owned[0]==0 && P->Owned[1]==1);
    P->Level=24;
    P->HeroRanks.SetNum(18);
    P->HeroRanks[12]=1;
    P->GunXP.SetNum(48);P->Rolls.SetNum(48);
    P->Skins.Reset();P->AdvancedRanks.Reset();
    P->GunXP[47]=1980;P->Owned.Add(47);
    P->Rolls[47].Quality=4;
    P->Spec=2;P->Learn(2);
    P->Normalize();
    TestTrue(TEXT("Expand arrays without shifting ranks"),P->HeroRanks.Num()==Crew::RankSlots && P->HeroRanks[12]==1 &&
        P->GunLevel(47)==12 && P->Rarity(47)==4 && P->Rank(2)==1 && P->Skins.Num()==Arsenal::End);
    TestFalse(TEXT("Ascension gated at 24"),P->Learn(15));
    P->Level=25;
    TestTrue(TEXT("First point at 25"),P->Learn(15) && !P->Learn(16) && P->Points(15)==0);
    P->Level=26;
    TestEqual(TEXT("Next point not early"),P->Points(15),0);
    P->Level=59;
    TestEqual(TEXT("Last point at 59"),P->AscensionBudget(),18);
    TestEqual(TEXT("Skill wrap stays on page"),MoveSkill(15,-1,-1),29);
    TestEqual(TEXT("Forge wrap"),MoveForge(0,-1,-1),8);
    TestEqual(TEXT("Forge next row"),MoveForge(1,0,1),4);

    for (int32 SpecIndex=0;SpecIndex<3;++SpecIndex)
    {
        P->Spec=SpecIndex;
        for(int32 Col=0;Col<3;++Col)
        {
            P->Respec(15);
            const int32 Link=21+(Col+1)%3;
            // Two ranks in each root, one per second row, two on our own third
            // row and one fourth-row node = twelve points, but no linked skill.
            for(int32 J=15;J<18;++J){P->Learn(J);P->Learn(J);}
            for(int32 J=18;J<21;++J) P->Learn(J);
            P->Learn(21+Col);P->Learn(21+Col);P->Learn(24+Col);
            TestEqual(TEXT("Twelve points spent"),P->Points(15),6);
            TestFalse(TEXT("Cross-branch dependency"),P->Learn(27+Col));
            P->Learn(Link);
            const float Before=P->HitBonus(true,true,true,SpecIndex==1 && Col==1?.7f:.2f,Col==1?0.f:1.f,
                SpecIndex==0 && Col==0?2000.f:500.f,0);
            TestTrue(TEXT("Advanced capstone reachable"),P->Learn(27+Col));
            const float After=P->HitBonus(true,true,true,SpecIndex==1 && Col==1?.7f:.2f,Col==1?0.f:1.f,
                SpecIndex==0 && Col==0?2000.f:500.f,0);
            TestTrue(TEXT("Conditional effect applies"),After>Before);
            P->Refund(Link);
            TestEqual(TEXT("Dependency refund cascade"),P->Rank(27+Col),0);
            P->Learn(Link);P->Learn(27+Col);
        }
    }
    TestEqual(TEXT("Primary tree preserved"),P->Rank(2),1);
    P->Spec=0;
    TestEqual(TEXT("Independent advanced allocations"),P->Rank(29),1);
    TestFalse(TEXT("No spending absent funds"),P->Forge(0,0));
    P->GrantAlloy(1500);
    TestFalse(TEXT("No crafting an unowned gun"),P->Forge(4,0));
    TestFalse(TEXT("No invalid operation"),P->Forge(0,27));
    const float Damage=P->Damage();
    TestTrue(TEXT("Install damage chip"),P->Forge(0,0) && P->Damage()>Damage && P->Alloy==1490);
    TestFalse(TEXT("Cannot repeat purchase"),P->Forge(0,0));
    TestFalse(TEXT("Mastery gate"),P->Forge(0,6));
    const float Delay=P->IntervalFor(0);
    TestTrue(TEXT("Free chip swap"),P->Forge(0,1) && P->IntervalFor(0)<Delay && P->Alloy==1490);
    const float Time=P->ReloadTime();
    TestTrue(TEXT("Reload chip"),P->Forge(0,2) && P->ReloadTime()<Time);
    for (int32 I=3;I<6;++I)
    {
        TestTrue(TEXT("Targeting chip"),P->Forge(0,I));
        const float Off=P->HitBonus(false,false,false,.5f,0,1000,5);
        const float On=P->HitBonus(I==3,I==4,I==5,.5f,0,1000,5);
        TestTrue(TEXT("Targeting bonus"),On>Off);
    }
    P->AwardMastery(1980);
    for (int32 I=0;I<3;++I) TestTrue(TEXT("Upgrade both slots"),P->Forge(0,6) && P->Forge(0,7));
    for (int32 I=0;I<5;++I) TestTrue(TEXT("Promote rarity"),P->Forge(0,8));
    TestEqual(TEXT("Exact Alloy debit"),P->Alloy,195);
    TestTrue(TEXT("Maxed gear protected"),!P->Forge(0,6) && !P->Forge(0,7) && !P->Forge(0,8) && P->Alloy==195);
    TestTrue(TEXT("Free reconfiguration retains upgrade"),P->Forge(0,0) && P->Roll(0).RankA==4);
    P->Hero=5;P->HeroRanks[30]=2;P->Skins[47]=4;P->StyleBits=17;P->BountyWave=1;P->Contracts=7;
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(P,Bytes)) return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Restore expansion profile"),Copy))return false;
    Copy->Normalize();
    TestTrue(TEXT("Expansion save round trip"),Copy->AdvancedRanks==P->AdvancedRanks && Copy->SkillRanks==P->SkillRanks &&
        Copy->Alloy==195 && Copy->Skins==P->Skins && Copy->StyleBits==17 && Copy->BountyWave==1 && Copy->Contracts==7 &&
        Copy->Hero==5 && Copy->HeroRanks[30]==2 && Copy->Rarity(0)==5 && Copy->Roll(0).RankA==4 &&
        Copy->Roll(0).ChipA==1 && Copy->Roll(0).RankB==4 && Copy->Roll(0).ChipB==3);
    Copy->GrantAlloy(MAX_int32);
    TestEqual(TEXT("No Alloy overflow"),Copy->Alloy,MAX_int32);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTreeTest, "Flux.Skills",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxTreeTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Cursor wraps left"), MoveSkill(0,-1,0), 2);
    TestEqual(TEXT("Cursor wraps up"), MoveSkill(0,0,-1), 12);
    TestEqual(TEXT("Cursor wraps right"), MoveSkill(14,1,0), 12);
    TestEqual(TEXT("Cursor wraps down"), MoveSkill(14,0,1), 2);
    UFluxSave* P = NewObject<UFluxSave>();
    TestFalse(TEXT("No negative skill index"), P->Learn(-1));
    TestFalse(TEXT("No invalid skill index"), P->Learn(60));
    TestTrue(TEXT("One point on spawn"), P->Learn(0));
    TestFalse(TEXT("No overspend"), P->Learn(1));
    TestTrue(TEXT("Gunner steady hand"), P->Skills().Spread < 1);
    P->CycleSpec();
    TestEqual(TEXT("Medic has a separate point"), P->Points(), 1);
    TestTrue(TEXT("Medic can invest separately"), P->Learn(0));
    TestTrue(TEXT("Only medic is active"), P->Skills().Spread==1 && P->MaxHP()>135);
    P->CycleSpec();
    TestTrue(TEXT("Arcanist can invest separately"), P->Learn(0));
    TestTrue(TEXT("Only arcanist is active"), P->Skills().NovaDamage>1 && P->MaxHP()==100);

    P->Level = 100;
    for (int32 SpecId=0;SpecId<3;++SpecId)
    {
        P->Spec=SpecId;
        for (int32 Path=0;Path<3;++Path)
        {
            P->Respec();
            TestEqual(TEXT("Capped independent budget"), P->Points(), UFluxSave::Budget);
            TestFalse(TEXT("No skipping prerequisites"), P->Learn(12+Path));
            for(int32 Id=0; Id<12; ++Id)
            {
                TestTrue(TEXT("All passive nodes reachable"), P->Learn(Id));
                if(Id==Path)
                {
                    TestTrue(TEXT("Passive rank two"), P->Learn(Id));
                    TestTrue(TEXT("Passive rank three"), P->Learn(Id));
                    TestFalse(TEXT("No overrank"), P->Learn(Id));
                }
            }
            TestTrue(TEXT("Capstone available"), P->Learn(12+Path));
            TestFalse(TEXT("Other capstone blocked"), P->Learn(12+(Path+1)%3));
            const FFluxSkills S=P->Skills();
            TestTrue(TEXT("Skill combinations yield positive combat values"),
                S.Incoming>0 && S.Interval>0 && S.Spread>0 && S.Delay>0 && S.Heal<=1 &&
                P->Magazine()>0 && P->ReloadTime()>0 && P->MaxHP()>0 && P->Damage()>0);
            TestTrue(TEXT("Root refund"), P->Refund(Path));
            TestEqual(TEXT("Capstone refunded when tier budget lost"), P->Rank(12+Path), 0);
            TestTrue(TEXT("Refund can be reversed"), P->Learn(Path));
            TestTrue(TEXT("Capstone restored"), P->Learn(12+Path));
        }
    }
    TArray<uint8> Data;
    if (!TestTrue(TEXT("Profile serialized"), UGameplayStatics::SaveGameToMemory(P,Data))) return false;
    UFluxSave* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    if (!TestNotNull(TEXT("Profile loaded"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("All three trees survive round trip"),P->SkillRanks==Copy->SkillRanks);
    TestTrue(TEXT("Free respec"),Copy->Respec());
    Copy->CycleSpec();
    TestEqual(TEXT("Respec preserves other builds"),Copy->Rank(14),1);
    Copy->SkillRanks.Reset();
    Copy->Normalize();
    TestEqual(TEXT("Pre-tree save receives budget"),Copy->Points(),UFluxSave::Budget);
    TestTrue(TEXT("Pre-tree save preserves operator"),P->Level==Copy->Level && P->Owned==Copy->Owned);
    Copy->SkillRanks.Init(MAX_int32,3*UFluxSave::Nodes);
    Copy->Normalize();
    TestEqual(TEXT("Malformed save cannot overspend"),Copy->Points(),0);
    Copy->CampaignSeed=757;
    Copy->Wave=8;
    Copy->BossKills=1;
    Copy->Normalize();
    TestTrue(TEXT("Second warden still eligible on old save"),Copy->LastRewardedBossWave < Copy->Wave);
    TestTrue(TEXT("Unclaimed elite still eligible"),Copy->EliteRewardWave < Copy->Wave);
    Copy->BossKills=2;
    Copy->Normalize();
    TestEqual(TEXT("Already claimed second warden on old save"),Copy->LastRewardedBossWave,8);
    TestEqual(TEXT("Inferred warden elite also protected"),Copy->EliteRewardWave,8);
    return true;
}
#endif
