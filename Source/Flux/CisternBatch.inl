// Included in namespace RailArt after Detail (shares the validated parser and UV/paint builder).
namespace Mills
{
static bool Supported(const FString& Name,bool Merge)
{
    if(Merge&&Name.StartsWith(TEXT("rain_"),ESearchCase::CaseSensitive)){
        static const TCHAR* const PoolParts[]={
            TEXT("rain_00_collar"),TEXT("rain_00_pan"),
            TEXT("rain_01_collar"),TEXT("rain_01_pan"),
            TEXT("rain_02_collar"),TEXT("rain_02_pan"),
            TEXT("rain_03_collar"),TEXT("rain_03_pan"),
            TEXT("rain_04_collar"),TEXT("rain_04_pan"),
            TEXT("rain_05_collar"),TEXT("rain_05_pan"),
            TEXT("rain_06_collar"),TEXT("rain_06_pan"),
            TEXT("rain_07_collar"),TEXT("rain_07_pan"),
            TEXT("rain_08_collar"),TEXT("rain_08_pan"),
            TEXT("rain_09_collar"),TEXT("rain_09_pan"),
        };
        for(const auto* Part:PoolParts)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("coastrun_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Kinetic[]={
            TEXT("coastrun_stripe"),TEXT("coastrun_geyser"),TEXT("coastrun_paddle"),
            TEXT("coastrun_ray"),TEXT("coastrun_port"),TEXT("coastrun_starboard"),
            TEXT("coastrun_kite"),TEXT("coastrun_standard"),TEXT("coastrun_terrace"),
            TEXT("coastrun_seed")};
        for(const auto* Part:Kinetic)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("wildcoast_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Stem:{TEXT("wildcoast_lava_"),TEXT("wildcoast_tide_"),TEXT("wildcoast_island_"),
                              TEXT("wildcoast_dune_"),TEXT("wildcoast_team_"),TEXT("wildcoast_hill_")})
        {
            if(!Name.StartsWith(Stem,ESearchCase::CaseSensitive))continue;
            const FString Piece=Name.Mid(FCString::Strlen(Stem));
            return Piece.Equals(TEXT("landmark"),ESearchCase::CaseSensitive)||
                Piece.Equals(TEXT("grove"),ESearchCase::CaseSensitive)||
                Piece.Equals(TEXT("coast"),ESearchCase::CaseSensitive);
        }
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("crossrail_"),ESearchCase::CaseSensitive))
        return Name==TEXT("crossrail_tram_gate")||Name==TEXT("crossrail_fen_gate")||
               Name==TEXT("crossrail_cliff_gate")||Name==TEXT("crossrail_pad");
    if(Merge&&Name.StartsWith(TEXT("causeway_"),ESearchCase::CaseSensitive))
        return Name==TEXT("causeway_sun_frame")||Name==TEXT("causeway_sun_rose")||
               Name==TEXT("causeway_brine_frame")||Name==TEXT("causeway_brine_rose")||
               Name==TEXT("causeway_fig_frame")||Name==TEXT("causeway_fig_rose");
    if(Merge&&Name.StartsWith(TEXT("cartouche_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Inserts[]={
            TEXT("cartouche_bore_boot"),TEXT("cartouche_bore_shield"),
            TEXT("cartouche_dynamo_boot"),TEXT("cartouche_dynamo_shield"),
            TEXT("cartouche_locks_boot"),TEXT("cartouche_locks_shield"),
            TEXT("cartouche_nacre_boot"),TEXT("cartouche_nacre_shield"),
            TEXT("cartouche_spire_boot"),TEXT("cartouche_spire_shield"),
            TEXT("cartouche_weaver_boot"),TEXT("cartouche_weaver_shield")};
        for(const auto* Item:Inserts)if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("cis_illuminator_"),ESearchCase::CaseSensitive))
    {
        if(Merge)
            return Name==TEXT("cis_illuminator_foot")||Name==TEXT("cis_illuminator_guide")||
                Name==TEXT("cis_illuminator_bridge")||Name==TEXT("cis_illuminator_idle_lo");
        return Name==TEXT("cis_illuminator_reed")||Name==TEXT("cis_illuminator_swallow")||
            Name==TEXT("cis_illuminator_corona")||Name==TEXT("cis_illuminator_lens_console");
    }
    if(!Merge&&Name.StartsWith(TEXT("cis_stormseal_"),ESearchCase::CaseSensitive))
    {
        return Name.Equals(TEXT("cis_stormseal_buckler"),ESearchCase::CaseSensitive)||
               Name.Equals(TEXT("cis_stormseal_bolt_console"),ESearchCase::CaseSensitive)||
               Name.Equals(TEXT("cis_stormseal_flame_console"),ESearchCase::CaseSensitive);
    }
    if(!Merge&&Name.StartsWith(TEXT("cis_prizewind_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Part:{TEXT("cis_prizewind_bellows"),TEXT("cis_prizewind_bellows_arm"),
            TEXT("cis_prizewind_shuttle"),TEXT("cis_prizewind_shuttle_arm"),
            TEXT("cis_prizewind_turnkey"),TEXT("cis_prizewind_turnkey_arm")})
            if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("estuary_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("estuary_stem"),TEXT("estuary_fern"),TEXT("estuary_iris"),TEXT("estuary_fruit"),
           TEXT("estuary_grove"),TEXT("estuary_basket"),TEXT("estuary_glass"),TEXT("estuary_lintel"),
           TEXT("estuary_viaduct"),TEXT("estuary_ladder"),TEXT("estuary_grille"),TEXT("estuary_reed"),
           TEXT("estuary_barrel"),TEXT("estuary_crate"),TEXT("estuary_path"),TEXT("estuary_weather"),
           TEXT("estuary_shelf"),TEXT("estuary_shoal"),TEXT("estuary_cloud"),TEXT("estuary_rope"),
           TEXT("estuary_stream"),TEXT("estuary_delta"),TEXT("estuary_drain"),TEXT("estuary_hedge"),
           TEXT("estuary_gantry"),TEXT("estuary_vine"),TEXT("estuary_rib"),TEXT("estuary_bloom"),
           TEXT("estuary_elder"),TEXT("estuary_fin"),TEXT("estuary_court"),
    TEXT("estuary_water"),TEXT("estuary_comb"),TEXT("estuary_pearled"),TEXT("estuary_lightning"),
    TEXT("estuary_strut"),TEXT("estuary_risers"),TEXT("estuary_wildrice"),TEXT("estuary_lily"),
    TEXT("estuary_bract"),TEXT("estuary_orange"),TEXT("estuary_fulgur"),TEXT("estuary_lichen"),
    TEXT("estuary_pomelo"),TEXT("estuary_skiff"),TEXT("estuary_press"),TEXT("estuary_field"),
    TEXT("estuary_kite"),TEXT("estuary_hawser"),TEXT("estuary_pump")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("pass_"),ESearchCase::CaseSensitive))return PassageParts::Supports(Name,true);
    if(Merge&&Name.StartsWith(TEXT("watch_"),ESearchCase::CaseSensitive))return WatchParts::Supports(Name,true);
    if(Merge&&Name.StartsWith(TEXT("opera_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Sets[]={
        TEXT("opera_karst"),TEXT("opera_spire"),TEXT("opera_grotto"),TEXT("opera_sailshell"),
        TEXT("opera_prism"),TEXT("opera_twig"),TEXT("opera_reef"),TEXT("opera_fan"),
        TEXT("opera_stipe"),TEXT("opera_pearl"),TEXT("opera_steps"),TEXT("opera_traction"),
        TEXT("opera_rail"),TEXT("opera_finial"),TEXT("opera_pier"),TEXT("opera_cord"),
        TEXT("opera_ship"),TEXT("opera_beaconpost"),TEXT("opera_buoy"),TEXT("opera_entrance"),
        TEXT("opera_moulding"),TEXT("opera_portal"),TEXT("opera_pilaster"),TEXT("opera_corbel"),
        TEXT("opera_vault"),TEXT("opera_keystone"),TEXT("opera_skylight"),TEXT("opera_marquee"),
        TEXT("opera_kiosk"),TEXT("opera_roll"),TEXT("opera_bench"),TEXT("opera_curtain"),
        TEXT("opera_partition"),TEXT("opera_mirror"),TEXT("opera_wardrobe"),TEXT("opera_mask"),
        TEXT("opera_vanity"),TEXT("opera_lamp"),TEXT("opera_rack"),TEXT("opera_winch"),
        TEXT("opera_rope"),TEXT("opera_bridge"),TEXT("opera_spindle"),TEXT("opera_pipe"),
        TEXT("opera_plate"),TEXT("opera_stand"),TEXT("opera_support"),TEXT("opera_crawl"),
        TEXT("opera_nave"),TEXT("opera_choir"),TEXT("opera_relief"),TEXT("opera_tribune"),
        TEXT("opera_balcony"),TEXT("opera_shell"),TEXT("opera_chord"),TEXT("opera_pedestal"),
        TEXT("opera_radius"),TEXT("opera_score"),TEXT("opera_box"),TEXT("opera_wave"),
        TEXT("opera_roundel"),TEXT("opera_dial"),TEXT("opera_ribbon"),TEXT("opera_arch"),
        TEXT("opera_drapery"),TEXT("opera_filigree"),TEXT("opera_harp"),TEXT("opera_seam"),
        TEXT("opera_splice"),TEXT("opera_foot"),TEXT("opera_gill"),TEXT("opera_foil")};
        for(const auto* N:Sets)if(Name.Equals(N,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Merge&&Name.StartsWith(TEXT("beacon_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("beacon_garden"),TEXT("beacon_arch"),TEXT("beacon_isle"),TEXT("beacon_cutter"),TEXT("beacon_chime"),
            TEXT("beacon_basin"),TEXT("beacon_tablet"),TEXT("beacon_rose"),TEXT("beacon_stack")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    for(const TCHAR* Air:{TEXT("cis_draft_iris_"),TEXT("cis_draft_kiln_"),TEXT("cis_draft_snow_"),TEXT("cis_draft_cup_")})
    {
        if(!Name.StartsWith(Air,ESearchCase::CaseSensitive))continue;
        const FString Label=Name.Mid(FCString::Strlen(Air));
        return !Merge&&(Label.Equals(TEXT("mast"),ESearchCase::CaseSensitive)||Label.Equals(TEXT("vane"),ESearchCase::CaseSensitive));
    }
    for(const TCHAR* StemName:{TEXT("cis_spire_"),TEXT("cis_bore_"),TEXT("cis_locks_")})
    {
        if(!Name.StartsWith(StemName,ESearchCase::CaseSensitive))continue;
        const FString Label=Name.Mid(FCString::Strlen(StemName));
        if(Label==TEXT("horizon"))return true;
        if(!Merge)
        {
            if(Label==TEXT("pediment")||Label==TEXT("seal"))return true;
            if(FCString::Strcmp(StemName,TEXT("cis_spire_"))==0)
                for(const TCHAR* Shape:{TEXT("solarium"),TEXT("meridian"),TEXT("glint")})
                    if(Label==Shape)return true;
            if(FCString::Strcmp(StemName,TEXT("cis_bore_"))==0)
                for(const TCHAR* Shape:{TEXT("press"),TEXT("eccentric"),TEXT("ram"),TEXT("ladle")})
                    if(Label==Shape)return true;
            if(FCString::Strcmp(StemName,TEXT("cis_locks_"))==0)
                for(const TCHAR* Shape:{TEXT("aqueduct"),TEXT("glassfin"),TEXT("reef"),TEXT("tack"),TEXT("rudder")})
                    if(Label==Shape)return true;
        }
        for(const TCHAR* Slot:{TEXT("stack"),TEXT("niche"),TEXT("branch"),TEXT("header"),TEXT("mural"),TEXT("relief")})
            if(Label.Equals(Slot,ESearchCase::CaseSensitive))return true;
        if(Merge)return false;
        for(const TCHAR* Kind:{TEXT("machine"),TEXT("arm"),TEXT("console"),TEXT("one"),TEXT("two"),TEXT("three"),
            TEXT("chest"),TEXT("lid"),TEXT("leaf"),TEXT("exit_console")})
            if(Label.Equals(Kind,ESearchCase::CaseSensitive))return true;
        return false;
    }
    for(const TCHAR* PrefixName:{TEXT("cis_pearl_"),TEXT("cis_ohm_"),TEXT("cis_weft_")})
    {
        if(!Name.StartsWith(PrefixName,ESearchCase::CaseSensitive))continue;
        const FString Part=Name.Mid(FCString::Strlen(PrefixName));
        if(Part==TEXT("cradle"))return true;
        if(!Merge&&(Part==TEXT("crown_console")||Part==TEXT("tread_console")))return true;
        for(const TCHAR* Surface:{TEXT("post"),TEXT("vault"),TEXT("choir"),TEXT("frieze"),TEXT("dish")})
            if(Part.Equals(Surface,ESearchCase::CaseSensitive))return true;
        if(Merge)return false;
        for(const TCHAR* Suffix:{TEXT("console"),TEXT("iris"),TEXT("ring"),TEXT("dial"),TEXT("flag"),TEXT("rug"),TEXT("key")})
            if(Part.Equals(Suffix,ESearchCase::CaseSensitive))return true;
        return false;
    }
    for(const TCHAR* Wing:{TEXT("cis_silk_"),TEXT("cis_nacre_"),TEXT("cis_vane_")})
    {
        if(!Name.StartsWith(Wing,ESearchCase::CaseSensitive))continue;
        const FString Part=Name.Mid(FCString::Strlen(Wing));
        for(const TCHAR* Key:{TEXT("eave"),TEXT("shrine"),TEXT("sky"),TEXT("stall"),TEXT("apron"),TEXT("foyer"),TEXT("portal"),TEXT("facade"),TEXT("plate")})
            if(Part.Equals(Key,ESearchCase::CaseSensitive))return true;
        if(Merge)return false;
        for(const TCHAR* Key:{TEXT("base"),TEXT("base_lo"),TEXT("rotor"),TEXT("rotor_lo"),TEXT("sail"),TEXT("seal"),TEXT("gust")})
            if(Part.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("cis_bed_"),ESearchCase::CaseSensitive))
        return !Merge&&(Name==TEXT("cis_bed_wheel")||Name==TEXT("cis_bed_console")||Name==TEXT("cis_bed_seed")||Name==TEXT("cis_bed_alert"));
    for(const TCHAR* Stem:{TEXT("cis_palm_"),TEXT("cis_copper_"),TEXT("cis_ceramic_"),TEXT("cis_citrus_")})
    {
        if(!Name.StartsWith(Stem,ESearchCase::CaseSensitive))continue;
        const FString Asset=Name.Mid(FCString::Strlen(Stem));
        if(Asset==TEXT("bough")||Asset==TEXT("arch")||Asset==TEXT("garland"))return true;
        if(Asset==TEXT("carrier"))return !Merge;
        if(Merge)return false;
        for(const TCHAR* Item:{TEXT("base"),TEXT("base_lo"),TEXT("rotor"),TEXT("rotor_lo"),TEXT("portal"),TEXT("facade"),TEXT("story0"),TEXT("story1"),TEXT("story2")})
            if(Asset.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    const TCHAR* Prefix=Name.StartsWith(TEXT("cis_clock_"),ESearchCase::CaseSensitive)?TEXT("cis_clock_"):TEXT("cis_reservoir_");
    if(!Name.StartsWith(Prefix,ESearchCase::CaseSensitive))return false;
    const FString Item=Name.Mid(FCString::Strlen(Prefix));
    static const TCHAR* const Names[]={TEXT("rail"),TEXT("endpost"),TEXT("rib"),TEXT("base"),TEXT("rotor"),
        TEXT("base_lo"),TEXT("rotor_lo"),TEXT("portal"),TEXT("facade"),TEXT("console"),TEXT("valve"),
        TEXT("story0"),TEXT("story1"),TEXT("story2"),TEXT("story3"),TEXT("story4")};
    for(int32 I=0;I<(Merge?3:16);++I)if(Item.Equals(Names[I],ESearchCase::CaseSensitive))return true;
    return false;
}

static bool Assemble(UProceduralMeshComponent* Mesh,const FString& Name,FLinearColor Light,float Cull,bool Moving,
                     const TArray<FTransform>* Instances,UMaterialInstanceDynamic*& Cue)
{
    using namespace Detail;
    check(IsInGameThread());
    if(!IsValid(Mesh)||!Supported(Name,Instances!=nullptr)||!FMath::IsFinite(Cull)||
       !FMath::IsFinite(Light.R)||!FMath::IsFinite(Light.G)||!FMath::IsFinite(Light.B)||!FMath::IsFinite(Light.A))return false;
    static TMap<FString,TArray<FFace>> Cache;
    auto* Faces=Cache.Find(Name);
    if(!Faces)
    {
        TArray<FFace> Temp;
        if(!Read(Name,Temp))return false;
        const bool HasKey=Temp.FindByPredicate([](const FFace& F){return F.Swatch==MovingMark;})!=nullptr;
        if(HasKey!=Name.EndsWith(TEXT("_console")))return false;
        Faces=&Cache.Add(Name,MoveTemp(Temp));
    }
    if(Instances)
    {
        if(Instances->IsEmpty()||Instances->Num()>128||Faces->Num()*Instances->Num()>32768)return false;
        for(const FTransform& T:*Instances)
            if(T.ContainsNaN()||!T.GetRotation().IsNormalized()||T.GetScale3D().GetMin()<.025||
               T.GetScale3D().GetMax()>12.||T.GetTranslation().GetAbsMax()>1.e6)return false;
    }
    const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
    auto* Paint=Basic?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cistern.M_Cistern"),nullptr,LOAD_NoWarn);
    if(!Paint&&!Basic)Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    auto* Default=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Signal)Signal=Default;
    if(!Paint&&!Default)return false;
    TArray<FBatch,TInlineAllocator<10>> Groups;
    const FColor StaticColor=(Light/FMath::Max(1.f,FMath::Max3(Light.R,Light.G,Light.B))).ToFColor(false);
    const int32 Count=Instances?Instances->Num():1;
    for(int32 Index=0;Index<Count;++Index)
    {
        const FTransform* Placement=Instances?&(*Instances)[Index]:nullptr;
        for(const auto& Face:*Faces)
        {
            const FColor Swatch=Face.Swatch;
            const bool Lamp=Swatch==StaticMark;
            const FColor Key=Paint&&Swatch!=MovingMark?FColor::Black:Swatch;
            auto* Group=Groups.FindByPredicate([&](const FBatch& G){return G.Key==Key;});
            if(!Group)
            {
                if(Groups.Num()>=10)return false;
                Group=&Groups.AddDefaulted_GetRef();Group->Key=Key;
            }
            FColor Color=Lamp?StaticColor:FLinearColor::FromSRGBColor(Swatch).ToFColor(false);
            Color.A=Lamp?232:0;
            if(!Placement){Group->Add(Face,Color);continue;}
            FFace Placed=Face;
            for(FVector3f& P:Placed.P)P=FVector3f(Placement->TransformPosition(FVector(P)));
            const FVector3f Area=FVector3f::CrossProduct(Placed.P[2]-Placed.P[0],Placed.P[1]-Placed.P[0]);
            if(Area.SizeSquared()<=1.e-8f)return false;
            Group->Add(Placed,Color);
        }
    }
    // Do not replace an existing display unless every section has a valid material.
    UMaterialInterface* Materials[10]={};
    UMaterialInstanceDynamic* LampMID=nullptr;
    for(int32 K=0;K<Groups.Num();++K)
    {
        const FColor Key=Groups[K].Key;
        if(Paint&&Key!=MovingMark){Materials[K]=Paint;continue;}
        const bool Glow=Key==MovingMark||Key==StaticMark;
        if(Glow&&!Signal)return false;
        auto* MID=UMaterialInstanceDynamic::Create(Glow?Signal:Default,Mesh);
        if(!MID)return false;
        MID->SetVectorParameterValue(TEXT("Color"),Glow?Light:FLinearColor::FromSRGBColor(Key));
        if(Key==MovingMark)LampMID=MID;
        Materials[K]=MID;
    }
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCullDistance(FMath::Max(0.f,Cull));
    Mesh->SetCastShadow(!Name.EndsWith(TEXT("_lo"))&&(Moving||Name.EndsWith(TEXT("_base"))));
    Mesh->ClearAllMeshSections();
    Mesh->EmptyOverrideMaterials();
    for(int32 K=0;K<Groups.Num();++K)
    {
        Groups[K].Data.bEnableCollision=false;
        Mesh->SetProcMeshSection(K,Groups[K].Data);
        Mesh->SetMaterial(K,Materials[K]);
    }
    Cue=LampMID;
    return true;
}
}

bool Batch(UProceduralMeshComponent* Mesh,const FString& Name,FLinearColor Light,float Cull,const TArray<FTransform>& Instances)
{
    UMaterialInstanceDynamic* Ignored=nullptr;
    return Mills::Assemble(Mesh,Name,Light,Cull,false,&Instances,Ignored);
}
