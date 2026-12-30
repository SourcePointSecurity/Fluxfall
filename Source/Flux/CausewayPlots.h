#pragma once
#include "CausewayRules.h"

namespace Causeway
{
// A lot is 20 m square. H/V are two-door interiors, Pp is a double hall.
// X anchors a regional tower. B is a sheltered bell court without a bell.
// @ reserves an objective. 1,2,3 are the usable bells. The central street
// runs east from S. Dots are pockets with their own seeded cover mix.
inline constexpr char Lots[Total][9][10]={
    // Solar cloisters. Clear sightlines along the meridian.
    {"H.Pp|.HXV","V-X.|.V.H","..@-2-@..","H.T.|.T.V","X-B-S>1-X","V.H.|.H.H","..@-3-@..","H.V.|.X-V","VXPp|.H.H"}, // Sundial Walk
    {"XPp.|V.HX","V..|.H..V","H.@|2|@.H","..T|X|T..","H..|S>1.B",".Pp|.|.H.","..@|3|@.V","V..|.V.H.","XH.HX..VX"}, // Prism Barracks
    {"V..XH.PpV","H--H.H--H","|.@.T.@.|","|V..2..V|","B---S>1-X","|.HV3VH.|","|.@.B.@.|","H--V.H--H","VXPpV.X.V"}, // The Crescent
    {"PpV.X..HH",".H.V.VH..","..@-B-@.V","V--H.2T..","X-3-S>1.X","..TH.H--V","H.@-B-@..","..HH.V.H.","VV.X..VPp"}, // Noon Chapel
    {"V..HPp.XH","H.T...V.H",".-@---@-.",".VH.|.X2.","X.B.S>1.B",".3X.|.VV.",".-@---@-.","H.V...T.H","V.X.Pp.HV"}, // Aureate Cut
    {"HH.BX.PpV","V|..|..|H",".|@.2.@|.",".|.H|V.|.","X-3-S>1-X",".|.V|H.|.",".|@.B.@|.","H|..|..|H","VPp.XB.VV"}, // Mosaic Parade

    // Tidal machine quarter. Offset cross streets and service sheds.
    {"VXPpV..HV","H--T--T..","..@..V@.H","VH.2.B--V","..X.S>1.X","H--B.3.VH","V.@H..@..","..T--T--V","HV..HPpXH"}, // Ballast Quay
    {"V.H.X.H.V","HV.TT..VH","..@|2|@..",".V.|.|.H.","B--3S>1-B","|..H.V..|","|.@.T.@.|","X-Pp.Pp-X","HV.V..VVH"}, // Three Locks
    {"H..HH.VXV","VPp.....H",".-@-2-@-.","T..V.X..T","VX.BS>1.V","T..X.H..T",".-@-3-@-.","V.....PpH","HXH.HV..V"}, // Brine Mill
    {"XV.Pp.V.X","HV----T.H","..@HV.@.V","H.B..2V..","T-3-S>1-T","..V..B.H.","V.@.HV@..","H.T----VH","X.H.Pp.VX"}, // Chime Foundry
    {"V.X..PpVH","H.H--H..V","|.@.T.@..","|..V|.X2.","H.T.S>1.T",".3X.|H..|","..@.B.@.|","V..H--V.H","HVPp..X.V"}, // Split Keel
    {"VH.TX.H.V","H..V|Pp.X","..@.2.@.H","T--H|H--.","X--BS>1-X",".--H|V--T","V.@.3.@..","X.Pp|H..V","H.V.XT.HV"}, // Sounding Yard

    // Night orchard. Sheltered markets and branching garden alleys.
    {"HPp.o.VHV","Vo.Xo.o.H",".o@-2-@o.","H-.o|o.-H","X--BS>1-X","V-.o|o.-V",".o@-3-@o.","H.o.oX.oV","VHV.o.PpH"}, // Velvet Court
    {"V.X.H.oHV","H.oVo.X.H","..@-B-@..","Pp|.o2|.V","o-3-S>1-o","H.|Vo.|.V","..@-B-@..","H.X.oHo.H","VHo.V.XPp"}, // Fig Market
    {"VHo.Pp.XV","Vo.--.V.H",".B@.T.@o.","H...2.o.V","X-3-S>1-X","V.o.B...H",".o@.T.@B.","H.V.--.oV","V.XPp.oHV"}, // Violet Pavilion
    {"XHV..o.HV","Vo.Pp.o.T","..@.2.@.H","H-o.|.Xo.","B--BS>1-B",".oX.|.o-H","V.@.3.@..","T.o.Pp.oH","HV.o..VHX"}, // Hanging Lights
    {"V.B.X.PpH","H.-V.V-.V","o.@.o.@.o",".oH.X2Ho.","H-3-S>1-H",".oV.o.Vo.","o.@.B.@.o","V.-H.H-.V","HPp.X.B.V"}, // Tamarind Rows
    {"H..XPp.VH","Vo.T.o..V","|.@-2-@.|","|H.o|o.H|","X-B-S>1-X","|V.o|o.V|","|.@-3-@.|","V..o.T.oH","HVPpX..HV"}  // The Moon Court Gardens
};

constexpr bool ValidPlan(int Id)
{
    int Offices[4]={},Courts[4]={},Bells[3]={};
    if(Id<0||Id>=Total||Lots[Id][4][4]!='S'||Lots[Id][4][5]!='>'||Lots[Id][4][6]!='1')return false;
    for(int Row=0;Row<9;++Row)
    for(int Col=0;Col<9;++Col)
    {
        const int Quad=(Col>=4?1:0)|(Row>=4?2:0);
        const char C=Lots[Id][Row][Col];
        if(C=='H'||C=='V'||C=='P')++Offices[Quad];
        if(C=='@')
        {
            if(Col==4||Row==4)return false;
            ++Courts[Quad];
        }
        else if(C>='1'&&C<='3')++Bells[C-'1'];
        else if(C=='p'&&(!Col||Lots[Id][Row][Col-1]!='P'))return false;
        else if(C=='P'&&(Col==8||Lots[Id][Row][Col+1]!='p'))return false;
        else if(!C)return false;
    }
    for(int N:Offices)if(N<2)return false;
    for(int N:Courts)if(N!=1)return false;
    for(int N:Bells)if(N!=1)return false;
    return true;
}
constexpr bool ValidPlans()
{
    for(int I=0;I<Total;++I)if(!ValidPlan(I))return false;
    return true;
}
static_assert(ValidPlans(),"Each Causeway needs eight or more distributed interiors, four squares and three bells.");
}
