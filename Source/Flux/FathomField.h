#pragma once
#include "CoreMinimal.h"

// No actor, asset or random stream dependencies. These are the actual render
// samplers used by both Fathom.cpp and the portable sector coverage check.
namespace FluxAir
{
enum EClimate : int32 { Pollen, Copper, Rime, Downpour };
enum ELayer : int32 { Fall, Wake, Surface, Layers };

inline double Unit(double X)
{
    return X<0.?0.:X>1.?1.:X;
}
inline double Ramp(double X)
{
    const double V=Unit(X);
    return V*V*(3.-2.*V);
}
inline double Loop(double X)
{
    return X-FMath::FloorToDouble(X);
}
inline uint32 Mix(uint32 V)
{
    V^=V>>16; V*=0x7feb352dU; V^=V>>15; V*=0x846ca68bU;
    return V^(V>>16);
}
inline double Draw(uint32 V)
{
    return double(V>>8)*(1./16777216.);
}

struct FCanopy
{
    // 448^2 unsigned centimetres. The guard cells cover the 210m play area.
    static constexpr int32 Side=448;
    static constexpr double Width=48.;
    TArray<uint16> Tops;
    TArray<FVector> Lips;

    void Clear()
    {
        Tops.Init(0,Side*Side);
        Lips.Reset();
    }
    static int32 Cell(double Cm)
    {
        return int32(FMath::FloorToDouble(Cm/Width))+Side/2;
    }
    void Stamp(FVector Center,FVector Half,bool Roof)
    {
        const double Z=Center.Z+Half.Z;
        if(Z<4.)return;
        const int X0=FMath::Clamp(Cell(Center.X-Half.X),0,Side-1);
        const int X1=FMath::Clamp(Cell(Center.X+Half.X),0,Side-1);
        const int Y0=FMath::Clamp(Cell(Center.Y-Half.Y),0,Side-1);
        const int Y1=FMath::Clamp(Cell(Center.Y+Half.Y),0,Side-1);
        const uint16 Cm=uint16(FMath::Min(65534.,Z+1.));
        for(int Y=Y0;Y<=Y1;++Y)
            for(int X=X0;X<=X1;++X)
            {
                uint16& Value=Tops[X+Side*Y];
                if(Cm>Value)Value=Cm;
            }
        if(!Roof)return;
        // Only the free side of a cornice sheds water. Filter the columns
        // against the completed stamp map before emitting a single drip.
        for(int S:{-1,1})
            for(int I=-2;I<=2;++I)
            {
                Lips.Add(Center+FVector((Half.X+91.)*S,Half.Y*.354*I,-Half.Z));
                Lips.Add(Center+FVector(Half.X*.354*I,(Half.Y+91.)*S,-Half.Z));
            }
    }
    int32 Ceiling(FVector P,double Radius=0.) const
    {
        const int X0=Cell(P.X-Radius),Y0=Cell(P.Y-Radius);
        const int X1=Cell(P.X+Radius),Y1=Cell(P.Y+Radius);
        if(X0<0||Y0<0||X1>=Side||Y1>=Side)return 65535;
        int32 Height=0;
        for(int Y=Y0;Y<=Y1;++Y)
            for(int X=X0;X<=X1;++X)
            {
                const int32 Z=Tops[X+Side*Y];
                if(Z>Height)Height=Z;
            }
        return Height;
    }
    void Drain()
    {
        int32 N=0;
        for(const FVector& Lip:Lips)
            if(Ceiling(Lip,22.)==0)Lips[N++]=Lip;
        Lips.SetNum(N);
    }
};

struct FCard
{
    FVector P,Axis;
    double Width,Length,Gain,Heat;
    bool Flat;
};

struct FView
{
    FVector Eye,Forward;
    float Zoom=0;
};

struct FCounts
{
    int32 Sent[Layers]={};
    int32 Covered=0,Drips=0,Clipped=0;
    double MaxGain=0;
};

struct FPattern
{
    int32 Climate=0,Tier=0;
    uint32 Salt=0;
    double Wind=1.;
    FCanopy Sky;

    int32 Budget(int32 I) const
    {
        if(Tier==1)return I==Fall?148:I==Wake?48:56;
        return I==Fall?312:I==Wake?100:128;
    }
    int32 Glyph(int32 I) const
    {
        constexpr int32 Shapes[4][Layers]={{1,0,1},{1,0,1},{1,3,3},{0,4,2}};
        return Shapes[Climate][I];
    }

