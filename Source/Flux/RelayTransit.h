#pragma once
#include "CoreMinimal.h"

class AActor;
class UWorld;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;
class UTextRenderComponent;

namespace RelayTransit
{
constexpr double Radius=390.;
constexpr double Warning=2.6;
constexpr double Duration=4.4;
constexpr double Lead=1.;
constexpr double FirstArrival=5.2;
constexpr int32 First=40;

struct FLine
{
    int32 Id=INDEX_NONE;
    int32 Sign=1;
    bool Present() const { return Id>=0&&Id<4; }
    double Straight() const { return Id==0 ? 4400. : Id==1 ? 3870. : 4180.; }
    double Length() const { return 4.*Straight()+8000.*UE_DOUBLE_PI; }
    double Period() const { return Id==0?20.:Id==1?18.:Id==2?24.:22.; }
    static FVector Station(int32 I) { return FVector(I?-4000.:4000.,0.,0.); }
    static double Loop(double Value,double Limit)
    {
        return Value-Limit*FMath::FloorToDouble(Value/Limit);
    }
    // A stadium centreline with C1 joins. Only the freight line flexes
    // between the stations. Track geometry and carriage poses share this sampler.
    FVector Point(double S) const
    {
        const double D=Loop(S,Length());
        const int Side=D<Length()*.5 ? 1 : -1;
        const double T=Side>0 ? D : D-Length()*.5;
        const double Limit=Straight();
        double X=4000.,Y=T;
        if(T>=Limit&&T<=Limit+4000.*UE_DOUBLE_PI)
        {
            const double Theta=(T-Limit)/4000.;
            X=4000.*FMath::Cos(Theta);
            Y=Limit+4000.*FMath::Sin(Theta);
        }
        else
        {
            if(T>Limit){Y=Length()*.5-T;X=-4000.;}
            if(Id==0)
            {
                const double Shift=FMath::Sin(UE_DOUBLE_PI*Y/Limit);
                X+=(X>0?1.:-1.)*590.*Shift*Shift*Shift;
            }
        }
        X*=Side; Y*=Side;
        double Z=Id==0 ? 1180. : 1060.;
        if(Id==2)
        {
            // Oval cloud route. A low pass at either quay, open sky above the piers.
            const double Tether=2.*UE_DOUBLE_PI*D/Length();
            X=4000.*FMath::Cos(Tether);
            Y=7920.*FMath::Sin(Tether);
            Z=1390.+1290.*FMath::Square(FMath::Sin(Tether));
        }
        if(Id==3)Z=2120.+.17*Y+.0000055*Y*Y;
        return FVector(X,Y*Sign,Z);
    }
    FVector Right(double S) const
    {
        const FVector Along=Point(S+2.)-Point(S-2.);
        return FVector(-Along.Y,Along.X,0).GetSafeNormal();
    }
    double DistanceAt(double Seconds) const { return (Seconds-FirstArrival)*Length()/Period(); }
    FTransform Car(double Seconds,int Index=0) const
    {
        const double S=DistanceAt(Seconds)-(Index==0?0.:Index==1?1370.:2460.);
        const FVector Heading=Point(S+135.)-Point(S-135.);
        // A maglev clearance over each railhead keeps the body clear at transitions.
        return FTransform(Heading.Rotation(),Point(S)+FVector(0,0,29));
    }
    // Elapsed seconds from shield opening, wrapped to one circuit.
    double Phase(double Seconds,int I) const { return Loop(Seconds-FirstArrival+Lead-I*.5*Period(),Period()); }
};

struct FStop
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Color;
    TWeakObjectPtr<UTextRenderComponent> Label;
    TWeakObjectPtr<UPointLightComponent> Glow;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Wake,Streamers;
    double LastGust=-1;
    int32 LastLabel=-1;
    double NextPulse=0.;
    int32 Hits=0;
};
struct FTraffic
{
    FLine Route;
    TWeakObjectPtr<UProceduralMeshComponent> Cars[3];
    FStop Stops[2];
    double Elapsed=0.;
    int32 CarCount=0;
    bool Loaded=false;
    void Build(AActor* Owner,FLine In);
    void Advance(UWorld* World,double Dt);
    bool Absorb(UWorld* World,FVector Pawn,FVector At);
    bool Open(int I) const { return Route.Present()&&Route.Phase(Elapsed,I)<Duration; }
    double Remaining(int I) const { return (Open(I)?Duration:Route.Period())-Route.Phase(Elapsed,I); }
    static bool Within(FVector Pawn,int I)
    {
        return Pawn.Z>=0.&&Pawn.Z<675.&&FVector::DistSquared2D(Pawn,FLine::Station(I))<=Radius*Radius;
    }
};
}

const RelayTransit::FTraffic* FluxTraffic(UWorld* World);
bool FluxInterceptBolt(UWorld* World,FVector Pawn,FVector At);
