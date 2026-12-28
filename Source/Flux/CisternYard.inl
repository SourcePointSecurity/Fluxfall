    FCistern Cistern;

    // The 20.48 m approach rises 512 cm. A thick rotated box meets
    // both lips precisely. Its solid heel extends under the upper slab.
    void PumpStair(FVector Low,FVector Up)
    {
        const double Yaw=Up.X>.5?0.:Up.X<-.5?180.:Up.Y>0?90.:-90.;
        const FVector High=Low+Up*2048.+FVector(0,0,512);
        Cistern.Ramps.Add({Low,High,448.f});
        Highline::FSpan Grade;
        Grade.Center=Low;Grade.Axis=Up;Grade.Layer=2;Grade.Width=448;
        Spans.Add(Grade);
        Frame(Low,Yaw);
        const double Run=2048.,Rise=512.,Length=FMath::Sqrt(Run*Run+Rise*Rise);
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Rise,Run));
        const double Depth=556.,Sin=Rise/Length,Cos=Run/Length;
        const FVector Mid(Run*.5+Depth*Sin*.5,0,Rise*.5-Depth*Cos*.5);
        Shape(Mid,{Length,904,Depth},(Cistern.Region()?Panel:Deck)|Solid|HighDeck,FRotator(Pitch,0,0));
        for(int S:{-1,1})
        {
            Shape({1024,S*394.,257},{Length,14,2},Stripe,FRotator(Pitch,0,0));
            for(int I=0;I<16;++I)
            {
                const double X=I*128.+64.,H=X*.25+102.;
                Shape({X,S*478.,H*.5},{128,60,H},Deck|Solid);
                Shape({X,S*478.,H+3.},{129,62,8},Hull);
                Shape({X,S*447.,H-28.},{86,4,14},I%4?Stripe:Beacon);
            }
            Shape({1024,S*478.,382},{Length,34,19},Enamel,FRotator(Pitch,0,0));
            for(int K=0;K<5;++K)
            {
                const double X=178.+K*403.;
                Shape({X,S*71.,X*.25+1.8},{166,24,2},Lamp,FRotator(7.59,-S*57.78,-S*11.84));
            }
        }
    }

    void PumpRail(FVector Center,double Yaw)
    {
        Frame(Center,Yaw);
        Shape({0,0,15},{50,1024,30},Deck|Solid);
        Shape({0,0,93},{32,1024,14},Hull|Solid);
        Shape({0,0,101},{28,1024,4},Stripe);
        Cistern.Posts.Emplace(Facing,Center,FVector(1.));
        for(int I=0;I<4;++I)
            Cistern.Grilles.Emplace(Facing,Center+Facing.RotateVector({0,I*256.-384.,7}),FVector(1.));
        for(int S:{-1,1})
            Shape({0,478.*S,46},{38,62,92},Steel|Solid);
    }

    void PumpBay(FVector P,double Yaw,int Key,bool Canopy,bool Wide)
    {
        const bool Sun=Cistern.Region()!=0;
        const FVector H=P+FVector(0,0,512);
        Frame(P,Yaw);
        Cistern.Pads.Add({H,{512,512,32}});
        Highline::FSpan Pad;
        Pad.Center=H;Pad.Layer=1;Spans.Add(Pad);
        Shape({0,0,480},{1024,1024,64},(Sun?Panel:Steel)|HighDeck|Solid);
        Roofs.Cover(P+FVector(0,0,480),{512,512,32});
        // Restraint in the central firing corridor. Inlaid square edges,
        // anchor lamps and alternating fieldstones show the two directions.
        for(int S:{-1,1})
        {
            Shape({441.*S,0,513},{19,871,1},Sun?Hull:Carbon);
            Shape({0,441.*S,513},{900,21,1},Sun?Hull:Carbon);
            Shape({420.*S,0,513.2},{6,789,1},Stripe);
            Shape({0,420.*S,513.2},{800,6,1},Stripe);
            Shape({228.*S,0,513.1},{7,808,1},Steel|Detail);
            Shape({0,481.*S,459},{1022,60,80},Deck);
            Shape({0,S*331.,442},{800,22,17},Sun?Lamp:Beacon);
        }
        Shape({0,0,513},{207,207,1.4},Deck,FRotator(0,45,0));
        Shape({0,0,514},{76,76,1},Stripe,FRotator(0,45,0));
        if(!Wide)
        {
            Cistern.Ribs.Emplace(Facing,P,FVector(1.));
            for(int S:{-1,1})
            {
                Shape({0,481.*S,224},{86,62,448},Hull|Solid|TicketProxy);
                Shape({0,481.*S,224},{46,38,448},Hull);
                Shape({0,481.*S,38},{136,99,76},Deck|Solid);
                Shape({0,481.*S,79},{140,113,9},Stripe);
                if(!Sun)for(int J=0;J<4;J+=2)Shape({0,481.*S,99.+J*77},{102,85,19},Steel);
            }
        }
        if(Cistern.Garden()){
            if(Canopy&&(Cistern.Cultivar()==0||Cistern.Cultivar()==3))
            {
                Cistern.Trusses.Emplace(Facing,H,FVector(1.));
                for(int S:{-1,1})for(int T:{-1,1})
                    Shape({S*385.,T*385.,741},{79,79,458},Hull|Solid|TicketProxy);
            }
            if(!Canopy||Cistern.Cultivar()==0||Cistern.Cultivar()==3)return;
        }
        if(!Canopy)return;
        // An inhabited upper workshop at a broad span, with open faces
        // above the street. Leave at least 405 cm clear below the truss.
        Shape({0,0,1017},{1024,1024,56},(Sun?Panel:Deck)|Solid);
        for(int S:{-1,1})
        {
            for(int T:{-1,1})
            {
                Shape({S*386.,T*386.,751},{77,77,478},Hull|Solid);
                Shape({S*386.,T*386.,899},{101,101,37},Stripe);
                Shape({S*386.,T*386.,969},{138,138,53},Deck);
            }
            Shape({0,386.*S,960},{961,83,89},Hull);
            Shape({0,343.*S,941},{676,11,18},Lamp);
            if(Sun)
            {
                Shape({0,S*236.,1109},{1016,542,41},Enamel,FRotator(0,0,S*25.));
                for(int J=-2;J<=2;++J)Shape({J*190.,S*242.,1136},{30,557,44},Stripe,FRotator(0,0,S*25.));
            }
            else
            {
                Shape({0,S*235.,1104},{918,298,151},Steel|Round,FRotator(90,0,0));
                Shape({0,S*235.,1174},{863,79,24},Stripe);
            }
        }
        Shape({0,0,1187},{1023,58,42},Key%2?Deck:Stripe);
    }

    // Twin control rooms with a long sightline, two transept exits,
    // a sunken panel of sluices and a working floodgate on the outer face.
    void PumpHouse(FVector C,double Yaw,int K)
    {
        const bool Sun=Cistern.Region()!=0;
        Frame(C,Yaw);
        Rects.Add({C,Facing.RotateVector({1712,792,0}).GetAbs(),2});
        if(Owner&&Cistern.Garden())for(int S:{-1,1})
            Accent({S*880.,0,370},Sun?FLinearColor(.52f,.85f,1.f):FLinearColor(1.f,.61f,.20f));
        MapKind=1;
        Shape({0,0,698},{3424,1584,52},(Sun?Panel:Hull)|Solid);
        Shape({0,0,731},{3480,1634,16},Stripe);
        Shape({0,0,1.7},{3387,1550,.6},Sun?Deck:Panel);
        for(int S:{-1,1})
        {
            const double Out=Yaw+(S<0?180.:0.);
            Cistern.Doors.Emplace(FRotator(0,Out,0).Quaternion(),C+Facing.RotateVector({S*1712.,0,0}),FVector(1.,1.033,1.020));
            Shape({S*1676.,0,498},{72,1440,348},Deck|Solid);
            Shape({S*1676.,0,452},{91,1434,32},Stripe);
            for(int T:{-1,1})
            {
                Shape({S*1676.,T*487.,162},{72,466,324},Hull|Solid);
                Shape({S*973.,T*756.,336},{1478,72,672},(Sun?Panel:Hull)|Solid);
                Shape({S*973.,T*716.,154},{1444,16,44},Stripe);
                Shape({S*968.,T*713.,405},{1430,29,30},Steel);
                Shape({S*965.,T*708.,421},{1366,28,4},Lamp);
                for(int J=0;J<3;++J)
                {
                    const double X=S*(409.+516.*J);
                    Shape({X,T*711.,540},{280,35,175},Deck);
                    Shape({X,T*685.,550},{179,14,87},Sun?Lamp:Beacon);
                }
            }
            Shape({0,S*756.,528},{468,72,288},Deck|Solid);
            Shape({0,S*756.,369},{463,81,25},Lamp);
            Shape({0,S*137.,2.4},{3445,16,1},Stripe);
            Shape({S*889.,S*495.,57},{1018,251,114},Deck|Solid);
            Shape({S*889.,S*495.,117},{1032,266,9},Stripe);
            Cistern.Stories.Emplace(FRotator(0,Yaw+S*90.,0).Quaternion(),
                C+Facing.RotateVector({S*888.,-S*705.,33}),FVector(1.));
            for(int J=-2;J<=2;++J)
            {
                const FVector P(S*893.+J*179.,S*509.,138);
                Shape(P,{131,174,39},Steel);
                Shape(P+FVector(0,0,29),{106,106,20},Panel|Round);
                Shape(P+FVector(0,0,41),{72,72,6},J?Hull:Lamp,FRotator(0,45,0));
            }
            Shape({S*910.,0,636},{102,1572,69},Deck);
            Shape({S*910.,0,593},{22,1241,20},Lamp);
            const auto Q=FRotator(0,Yaw-S*90.,0).Quaternion();
            Cistern.Facades.Emplace(Q,C+Facing.RotateVector({S*920.,-S*792.,0}),FVector(1.));
            if(!Cistern.Garden())Cistern.Fountains.Add(C+Facing.RotateVector({S*901.,S*835.,0}));
            if(!Cistern.Garden())Cistern.FlowYaw.Add(float(Yaw+S*90.));
            if(Cistern.Garden())Cistern.Grafts.Emplace(FRotator(0,Yaw+S*90.,0).Quaternion(),C+Facing.RotateVector({S*901.,S*793.,0}),FVector(1.));
            else Shape({S*901.,S*811.,278},{345,46,556},Steel);
            if(!Cistern.Garden())for(int J:{-1,1})
                Shape({S*901.+J*202.,S*812.,300},{66,97,600},Hull);
        }
        MapKind=0;
        for(int J=-2;J<=2;++J)
        {
            const double Rise=Sun?231.:327.+103.*((K+J+3)%3);
            Shape({J*574.,0,723+Rise*.5},{392,610,Rise},Sun?Enamel|Round:Steel);
            Shape({J*574.,0,723+Rise},{431,663,52},Deck);
            Shape({J*574.,0,768+Rise},{341,508,34},Stripe);
            if(!Sun)Shape({J*574.,0,822+Rise},{295,358,73},Carbon|Round);
        }
    }

    // Alternating open arches and chest-high screens cut long firing lines.
    // All openings remain traversable at floor height or have a solid sill.
    void PumpArch(FVector P,double Yaw,int Kind)
    {
        Frame(P,Yaw);
        const bool Sun=Cistern.Region()!=0;
        Shape({0,0,407},{99,1020,82},Hull|Solid);
        Shape({-52,0,401},{9,966,24},Stripe);
        Shape({53,0,416},{9,969,17},Stripe);
        Shape({0,0,357},{58,454,20},Sun?Lamp:Beacon);
        for(int S:{-1,1})
        {
            Shape({0,S*378.,192},{74,252,384},(Sun?Panel:Steel)|Solid);
            Shape({0,S*315.,33},{98,190,66},Deck|Solid);
            Shape({0,S*314.,68},{108,201,13},Stripe);
            Shape({0,S*281.,208},{92,42,210},Hull);
            Shape({0,S*228.,333},{82,128,36},Deck,FRotator(0,0,S*37.));
            Shape({0,S*313.,304},{109,131,47},Stripe);
            Shape({0,S*323.,185},{90,34,157},Lamp);
        }
        if(Kind==0)return;
        // A gun slit, not a door. Two continuous side rails and a drink
        // shelf distinguish this from the next full-height threshold.
        Shape({0,0,62},{80,528,124},Deck|Solid);
        Shape({0,0,125},{107,535,13},Stripe);
        Shape({0,0,315},{80,528,101},Hull|Solid);
        for(int I=-2;I<=2;++I)
            Shape({0,I*94.,66},{90,54,79},Sun?Panel:Carbon);
    }

    // The industrial nave and the outdoor hour-house share one playable
    // footprint. Break the silhouette high above traversal and projectile
    // sightlines without adding extra geometry to the path grid.
    void PumpSky(bool Sun)
    {
        for(int S:{-1,1})
        {
            Frame(FVector::ZeroVector,S<0?180.:0.);
            for(int J=-3;J<=3;++J)
            {
                const double Y=J*3120.;
                if(Sun)
                {
                    Shape({11210,Y,1240},{489,471,2480},Panel|Distant);
                    Shape({11210,Y,2460},{615,561,159},Deck|Distant);
                    Shape({11210,Y,2600},{493,465,185},Enamel|Distant);
                    for(double H:{1740.,2180.})
                        Shape({11210,Y,H},{599,588,83},Stripe|Distant);
                    if(J<3)
                    {
                        Shape({11210,Y+1560.,2440},{406,3121,150},Panel|Distant);
                        Shape({11210,Y+1560.,2553},{452,3123,67},Stripe|Distant);
                        for(int N:{-1,1})Shape({11210,Y+1560.+N*1071.,2070},{388,1026,252},
                            Panel|Distant,FRotator(0,0,N*41.));
                    }
                }
                else
                {
                    Shape({11190,Y,1510},{558,443,3020},Steel|Distant);
                    Shape({10900,Y,1900},{63,145,945},Beacon|Distant);
                    for(int I=0;I<4;++I)
                    {
                        const double X=9770.-I*2786.;
                        const double Z=2870.+I*(824.-101.*I);
                        const double Tilt=FMath::RadiansToDegrees(FMath::Atan2(723.-202.*I,2786.));
                        Shape({X,Y,Z},{2925,372,147},Hull|Distant,FRotator(-Tilt,0,0));
                        Shape({X,Y,Z-85.},{2219,153,26},Stripe|Distant,FRotator(-Tilt,0,0));
                        if(J<3)
                        {
                            Shape({X,Y+1560.,Z+102.},{2924,2848,82},Carbon|Distant,FRotator(-Tilt,0,0));
                            Shape({X,Y+1560.,Z-39.},{80,3200,78},Hull|Distant);
                            if(I%2==0)Shape({X,Y+1560.,Z-89.},{38,1520,32},Lamp|Distant);
                        }
                    }
                }
            }
        }
    }

    void CisternLayout()
    {
        Cistern.Id=District-Waterway::First;
        const bool Sun=Cistern.Region()!=0;
        const double North=Random.RandRange(0,1)?1.:-1.,Mirror=Random.RandRange(0,1)?1.:-1.;
        const auto At=[&](int U,int V){return FVector(U*1024.*Mirror,(4608.+V*1024.)*North,0);};
        static constexpr const char* SpansByPlan[Waterway::Total][5]={
            {".....+.....",".....+.....",".++##C##...","...#####...","...###V#++."}, // Buoy Court
            {"........+..","++####..+..","..#..C..#..",".....##V#++","..........."}, // Chain Locks
            {".....+.....","++##.+.##..","..V##C###++","++##...##..","..........."}, // Tidal Hospice
            {"...++#.....",".....###...","++###C###++","...###.....",".....V++..."}, // Ferrymen's Cross
            {".++#V###...",".......#...","...##C##++.","...#.......","...#####++."}, // Deep Arcade
            {"...........","....###....","++###C###++","....###....","....V##++.."}, // Sundial Gate
            {"++##.......","...###.....",".....C.....","...++###...",".......V#++"}, // Falling Hours
            {"..##V####++","..#.....#..","++###C###++","..#.....#..","..#######.."}, // Summer Cistern
            {"++#V#......","....#......","....#C###++","....+.#.#..","....+.###++"}, // Meridian Steps
            {".....+.....","...#.+.#...","++###C###++","..##...##..","..#####V#.."}, // Fountain Theater
        };
        const auto Tile=[&](int U,int V)
        {
            return U< -5||U>5||V< -2||V>2?'.':Cistern.Garden()?ArborTile(U,V):SpansByPlan[Cistern.Id][V+2][U+5];
        };
        const auto FloorTile=[&](int U,int V)
        {
            const char Ch=Tile(U,V);
            return Ch=='#'||Ch=='C'||Ch=='V';
        };
        Cistern.Sites.Add({-1840,North*1216.,0});
        Cistern.Yaw.Add(float(North<0?35.:-35.));
        Cistern.Sites.Add(At(0,0));
        Cistern.Yaw.Add(Mirror>0?0.f:180.f);
        // Lay all deck cells before stairs so shared boundaries have one
        // deterministic owner. Every occupied tile has a second floor.
        for(int V=-2;V<=2;++V)for(int U=-5;U<=5;++U)
        {
            if(!FloorTile(U,V))continue;
            const FVector P=At(U,V);
            const int Key=(V+3)*11+U+5+Cistern.Id;
            const bool Corner=FloorTile(U-1,V)&&FloorTile(U+1,V);
            const bool Cross=FloorTile(U,V-1)&&FloorTile(U,V+1);
            const bool Roof=Tile(U,V)=='V'||(Key%4==1&&Tile(U,V)!='C');
            const auto Stair=[&](int X,int Y){return Tile(U+X,V+Y)=='+'&&Tile(U+2*X,V+2*Y)=='+';};
            const bool RiseX=Stair(1,0)||Stair(-1,0),RiseY=Stair(0,1)||Stair(0,-1);
            PumpBay(P,RiseY?90.:RiseX||Corner||!Cross?0.:90.,Key,Roof,(Corner&&Cross)||(RiseX&&RiseY));
            if(Tile(U,V)=='V')
            {
                Cistern.Sites.Add(P+FVector(0,0,512));
                Cistern.Yaw.Add(float(FloorTile(U-1,V)?(Mirror>0?180.:0.):FloorTile(U+1,V)?(Mirror>0?0.:180.):FloorTile(U,V-1)?-90.*North:90.*North));
            }
        }
        for(int V=-2;V<=2;++V)for(int U=-5;U<=5;++U)
        {
            if(!FloorTile(U,V))continue;
            const FVector P=At(U,V);
            for(int I=0;I<4;++I)
            {
                const int X=I==0?1:I==1?-1:0,Y=I==2?1:I==3?-1:0;
                if(FloorTile(U+X,V+Y))continue;
                const FVector N(Mirror*X,North*Y,0);
                const bool Ramp=Tile(U+X,V+Y)=='+'&&Tile(U+X*2,V+Y*2)=='+';
                if(Ramp)PumpStair(P+N*2560.,N*(-1.));
                else
                {
                    const double Yaw=X==0?(N.Y>0?90.:-90.):N.X>0?0.:180.;
                    PumpRail(P+N*490.+FVector(0,0,512),Yaw);
                    if(Cistern.Garden()&&Tile(U+X,V+Y)=='.'&&(U+2*V+I+12)%3==0)
                        Cistern.Garlands.Emplace(Facing,P+N*493.+FVector(0,0,512),FVector(1.));
                    // Leave a bay completely open at each corner or ramp.
                    const bool Arc=FloorTile(U+Y,V+X)&&FloorTile(U-Y,V-X);
                    if(Arc&&Tile(U+X,V+Y)=='.'&&Tile(U+X+Y,V+Y+X)=='.'&&Tile(U+X-Y,V+Y-X)=='.')
                        PumpArch(P+N*458.,Yaw,(U+V+9+Cistern.Id+I*2)%3==0?1:0);
                }
            }
        }
        if(Cistern.Garden()){GardenCourts(North,Mirror);return;}
        PumpSky(Sun);
        // Mark the east relay first. Other stops sit at four isolated
        // cardinal courtyards, outside the two-floor navigation footprint.
        Sites.Add({2050,-165,0});
        for(int S:{-1,1})for(int T:{-1,1})Rally({S*7400.,T*7700.,0},0);
        Cistern.Hero={Mirror*4000.,-North*2000.,0};
        Frame(Cistern.Hero,0);
        Shape({0,0,21},{616,616,42},Deck|Round|Solid);
        Shape({0,0,228},{490,490,456},Carbon|Solid|Round|TicketProxy);
        Shape({0,0,44},{605,605,7},Stripe|Round);
        for(int S:{-1,1})
        {
            Frame({S*4000.,0,0},Random.RandRange(0,3)*90.);
            Cover(Random.RandRange(0,3));
            for(int J=1;J<=3;++J)
            {
                const int I=2*J+S;
                const FVector C(S*7870.,J*2000.*North,0);
                if(J==2||Random.RandRange(0,1))
                    SideRoom(C,90.*Random.RandRange(0,3),I);
                else Street(C,90.,true);
            }
            SideRoom({S*6150.,0,0},90.*Random.RandRange(0,3),S+1);
            SideRoom({S*8250.,0,0},90.*Random.RandRange(0,3),S+3);
            SideRoom({S*4000.,North*8300.,0},90.*Random.RandRange(0,3),S+7);
            PumpHouse({S*3010.,-North*6000.,0},Sun?180.:0.,Cistern.Id);
            Hall({S*3030.,-North*4000.,0},0,Cistern.Id+S+2);
        }
        Vault({0,-North*4096.,0},90);
        for(int J=1;J<=4;++J)for(int I=-4;I<=4;++I)
        {
            if(J==1&&I*Mirror==2)continue;
            if(J==2&&FMath::Abs(I)<=2)continue;
            if(J==3&&I!=0&&FMath::Abs(I)<=2)continue;
            if(J==4&&FMath::Abs(I)>=3)continue;
            const int K=I+J*9+4;
            const FVector C(I*2000.,-North*J*2000.,0);
            const double Heading=90.*Random.RandRange(0,3);
            if((K+Cistern.Id)%5==0)SideRoom(C,Heading,K);
            else if((K+Cistern.Id)%5==1)Street(C,Heading,true);
            else if(K%4==0)Battery(C,Heading);
            else{Frame(C,Heading);Cover(Random.RandRange(0,3));}
        }
    }
