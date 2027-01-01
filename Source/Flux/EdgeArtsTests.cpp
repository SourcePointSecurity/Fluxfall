#include "EdgeFight.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "EdgeArtsProof.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEdgeArtsStudy,"Flux.Melee.EdgeArts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEdgeArtsStudy::RunTest(const FString&)
{
    EdgeArts::Audit::FTally T;
    if(const char* Error=EdgeArts::Audit::Exercise(T))
    {
        AddError(FString(ANSI_TO_TCHAR(Error)));
        return false;
    }
    TestEqual(TEXT("All weapon variants"),T.Weapons,360);
    TestEqual(TEXT("Seven fork pairs per family"),T.Choices,420);
    TestEqual(TEXT("Every enabled build"),T.Active,46080);
    TestEqual(TEXT("XP boundary and repair cases"),T.Codes,6948);
    TestEqual(TEXT("Guard window cases"),T.Guarded,1080);
    TestEqual(TEXT("Hit area samples"),T.Angles,260640);
    TestEqual(TEXT("Pose samples"),T.PosesChecked,28920);
    TestEqual(TEXT("Cooldown cases"),T.Locks,2304);

    // All UObjects and serialization stay in memory, even on a real player's machine.
    auto* Save=NewObject<UFluxSave>();
    Save->Normalize();
    auto& B=Save->Edges;
    if(!TestTrue(TEXT("Training exists before the first drop"),
        B.Techniques.Num()==EdgeLaw::Families&&B.Total()==EdgeLaw::Families&&B.ArtChoice(0)==0))return false;
    TestTrue(TEXT("A new pilot can change arts but cannot borrow XP"),
        B.SetArt(0,1)&&!B.SetArt(0,3)&&!B.SetArt(-1,0)&&!B.SetArt(EdgeLaw::Families,0)&&B.ArtChoice(0)==1);
    TestFalse(TEXT("Unowned blade cannot change a family's tree"),B.Recall(1,0,0));
    TestFalse(TEXT("Empty legacy slot cannot overwrite a technique"),B.Recall(-1,-1,1));
    TestTrue(TEXT("Failed recalls are atomic"),B.ArtChoice(0)==1&&B.Worn()==0);
    B.Layout=1;
    B.Repeat=false;
    for(int Family=0;Family<EdgeLaw::Families;++Family)
    {
        const int Id=Family*EdgeLaw::Variants;
        const int Route=((17*Family)&EdgeArts::Mask)|(Family%2?EdgeArts::Silent:0);
        if(!TestTrue(TEXT("Each family learns alongside existing skills"),
            B.Gain(Id,EdgeArts::Root(EdgeArts::Apex))&&B.Learn(Family,0)&&B.SetArt(Family,Route)))return false;
    }
    if(!TestTrue(TEXT("Preset holds the equipped family's disabled state"),B.Equip(84)))return false;
    const auto Original=FLoadoutRules::Capture(*Save,2);
    if(!TestTrue(TEXT("Captured route passes preset validation"),
        FLoadoutRules::Valid(Original)&&Original.EdgeId==84&&Original.EdgeRoute==B.ArtChoice(7)
        &&!EdgeArts::Enabled(Original.EdgeRoute)&&Save->Presets.IsValidIndex(2)))return false;
    Save->Presets[2]=Original;
    TArray<uint8> Record;
    if(!TestTrue(TEXT("Encode training"),UGameplayStatics::SaveGameToMemory(Save,Record)))return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Record));
    if(!TestNotNull(TEXT("Decode training"),Copy))return false;
    Copy->Normalize();
    auto& C=Copy->Edges;
    if(!TestTrue(TEXT("Mastery, point allocation, training, layout and preset survive"),
        B.XP==C.XP&&B.Forms==C.Forms&&B.Techniques==C.Techniques&&C.Worn()==84&&C.Layout==1&&!C.Repeat&&
        Copy->Presets.IsValidIndex(2)&&Copy->Presets[2].EdgeRoute==Original.EdgeRoute))return false;
    TestTrue(TEXT("Changing one fork changes a new preset"),
        C.SetArt(7,0)&&!FLoadoutRules::Same(Original,FLoadoutRules::Capture(*Copy,2)));
    auto Legacy=Original;
    Legacy.EdgeRoute=INDEX_NONE;
    TestTrue(TEXT("Legacy preset matches without claiming a route"),
        FLoadoutRules::Valid(Legacy)&&FLoadoutRules::Same(Legacy,FLoadoutRules::Capture(*Copy,2)));
    TestTrue(TEXT("Legacy recall does not undo the player's new selection"),
        C.Equip(0)&&C.Recall(Legacy.EdgeId,Legacy.EdgeCode,Legacy.EdgeRoute)&&C.Worn()==84&&!C.ArtChoice(7));
    TestTrue(TEXT("Current recall restores the saved route without touching XP"),
        C.Equip(0)&&C.Recall(Original.EdgeId,Original.EdgeCode,Original.EdgeRoute)&&C.Worn()==84&&C.XP==B.XP&&
        C.Techniques==B.Techniques);
    Copy->Presets[2].EdgeRoute=256;
    TestFalse(TEXT("Bad payload rejected before recall"),FLoadoutRules::Valid(Copy->Presets[2]));
    FLoadoutRules::Repair(*Copy);
    TestTrue(TEXT("Repair drops the broken field, preserving the rest of a build"),
        Copy->Presets[2].EdgeRoute==INDEX_NONE&&FLoadoutRules::Same(Legacy,Copy->Presets[2]));
    C.Techniques.Reset();
    C.Repair();
    TestTrue(TEXT("Missing legacy data supplies free starters and preserves spent points"),
        C.Techniques.Num()==EdgeLaw::Families&&!C.Techniques.ContainsByPredicate([](int Value){return Value!=0;})&&
        C.Forms==B.Forms&&C.XP==B.XP);
    C.Techniques.Init(255,EdgeLaw::Families+2);
    C.Techniques[2]=-64;
    C.XP[1]=EdgeArts::Root(EdgeArts::Guard)-1;
    C.Repair();
    TestTrue(TEXT("Out-of-range and locked bits do not leak between families"),
        C.Techniques.Num()==EdgeLaw::Families&&C.ArtChoice(0)==255&&C.ArtChoice(1)==129&&C.ArtChoice(2)==0&&C.ArtChoice(3)==255);
    TestTrue(TEXT("Underleveled preset rejected without equipping, respec or debit"),
        !C.Recall(12,0,3)&&C.Worn()==84&&C.ArtChoice(1)==129&&C.Skill(1)==B.Skill(1));
    return true;
}
#endif
