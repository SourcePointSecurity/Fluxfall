#pragma once
#include "CoreMinimal.h"
#include "ZephyrPlan.h"

struct FCisternRect { FVector Center,Half; };
struct FCisternRamp
{
    FVector Low,High;
    float HalfWidth=448.f;
    double Along(FVector Point) const
    {
        const FVector Delta=Point-Low,Axis=High-Low;
        return (Delta.X*Axis.X+Delta.Y*Axis.Y)/2048.;
    }
    double Across(FVector Point) const
    {
        const FVector Delta=Point-Low,Axis=High-Low;
        return (Delta.X*Axis.Y-Delta.Y*Axis.X)/2048.;
    }
};
struct FCistern
{
    int Id=-1;
    TArray<FCisternRect> Pads;
    TArray<FCisternRamp> Ramps;
    TArray<FVector> Sites;
    TArray<float> Yaw;
    TArray<FVector> Fountains;
    TArray<float> FlowYaw;
    FVector Hero=FVector::ZeroVector;
    TArray<FTransform> Posts,Grilles,Ribs,Doors,Stories,Facades;
    Zephyr::FSite Air;
    TArray<FTransform> Skyline,Coffers;
    bool Aerie() const {return Id>=Zephyr::First-Waterway::First&&Id<Zephyr::Count-Waterway::First;}
    bool Garden() const {return Id>=Waterway::Total&&Id<Waterway::Total+Glasshouse::Total;}
    int Cultivar() const {return Garden()?(Id-Waterway::Total)/3:-1;}
    TArray<FTransform> Trusses,Grafts,Garlands;
    int Region() const {return Aerie()?int(Air.Region()==0):Garden()?int(Cultivar()==0||Cultivar()==2):Id/5;}
    bool Present() const {return Id>=0&&Id<Zephyr::Count-Waterway::First;}
    bool Deck(FVector Point) const
    {
        for(auto& Rect:Pads)
        {
            const FVector L=(Point-Rect.Center).GetAbs();
            if(L.X<=Rect.Half.X+.01&&L.Y<=Rect.Half.Y+.01)return true;
        }
        return false;
    }
    float Floor(FVector Point) const
    {
        for(auto& Ramp:Ramps)
        {
            const double D=Ramp.Along(Point);
            if(D>=0&&D<2048.&&FMath::Abs(Ramp.Across(Point))<=Ramp.HalfWidth+.01)
                return float(D*.25);
        }
        return Point.Z>=384.&&Deck(Point)?512.f:0.f;
    }
    bool Upper(FVector Point) const {return Floor(Point)>=256.f;}
};
