#pragma once
#include "CisternJets.h"
namespace CisternJets
{
struct FInspection
{
    int Count=0;
    bool Valid=true,IsHero=false;
    void Check(FPoint P)
    {
        if(!std::isfinite(P.X+P.Y+P.Z)||P.Z<.01||P.Z>556.)Valid=false;
        if(!IsHero&&(P.X<0.||P.X>=86.||std::abs(P.Y)>137.))Valid=false;
        if(IsHero&&(P.X*P.X+P.Y*P.Y>346.*346.||P.Z>307.))Valid=false;
    }
    void Quad(FVertex A,FVertex B,FVertex C,FVertex D)
    {
        ++Count;
        auto CheckPoint=[this](FVertex V)
        {
            Check(V.Pos);
            if(!std::isfinite(V.U+V.V+V.White+V.Shade)||V.White<0.||V.White>1.||V.Shade<.4||V.Shade>1.8)Valid=false;
        };
        CheckPoint(A);CheckPoint(B);CheckPoint(C);CheckPoint(D);
        auto Area=[](FPoint P,FPoint Q)
        {
            const double X=P.Y*Q.Z-Q.Y*P.Z,Y=P.Z*Q.X-P.X*Q.Z,Z=P.X*Q.Y-P.Y*Q.X;
            return X*X+Y*Y+Z*Z;
        };
        if(Area(B.Pos-A.Pos,C.Pos-A.Pos)<.000001||Area(C.Pos-A.Pos,D.Pos-A.Pos)<.000001)Valid=false;
    }
};
inline bool Verify(int& Faces,int& Poses)
{
    Poses=0;Faces=0;
    for(int T=1;T<=2;++T)for(int K=0;K<10;++K)
    for(int I=0;I<5;++I)
    {
        const bool Clock=K>=5,Hero=I==0;
        const double Offset=K*.38+I*.73;
        FInspection Sheet;
        Sheet.IsHero=Hero;
        if(Hero)Tower(Sheet,T,Clock);else Wall(Sheet,T,Offset,Clock);
        if(Sheet.Count<105||Sheet.Count>570||!Sheet.Valid)return false;
        Faces+=Sheet.Count*2;
        for(int Step=0;Step<140;++Step)
        {
            FInspection Drops;
            Drops.IsHero=Hero;
            const double Seconds=Step*.06813+(Step%3==1?604800.:0.);
            Spray(Drops,Seconds,Offset,Hero,Clock);
            if(!Drops.Valid||Drops.Count!=(Hero?36:89))return false;
            Faces+=Drops.Count*2;
            ++Poses;
        }
    }
    return Poses==14000&&Faces>2000000;
}
}
