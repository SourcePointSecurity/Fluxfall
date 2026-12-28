#pragma once

// Uses only the immutable, already computed enemy flow. No second flood,
// world trace, allocations per cell or mutation of the tactical field.
// Include after Arena.h. The portable replay exercises the same functions.
struct FBreadcrumbPath
{
    TArray<FVector> Legs,Raw;
    FVector Source{};
    double Length=0;
    int Tests=0;
#if WITH_DEV_AUTOMATION_TESTS
    static bool CheckGrid();
#endif
    bool Retained=false;
    static bool PreferB(double ToA,double ToB,int Last)
    {
        // 5.2 m hysteresis for two nearly equal branches. The user's pin
        // and physical capture take precedence over automatic distance.
        return ToB+(Last==1?520.:Last==2?-520.:0.)<ToA;
    }
    void Reset(){Legs.Reset();Length=0;Retained=false;}

    static bool Straight(const FFluxNav& N,FVector From,FVector End)
    {
        if(N.Layered())return N.Line(From,End);
        constexpr int W=FFluxNav::W,S=FFluxNav::Spacing;
        if(N.Blocked.Num()!=W*W)return false;
        int At=N.Cell(From);
        const int Last=N.Cell(End);
        if(N.Blocked[At]||N.Blocked[Last])return false;
        const int SX=End.X>From.X?1:-1,SY=End.Y>From.Y?1:-1;
        const FVector C=N.Center(At);
        const double X=FMath::Abs(End.X-From.X),Y=FMath::Abs(End.Y-From.Y);
        double TX=(S*.5+(C.X-From.X)*SX)*Y,TY=(S*.5+(C.Y-From.Y)*SY)*X;
        while(At!=Last)
        {
            const bool Row=At/W==Last/W,Col=At%W==Last%W;
            if(!Col&&!Row&&FMath::Abs(TX-TY)<1.e-5&&
               (N.Blocked[At+SX]||N.Blocked[At+SY*W]))return false;
            if(!Col&&(Row||TX<TY)){At+=SX;TX+=S*Y;}
            else{At+=SY*W;TY+=S*X;}
            if(N.Blocked[At])return false;
        }
        return true;
    }
    bool Build(const FFluxNav& N,FVector From,FVector End,bool Sticky)
    {
        const bool Keep=Sticky&&Legs.Num()>2&&(!N.Layered()||FMath::Abs(End.Z-Legs[Legs.Num()-1].Z)<80.)&&(End-Legs[Legs.Num()-1]).Size2D()<125.;
        const auto Old=Keep?Legs[1]:From;
        // Avoid switching exits every time the cached flow source changes
        // cell. Reuse only a small neighborhood with an unchanged endpoint.
        if(Keep&&(From-Source).Size2D()<190.&&(End-Legs[Legs.Num()-1]).Size2D()<.5&&
           (From-Old).Size2D()>150.&&Straight(N,From,Old))
        {
            const auto A=Old-From,B=Old-Source;
            if(A.X*B.X+A.Y*B.Y>0.)
            {
                Length+=A.Size2D()-(Legs[0]-Old).Size2D();
                Legs[0]=From;Tests=1;Retained=true;return true;
            }
        }
        Reset();Tests=0;Source=From;
        const int Count=(N.Layered()?2:1)*FFluxNav::W*FFluxNav::W;
        if(N.Next.Num()!=Count||N.CachedStart<0||!N.Walkable(From)||!N.Walkable(End))return false;
        int At=N.Node(End);
        if(N.Next[At]<0)return false;
        // The field origin lags slightly during a sprint. Only splice to
        // the live player through a verified clear segment.
        Raw.Reset();Raw.Add(End);
        while(At!=N.CachedStart)
        {
            if(At<0||At>=Count||Raw.Num()>640)return false;
            At=N.Next[At];
            if(At<0||At>=Count)return false;
            Raw.Add(N.Site(At));
        }
        FVector Start=From;
        Legs.Add(From);
        for(int I=Raw.Num();I>0;)
        {
            int J=0;
            for(;J<I;++J)
            {
                if(++Tests>2048){Reset();return false;}
                if(Straight(N,Start,Raw[J]))break;
            }
            if(J>=I||Legs.Num()>=48){Reset();return false;}
            auto P=N.OnFloor(Raw[J]);
            Legs.Add(P);Length+=(P-Start).Size2D();
            Start=P;I=J;
        }
        // Suppress alternating corner choices near cell boundaries. Both
        // adjacent segments must remain valid. Never steer back to a turn.
        if(Keep&&Legs.Num()>2&&(Old-From).Size2D()>140.&&(Old-Legs[1]).Size2D()<560.)
        {
            const auto A=Old-From,B=Legs[1]-From;
            const auto Extra=A.Size2D()+(Legs[2]-Old).Size2D()-B.Size2D()-(Legs[2]-Legs[1]).Size2D();
            if(A.X*B.X+A.Y*B.Y>0.&&Extra<100.&&Straight(N,From,Old)&&Straight(N,Old,Legs[2]))
            {
                Length+=Extra;Legs[1]=Old;Retained=true;
            }
        }
        return true;
    }
};
