    // All four silhouettes grow out of the parapets. Above 7.5 m the
    // decorative trusses have no collision. Solid uprights use the exact
    // parapet footprint and cannot close the through lane.
    void Crown(const Highline::FSpan& Span,int Lot)
    {
        Frame(Span.Center,Span.Vertical?90.:0.);
        const auto Pier=[&](double X,double Y,double H,int Tint)
        {
            Shape({X,Y,(430.+H)*.5},{78,78,H-430.},Tint|Solid);
            Shape({X,Y,H-48.},{96,95,90},Carbon);
            Shape({X,Y,H-26.},{97,96,23},Beacon|Distant);
            for(int K:{-1,1})
                Shape({X+K*40.,Y,(640.+H)*.5},{4,14,H-760.},Stripe|Distant);
        };
        const auto Cable=[&](FVector From,FVector To,double Width,int Tint)
        {
            const FVector Delta=To-From;
            const double SpanXY=FMath::Sqrt(Delta.X*Delta.X+Delta.Y*Delta.Y);
            const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Delta.Z,SpanXY));
            const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
            Shape((From+To)*.5,{FMath::Sqrt(SpanXY*SpanXY+Delta.Z*Delta.Z)+2.,Width,Width},
                Tint|Distant,FRotator(Pitch,Yaw,0));
        };
        const auto Hoop=[&](FVector At,double Radius,double Depth,int Tint,int CountBars,double Angle)
        {
            const double Radians=6.283185307179586/CountBars;
            const double Width=Radius*2.*FMath::Sin(.5*Radians)/FMath::Cos(.5*Radians);
            for(int J=0;J<CountBars;++J)
            {
                const double A=Radians*J;
                const double Y=Radius*FMath::Sin(A);
                const FVector P(Y*FMath::Sin(Angle),Y*FMath::Cos(Angle),Radius*FMath::Cos(A));
                Shape(At+P,{Depth,Width+3.,Depth},Tint|Distant,
                    FRotator(0,-FMath::RadiansToDegrees(Angle),FMath::RadiansToDegrees(A)));
            }
        };
        if(District==32)
        {
            // Kestrel. Twin moving axial turbines, inspection belts,
            // bus pipes and ladder-like fins above the flood channels.
            const FVector Hub(0,0,1410);
            for(int S:{-1,1})
            {
                Pier(0,S*560.,1820.,Hull);
                Shape({0,S*560.,1430},{586,130,167},Steel);
                for(int J=0;J<5;++J)
                    Shape({(J-2)*106.,S*630.,1430},{54,23,122},Stripe|Distant);
                Hoop(Hub+FVector(116.*S,0,0),510.,82.,Steel,24,0.);
                for(int J=0;J<3;++J)
                    Shape(Hub+FVector(173.*S,0,0),{42,110,933},Enamel|RotorBlade|Distant,FRotator(0,0,J*120.));
                Shape(Hub+FVector(S*215.,0,0),{173,173,48},Lamp|Round|Distant,FRotator(90,0,0));
                for(int J=0;J<3;++J)
                    Shape({(J-1)*87.,S*514.,1050},{61,61,432},Hull|Round);
            }
            Hoop(Hub,520.,33.,Beacon,32,0.);
            Shape(Hub,{265,265,442},Carbon|Round,FRotator(90,0,0));
            Shape({0,0,889},{235,1200,86},Steel);
            Shape({0,0,841},{58,1100,16},Beacon|Distant);
        }
        else if(District==33)
        {
            // Star Loom. Tilted brass meridians held over a suspended sun.
            // The angle changes by observatory, independent of map rotation.
            const FVector Hub(0,0,1550);
            const double Angle=(Lot%3)*.44+.24;
            for(int S:{-1,1})
            {
                Pier(S*336.,S*560.,1200.,Enamel);
                Cable({S*336.,S*560.,1140.},{0,0,920.},51,Steel);
                Cable({S*336.,S*560.,1160.},{0,0,2170.},21,Stripe);
                Shape(Hub+FVector(0,0,S*521.),{62,62,264},Enamel|Round);
                Shape(Hub+FVector(0,0,S*274.),{161,161,66},Beacon|Round|Distant);
            }
            Hoop(Hub,616.,59.,Hull,28,Angle);
            Hoop(Hub,516.,25.,Beacon,24,Angle+1.58);
            Hoop(Hub,449.,33.,Stripe,24,Angle-.75);
            Shape(Hub,{64,64,1294},Carbon|Round);
            for(int J=-3;J<=3;++J)
            {
                const double Radius=FMath::Sqrt(243.*243.-J*J*4900.);
                Shape(Hub+FVector(0,0,J*70.),{2.*Radius,2.*Radius,66},J%2?Lamp|Round|Distant:Beacon|Round|Distant);
            }
            for(int J=0;J<3;++J)
                Shape(Hub,{35,28,844},Stripe|RotorBlade|Distant,FRotator(0,0,J*120.));
        }
        else if(District==34)
        {
            // Viaduct. Long deck with parabolic suspension wires,
            // riveted portals, vertical hangers and angled anchor stays.
            constexpr double Spacing=1320.;
            for(int S:{-1,1})
            {
                const double X=S*Spacing;
                Shape({X,0,1660},{118,1227,195},Hull);
                Shape({X,0,1060},{86,1227,64},Steel);
                for(int J:{-1,1})
                {
                    const double Y=J*560.;
                    Pier(X,Y,2020.,Stripe);
                    for(int K=0;K<3;K++)
                        Shape({X+S*65.,J*(297.+K*76.),1660},{15,39,152},Enamel|Distant,FRotator(0,0,24));
                    Cable({X,Y,1950.},{S*2620.,Y,158.},32,Carbon);
                    Cable({X,Y,1030.},{X,J*142.,1645.},48,Steel);
                    for(int K=0;K<7;K++)
                    {
                        const double A=K/7.,B=(K+1)/7.;
                        const FVector Start(X*A,Y,821.+1129.*A*A);
                        Cable(Start,{X*B,Y,821.+1129.*B*B},31,Carbon);
                        if(!K && S<0)continue;
                        Cable({X*A,Y,430},Start,15,Enamel);
                        Shape(Start,{43,43,59},Lamp|Distant);
                    }
                }
            }
        }
        else
        {
            // Orchid. Columnar root armour and overlapping spear-shaped
            // leaves around hanging, luminous seed pods. Open sky in between.
            for(int S:{-1,1})
            {
                const double H=(Lot%3)*169.+(S>0?1700.:1280.);
                const double X=S*(Span.HalfDeck()-196.);
                const FVector Tip(X,S*560.,H);
                Pier(X,S*560.,H,Bark);
                for(int K=0;K<8;++K)
                {
                    const double Azimuth=K*45.+Lot*17.;
                    const double R=Azimuth*.01745329252;
                    const FVector D(FMath::Cos(R),FMath::Sin(R),0);
                    const double BranchLength=K%2?479.:634.;
                    const FVector Elbow=Tip+D*(BranchLength*.47)+FVector(0,0,149.);
                    const FVector LeafEnd=Tip+D*BranchLength-FVector(0,0,K%2?41.:146.);
                    Cable(Tip,Elbow,50,Bark);
                    Shape((Tip+Elbow)*.5,{BranchLength*.59,142,49},Leaf|Distant,FRotator(28,Azimuth,0));
                    Shape((Elbow+LeafEnd)*.5,{BranchLength*.68,103,36},K%2?Frond|Distant:Leaf|Distant,
                        FRotator(K%2?-37.:-41.,Azimuth,0));
                    if(K%2)continue;
                    const FVector Pod=Elbow-FVector(0,0,294);
                    Cable(Elbow,Pod,11,Leaf);
                    Shape(Pod,{86,86,164},Beacon|Round|Distant);
                    Shape(Pod+FVector(0,0,69),{111,111,61},Frond|Round|Distant);
                }
                Shape(Tip,{239,239,219},Frond|Round|Distant);
                Shape(Tip+FVector(0,0,182),{99,99,202},Lamp|Round|Distant);
            }
        }
    }

    TArray<Highline::FSpan> Spans;
    void Overlook(FVector Center,int Yaw,int Lot,bool Extended)
    {
        const Highline::FSpan Span{Center,((Yaw/90)&1)!=0,Extended?1000.:0.};
        Spans.Add(Span);
        Frame(FVector::ZeroVector,0);
        Highline::Build(Span,[&](FVector P,FVector Size,FRotator R,Highline::EPart PartKind)
        {
            switch (PartKind)
            {
            case Highline::EPart::WalkSurface:
                // Do not register as cover or as a roof. The surface is solid in
                // UE and the nav query reads its height directly from Span.
                Batches.FindOrAdd(Deck|Solid|HighDeck).Emplace(R.Quaternion(),P,Size/100.);
                break;
            case Highline::EPart::Guard: Shape(P,Size,Steel|Solid,R); break;
            case Highline::EPart::Beam: Shape(P,Size,Carbon,R); break;
            case Highline::EPart::LaneStripe: Shape(P,Size,Stripe|Distant,R); break;
            case Highline::EPart::Lamp: Shape(P,Size,Beacon|Distant,R); break;
            case Highline::EPart::Chevron: Shape(P,Size,Enamel|Distant,R); break;
            }
        });
        if(District<FluxDriftDistrictCount)Crown(Span,Lot);
    }
