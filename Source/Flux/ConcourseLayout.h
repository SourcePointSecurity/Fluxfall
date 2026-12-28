#pragma once
#include <initializer_list>

// Local cm. Face 0,+X; 1,+Y; 2,-X; 3,-Y. Geometry is attached exclusively
// to the solid portions of the corresponding shell. No new blocking shapes.
namespace FluxConcourse
{
enum EUnit : int { Desk, Header, Tag, Shutter, Rib, Vent, Count };
inline constexpr int Widths[]={360,640,156,550,114,400};
inline constexpr int Heights[]={245,115,60,195,410,80};
struct FMount
{
    EUnit Unit;
    int Face;
    double X,Y,Z,W,H,Depth;
};
inline int Trade(int Region)
{
    constexpr int Trades[]={3,1,4,0};
    return Trades[Region];
}

// Galleria shells. The clipped studio window runs from 111 through 253.
// Shop utility risers sit clear of the side opening on the -218 cm return.
template<class Fn>
void Inside(int Shell,Fn Place)
{
    for(int S:{-1,1})
    {
        const int In=S>0?3:1;
        if(Shell==0)
        {
            Place(FMount{Header,In,0.,550.*S,268.,770.,49.,.83});
            Place(FMount{Rib,In,-466.*S,550.*S,61.,98.,211.,.67});
        }
        if(Shell==1)
        {
            Place(FMount{Header,In,0.,684.*S,376.,934.,94.,.86});
            Place(FMount{Rib,S>0?2:0,728.*S,-110.*S,35.,115.,326.,.82});
        }
        if(Shell==2)
            Place(FMount{Header,In,826.*S,714.*S,357.,1100.,127.,.79});
    }
}

template<class Fn>
void Hall(int Style,bool Major,Fn Place)
{
    const double W=Major?3710.:2690.,D=Major?1720.:719.,Bay=Major?2160.:1550.;
    for(int S:{-1,1})
    {
        const int In=S>0?3:1,Out=S>0?1:3,End=S>0?2:0;
        // The through-gate ends at 315 cm. Sign stays above the lamp at 409.5.
        Place(FMount{Header,End,W*S,0.,430.,895.,131.,.91},false);
        for(int J:{-1,1})
        {
            // Inside end piers, a full trade panel and low machinery rail.
            const double Y=J*(Major?589.:471.);
            Place(FMount{Desk,End,W*S,Y,111.,Major?520.:351.,Major?304.:246.,.89},false);
            Place(FMount{Vent,End,W*S,Y,13.,Major?520.:352.,86.,.75},false);
            if(Major)
                Place(FMount{Shutter,End,W*S,1239.*J,132.,747.,278.,.84},false);
            // Long unbroken side panel on both sides of each projecting exit.
            // Blank around |X|==Bay +/-241 and zero trim across any firing slit.
            const double X=(W+Bay+241.)*.5*J;
            for(bool Exterior:{false,true})
            {
                const int Dir=Exterior?Out:In;
                const double Plane=S*(D+(Exterior?64.:0.));
                const double Spread=Major?499.:351.;
                Place(FMount{Shutter,Dir,X,Plane,121.,Major?811.:528.,Major?271.:216.,.87},Exterior);
                for(int Q:{-1,1})
                    Place(FMount{Rib,Dir,X+Spread*Q,Plane,29.,Major?134.:104.,Major?430.:391.,.76},Exterior);
                Place(FMount{Vent,Dir,X,Plane,17.,Major?804.:523.,88.,.82},Exterior);
                // Gate lintel ends at 455.5. Both the tall and low halls are clear here.
                Place(FMount{Header,Dir,Bay*J,Plane,470.,695.,100.,.84},Exterior);
                // Window rail ends at Z 332.5. This strip joins both bays over the glazing.
                Place(FMount{Vent,Dir,J*(Bay-241.+625.)*.5,Plane,357.,Major?926.:471.,114.,.74},Exterior);
            }
        }
        // Service counter inside the main hall occupies the negative side only.
        if(!Major||S==1)
        {
            Place(FMount{Desk,In,0.,D*S,108.,578.,327.,.9},false);
            Place(FMount{Vent,In,0.,D*S,12.,574.,83.,.82},false);
        }
        Place(FMount{Shutter,Out,0.,(D+64.)*S,132.,887.,302.,.86},true);
        Place(FMount{Header,Out,0.,(D+64.)*S,452.,975.,117.,.82},true);
        for(int J:{-1,1})
        {
            Place(FMount{Rib,In,J*491.,D*S,30.,125.,423.,.92},false);
            Place(FMount{Rib,Out,J*525.,(D+64.)*S,37.,118.,400.,.9},true);
        }
        if(!Major)continue;
        for(int Q=-1;Q<=1;++Q)
        {
            const double X=Q?Q*(Style%2?1191.:3106.):S*544.;
            const double Y=S*(Q==0?832.:1053.);
            const bool Tall=(Style+Q+2*S+5)%3==0;
            const double L=Q?721.:532.;
            // The opposing side remains open. Nothing overhangs the top or
            // fills gaps between the solid tower blocks.
            if(Tall)
            {
                Place(FMount{Desk,In,X,Y-S*182.,17.,L-54.,223.,.85},false);
                for(int J=-1;J<=1;++J)
                    Place(FMount{Tag,In,X+J*L*.31,Y-S*141.32,334.,L*.213,66.,.78},false);
            }
            else Place(FMount{Vent,In,X,Y-S*182.,10.,L-44.,51.,.87},false);
            Place(FMount{Tag,Out,X,Y+S*171.06,16.,120.,44.,.8},false);
        }
    }
}
}
