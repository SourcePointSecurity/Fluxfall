#if WITH_DEV_AUTOMATION_TESTS
#include "Hero.h"
#include "CrewPanel.h"
#include "OperatorModels.h"
#include "AfterimageRig.h"
#include "OperatorShapes.h"
#include "OperatorFollow.h"
#include "Loadout.h"
#include "WardrobeRules.h"
#include "PathTree.h"
#include "FluxShapeData.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOperatorPersistence,"Flux.Operators48.Progression",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOperatorPersistence::RunTest(const FString&)
{
    namespace R=OperatorRules;
    namespace W=FluxWardrobe;
    static_assert(Crew::Count==60&&Crew::Count==SlipPaths::Heroes);
    // Repeat the same persistence check on a fully populated 48-pilot profile.
    {
        constexpr int32 Legacy=48;
        auto* Old=NewObject<UFluxSave>(GetTransientPackage());
        Old->Level=46;Old->Wave=6;Old->Shards=Old->BossKills=9;Old->CampaignSeed=757;
        Old->Hero=Crew::Myra;
        Old->HeroRanks.Init(0,Legacy*Crew::Nodes);
        Old->HeroChoices.Init(0,Legacy*Crew::Rows);
        Old->HeroPaths.Init(0,Legacy);
        Old->OutfitIds.Init(0,Legacy);
        for(int32 H=0;H<Legacy;++H)
        {
            Old->HeroRanks[H*Crew::Nodes]=1+H%2;
            Old->HeroChoices[H*Crew::Rows+2]=2-H%2;
            Old->HeroPaths[H]=SlipPaths::Suggest(H,H%2,Old->Level);
            Old->OutfitIds[H]=H%FluxWardrobe::Count;
        }
        TArray<uint8> Bytes;
        if(!TestTrue(TEXT("Save 48-pilot profile in memory"),UGameplayStatics::SaveGameToMemory(Old,Bytes)))return false;
        auto* P=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!TestNotNull(TEXT("Reload 48-pilot profile"),P))return false;
        P->Normalize();
        if(!TestTrue(TEXT("48 to 60 adds exactly 12 neutral rows"),P->Hero==Crew::Myra&&
            P->HeroRanks.Num()==Crew::RankSlots&&P->HeroChoices.Num()==Crew::ChoiceSlots&&
            P->HeroPaths.Num()==Crew::Count&&P->OutfitIds.Num()==Crew::Count))return false;
        int32 Errors=0;
        for(int32 H=0;H<Crew::Count;++H)
        {
            for(int32 J=0;J<Crew::Nodes;++J)
            {
                const int32 N=H*Crew::Nodes+J;
                Errors+=int32(P->HeroRanks[N]!=(H<Legacy?Old->HeroRanks[N]:0));
            }
            for(int32 J=0;J<Crew::Rows;++J)
            {
                const int32 N=H*Crew::Rows+J;
                Errors+=int32(P->HeroChoices[N]!=(H<Legacy?Old->HeroChoices[N]:0));
            }
            Errors+=int32(P->HeroPaths[H]!=(H<Legacy?Old->HeroPaths[H]:0));
            Errors+=int32(P->OutfitIds[H]!=(H<Legacy?Old->OutfitIds[H]:0));
        }
        TestEqual(TEXT("No save data crosses pilot rows"),Errors,0);
    }
    // Create the storage layout of a campaign at the end of the previous
    // roster. Load and normalize into the new slots without writing a file.
    auto* Old=NewObject<UFluxSave>(GetTransientPackage());
    Old->Level=46;Old->Wave=3;Old->Shards=Old->BossKills=9;Old->CampaignSeed=757;
    Old->Hero=Crew::Kest;
    Old->HeroRanks.Init(0,R::First*Crew::Nodes);
    Old->HeroChoices.Init(0,R::First*Crew::Rows);
    Old->HeroPaths.Init(0,R::First);
    Old->OutfitIds.Init(0,R::First);
    for(int H=0;H<R::First;++H)
    {
        Old->HeroRanks[H*Crew::Nodes]=1+H%2;
        Old->HeroChoices[H*Crew::Rows+2]=2-H%2;
        Old->HeroPaths[H]=SlipPaths::Suggest(H,H%2,46);
        Old->OutfitIds[H]=uint8(H%W::Count);
    }
    auto Copy=[](UFluxSave* Save)
    {
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Save,Bytes))return static_cast<UFluxSave*>(nullptr);
        auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(Restored)Restored->Normalize();
        return Restored;
    };
    auto* Profile=Copy(Old);
    if(!TestNotNull(TEXT("Legacy memory image"),Profile))return false;
    if(!TestTrue(TEXT("All 60 allocations"),Profile->Hero==Crew::Kest&&Profile->HeroRanks.Num()==Crew::RankSlots&&
        Profile->HeroChoices.Num()==Crew::ChoiceSlots&&Profile->HeroPaths.Num()==Crew::Count&&Profile->OutfitIds.Num()==Crew::Count))return false;
    for(int H=0;H<R::First;++H)
    {
        const auto Preview=Crew::Preview(*Profile,H);
        TestTrue(TEXT("Each pre-existing operator retains rank, mode, path and outfit"),
            Preview.Hero==H&&Preview.Rank(0)==1+H%2&&Preview.Mode==2-H%2&&
            Profile->HeroPaths[H]==Old->HeroPaths[H]&&Profile->OutfitIds[H]==Old->OutfitIds[H]);
    }
    TSet<FString> Names,Powers,Nodes,Branches;
    TSet<int32> Pairs;
    for(int H=0;H<Crew::Count;++H)
    {
        Names.Add(Crew::Name(H));
        Powers.Add(Crew::Power(H));
        if(!R::Valid(H))continue;
        Profile->Hero=H;
        if(!TestTrue(TEXT("Empty new slot"),!Profile->HeroPaths[H]&&!W::Read(Profile->OutfitIds,H)&&
            Crew::Points(Profile)==9&&!Crew::Learn(Profile,5)&&!Crew::Build(Profile).Mode))return false;
        for(int N:{0,1,2,3,4,5,2,3,4})if(!TestTrue(TEXT("Legal rank"),Crew::Learn(Profile,N)))return false;
        TestFalse(TEXT("No overspend"),Crew::Learn(Profile,0));
        for(int N:{0,3,4})TestTrue(TEXT("First style selection"),Crew::Select(Profile,N));
        const auto Initial=Crew::Build(Profile);
        Crew::Select(Profile,5);
        const auto Alternate=Crew::Build(Profile);
        TestTrue(TEXT("Immutable activation and alternate"),Initial.Resource==1&&Initial.Stance==2&&Initial.Mode==1&&
            Alternate.Mode==2&&R::Style(H,1)!=R::Style(H,2)&&Initial.Pulses()>=2&&Initial.Duration>0);
        for(int N=0;N<Crew::Nodes;++N)
        {
            Nodes.Add(Crew::Talent(H,N));
            TestTrue(TEXT("Named rank and effect"),*Crew::Talent(H,N)&&!Crew::TrainingEffect(Alternate,N).IsEmpty());
        }
        for(int Side=0;Side<2;++Side)
        {
            const int Code=SlipPaths::Suggest(H,Side,Profile->Level);
            const auto Route=OperatorFollow::Spec(H,Side!=0);
            Pairs.Add(int(Route.Shape)*16+int(Route.Bonus));
            Branches.Add(SlipPaths::ActionName(H,Code));
            const auto Plan=CrewPairings::Deck[H][Side];
            const auto Full=CrewPairings::Suggest(Plan,Filigree::Full,0);
            TestTrue(TEXT("Both advised jewelry sets are attainable"),CrewPairings::Match(Plan,Full.After)==2);
        }
        Profile->HeroPaths[H]=SlipPaths::Suggest(H,H%2,Profile->Level);
        W::Equip(Profile->OutfitIds,H,1+H%6);
        const auto Draft=FLoadoutRules::Capture(*Profile,0);
        const int Held=Profile->HeroPaths[H];
        Crew::Reset(Profile);
        Profile->HeroPaths[H]=0;
        Profile->Hero=Crew::Kest;
        FString Why;
        const auto* Preview=FLoadoutRules::Preview(*Profile,Draft,Why);
        if(!TestTrue(TEXT("Preview leaves current pilot alone"),Preview&&Preview->Hero==H&&Profile->Hero==Crew::Kest))return false;
        if(!TestTrue(TEXT("Preset restores this operator and path"),FLoadoutRules::Commit(*Profile,Draft,Why)&&
            Profile->Hero==H&&Profile->HeroPaths[H]==Held&&FLoadoutRules::Same(Draft,FLoadoutRules::Capture(*Profile,0))))return false;
    }
    TestTrue(TEXT("No overlapping operator names, powers, training ranks or actions"),
        Names.Num()==Crew::Count&&Powers.Num()==Crew::Count&&Nodes.Num()==R::Total*Crew::Nodes&&
        Branches.Num()==2*R::Total&&Pairs.Num()==Branches.Num());
    Profile->Presets={FLoadoutRules::Capture(*Profile,0)};
    auto* Final=Copy(Profile);
    if(!TestNotNull(TEXT("Expanded memory image"),Final))return false;
    TestTrue(TEXT("Expanded rows survive reload"),Final->Hero==Crew::Yara&&Final->HeroChoices==Profile->HeroChoices&&
        Final->HeroPaths==Profile->HeroPaths&&Final->HeroRanks==Profile->HeroRanks&&Final->OutfitIds==Profile->OutfitIds&&
        Final->Presets.Num()>0&&Final->Presets[0].Hero==Crew::Yara);
    Final->Hero=100;Final->HeroChoices[3*R::First+2]=-6;
    Final->HeroRanks[R::First*6]=0;Final->HeroRanks[R::First*6+2]=2;
    Final->HeroPaths[R::First]=0x7fff;Final->OutfitIds[R::First]=255;
    Final->Normalize();
    TestTrue(TEXT("Malformed rows cannot grant paths or ranks"),Final->Hero==Crew::Yara&&
        !Final->HeroChoices[3*R::First+2]&&!Final->HeroRanks[R::First*6+2]&&
        !Final->HeroPaths[R::First]&&!Final->OutfitIds[R::First]&&Final->HeroPaths[Crew::Kest]==Old->HeroPaths[Crew::Kest]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOperatorModels,"Flux.Operators48.Geometry",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOperatorModels::RunTest(const FString&)
{
    using namespace Afterimage;
    TSet<FString> Keys;
    for(int H=OperatorRules::First;H<=OperatorRules::Last;++H)
    {
        const FString Label=FString(Crew::Name(H)).ToLower();
        if(!TestTrue(TEXT("Torso and head mapping"),Available(H)&&FString(Mesh(H,Body))==FString(TEXT("deck_"))+Label&&
            FString(Mesh(H,Head))==Label+TEXT("_head")))return false;
        for(int J=0;J<21;++J)
        {
            const FString Part=OperatorModels::Key(H,J);
            if(!TestTrue(TEXT("Piece routing"),!Part.IsEmpty()&&(J>=JointCount||Part==Mesh(H,J))&&
                (J==20||OperatorModels::ModelId(Part)==H)))return false;
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Part+TEXT(".tri"));
            FString Data;
            FluxShapeData::FParts Sections;
            if(!TestTrue(*Part,FFileHelper::LoadFileToString(Data,*Path)&&
                FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Sections)&&Sections.Num()>1))return false;
            Keys.Add(Part);
        }
        for(int M=0;M<3;++M)
        {
            FTransform A[JointCount],B[JointCount];
            Pose(H,EMove(M),0,A);Pose(H,EMove(M),.295f,B);
            TestFalse(TEXT("Floating mechanism moves"),A[Device].Equals(B[Device],.01));
            for(int J=0;J<JointCount;++J)
                TestTrue(TEXT("Normalized transform"),!B[J].ContainsNaN()&&B[J].GetRotation().IsNormalized());
        }
    }
    TestEqual(TEXT("Every operator has 21 unique pieces"),Keys.Num(),OperatorRules::Total*21);
    return true;
}
#endif
