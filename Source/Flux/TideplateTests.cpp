#include "Finish.h"
#if defined(FLUX_TIDEPLATE) && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "Continuity.h"
#include "TideplateStudio.h"
#include "BenchShowroom.h"
#include "ProceduralMeshComponent.h"
#include "IsleRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTideplateLedger,"Flux.Gunsmith.Tideplate.SlotLedger",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTideplateLedger::RunTest(const FString&)
{
    namespace T=Tideplate;
    static_assert(T::First==20&&T::Count==4&&T::Limit==24&&Enamel::End==20);
    constexpr int32 Wins[]={1,5,10,16};
    constexpr int32 Need[]={1,2,4,7};
    struct FTestShelves final:FFluxStorage
    {
        TArray<uint8> Archive[2];
        int32 Mode=0;
        int32 Journey()const override{return Mode;}
        int32 ProfileIndex()const override{return 7;}
        EFluxRead Read(int32 Bank,TArray<uint8>& Data)override{
            Data=Archive[Bank];
            return Data.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        bool Write(int32 Bank,const TArray<uint8>& Data)override{Archive[Bank]=Data;return true;}
    };
    for(int32 Mode=0;Mode<3;++Mode){
        FTestShelves Pair;Pair.Mode=Mode;
        auto Restore=[&](UFluxSave* From)->UFluxSave*{
            if(!FFluxContinuity::Store(*From,Pair))return nullptr;
            return FFluxContinuity::Load(Pair);
        };
        auto* P=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Empty memory banks"),P&&!P->ReadOnly()&&P->JourneyId==Mode))return false;
        P->CampaignSeed=67215;P->Wave=201;P->Level=100;
        const int Normal=Mode==1?20:16;
        if(!TestTrue(TEXT("Original library is still in place"),Enamel::Styles(P)==Normal&&
            P->GunCount()==1400&&Enamel::Browse(P,0,-1,0,0)==Normal-1&&
            !Enamel::Listed(P,-1)&&!Enamel::Listed(P,T::Limit)&&
            !Enamel::Owned(P,MAX_int32)&&!Enamel::Owned(P,-1)))return false;
        P->StyleBits=MAX_int32;P->Contracts=20;
        // Old saves have no plate field or enlarged bit mask. Exercise the
        // original 512-entry boundary and expansion on a real memory archive.
        P->Skins.SetNumZeroed(512);
        for(int32 Gun=0;Gun<512;++Gun)P->Skins[Gun]=Gun%12;
        auto* Old=Restore(P);
        if(!TestTrue(TEXT("512 weapon migration"),Old&&Old->Skins.Num()==1400))return false;
        for(int32 Gun=0;Gun<1400;++Gun)if(Enamel::Index(Old,Gun)!=(Gun<512?Gun%12:0))
            return TestTrue(*FString::Printf(TEXT("Legacy gun %d in mode %d"),Gun,Mode),false);
        for(int32 I=0;I<T::Count;++I){
            const int32 Id=T::First+I;
            P->BossKills=Wins[I]-1;P->Skins[I]=Id;
            if(!TestTrue(TEXT("Contracts and high style bits cannot award a Tideplate"),
                Enamel::Listed(P,Id)&&!Enamel::Owned(P,Id)&&Enamel::Index(P,I)==0&&
                Enamel::Coats[Id].Need==Wins[I]&&T::Spec(Id).Guardians==Need[I]))return false;
            ++P->BossKills;
            if(!TestTrue(TEXT("The exact milestone unlocks the style"),Enamel::Index(P,I)==Id))return false;
        }
        P->BossKills=0;
        for(int32 Seen=0;Seen<4096;++Seen){
            P->Isles.Seen=Seen;P->Isles.Captures=12;P->Isles.PaidWave=200;
            int32 Mask=0;
            for(int32 I=0;I<BrassIsles::Charts;++I)if(Seen&(1<<I))Mask|=1<<BrassIsles::King(I);
            for(int32 I=0;I<T::Count;++I){
                if(Enamel::Owned(P,T::First+I)!=(Mode==1&&(Mask&Need[I])==Need[I]))
                    return TestTrue(*FString::Printf(TEXT("Ledger seen=%d mode=%d plate=%d"),Seen,Mode,I),false);
            }
        }
        P->Isles.Captures=1;
        if(!TestTrue(TEXT("Incomplete or unpaid guardian ledger is rejected"),!Enamel::Owned(P,T::First)))return false;
        P->Isles.Seen=P->Isles.PaidWave=P->Isles.Captures=0;
        P->Bench.Loan=true;
        if(!TestTrue(TEXT("Range can preview and wear every style"),Enamel::Index(P,3)==23))return false;
        const auto* Loan=Restore(P);
        if(!TestTrue(TEXT("A temporary loan cannot become a permanent unlock"),Loan&&!Loan->Bench.Loan&&
            !Enamel::Owned(Loan,23)&&!Loan->Skins[3]&&!Enamel::Index(Loan,3)))return false;
        P->Bench.Loan=false;P->BossKills=16;
        P->Skins.Init(0,P->GunCount());
        const int32 Ammo=P->MagazineFor(0);
        const float Rate=P->DPSFor(0);
        for(int32 G=0;G<P->GunCount();++G)P->Skins[G]=T::First+(G+Mode)%T::Count;
        if(!TestTrue(TEXT("No damage, fire rate, or ammo advantage"),
            P->MagazineFor(0)==Ammo&&P->DPSFor(0)==Rate))return false;
        auto* Loaded=Restore(P);
        if(!TestTrue(TEXT("Persistent choices and character victories"),
            Loaded&&Loaded->JourneyId==Mode&&Loaded->BossKills==16&&Loaded->Skins==P->Skins))return false;
        for(int32 G=0;G<P->GunCount();++G)if(Enamel::Index(Loaded,G)!=P->Skins[G])
            return TestTrue(*FString::Printf(TEXT("Plate on gun %d in mode %d"),G,Mode),false);
        Loaded->Skins[0]=-1;Loaded->Skins[559]=T::Limit;Loaded->Skins.Last()=T::Limit;
        const auto* Clean=Restore(Loaded);
        if(!TestTrue(TEXT("Repair is localized"),Clean&&!Clean->Skins[0]&&!Clean->Skins[559]&&
            Clean->Skins[558]==P->Skins[558]&&!Clean->Skins.Last()&&Clean->Skins.Last(1)==P->Skins.Last(1)))return false;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTideplateFit,"Flux.Gunsmith.Tideplate.FitAndControls",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTideplateFit::RunTest(const FString&)
{
    namespace T=Tideplate;
    auto* P=NewObject<UFluxSave>();
    TSet<int32> Models;
    for(int32 G=0;G<P->GunCount();++G){
        const int32 Model=P->Gun(G).Model;
        Models.Add(Model);
        const FString Name=Enamel::Model(Model);
        for(int32 I=0;I<T::Count;++I){
            const int32 Id=T::First+I;
            const auto* Seal=T::Seal(Id,Name+TEXT("_frame"));
            if(!Seal||Seal!=T::Seal(Id,Name+TEXT("_preview"))||T::Seal(Id,Name+TEXT("_mag"))||
               T::Seal(Id,Name+TEXT("_action"))||T::Seal(Id,Name+TEXT("_machined_jacket"))||
               T::Seal(Enamel::End-1,Name+TEXT("_frame"))||T::Seal(T::Limit,Name+TEXT("_preview")))
                return TestTrue(*FString::Printf(TEXT("Wrong mounting surface %s, %d"),*Name,Id),false);
        }
    }
    if(!TestTrue(TEXT("All receiver families, collector and chased surfaces"),
        Models.Num()==168&&T::Seal(20,TEXT("tapper_breaksong_frame"))&&
        T::Seal(21,TEXT("tine_twinflash_preview"))&&T::Seal(22,TEXT("longspur_northglass_frame"))&&
        !T::Seal(23,TEXT("unknown_frame"))))return false;
    const auto Few=VictoryMantles::History(1,1,2,1,256);
    for(int32 I=0;I<T::Count;++I){
        const int32 Id=T::First+I;
        const auto Card=T::Tile(I);
        const auto Row=BenchLayout::Skin(I,T::Count);
        if(!TestTrue(TEXT("Preview, page toggle and back leave the equipped paint available"),
            T::Switch(3,Id)==Id&&T::Switch(Id,3)==3&&T::Switch(Id,Id)==0&&
            Enamel::Browse(P,Id,0,0,1)==T::First+(I+1)%4&&Enamel::Browse(P,Id,0,-1,0)==T::First+(I+3)%4&&
            Card.Has(Card.Center(),628)&&Card.X+Card.W<=1230&&Card.Y+Card.H<=700&&
            Row.Y+Row.H<251&&!T::Apply.Has(Card.Center(),628)&&
            !T::BenchShift.Has(Row.Center(),Row.Y+2)&&!T::StudioShift.Has(Card.Center(),628)))return false;
    }
    if(!TestTrue(TEXT("Unlocked cycling and reduced motion"),T::OwnedStep(Few,20,1)==22&&T::OwnedStep(Few,20,-1)==22&&
        T::OwnedStep(Few,22,1)==20&&!T::Light(false,100)&&!T::Light(true,25)&&T::Light(true,50)==50))return false;
    // A forged or truncated tag cannot exempt triangles from the matching
    // routine used when fitting an optic instead of the factory sights.
    auto* Receiver=NewObject<UProceduralMeshComponent>();
    FProcMeshSection Part;
    Part.ProcVertexBuffer.SetNum(6);Part.bEnableCollision=false;
    for(uint32 I=0;I<6;++I){
        Part.ProcVertexBuffer[I].Position=FVector(1.,1.,0.);
        Part.SectionLocalBox+=Part.ProcVertexBuffer[I].Position;
        Part.ProcVertexBuffer[I].UV3=FVector2D(-4120.,1.);
        Part.ProcIndexBuffer.Add(I);
    }
    Receiver->SetProcMeshSection(0,Part);Receiver->SetProcMeshSection(1,Part);
    return TestTrue(TEXT("Only complete seal pairs are recognized"),T::ReceiverSections(*Receiver)==2);
}
#endif
