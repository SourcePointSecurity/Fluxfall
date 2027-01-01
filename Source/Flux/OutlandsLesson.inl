// Animated field diagram in the school header. Never touches the pilot,
// target list, gun or XP. Reduced motion uses a representative held frame.
{
    const int32 Route=FMath::Clamp(S.TrainingPick,0,2);
    const int32 RankNow=Dockcraft::Rank(P.DockXP.IsValidIndex(Route)?P.DockXP[Route]:0);
    const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;
    const float Beat=Still?.63f:FMath::Fmod(F.Clock,3.1f)/3.1f;
    const FLinearColor Hue=Route==0?Jade:Route==1?Amber:FLinearColor(.61f,.69f,1.f);
    const FLinearColor Etch(.106f,.183f,.20f);
    Box(346,63,533,65,FLinearColor(.013f,.038f,.053f));
    Box(346,63,3,65,Hue);
    Text(FString::Printf(TEXT("RANK %d    /    PREVIEW"),RankNow),365,72,12,Gray,false,175);
    const TCHAR* Cue=Route==0?TEXT("Dodge to reload"):Route==1?TEXT("Block to repel"):
        RankNow>=3?TEXT("Chain lightning"):TEXT("Arc on cast");
    Text(Cue,365,92,17,White,false,172);
    for(int32 N=0;N<16;++N)Box(545.f+N*20,121,8,1,Etch);
    auto Chip=[&](float X,float Y,FLinearColor Paint)
    {
        Box(X-8,Y-13,16,12,Paint);
        Box(X-6,Y-10,13,5,Deep);
        Box(X+2,Y-9,5,2,White);
        Box(X-13,Y+1,26,7,Paint);
        Box(X-8,Y+8,16,6,Paint);
        Box(X-2,Y+3,4,7,Deep);
    };
    auto Ringlet=[&](float X,float Y,float R,FLinearColor Paint)
    {
        float A=X+R,B=Y;
        for(int32 N=1;N<=18;++N)
        {
            const float T=N*(2.f*PI/18.f);
            const float J=X+R*FMath::Cos(T),K=Y+R*FMath::Sin(T);
            Line(A,B,J,K,1.8f,Paint);
            A=J;B=K;
        }
    };
    if(Route==0)
    {
        const float T=FMath::SmoothStep(.12f,.69f,Beat);
        const float X=563.f+171.f*T;
        Box(542,108,68,11,Etch);
        Box(690,108,72,11,Etch);
        Line(610,114,690,114,1.5f,Gray);
        if(T>0.f&&T<1.f)
        {
            for(int32 N=0;N<3;++N)Box(X-40.f+5.f*N,82.f+N*7.f,15.f+N*3.f,2.f,Hue);
            Ringlet(X,91,18,Hue);
        }
        Chip(X,92,Hue);
        // Five magazine cells. The fifth cell is the 20% refill.
        for(int32 N=0;N<5;++N)
        {
            const float U=793.f+N*13;
            const auto Color=N<4?Gray:Beat>=.57f?Hue:Etch;
            Box(U,89,9,18,Color);
            Box(U+2,85,5,3,Color);
            Box(U,109,9,2,Color);
        }
    }
    else if(Route==1)
    {
        const float Hit=FMath::SmoothStep(.12f,.44f,Beat);
        const float Back=FMath::SmoothStep(.44f,.85f,Beat);
        Chip(578,97,Hue);
        Box(551,102,75,16,Etch);
        Box(551,102,75,2,Hue);
        Line(621,78,638,84,3,Hue);
        Line(638,84,638,100,3,Hue);
        Line(638,100,621,111,3,Hue);
        if(Beat<.45f)Line(795-149*Hit,92,813-149*Hit,92,3.f,Red);
        else for(int32 N=0;N<3;++N)
        {
            const float X=653+158*Back-N*10.f;
            if(X<642)continue;
            Line(X,75-N*2.f,X+9,93,2.3f,Hue);
            Line(X+9,93,X,111+N*2.f,2.3f,Hue);
        }
        Chip(824+15*Back,96,Red);
    }
    else
    {
        Chip(572,96,Hue);
        const int32 Links=RankNow>=3?3:1;
        const float Cast=FMath::SmoothStep(.08f,.72f,Beat)*Links;
        for(int32 N=0;N<Links;++N)
        {
            const float X=Links==1?782.f:664.f+N*86;
            const float Y=N==1?81.f:101.f;
            const float A=N==0?591.f:X-74.f,B=N==0?94.f:N==1?101.f:81.f;
            const float To=FMath::Clamp(Cast-N,0.f,1.f);
            Diamond(X,Y,11,Red,2.7f);
            if(To>.96f)Ringlet(X,Y,17,Hue);
            if(RankNow>=4&&To>.96f)Box(X-3,Y-3,6,6,White);
            const float Span=X-12.f-A;
            for(int32 J=1;J<=6&&J<=To*6.f+.5f;++J)
            {
                const float U=J/6.f;
                Line(A+Span*(U-1.f/6),FMath::Lerp(B,Y,U-1.f/6)+(J==1?0.f:(J%2?5.f:-5.f)),
                     A+Span*U,FMath::Lerp(B,Y,U)+(J==6?0.f:(J%2?-5.f:5.f)),2.5f,Hue);
            }
        }
    }
}
