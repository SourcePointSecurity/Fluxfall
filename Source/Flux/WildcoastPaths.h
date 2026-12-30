#pragma once
#include "WildcoastRules.h"

namespace Wildcoast
{
// A/a, U/u = horizontal and vertical ridge, W/w = double hall, @ = objective.
// ! = tide well, P = landmark, L = shelf, s = outcrop, - = ford, . = blind.
// S/> always face the east runway. Mirroring uses the physical construction seed.
inline constexpr const char* Lots[Count][9]={
    // Lava Fields
    // Crossroads / broken central caldera, paired east-west crossings.
    {"Ww-L-L-Ww","V.@P-P@.T","P-Aa!Aa-P","B-Ls-sL-B","--!sS>!--","B-Ls-sL-B","P-Aa-Aa-P","T.@P-P@.V","s.B-L-B.s"},
    // Twin Spires / elevated parallel races flanking a pair of vents.
    {"B-LWw-L-B","V@U-P-U@T","s-uB!Bu-s","-L-P-P-L-","B!s-S>-!B","-L-P-P-L-","s-UB-BU-s","T@u-P-u@V","Ww-sLs-Ww"},
    // Substation / dogleg footbridges and narrow melt channels.
    {"L-BP!PB-L","Ww--s--Ww","V@LAa-L@T","-P-s-P-B-","s-B-S>-!s","-P-s-B-P-","T@L-AaL@V","P-s---s-P","WwBL!LBWw"},
    // Glassworks / four kilns shelter an angled crucible.
    {"Ww-P-B-Ww","T@L-AaL@V","-P-ULU-P-","B-!usu!-B","s-L-S>-Ls","B--UsU--B","-P-u!u-P-","V@LAa-L@T","s.B-L-B.s"},
    // Floodwater
    // Slipstream / three parallel flooded spillways.
    {"WwB-s-BWw","L@U-T-U@P","V-u-P-u-L","s-!B-L!-s","B---S>--B","s-UB-LU-s","T-u-!-u-V","P@L-s-L@L","WwB-P-BWw"},
    // Breakwater / surf channel crossing west to east.
    {"VBP-T-PBV","Ww.L!L.Ww","s@-U-U-@s","-L-u-u-L-","--!-S>!--","-L-Aa--L-","s@B-P-B@s","B-Aa-Aa-B","T-P-V-P-T"},
    // Aqueduct / raised causeways at staggered heights.
    {"Ww-PLP-Ww","B-@-!-@-B","sUL-Aa-Ls","-uB-P-BU-","T!--S>-uV","-UL-P-B!-","suL-Aa-Ls","B-@---@-B","Ww-PTP-Ww"},
    // Sunken Court / flooded square between four gatehouses.
    {"T-WwPWw-T","B@L-!-L@B","s-P---P-s","-ULAa-LU-","!u--S>-u!","-BL-AaLB-","s-P---P-s","V@L-P-L@V","Ww-BsB-Ww"},
    // Palm Island
    // Freight Row / raised cargo bridges and wet piers.
    {"Ww-V-T-Ww","B@L-P-L@B","-U-Aa--U-","su-!-P-us","T-P-S>!-V","sU-B-P-Us","-u--Aa-u-","B@L-!-L@B","Ww-T-V-Ww"},
    // Canopy Walk / sandbars through paired coconut groves.
    {"sL-P-P-Ls","V@-Aa--@T","P-BL!LB-P","WwU-s-UWw","L-u-S>u-L","s-!-L-!-s","P-BL-LB-P","T@--Aa-@V","Ww-LsL-Ww"},
    // Old Quarter / narrow streets feed three shell banks.
    {"Ww-U-P-Ww","T.@uL-@.B","P-L-!--UP","B.sP-B.u-","--!-S>-!V","-U.B-Ps.B","Pu---PL-P","B.@-LU@.T","Ww-P-u-Ww"},
    // Railhead / split passenger jetty over shallow water.
    {"T-BWw-B-T","s@--P--@s","L-Aa!Aa-L","B.P-L-P.B","---sS>---","s!P-L-P!s","L-Aa-Aa-L","V@--P--@V","WwBs-sBWw"},
    // Ochre Desert
    // Tangle Market / dunes between shaded trade stalls.
    {"V-WwTWw-P","s@L---L@B","BU-U-P-Us","-u-u!L-u-","P!B-S>-!T","-s-Aa--s-","BLU-PLU-s","s@u-B-u@B","Ww-P-P-Ww"},
    // Meridian / pilgrimage paths cross a buried bridge.
    {"WwB-P-BWw","T@L-B-L@V","sUP-!-PUs","-u-Us-Uu-","-L!uS>u!L","-B-L-L-B-","sPAa-AaPs","V@L---L@T","Ww-sPs-Ww"},
    // Aster Yard / outlying courtyards shelter a sand quarry.
    {"P-WwLWw-P","B@--s--@V","s-B!L!B-s","LU-P-P-UL","-u--S>-u-","T-L--Aa-V","s-BP!PB-s","V@-Aa--@B","Ww-PLP-Ww"},
    // Reliquary / sandstone nave with sheltered wings.
    {"Ww-LPL-Ww","B@U-P-U@B","s-u!L-u-s","LP-Aa--PL","V!-sS>s!T","LP--Aa-PL","s-U-L-U-s","B@u-P-u@B","Ww-LPL-Ww"},
    // Halo Stadium
    // The Commons / broad north-south pitch.
    {"Ww-BLB-Ww","L@-Aa--@L","V-P---P-T","BU-!-!-UB","su--S>-us","Bs-----sB","T-P-!-P-V","L@--Aa-@L","Ww-BLB-Ww"},
    // Arcade / short bowling lanes across the pitch.
    {"sB-LVL-Bs","Ww@---@Ww","P-Aa!Aa-P","B-s---s-B","L-!-S>!-L","B-s---s-B","P-Aa-Aa-P","Ww@---@Ww","sB-LTL-Bs"},
    // Ring Road / running track with gates and inner midfield.
    {"B-P-T-P-B","Ww@-!-@Ww","s------Us","L-U-P-UuL","V!u-S>u!V","L--B-B--L","s-Aa-Aa-s","Ww@---@Ww","B-P-T-P-B"},
    // Halo / twin elevated team entrances.
    {"WwLBPBLWw","T@-Aa--@V","B-P---P-B","sU-!-!-Us","Lu--S>-uL","sP-----Ps","B-P-!-P-B","V@--Aa-@T","WwLBPBLWw"},
    // Cloud Hills
    // Switchback / staggered summit walks.
    {"Ww-P-L-Ww","T@UL--U@V","sBu-!PuBs","LP-Aa--BL","s!--S>-!s","LB--Aa-PL","s-UP--U-s","V@u--Lu@T","Ww-L-P-Ww"},
    // Overpass / opposing spurs across forested gullies.
    {"TBs-P-sBV","Ww@---@Ww","P-UL!LU-P","L-u-P-u-L","--!-S>!--","L-U-P-U-L","P-uL-Lu-P","Ww@---@Ww","VBL-P-LBT"},
    // Windfarm / a ring of turbine ridges.
    {"WwBPTPBWw","B@L-!-L@V","sAasPsAas","PL-Us-ULP","V!-uS>u!T","PL-----LP","sAasPsAas","T@L---L@B","Ww-PVP-Ww"},
    // Signal Hill / staggered lookouts with a central rise.
    {"WwLBLBLWw","T@-U!-U@V","sLPu-LuPs","B--P-P--B","s-!-S>!-s","BP--Aa-LB","sLU--PU-s","V@u---u@T","WwLBLBLWw"},
};

constexpr bool Recognized(char C)
{
    for(char V:"AaUuWw@!PLs-.S>BVT")if(C&&V==C)return true;
    return false;
}
constexpr bool ValidTiles(const char* const (&Blocks)[9])
{
    int Bells=0,Rooms=0,Bridges=0,Flanks=0,Starts=0,Doors=0;
    int Signs=0,Fords=0,Coves=0,Shelves=0,Banks=0,Transits=0,Shelters=0;
    for(int Y=0;Y<9;++Y)
    {
        if(Blocks[Y][9])return false;
        for(int X=0;X<9;++X)
        {
            const char C=Blocks[Y][X];
            if(!Recognized(C))return false;
            if((C=='W'||C=='A')&&(X==8||Blocks[Y][X+1]!=(C=='A'?'a':'w')))return false;
            if((C=='w'||C=='a')&&(!X||Blocks[Y][X-1]!=(C=='a'?'A':'W')))return false;
            if(C=='U'&&(Y==8||Blocks[Y+1][X]!='u'))return false;
            if(C=='u'&&(!Y||Blocks[Y-1][X]!='U'))return false;
            Rooms+=int(C=='W');Bridges+=int(C=='A'||C=='U');
            Signs+=int(C=='P');Fords+=int(C=='-');Coves+=int(C=='s');Shelves+=int(C=='L');
            Banks+=int(C=='V');Transits+=int(C=='T');Shelters+=int(C=='B');
            if(C=='S')++Starts;
            if(C=='>')++Doors;
            if(C=='!')++Bells;
            if(C=='@'){
                if(X==4||Y==4)return false;
                const int Flank=1<<(int(X>4)+2*int(Y>4));
                if(Flanks&Flank)return false;
                Flanks|=Flank;
            }
        }
    }
    return Starts==1&&Doors==1&&Blocks[4][4]=='S'&&Blocks[4][5]=='>'&&Flanks==15&&
        Bells==Sites&&Rooms>=2&&Rooms+Shelters>=8&&Bridges>=2&&Signs>=2&&Fords>=4&&Coves>=2&&Shelves>=2&&Banks&&Transits&&Shelters;
}
constexpr bool ValidPlan(int Id){return Valid(Id)&&ValidTiles(Lots[Id]);}
}

