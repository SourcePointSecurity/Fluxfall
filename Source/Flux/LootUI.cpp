#include "LootUI.h"
#include "ArmoryPointer.h"
#include "Field.h"
#include "WeaponPatterns.h"
#include "BossBrands.h"
#include "RivetAction.h"
#include "AuroraRender.h"
#include "Honors.h"
#include "TrainingRules.h"
#include "Relics.h"
#include "Progress.h"
#include "Finish.h"
#include "Campaign.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/HUD.h"
#include "Misc/FileHelper.h"
#include "FluxShapeData.h"
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"

namespace FluxArmory
{
    const TCHAR* const Groups[]={TEXT("All classes"),TEXT("Rifles"),TEXT("Sidearms"),TEXT("Shotguns"),
        TEXT("Machine guns"),TEXT("SMGs"),TEXT("Marksman"),
        TEXT("Burst rifles"),TEXT("Launchers"),TEXT("Ion beams"),TEXT("Harpoons"),
        TEXT("Crossbows"),TEXT("Slug guns"),TEXT("Charge coils"),TEXT("Bank discs"),
        TEXT("Arts ready"),TEXT("Vector"),TEXT("Favorites"),TEXT("Kiln"),
        TEXT("Cadence pistols"),TEXT("Bellows LMGs"),TEXT("Cleaver twins"),TEXT("Trident bursts"),TEXT("Pitch launchers"),
        TEXT("Glassworks"),TEXT("Duet pairs"),TEXT("Hailstone cannons"),TEXT("Shiver blades"),TEXT("Diadem staves"),
        TEXT("Lodestar"),TEXT("Sundog carbines"),TEXT("Chasm twins"),TEXT("Bellvine casters"),TEXT("Krait LMGs"),
        TEXT("Brassline"),TEXT("Bobbin rifles"),TEXT("Ratchet drums"),TEXT("Accord belts"),TEXT("Shrike pistols"),
        TEXT("Aurora"),TEXT("Fanlight bows"),TEXT("Tapper pumps"),TEXT("Stoker torches"),TEXT("Longspur rifles"),
        TEXT("Cicada belts"),TEXT("Tine pistols"),TEXT("Dungeon arms"),
        TEXT("Afterstorm"),TEXT("Mainspring SMGs"),TEXT("Turnstile sixes"),TEXT("Crosstie rifles"),TEXT("Palisade bores"),TEXT("Branded"),
        TEXT("Highwater"),TEXT("Gannet arcs"),TEXT("Killick pistols"),TEXT("Snowline rails"),TEXT("Thresher drums"),TEXT("Temper training"),
        TEXT("Fulmar triples"),TEXT("Catspaw pistols"),TEXT("Polestar rails"),TEXT("Cutwater fans"),TEXT("Helmsman LMGs"),TEXT("Shearwater tips"),
        TEXT("Bellworks"),TEXT("Orchard"),TEXT("Cinder Hall"),TEXT("Undersound"),TEXT("Star Court"),TEXT("Ropewalk"),TEXT("Icehouse"),TEXT("Tocsin"),
        TEXT("Caroler"),TEXT("Calliope"),TEXT("Dulcet"),TEXT("Campana"),TEXT("Rattlepin"),TEXT("Timbrel"),
        TEXT("Octave"),TEXT("Chancery"),TEXT("Bellowsong"),TEXT("Chorister"),TEXT("Sorrel"),TEXT("Nectar"),
        TEXT("Briar"),TEXT("Sundew"),TEXT("Morel"),TEXT("Kumquat"),TEXT("Hazel"),TEXT("Wisteria"),
        TEXT("Croton"),TEXT("Snappea"),TEXT("Nightshade"),TEXT("Tuyere"),TEXT("Quench"),TEXT("Riser"),
        TEXT("Striker"),TEXT("Cruet"),TEXT("Kettle"),TEXT("Gritter"),TEXT("Bessemer"),TEXT("Hardpan"),
        TEXT("Swage"),TEXT("Dross"),TEXT("Nautilus"),TEXT("Skate"),TEXT("Barbel"),TEXT("Murex"),
        TEXT("Pipefish"),TEXT("Clawfoot"),TEXT("Petrel"),TEXT("Whalefall"),TEXT("Abyssal"),TEXT("Mackerel"),
        TEXT("Corsair"),TEXT("Cowrie"),TEXT("Remora"),TEXT("Paddle"),TEXT("Trawler"),TEXT("Narwhal"),
        TEXT("Oarfish"),TEXT("Orison"),TEXT("Scarab"),TEXT("Estrella"),TEXT("Janus"),TEXT("Lunette"),
        TEXT("Obelisk"),TEXT("Serpentis"),TEXT("Sundial"),TEXT("Nebula"),TEXT("Gemina"),TEXT("Analemma"),
        TEXT("Khepri"),TEXT("Equinox"),TEXT("Coronet"),TEXT("Ananke"),TEXT("Meteora"),TEXT("Celestine"),
        TEXT("Gantline"),TEXT("Lanyard"),TEXT("Hawser"),TEXT("Marline"),TEXT("Rigger"),TEXT("Bowline"),TEXT("Splice"),TEXT("Ratline"),TEXT("Halyard"),TEXT("Carrick"),TEXT("Bower"),TEXT("Shackle"),TEXT("Deadeye"),TEXT("Clipper"),TEXT("Bobstay"),TEXT("Flemish"),TEXT("Jackstay"),TEXT("Rimewing"),TEXT("Floe"),TEXT("Albedo"),TEXT("Moraine"),TEXT("Niveus"),TEXT("Icefall"),TEXT("Firn"),TEXT("Nunatak"),TEXT("Glissade"),TEXT("Snowcap"),TEXT("Vitrice"),TEXT("Rookery"),TEXT("Facet"),TEXT("Driftglass"),TEXT("Halite"),TEXT("Skater"),TEXT("Whiteout")};
    const TCHAR* const Sorts[]={TEXT("Found"),TEXT("Latest"),TEXT("Rarity"),TEXT("DPS"),TEXT("Mastery")};
    static_assert(UE_ARRAY_COUNT(Groups)==VaultTrail::Recent);
    const TCHAR* FilterName(int32 Index){return Groups[Index];}
    int32 Group(int32 Model)
    {
        constexpr int32 Categories[]={1,2,3,4,5,6,1,2,3,6,4,5,1,6,3,5,4,1,1,3,6,4,7,8,9,10,11,12,13,14,19,20,21,22,23,25,26,27,28,30,31,32,33,35,36,37,38,40,41,42,43,44,45,48,49,50,51,54,55,56,57,59,60,61,62,63,64,
            72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146,147,148,149,150,151,152,153,154,155,156,157,158,159,160,161,162,163,164,165,166,167,168,169,170,171,172};
        static_assert(UE_ARRAY_COUNT(Categories)==Highwater::ModelCount);
        return Categories[Model];
    }

