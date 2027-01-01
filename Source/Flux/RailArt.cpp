#include "RailArt.h"
#include "IsleSockets.h"
#include "GuardianHeartRules.h"
#include "CombatParts.h"
#include "DistrictProbe.h"
#include "SilverLayer.h"
#include "RedoubtArt.h"
#include "PassageMeshes.h"
#include "WatchMeshes.h"
#include "SummitParts.h"
#include "KeeperParts.h"
#include "TideParts.h"
#include "CustodianParts.h"
#include "OpalParts.h"
#include "SkylineFleet.h"
#include "AtlasCatalog.h"
#if defined(UE_BUILD_SHIPPING)
#include "IronfoldParts.h"
#endif
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace RailArt
{
namespace Detail
{
struct FFace
{
    FVector3f P[3];
    FColor Swatch;
};
static const FColor StaticMark(255,240,255);
static const FColor MovingMark(255,53,92);
static bool Supported(const FString& Name)
{
    if(Name.StartsWith(TEXT("rain_"),ESearchCase::CaseSensitive)){
        static const TCHAR* const PoolParts[]={
            TEXT("rain_00_needle"),TEXT("rain_00_turn"),
            TEXT("rain_01_needle"),TEXT("rain_01_turn"),
            TEXT("rain_02_needle"),TEXT("rain_02_turn"),
            TEXT("rain_03_needle"),TEXT("rain_03_turn"),
            TEXT("rain_04_needle"),TEXT("rain_04_turn"),
            TEXT("rain_05_needle"),TEXT("rain_05_turn"),
            TEXT("rain_06_needle"),TEXT("rain_06_turn"),
            TEXT("rain_07_needle"),TEXT("rain_07_turn"),
            TEXT("rain_08_needle"),TEXT("rain_08_turn"),
            TEXT("rain_09_needle"),TEXT("rain_09_turn"),
        };
        for(const auto* Part:PoolParts)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("heart_"),ESearchCase::CaseSensitive)){
        for(const auto* Form:GuardianHeart::Token)for(const auto* Part:{TEXT("rim"),TEXT("face"),TEXT("halo")})
            if(Name.Equals(FString::Printf(TEXT("heart_%s_%s"),ANSI_TO_TCHAR(Form),Part),ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("brassisl_"),ESearchCase::CaseSensitive)){
        for(const auto* Key:BrassIsles::Files)if(Name.Equals(ANSI_TO_TCHAR(Key),ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("standard_"),ESearchCase::CaseSensitive)){
        for(int I=0;I<3;++I)
            if(Name==FString::Printf(TEXT("standard_%d_port"),I)||Name==FString::Printf(TEXT("standard_%d_starboard"),I))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("victor_"),ESearchCase::CaseSensitive)){
        if(Name.Len()<12||Name[7]!='0'||Name[8]<'1'||Name[8]>'5'||Name[9]!='_')return false;
        if(Name.Len()==12)return (Name[10]=='0'||(Name[10]=='1'&&Name[11]<='3'))&&Name[11]>='0'&&Name[11]<='9';
        const FString Part=Name.Mid(10);
        for(const auto* Trim:{TEXT("crown"),TEXT("fin"),TEXT("dial")})
            if(Part.Equals(Trim,ESearchCase::CaseSensitive))return true;
        return false;
    }
    // First Watch uses the same animated jewel and palette channels as the
    // later pilots. Admit only the twelve fitted badges from KeelModels.inl.
    if(Name.StartsWith(TEXT("keel"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* Crests[]={
            TEXT("keel00_fitting"),TEXT("keel01_fitting"),TEXT("keel02_fitting"),TEXT("keel03_fitting"),
            TEXT("keel04_fitting"),TEXT("keel05_fitting"),TEXT("keel06_fitting"),TEXT("keel07_fitting"),
            TEXT("keel08_fitting"),TEXT("keel09_fitting"),TEXT("keel10_fitting"),TEXT("keel11_fitting")
        };
        for(auto* Key:Crests)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("suit_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* Fittings[]={
            TEXT("suit_hips"),TEXT("suit_spine"),TEXT("suit_chest"),TEXT("suit_neck"),
            TEXT("suit_upper"),TEXT("suit_fore"),TEXT("suit_palm"),TEXT("suit_thigh"),
            TEXT("suit_calf"),TEXT("suit_foot"),TEXT("suit_digit"),TEXT("suit_tip"),
            TEXT("suit_stage"),TEXT("suit_pilot_00"),TEXT("suit_pilot_01"),TEXT("suit_pilot_02"),
            TEXT("suit_pilot_03"),TEXT("suit_pilot_04"),TEXT("suit_pilot_05"),TEXT("suit_pilot_06"),
            TEXT("suit_pilot_07"),TEXT("suit_pilot_08"),TEXT("suit_pilot_09"),TEXT("suit_pilot_10"),
            TEXT("suit_pilot_11"),TEXT("suit_pilot_12"),TEXT("suit_pilot_13"),TEXT("suit_pilot_14"),
            TEXT("suit_pilot_15"),TEXT("suit_pilot_16"),TEXT("suit_pilot_17"),TEXT("suit_pilot_18"),
            TEXT("suit_pilot_19"),TEXT("suit_pilot_20"),TEXT("suit_pilot_21"),
            TEXT("suit_pilot_22"),TEXT("suit_pilot_23"),TEXT("suit_pilot_24"),TEXT("suit_pilot_25"),
            TEXT("suit_pilot_26"),TEXT("suit_pilot_27"),TEXT("suit_pilot_28"),TEXT("suit_pilot_29"),
            TEXT("suit_pilot_30"),TEXT("suit_pilot_31"),TEXT("suit_pilot_32"),TEXT("suit_pilot_33"),
            TEXT("suit_pilot_34"),TEXT("suit_pilot_35"),TEXT("suit_pilot_36"),TEXT("suit_pilot_37"),
            TEXT("suit_pilot_38"),TEXT("suit_pilot_39"),TEXT("suit_pilot_40"),TEXT("suit_pilot_41"),
            TEXT("suit_pilot_42"),TEXT("suit_pilot_43"),TEXT("suit_pilot_44"),TEXT("suit_pilot_45"),
            TEXT("suit_pilot_46"),TEXT("suit_pilot_47"),
            TEXT("suit_pilot_48"),TEXT("suit_pilot_49"),TEXT("suit_pilot_50"),TEXT("suit_pilot_51"),TEXT("suit_pilot_52"),TEXT("suit_pilot_53"),TEXT("suit_pilot_54"),TEXT("suit_pilot_55"),TEXT("suit_pilot_56"),TEXT("suit_pilot_57"),TEXT("suit_pilot_58"),TEXT("suit_pilot_59"),
            TEXT("suit_gear_000"),
            TEXT("suit_gear_001"),TEXT("suit_gear_002"),TEXT("suit_gear_003"),TEXT("suit_gear_004"),
            TEXT("suit_gear_005"),TEXT("suit_gear_006"),TEXT("suit_gear_007"),TEXT("suit_gear_008"),
            TEXT("suit_gear_009"),TEXT("suit_gear_010"),TEXT("suit_gear_011"),TEXT("suit_gear_012"),
            TEXT("suit_gear_013"),TEXT("suit_gear_014"),TEXT("suit_gear_015"),TEXT("suit_gear_016"),
            TEXT("suit_gear_017"),TEXT("suit_gear_018"),TEXT("suit_gear_019"),TEXT("suit_gear_020"),
            TEXT("suit_gear_021"),TEXT("suit_gear_022"),TEXT("suit_gear_023"),TEXT("suit_gear_024"),
            TEXT("suit_gear_025"),TEXT("suit_gear_026"),TEXT("suit_gear_027"),TEXT("suit_gear_028"),
            TEXT("suit_gear_029"),TEXT("suit_gear_030"),TEXT("suit_gear_031"),TEXT("suit_gear_032"),
            TEXT("suit_gear_033"),TEXT("suit_gear_034"),TEXT("suit_gear_035"),TEXT("suit_gear_036"),
            TEXT("suit_gear_037"),TEXT("suit_gear_038"),TEXT("suit_gear_039"),TEXT("suit_gear_040"),
            TEXT("suit_gear_041"),TEXT("suit_gear_042"),TEXT("suit_gear_043"),TEXT("suit_gear_044"),
            TEXT("suit_gear_045"),TEXT("suit_gear_046"),TEXT("suit_gear_047"),TEXT("suit_gear_048"),
            TEXT("suit_gear_049"),TEXT("suit_gear_050"),TEXT("suit_gear_051"),TEXT("suit_gear_052"),
            TEXT("suit_gear_053"),TEXT("suit_gear_054"),TEXT("suit_gear_055"),TEXT("suit_gear_056"),
            TEXT("suit_gear_057"),TEXT("suit_gear_058"),TEXT("suit_gear_059"),TEXT("suit_gear_060"),
            TEXT("suit_gear_061"),TEXT("suit_gear_062"),TEXT("suit_gear_063"),TEXT("suit_gear_064"),
            TEXT("suit_gear_065"),TEXT("suit_gear_066"),TEXT("suit_gear_067"),TEXT("suit_gear_068"),
            TEXT("suit_gear_069"),TEXT("suit_gear_070"),TEXT("suit_gear_071"),TEXT("suit_gear_072"),
            TEXT("suit_gear_073"),TEXT("suit_gear_074"),TEXT("suit_gear_075"),TEXT("suit_gear_076"),
            TEXT("suit_gear_077"),TEXT("suit_gear_078"),TEXT("suit_gear_079"),TEXT("suit_gear_080"),
            TEXT("suit_gear_081"),TEXT("suit_gear_082"),TEXT("suit_gear_083"),TEXT("suit_gear_084"),
            TEXT("suit_gear_085"),TEXT("suit_gear_086"),TEXT("suit_gear_087"),TEXT("suit_gear_088"),
            TEXT("suit_gear_089"),TEXT("suit_gear_090"),TEXT("suit_gear_091"),TEXT("suit_gear_092"),
            TEXT("suit_gear_093"),TEXT("suit_gear_094"),TEXT("suit_gear_095"),TEXT("suit_gear_096"),
            TEXT("suit_gear_097"),TEXT("suit_gear_098"),TEXT("suit_gear_099"),TEXT("suit_gear_100"),
            TEXT("suit_gear_101"),TEXT("suit_gear_102"),TEXT("suit_gear_103"),TEXT("suit_gear_104"),
            TEXT("suit_gear_105"),TEXT("suit_gear_106"),TEXT("suit_gear_107"),TEXT("suit_gear_108"),
            TEXT("suit_gear_109"),TEXT("suit_gear_110"),TEXT("suit_gear_111"),TEXT("suit_gear_112"),
            TEXT("suit_gear_113"),TEXT("suit_gear_114"),TEXT("suit_gear_115"),TEXT("suit_gear_116"),
            TEXT("suit_gear_117"),TEXT("suit_gear_118"),TEXT("suit_gear_119"),TEXT("suit_gear_120"),
            TEXT("suit_gear_121"),TEXT("suit_gear_122"),TEXT("suit_gear_123"),TEXT("suit_gear_124"),
            TEXT("suit_gear_125"),TEXT("suit_gear_126"),TEXT("suit_gear_127"),
            TEXT("suit_gear_128"),TEXT("suit_gear_129"),TEXT("suit_gear_130"),TEXT("suit_gear_131"),
            TEXT("suit_gear_132"),TEXT("suit_gear_133"),TEXT("suit_gear_134"),TEXT("suit_gear_135"),
            TEXT("suit_gear_136"),TEXT("suit_gear_137"),TEXT("suit_gear_138"),TEXT("suit_gear_139"),
            TEXT("suit_gear_140"),TEXT("suit_gear_141"),TEXT("suit_gear_142"),TEXT("suit_gear_143"),
            TEXT("suit_gear_144"),TEXT("suit_gear_145"),TEXT("suit_gear_146"),TEXT("suit_gear_147"),
            TEXT("suit_gear_148"),TEXT("suit_gear_149"),TEXT("suit_gear_150"),TEXT("suit_gear_151"),
            TEXT("suit_gear_152"),TEXT("suit_gear_153"),TEXT("suit_gear_154"),TEXT("suit_gear_155"),
            TEXT("suit_gear_156"),TEXT("suit_gear_157"),TEXT("suit_gear_158"),TEXT("suit_gear_159"),
            TEXT("suit_gear_160"),TEXT("suit_gear_161"),TEXT("suit_gear_162"),TEXT("suit_gear_163"),
            TEXT("suit_gear_164"),TEXT("suit_gear_165"),TEXT("suit_gear_166"),TEXT("suit_gear_167"),
            TEXT("suit_gear_168"),TEXT("suit_gear_169"),TEXT("suit_gear_170"),TEXT("suit_gear_171"),
            TEXT("suit_gear_172"),TEXT("suit_gear_173"),TEXT("suit_gear_174"),TEXT("suit_gear_175"),
            TEXT("suit_gear_176"),TEXT("suit_gear_177"),TEXT("suit_gear_178"),TEXT("suit_gear_179"),
            TEXT("suit_gear_180"),TEXT("suit_gear_181"),TEXT("suit_gear_182"),TEXT("suit_gear_183"),
            TEXT("suit_gear_184"),TEXT("suit_gear_185"),TEXT("suit_gear_186"),TEXT("suit_gear_187"),
            TEXT("suit_gear_188"),TEXT("suit_gear_189"),TEXT("suit_gear_190"),TEXT("suit_gear_191"),
            TEXT("suit_gear_192"),TEXT("suit_gear_193"),TEXT("suit_gear_194"),TEXT("suit_gear_195"),
            TEXT("suit_gear_196"),TEXT("suit_gear_197"),TEXT("suit_gear_198"),TEXT("suit_gear_199"),
            TEXT("suit_gear_200"),TEXT("suit_gear_201"),TEXT("suit_gear_202"),TEXT("suit_gear_203"),
            TEXT("suit_gear_204"),TEXT("suit_gear_205"),TEXT("suit_gear_206"),TEXT("suit_gear_207"),
            TEXT("suit_gear_208"),TEXT("suit_gear_209"),TEXT("suit_gear_210"),TEXT("suit_gear_211"),
            TEXT("suit_gear_212"),TEXT("suit_gear_213"),TEXT("suit_gear_214"),TEXT("suit_gear_215"),
            TEXT("suit_gear_216"),TEXT("suit_gear_217"),TEXT("suit_gear_218"),TEXT("suit_gear_219"),
            TEXT("suit_gear_220"),TEXT("suit_gear_221"),TEXT("suit_gear_222"),TEXT("suit_gear_223"),
            TEXT("suit_gear_224"),TEXT("suit_gear_225"),TEXT("suit_gear_226"),TEXT("suit_gear_227"),
            TEXT("suit_gear_228"),TEXT("suit_gear_229"),TEXT("suit_gear_230"),TEXT("suit_gear_231"),
            TEXT("suit_gear_232"),TEXT("suit_gear_233"),TEXT("suit_gear_234"),TEXT("suit_gear_235"),
            TEXT("suit_gear_236"),TEXT("suit_gear_237"),TEXT("suit_gear_238"),TEXT("suit_gear_239"),
            TEXT("suit_gear_240"),TEXT("suit_gear_241"),TEXT("suit_gear_242"),TEXT("suit_gear_243"),
            TEXT("suit_gear_244"),TEXT("suit_gear_245"),TEXT("suit_gear_246"),TEXT("suit_gear_247"),
            TEXT("suit_gear_248"),TEXT("suit_gear_249"),TEXT("suit_gear_250"),TEXT("suit_gear_251"),
            TEXT("suit_gear_252"),TEXT("suit_gear_253"),TEXT("suit_gear_254"),TEXT("suit_gear_255"),
            TEXT("suit_gear_256"),TEXT("suit_gear_257"),TEXT("suit_gear_258"),TEXT("suit_gear_259"),
            TEXT("suit_gear_260"),TEXT("suit_gear_261"),TEXT("suit_gear_262"),TEXT("suit_gear_263"),
            TEXT("suit_gear_264"),TEXT("suit_gear_265"),TEXT("suit_gear_266"),TEXT("suit_gear_267"),
            TEXT("suit_gear_268"),TEXT("suit_gear_269"),TEXT("suit_gear_270"),TEXT("suit_gear_271"),
            TEXT("suit_gear_272"),TEXT("suit_gear_273"),TEXT("suit_gear_274"),TEXT("suit_gear_275"),
            TEXT("suit_gear_276"),TEXT("suit_gear_277"),TEXT("suit_gear_278"),TEXT("suit_gear_279"),
            TEXT("suit_gear_280"),TEXT("suit_gear_281"),TEXT("suit_gear_282"),TEXT("suit_gear_283"),
            TEXT("suit_gear_284"),TEXT("suit_gear_285"),TEXT("suit_gear_286"),TEXT("suit_gear_287"),
            TEXT("suit_gear_288"),TEXT("suit_gear_289"),TEXT("suit_gear_290"),TEXT("suit_gear_291"),
            TEXT("suit_gear_292"),TEXT("suit_gear_293"),TEXT("suit_gear_294"),TEXT("suit_gear_295"),
            TEXT("suit_gear_296"),TEXT("suit_gear_297"),TEXT("suit_gear_298"),TEXT("suit_gear_299"),
            TEXT("suit_gear_300"),TEXT("suit_gear_301"),TEXT("suit_gear_302"),TEXT("suit_gear_303"),
            TEXT("suit_gear_304"),TEXT("suit_gear_305"),TEXT("suit_gear_306"),TEXT("suit_gear_307"),
            TEXT("suit_gear_308"),TEXT("suit_gear_309"),TEXT("suit_gear_310"),TEXT("suit_gear_311"),
            TEXT("suit_gear_312"),TEXT("suit_gear_313"),TEXT("suit_gear_314"),TEXT("suit_gear_315"),
            TEXT("suit_gear_316"),TEXT("suit_gear_317"),TEXT("suit_gear_318"),TEXT("suit_gear_319"),
        };
        for(auto* Key:Fittings)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("springworks_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* Machines[]={
            TEXT("springworks_bell_bell"),TEXT("springworks_bell_foot"),TEXT("springworks_bell_tongue"),
            TEXT("springworks_bell_yoke"),TEXT("springworks_jack_catch"),TEXT("springworks_jack_foot"),
            TEXT("springworks_jack_fork"),TEXT("springworks_jack_head"),TEXT("springworks_reel_bow"),
            TEXT("springworks_reel_cap"),TEXT("springworks_reel_flywheel"),TEXT("springworks_reel_foot"),
        };
        for(auto* Key:Machines)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("lastwatch_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* Engines[]={
            TEXT("lastwatch_anchor"),TEXT("lastwatch_bead"),TEXT("lastwatch_bill"),
            TEXT("lastwatch_buckle"),TEXT("lastwatch_cab"),TEXT("lastwatch_caudal"),
            TEXT("lastwatch_chain"),TEXT("lastwatch_comb"),TEXT("lastwatch_crop"),
            TEXT("lastwatch_derrick"),TEXT("lastwatch_drum"),TEXT("lastwatch_face"),
            TEXT("lastwatch_flight"),TEXT("lastwatch_fly"),TEXT("lastwatch_foot"),
            TEXT("lastwatch_guard"),TEXT("lastwatch_hock"),TEXT("lastwatch_jaw"),
            TEXT("lastwatch_keel"),TEXT("lastwatch_plume"),TEXT("lastwatch_pulley"),
            TEXT("lastwatch_ring"),TEXT("lastwatch_rod"),TEXT("lastwatch_roller"),
            TEXT("lastwatch_rope"),TEXT("lastwatch_rudder"),TEXT("lastwatch_sail"),
            TEXT("lastwatch_seed"),TEXT("lastwatch_shuttle"),TEXT("lastwatch_spine"),
            TEXT("lastwatch_torch"),TEXT("lastwatch_trace"),TEXT("lastwatch_track"),
            TEXT("lastwatch_upper"),TEXT("lastwatch_vent"),
        };
        for(auto* Key:Engines)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("marshal_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* Surveyor[]={
            TEXT("marshal_caliper"),TEXT("marshal_crown"),TEXT("marshal_dial"),
            TEXT("marshal_lantern"),TEXT("marshal_lens"),TEXT("marshal_nave"),
            TEXT("marshal_pendulum"),TEXT("marshal_piston"),TEXT("marshal_port"),
            TEXT("marshal_portpin"),TEXT("marshal_seal"),TEXT("marshal_shank"),
            TEXT("marshal_shoe"),TEXT("marshal_starboard"),TEXT("marshal_starpin"),
            TEXT("marshal_stay"),TEXT("marshal_thigh"),TEXT("marshal_visor"),
        };
        for(auto* Key:Surveyor)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("convoy_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* FieldParts[]={
            TEXT("convoy_ferry_anchor"),TEXT("convoy_ferry_bridge"),TEXT("convoy_ferry_drive"),
            TEXT("convoy_ferry_gap"),TEXT("convoy_ferry_hammer"),TEXT("convoy_ferry_hull"),
            TEXT("convoy_ferry_mark"),TEXT("convoy_ferry_rod"),TEXT("convoy_ferry_stack"),
            TEXT("convoy_ferry_vent"),TEXT("convoy_ferry_visor"),TEXT("convoy_ferry_wheel"),
            TEXT("convoy_ray_core"),TEXT("convoy_ray_fin"),TEXT("convoy_ray_fork"),
            TEXT("convoy_ray_halo"),TEXT("convoy_ray_hull"),TEXT("convoy_ray_line"),
            TEXT("convoy_ray_mark"),TEXT("convoy_ray_port"),TEXT("convoy_ray_relay"),
            TEXT("convoy_ray_rotor"),TEXT("convoy_ray_starboard"),TEXT("convoy_ray_tail"),
        };
        for(auto* Key:FieldParts)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("threadgate_"),ESearchCase::CaseSensitive))
        return Name==TEXT("threadgate_jamb")||Name==TEXT("threadgate_wheel")||
            Name==TEXT("threadgate_wing")||Name==TEXT("threadgate_sill");
    if(Name.StartsWith(TEXT("cfall_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* CourtParts[]={
            TEXT("cfall_regent_hull"),TEXT("cfall_regent_heart"),TEXT("cfall_regent_diadem"),
            TEXT("cfall_regent_ring"),TEXT("cfall_regent_tail"),TEXT("cfall_regent_aft"),
            TEXT("cfall_regent_rivet"),TEXT("cfall_regent_sail"),TEXT("cfall_regent_shoulder_l"),
            TEXT("cfall_regent_shoulder_r"),TEXT("cfall_regent_wrist_l"),TEXT("cfall_regent_wrist_r"),
            TEXT("cfall_regent_wing_l"),TEXT("cfall_regent_wing_r"),TEXT("cfall_regent_spar_l"),
            TEXT("cfall_regent_spar_r"),TEXT("cfall_regent_horn_l"),TEXT("cfall_regent_horn_r"),
            TEXT("cfall_regent_sash_l"),TEXT("cfall_regent_sash_r"),TEXT("cfall_furnace_hull"),
            TEXT("cfall_furnace_heart"),TEXT("cfall_furnace_diadem"),TEXT("cfall_furnace_ring"),
            TEXT("cfall_furnace_tail"),TEXT("cfall_furnace_aft"),TEXT("cfall_furnace_rivet"),
            TEXT("cfall_furnace_sail"),TEXT("cfall_furnace_shoulder_l"),TEXT("cfall_furnace_shoulder_r"),
            TEXT("cfall_furnace_wrist_l"),TEXT("cfall_furnace_wrist_r"),TEXT("cfall_furnace_wing_l"),
            TEXT("cfall_furnace_wing_r"),TEXT("cfall_furnace_spar_l"),TEXT("cfall_furnace_spar_r"),
            TEXT("cfall_furnace_horn_l"),TEXT("cfall_furnace_horn_r"),TEXT("cfall_furnace_sash_l"),
            TEXT("cfall_furnace_sash_r"),TEXT("cfall_toll_hull"),TEXT("cfall_toll_heart"),
            TEXT("cfall_toll_diadem"),TEXT("cfall_toll_ring"),TEXT("cfall_toll_tail"),
            TEXT("cfall_toll_aft"),TEXT("cfall_toll_rivet"),TEXT("cfall_toll_sail"),
            TEXT("cfall_toll_shoulder_l"),TEXT("cfall_toll_shoulder_r"),TEXT("cfall_toll_wrist_l"),
            TEXT("cfall_toll_wrist_r"),TEXT("cfall_toll_wing_l"),TEXT("cfall_toll_wing_r"),
            TEXT("cfall_toll_spar_l"),TEXT("cfall_toll_spar_r"),TEXT("cfall_toll_horn_l"),
            TEXT("cfall_toll_horn_r"),TEXT("cfall_toll_sash_l"),TEXT("cfall_toll_sash_r"),
            TEXT("cfall_prism_gate"),TEXT("cfall_prism_sky"),TEXT("cfall_shoal_gate"),
            TEXT("cfall_shoal_sky"),TEXT("cfall_coal_gate"),TEXT("cfall_coal_sky"),
            TEXT("cfall_ember_gate"),TEXT("cfall_ember_sky"),TEXT("cfall_garden_gate"),
            TEXT("cfall_garden_sky"),TEXT("cfall_lantern_gate"),TEXT("cfall_lantern_sky"),
            TEXT("cfall_key_salvo"),TEXT("cfall_key_arc"),TEXT("cfall_key_lance"),
        };
        for(const auto* Key:CourtParts)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("saltvow_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* DuelParts[]={
            TEXT("saltvow_lance_oyster"),TEXT("saltvow_lance_mask"),TEXT("saltvow_lance_belt"),
            TEXT("saltvow_lance_shell"),TEXT("saltvow_lance_port"),TEXT("saltvow_lance_starboard"),
            TEXT("saltvow_lance_fin"),TEXT("saltvow_lance_sash"),TEXT("saltvow_lance_thigh"),
            TEXT("saltvow_lance_shin"),TEXT("saltvow_lance_boot"),TEXT("saltvow_lance_upper"),
            TEXT("saltvow_lance_vambrace"),TEXT("saltvow_lance_fist"),TEXT("saltvow_vane_oyster"),
            TEXT("saltvow_vane_mask"),TEXT("saltvow_vane_belt"),TEXT("saltvow_vane_shell"),
            TEXT("saltvow_vane_port"),TEXT("saltvow_vane_starboard"),TEXT("saltvow_vane_fin"),
            TEXT("saltvow_vane_sash"),TEXT("saltvow_vane_thigh"),TEXT("saltvow_vane_shin"),
            TEXT("saltvow_vane_boot"),TEXT("saltvow_vane_upper"),TEXT("saltvow_vane_vambrace"),
            TEXT("saltvow_vane_fist"),TEXT("saltvow_halo_oyster"),TEXT("saltvow_halo_mask"),
            TEXT("saltvow_halo_belt"),TEXT("saltvow_halo_shell"),TEXT("saltvow_halo_port"),
            TEXT("saltvow_halo_starboard"),TEXT("saltvow_halo_fin"),TEXT("saltvow_halo_sash"),
            TEXT("saltvow_halo_thigh"),TEXT("saltvow_halo_shin"),TEXT("saltvow_halo_boot"),
            TEXT("saltvow_halo_upper"),TEXT("saltvow_halo_vambrace"),TEXT("saltvow_halo_fist"),
            TEXT("saltvow_mason_oyster"),TEXT("saltvow_mason_mask"),TEXT("saltvow_mason_belt"),
            TEXT("saltvow_mason_shell"),TEXT("saltvow_mason_port"),TEXT("saltvow_mason_starboard"),
            TEXT("saltvow_mason_fin"),TEXT("saltvow_mason_sash"),TEXT("saltvow_mason_thigh"),
            TEXT("saltvow_mason_shin"),TEXT("saltvow_mason_boot"),TEXT("saltvow_mason_upper"),
            TEXT("saltvow_mason_vambrace"),TEXT("saltvow_mason_fist"),
        };
        for(const auto* Key:DuelParts)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("glasswing_"),ESearchCase::CaseSensitive)||
       Name.StartsWith(TEXT("bellwing_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* WingParts[]={
            TEXT("glasswing_hull"),TEXT("glasswing_iris"),TEXT("glasswing_blade"),
            TEXT("glasswing_lace"),TEXT("glasswing_horn"),TEXT("glasswing_tail"),
            TEXT("glasswing_keel"),TEXT("glasswing_femur"),TEXT("glasswing_tibia"),
            TEXT("bellwing_hull"),TEXT("bellwing_iris"),TEXT("bellwing_blade"),
            TEXT("bellwing_lace"),TEXT("bellwing_horn"),TEXT("bellwing_tail"),
            TEXT("bellwing_keel"),TEXT("bellwing_femur"),TEXT("bellwing_tibia")
        };
        for(auto* Key:WingParts)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("shell_"),ESearchCase::CaseSensitive)){
        static constexpr const TCHAR* ShellParts[]={
            TEXT("shell_kilncrab_hull"),TEXT("shell_kilncrab_heart"),TEXT("shell_kilncrab_arm"),TEXT("shell_kilncrab_claw"),
            TEXT("shell_kilncrab_jaw"),TEXT("shell_kilncrab_stack"),TEXT("shell_kilncrab_thigh"),TEXT("shell_kilncrab_shin"),
            TEXT("shell_needletail_hull"),TEXT("shell_needletail_heart"),TEXT("shell_needletail_spine"),TEXT("shell_needletail_gun"),
            TEXT("shell_needletail_wing"),TEXT("shell_needletail_tine"),TEXT("shell_needletail_thigh"),TEXT("shell_needletail_shin")
        };
        for(auto* Key:ShellParts)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name==TEXT("broadside_vane"))return true;
    if(Name==TEXT("crossrail_tram_motion")||Name==TEXT("crossrail_fen_motion")||
       Name==TEXT("crossrail_cliff_motion"))return true;
    if(Name==TEXT("causeway_sun_wheel")||Name==TEXT("causeway_brine_wheel")||
       Name==TEXT("causeway_fig_wheel"))return true;
    if(Name.StartsWith(TEXT("skyline_"),ESearchCase::CaseSensitive))return SkylineFleet::Match(Name);
#if defined(UE_BUILD_SHIPPING)
    if(Name.StartsWith(TEXT("ironfold_"),ESearchCase::CaseSensitive))return Ironfold::Supported(Name);
#endif
    if(Name.StartsWith(TEXT("atlas_"),ESearchCase::CaseSensitive))return AtlasArt::Supported(Name);
    if(Name.StartsWith(TEXT("watchrig_"),ESearchCase::CaseSensitive))return RedoubtArt::Supported(Name);
    if(Name.StartsWith(TEXT("inlay"),ESearchCase::CaseSensitive)){
        for(int I=0;I<24;++I)if(Name==FString::Printf(TEXT("inlay%d"),I))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("pass_"),ESearchCase::CaseSensitive))return PassageParts::Supports(Name,false);
    if(Name.StartsWith(TEXT("watch_"),ESearchCase::CaseSensitive))return WatchParts::Supports(Name,false);
    if(Name.StartsWith(TEXT("semaphore_"),ESearchCase::CaseSensitive)){
        for(const TCHAR* Item:{TEXT("semaphore_chain_l"),TEXT("semaphore_chain_r"),
            TEXT("semaphore_arrows_l"),TEXT("semaphore_arrows_r"),TEXT("semaphore_seal_l"),
            TEXT("semaphore_seal_r"),TEXT("semaphore_tooth")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("sliprace_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Part:{TEXT("sliprace_sluice"),TEXT("sliprace_rotor"),TEXT("sliprace_coin"),
            TEXT("sliprace_grate"),TEXT("sliprace_tide"),TEXT("sliprace_spray")})
            if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("tithe_"),ESearchCase::CaseSensitive)){
        static const TCHAR* const Kit[]={TEXT("tithe_body"),TEXT("tithe_vane"),TEXT("tithe_tail"),
            TEXT("tithe_sail_l"),TEXT("tithe_sail_r"),TEXT("tithe_fork"),TEXT("tithe_cannon"),
            TEXT("tithe_coffer"),TEXT("tithe_lid")};
        for(const TCHAR* Part:Kit)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name==TEXT("furnace_disc")||Name==TEXT("furnace_cart")||
       Name==TEXT("furnace_turret")||Name==TEXT("furnace_barrel"))return true;
    if(Name.StartsWith(TEXT("estuary_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("estuary_weir"),TEXT("estuary_hive"),TEXT("estuary_turbine"),TEXT("estuary_ladle"),
           TEXT("estuary_reel"),TEXT("estuary_vane"),TEXT("estuary_packet"),TEXT("estuary_sail"),
           TEXT("estuary_courier"),TEXT("estuary_stamp"),TEXT("estuary_fruiting"),TEXT("estuary_wheel"),
           TEXT("estuary_bulb"),TEXT("estuary_armature"),TEXT("estuary_finlet"),
           TEXT("estuary_chest"),TEXT("estuary_lid"),TEXT("estuary_sign"),TEXT("estuary_grove")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("opera_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Sets[]={
        TEXT("opera_banner"),TEXT("opera_drum"),TEXT("opera_door"),TEXT("opera_lock"),
        TEXT("opera_badge"),TEXT("opera_irispoint"),TEXT("opera_mandala"),TEXT("opera_crown"),
        TEXT("opera_clapper"),TEXT("opera_basket"),TEXT("opera_drawer"),TEXT("opera_lid"),
        TEXT("opera_surf"),TEXT("opera_echo"),TEXT("opera_goblet"),TEXT("opera_lunette"),
        TEXT("opera_vellum")};
        for(const auto* N:Sets)if(Name.Equals(N,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("beacon_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("beacon_gallery"),TEXT("beacon_cap"),TEXT("beacon_fresnel"),TEXT("beacon_cog"),
            TEXT("beacon_wreck"),TEXT("beacon_cloth"),TEXT("beacon_flag"),TEXT("beacon_key"),TEXT("beacon_locker"),TEXT("beacon_sextant")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("tandem_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Drones[]={
            TEXT("tandem_cradle_hull"),
            TEXT("tandem_cradle_jaw_l"),
            TEXT("tandem_cradle_jaw_r"),
            TEXT("tandem_cradle_screw_l"),
            TEXT("tandem_cradle_screw_r"),
            TEXT("tandem_cradle_spool"),
            TEXT("tandem_cradle_trim_l"),
            TEXT("tandem_cradle_trim_r"),
            TEXT("tandem_cradle_winch_l"),
            TEXT("tandem_cradle_winch_r"),
            TEXT("tandem_finch_chin"),
            TEXT("tandem_finch_cowl"),
            TEXT("tandem_finch_fan_l"),
            TEXT("tandem_finch_fan_r"),
            TEXT("tandem_finch_hull"),
            TEXT("tandem_finch_iris"),
            TEXT("tandem_finch_spar_l"),
            TEXT("tandem_finch_spar_r"),
        };
        for(const TCHAR* Key:Drones)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("heirloom_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Caches[]={TEXT("heirloom_far"),TEXT("heirloom_case"),TEXT("heirloom_lid"),
            TEXT("heirloom_rose"),TEXT("heirloom_clasp"),TEXT("heirloom_seed")};
        for(const TCHAR* Item:Caches)if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("sky_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Areas[]={TEXT("sky_fair_"),TEXT("sky_bath_"),TEXT("sky_pear_"),TEXT("sky_ink_")};
        static const TCHAR* const Assets[]={TEXT("base"),TEXT("rotor"),TEXT("base_lo"),TEXT("rotor_lo"),TEXT("console"),
            TEXT("awning"),TEXT("portal"),TEXT("facade"),TEXT("story0"),TEXT("story1"),TEXT("story2"),TEXT("story3"),TEXT("story4"),TEXT("story5")};
        for(const TCHAR* Prefix:Areas)
        {
            if(!Name.StartsWith(Prefix,ESearchCase::CaseSensitive))continue;
            const FString Item=Name.Mid(FCString::Strlen(Prefix));
            for(const TCHAR* Suffix:Assets)if(Item.Equals(Suffix,ESearchCase::CaseSensitive))return true;
            return false;
        }
        return false;
    }
    if(Name.StartsWith(TEXT("wardenride_"),ESearchCase::CaseSensitive))return CustodianParts::Has(Name);
    if(Name.StartsWith(TEXT("opal_"),ESearchCase::CaseSensitive))return OpalParts::Has(Name);
    if(Name.StartsWith(TEXT("terrace_"),ESearchCase::CaseSensitive))return TideParts::Has(Name);
    if(Name.StartsWith(TEXT("keeper_"),ESearchCase::CaseSensitive))return BellKeeper::Supported(Name);
    if(Name.StartsWith(TEXT("summit_"),ESearchCase::CaseSensitive))return SummitParts::Has(Name);
    if(Name.StartsWith(TEXT("zenith_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Standards[]={
            TEXT("zenith_orbit_pack"),
            TEXT("zenith_orbit_port"),
            TEXT("zenith_orbit_star"),
            TEXT("zenith_relay_pack"),
            TEXT("zenith_relay_port"),
            TEXT("zenith_relay_star"),
            TEXT("zenith_thurible_pack"),
            TEXT("zenith_thurible_port"),
            TEXT("zenith_thurible_star"),
        };
        for(const TCHAR* Key:Standards)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("mael_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const WardenParts[]={
            TEXT("mael_h_arm"),
            TEXT("mael_h_foot"),
            TEXT("mael_h_heart"),
            TEXT("mael_h_hull"),
            TEXT("mael_h_jaw"),
            TEXT("mael_h_leg"),
            TEXT("mael_h_neck"),
            TEXT("mael_h_shin"),
            TEXT("mael_h_skull"),
            TEXT("mael_h_tail"),
            TEXT("mael_h_talon"),
            TEXT("mael_k_fang"),
            TEXT("mael_k_fin"),
            TEXT("mael_k_foot"),
            TEXT("mael_k_hose"),
            TEXT("mael_k_hull"),
            TEXT("mael_k_leg"),
            TEXT("mael_k_mantle"),
            TEXT("mael_k_pilot"),
            TEXT("mael_k_shin"),
            TEXT("mael_k_siphon"),
            TEXT("mael_k_streamer"),
            TEXT("mael_k_turbine"),
        };
        for(const TCHAR* Part:WardenParts)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    static const FString Stocks[]={TEXT("rail_leaf_"),TEXT("rail_oxide_"),TEXT("rail_codex_"),TEXT("rail_dusk_")};
    static const TCHAR* const Parts[]={TEXT("car"),TEXT("car_lo"),TEXT("rotor"),TEXT("beacon"),TEXT("beacon_lo"),
        TEXT("portal"),TEXT("facade"),TEXT("landing"),TEXT("story0"),TEXT("story1"),TEXT("story2"),TEXT("story3"),
        TEXT("story4"),TEXT("story5")};
    for(const FString& Stock:Stocks)
    {
        if(!Name.StartsWith(Stock,ESearchCase::CaseSensitive))continue;
        const FString Part=Name.Mid(Stock.Len());
        for(const TCHAR* Tail:Parts)if(Part.Equals(Tail,ESearchCase::CaseSensitive))return true;
        return false;
    }
    return false;
}
static bool Read(const FString& Name,TArray<FFace>& Faces,bool UnitPigments=false)
{
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
    DistrictProbe::FScope TraceRail(DistrictProbe::Rail,-1,&Name);
    DistrictProbe::FScope TraceIO(DistrictProbe::Disk);
#endif
    TArray<uint8> Bytes;
#if defined(UE_BUILD_SHIPPING)
    if(!CombatParts::Read(Name,Bytes))return false;
#else
    // The standalone geometry harnesses extract this reader without UE.
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"))))||
       Bytes.IsEmpty()||Bytes.Num()>1024*1024)return false;
#endif
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
    TraceIO.Finish();
#endif
    const uint8* P=Bytes.GetData();
    const uint8* End=P+Bytes.Num();
    auto Skip=[&](){while(P<End&&(*P==' '||*P=='\r'||*P=='\n'||*P=='\t'))++P;};
    auto Value=[&](float& Out)
    {
        Skip();
        const bool Minus=P<End&&*P=='-';
        if(Minus)++P;
        if(P>=End||*P<'0'||*P>'9')return false;
        int32 V=0,D=1;
        while(P<End&&*P>='0'&&*P<='9')
        {
            V=V*10+(*P++-'0');
            if(V>1024)return false;
        }
        if(P<End&&*P=='.')
        {
            ++P;
            if(P>=End||*P<'0'||*P>'9')return false;
            while(P<End&&*P>='0'&&*P<='9')
            {
                if(D>=1000)return false;
                V=V*10+(*P++-'0');D*=10;
            }
        }
        if(P<End&&*P!=' '&&*P!='\r'&&*P!='\n'&&*P!='\t')return false;
        Out=float(Minus?-V:V)/float(D);
        return true;
    };
    TArray<FFace> Temp;
    Temp.Reserve(FMath::Min(Bytes.Num()/56,9300));
    Skip();
    while(P<End)
    {
        if(Temp.Num()>=9300)return false;
        float A[12];
        for(float& X:A)if(!Value(X))return false;
        for(int32 I=0;I<3;++I)if(A[I]<0||A[I]>255||A[I]!=int32(A[I]))return false;
        FFace& F=Temp.AddDefaulted_GetRef();
        F.Swatch={uint8(A[0]),uint8(A[1]),uint8(A[2]),255};
        if(!UnitPigments&&F.Swatch.R==255&&F.Swatch!=MovingMark&&F.Swatch!=StaticMark)return false;
        for(int32 I=0;I<3;++I)F.P[I]={A[3*I+3],A[3*I+4],A[3*I+5]};
        if(FVector3f::CrossProduct(F.P[2]-F.P[0],F.P[1]-F.P[0]).SizeSquared()<1.e-9f)return false;
        Skip();
    }
    if(Temp.IsEmpty())return false;
    Faces=MoveTemp(Temp);
    return true;
}
// Baked-in local grime and salt streaking. Never use world space on moving stock.
// Evaluate at construction only. Masked lamps bypass this and retain their event color.
static FColor Finish(FColor Base,const FVector& P,const FVector& N)
{
    if(Base.A!=0)return Base;
    const double Grain=FMath::Sin(P.X*.251+P.Y*.179+P.Z*.095);
    const double Valley=FMath::Cos(P.X*.087+P.Y*.13)+.17*FMath::Sin(P.Z*.083);
    const double Runoff=FMath::Clamp((Valley-.75)*2.9,0.,1.)*(1.-FMath::Abs(N.Z));
    const double Deposit=FMath::Clamp(1.-P.Z/150.,0.,1.);
    const double Light=.993+.065*Grain+.08*N.Z-.105*Runoff-.079*Deposit;
    auto Channel=[&](uint8 C,double Fade){return uint8(FMath::Clamp(FMath::RoundToInt(C*Light+Fade*Deposit),0,255));};
    return FColor(Channel(Base.R,2.35),Channel(Base.G,1.5),Channel(Base.B,.83),0);
}
struct FBatch
{
    FProcMeshSection Data;
    FColor Key=FColor::Black;
    int32 PrevA=0,PrevB=0;
    void Add(const FFace& F,FColor Color)
    {
        const FVector A(F.P[0]),B(F.P[1]),C(F.P[2]);
        const FVector N=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
        const FVector V=FVector::CrossProduct(N,U);
        auto& Vert=Data.ProcVertexBuffer;
        auto Put=[&](const FVector& P)
        {
            const int32 I=Vert.AddDefaulted();
            auto& Vertex=Vert[I];
            Vertex.Position=P;
            Vertex.Normal=N;
            Vertex.Color=Finish(Color,P,N);
            Vertex.Tangent=FProcMeshTangent(U,false);
            Vertex.UV0=FVector2D(FVector::DotProduct(P,U)/150.,FVector::DotProduct(P,V)/150.);
            Data.SectionLocalBox+=P;
            return I;
        };
        const bool Fan=!Vert.IsEmpty()&&Vert[PrevA].Position==A&&Vert[PrevB].Position==C&&
            Vert[PrevA].Normal.Equals(N,1.e-6)&&Vert[PrevA].Color==Finish(Color,A,N);
        const int32 Old=PrevB;
        if(!Fan)PrevA=Put(A);
        PrevB=Put(B);
        Data.ProcIndexBuffer.Add(PrevA);Data.ProcIndexBuffer.Add(PrevB);Data.ProcIndexBuffer.Add(Fan?Old:Put(C));
    }
};
}
#include "CisternBatch.inl"

UMaterialInstanceDynamic* Load(UProceduralMeshComponent* Mesh,const FString& Name,FLinearColor Light,float Cull,bool Moving)
{
    using namespace Detail;
    if(Name.StartsWith(TEXT("cis_"),ESearchCase::CaseSensitive))
    {
        UMaterialInstanceDynamic* Lamp=nullptr;
        Mills::Assemble(Mesh,Name,Light,Cull,Moving,nullptr,Lamp);
        return Lamp;
    }
    if(!IsValid(Mesh)||!Supported(Name))return nullptr;
    check(IsInGameThread());
    // Cache only authored CPU data, bounded by the filename whitelist. No scene references.
    static TMap<FString,TArray<FFace>> Cache;
    auto* Faces=Cache.Find(Name);
    if(!Faces)
    {
        auto& Entry=Cache.Add(Name);
        if(!Read(Name,Entry))UE_LOG(LogTemp,Warning,TEXT("Railhead unavailable: %s"),*Name);
        Faces=&Entry;
    }
    if(Faces->IsEmpty())return nullptr;
    static const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
    auto* Paint=Basic?nullptr:FluxSilver::Gear();
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    auto* Default=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Default&&!Paint)return nullptr;
    if(!Signal)Signal=Default;
    if(!Signal)return nullptr;
    TArray<FBatch,TInlineAllocator<10>> Groups;
    const FColor StaticColor=(Light/FMath::Max(1.f,FMath::Max3(Light.R,Light.G,Light.B))).ToFColor(false);
    for(const auto& Face:*Faces)
    {
        const FColor Swatch=Face.Swatch;
        const bool Lamp=Swatch==StaticMark;
        const FColor Key=Paint&&Swatch!=MovingMark?FColor::Black:Swatch;
        auto* Batch=Groups.FindByPredicate([&](const FBatch& G){return G.Key==Key;});
        if(!Batch)
        {
            if(Groups.Num()>=10)return nullptr;
            Batch=&Groups.AddDefaulted_GetRef();Batch->Key=Key;
        }
        FColor Color=Lamp?StaticColor:FLinearColor::FromSRGBColor(Swatch).ToFColor(false);
        Color.A=Lamp?232:0;
        Batch->Add(Face,Color);
    }
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCullDistance(FMath::Max(0.f,Cull));
    Mesh->SetCastShadow(!Name.EndsWith(TEXT("_lo"))&&(Moving||Name.EndsWith(TEXT("_beacon"))));
    Mesh->ClearAllMeshSections();
    Mesh->EmptyOverrideMaterials();
    UMaterialInstanceDynamic* Cue=nullptr;
    for(int32 K=0;K<Groups.Num();++K)
    {
        auto& G=Groups[K];
        G.Data.bEnableCollision=false;
        Mesh->SetProcMeshSection(K,G.Data);
        if(Paint&&G.Key!=MovingMark){Mesh->SetMaterial(K,Paint);continue;}
        const bool Glow=G.Key==MovingMark||G.Key==StaticMark;
        auto* MID=UMaterialInstanceDynamic::Create(Glow?Signal:Default,Mesh);
        if(!MID)continue;
        MID->SetVectorParameterValue(TEXT("Color"),Glow?Light:FLinearColor::FromSRGBColor(G.Key));
        Mesh->SetMaterial(K,MID);
        if(G.Key==MovingMark)Cue=MID;
    }
    return Cue;
}
}

#include "MoonsailBatch.inl"
#include "MoonBatch.inl"

#include "EscortMetal.inl"
#include "VanguardBatch.inl"
#include "PursuitBatch.inl"
#include "RivetGuardBatch.inl"
#include "RivetArmsBatch.inl"
#include "CaravanBatch.inl"
#include "ThunderMetal.inl"
#include "DistrictWarm.inl"