    template<class Sink>
    FCounts Sample(double T,const FView& Cam,Sink Emit) const
    {
        FCounts Count;
        const bool Sparse=Tier==1;
        const bool Rain=Climate==Downpour,Ice=Climate==Rime,Hot=Climate==Copper;
        const double Radius=Sparse?1280.:1820.;
        const double Radius2=Radius*Radius;
        const double Shade=(.88+.12*Wind)*(1.-.66*Cam.Zoom);
        auto Put=[&](int32 Layer,FVector P,FVector Axis,double W,double L,double Gain,double Heat,bool Flat=false)
        {
            if(Gain<.009)return;
            const FVector D=P-Cam.Eye;
            const double D2=D.X*D.X+D.Y*D.Y+D.Z*D.Z;
            if(D2>=Radius2||D2<168.*168.)return;
            const double Range=FMath::Sqrt(D2);
            const double Dot=(D.X*Cam.Forward.X+D.Y*Cam.Forward.Y+D.Z*Cam.Forward.Z)/Range;
            if(Dot<.427)return;
            // Subtract each card's angular extent so even its nearest edge
            // clears the central 3 degrees, including long streaks and rain veils.
            const double Extent=.5*FMath::Sqrt(W*W+L*L);
            const double Sight=Ramp((FMath::Sqrt(FMath::Max(0.,1.-Dot*Dot))-Extent/Range-.053)*6.2);
            Gain*=Shade*Sight*Ramp((Range-168.)/208.)*Ramp((Radius-Range)/(Radius*.36))*Ramp((Dot-.427)*7.4);
            if(Gain<.009)return;
            if(Count.Sent[Layer]>=Budget(Layer)){++Count.Clipped;return;}
            // Same conservative bound for every possible orientation of the quad.
            const int32 Top=Sky.Ceiling(P,Extent);
            if(P.Z-(Flat?0.:Extent)<=Top){++Count.Covered;return;}
            Count.MaxGain=FMath::Max(Count.MaxGain,Gain);
            ++Count.Sent[Layer];
            Emit(Layer,FCard{P,Axis,W,L,Gain,Unit(Heat),Flat});
        };
        auto Water=[&](FVector P,double Age,double Power,double Hue)
        {
            if(Age<0.||Age>=.39)return;
            const double U=Age/.39;
            const double Dia=7.+32.*U*(1.37-.37*U);
            P.Z=2.7;
            Put(Surface,P,FVector(0,1,0),Dia,Dia,Power*(1.-U)*.96,Hue,true);
            if(Age<.123)
            {
                const double Q=Age/.123;
                P.Z+=4.+37.*Q*(1.-Q);
                Put(Fall,P,FVector(.38,0,1),3.,6.,Power*(1.-Q),Hue);
            }
        };

        if(Rain)
        {
            for(const FVector& Lip:Sky.Lips)
            {
                if(FVector::DistSquared2D(Lip,Cam.Eye)>Radius2)continue;
                const uint32 H=Mix(Salt^uint32(FCanopy::Cell(Lip.X))*3929u^uint32(FCanopy::Cell(Lip.Y))*2579u);
                const double Period=1.41+.66*Draw(H);
                const double Elapsed=Loop(T/Period+Draw(Mix(H)))*Period;
                // A bead holds briefly under the gutter, then accelerates
                // and strikes the same point that seeds the paired wave.
                const double Flight=FMath::Sqrt(Lip.Z/570.);
                const double U=Unit((Elapsed-.105)/Flight);
                if(Elapsed<.105+Flight)
                {
                    const int Before=Count.Sent[Fall];
                    Put(Fall,{Lip.X,Lip.Y,Lip.Z*(1.-U*U)},{0,0,1},5.,6.+20.*U,.93,.72);
                    if(Count.Sent[Fall]!=Before)++Count.Drips;
                }
                else Water(Lip,Elapsed-.105-Flight,1.04,.72);
            }
        }
        const double Pulse=T*.89+.12*FMath::Sin(T*.92);
        const double Gust=Wind*(.70+.22*FMath::Cos(Pulse)+.08*FMath::Sin(Pulse*2.1));
        const FVector Air(.19*Gust,.105*Wind,-1);
        // Absolute tile coordinates keep drops fixed in the world through
        // strafes, quick turns and teleports. Margin includes maximum sway.
        constexpr double Tile=326.;
        const int32 CX=FMath::RoundToInt(Cam.Eye.X/Tile),CY=FMath::RoundToInt(Cam.Eye.Y/Tile);
        const int32 Edge=Sparse?5:7;
        const int32 Density=Sparse?5:9;
        const double Feed=(Radius+399.)*(Radius+399.);
        for(int32 Y=CY-Edge;Y<=CY+Edge;++Y)
        for(int32 X=CX-Edge;X<=CX+Edge;++X)
        {
            const FVector Center(X*Tile,Y*Tile,0.);
            if(FVector::DistSquared2D(Center,Cam.Eye)>Feed)continue;
            const uint32 Key=Mix(Salt^uint32(X)*0x9e3779b1u^uint32(Y)*0x85ebca77u);
            const double Phase=Draw(Key)*6.2831853;
            const double Current=.5+.5*FMath::Sin(Pulse+Phase);
            for(int32 J=0;J<Density;++J)
            {
                const uint32 Seed=Mix(Key+uint32(J)*0x27d4eb2du);
                const double A=Draw(Seed),B=Draw(Mix(Seed)),C=Draw(Mix(Seed+1)),F=Draw(Mix(Seed+2));
                const FVector Origin=Center+FVector((A-.5)*Tile,(B-.5)*Tile,0);
                const double Ceiling=1020.+300.*F;
                const double Hue=.16+.48*B+.34*Current;
                if(Rain)
                {
                    const double Rate=.79+.3*C;
                    const double U=Loop(T*Rate+F);
                    FVector P=Origin-Air*((1.-U)*Ceiling);
                    P.Z=(1.-U)*Ceiling;
                    const double Bright=(.4+.27*B)*Ramp(U*8.);
                    Put(Fall,P,Air,3.4+1.7*F,30.+28.*B,Bright,Hue);
                    Water(Origin,U/Rate,.91,Hue);
                    // Far rain appears in small, softly sheared groups.
                    if(J<2&&FVector::DistSquared2D(Cam.Eye,P)>640.*640.)
                    {
                        const FVector Offset=Air*86.+FVector(59,69,0);
                        Put(Wake,P+Offset,Air,44.,124.,Bright*.65,Hue);
                    }
                    continue;
                }
                const double Rate=Ice?.083+.036*C:Hot?.121+.051*C:.051+.029*C;
                const double U=Loop(T*Rate+F);
                const double Height=Ice?Ceiling*(1.-U):Hot?17.+U*640.:42.+U*515.;
                const double Angle=Phase+T*(Ice?1.08:Hot?2.24:.78)+A*4.;
                const double Curl=FMath::Sin(Angle);
                const double Twist=FMath::Cos(Angle);
                const double Drift=(U-.5)*(Ice?354.:135.)*Wind;
                const double Eddy=(24.+35.*B)*Gust;
                FVector P=Origin+FVector(Drift+Eddy*Twist,.56*Drift+Eddy*Curl,Height);
                const double Fade=Ramp(U*8.)*Ramp((1.-U)*5.);
                const double Flare=Fade*(.74+.26*Twist);
                if(Ice)
                {
                    const double Size=3.4+5.4*F;
                    Put(Fall,P,{Twist*.5,Curl*.5,1.},Size,Size*.81,.88*Flare,Hue);
                    if(!J&&Current>.27)
                    {
                        // Ground-level spindrift accelerates with the same squall.
                        const double Pass=Loop(T*(.49+.19*Gust)+A);
                        FVector Low=Origin+FVector((Pass-.5)*444.,88.*Curl,44.+13.*Twist);
                        Put(Surface,Low,{1.,.26,.09*Twist},18.,76.,.32*Current*Ramp(Pass*6.)*Ramp((1.-Pass)*5.),Hue);
                    }
                    if(J==1)Put(Wake,P,{1.,.48,-.48},10.,59.,.32*Fade*Current,Hue);
                }
                else
                {
                    const double Size=Hot?3.4+4.6*C:5.+8.*F;
                    if(!Hot)P.Z+=26.*Twist;
                    const FVector Axis(.28*Wind-.49*Curl,.35*Twist,1.);
                    const double Color=Hot?.75*(1.-U)+.25*Current:.28*Hue+.72*Current;
                    Put(Fall,P,Axis,Size,Size*(Hot?1.44:1.),.89*Flare,Color);
                    if(J%3==0)
                    {
                        Put(Wake,P-Axis*(Hot?11.:6.),Axis,Hot?3.8:2.8,Hot?26.:14.,.44*Flare,Color);
                        Put(Surface,P+FVector(12.*Twist,13.*Curl,8.),Axis,Size*.59,Size*.59,.61*Flare,Color);
                    }
                }
            }
        }
        return Count;
    }
};
}
