#include "KitBag.h"
#include "Field.h"
#include "BenchRules.h"
#include "FluxGlassHUD.h"
#include "LensAssembly.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKitBagStorage,"Flux.Gunsmith.KitBag",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKitBagStorage::RunTest(const FString& Parameters)
{
    auto* P=NewObject<UFluxSave>();
    auto& Bag=P->Kits;
    P->Level=90;
    P->PlateStock[0]=8;P->PlateStock[1]=4;P->PrismMask=255;
    Bag.Repair(*P);
    FString Why;
    if(!TestTrue(TEXT("Empty new slots"),Bag.Packs.Num()==8&&Bag.Packs[0].Empty()&&Bag.Packs[7].Empty()))return false;
    const auto Code=BenchRules::Set(0,BenchRules::Muzzle,1);
    if(!TestTrue(TEXT("Prepare an owned fit"),P->Bench.Fit(*P,0,Code)&&P->PrismFit(0,6)&&P->FitPlate(0,2)&&
        P->Edges.Equip(12)))return false;
    const auto Saved=FFluxGearKit::Capture(*P);
    TestTrue(TEXT("All three types can be starred"),
        Bag.Toggle(*P,FKitBagMenu::Guns,0)&&Bag.Toggle(*P,FKitBagMenu::Armor,0)&&Bag.Toggle(*P,FKitBagMenu::Melee,12));
    TestTrue(TEXT("Identical star backing to existing armory"),P->Roll(0).Favorite);
    P->Rolls[1].Favorite=true;
    P->Cycle(1);
    TestEqual(TEXT("Two stars still restrict cycling"),P->Equipped,1);
    P->Equip(0);
    for(int I=0;I<8;++I)if(!Bag.Save(*P,I,Why))return false;
    TestFalse(TEXT("No out of range slot writes"),Bag.Save(*P,8,Why));
    TestFalse(TEXT("Can't star unavailable guns"),Bag.Toggle(*P,FKitBagMenu::Guns,10));
    TestFalse(TEXT("Can't star unavailable armor"),Bag.Toggle(*P,FKitBagMenu::Armor,9));
    TestFalse(TEXT("Can't star unavailable melee"),Bag.Toggle(*P,FKitBagMenu::Melee,95));
    TestFalse(TEXT("Bad category is inert"),Bag.Toggle(*P,8,1));
    const auto Current=FFluxGearKit::Capture(*P);
    auto Changed=Saved;
    Changed.Gun=10;TestFalse(TEXT("Reject unowned gun"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Lining=3;TestFalse(TEXT("Reject invalid armor lining"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Plate=9;TestFalse(TEXT("Reject unowned armor"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Edge=95;TestFalse(TEXT("Reject unowned blade"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Fit=-1;TestFalse(TEXT("Reject malformed bench fit"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Fit=BenchRules::Set(0,0,8);TestFalse(TEXT("Reject missing bench part"),Changed.Equip(*P,Why));
    Changed=Saved;Changed.Prism=27;TestFalse(TEXT("Reject out of bounds Prism kit"),Changed.Equip(*P,Why));
    TestTrue(TEXT("Atomic rejection"),Current.Same(FFluxGearKit::Capture(*P)));
    P->Rolls[0].ItemLevel=106;P->Rolls[0].Serial=712;P->GunXP[0]=269;
    P->Edges.Tune[12]=2;P->PlateStock[0]=12;P->Alloy=323;
    P->Bench.Fit(*P,0,0);P->PrismFit(0,0);P->FitPlate(1,0);P->Edges.Equip(0);P->Equip(1);
    auto RoundTrip=[](UFluxSave* Source){
        TArray<uint8> Data;
        if(!UGameplayStatics::SaveGameToMemory(Source,Data))return static_cast<UFluxSave*>(nullptr);
        return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    };
    auto* Copy=RoundTrip(P);
    if(!TestTrue(TEXT("Serialized 8 gear kits"),Copy&&Copy->Kits.Packs.Num()==8))return false;
    Copy->Kits.Repair(*Copy);
    TestTrue(TEXT("Stars persisted"),Copy->Kits.Star(*Copy,FKitBagMenu::Guns,0)&&
        Copy->Kits.Star(*Copy,FKitBagMenu::Armor,0)&&Copy->Kits.Star(*Copy,FKitBagMenu::Melee,12));
    const auto& Gear=Copy->Kits.Packs[7];
    TestTrue(TEXT("Restores weapon, armor, blade, Prism, bench"),Gear.Equip(*Copy,Why)&&Saved.Same(FFluxGearKit::Capture(*Copy)));
    TestTrue(TEXT("Upgrades and currency survive recall"),Copy->Roll(0).ItemLevel==106&&Copy->Roll(0).Serial==712&&
        Copy->GunXP[0]==269&&Copy->Alloy==323&&Copy->PlateStock[0]==12&&Copy->Edges.Temper(12)==2);
    Copy->Kits.MeleeStars.Add(12);Copy->Kits.MeleeStars.Add(9999);Copy->Kits.ArmorStars|=1<<28;
    Copy->Kits.Packs[2].Fit=-2;Copy->Kits.Packs.Add(Saved);Copy->Kits.Repair(*Copy);
    TestTrue(TEXT("Repair bounds only, preserving intact slots"),Copy->Kits.Packs.Num()==8&&Copy->Kits.Packs[2].Empty()&&
        Copy->Kits.Packs[1].Same(Saved)&&Copy->Kits.MeleeStars.Num()==1&&Copy->Kits.ArmorStars==1);
    TestTrue(TEXT("Unstarring never deletes gear"),Copy->Kits.Toggle(*Copy,FKitBagMenu::Guns,0)&&
        Copy->Kits.Toggle(*Copy,FKitBagMenu::Armor,0)&&Copy->Kits.Toggle(*Copy,FKitBagMenu::Melee,12)&&
        Copy->Owned.Contains(0)&&Copy->PlateStock[0]==12&&Copy->Edges.Owned(12)&&Saved.Same(FFluxGearKit::Capture(*Copy)));
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxKitBagTrial(AField& F,float Before)
{
    if(!F.Test||!F.TrialMode)return;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float T){return Before<T&&F.Clock>=T;};
    auto Key=[&](FKey K,float T){
        if(At(T)||At(T+.07f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Click=[&](float T,float X,float Y){
        if(At(T)){F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;}
    };
    auto Shot=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    auto& Bag=F.KitBag;
    auto Check=[&](bool Ok,const TCHAR* Why){
        if(!Ok){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("KitBag FAIL %s t=%.2f bench=%d active=%d tab=%d item=%d prompt=%d error=%s / %s"),
                Why,F.Clock,F.BenchDesk.Active,Bag.Active,Bag.Tab,Bag.Selected(),int(Bag.Confirm),*Bag.Notice,*Bag.Problem);
        }
    };
    auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
    static TArray<uint8> Original;
    static FFluxGearKit Desired;
    static int StarGun=0;
    static int64 OriginalDraft=0;
    if(At(.15f)){
        Original=Bytes(F.P.Get());
        F.Proof.Enter(F,true);
        if(!F.Proof.Active||F.P==F.Story){Check(false,TEXT("loan entry"));FPlatformMisc::RequestExit(false);return;}
        auto& P=*F.P;
        P.PlateStock[0]=8;P.PlateStock[1]=8;P.Edges.Stock[95]=1;
        P.Bench.Range();P.Kits.Repair(P);
        Check(P.FitPlate(0,2)&&P.PrismFit(0,6)&&P.Edges.Equip(12)&&P.Bench.Fit(P,0,BenchRules::Set(0,0,1)),TEXT("prepare fitting"));
        F.Proof.Restart(F);
        Desired=FFluxGearKit::Capture(P);
    }
    Key(EKeys::N,.85f);
    Key(EKeys::Gamepad_FaceButton_Top,1.1f);
    if(At(1.31f)){
        Check(F.BenchDesk.Active&&Bag.Active&&Bag.Tab==FKitBagMenu::Kits&&Bag.Selected()==0,TEXT("controller opens bag"));
        Shot(TEXT("KitBagStart"));
    }
    Key(EKeys::Gamepad_FaceButton_Left,1.50f);
    Key(EKeys::Gamepad_FaceButton_Bottom,1.72f);
    if(At(1.90f)){
        Check(F.P->Kits.Packs.IsValidIndex(0)&&F.P->Kits.Packs[0].Same(Desired),TEXT("saved current kit"));
    }
    Key(EKeys::Gamepad_RightShoulder,2.f);
    Key(EKeys::Gamepad_DPad_Right,2.2f);
    if(At(2.38f)){
        StarGun=Bag.Selected();
        Check(Bag.Tab==FKitBagMenu::Guns&&Bag.Row==8&&Bag.Visible.Num()==F.P->Owned.Num()&&StarGun>=0,TEXT("1120 guns and page controls"));
        Shot(TEXT("KitBagGuns"));
    }
    Key(EKeys::Gamepad_FaceButton_Left,2.49f);
    Key(EKeys::Gamepad_FaceButton_Top,2.69f);
    if(At(2.86f))Check(Bag.Favorites&&Bag.Visible.Num()==1&&Bag.Selected()==StarGun&&
        F.P->Rolls.IsValidIndex(StarGun)&&F.P->Roll(StarGun).Favorite,TEXT("gun star shared with Forge"));
    Key(EKeys::Gamepad_RightShoulder,2.99f);
    Key(EKeys::Gamepad_FaceButton_Left,3.2f);
    Key(EKeys::Gamepad_RightThumbstick,3.41f);
    if(At(3.61f)){
        Check(Bag.Tab==FKitBagMenu::Armor&&Bag.Style==0&&F.P->Kits.ArmorStars==1&&F.P->Lining==2,TEXT("armor star and lining preview"));
        Shot(TEXT("KitBagArmor"));
    }
    Key(EKeys::Gamepad_RightShoulder,3.73f);
    Key(EKeys::Gamepad_FaceButton_Left,3.95f);
    if(At(4.12f)){
        Check(Bag.Tab==FKitBagMenu::Melee&&EdgeLaw::Valid(Bag.Selected())&&EdgeLaw::Grade(Bag.Selected())==5&&
            F.P->Kits.MeleeStars.Num()==1&&F.P->Kits.MeleeStars.Contains(Bag.Selected()),TEXT("melee star"));
        Shot(TEXT("KitBagMelee"));
    }
    Key(EKeys::Gamepad_FaceButton_Right,4.26f);Key(EKeys::Escape,4.48f);
    if(At(4.75f)&&F.Proof.Active){
        Check(!Bag.Active&&!F.BenchDesk.Active&&F.P!=F.Story,TEXT("back to the range"));
        auto& P=*F.P;
        P.Bench.Fit(P,0,0);P.PrismFit(0,0);P.FitPlate(1,0);P.Edges.Equip(0);P.Equip(1);
        F.Equip();F.Ammo=3;F.Mags.Add(0,7);F.HP=P.MaxHP()*.63f;F.Heal=6.f;
    }
    Key(EKeys::N,5.34f);Key(EKeys::K,5.55f);
    Key(EKeys::F,5.78f);
    if(At(5.91f))Check(Bag.Confirm==FKitBagMenu::EConfirm::Save,TEXT("replacement requires explicit confirmation"));
    Key(EKeys::Escape,6.03f);
    if(At(6.20f))Check(Bag.Active&&F.P->Kits.Packs.IsValidIndex(0)&&F.P->Kits.Packs[0].Same(Desired),TEXT("cancel preserves kit"));
    Key(EKeys::Enter,6.34f);
    if(At(6.46f)&&F.Proof.Active){
        Check(Bag.Confirm==FKitBagMenu::EConfirm::Apply,TEXT("apply confirmation"));
        OriginalDraft=F.BenchDesk.Draft;F.P->PlateStock[0]=0;
    }
    Key(EKeys::Enter,6.61f);
    if(At(6.84f)&&F.Proof.Active){
        Check(Bag.Active&&F.P->Equipped==1&&F.P->Plate==1&&F.P->Edges.Worn()==0&&!F.P->Bench.Get(0)&&
            F.BenchDesk.Draft==OriginalDraft&&F.Ammo==3,TEXT("lost part rejects entire recall"));
        F.P->PlateStock[0]=8;Bag.Refresh(F,0);
    }
    Key(EKeys::Enter,7.05f);
    if(At(7.19f))Shot(TEXT("KitBagCompare"));
    Key(EKeys::Enter,7.35f);
    if(At(7.56f)){
        Check(!Bag.Active&&!F.BenchDesk.Active&&FFluxGearKit::Capture(*F.P).Same(Desired)&&F.Mags.FindRef(1)==3&&F.Ammo==7&&
            FMath::Abs(F.HP/F.P->MaxHP()-.63f)<.001f&&F.Heal>0,TEXT("recall keeps health percentage ammo and cooldown"));
    }
    Key(EKeys::N,8.f);Key(EKeys::K,8.24f);
    Click(8.48f,324,123);Click(8.70f,992,123);
    Click(8.91f,196,657);
    if(At(9.1f)){
        Check(Bag.Active&&Bag.Favorites&&Bag.Visible.IsEmpty()&&F.P->Owned.Contains(StarGun)&&
            !F.P->Roll(StarGun).Favorite,TEXT("pointer unstars without deleting gear"));
    }
    Click(9.24f,1060,52);Key(EKeys::Escape,9.47f);
    auto Mounted=[&](FluxGlass::EProfile Scope){
        // Check the saved fit even in classic rendering. With a physical
        // mount, require exactly one live housing and its moving index.
        if(FluxGlass::Selected(*F.P,F.P->Equipped)!=Scope)return false;
        if(FOpticMount::Classic())return true;
        const auto& Assembly=FluxGlass::Assemblies[Scope-1];
        const int Saddle=728;
        TInlineComponentArray<UProceduralMeshComponent*> Parts;
        F.GetComponents(Parts);
        UProceduralMeshComponent *Housing=nullptr,*Indicator=nullptr;
        for(auto* Part:Parts){
            if(!Part->IsVisible())continue;
            const bool Needle=Part->ComponentHasTag(TEXT("OutriderIndex"));
            if(!Needle&&!Part->ComponentHasTag(TEXT("OutriderSight")))continue;
            auto*& Current=Needle?Indicator:Housing;
            if(Current||Part->GetNumSections()!=1||Part->GetAttachParent()!=F.Weapon.Get()||
               Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->CastShadow||
               Part->GetGenerateOverlapEvents())return false;
            const auto* Geometry=Part->GetProcMeshSection(0);
            const int Faces=Needle?Assembly.Total-Assembly.Fixed:Saddle+Assembly.Fixed;
            if(!Geometry||Geometry->ProcIndexBuffer.Num()!=3*Faces)return false;
            Current=Part;
        }
        return Housing&&Indicator&&F.Sights.Ready()&&
            Housing->IsFirstPersonRelevant()==Indicator->IsFirstPersonRelevant();
    };
    if(At(9.76f)){
        Check(F.Proof.Active&&!Bag.Active&&!F.BenchDesk.Active,TEXT("returns to firing lane"));
        if(F.Proof.Active){
            auto& Gear=*F.P;
            FString Why;
            Check(Gear.Equipped==0&&Gear.PrismFit(0,0)&&Gear.Bench.Fit(Gear,0,BenchRules::Set(0,BenchRules::Optic,2))&&
                  Gear.Kits.Save(Gear,0,Why)&&Gear.Bench.Fit(Gear,0,BenchRules::Set(0,BenchRules::Optic,1)),TEXT("same-gun scope kit prepared"));
            F.Equip();F.Ammo=6;
        }
    }
    if(At(10.07f))Check(Mounted(FluxGlass::Iron),TEXT("iron housing and power index initially visible"));
    Key(EKeys::N,10.29f);Key(EKeys::K,10.51f);
    Key(EKeys::Enter,10.75f);Key(EKeys::Enter,10.98f);
    if(At(11.34f)){
        Check(!Bag.Active&&!F.BenchDesk.Active&&F.P->Equipped==0&&F.Ammo==6&&
              F.P->Bench.Get(0)==BenchRules::Set(0,BenchRules::Optic,2)&&Mounted(FluxGlass::Reflex)&&
              !Mounted(FluxGlass::Iron),TEXT("same gun replaces physical iron with reflex without refilling"));
        if(!F.TrialFail&&!FOpticMount::Classic())
            UE_LOG(LogTemp,Display,TEXT("KitBag sight PASS iron=1 reflex=1 animated=2 ammo=6"));
        Shot(TEXT("KitBagReflex"));
    }
    if(At(11.59f)){
        if(F.Proof.Active)F.Proof.Leave(F);
    }
    if(At(11.94f)){
        Check(!F.Practice&&!F.Proof.Active&&!F.Story&&Bytes(F.P.Get())==Original,TEXT("campaign remains identical"));
        Original.Reset();
        UE_LOG(LogTemp,Display,TEXT("KitBag complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
