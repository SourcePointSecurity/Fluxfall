#pragma once
#include "WeatherlineKinetics.h"

namespace Weatherline
{
struct FProbe
{
    V At,Normal;
    EBed Bed=EBed::Dry;
    bool Metal=false;
};
struct FStamp
{
    V Base,N,Right,Along;
    EBed Bed=EBed::Dry;
    EContact Event=EContact::Walk;
    EShape Shape=EShape::Sole;
    double Width=0,Length=0,Radius=0,At=0,Life=0,Force=0;
    int Side=1,Pet=0;
    bool Metal=false,Quiet=false;
    double Salt=0.;
    std::uint32_t Key=0;
    bool Skid()const{return Event==EContact::Skate;}
    bool Landing()const{return Event==EContact::Land;}
    V Local(double X,double Y,double Z=0.)const{return Base+Right*X+Along*Y+N*Z;}
};
// One contact history per traveler. A shallow-water crossing darkens the
// next few supported footprints, with evaporation even at a standstill.
// Never transfer a splash ring or change a floor's physical surface.
struct FSole
{
    V Last;
    double At=-1.,Wetness=0.,OtherHeel=0.;
    int Owner=-1;
    void Contact(FStamp& S,bool Soaked)
    {
        S.Salt=0.;
        const bool Absorbed=S.Bed==EBed::Snow||S.Bed==EBed::Kiln;
        const double Dt=S.At-At;
        const auto Dist2=(Last-S.Base).Squared();
        if(Owner!=S.Pet||At<0.||Dt<0.||Dt>4.||Dist2>440.*440.||
            Absorbed)OtherHeel=Wetness=0.;
        else Wetness=Max(0.,Wetness-Dt*.193);
        Owner=S.Pet;
        Last=S.Base;
        At=S.At;
        const bool Mate=S.Landing()&&S.Quiet&&Dt==0.&&Dist2<45.*45.;
        if(!Mate)OtherHeel=Wetness;
        if(Absorbed)return;
        if(Soaked)
        {
            OtherHeel=Wetness=1.;
            return;
        }
        S.Salt=Mate?OtherHeel:Wetness;
        if(S.Salt<=.025){S.Salt=0.;return;}
        S.Life+=S.Salt*(S.Pet?.85:1.56);
        // Matched landing heels print equally. Apply wear only from
        // real travel. Standing or swapping feet may not refill a sole.
        if(!S.Quiet)Wetness=Max(0.,Wetness-(S.Skid()?.37:S.Pet?.23:.159));
    }
};
template<class Probe>
bool Contact(const FRequest& R,double Age,FStamp& S,Probe& Ground)
{
    if(R.Pet<0||R.Pet>Species)return false;
    FProbe H;
    if(!Ground.Center(R.Foot,H)||H.Normal.Z<.72)return false;
    const double Error=R.Foot.Z-H.At.Z;
    // The capsule base over an uphill lane sits above the centre ray.
    // A pet's articulated heel has a tighter tolerance on step edges.
    if(R.Pet?(std::abs(Error)>8.):(Error< -9.||Error>(R.Event==EContact::Skate?17.:22.)))return false;
    S.Base=H.At;S.Bed=H.Bed;S.N=H.Normal;S.Metal=H.Metal;
    S.Right=S.N.Cross(R.Facing).Unit();S.Along=S.Right.Cross(S.N);
    if(S.Along.Squared()<.99)return false;
    S.Event=R.Event;S.Side=R.Side;S.Force=R.Force;S.At=Age;
    S.Pet=R.Pet;S.Quiet=R.Mate;
    S.Shape=S.Skid()?EShape::Skid:R.Pet==1?EShape::Hoof:Tripod(R.Pet)?EShape::Scuff:
        R.Pet?EShape::Paw:EShape::Sole;
    S.Width=S.Skid()?14.:R.Pet==1?5.6:Tripod(R.Pet)?3.6:R.Pet?4.3:6.7;
    S.Length=S.Skid()?34.:R.Pet==1?6.3:Tripod(R.Pet)?5.5:R.Pet?7.3:14.9;
    S.Radius=R.Mate?0.:S.Skid()?27.:R.Pet?(R.Pet==1?11.:9.):S.Landing()?37.:21.;
    if(S.Bed==EBed::Dry&&!S.Landing()&&!S.Skid())S.Radius=0.;
    if(S.Bed==EBed::Snow&&!S.Landing()&&!S.Skid())S.Radius=0.;
    const double Life=S.Bed==EBed::Snow?4.15:S.Bed==EBed::Wet?1.45:S.Bed==EBed::Dry?.78:1.95;
    S.Life=(S.Skid()?.66:S.Pet?.71:1.)*Life;
    // Keep the whole growing mark in one support plane. Near a wall or
    // stair, try only a dry-size footprint and omit its spray altogether.
    for(int Pass=0;Pass<2;++Pass)
    {
        const double W=Max(S.Width,S.Radius)+.8,L=Max(S.Length,S.Radius)+.8;
        bool Safe=true;
        for(int Corner=0;Corner<4&&Safe;++Corner)
        {
            const V P=S.Local(Corner&1?W:-W,Corner&2?L:-L);
            FProbe Edge;
            Safe=Ground.Edge(P,Edge)&&Edge.Normal.Dot(S.N)>.997&&
                std::abs((Edge.At-P).Dot(S.N))<.48;
        }
        if(Safe&&Ground.Empty(S,W,L,S.Radius>0?29.:3.))return true;
        if(!S.Radius||S.Skid())break;
        S.Radius=0.;
    }
    return false;
}
struct FInk
{
    double R=0,G=0,B=0;
};
struct FCard
{
    V Mid,U,W;
    FInk Tint;
    EShape Kind;
    double Age,Alpha;
};
inline double Draw(std::uint32_t K)
{
    K^=K>>16; K*=0x7feb352du; K^=K>>15; K*=0x846ca68bu; K^=K>>16;
    return double(K&65535)/65536.;
}
inline FInk Tone(EBed Bed,bool Light)
{
    switch(Bed)
    {
        case EBed::Wet:return Light?FInk{.51,.87,.96}:FInk{.07,.21,.27};
        case EBed::Snow:return Light?FInk{.77,.92,1.}:FInk{.052,.124,.209};
        case EBed::Kiln:return Light?FInk{.87,.46,.21}:FInk{.085,.046,.023};
        default:return Light?FInk{.59,.54,.46}:FInk{.15,.145,.136};
    }
}
struct FView
{
    V Eye,Right;
    double Time=0,Flash=1;
    bool Quiet=false;
};
struct FStream
{
    FStamp Stamps[Capacity]{};
    int Head=0,Count=0;
    std::uint32_t Index=0;
    double Until=0;
    void Push(FStamp& S)
    {
        S.Key=++Index*0x9e3779b9u;
        Stamps[Head]=S;Head=(Head+1)%Capacity;
        Until=Max(Until,S.At+S.Life);
        if(Count<Capacity)++Count;
    }
    int Active(double Time)const{return Time<Until?Count:0;}
    template<class Output>
    int Paint(const FView& View,Output&& Send)const
    {
        int Drawn=0;
        if(!Active(View.Time))return 0;
        for(int J=1;J<=Count&&Drawn<Batch;++J)
        {
            const FStamp& S=Stamps[(Head+Capacity-J)%Capacity];
            const double Age=View.Time-S.At;
            if(Age<0||Age>=S.Life)continue;
            const double D=(View.Eye-S.Base).Squared();
            if(D>=2150.*2150.)continue;
            const double LOD=1.-Smooth((D-1240.*1240.)/(2150.*2150.-1240.*1240.));
            const double Gain=LOD*(View.Quiet?.59:1.);
            const auto Add=[&](EShape Kind,V P,V U,V W,FInk Color,double Phase,double Alpha)
            {
                if(Alpha*Gain<=.012||Drawn>=Batch)return;
                ++Drawn;
                const double Shade=Kind==EShape::Drop||Kind==EShape::Ripple||
                    Kind==EShape::Crest||Kind==EShape::Spark?Blend(.48,1.,View.Flash):1.;
                const FInk Dye{Color.R*Shade,Color.G*Shade,Color.B*Shade};
                Send(FCard{P,U,W,Dye,Kind,Sat(Phase),.70*Sat(Alpha*Gain/.70)});
            };
            const auto Flat=[&](EShape K,V Point,double Width,double Length,FInk Color,double Phase,double Opacity)
            {
                Add(K,Point,S.Right*Width,S.Along*Length,Color,Phase,Opacity);
            };
            const double Phase=Age/S.Life,Force=S.Force;
            const double Rise=Smooth(Age/.045);
            const double Ink=Rise*(1.-Smooth((Phase-.33)/.67));
            const auto Bed=S.Bed;
            const bool Wet=Bed==EBed::Wet;
            const bool Snow=Bed==EBed::Snow;
            const auto Deep=Tone(Bed,false),Light=Tone(Bed,true);
            // Small deterministic offsets keep successive imprints stable.
            const double Height=.86+.11*Draw(S.Key)+(S.Salt>0.?1.42:0.);
            const V Floor=S.Local(0,0,Height);
            const double Opacity=Snow?(S.Pet?.49:.69):Wet?.41:Bed==EBed::Kiln?.45:.26;
            FInk ContactTone=Deep;
            if(S.Salt>0.)
            {
                ContactTone={Blend(Deep.R,.014,S.Salt),Blend(Deep.G,.063,S.Salt),Blend(Deep.B,.092,S.Salt)};
            }
            Flat(S.Shape,Floor,S.Width,S.Length,ContactTone,Phase,Blend(Opacity,.66,S.Salt)*Ink*(.74+.26*Force));
            if(S.Salt>0.&&!View.Quiet&&Phase<.49)
            {
                // The gloss stays within the geometry of the confirmed sole.
                const V Glint=Floor+S.N*.14+S.Along*(S.Length*.25);
                Flat(S.Shape,Glint,S.Width*.81,S.Length*.65,{.31,.59,.66},Phase,
                     .21*S.Salt*Rise*(1.-Smooth(Phase/.49)));
            }
            if(S.Radius<=0)continue;
            if(S.Skid())
            {
                const double Trail=Age/(Snow?.88:.49);
                if(Trail<1.)for(double Sign:{-1.,1.})
                {
                    const auto Lip=Floor+S.Right*(Sign*(8.+3.*Trail))+S.N*.18;
                    Flat(EShape::Scuff,Lip,2.7,32.,Light,Trail,.42*Ink*(1.-Trail));
                }
            }
            if(Wet)
            {
                const double T=Age/(S.Pet?.38:S.Landing()?.71:.56);
                if(T<1.)
                {
                    const double R=S.Radius*(.17+.81*Smooth(1.23*T));
                    Flat(EShape::Ripple,Floor+S.N*.21,R,R,Light,T,
                         (S.Pet?.37:.49)*Rise*(1.-Smooth(T)));
                    if(S.Landing()&&T>.16&&!View.Quiet)
                        Flat(EShape::Ripple,Floor+S.N*.27,R*.64,R*.64,Light,T-.16,
                             .31*Smooth((T-.16)*6)*(1.-Smooth(T)));
                }
            }
            if(View.Quiet||Age>.58||D>1100.*1100.)continue;
            if(Wet&&(S.Landing()||S.Skid())&&Age<.23)
            {
                const double T=Age/.23;
                const double Drift=Blend(.17,.67,Smooth(T));
                for(double Sign:{-1.,1.})
                {
                    const V Out=S.Right*Sign;
                    const V Foot=Floor+Out*(Drift*S.Radius);
                    const V Slant=Out*(S.Radius*.091)+S.N*(Force*18.*T*(1.-T));
                    Add(EShape::Crest,Foot+Slant,S.Along*(.41*S.Radius),Slant,Light,T,
                        .47*Rise*(1.-Smooth(T)));
                }
            }
            const bool Spark=Bed==EBed::Kiln&&S.Metal&&View.Flash>.25;
            if((Snow||!Wet)&&(!S.Pet||S.Pet==1))
            {
                const double T=Age/(S.Pet?.31:.56);
                if(T<1.)
                {
                    const V Direction=S.Skid()?S.Along*(-1.):S.Right*double(S.Side);
                    const V Haze=Floor+Direction*(.28*S.Radius*T);
                    const double Size=Blend(.10,.36,T)*S.Radius;
                    const V Raise=S.N*(Size*.65+T*T*1.1);
                    const V AirSide=(View.Right-S.N*S.N.Dot(View.Right)).Unit();
                    Add(EShape::Dust,Haze+Raise,AirSide*Size,Raise,Light,T,
                        (.16+Force*.16)*Rise*(1.-Smooth(T)));
                }
            }
            if(!Wet&&!Spark)continue;
            const int Pieces=S.Pet?1:S.Landing()?7:S.Skid()?4:2;
            for(int I=0;I<Pieces;++I)
            {
                const auto Key=S.Key+41u*I;
                const double Seed=Draw(Key+3);
                const double HeightCM=S.Radius*(.155+Seed*.31);
                const double Flight=std::sqrt(8.*HeightCM/980.);
                const double T=(Age-.036*Draw(Key+4))/Flight;
                if(T<=0||T>=1)continue;
                const double Phi=2.*Pi*(I+Draw(Key+6))/Pieces;
                const auto Dir=S.Right*std::cos(Phi)+S.Along*std::sin(Phi);
                const auto Guide=S.Skid()?(Dir*.50-S.Along*.43):Dir;
                const double Range=S.Radius*(.34+.25*Draw(Key+1));
                // World gravity. Both endpoints lie on the original slope.
                const V Center=Floor+Guide*(Range*T)+Up*(4.*HeightCM*T*(1.-T));
                const V Axis=(Guide*Range+Up*(4.*HeightCM*(1.-2.*T))).Unit();
                const V Side=Axis.Cross((View.Eye-Center).Unit()).Unit();
                const double Size=S.Radius*(.019+.011*Seed);
                const auto Warm=FInk{1.,.41+.31*Seed,.075};
                const double A=Smooth(T*6.)*(1.-Smooth((T-.55)/.45));
                // Shorten a streak as its tail leaves the surface and its tip
                // returns. Keep the ballistic centre and the full support test.
                const V U=Side*(Size*(Spark?.49:.82)),W=Axis*(Size*(Spark?2.82:1.55));
                const double Extent=std::abs(U.Dot(S.N))+std::abs(W.Dot(S.N));
                const double Clip=Sat(((Center-S.Base).Dot(S.N)-.36)/Max(.0001,Extent));
                Add(Spark?EShape::Spark:EShape::Drop,Center,U*Clip,W*Clip,Spark?Warm:Light,
                    T,A*(Spark?.62*View.Flash:.50));
            }
        }
        return Drawn;
    }
};
}
