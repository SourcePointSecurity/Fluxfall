    // Every solid is inserted through the same Shape and high-deck adapters
    // used by the field navigation mesh. Blender batches provide silhouettes
    // around these hulls without adding invisible collision or blocking rays.
    void CoastRise(FVector Center,bool Vertical)
    {
        const int R=Isles.Kind();
        const Highline::FSpan Span{Center,Vertical,0.};
        Spans.Add(Span);
        Frame(FVector::ZeroVector,0.);
        Highline::Build(Span,[&](FVector P,FVector Size,FRotator Rot,Highline::EPart Part)
        {
            switch(Part)
            {
            case Highline::EPart::WalkSurface:
                Batches.FindOrAdd(Deck|Solid|HighDeck).Emplace(Rot.Quaternion(),P,Size/100.);
                break;
            case Highline::EPart::Guard: Shape(P,Size,(R==Wildcoast::Hills?Bark:Steel)|Solid,Rot);break;
            case Highline::EPart::Beam: Shape(P,Size,Carbon,Rot);break;
            case Highline::EPart::LaneStripe: Shape(P,Size,Stripe|Distant,Rot);break;
            case Highline::EPart::Lamp: Shape(P,Size,Beacon|Distant,Rot);break;
            case Highline::EPart::Chevron: Shape(P,Size,Enamel|Distant,Rot);break;
            }
        });
        Frame(Center,Vertical?90.:0.);
        for(int K:{-1,1})
        {
            // The supports sit on the tall firing shoulder. The opposing
            // half remains low, so the two sides have different sight lines.
            const double Y=K*560.,X=K*378.;
            if(R==Wildcoast::Cinder||R==Wildcoast::Water)
            {
                Shape({X,Y,706},{87,81,282},Steel);
                Shape({X,Y,811},{94,85,35},Lamp);
                Shape({X,Y,877},{119,118,77},Panel);
                for(int J=-1;J<=1;++J)
                    Shape({X+29.*J,Y,884},{13,121,29},Beacon);
            }
            else if(R==Wildcoast::Stadium)
            {
                Shape({X,Y,914},{64,71,704},Steel);
                Shape({X,Y,1196},{429,109,187},Panel);
                for(int J=-2;J<=2;++J)for(int A:{-1,1})
                    Shape({X+76.*J,Y,1195.+38.*A},{57,120,55},Lumen);
            }
            else
            {
                Shape({X,Y,728},{47,49,324},Bark);
                Shape({X,Y,859},{58,57,27},Enamel);
                for(int J=0;J<5;++J)
                    Shape({X-K*(54.+J*54.),Y+J*3.,797.+(J%2)*7.},{56,18,113.-J*12.},J==1?Enamel:Stripe);
            }
        }
    }

    void CoastLandmark(FVector Site,int Heading,bool Large)
    {
        const int R=Isles.Kind();
        const double Scale=Large?1.:.71;
        Frame(Site,Heading);
        const double D=Scale*442.,Height=Scale*(R==Wildcoast::Stadium?367.:325.);
        Shape({0,0,Height*.5},{D,D,Height},Steel|Solid);
        Shape({0,0,Height*.72},{D+11,D+11,19},Stripe);
        if(Large)Isles.Peaks.Add(Wildcoast::FMount{Site,double(Heading),Scale});
        else Isles.Stands.Add(Wildcoast::FMount{Site,double(Heading),Scale});
        // Different engagement distances around each silhouette. All stay
        // within their owning parcel and leave its edges traversable.
        for(int S:{-1,1})
        {
            const double U=Large?534.:422.;
            const double X=S*U,Y=R==Wildcoast::Stadium?0.:S*U;
            const double H=Large?(S==1?99.:155.):86.;
            const double Depth=R==Wildcoast::Water?374.:245.;
            Shape({X,Y,H*.5},{336,Depth,H},Hull|Solid);
            Shape({X,Y,H},{342,Depth+6.,15},R==Wildcoast::Hills?Leaf:Panel);
            Shape({X,Y,H-18.},{341,Depth+4.,10},Stripe);
        }
    }

    void CoastShelf(FVector Site,int Heading,int Number)
    {
        const int R=Isles.Kind();
        Frame(Site,Heading);
        // Shelves have one long blocking face and a short detached rest.
        // Their protected and open ends alternate between neighbouring lots.
        const int Side=(Number&1)?1:-1;
        if(R==Wildcoast::Stadium)
        {
            for(int I=0;I<4;++I)
            {
                const double Y=I*169.-254.,H=112.+I*106.;
                Shape({0,Y,H*.5},{1230,166,H},Panel|Solid);
                for(int J=-4;J<=4;++J)
                {
                    const int C=(J+I)%4?Hull:Stripe;
                    Shape({J*134.,Y,H+22.},{116,125,37},C);
                    Shape({J*134.,Y+49.,H+64.},{116,27,76},C);
                }
            }
            Shape({0,-352,65},{1307,39,116},Steel);
            Shape({0,-373,87},{1280,8,12},Beacon);
            return;
        }
        if(R==Wildcoast::Water||R==Wildcoast::Island)
        {
            for(int X:{-1,1})for(int Y:{-1,1})
            {
                const FVector Post(502.*X,528.*Y,0.);
                Shape(Post+FVector(0,0,256),{102,99,512},Bark|Solid);
                Shape(Post+FVector(0,0,212),{119,119,32},Enamel);
                Shape(Post+FVector(0,0,472),{126,122,32},Beacon);
            }
            for(int I=-3;I<=3;++I)
                Shape({I*166.,0,500.+47.*(3-FMath::Abs(I))},{187,1254,39},I%2?Hull:Stripe);
            Shape({0,0,536},{1424,1190,59},Bark|Solid);
            Shape({0,Side*527.,58},{817,146,116},Steel|Solid);
            Shape({0,Side*527.,117},{824,150,12},Enamel);
            return;
        }
        for(int I=-2;I<=2;++I)
        {
            const double X=I*202.,Height=168.+(3-FMath::Abs(I))*64.+((I+Number)%3)*31.;
            const double Y=Side*(216.+(I%2)*67.);
            const int Tone=R==Wildcoast::Cinder?Carbon:R==Wildcoast::Hills?Bark:Hull;
            Shape({X,Y,Height*.5},{201,315,Height},Tone|Solid);
            Shape({X,Y,Height},{209,329,27},R==Wildcoast::Hills?Leaf:Panel);
            Shape({X,Y,Height-45.},{206,319,15},R==Wildcoast::Cinder?Lamp:Stripe);
        }
        Shape({-Side*392.,-Side*474.,58},{469,232,116},Hull|Solid);
        Shape({-Side*392.,-Side*474.,112},{478,243,18},Panel);
    }

    void CoastFord(FVector Site,int Heading,int Number)
    {
        const int R=Isles.Kind();
        Frame(Site,Heading);
        Isles.Fords.Add(Wildcoast::FMount{Site,double(Heading),1.});
        if(R==Wildcoast::Cinder||R==Wildcoast::Water||R==Wildcoast::Island)
        {
            Isles.Streams.Add(Wildcoast::FMount{Site,double(Heading),1.});
            const int Bank=R==Wildcoast::Cinder?Panel:R==Wildcoast::Island?Bark:Steel;
            for(int S:{-1,1})
            {
                Shape({0,S*462.,1.37},{1994,59,.55},Bank|Distant);
                for(int I=-4;I<=4;++I)
                    Shape({I*223.,S*496.,1.53},{195,12,.52},I%3?Bank:Enamel);
            }
            if(Number%2==0)
                for(int I=-2;I<=2;++I)
                    Shape({I*94.,0,4.6},{83,1075,2.6},Bank|Distant);
            if(R==Wildcoast::Cinder)
                for(int I=-5;I<=5;++I)
                    Shape({I*173.,0,4.37},{83,889,1.65},Steel|Distant);
            return;
        }
        if(R==Wildcoast::Stadium)
        {
            for(int S:{-1,1})
                Shape({0,S*774.,1.28},{1994,29,.41},Enamel|Distant);
            for(int I=-4;I<=4;++I)
                Shape({I*224.,0,1.61},{17,I%3?133.:516.,.38},Enamel|Distant);
            return;
        }
        for(int J=-4;J<=4;++J)
        {
            const double Y=196.*J;
            Shape({0,Y,1.26},{1730.,J%2?16.:38.,.49},R==Wildcoast::Desert?Panel:Leaf,FRotator(0,J%2?5.:-7.,0));
            for(int Sign:{-1,1})
                Shape({Sign*(506.+43.*(J%2)),Y,1.68},{184,27,.4},Stripe|Distant,FRotator(0,Sign*24.,0));
        }
    }


    void CoastWells(FVector Site,int Heading)
    {
        Isles.Wells[Isles.Built++]=Site;
        Frame(Site,Heading);
        for(int I=0;I<24;++I){
            const FRotator Rot(0,15.*I,0);
            Shape(Rot.RotateVector({380,0,1.6}),{96,87,.6},I%2?Panel:Steel,Rot);
            if(I%6==0)Shape(Rot.RotateVector({442,0,1.95}),{116,48,.48},Enamel,Rot);
        }
        for(int X:{-1,1})for(int Y:{-1,1}){
            const double H=(X*Y)>0?238.:91.;
            Shape({X*622.,Y*622.,H*.5},{231,246,H},Hull|Solid);
            Shape({X*622.,Y*622.,H-17.},{243,257,26},Panel);
            Shape({X*622.,Y*622.,H-53.},{239,255,16},Beacon);
        }
    }

    void CoastHorizon()
    {
        const int R=Isles.Kind();
        for(int Side=0;Side<4;++Side)
        {
            const double Heading=90.*Side;
            const FRotator Turn(0,Heading,0);
            Frame(FVector::ZeroVector,Heading);
            // Keep the tall collision barrier. A low parapet with luminous
            // rails leaves the shoreline visible from standing eye height.
            Shape({10640.,0,33},{270,21200,66},Steel|Distant);
            Shape({10540.,0,104},{53,21100,12},Panel|Distant);
            Shape({10514.,0,95},{12,21100,8},Beacon|Distant);
            for(int J=-12;J<=12;++J)
            {
                const double Y=J*872.;
                Shape({10590,Y,86},{141,68,172},Hull|Distant);
                Shape({10590,Y,173},{147,75,18},Stripe|Distant);
                Shape({10521,Y,116},{16,31,70},Lumen|Distant);
            }
            if(R==Wildcoast::Stadium)
            {
                // A banked, fully wrapping spectator bowl and floodlights.
                for(int I=0;I<14;++I)
                {
                    const double X=10800.+I*196.,Z=181.+I*138.,Width=X*2.;
                    Shape({X,0,Z*.5},{202,Width,Z},I%4?Panel|Distant:Stripe|Distant);
                    for(int Row=-6;Row<=6;++Row)
                    {
                        const double Y=Row*Width/13.;
                        Shape({X,Y,Z+21.},{198,Width/14.,62},(I+Row)%5?Hull|Distant:Enamel|Distant);
                    }
                }
                for(int Post:{-1,1})
                {
                    const double Y=Post*8360.;
                    Shape({11250,Y,1621},{203,195,3242},Steel|Distant);
                    Shape({11250,Y,3315},{259,2035,824},Panel|Distant);
                    for(int J=-4;J<=4;++J)for(int K=-1;K<=1;++K)
                        Shape({11090,Y+J*211.,3320.+K*225.},{84,169,163},Lumen|Distant);
                }
                Shape({12600,0,2290},{218,25200,291},Steel|Distant);
                Shape({12481,0,2270},{46,25190,94},Beacon|Distant);
            }
            else
            {
                for(int J=-3;J<=3;++J)
                {
                    const double Span=2740.+((J+Side+4)%4)*368.;
                    const double Size=R==Wildcoast::Island?3.2:4.2+((J+4)%3)*1.26;
                    // Conservative local XY radii validated against the
                    // exported triangles in Art/WildcoastCheck.py.
                    constexpr double Rim[]={906.,701.,756.,1067.,0.,768.};
                    const double Offset=10820.+Rim[R]*Size+Span*.13;
                    const FVector At=Turn.RotateVector({Offset,J*3890.,-40.});
                    Isles.Shores.Add(Wildcoast::FMount{At,Heading+J*21.,Size});
                }
            }
        }
    }

    void CoastLayout(const char* const* Chart=nullptr)
    {
        const int Id=Isles.Id;
        const auto* Tiles=Chart?Chart:Wildcoast::Lots[Id];
        const double Flip=Random.RandRange(0,1)?-1.:1.;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Code=Tiles[Row][Col];
            if(Code=='S'||Code=='w'||Code=='a'||Code=='u')continue;
            const int Lot=9*Row+Col;
            const FVector At((Col-4)*Parcel,(Row-4)*Parcel*Flip,0);
            const int Heading=90*Random.RandRange(0,3);
            if(Code=='>'){
                Street(At,0,false);
                // An unobstructed first shot and a visible pair of local
                // silhouettes on the launch apron, outside the sight line.
                for(int K:{-1,1}){
                    const FVector Post=At+FVector(-390.,K*716.,0.);
                    Frame(Post,0);
                    Shape({0,0,73},{188,179,146},Steel|Solid);
                    Isles.Stands.Add(Wildcoast::FMount{Post,K*90.,.41});
                }
                continue;
            }
            if(Code=='@'){Rally(At,Heading);continue;}
            if(Code=='W'){Hall(At+FVector(1000,0,0),0,Lot);continue;}
            if(Code=='A'){CoastRise(At+FVector(1000,0,0),false);continue;}
            if(Code=='U'){CoastRise(At+FVector(0,1000.*Flip,0),true);continue;}
            if(Code=='!'){CoastWells(At,Heading);continue;}
            if(Code=='-'){
                const bool Cross=(Col>0&&Tiles[Row][Col-1]=='-')||
                                 (Col<8&&Tiles[Row][Col+1]=='-');
                CoastFord(At,Cross?0:90,Lot);continue;
            }
            if(Code=='L'){CoastShelf(At,Heading,Lot);continue;}
            if(Code=='P'||Code=='s'){CoastLandmark(At,Heading,Code=='P');continue;}
            if(Code=='V'){Vault(At,Heading);continue;}
            if(Code=='T'){Transit(At,Heading);continue;}
            if(Code=='B'){
                if((Lot+Id)%3==0)SideRoom(At,Heading,Lot);
                else Building(At,Heading,Lot);
                continue;
            }
            Frame(At,Heading);Cover(Lot%4);
        }
        CoastHorizon();
        ObjectiveSites();
    }