    bool Matches(const UFluxSave* P,int32 Id,int32 Filter)
    {
        if (!Filter) return true;
        if (Filter>=Arsenal::HouseFilter&&Filter<Arsenal::Filter)
            return Arsenal::Gun(Id)&&Arsenal::Rule(Id).House==Filter-Arsenal::HouseFilter;
        if (Filter==18) return UFluxSave::KilnGun(Id);
        if (Filter==29) return StarKit::Gun(Id);
        if (Filter==39) return AuroraBook::Gun(Id);
        if (Filter==46) return AuroraBook::Zone(Id)>=0;
        if (Filter==47) return AfterstormBook::Gun(Id);
        if (Filter==53) return Highwater::Gun(Id);
        if (Filter==58) return P->CanTemper(Id)&&P->TemperRank(Id)<KilnGrowth::Ranks;
        if (Filter==52) return FBossBrands::Worn(*P,Id)>0;
        if (Filter==34) return BrassBook::Gun(Id);
        if (Filter==24) return UFluxSave::GlassGun(Id);
        if (Filter==17) return P->Roll(Id).Favorite;
        if (Filter==16) return Id>=152 && Id<184;
        if (Filter==15) return P->ArtPoints(Id)>0;
        return Group(P->Gun(Id).Model)==Filter;
    }

    TArray<int32> Indices(const UFluxSave* P,int32 Sort,int32 Filter)
    {
        TArray<int32> List;
        for (int32 I=0;I<P->Owned.Num();++I)
            if (Matches(P,P->Owned[I],Filter)) List.Add(I);
        // Keep the menu operable even when the selected family has not dropped yet.
        if (List.IsEmpty() && Filter) return Indices(P,Sort,0);
        if (Sort)
        {
            TArray<double,TInlineAllocator<Arsenal::End>> Scores;
            Scores.SetNumZeroed(P->Owned.Num());
            for (int32 I:List)
            {
                const int32 Id=P->Owned[I];
                switch(Sort)
                {
                    case 1: Scores[I]=P->Roll(Id).Serial; break;
                    case 2: Scores[I]=P->Rarity(Id)*1.e9+P->Roll(Id).ItemLevel; break;
                    case 3: Scores[I]=P->DPSFor(Id); break;
                    case 4: Scores[I]=P->GunXP[Id]; break;
                }
            }
            List.Sort([&](int32 A,int32 B){return Scores[A]==Scores[B]?A<B:Scores[A]>Scores[B];});
        }
        return List;
    }

    // Orthographic side view of the same Blender geometry the player carries.
    // Cache the projection per model. Only apply the screen transform each draw.
    void Preview(UCanvas* Canvas,int32 Model,const TCHAR* Frame,FVector2D Center,float Scale)
    {
        // The fitted mesh is invariant across viewports. Its UVs are zero
        // and all corners share a color. Only expand at the Canvas boundary.
        struct FProjected { FVector2D P0,P1,P2; FLinearColor Color; };
        static TMap<int32,TArray<FProjected>> Cache;
        const int32 CacheKey=Frame?200+Model:Model;
        if (!Cache.Contains(CacheKey))
        {
            auto& Output=Cache.Add(CacheKey);
            struct FFace {FCanvasUVTri Triangle; double Depth;};
            TArray<FFace> Faces;
            FBox2D Bounds(ForceInit);
            const int Zone=Model>=160&&Model<=162?Model-160:-1;
            const int RealModel=Zone>=0?AuroraBook::Fanlight+Zone*2:Model;
            const FString Base=FPaths::ProjectContentDir()/TEXT("Models")/Enamel::Model(RealModel);
            FString Data;
            auto Load=[&](const FString& Path)
            {
                TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
                return Reader&&Reader->TotalSize()>=0&&Reader->TotalSize()<=FluxShapeData::MaxBytes&&
                       FFileHelper::LoadFileToString(Data,*Reader);
            };
            const TCHAR* Variant[]={TEXT("_sunspoke_preview.tri"),TEXT("_counterflow_preview.tri"),TEXT("_lockwing_preview.tri")};
            const bool Worn=Frame&&Load(FPaths::ProjectContentDir()/TEXT("Models")/(FString(Frame)+TEXT(".tri")));
            const bool Machined=!Worn&&FRivetAction::Machined(RealModel)&&Load(Base+TEXT("_machined_preview.tri"));
            if(!Worn&&!Machined&&!(Zone>=0&&Load(Base+Variant[Zone]))&&!Load(Base+TEXT("_preview.tri"))&&!Load(Base+TEXT(".tri")))return;
            if(Data.IsEmpty())return;
            const bool Complete=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),[&](FColor RGB,const FVector* P)
            {
                const FVector A=P[0],B=P[1],C=P[2];
                const FVector Normal=((C-A)^(B-A)).GetSafeNormal();
                if (Normal.Y>=-.001) return true;
                FLinearColor Color=FLinearColor::FromSRGBColor(RGB)*float(1.6+.7*Normal.Z+.3*Normal.X);
                Color.A=1;
                FCanvasUVTri Tri{};
                Bounds+=(Tri.V0_Pos=FVector2D(A.X,-A.Z));
                Bounds+=(Tri.V1_Pos=FVector2D(B.X,-B.Z));
                Bounds+=(Tri.V2_Pos=FVector2D(C.X,-C.Z));
                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Color;
                Faces.Add({Tri,A.Y+B.Y+C.Y});
                return true;
            });
            if(!Complete)return;
            Faces.Sort([](const FFace& A,const FFace& B){return A.Depth>B.Depth;});
            if (Faces.Num())
            {
                const double Fit=FMath::Min(376./FMath::Max(1.,Bounds.GetSize().X),115./FMath::Max(1.,Bounds.GetSize().Y));
                const FVector2D Origin=Bounds.GetCenter();
                Output.Reserve(Faces.Num());
                for (FFace& Face:Faces)
                {
                    auto& T=Face.Triangle;
                    T.V0_Pos=(T.V0_Pos-Origin)*Fit;
                    T.V1_Pos=(T.V1_Pos-Origin)*Fit;
                    T.V2_Pos=(T.V2_Pos-Origin)*Fit;
                    Output.Add({T.V0_Pos,T.V1_Pos,T.V2_Pos,T.V0_Color});
                }
            }
        }
        const auto& Fitted=Cache.FindChecked(CacheKey);
        TArray<FCanvasUVTri> Triangles;
        Triangles.Reserve(Fitted.Num());
        for(const auto& Face:Fitted)
        {
            auto& T=Triangles.AddDefaulted_GetRef();
            T.V0_Pos=Face.P0*Scale+Center;
            T.V1_Pos=Face.P1*Scale+Center;
            T.V2_Pos=Face.P2*Scale+Center;
            T.V0_Color=T.V1_Color=T.V2_Color=Face.Color;
        }
        Canvas->K2_DrawTriangle(nullptr,MoveTemp(Triangles));
    }
}

