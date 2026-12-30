#pragma once
#include "CrossrailRules.h"

namespace Crossrail
{
// Parcel coordinates follow Causeway. Pp is a four-door through hall, X a
// district landmark, D a covered siding. The foyer S> has two tactical pads
// and an uninterrupted sightline into the first hall. Dots roll service lots.
inline constexpr char Lots[Total][9][10]={
    // Tram quarter. Parallel lines, scissors, yard loops and long sheds.
    {"V.H.PpXHV","H.T.--D.H","..@---@..","Pp...XV.H","X-PpS>Pp-","H.VX...Pp","..@---@..","H.D--.T.V","VHX.Pp.HV"}, // Copper Terminus
    {"HPp.X.PpV","V--H|V--H",".X@.|.@D.","H..D|..VH","-T--S>PpX","VPp.|T..H",".D@.|.@X.","H--V|H--V","VPp.X.PpH"}, // Scissor Cut
    {"HPpH.V.XH","V--D---.V","|.@Pp.@.|","|.HV..X.|","T-PpS>PpT","|.X..HV.|","|.@.Pp@.|","H.---D--V","HX.V.HPpH"}, // Roundhouse Mile
    {"VXH.THPpV","Pp---X--H","..@V..@.H","Pp--.D--X","V.H.S>PpH","X--D.---H","H.@..V@..","V--X---Pp","HPpHT.HXV"}, // Eastbound Shed

    // Flooded glasshouses. Irrigation streets cut between long galleries.
    {"HPp.o.DVH","VoH.X.o.H","o.@-D-@.o","V..o|o.Pp","X-o-S>PpX","Pp.o|o..V","o.@-D-@.o","V.o.X.HoH","HVD.o.PpV"}, // Rain Lily Works
    {"V.HX.PpVH","H.o--.o.V","|.@.D.@.|","|oPp.X.o|","D-PpS>PpD","|o.X.Ppo|","|.@.D.@.|","H.o.--o.V","HVPp.XH.V"}, // Lotus Cascade
    {"V.oHPp.DH","H-o|.oH-V","D.@|.X@.o","Pp.|.o.Pp","X.o.S>Pp-","Vo.D.|.oH","o.@X.|@.D","V-Ho.|o-H","HD.PpHo.V"}, // Clearwater Walk
    {"PpHV.o.XV","V.o.T.PpH","..@-o-@..","X.oV.oH.D","H.PpS>PpV","D.Ho.Vo.X","..@-o-@..","HPp.T.o.V","VX.o.VHPp"}, // Iris Arcade

    // Signal cliffs. Bluffs overlook switchbacks and crosswind corridors.
    {"VXPp.V.HV","H---D--.H",".H@.|.@X.","D.V.|.HPp","-X--S>PpD","PpH.|.V.D",".X@.|.@H.","H.--D---V","VH.V.PpXV"}, // Highwave Relay
    {"VHPpX..VH","H.D..V..H","|.@-X-@.|","|.V.T.H.|","D-PpS>PpX","|.H.T.V.|","|.@-X-@.|","H..V..D.V","HV..XPpHV"}, // Storm Gable
    {"V.PpD.HXV","H--.|.V.H","..@H|.@..","VPp.|.D.X","H---S>PpH","X.D.|.PpV","..@.|H@..","H.V.|.--H","VXH.DPp.V"}, // Aerial Exchange
    {"VHPp.H.XV","D..X--T.H",".H@..D@..","V--Pp.--H","X-PpS>PpX","H--.Pp--V","..@D..@H.","H.T--X..D","VX.H.PpHV"}  // Echo Bluff
};

constexpr bool ValidPlan(int Id)
{
    if(Id<0||Id>=Total)return false;
    const auto& Grid=Lots[Id];
    if(Grid[4][4]!='S'||Grid[4][5]!='>'||Grid[4][6]!='P')return false;
    int Buildings[4]={},Stations[4]={},Halls=0,Towers=0,Pockets=0;
    for(int Row=0;Row<9;++Row)
    for(int Col=0;Col<9;++Col)
    {
        const auto Cell=Grid[Row][Col];
        const int Q=(Col>=4?1:0)|(Row>=4?2:0);
        if(Cell=='H'||Cell=='V'||Cell=='P')++Buildings[Q];
        if(Cell=='P')
        {
            if(Col==8||Grid[Row][Col+1]!='p')return false;
            ++Halls;
        }
        else if(Cell=='@')
        {
            if(Row==4||Col==4)return false;
            ++Stations[Q];
        }
        else if(Cell=='p'&&(!Col||Grid[Row][Col-1]!='P'))return false;
        else if(Cell=='X')++Towers;
        else if(Cell=='.')++Pockets;
        else if(!Cell)return false;
    }
    for(int N:Stations)if(N!=1)return false;
    for(int N:Buildings)if(N<2)return false;
    return Halls>=3&&Towers>=2&&Pockets>=5;
}
constexpr bool ValidPlans()
{
    for(int Id=0;Id<Total;++Id)if(!ValidPlan(Id))return false;
    return true;
}
static_assert(ValidPlans(),"Each rail district needs a clear opening, four stations, eight interiors, three halls and two landmarks.");
}
