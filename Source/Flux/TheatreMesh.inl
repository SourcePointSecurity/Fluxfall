// Kept in the same order as EKit and validated against actual face counts.
static constexpr const TCHAR* Keys[]={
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
static constexpr int Sizes[]={128,126,128,22,128,26,48,93,58,128,128,128,128,128,105,85,45,97,126,11,95,11,56,128,48,42,43,4,23,128,97,21,128,30,86,25,25,128,40,27,128,62,92,67,75,128,93,120,51,14,28,101,65,15,128,39,75,128,128,128,9,14,73,49,55,75,67,128,128,97,67,113};
static_assert(UE_ARRAY_COUNT(Keys)==DecorCount&&UE_ARRAY_COUNT(Sizes)==DecorCount);
