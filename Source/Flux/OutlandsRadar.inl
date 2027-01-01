// Compiled after ScopeMap's implementation so all modes use the same
// map scale, visibility rules, clipping and live blast radius calculations.
#include "OutlandsRadar.h"
#include "OutlandsPrivate.h"

namespace Outland
{
FRadarView MapStreets(const AField& F,const FState& S,UCanvas* Canvas,float X,float Y,float Unit)
{
    using V2=FVector2D;
    FRadarView Frame;
    Frame.Fixed=F.OutputCab.Applied.NorthUp==1;
    Frame.Bold=F.OutputCab.Applied.BoldMap==1;
    Frame.Compact=F.OutputCab.Applied.Compact!=0;
    Frame.Here=F.GetActorLocation();
    const double Yaw=F.GetControlRotation().Yaw;
    Frame.Heading=FMath::RoundToInt32(FRotator::ClampAxis(Yaw))%360;
    const ScopeMap::FView V(Frame.Here,Frame.Fixed?0.:Yaw);
    Frame.North=V.North;
    Frame.East=V.East;
    Frame.Width=ScopeMap::Wide;
    Frame.Height=ScopeMap::Tall;
    Frame.Scale=ScopeMap::Scale;
    ScopeMap::FSheet Sheet(V2(X,Y),Unit,Frame.Bold);
    const ScopeMap::FCompass Compass(Yaw,Frame.Fixed);
    const ScopeGoals::FGoals Empty{};
    ScopeMap::Geography(Sheet,V,F,Empty);
    if(!Frame.Compact)Compass.Beam(Sheet,55.-31.*FMath::Clamp(double(F.Aim),0.,1.));
    const auto& Street=S.Street;
    if(Street.Following(S.Current,Frame.Here))
    {
        const auto& Nodes=Street.Steps;
        const auto Tone=S.Dispatch.Active()||S.Current>=Gate?ScopeMap::Mint:ScopeMap::Gold;
        for(int32 I=1;I<Nodes.Num()&&I<=48;++I)
        {
            const V2 A=I==1?V2::ZeroVector:V.At(Nodes[I-1]),B=V.At(Nodes[I]);
            V2 P0=A,P1=B;
            if(!ScopeMap::Cut(P0,P1))continue;
            Sheet.Line(P0,P1,Frame.Bold?4.8:3.9,ScopeMap::Ink);
            Sheet.Line(P0,P1,Frame.Bold?2.65:1.85,Tone);
            if(!Frame.Compact&&I+1<Nodes.Num()&&ScopeMap::Edge(B,3.)<1.)Sheet.Disc(B,2.4,Tone);
#if !UE_BUILD_SHIPPING
            ++Frame.Legs;
#endif
        }
    }
    // Built scenery already has a footprint. The active contact can also
    // be a movable prop, so draw its facing at the player's actual wall.
    const auto& Contact=S.InCover?S.Wall:S.Candidate;
    if(Contact.Good()&&(S.InCover||!Frame.Compact))
    {
        const auto Normal=Frame.Vector(Contact.Normal).GetSafeNormal();
        const V2 Along(-Normal.Y,Normal.X);
        const V2 Point=V.At(Contact.Point);
        const auto Ink=S.InCover?ScopeMap::Mint:ScopeMap::Pale;
        if(ScopeMap::Edge(Point,12.)<1.)
        {
            // At one metre the wall falls underneath the player arrow.
            // Extend the outline to either side so the facing is visible.
            Sheet.Line(Point-Along*10.,Point+Along*10.,4.4,ScopeMap::Ink);
            Sheet.Line(Point-Along*10.,Point+Along*10.,S.InCover?2.7:1.5,Ink);
            if(S.InCover)for(const int32 Side:{-1,1})
            {
                const auto End=Point+Along*(Side*10.);
                Sheet.Line(End,End+Normal*3.,1.45,Ink);
            }
        }
    }
    if(S.RailHint>0.f&&!Frame.Compact&&S.RailPatrol.IsValid())
    {
        // A short dotted turn is optional. Keep the continuous line for
        // the tracked order and clip the white tick at the inset edge.
        const V2 Raw=V.At(S.RailSeat);
        bool Off=false;
        const V2 Point=ScopeMap::Pin(Raw,11.,Off);
        const auto Facing=Frame.Vector(S.RailFacing).GetSafeNormal();
        const V2 Half(-Facing.Y*7.,Facing.X*7.);
        if(FVector::DistSquared2D(S.RailSeat,S.RailApproach)>145.*145.)
        {
            const auto Turn=V.At(S.RailApproach);
            auto Dotted=[&](V2 From,V2 To)
            {
                if(!ScopeMap::Cut(From,To))return;
                const auto Pace=(To-From).GetSafeNormal();
                const double Length=(To-From).Size();
                for(double J=1.;J<Length;J+=7.)
                {
                    const auto Dot=From+Pace*J;
                    Sheet.Line(Dot,Dot+Pace*FMath::Min(Length-J,2.5),1.5,ScopeMap::Paper);
                }
            };
            Dotted(V2::ZeroVector,Turn);
            Dotted(Turn,Raw);
            if(ScopeMap::Edge(Turn,4.)<1.)
            {
                Sheet.Disc(Turn,3.3,ScopeMap::Ink);
                Sheet.Disc(Turn,1.9,ScopeMap::Paper);
            }
        }
        Sheet.Line(Point-Half,Point+Half,6.,ScopeMap::Ink);
        Sheet.Line(Point-Half,Point+Half,3.,ScopeMap::Paper);
        Sheet.Line(Point,Point+Facing*5.,2.,ScopeMap::Paper);
        if(Off)Sheet.Disc(Point-Raw.GetSafeNormal()*6.,1.3,ScopeMap::Paper);
    }
    const int32 Dangers=ScopeMap::Hazards(Sheet,V,F);
    const auto Tick=V.North/ScopeMap::Edge(V.North,2.);
    Sheet.Line(Tick+V.East*4.,Tick-V.East*4.,2.5,ScopeMap::Mint);
    for(const int32 A:{-1,1})for(const int32 B:{-1,1})
    {
        const V2 Corner(A*Frame.Width,B*Frame.Height);
        Sheet.Line(Corner,Corner-V2(A*8.,0.),1.4,ScopeMap::Pale);
        Sheet.Line(Corner,Corner-V2(0.,B*8.),1.4,ScopeMap::Pale);
    }
    Compass.Player(Sheet);
#if !UE_BUILD_SHIPPING
    Frame.Hazards=Dangers;
    Frame.Triangles=Sheet.Faces.Num();
    if(!Canvas)
    {
        // Half stroke width can project outside the clipping line. The
        // background includes eight extra pixels at each side for that.
        const auto Inside=[&](const auto& Pt)
        {
            const auto D=V2(Pt)/Unit-V2(X,Y);
            return FMath::Abs(D.X)<=Frame.Width+4.&&FMath::Abs(D.Y)<=Frame.Height+4.;
        };
        for(const auto& T:Sheet.Faces)
            if(!Inside(T.V0_Pos)||!Inside(T.V1_Pos)||!Inside(T.V2_Pos))Frame.Contained=false;
    }
#else
    (void)Dangers;
#endif
    if(Canvas&&Canvas->Canvas&&GWhiteTexture)
    {
        FCanvasTriangleItem Layer(V2::ZeroVector,V2::ZeroVector,V2::ZeroVector,GWhiteTexture);
        Layer.BlendMode=SE_BLEND_Translucent;
        Layer.TriangleList=MoveTemp(Sheet.Faces);
        Canvas->DrawItem(Layer);
    }
    return Frame;
}

#if !UE_BUILD_SHIPPING
bool RadarChecks(const AField& F,const FState& S)
{
    const auto Frame=MapStreets(F,S,nullptr,1166.f,117.f,1.f);
    if(!Frame.Contained||Frame.Triangles<24||Frame.Fixed!=(F.OutputCab.Applied.NorthUp==1)||
        Frame.Bold!=(F.OutputCab.Applied.BoldMap==1)||Frame.Compact!=(F.OutputCab.Applied.Compact!=0))return false;
    const auto Step=FRotator(0.,Frame.Fixed?0.:F.GetControlRotation().Yaw,0.).Vector();
    const auto Plot=Frame.Plot(Frame.Here+Step*1000.);
    if(!Plot.Equals(FVector2D(0.,-25.),.001))return false;
    FVector2D Pin;
    if(Frame.Place(Frame.Here+FVector(6000,7800,0),false,false,Pin)||
        !Frame.Place(Frame.Here+FVector(6000,7800,0),true,false,Pin)||ScopeMap::Edge(Pin,9.)>1.0001||
        !Frame.Place(Frame.Here,true,false,Pin)||Pin.Size()<15.)return false;
    return true;
}
#endif
}
