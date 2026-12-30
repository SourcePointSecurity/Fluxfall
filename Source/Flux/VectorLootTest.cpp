#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Finish.h"
#include "LootUI.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVectorLootTest,"Flux.VectorLoot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxVectorLootTest::RunTest(const FString& Parameters)
{
    UFluxSave* P=NewObject<UFluxSave>();
    if(!TestTrue(TEXT("Append-only IDs"),P->GunCount()==1120 && LootGroupCount()==137 &&
        FString(P->Gun(151).Name)==TEXT("Black Tide") && P->Gun(183).Unlock==410))return false;
    const TCHAR* Models[]={TEXT("recurve"),TEXT("rampart"),TEXT("dynamo"),TEXT("skipper")};
    constexpr int32 Arts[]={2,1,2,0};
    const int32 Intro[]={128,129,130,131,152,153,154,155};
    P->Level=410;
    for(int32 Id:Intro)
        if(!TestTrue(TEXT("Elite introduction order then rarity floor"),P->RollLoot(true)==Id && P->Rarity(Id)>=2))return false;
    P=NewObject<UFluxSave>();
    P->Level=410;
    P->Owned.Append({128,129,130,131,180});
    TestEqual(TEXT("Late recurve satisfies family guarantee"),P->RollLoot(true),153);
    P=NewObject<UFluxSave>();
    for(int32 Id=2;Id<184;++Id) P->Owned.Add(Id);
    for(int32 Id=152;Id<184;++Id)
    {
        const int32 F=(Id-152)%4;
        const auto& G=P->Gun(Id);
        const float Base=G.Power/(G.Interval+G.Reload/G.Mag);
        if(!TestTrue(TEXT("Model, tree, cadence, level gate"),G.Model==26+F &&
            FString(Enamel::Model(G.Model))==Models[F] && P->ArtFamily(Id)==Arts[F] &&
            G.Pellets==1 && G.Mag>=6 && G.Interval>0 && Base>145 && Base<560 &&
            (Id<156?G.Unlock==3+2*F:G.Unlock>P->Gun(Id-4).Unlock)))return false;
        P->Equip(Id);
        P->GunXP[Id]=180;
        const auto Shot=P->Offense();
        const float Ordinary=Shot.HitBonus(false,true,false,.5f,1,1100,2,false);
        const float Special=Shot.HitBonus(false,true,false,.5f,1,1100,2,true);
        const bool Secondary=((Id-152)/4)%2!=0;
        if(!TestTrue(TEXT("Only verified contact pays technique"),
            FMath::IsNearlyEqual(Special-Ordinary,.01f*P->SignaturePercent(Id,Secondary),.0001f) &&
            Ordinary==P->HitBonus(false,true,false,.5f,1,1100,2)))return false;
        P->Rolls[Id].Tuning=3;
        if(Id==152)
        {
            const float Front=P->HitBonus(false,false,false,1,0,1200,2);
            const float Rear=P->HitBonus(false,false,false,1,0,1200,2,true);
            TestTrue(TEXT("Piercing fresh target triggers Link"),FMath::IsNearlyEqual(Rear-Front,.40f,.0001f));
        }
        P->GunXP[Id]=409940;
        TestTrue(TEXT("Snapshot survives mastery and tuning changes"),P->SignatureTier(Id)==12 &&
            Shot.HitBonus(false,true,false,.5f,1,1100,2,true)==Special);
    }
    P->Equip(0);
    TestTrue(TEXT("Original weapon has no technique trigger"),
        P->HitBonus(true,true,false,1,1,1800,1)==P->HitBonus(true,true,false,1,1,1800,1,true));
    for(int32 Sort=0;Sort<5;++Sort)
        for(int32 Filter=11;Filter<=16;++Filter)
        {
            const int32 First=MoveLoot(P,-1,Sort,Filter,0);
            int32 At=First;
            TSet<int32> Seen;
            do {
                if(!P->Owned.IsValidIndex(At)||Seen.Contains(At))return false;
                const int32 Id=P->Owned[At];
                Seen.Add(At);
                if(!TestTrue(TEXT("Filtered rows stay in their group"),Filter==15?P->ArtPoints(Id)>0:
                    Filter==16?Id>=152:P->Gun(Id).Model==Filter+15))return false;
                At=MoveLoot(P,At,Sort,Filter,1);
            } while(At!=First);
            TestTrue(TEXT("Exact family size"),Filter==15 || Seen.Num()==(Filter==16?32:8));
        }
    TestTrue(TEXT("Partial page and wrap both ways"),MoveLoot(P,180,0,0,9)==183 &&
        MoveLoot(P,183,0,0,9)==0 && MoveLoot(P,4,0,0,-9)==0 && MoveLoot(P,0,0,0,-9)==183);
    TestTrue(TEXT("Empty pins fall back safely"),MoveLoot(P,0,0,17,1)==1);
    P->Forge(151,15);P->Forge(183,15);
    TestTrue(TEXT("Favorite filter preserves Owned indices"),MoveLoot(P,151,0,17,1)==183 && MoveLoot(P,183,0,17,1)==151);
    P->Forge(183,15);
    TestEqual(TEXT("Unpin reselects remaining favorite"),MoveLoot(P,183,0,17,0),151);

    // Round-trip the exact previous inventory shape, including Workshop state. No player slot.
    P=NewObject<UFluxSave>();P->Level=300;P->Owned.Add(151);P->Equip(151);
    P->AwardMastery(180);P->Skins[151]=4;P->Forge(151,15);
    auto& Existing=P->Rolls[151];
    Existing.Primary=1;Existing.Secondary=2;Existing.FirstValue=8;Existing.SecondValue=7;
    Existing.Quality=7;Existing.LearnedTraits=64;Existing.ActiveTrait=6;
    P->GunXP.SetNum(152);P->Rolls.SetNum(152);P->Skins.SetNum(152);P->WeaponRanks.SetNum(152*15);
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Encode Tempest array sizes"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Decode Tempest arrays"),Q))return false;
    Q->Normalize();
    if(!TestTrue(TEXT("Legacy arrays grow with no free guns"),Q->Owned.Num()==3 &&
        Q->GunXP.Num()==1120 && Q->Rolls.Num()==1120 && Q->Skins.Num()==1120 && Q->WeaponRanks.Num()==1120*15))return false;
    TestTrue(TEXT("Pins, active alternate, skin and mastery survive"),Q->Equipped==151 && Q->Roll(151).Favorite &&
        Q->Roll(151).EffectiveSecondary()==6 && Q->Skins[151]==4 && Q->GunXP[151]==180 &&
        Q->GunXP[183]==0 && !Q->Roll(183).Favorite && Q->Roll(183).ActiveTrait==-1);

    // The inventory UI must not consume random loot rolls or reset focus progress.
    Q->CampaignSeed=9127;Q->Level=410;Q->Kills=504;Q->FocusGun=151;Q->FocusProgress=2;
    Q->Owned.AddUnique(152);
    for(int32 I=0;I<12;++I)Q->RollLoot(I%2==0);
    Bytes.Reset();
    if(!UGameplayStatics::SaveGameToMemory(Q,Bytes))return false;
    auto* Replay=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Vector checkpoint reload"),Replay))return false;
    Replay->Normalize();
    if(!TestTrue(TEXT("First Vector family survived"),Replay->Owned.Contains(152)))return false;
    Replay->Forge(152,15);
    for(int32 I=0;I<96;++I){
        const int32 LiveId=Q->RollLoot(I%4==0),ReplayId=Replay->RollLoot(I%4==0);
        const auto& Live=Q->Roll(LiveId);
        const auto& Saved=Replay->Roll(ReplayId);
        if(!TestTrue(TEXT("Next roll, focus and mastery agree after pin and reload"),
            LiveId==ReplayId && Q->LootSerial==Replay->LootSerial &&
            Q->FocusProgress==Replay->FocusProgress && Live.Quality==Saved.Quality &&
            Live.Primary==Saved.Primary && Live.Secondary==Saved.Secondary &&
            Live.FirstValue==Saved.FirstValue && Live.SecondValue==Saved.SecondValue &&
            Q->GunXP[LiveId]==Replay->GunXP[ReplayId] && Q->Owned==Replay->Owned))return false;
    }
    TestTrue(TEXT("Favorite survives subsequent rolls"),Replay->Roll(152).Favorite);
    Replay->Owned.Append({-1,1120,152});Replay->Equipped=1120;Replay->FocusGun=1120;
    Replay->Normalize();
    TestTrue(TEXT("Invalid IDs removed without losing valid pins"),Replay->Equipped==0 &&
        Replay->FocusGun==-1 && Replay->FocusProgress==0 && Replay->Owned==Q->Owned &&
        Replay->Roll(152).Favorite && Replay->Roll(151).Favorite);
    return true;
}
#endif
