#pragma once
#include "CoreMinimal.h"

// Shape is a game-thread loader. The immutable cache retains only positions
// and the authored flat normal per face. No welding across panel boundaries.
namespace FluxShapeData
{
constexpr int64 MaxBytes=8ll*1024*1024;
struct FSection
{
    TArray<FVector> V,Faces;
};
using FParts=TMap<FColor,FSection>;

struct FBuffers
{
    TArray<FVector> N;
    TArray<FVector2D> UV;
    TArray<int32> I;
    void Expand(const FSection& S)
    {
        const int32 Count=S.V.Num();
        const int32 Prev=I.Num();
        I.SetNumUninitialized(Count,EAllowShrinking::No);
        N.SetNumUninitialized(Count,EAllowShrinking::No);
        UV.SetNumUninitialized(Count,EAllowShrinking::No);
        for(int32 Index=Prev;Index<Count;++Index)I[Index]=Index;
        for(int32 Face=0;Face<S.Faces.Num();++Face)
        {
            const FVector Normal=S.Faces[Face],A=Normal.GetAbs();
            const bool XY=A.Z>FMath::Max(A.X,A.Y);
            const bool YZ=!XY&&A.X>A.Y;
            for(int32 K=Face*3;K<Face*3+3;++K)
            {
                N[K]=Normal;
                const FVector Q=S.V[K];
                const FVector2D Tex=XY?FVector2D(Q.X,Q.Y):YZ?FVector2D(Q.Y,Q.Z):FVector2D(Q.X,Q.Z);
                UV[K]=Tex/25.;
            }
        }
    }
};

// Decimal artwork uses short integers and fractions. Up to nine digits both
// the numerator and the divisor are exactly representable as doubles. Keep
// the actual division (also for signed zero). Unusual valid literals use
// the original conversion. The caller already bounded the token length.
inline bool Number(const TCHAR* S,double& Value)
{
    const TCHAR* P=S;
    const bool Negative=*P=='-';
    if(Negative||*P=='+')++P;
    int32 Mantissa=0,Scale=1,Digits=0;
    bool Point=false;
    for(;*P;++P)
    {
        if(*P=='.'&&!Point){Point=true;continue;}
        if(*P=='e'||*P=='E')break;
        if(*P<'0'||*P>'9')return false;
        if(++Digits<=9)
        {
            Mantissa=10*Mantissa+(*P-'0');
            if(Point)Scale*=10;
        }
    }
    if(!Digits)return false;
    if(*P)
    {
        ++P;
        if(*P=='+'||*P=='-')++P;
        if(!*P)return false;
        for(;*P;++P)if(*P<'0'||*P>'9')return false;
        Value=FCString::Atod(S);
    }
    else if(Digits>9)Value=FCString::Atod(S);
    else
    {
        Value=double(Mantissa)/double(Scale);
        if(Negative)Value=-Value;
    }
    return FMath::IsFinite(Value)&&Value>=-1.e8&&Value<=1.e8;
}

// Destructive, bounded tokenizer over a private FString. Length excludes
// its trailing NUL. Preserve FCString conversion, CR/LF and section order.
template<class Visitor>
inline bool ForEachFace(TCHAR* Data,int32 Length,Visitor&& Visit)
{
    if(!Data||Length<=0||Length>MaxBytes)return false;
    int32 Rows=0;
    for(int32 At=0;At<Length;)
    {
        const TCHAR* Token[12];
        int32 Count=0;
        bool Skip=false;
        while(At<Length)
        {
            const TCHAR First=Data[At];
            if(First=='\r'||First=='\n'){++At;break;}
            if(First==' '||First=='\t'){++At;continue;}
            const int32 Start=At;
            while(At<Length)
            {
                const TCHAR C=Data[At];
                if(C==' '||C=='\t'||C=='\r'||C=='\n')break;
                if(!C)Skip=true;
                ++At;
            }
            if(Count>=12||At-Start>64)Skip=true;
            else Token[Count++]=Data+Start;
            if(At<Length)
            {
                const TCHAR End=Data[At];
                Data[At++]=0;
                if(End=='\r'||End=='\n')break;
            }
        }
        if(Skip||Count!=12)continue;
        int32 Channels[3]={};
        for(int32 J=0;J<3;++J)
        {
            for(const TCHAR* P=Token[J];*P;++P)
            {
                if(*P<'0'||*P>'9'){Skip=true;break;}
                Channels[J]=Channels[J]*10+(*P-'0');
                if(Channels[J]>255){Skip=true;break;}
            }
        }
        if(Skip)continue;
        const FColor C{uint8(Channels[0]),uint8(Channels[1]),uint8(Channels[2])};
        double XYZ[9];
        for(int32 J=0;J<9;++J)if(!Number(Token[J+3],XYZ[J])){Skip=true;break;}
        if(Skip)continue;
        const FVector P[]={FVector(XYZ[0],XYZ[1],XYZ[2]),FVector(XYZ[3],XYZ[4],XYZ[5]),FVector(XYZ[6],XYZ[7],XYZ[8])};
        if(++Rows>100000||!Visit(C,P))return false;
    }
    return Rows!=0;
}

inline bool Read(TCHAR* Data,int32 Length,FParts& Parts)
{
    const bool Ok=ForEachFace(Data,Length,[&](FColor C,const FVector* P)
    {
        auto& S=Parts.FindOrAdd(C);
        if(Parts.Num()>256)return false;
        S.V.Append(P,3);
        S.Faces.Add(((P[2]-P[0])^(P[1]-P[0])).GetSafeNormal());
        return true;
    });
    if(!Ok){Parts.Reset();return false;}
    for(auto& Pair:Parts)
    {
        Pair.Value.V.Shrink();
        Pair.Value.Faces.Shrink();
    }
    return true;
}
}