bool FluxShelf::Active(const AField& F)
{
    return F.Ready&&F.Menu&&F.P&&!F.GearStudio.Active&&!F.Blades.Open&&!F.BenchDesk.Active&&!F.KitBag.Active&&!F.Settings&&!F.Tree&&!F.Chart&&!F.HeroPage&&F.ForgeRow<0&&F.StyleView<0&&
        !F.Dead&&!F.Clear&&F.Wait<=0&&!F.Proof.Console&&!F.Proof.Leaving&&!F.Quick.Active&&
        !F.PetDesk.Active&&!F.Brands.Active&&!F.Patterns.Board.Active&&!F.ArmoryDesk.Active&&
        !F.Paths.Active&&!F.Vault.Active&&!F.Builds.Active&&!F.Ward.Active&&!F.RequestMenu.Active&&
        !F.Prism.Active&&!F.Workshop.Active&&!F.TrainingDesk.Active&&!F.Technique.Board&&
        F.P->Owned.IsValidIndex(F.Cursor);
}
int32 FluxShelf::Select(const AField& F)
{
    if(!F.Pointer.Pressed||!Active(F))return INDEX_NONE;
    for(int32 Slot=0;Slot<9;++Slot)
    {
        if(!Row(Slot).Has(F.Pointer.X,F.Pointer.Y))continue;
        // Compute from the pre-click position. The visible list re-centres
        // after selection, and Owned order is independent of the sort key.
        const auto Items=FluxArmory::Indices(F.P,FMath::Clamp(F.LootSort,0,4),
            FMath::Clamp(F.LootFilter,0,LootGroupCount()-1));
        const int32 At=FMath::Max(0,Items.IndexOfByKey(F.Cursor));
        const int32 J=FMath::Clamp(At-4,0,FMath::Max(0,Items.Num()-9))+Slot;
        return Items.IsValidIndex(J)?Items[J]:INDEX_NONE;
    }
    return INDEX_NONE;
}

int32 LootGroupCount() { return UE_ARRAY_COUNT(FluxArmory::Groups); }

int32 MoveLootFilter(int32 Filter,int32 DX)
{
    // Preserve the existing quick access from All: left opens Favorites,
    // another left opens Vector. Filter IDs are stable across versions.
    static constexpr int32 Order[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,59,60,61,62,63,64,
        65,72,73,74,75,76,77,78,79,80,81,82,66,83,84,85,86,87,88,89,90,91,92,93,67,94,95,96,97,98,99,100,101,102,103,104,68,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,69,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,70,139,140,141,142,143,144,145,146,147,148,149,150,151,152,153,154,155,71,156,157,158,159,160,161,162,163,164,165,166,167,168,169,170,171,172,
        54,55,56,57,53,58,48,49,50,51,47,52,40,41,42,43,44,45,46,39,35,36,37,38,34,30,31,32,33,29,25,26,27,28,24,19,20,21,22,23,18,15,16,17};
    constexpr int32 N=UE_ARRAY_COUNT(Order);
    static_assert(N==UE_ARRAY_COUNT(FluxArmory::Groups));
    for(int32 I=0;I<N;++I)if(Order[I]==Filter)return Order[(I+N+DX%N)%N];
    return 0;
}

int32 MoveLoot(const UFluxSave* P,int32 Cursor,int32 Sort,int32 Filter,int32 DY)
{
    if (!P || P->Owned.IsEmpty()) return 0;
    const auto Items=FluxArmory::Indices(P,Sort,Filter);
    const int32 At=Items.IndexOfByKey(Cursor);
    if (At<0) return Items[0];
    // Page to the near edge first. Only a second press at that edge wraps.
    if (DY>=9) return Items[At==Items.Num()-1 ? 0 : FMath::Min(At+9,Items.Num()-1)];
    if (DY<=-9) return Items[At==0 ? Items.Num()-1 : FMath::Max(At-9,0)];
    return Items[(At+Items.Num()+DY%Items.Num())%Items.Num()];
}

int32 MoveForge(int32 Row,int32 DX,int32 DY)
{
    Row=FMath::Clamp(Row,0,26);
    return Row/9*9+((Row/3+DY%3+3)%3)*3+(Row%3+DX%3+3)%3;
}

