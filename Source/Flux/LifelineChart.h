#pragma once

namespace LifelineOps
{
// Full-screen chart coordinates are logical pixels relative to the center.
// Shift only the printed symbol. The world anchor and its path never move.
struct FChartSlot
{
    double X=0,Y=0,Half=0;
};
struct FChartLabels
{
    // Operator, jobs, prism, tender, both rescues, lift, four posts, three
    // specialists. A convoy cannot overlap the initial jobs in normal play.
    static constexpr int Capacity=16;
    static constexpr double Edge=271.,Margin=3.;
    FChartSlot Spots[Capacity]={};
    int Count=0;

    static constexpr double Limit(double Value,double Side)
    {
        return Value< -Side?-Side:Value>Side?Side:Value;
    }
    static constexpr bool Collides(FChartSlot A,FChartSlot B)
    {
        const double Gap=A.Half+B.Half+Margin;
        return A.X>B.X-Gap&&A.X<B.X+Gap&&A.Y>B.Y-Gap&&A.Y<B.Y+Gap;
    }
    bool Occupied(FChartSlot Test)const
    {
        for(int I=0;I<Count;++I)if(Collides(Test,Spots[I]))return true;
        return false;
    }
    FChartSlot Next(double X,double Y,double Half)
    {
        const double Bound=Edge-Half;
        X=Limit(X,Bound);Y=Limit(Y,Bound);
        FChartSlot Best{X,Y,Half};
        if(Occupied(Best))
        {
            // The nearest free point lies on an edge of one blocked box
            // or at the crossing of two edges. At most 33 candidates per
            // axis, visited only on an open chart when symbols overlap.
            double Column[2*Capacity+1]={X},Row[2*Capacity+1]={Y};
            int Choices=1;
            for(int I=0;I<Count;++I)
            {
                const auto& P=Spots[I];
                const double Gap=Half+P.Half+Margin+.25;
                for(int Sign=-1;Sign<=1;Sign+=2)
                {
                    Column[Choices]=Limit(P.X+Sign*Gap,Bound);
                    Row[Choices]=Limit(P.Y+Sign*Gap,Bound);
                    ++Choices;
                }
            }
            double Lowest=1.e12;
            for(int I=0;I<Choices;++I)for(int J=0;J<Choices;++J)
            {
                const double DX=Column[I]-X,DY=Row[J]-Y,Cost=DX*DX+DY*DY;
                if(Cost>=Lowest)continue;
                FChartSlot Test{Column[I],Row[J],Half};
                if(Occupied(Test))continue;
                Lowest=Cost;Best=Test;
            }
        }
        if(Count<Capacity)Spots[Count++]=Best;
        return Best;
    }
};
}
