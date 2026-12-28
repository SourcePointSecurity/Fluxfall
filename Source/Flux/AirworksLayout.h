#pragma once
#include <cmath>

// All layout and motion arithmetic is shared with the standalone C++ probe.
// UE cm. W is the normal of the painted surface, T points along its width.
// Installations project at most 15.5 cm. No change to the wall's own edge.
namespace Airworks
{
constexpr int Limit=12, FullRate=4, LampCount=2;
constexpr int FaceBudget=55000;
enum class EBank : int { Smelter, Dynamo, Brine };
struct FZone
{
    int Shell,Trade,District,Climate,Ordinal;
    double Height;
};
struct FSurvey
{
    double X,Y,Z;
    int NX,NY;
    double Size;
    EBank Bank;
    bool Exterior,Long;
    double HalfWidth()const{return Size*(Long?286.:156.);}
    double HalfHeight()const{return Size*85.;}
    double Depth()const{return Size<.82?Size/.82:1.;}
    double BaseX()const{return X+(Long?NY*130.*Size:0.);}
    double BaseY()const{return Y-(Long?NX*130.*Size:0.);}
    double HubX()const{return BaseX()+66.*NY*Size+NX*Depth()*5.37;}
    double HubY()const{return BaseY()-66.*NX*Size+NY*Depth()*5.37;}
};
struct FStock
{
    // Center and absolute half extents of a generated shape. Only structural
    // orthogonal boxes can supply a wall. Trim and props can veto a fit.
    double X,Y,Z,U,V,H;
    bool Wall;
};
enum class ECheck { Away, Wall, Obstacle };
inline ECheck Test(const FSurvey& S,const FStock& B)
{
    const double H=S.HalfHeight(),W=S.HalfWidth();
    const double Rise=std::abs(B.Z-S.Z);
    if(Rise>H+B.H+2.)return ECheck::Away;
    const double Front=(B.X-S.X)*S.NX+(B.Y-S.Y)*S.NY;
    const double Radius=S.NX?B.U:B.V;
    if(Front+Radius<-.08||Front-Radius>32.)return ECheck::Away;
    const double Side=std::abs(S.NX?B.Y-S.Y:B.X-S.X);
    const double Span=S.NX?B.V:B.U;
    if(Side>Span+W+2.)return ECheck::Away;
    // An entire install, including the conduit, has to be on the same
    // uninterrupted solid. No joining two returns across an aperture.
    if(B.Wall&&std::abs(Front+Radius)<.08&&Side+W+3.<=Span&&Rise+H+3.<=B.H)
        return ECheck::Wall;
    return Front+Radius>.19?ECheck::Obstacle:ECheck::Away;
}
template<class Blocks> bool Supported(const FSurvey& S,const Blocks& Stock)
{
    bool Covered=false;
    for(const auto& B:Stock)
    {
        const auto V=Test(S,B);
        if(V==ECheck::Obstacle)return false;
        Covered|=V==ECheck::Wall;
    }
    return Covered;
}
struct FRoom
{
    FZone Place;
    double X,Y,Z;
    int Cos,Sin;
    bool Valid()const{return Cos*Cos+Sin*Sin==1;}
    FSurvey Locate(FSurvey S)const
    {
        const double OldX=S.X;
        const int OldN=S.NX;
        S.X=X+S.X*Cos-S.Y*Sin;
        S.Y=Y+OldX*Sin+S.Y*Cos;
        S.Z+=Z;
        S.NX=S.NX*Cos-S.NY*Sin;
        S.NY=OldN*Sin+S.NY*Cos;
        return S;
    }
};
// Railhead and Skyvault do not use the older Galleria room list.
// Each records a kind-2 map extent in cm. Its *pair* of half-dimensions
// identifies a unique hall and principal axis even on the almost-square
// 2717 x 2730 court. No match means no socket.
struct FHall {double W,D,H;};
constexpr FHall Halls[]={
    {3710.,1720.,775.},{2690.,719.,620.},
    {3717.,2730.,817.},{3717.,1730.,817.},{2717.,2730.,817.},
    {2701.,730.,602.},{1701.,730.,602.}
};
inline bool Discover(int District,int Climate,int Ordinal,double X,double Y,double Z,double A,double B,FRoom& Out)
{
    if(District<80||District>=128)return false;
    const bool Sky=District>=104;
    for(int K=Sky?2:0;K<(Sky?7:2);++K)
    {
        const auto& Hall=Halls[K];
        const auto Match=[&](double U,double V){return std::abs(U-Hall.W)<.05&&std::abs(V-Hall.D)<.05;};
        const bool Across=Match(B,A);
        if(!Across&&!Match(A,B))continue;
        const int Id=District-(Sky?104:80);
        const bool Tall=K==0||(K>=2&&K<5);
        const double Roof=Hall.H+(Tall?(Id%3)*(Sky?37.:38.):0.);
        Out={{11+K,Id/6,District,Climate,Ordinal,Roof},X,Y,Z,int(!Across),int(Across)};
        return true;
    }
    return false;
}
inline FStock Reserved(const FSurvey& S)
{
    constexpr double Half=7.76;
    return {S.X+S.NX*Half,S.Y+S.NY*Half,S.Z,
            S.NX?Half:S.HalfWidth(),S.NY?Half:S.HalfWidth(),S.HalfHeight(),false};
}
inline double Range(double Size)
{
    return 2550.+1360.*Size;
}
inline int Faces(EBank Bank,bool Long)
{
    const int Size[][2]={{3854+378,1036},{3926+306,1066},{3719+450,1066}};
    return Size[int(Bank)][0]+(Long?Size[int(Bank)][1]:0);
}
inline EBank Process(const FZone& Z,int Pass)
{
    // Trade color takes precedence over the weather inside workshops.
    // Keep one signature hot oven at each end of Furnace Mile.
    const bool Interior=Pass>=4||(Pass&1)==0;
    if(Interior&&Z.Shell==3&&Z.District==29)return EBank::Smelter;
    if(Interior&&Z.Shell==3&&Z.District==30)return EBank::Dynamo;
    if(Interior&&Z.Shell==1)return EBank::Smelter;
    if(Interior&&Z.Shell>=11)
    {
        constexpr EBank Rail[]={EBank::Dynamo,EBank::Smelter,EBank::Brine,EBank::Dynamo};
        constexpr EBank Sky[]={EBank::Smelter,EBank::Brine,EBank::Dynamo,EBank::Dynamo};
        return Z.Shell<13?Rail[Z.Trade%4]:Sky[Z.Trade%4];
    }
    if(Interior&&Z.Shell>=8)return EBank::Brine;
    int Role=Z.Trade==1?0:Z.Trade==2?2:1;
    if(!Interior)Role=Z.Climate==2?2:Z.Climate==1?0:1;
    const int Group=(Z.Ordinal+Z.District*3+Pass/2)%4;
    if(Group==3)Role=(Role+1)%3;
    return EBank(Role);
}
inline bool Big(int Shell)
{
    return Shell==3||Shell==4||Shell==6||Shell==7||Shell==8||Shell==11||(Shell>=13&&Shell<=15);
}
// Curated pockets in EShell order. S indexes the two ends of the local
// building axis. Pass 0 for the primary inside pocket, 1 for the street.
// Long buildings get a second end and only the atrium gets both returns.
// A stock veto always wins. Labels and stamps have additional keepouts.
// Travel through all doors and ballistic windows remains unmodified.
template<class Fit> bool Choose(const FZone& Z,int Pass,Fit&& Accept)
{
    const int Shell=Z.Shell;
    if(Shell<0||Shell==10||Shell>17||Pass<0||Pass>5)return false;
    if(Pass>=2&&!Big(Shell))return false;
    if(Pass>=4&&Shell!=3)return false;
    const bool Out=Pass<4&&(Pass&1)!=0;
    const int End=(Pass==2||Pass==3||Pass==5)?-1:1;
    const int S=((Z.Ordinal+Z.District)&1)?-End:End;
    const auto Bank=Process(Z,Pass);
    auto Side=[&](int Axis,int Signed,double Plane,double Along,double Height,double Size,bool Extension=false)
    {
        const int Normal=Out?Signed:-Signed;
        const FSurvey Raw={Axis?Along:Signed*Plane,Axis?Signed*Plane:Along,Height,
            Axis?0:Normal,Axis?Normal:0,Size,Bank,Out,Extension};
        return Raw.Z-Raw.HalfHeight()>88.&&Raw.Z+Raw.HalfHeight()<Z.Height-3.&&Accept(Raw);
    };
    auto Panel=[&](int Sign)
    {
        switch(Shell)
        {
        case 0: // Studio. The small returns have an existing trade plate.
            if(Out)
            {
                if(Z.Height>510.&&Side(0,Sign,671.5,Sign*418.,470.,.505))return true;
                return Side(1,Sign,598.,Sign*534.,381.,.351);
            }
            return Side(0,Sign,624.5,Sign*444.,286.,.56)
                ||Side(0,Sign,624.5,Sign*447.,232.,.53);
        case 1: // Shop. Stay inside the asymmetric bench and the rib.
            // A real UTextRenderComponent spells REPAIR above the stripe.
            if(Out)return Side(0,Sign,788.,Sign*428.,189.,.552);
            return Side(0,Sign,728.,Sign*52.,232.,.598);
        case 2: // Terminal, above the way plate, never the cross windows.
            if(Out)return Side(0,Sign,1712.,Sign*609.,420.,.713);
            return Side(0,Sign,1664.,Sign*497.,477.,.99);
        case 3: // Atrium. The blank stretch above the skirting ends at H-158.
            if(Out)
            {
                // Copper flues and the cladding above the frontage differ
                // by roof height and style. Use a clear high-end strip.
                return Side(0,Sign,1744.,Sign*1382.,285.,.56)
                    ||Side(1,Sign,1744.,0.,405.,.432,true);
            }
            return Side(0,Sign,1696.,(Pass>=4?-1.:1.)*Sign*945.,
                Z.Height>=630.?289.:246.,Z.Height>=630.?1.62:1.32,true);
        case 4: // Drift. Narrow inboard space between fixed fins.
            if(Out)return Side(0,Sign,1744.,Sign*1524.,217.,.563);
            return Side(0,Sign,1696.,Sign*507.,260.,.754);
        case 5: // Line. The long wall backs onto a vertical stripe.
            if(Out)return Side(1,Sign,784.,Sign*1320.,393.,.56)
                    ||Side(0,Sign,1709.,Sign*526.,469.,.602);
            return Side(1,Sign,734.,Sign*1355.,275.,1.)
                 ||Side(1,Sign,734.,Sign*465.,227.,.876);
        case 6: // Tide. Clear the waterline, pressure shutters and guide ribs.
            if(Out)return Side(0,Sign,2780.,Sign*1008.,352.,1.165,true);
            return Side(0,Sign,2720.,Sign*1085.,291.,1.315,true);
        case 7: // Wind. Main facades own the X ends on the street.
            if(Out)return Side(1,Sign,1752.,Sign*1106.,258.,.92)
                 ||Side(1,Sign,1752.,Sign*1062.,430.,.841);
            return Side(0,Sign,2700.,Sign*1021.,289.,1.62,true);
        case 8: // Hangar. The large heat shield stays clear of the shortcut.
            if(Out)return Side(1,Sign,1794.,-Sign*1425.,287.,1.45,true)
                 ||Side(1,Sign,1794.,-1275.,289.,1.23);
            return Side(0,Sign,3736.,Sign*1060.,316.,1.65,true);
        case 9: // Depot. Only the central arch has a gate.
            if(Out)return Side(0,Sign,2784.,Sign*510.,308.,1.024);
            return Side(0,Sign,2720.,Sign*512.,271.,.954);
        case 11: // Railhead. Above the trade shutters, between portal and facade.
            if(Out)return Side(0,Sign,3774.,Sign*568.,257.,.97);
            return Side(0,Sign,3710.,Sign*1152.,552.,1.24,true);
        case 12: // Small ticket hall. The desk owns Z111..357.
            if(Out)return Side(0,Sign,2754.,Sign*514.,251.,.8);
            return Side(0,Sign,2690.,Sign*568.,465.,.611);
        case 13:case 14:case 15:
        {
            const double W=Halls[Shell-11].W;
            if(Out)return Side(0,Sign,W+60.,Sign*590.,289.,1.149);
            return Side(0,Sign,W,Sign*986.,307.,1.59,true);
        }
        case 16:case 17:
            return Side(0,Sign,Halls[Shell-11].W+(Out?60.:0.),Sign*518.,243.,.911);
        }
        return false;
    };
    return Panel(S)||(Pass<=1&&!Big(Shell)&&Panel(-S));
}
// Keep a mixed street/interior budget. Complete the first landmark's four
// inner bays, then balance large rooms and smaller streetfronts. Precedence
// is by distance from district centre within each class, ordinal breaks ties.
struct FSchedule
{
    FSurvey Slots[Limit]{};
    int Count=0,Triangles=0;
    bool Full()const{return Count==Limit||Triangles+4169>FaceBudget;}
    template<class Stock> void Try(const FRoom& R,int Pass,const Stock& Blocks)
    {
        if(Full()||!R.Valid())return;
        Choose(R.Place,Pass,[&](const FSurvey& Raw){
            const FSurvey S=R.Locate(Raw);
            const int Cost=Faces(S.Bank,S.Long);
            if(Triangles+Cost>FaceBudget)return false;
            for(int I=0;I<Count;++I)if(Test(S,Reserved(Slots[I]))!=ECheck::Away)return false;
            if(!Supported(S,Blocks))return false;
            Slots[Count++]=S;
            Triangles+=Cost;
            return true;
        });
    }
    template<class Stock> void Fit(const FRoom* Rooms,int N,const Stock& Blocks)
    {
        Count=Triangles=0;
        if(!Rooms||N<=0)return;
        int Landmark=-1;
        for(int I=0;I<N;++I)
            if(Rooms[I].Place.Shell==3&&(Landmark<0||
               Rooms[I].Place.Ordinal<Rooms[Landmark].Place.Ordinal))Landmark=I;
        if(Landmark>=0)
        {
            Try(Rooms[Landmark],0,Blocks);Try(Rooms[Landmark],2,Blocks);
            Try(Rooms[Landmark],4,Blocks);Try(Rooms[Landmark],5,Blocks);
        }
        for(int Pass=0;Pass<4;++Pass)
        {
            for(int I=0;I<N;++I)
            {
                if(Full())return;
                if(I!=Landmark||Pass%2==1)Try(Rooms[I],Pass,Blocks);
                if(Pass==0&&Count>=7)break;
            }
        }
    }
};
inline bool Before(const FRoom& A,const FRoom& B)
{
    const bool LargeA=Big(A.Place.Shell),LargeB=Big(B.Place.Shell);
    if(LargeA!=LargeB)return LargeA;
    const double D=A.X*A.X+A.Y*A.Y,E=B.X*B.X+B.Y*B.Y;
    return D==E?A.Place.Ordinal<B.Place.Ordinal:D<E;
}
}
