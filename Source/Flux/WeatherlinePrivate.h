#pragma once
#include "Weatherline.h"
#include "WeatherlineMarks.h"
class UProceduralMeshComponent;

struct FTraceCanvas
{
    using FMark=Weatherline::FStamp;
    using FFace=Weatherline::FCard;
    Weatherline::FStride Step;
    Weatherline::FSole Boots,Paws;
    Weatherline::FStream Stream;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Points;
    TArray<FVector2D> UV,Life;
    TArray<FColor> Color;
    TArray<int32> Triangles;
    int32 Current=0,Queries=0;
    bool Failed=false,Visible=false,Quiet=false,Limited=false,Right=false;
    double LastStep=-1,LastPet=-1,LastSlide=-1,LastAccent=-1,Age=-1;
    void Stop();
    void Hide();
    bool Prepare(AField& F);
    void Quad(const FFace& Card);
    void Draw(AField& F);
    void Audio(AField& F,const FMark& S);
    void Play(AField& F,const GroundPet::FHeels& Pet);
#if !UE_BUILD_SHIPPING
    int32 Frames=0,Stamps=0,Samples=0,Reject=0,Climb=0,Peak=0,Maximum=0,Reduced=0;
    int32 Prints[Weatherline::Species+1]{},Beds[4]{},Shape[10]{},Actions[4]{};
    double WorkUS=0,HighestTilt=0,WorstHeel=0,PlayerGap=0;
    FVector Heel=FVector::ZeroVector;
    FVector Touchdown=FVector::ZeroVector,Trail=FVector::ZeroVector;
    int32 UpHill=0,DownHill=0;
#endif
};