void DrawArmory(AHUD* HUD,const UFluxSave* P,int32 Cursor,int32 Sort,int32 Filter,UCanvas* Canvas,bool Practice,int32 ForgeRow,bool InRange)
{
    using namespace FluxArmory;
    if (!HUD || !P || !Canvas || P->Owned.IsEmpty()) return;
    Sort=FMath::Clamp(Sort,0,4);
    // A pinned item may be unpinned inside calibration. The forge continues
    // editing Cursor, so do not substitute another weapon from the filtered list.
    Filter=ForgeRow>=0?0:FMath::Clamp(Filter,0,LootGroupCount()-1);
    const auto Items=Indices(P,Sort,Filter);
    const int32 Row=FMath::Max(0,Items.IndexOfByKey(Cursor));
    const int32 Id=P->Owned[Items[Row]], Equipped=P->Equipped;
    const auto& G=P->Gun(Id);
    const bool Empty=!Matches(P,Id,Filter);
    const auto Tint=P->LootColor(Id);
    const FLinearColor BG(.005f,.012f,.023f,.98f),Panel(.013f,.029f,.047f),Edge(.078f,.13f,.17f);
    const FLinearColor Ice(.13f,.94f,.88f),White(.94f,.98f,1),Grey(.49f,.64f,.73f),Gold(1,.55f,.15f),Red(1,.27f,.20f);
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
    auto Rect=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
    auto Label=[&](const FString& T,float X,float Y,float Size,FLinearColor C,bool Center=false){
        FluxText(Canvas,T,X0+X*U,Y0+Y*U,Size*U,C,Center);
    };
    HUD->DrawRect(FLinearColor(.002f,.005f,.01f,.75f),0,0,Canvas->SizeX,Canvas->SizeY);
    Rect(26,25,1228,670,BG);
    Rect(26,25,1228,3,Edge); Rect(26,25,194,3,Ice);
    const auto& R=P->Roll(Id);
    static const TCHAR* Chips[]={TEXT("Impact"),TEXT("Drive"),TEXT("Loader"),TEXT("Optics"),TEXT("Siege"),TEXT("Induction"),
        TEXT("Upgrade A"),TEXT("Upgrade B"),TEXT("Promote")};
    const FString SlotA=R.ChipA?FString::Printf(TEXT("%s %d"),Chips[R.ChipA-1],R.RankA):FString(TEXT("Empty"));
    const FString SlotB=R.ChipB?FString::Printf(TEXT("%s %d"),Chips[R.ChipB+2],R.RankB):FString(TEXT("Empty"));
    const bool Stampable=P->JourneyId==1&&!Practice&&!InRange;
    if (ForgeRow>=0)
    {
        ForgeRow=FMath::Clamp(ForgeRow,0,26);
        const bool Etch=ForgeRow>=18, Tune=ForgeRow>=9 && !Etch;
        Label(Etch?TEXT("ENGRAVING"):Tune?TEXT("CALIBRATION"):TEXT("WEAPON FORGE"),48,43,37,White);
        if(Stampable){
            Label(TEXT("R3 / G    Patterns"),409,43,20,Ice);
            Label(FWeaponPatterns::Hint(*P,Id),409,72,15,Gold);
        }else Label(Practice?TEXT("PRACTICE    /    UNSAVED"):TEXT("CAMPAIGN"),420,58,16,Practice?Gold:Grey);
        if(!Practice&&!InRange){
            Label(TEXT("RB / K    Prismforge"),708,41,19,Ice);
            const int Brand=FBossBrands::Worn(*P,Id);
            const auto Ink=Brand?FBossBrands::Ink(Brand):White;
            Label(Brand?FString::Printf(TEXT("RT / P    %s  %d"),FBossBrands::Name(Brand),FBossBrands::Tier(*P,Brand)):
                FString(TEXT("RT / P    Boss brands")),708,71,17,Ink);
        }else Label(TEXT("RB / K    Prismforge"),708,54,20,Ice);
        Label(FString::Printf(TEXT("%d   ALLOY"),P->Alloy),1074,48,28,Gold,true);
        Rect(48,103,429,499,Panel);
        Rect(48,103,429,3,Tint);
        Label(G.Name,68,124,31,White);
        Label(FString::Printf(TEXT("%s    /    MK %d    /    ITEM LV %d"),P->RarityName(Id),P->GunLevel(Id),R.ItemLevel),69,166,17,Tint);
        Rect(65,202,395,133,FLinearColor(.072f,.122f,.17f));
        Preview(Canvas,AuroraBook::Preview(Id,G.Model),FAuroraRig::InstrumentPreview(*P,Id),FVector2D(X0+U*262,Y0+U*269),U);
        const TCHAR* Mods[]={TEXT("Heavy"),TEXT("Rapid"),TEXT("Drum"),TEXT("Primary"),TEXT("Secondary"),TEXT("Link"),
            TEXT("Favorite"),TEXT("Focus loot"),TEXT("Training")};
        Label(Etch?TEXT("ENGRAVING    /    REFINEMENT"):Tune?TEXT("FRAME    /    SIGNATURE"):TEXT("FITTED CHIPS"),69,354,16,Ice);
        if (Etch)
        {
            Label(FString::Printf(TEXT("%s   %d"),P->EngravingName(R.Engraving),R.EngravingRank),69,383,20,White);
            Label(FString::Printf(TEXT("+%.1f%% DMG"),1.5f*R.Refinement),287,383,19,Gold);
        }
        else if(Tune)
        {
            Label(R.Frame>=1 && R.Frame<=3?Mods[R.Frame-1]:TEXT("Standard"),69,383,20,White);
            Label(R.Tuning?Mods[2+R.Tuning]:TEXT("Standard"),267,383,20,White);
        }
        else
        {
        Label(TEXT("A   /   ")+SlotA,69,383,20,White);
        Label(TEXT("B   /   ")+SlotB,267,383,20,White);
        }
        Rect(69,425,380,1,Edge);
        Label(FString::Printf(TEXT("%.1f x%d   DMG       %.0f   RPM"),P->DamageFor(Id),G.Pellets,60.f/P->IntervalFor(Id)),69,447,19,White);
        Label(FString::Printf(TEXT("%.2fs  RELOAD       %.0f   DPS"),P->ReloadFor(Id),P->DPSFor(Id)),69,483,19,Grey);
        if(StarKit::Gun(Id)){
            const float Hit=P->DamageFor(Id);
            const FString Extra=G.Model==39?FString::Printf(TEXT("4th hit    2 shards x %.1f"),.40f*Hit):
                G.Model==40?FString::Printf(TEXT("Perfect pair    %.1f before shatter"),2.4f*Hit*G.Pellets):
                G.Model==41?FString::Printf(TEXT("Stick %.1f   +   bloom %.1f"),.75f*Hit,.55f*Hit):
                FString::Printf(TEXT("Sixth %.1f   /   3 arcs x %.1f"),1.2f*Hit,.35f*Hit);
            Label(Extra,69,507,15,Ice);
        }else if(BrassBook::Gun(Id)){
            const float Hit=P->DamageFor(Id);
            const FString Payload=G.Model==43?FString::Printf(TEXT("Linked pair    %.1f   /   split +%.1f"),2.32f*Hit,.24f*Hit):
                G.Model==44?FString::Printf(TEXT("Slug %.1f   /   primed %.1f"),7.5f*Hit,9.75f*Hit):
                G.Model==45?FString::Printf(TEXT("Transfer    3 x %.1f   /   stop 1 bolt"),1.18f*Hit):
                FString::Printf(TEXT("Direct + splash %.1f   /   burst %.1f"),1.2f*Hit,1.25f*Hit);
            Label(Payload,69,507,15,Ice);
        }else if(Arsenal::Gun(Id)){
            Label(Arsenal::Effect(Id),69,507,15,Ice);
        }else if(Archipelago::Gun(Id)){
            Label(Archipelago::Effect(Id),69,507,15,Ice);
        }else if(Highwater::Gun(Id)){
            Label(Highwater::Effect(Id),69,507,15,Ice);
        }else if(AfterstormBook::Gun(Id)){
            Label(AfterstormBook::Effect(Id),69,507,15,Ice);
        }else if(AuroraBook::Gun(Id)){
            const int Zone=AuroraBook::Zone(Id);
            Label(Zone>=0?FString(AuroraBook::Site(Zone)):FString(P->WeaponBehavior(Id)),69,507,15,Ice);
        }
        Label(Etch?P->PrecisionText(Id):Tune?P->SignatureText(Id,false):P->AffixText(Id,false),69,531,17,Tint);
        Label(Etch&&P->JourneyId==1?FString::Printf(TEXT("+%d%% past 16 m   /   %s"),2*P->PrecisionRank(Id),
            P->PrecisionRank(Id)>=3?TEXT("Line + bolt cut"):P->PrecisionRank(Id)>0?TEXT("Crossstitch"):TEXT("Line at 10 marks")):
            Etch?FString::Printf(TEXT("+%d%% damage beyond 16 m"),2*P->PrecisionRank(Id)):Tune?P->SignatureText(Id,true):P->AffixText(Id,true),69,558,17,Tint);
        const TCHAR* Sections[]={TEXT("FRAME    /    MK 2    +    CHOOSE ONE"),TEXT("SIGNATURE    /    MK 3    +    CHOOSE ONE"),TEXT("COLLECTION    /    QUICK ACTIONS")};
        const TCHAR* Descriptions[]={TEXT("+18% damage"),TEXT("-17% shot interval"),TEXT("+35% capacity"),TEXT("+50% primary effect"),TEXT("+50% secondary effect"),TEXT("+18% when both trigger"),
            TEXT("Combat quick swap"),TEXT("Every third duplicate"),TEXT("+200 weapon XP")};
        const TCHAR* Help[]={TEXT("+12% shot interval. Select again to restore standard handling."),TEXT("-8% damage. Select again to restore standard handling."),TEXT("+15% reload time. Select again to restore standard handling."),
            TEXT("Halve the second signature bonus. Switching tuning is free."),TEXT("Halve the first signature bonus. Switching tuning is free."),TEXT("Keep both base bonuses. Trigger both to add 18% gun damage."),
            TEXT("With two or more favorites, Y / Q cycles only those weapons."),TEXT("New discoveries stay random. Changing focus resets the counter."),TEXT("Spend 60 Alloy to grant this weapon 200 mastery XP.")};
        const TCHAR* Titles[]={TEXT("A    /    MECHANICAL    +    CHOOSE ONE"),TEXT("B    /    TARGETING    +    CHOOSE ONE"),TEXT("MASTERY    /    PERMANENT UPGRADES")};
        const TCHAR* Stats[]={TEXT("damage"),TEXT("fire rate"),TEXT("reload time"),TEXT("headshots"),TEXT("vs bosses"),TEXT("vs stunned")};
        const int32 PerRank[]={4,4,-6,8,10,12};
        const TCHAR* Quality[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary"),TEXT("Mythic"),TEXT("Astral"),TEXT("Eclipse"),TEXT("Zenith"),TEXT("Polaris"),TEXT("Aurum"),TEXT("Aurora")};
        const TCHAR* EtchTitles[]={TEXT("RANGE    /    ONE ACTIVE ENGRAVING PER WEAPON"),TEXT("COMBOS    /    DOUBLE STRENGTH"),TEXT("PERMANENT UPGRADES")};
        const TCHAR* EtchUpgrades[]={TEXT("Deepen"),TEXT("Refine"),TEXT("Masterclass")};
        const TCHAR* EtchHelp[]={TEXT("Near targets only. Your engraving rank stays when you switch."),
            TEXT("Midrange only. Your engraving rank stays when you switch."),
            TEXT("Stacks with Precision damage beyond 16 m."),
            TEXT("Both signature conditions must trigger on the same hit."),
            TEXT("Applies to bosses at or below half health."),
            TEXT("Land a headshot while your target is stunned."),
            TEXT("Raises all engraving strengths by 3 points, or 6 for combos."),
            TEXT("Permanently adds 1.5% damage. Next rank every eight MK."),
            TEXT("Grant this weapon 1,200 mastery XP. Repeat as needed.")};
        for(int32 I=0;I<9;++I)
        {
            const float X=502+246*(I%3), Y=137+131*(I/3);
            if (!(I%3)) Label(Etch?EtchTitles[I/3]:Tune?Sections[I/3]:Titles[I/3],X,Y-32,16,Grey);
            const int32 Action=Etch?18+I:Tune?9+I:I;
            const bool On=Action==ForgeRow;
            const bool Fitted=Etch?(I<6 && R.Engraving==I+1):Tune?(I<3?R.Frame==I+1:I<6?R.Tuning==I-2:I==6?R.Favorite:I==7&&P->FocusGun==Id):I<6 && (I<3?R.ChipA:R.ChipB)==1+I%3;
            const int32 Price=P->ForgeCost(Id,Action);
            const int32 Rank=I<3||I==6?R.RankA:R.RankB;
            const FLinearColor Accent=I<3?Ice:I<6?FLinearColor(.66f,.48f,1.f):Gold;
            Rect(X,Y,234,88,On?Accent:Panel);
            if(Fitted)Rect(X,Y,5,88,On?BG:Accent);
            Label(Etch?(I<6?P->EngravingName(I+1):EtchUpgrades[I-6]):Tune?Mods[I]:Chips[I],X+14,Y+7,21,On?BG:White);
            FString Detail;
            if (Etch)
            {
                if(I<6) Detail=P->EngravingText(Id,I+1);
                if(I==6) Detail=FString::Printf(TEXT("Rank %d of 5"),R.EngravingRank);
                if(I==7) Detail=FString::Printf(TEXT("Rank %d of 10"),R.Refinement);
                if(I==8) Detail=TEXT("+1,200 weapon XP");
            }
            else if (Tune) Detail=Descriptions[I];
            else if (I<6) Detail=FString::Printf(TEXT("%+d%% %s"),PerRank[I]*FMath::Max(1,Rank),Stats[I]);
            else if (I==8) Detail=R.Quality==UFluxSave::MaxRarity?TEXT("Maximum rarity"):FString(TEXT("To "))+Quality[R.Quality+1];
            else Detail=Rank==4?TEXT("Maximum rank"):Rank==0?TEXT("Empty slot"):FString::Printf(TEXT("Rank %d to %d"),Rank,Rank+1);
            Label(Detail,X+14,Y+35,16,On?BG:Grey);
            FString Cost=Fitted?TEXT("FITTED"):Price?FString::Printf(TEXT("%d ALLOY"),Price):I<6?TEXT("FREE SWAP"):TEXT("--");
            if (Tune && I==6) Cost=Fitted?TEXT("PINNED"):TEXT("FREE");
            if (Tune && I==7) Cost=Fitted?FString::Printf(TEXT("ACTIVE    %d / 3"),P->FocusProgress):FString(TEXT("FREE"));
            Label(Cost,X+14,Y+61,15,On?BG:Accent);
        }
        Rect(502,508,726,94,Panel);
        const FString Lock=P->ForgeLock(Id,ForgeRow);
        const int32 Cost=P->ForgeCost(Id,ForgeRow);
        const FString Choice=ForgeRow==15?FString(R.Favorite?TEXT("Remove favorite"):TEXT("Pin favorite")):
            ForgeRow==16?FString(P->FocusGun==Id?TEXT("Clear focus"):TEXT("Focus on this weapon")):
            Tune && ForgeRow<12 && R.Frame==ForgeRow-8?FString(TEXT("Return to standard for free")):Cost?FString::Printf(TEXT("Spend %d Alloy"),Cost):FString(TEXT("Swap for free"));
        Label(Lock.IsEmpty()?Choice:Lock,519,519,23,Lock.IsEmpty()?Ice:Gold);
        FString Hint=TEXT("Swap a chip at any time. Its slot keeps every rank.");
        if (Etch) Hint=EtchHelp[ForgeRow-18];
        else if (Tune) Hint=Help[ForgeRow-9];
        else if (ForgeRow==8) Hint=TEXT("Raise rarity and improve traits. Mastery and both chips stay.");
        else if (ForgeRow>=6)
        {
            const int32 Chip=ForgeRow==6?R.ChipA-1:R.ChipB+2;
            const int32 Rank=ForgeRow==6?R.RankA:R.RankB;
            Hint=Rank>0 && Rank<4 ? FString::Printf(TEXT("Next rank    %s   /   %+d%% %s"),Chips[Chip],PerRank[Chip]*(Rank+1),Stats[Chip]) :
                FString(TEXT("Socket upgrades unlock at MK 3, 7 and 12."));
        }
        if(!Practice&&!InRange&&ForgeOrder::Training(ForgeRow))
            Label(TEXT("X / F    Bulk training"),994,523,18,Ice);
        Label(Hint,519,560,17,Grey);
        const bool Switchable=!Practice&&!InRange&&StarKit::Switch(Id,P->TemperRank(Id));
        const int VaultZone=AuroraBook::Zone(Id);
        if(VaultZone>=0&&!Tune&&!Etch){
            const bool Learned=P->DungeonStage(VaultZone)>=2;
            const TCHAR* Requirement=Learned?TEXT("Active"):P->JourneyId==1?TEXT("Repeat on Veteran or find all 3 caches"):TEXT("MK 100");
            Label(FString::Printf(TEXT("%s   /   %s   /   %s"),AuroraBook::Perk(VaultZone,true),Requirement,
                AuroraBook::Effect(VaultZone,true)),49,620,16,Gold);
        }else if(BrassBook::Gun(Id)){
            Label(Practice||InRange?TEXT("Campaign only    /    Win drills to add new variants."):
                !Switchable?TEXT("Crit or technique marks for 4s. Kill 3 per sector. At 360 technique hits, choose mana or ammo."):
                R.Refract?TEXT("Both traits refill 1 round. Switch free for +5 mana. Shared lockout 1.25s."):
                TEXT("Both traits grant +5 mana. Switch free for 1 round. Shared lockout 1.25s."),49,620,16,Gold);
        }else if(StarKit::Gun(Id)){
            Label(Practice||InRange?FString(TEXT("Campaign only    /    Conduit opens at 60 technique hits.")):P->ConduitText(Id),49,620,16,Gold);
        }else
        if(!Tune&&!Etch&&(P->GlassGun(Id)||AuroraBook::Gun(Id)||AfterstormBook::Gun(Id)||Highwater::Gun(Id)||Archipelago::Gun(Id)||Arsenal::Gun(Id))){
            Label(Practice?TEXT("Temper advances in campaign only."):
                !Switchable?TEXT("At 360 technique hits, choose mana or faster spells. Free to switch."):
                R.Refract?TEXT("On both traits, cut longest spell timer by 0.5s. Switch for +5 mana."):
                TEXT("On both traits, gain 5 mana. Switch for 0.5s off longest spell timer."),49,620,16,Gold);
        }else
        Label(Etch?FString(TEXT("Each grade above Legendary adds 1 engraving power, up to +7 at Aurora.")):Tune && P->FocusGun>=0?FString::Printf(TEXT("FOCUS    %s     /     %d of 3 duplicates"),P->Gun(P->FocusGun).Name,P->FocusProgress):
            FString(TEXT("Earn Alloy from kills, duplicate finds and sector clears.")),49,620,16,Grey);
        Label(Etch?TEXT("LB / V    Return to sockets"):Tune?TEXT("LB / V    Engraving"):TEXT("LB / V    Calibration and favorites"),887,620,17,Ice);
        Label(TEXT("D-PAD / ARROWS    Select"),50,657,18,White);
        if(!InRange)Label(TEXT("VIEW / BKSP    Quickdraw"),293,657,16,Ice);
        Label(TEXT("A / ENTER    Apply"),536,657,18,Ice);
        if(Switchable)Label(R.Refract?TEXT("Y / C    Choose mana"):StarKit::Gun(Id)?TEXT("Y / C    Conduit"):BrassBook::Gun(Id)?TEXT("Y / C    Choose ammo"):TEXT("Y / C    Choose time"),768,657,18,Gold);
        Label(TEXT("B / TAB    Armory"),1027,657,18,White);
        return;
    }
    const auto* Player=Cast<AField>(HUD->GetOwningPawn());
    const auto* Mouse=Player&&FluxShelf::Active(*Player)?&Player->Pointer:nullptr;
    using ShelfKey=FluxShelf::EKey;
    auto Accent=[&](ShelfKey Key,bool Default=false)
    {
        const auto Cut=FluxShelf::Area(Key);
        const bool Hot=Mouse&&Cut.Has(Mouse->X,Mouse->Y);
        if(Hot||Default)
        {
            Rect(Cut.X,Cut.Y,Cut.W,Cut.H,Hot?FLinearColor(.047f,.19f,.226f):Panel);
            Rect(Cut.X,Cut.Y+Cut.H-2,Cut.W,2,Hot?Ice:Edge);
        }
    };
    for(auto K:{ShelfKey::Workshop,ShelfKey::Heroes,ShelfKey::Skills,ShelfKey::Title,
                ShelfKey::Spec,ShelfKey::Skins,
                ShelfKey::PageBack,ShelfKey::PageNext,ShelfKey::Sort})
        Accent(K);
    if(!Practice&&!InRange){Accent(ShelfKey::Grid);Accent(ShelfKey::Recent);}
    Accent(ShelfKey::Bench,true);Label(TEXT("L    Gunsmith"),390,50,16,Gold);
    Accent(ShelfKey::Edges,true);Label(TEXT("B    Melee"),266,50,16,Ice);
    Accent(ShelfKey::Forge,true);Accent(ShelfKey::Equip,true);Accent(ShelfKey::Resume,true);
    Label(TEXT("ARMORY"),49,43,39,White);
    if(!Practice&&!InRange&&P->WornHonor)Heirloom::Badge(*HUD,P->WornHonor,X0+U*231,Y0+U*65,U*16);
    Label(FString::Printf(TEXT("%02d / %02d   OWNED"),P->Owned.Num(),P->GunCount()),253,22,14,Ice);
    Label(Practice?TEXT("PRACTICE"):Stampable?TEXT("EXPEDITION"):TEXT("CAMPAIGN"),410,22,14,Practice?Gold:Grey);
    if(Stampable)Label(FString(TEXT("L3 / T   Forge    >    R3 / G   Patterns      /      "))+FWeaponPatterns::Hint(*P,Id),544,80,14,Gold);
    if(!Practice&&!InRange){
        Label(TEXT("HOME   Vault"),252,80,14,Grey);
        Label(TEXT("END   Recent"),348,80,14,Grey);
    }
    Label(TEXT("RT / P    Workshop"),544,58,17,Gold);
    Label(TEXT("R3 / H    Heroes"),734,58,17,Ice);
    Label(TEXT("RB / K    Skills"),892,58,17,Ice);
    Label(TEXT("VIEW / BACKSPACE    Title"),1032,58,15,Grey);

    Rect(48,102,360,485,Panel);
    Accent(ShelfKey::Previous,true);Accent(ShelfKey::Next,true);Accent(ShelfKey::Pin);
    Label(TEXT("<"),73,113,22,Ice,true);
    Label(Groups[Filter],168,117,FString(Groups[Filter]).Len()>15?15:17,White,true);
    Label(TEXT(">"),264,113,22,Ice,true);
    Label(Empty?TEXT("Showing all"):FString::Printf(TEXT("%02d / %02d"),Row+1,Items.Num()),348,120,15,Empty?Gold:Grey,true);
    const bool RequestsOn=!Practice&&P->Requests.Enabled;
    if(RequestsOn)Accent(ShelfKey::Request);
    if(RequestsOn) Label(P->Requests.Paid==P->Wave?TEXT("RS LEFT / N   Receipt"):TEXT("RS LEFT / N   Request"),65,150,15,Gold);
    else Label(TEXT("PRACTICE"),65,150,15,Grey);
    Label(P->Roll(Id).Favorite?TEXT("RS RIGHT / F   Unpin"):TEXT("RS RIGHT / F   Pin"),239,150,15,P->Roll(Id).Favorite?Gold:Ice);
    const int32 First=FMath::Clamp(Row-4,0,FMath::Max(0,Items.Num()-9));
    for (int32 J=First;J<FMath::Min(First+9,Items.Num());++J)
    {
        const int32 K=P->Owned[Items[J]];
        const float Y=183+(J-First)*43;
        const bool Focus=Row==J;
        const auto Color=P->LootColor(K);
        if(Mouse&&!Focus&&FluxShelf::Row(J-First).Has(Mouse->X,Mouse->Y))Rect(56,Y,334,39,Edge);
        if(Focus) Rect(56,Y,334,39,Color);
        else Rect(56,Y+4,3,31,Color);
        Label(K==Equipped ? TEXT(">") : P->Roll(K).Favorite?TEXT("*"):P->FocusGun==K?TEXT("+"):TEXT(""),66,Y+8,19,Focus?BG:Ice);
        Label(P->Gun(K).Name,85,Y+8,19,Focus?BG:Color);
        Label(FString::Printf(TEXT("MK %d"),P->GunLevel(K)),333,Y+10,15,Focus?BG:Grey,true);
    }
    if(RequestsOn&&Items.Num()<=6)
    {
        const bool Got=P->Requests.Paid==P->Wave;
        const int32 Want=Got?P->Requests.Received:P->Requests.Pending;
        Rect(62,452,333,116,Edge);Rect(62,452,3,116,Gold);
        Label(Got?TEXT("REQUEST DELIVERED"):Want>=0?TEXT("NEXT ELIGIBLE ELITE"):TEXT("CHOOSE YOUR NEXT GUN"),79,465,17,Gold);
        Label(Want>=0?FString(P->Gun(Want).Name):FString(TEXT("Flick the right stick left or press N.")),79,495,16,White);
        Label(Got?TEXT("Inspect your reward in the receipt."):Want>=0?P->Requests.Reason(*P,Want):FString(TEXT("Pick a permanent unlock or upgrade.")),79,529,15,Grey);
    }
    if(Items.Num()>9)
    {
        Rect(397,183,3,383,Edge);
        Rect(397,183+First*383.f/Items.Num(),3,9*383.f/Items.Num(),Ice);
    }
    Rect(425,102,446,485,Panel);
    Rect(425,102,446,3,Tint);
    Label(G.Name,444,116,32,White);
    Label(FString::Printf(TEXT("%s    /    %s    /    ITEM LV %d"),P->RarityName(Id),Groups[Group(G.Model)],P->Roll(Id).ItemLevel),445,157,17,Tint);
    Rect(442,188,412,133,FLinearColor(.072f,.122f,.17f));
    for(int32 J=0;J<13;++J) Rect(456+J*32,188,1,133,FLinearColor(.2f,.4f,.6f,.1f));
    for(int32 J=0;J<4;++J) Rect(442,206+J*32,412,1,FLinearColor(.2f,.4f,.6f,.1f));
    const FString Behavior=P->WeaponBehavior(Id);
    const bool Kiln=P->CanTemper(Id);
    if (Kiln)
    {
        Preview(Canvas,AuroraBook::Preview(Id,G.Model),FAuroraRig::InstrumentPreview(*P,Id),FVector2D(X0+U*648,Y0+U*231),U*.73f);
        Rect(442,274,412,47,Edge);
        Label(Behavior,648,277,16,Ice,true);
        const int Zone=AuroraBook::Zone(Id);
        if(Zone>=0)Label(FString::Printf(TEXT("%s    /    %s"),AuroraBook::Perk(Zone,false),AuroraBook::Effect(Zone,false)),648,299,14,Gold,true);
        else if(BrassBook::Gun(Id)&&!Practice&&!InRange)
            Label(FString(TEXT("Drill   /   "))+P->BrassHint(Id),648,299,14,Gold,true);
        else Label(Practice?TEXT("Temper only in campaign"):StarKit::Gun(Id)?TEXT("60 technique hits unlock Conduit   /   LS or T"):TEXT("Technique hits build Temper. Trigger both at MK 3+."),648,299,14,White,true);
    }
    else if (Behavior.IsEmpty()) Preview(Canvas,AuroraBook::Preview(Id,G.Model),FAuroraRig::InstrumentPreview(*P,Id),FVector2D(X0+U*648,Y0+U*254),U);
    else
    {
        Preview(Canvas,AuroraBook::Preview(Id,G.Model),FAuroraRig::InstrumentPreview(*P,Id),FVector2D(X0+U*648,Y0+U*240),U*.85f);
        Rect(442,292,412,29,Edge);
        Label(Behavior,648,296,16,Ice,true);
    }
    Rect(732,190,120,24,BG);
    Label(TEXT("Z   /   View 3D"),744,193,14,Ice);
    Label(Equipped==Id?TEXT("EQUIPPED"):FString(TEXT("VS    "))+P->Gun(Equipped).Name,446,337,17,Ice);
    Label(TEXT("STAT"),656,338,15,Grey);
    Label(TEXT("DELTA"),778,338,15,Grey);
    auto Stat=[&](int32 J,const FString& Name,const FString& Value,float Diff,bool Lower=false,int32 Digits=0)
    {
        const float Y=369+J*34;
        Rect(446,Y-5,402,1,Edge);
        Label(Name,446,Y,17,Grey);
        Label(Value,654,Y,17,White);
        if (FMath::Abs(Diff)<.005f || Id==Equipped) Label(TEXT("--"),783,Y,17,Grey);
        else
        {
            const FString Delta=Digits==2 ? FString::Printf(TEXT("%+.2f"),Diff) :
                Digits==1 ? FString::Printf(TEXT("%+.1f"),Diff) : FString::Printf(TEXT("%+.0f"),Diff);
            Label(Delta,775,Y,16,(Diff<0)==Lower?Ice:Red);
        }
    };
    Stat(0,TEXT("Base cycle DPS"),FString::Printf(TEXT("%.0f"),P->DPSFor(Id)),P->DPSFor(Id)-P->DPSFor(Equipped));
    Stat(1,TEXT("Damage per shot"),FString::Printf(TEXT("%.1f x%d"),P->DamageFor(Id),G.Pellets),
        P->DamageFor(Id)*G.Pellets-P->DamageFor(Equipped)*P->Gun(Equipped).Pellets,false,1);
    Stat(2,TEXT("Rounds / min"),FString::Printf(TEXT("%.0f"),60.f/P->IntervalFor(Id)),60.f/P->IntervalFor(Id)-60.f/P->IntervalFor(Equipped));
    Stat(3,TEXT("Capacity"),FString::FromInt(P->MagazineFor(Id)),P->MagazineFor(Id)-P->MagazineFor(Equipped));
    Stat(4,TEXT("Reload  /  sec"),FString::Printf(TEXT("%.2f"),P->ReloadFor(Id)),P->ReloadFor(Id)-P->ReloadFor(Equipped),true,2);
    Stat(5,TEXT("Spread  /  deg"),FString::Printf(TEXT("%.2f"),P->SpreadFor(Id)),P->SpreadFor(Id)-P->SpreadFor(Equipped),true,2);

    Rect(888,102,344,485,Panel);
    Label(TEXT("WEAPON MASTERY"),907,120,17,Ice);
    if (P->ArtPoints(Id)>0) Label(FString::Printf(TEXT("+%d ARTS"),P->ArtPoints(Id)),1110,120,16,Gold);
    const int32 Mk=P->GunLevel(Id),Tier=P->SignatureTier(Id);
    const int32 XPStart=10*(Mk-1)*(Mk+6);
    Label(FString::Printf(TEXT("MK %02d"),Mk),907,146,28,White);
    Label(FString::Printf(TEXT("%d / %d XP"),P->GunXP[Id]-XPStart,P->GunNextXP(Id)-XPStart),1028,155,15,Grey);
    Rect(907,192,303,5,Edge);
    Rect(907,192,303*(P->GunXP[Id]-XPStart)/float(FMath::Max(1,P->GunNextXP(Id)-XPStart)),5,Ice);
    Label(R.Tuning==3?TEXT("LINK   +18%"):TEXT("SIGNATURE"),907,218,16,Tint);
    for(int32 K=0;K<UFluxSave::MaxTier;++K) Rect(1058+K*11,225,8,6,K<Tier?Tint:Edge);
    Label(P->SignatureName(Id),907,242,26,White);
    Label(P->SignatureText(Id,false),907,279,17,White);
    Label(P->SignatureText(Id,true),907,305,17,Tier==1?Grey:White);
    Label(Tier==UFluxSave::MaxTier ? TEXT("MAX TIER    /    XVI") : FString::Printf(TEXT("TIER %d     /     NEXT AT MK %d"),Tier,P->TierLevel(Tier+1)),907,Kiln?326:335,15,Grey);
    if(Kiln)Label(P->TemperText(Id),907,346,14,Gold);
    Rect(907,366,303,1,Edge);
    Label(R.ActiveTrait>=0?TEXT("ALT TRAIT"):TEXT("ROLLED TRAITS"),907,383,16,R.ActiveTrait>=0?Gold:Tint);
    if (R.Engraving) Label(FString::Printf(TEXT("%s  %d"),P->EngravingName(R.Engraving),R.EngravingRank),1061,383,16,Gold);
    Label(P->AffixText(Id,false),907,410,17,P->Roll(Id).FirstValue?White:Grey);
    Label(P->AffixText(Id,true),907,436,17,P->Roll(Id).SecondValue?White:Grey);
    Rect(907,470,303,1,Edge);
    Accent(ShelfKey::Relics);
    Label(TEXT("X / R    BOSS RELICS"),907,486,16,Gold);
    Label(FFluxRelics::Summary(*P),907,515,16,White);
    Label(InRange?FString(TEXT("Preview boss rewards")):Practice?FString(TEXT("Pick a boss or try a relic")):P->TideActive(P->Relic)?(P->Relic==FluxRelic::Echo?FString(TEXT("Riptide   /   Nova then hit")):FString(TEXT("Threefold   /   Cast + 3 hits"))):FFluxRelics::Short(P->Relic),907,538,16,White);
    Label(FString::Printf(TEXT("Y / C   Classes     /     %s     /     %s core"),*P->CallingName(),P->SpecName()),51,604,17,Gold);
    Label(InRange?FString::Printf(TEXT("L3 / T    Forge     %d Alloy"),P->Alloy):FString::Printf(TEXT("L3/T   Forge + Wheel    %d Alloy"),P->Alloy),447,604,16,Ice);
    Label(FString::Printf(TEXT("A  %s      B  %s"),*SlotA,*SlotB),731,604,15,Grey);
    Label(TEXT("LT / U   Skins + 3D"),1081,604,16,Ice);
    Rect(48,638,1184,1,Edge);
    Label(TEXT("<   PG UP   /   Previous"),51,655,15,Ice);
    Label(TEXT("PG DN   /   Next   >"),238,655,15,Ice);
    Label(TEXT("D-pad or wheel    Browse      /      RS    Page"),48,30,12,Grey);
    if(Practice||InRange)Label(TEXT("LEFT / RIGHT   Filter"),455,655,15,White);
    else{
        Label(TEXT("Tap L/R   Filter"),455,643,15,White);
        Label(TEXT("Hold    < Log    Grid >"),455,665,15,Ice);
    }
    Label(FString(TEXT("LB / V   "))+Sorts[Sort],648,655,15,White);
    Label(TEXT("A / ENTER    Equip"),829,655,16,Ice);
    Label(TEXT("B / TAB    Resume"),1038,655,17,White);
}
