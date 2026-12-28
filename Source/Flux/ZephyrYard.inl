    // Each sky street has a loop around an open slot. The two overlapping
    // logical squares preserve the established 64 cm layered path grid.
    // Only the extra 224 cm is drawn and collided at each approach.
    void WindLip(FVector P,FVector Out,bool From)
    {
        const double Heading=Out.X>.5?0.:Out.X<-.5?180.:Out.Y>0?90.:-90.;
        const FVector H=P+FVector(0,0,512);
        Frame(H,Heading);
        const double Overhang=(1024-Zephyr::FSite::Gap)*.5;
        Highline::FSpan Over;
        Over.Center=H+Out*Overhang;Over.Layer=1;Spans.Add(Over);
        const FVector Center=H+Out*(512+Overhang*.5);
        const auto Half=Facing.RotateVector({Overhang*.5,512.,32.}).GetAbs();
        Cistern.Pads.Add({Center,Half});
        Roofs.Cover(Center-FVector(0,0,32),Half);
        Shape({512.+Overhang*.5,0,-32},{Overhang,1024,64},Deck|HighDeck|Solid);
        Shape({501+Overhang,0,-31},{24,1018,60},Stripe);
        Shape({513+Overhang,0,-18},{7,825,11},Lamp);
        Shape({491+Overhang,0,1},{36,874,3},Enamel);
        for(int S:{-1,1})
        {
            Shape({512.+Overhang*.5,S*490.,42},{Overhang,44,84},Hull|Solid);
            Shape({512.+Overhang*.5,S*490.,85},{Overhang,48,6},Stripe);
            Shape({512.+Overhang*.5,S*452.,56},{Overhang,16,20},Beacon);
            Shape({255,S*287.,3},{819,24,2},Enamel);
            for(int J=0;J<3;++J)
            {
                const double X=90.+J*190.;
                Shape({X,S*91.,3.3},{207,44,2},Hull,FRotator(0,(From?-36.:36.)*S,0));
                Shape({X,S*91.,4.6},{190,27,1},Beacon,FRotator(0,(From?-36.:36.)*S,0));
            }
        }
        if(From)Cistern.Air.Launch=H+Out*(512.+Overhang-160.);
        else Cistern.Air.Land=H+Out*(512.+Overhang-240.);
    }

    // Covered upper trading houses, open on the approach axes. Each eave
    // is built around the same four real posts, lintel and solid roof.
    void WindParlor(FVector P,double Heading)
    {
        const FVector At=P+FVector(0,0,512);
        Frame(At,Heading);
        Cistern.Trusses.Emplace(Facing,At,FVector(1.));
        Shape({0,0,466},{996,996,52},Steel|Solid);
        Roofs.Cover(At+FVector(0,0,466),{498,498,26});
        for(int S:{-1,1})for(int T:{-1,1})
        {
            Shape({399.*S,399.*T,220},{89,89,440},Hull|Solid);
            Shape({399.*S,399.*T,57},{127,127,114},Deck|Solid);
            Shape({399.*S,399.*T,119},{145,145,10},Stripe);
            Shape({399.*S,399.*T,393},{156,156,96},Panel|Solid);
        }
        for(int S:{-1,1})
        {
            Shape({0,441.*S,421},{887,47,53},Hull);
            Shape({0,414.*S,412},{557,19,18},Lamp);
            Shape({0,257.*S,2.8},{443,22,2.4},Inlay);
            Shape({438.*S,0,411},{52,901,63},Hull);
        }
        Shape({0,0,422},{214,214,31},Deck|Round);
        Shape({0,0,401},{140,140,13},Lamp|Round);
    }

    // Four directions on the ground, multiple approaches across the
    // bridges. High masts are anchored in the perimeter masonry. The
    // skyline pieces live beyond the player boundary and cast no shadows.
    void WindHorizon(int Region,int Id)
    {
        for(int I=0;I<4;++I)
        {
            const double Angle=90.*I;
            for(int J=-2;J<=2;++J)
            {
                const int Key=(Id+I*3+J+12)%5;
                const double Gap=3900.*J;
                const double Depth=12200.+454.*Key;
                Frame(FVector::ZeroVector,Angle);
                if(Region==0)
                {
                    const double Z=1780.+196.*Key;
                    Shape({11320,Gap,853},{580,632,1706},Hull|Distant);
                    Shape({11320,Gap,1614},{905,817,135},Panel|Distant);
                    Shape({11320,Gap,1840},{560,560,333},Enamel|Round|Distant);
                    if(J<2)
                    {
                        Shape({11320,Gap+1950.,1450},{661,3900,285},Panel|Distant);
                        Shape({11320,Gap+1950.,1579},{670,3900,86},Stripe|Distant);
                        Shape({10980,Gap+1950.,1509},{16,3900,20},Beacon|Distant);
                        for(int S:{-1,1})
                            Shape({11320,Gap+1950.+S*1180.,925},{555,1310,364},Hull|Distant,FRotator(0,0,-S*35.));
                    }
                    if(Key==1||Key==4)
                        Cistern.Skyline.Emplace(FRotator(0,Angle+(Key==1?23.:-9.),0).Quaternion(),
                            Facing.RotateVector({Depth+2200.,Gap,Z+251.*Key}),FVector(1.1+.25*Key));
                    else
                    {
                        const double Height=2336.+Key*371.;
                        Shape({11320,Gap,(Height+1721.)*.5},{392,492,Height-1721.},Panel|Round|Distant);
                        Shape({11320,Gap,Height},{846,868,276},Enamel|Round|Distant);
                        Shape({11320,Gap,Height+202.},{617,661,189},Stripe|Round|Distant);
                        Shape({11320,Gap,Height+344.},{482,498,299},Panel|Round|Distant);
                        for(int S:{-1,1})for(int T:{-1,1})
                            Shape({11320+S*204.,Gap+T*203.,Height-508.},{75,75,1150},Enamel|Distant);
                        Shape({11320,Gap,Height+467.},{396,396,141},Beacon|Round|Distant);
                    }
                    if(J<2)for(int S:{-1,1})
                    {
                        Shape({11320,Gap+1950+S*634.,1585},{140,83,262},Enamel|Distant);
                        Shape({11320,Gap+1950+S*634.,1754},{149,96,113},Beacon|Distant);
                    }
                }
                else if(Region==1)
                {
                    const double Height=1240.+412.*Key;
                    for(int K=0;K<4;++K)
                    {
                        const double Z=Height*.25;
                        Shape({Depth+K*101.,Gap, Z*(K+.5)},{3140.-217.*K,2810.-223.*K,Z+60},(K%2?Hull:Panel)|Distant,
                              FRotator(0,9.*Key,0));
                        Shape({Depth+K*101.,Gap, Z*(K+.91)},{3220.-209.*K,2890.-216.*K,86},Stripe|Distant,FRotator(0,9.*Key,0));
                    }
                    if(Key%2)Cistern.Skyline.Emplace(Facing,Facing.RotateVector({Depth,Gap,Height}),FVector(.94+.27*Key));
                    for(int S:{-1,1})
                    {
                        const double Edge=Gap+S*886.;
                        const double Peak=Height*(Key%2?.91:1.3)+187.*S;
                        Shape({Depth-691.,Edge,Peak*.5},{719,917,Peak},Hull|Distant,FRotator(0,13.*Key,0));
                        Shape({Depth-691.,Edge,Peak*.72},{734,966,Peak*.096},Stripe|Distant,FRotator(0,13.*Key,0));
                        Shape({Depth-691.,Edge,Peak},{692,902,154},Deck|Distant,FRotator(0,13.*Key,0));
                        Shape({Depth-691.,Edge,Peak+138.},{521,686,133},Hull|Distant,FRotator(0,13.*Key,0));
                    }
                    if(J<2)
                    {
                        Shape({11744,Gap+1950.,1324},{184,3900,51},Carbon|Distant);
                        for(int Flag=0;Flag<7;++Flag)
                        {
                            const double L=232.+(Flag*7+Key)%5*69.;
                            Shape({11751.,Gap+1467.+Flag*190.,1335-L*.5},{32,136,L},
                                (Flag%2?Enamel:Panel)|Distant,FRotator(8.,0,0));
                        }
                    }
                }
                else
                {
                    for(int S:{-1,1})
                    {
                        const double H=1024.+((Key+(S+1)*2)%5)*329.;
                        Shape({Depth,Gap+S*667.,H*.5},{1220,1220,H},Steel|Round|Distant);
                        Shape({Depth,Gap+S*667.,H-242.},{1408,1408,470},Hull|Round|Distant);
                        Shape({Depth,Gap+S*667.,H-96.},{1416,1416,78},Stripe|Round|Distant);
                    }
                    if(Key==0||Key==3)
                    {
                        for(int T=0;T<3;++T)
                        {
                            const double Z=2048.+263.*Key+617.*T;
                            Shape({Depth+T*238.,Gap+T*308.,Z*.5},{381,381,Z},Panel|Round|Distant);
                            Shape({Depth+T*238.,Gap+T*308.,Z-270.},{405,405,144},Stripe|Round|Distant);
                            Shape({Depth+T*238.,Gap+T*308.,Z},{440,440,196},Carbon|Round|Distant);
                        }
                        continue;
                    }
                    Shape({Depth,Gap,915.+44.*Key},{460,860,1830.+88.*Key},Hull|Distant);
                    Cistern.Skyline.Emplace(Facing,Facing.RotateVector({Depth,Gap,1820.+88.*Key}),FVector(1.33+.22*Key));
                }
            }
        }
    }

    void WindStalls(FVector At,double Heading,int K)
    {
        Frame(At,Heading);
        for(int S:{-1,1})
        {
            const double X=(K%2?233.:118.)*S;
            Shape({X,S*466.,65},{992,314,130},Hull|Solid);
            Shape({X,S*466.,119},{1007,338,17},Stripe);
            Shape({X,S*466.,134},{945,307,9},Steel);
            Shape({X,S*298.,76},{744,12,18},Panel);
            const auto R=FRotator(0,Heading-S*90.,0).Quaternion();
            Cistern.Grafts.Emplace(R,At+Facing.RotateVector({X,S*466.,139}),FVector(1.));
        }
    }


    void WindCourts(double North,double Mirror)
    {
        const int Id=Cistern.Air.Id,Region=Cistern.Air.Region();
        static constexpr const char* const Streets[Zephyr::Total][4]={
            {"LLG.BCG.L","RBHHVHHCL","L.HH.HH.B","..GBOCG.."} /* Lucent Spillway */,
            {"CLB.GRC.L","BHHHVHHGC","LGHHGHHLL","..CB.SB.."} /* Diver Walk */,
            {"RG.GL.L.C","BLRCV.CLG","L.HHBHH.B","..HH.HH.."} /* Ripple Stair */,
            {"G.R.SB.RL","GCHHVHHCG","L.HH.HH.L","..CCGLB.."} /* Pavilion of Rain */,
            {"LG.F.RL.B","RCG.V.R.L","LBHHCHHBL","..HH.HH.."} /* Cinnabar Wharf */,
            {"GB.CBGLR.","LCHHVHHLR","L.HH.HH.G","..BFB.R.."} /* Spool Bridge */,
            {"L.RC.CCFL","BBBLVLG.B","L.HH.HH.G","..HH.HH.."} /* Pennant Cut */,
            {"B.LCF.BL.","G.HHVHH.L","RGHHGHHBL","..BCF.L.."} /* Threadbare Pier */,
            {"CGF.G.CBR","L.HHVHHRC","B.HHFHHGL","..GCL.R.."} /* Mint Gear Row */,
            {"RC.LF.CL.","LGBCVFGLB","LBHH.HH.R","..HH.HH.."} /* Turbine Steps */,
            {"F.B.LBCG.","C.HHVHHGL","RBHHCHH.R","..F.G.C.."} /* Weather Needle */,
            {"RF.CB.LLG","RBLGVG.RL","GLHHCHHBL","..HH.HH.."} /* Blue Alloy Loft */
        };
        WindHorizon(Region,Id);
        Sites.Add({2050,-165,0});
        for(int S:{-1,1})for(int T:{-1,1})Rally({S*7400.,T*7700.,0},0);
        Cistern.Hero={Mirror*4000.,-North*2000.,0};
        Cistern.Air.Hero=Cistern.Hero;
        Frame(Cistern.Hero,0);
        Shape({0,0,18},{652,652,36},Deck|Solid|Round);
        Shape({0,0,225},{564,564,450},Carbon|Solid|TicketProxy|Round);
        Shape({0,0,649},{352,352,398},Carbon|Solid|TicketProxy|Round);
        Shape({0,0,34},{660,660,6},Stripe|Round);
        Shape({0,0,8},{665,665,8},Panel|Round);
        for(int J=0;J<8;++J)
        {
            const double Yaw=45.*J;
            Frame(Cistern.Hero,Yaw);
            Shape({386,0,1},{81,27,2},J%2?Hull:Enamel);
            Shape({320,0,32},{32,57,25},Steel);
            Shape({320,0,46},{29,38,8},Lamp);
        }
        // A covered drain traces the public promenade. Its branch spurs
        // reach the foot of each ramp. Low contrast in combat and no collision.
        for(int I=-4;I<=4;++I)for(int J=0;J<5;++J)
        {
            const double X=I*2048.;
            const double Y=J*2048.*North;
            Frame({X,Y,0},0);
            Shape({-1016.,0,.53},{6,2027,.16},Steel|Detail);
            Shape({0,1016.*North,.47},{2027,6,.16},Steel|Detail);
            for(int S:{-1,1})
            {
                const double StripY=S*664.;
                Shape({0,StripY,.74},{2048,19,.33},Inlay|Detail);
                Shape({0,StripY-S*13.,.83},{2048,5,.24},Panel|Detail);
            }
            if((I+J+Id+8)%3!=0)continue;
            Shape({332,-461.,.92},{436,190,.36},Carbon|Detail);
            for(int K=-3;K<=3;++K)
                Shape({332+K*53.,-461.,1.26},{32,176,.24},Panel|Detail);
        }
        for(const auto& Ramp:Cistern.Ramps)
        {
            const FVector Uphill=Ramp.High-Ramp.Low;
            const double FacingUp=Uphill.X>.5?0.:Uphill.X<-.5?180.:Uphill.Y>0?90.:-90.;
            Frame(Ramp.Low,FacingUp);
            for(int S:{-1,1})
            {
                Shape({-296,S*348.,1.68},{585,24,.4},Stripe|Detail);
                for(int J=0;J<3;++J)
                    Shape({-142.-J*169.,S*86.,1.49},{178,32,.31},Enamel|Detail,FRotator(0,-S*32.,0));
            }
        }
        const bool Deep=Streets[Id][1][2]!='H';
        for(int S:{-1,1})
        {
            Frame({S*4000.,0,0},Random.RandRange(0,3)*90.);
            Cover(Random.RandRange(0,3));
            for(int J=1;J<=3;++J)
            {
                const FVector C(S*7870.,J*2000.*North,0);
                const double Yaw=90.*Random.RandRange(0,3);
                if(J==2||(Id+J+S+4)%3==0)SideRoom(C,Yaw,2*J+S);
                else if(J==3)WindStalls(C,Yaw,Id+J);
                else Street(C,90.,true);
            }
            SideRoom({S*6150.,0,0},90.*Random.RandRange(0,3),S+1);
            SideRoom({S*8250.,0,0},90.*Random.RandRange(0,3),S+3);
            SideRoom({S*4000.,North*8300.,0},90.*Random.RandRange(0,3),S+7);
            const double Far=Deep?8000.:6000.;
            const bool Reverse=(Id+S+2)%3==0;
            const FVector House(S*3010.,-North*(Reverse?Far-2000.:Far),0);
            const double DoorYaw=S==1?180.:0.;
            PumpHouse(House,DoorYaw,Id);
            Cistern.Coffers.Emplace(FRotator(0,DoorYaw,0).Quaternion(),House,FVector(1.));
            Hall({S*3030.,-North*(Reverse?Far:Far-2000.),0},0,Id+S+2);
        }
        for(int J=1;J<=4;++J)for(int I=-4;I<=4;++I)
        {
            if(J==1&&(I==2||I==0))continue;
            if(J==4&&FMath::Abs(I)>=3)continue;
            const int Key=I+J*9+4;
            const FVector C(I*2000.*Mirror,-North*J*2000.,0.);
            const double Heading=90.*Random.RandRange(0,3);
            const char Code=Streets[Id][J-1][I+4];
            if(J==2&&I==0){Vault(C,90);continue;}
            if(Code=='H'||Code=='.')continue;
            if(Code=='L')SideRoom(C,Heading,Key);
            if(Code=='B')Battery(C,Heading);
            if(Code=='R')Street(C,Heading,true);
            if(Code=='G'||Code=='S')WindStalls(C,Heading,Key);
            if(Code=='C'){Frame(C,Heading);Cover((Key+Id)%4);}
            if(Code=='F')
            {
                // Small portico shelter. Longways and crossways both pass.
                Frame(C,Heading);
                WindParlor(C-FVector(0,0,512),Heading);
            }
        }
    }

    void ZephyrLayout()
    {
        static constexpr const char* const Upper[Zephyr::Total][5]={
            {"++#H###2#++","..#..#..#..","..1.AgBH##.","++###.#.+..","....#3H.+.."} /* Lucent Spillway */,
            {"++#.#2####.","..AgB.##.#.","..#.#..#.3.","++1##..#H#.","....HH##++."} /* Diver Walk */,
            {"...1###H...","++#AH#.#...","...g.##2#++","++#B#H.#...","....#3##++."} /* Ripple Stair */,
            {"++##H##2#..","..#H#.#.#..","..1##B###++","..#..g..#..","++###AH#3.."} /* Pavilion of Rain */,
            {"++##AgB##++","..1.#.#.#..","..#.#2#.H..","..#.....#..",".##H###3#++"} /* Cinnabar Wharf */,
            {"...........",".#####H###.","..##2#.#...","..1..#.3...","++#H#AgB#++"} /* Spool Bridge */,
            {"++##1H##...","..####.#...","..###AgB#3.","..2..#.....","++#..#H##++"} /* Pennant Cut */,
            {"++#1#H###..","..#.#.#.#..","..#.AgB#H..","++#2#...#..","....###3#++"} /* Threadbare Pier */,
            {"++#..#H##++","..#1A####..","....g...2..","..##B##H#..","++#..#3##.."} /* Mint Gear Row */,
            {"++#.#2###++","..#.#.A#H..","..1.H.g.#..","..#.##B.#..","++#H#.##3.."} /* Turbine Steps */,
            {"++#H#2####.","..#....#.#.","..1##..H.#.","++#####AgB.","....#H#..3."} /* Weather Needle */,
            {"....#1###++","++#H###.#..","..##B.#H#..","..2.g...#..","++##A##3H.."} /* Blue Alloy Loft */
        };
        Cistern.Id=District-Waterway::First;
        const int Id=District-Zephyr::First;
        Cistern.Air.Id=Id;
        const double North=Random.RandRange(0,1)?1.:-1.,Mirror=Random.RandRange(0,1)?1.:-1.;
        const auto At=[&](int X,int Y){return FVector((X-5)*1024.*Mirror,(2560.+Y*1024.)*North,0);};
        const auto Tile=[&](int X,int Y){return X<0||X>10||Y<0||Y>4?'.':Upper[Id][Y][X];};
        const auto Walk=[&](int X,int Y){
            const char G=Tile(X,Y);
            return G!='.'&&G!='+'&&G!='g';
        };
        for(int Y=0;Y<=4;++Y)for(int X=0;X<=10;++X)
        {
            if(!Walk(X,Y))continue;
            const FVector P=At(X,Y);
            const char G=Tile(X,Y);
            const bool East=Walk(X-1,Y)&&Walk(X+1,Y),Across=Walk(X,Y-1)&&Walk(X,Y+1);
            const bool Landing=G=='A'||G=='B';
            const bool StairY=Tile(X,Y-1)=='+'||Tile(X,Y+1)=='+';
            const bool StairX=Tile(X-1,Y)=='+'||Tile(X+1,Y)=='+';
            const double Yaw=(StairY||(!StairX&&!East&&Across))?90.:0.;
            PumpBay(P,Yaw,Id+X+Y,false,Landing||(East&&Across)||(StairX&&StairY));
            if(G=='H')WindParlor(P,Yaw);
            if(G>='1'&&G<='3'){
                const int Slot=G-'1';
                Cistern.Air.Seal[Slot]=P+FVector(0,0,678);
                Frame(P+FVector(0,0,512),0);
                Shape({0,0,3},{278,278,3},Panel|Round);
                Shape({0,0,5},{249,249,2},Enamel|Round);
                Shape({0,0,7},{220,220,2},Deck|Round);
                for(int I=-Slot;I<=Slot;I+=2)Shape({0,I*30.,9},{126,24,2},Stripe);
            }
        }
        for(const auto& Seal:Cistern.Air.Seal)Cistern.Sites.Add(Seal-FVector(0,0,166));
        for(int Y=0;Y<=4;++Y)for(int X=0;X<=10;++X)
        {
            if(!Walk(X,Y))continue;
            const FVector P=At(X,Y);
            for(int I=0;I<4;++I)
            {
                const int U=I==0?1:I==1?-1:0,V=I==2?1:I==3?-1:0;
                if(Walk(X+U,Y+V))continue;
                const FVector Out(Mirror*U,North*V,0);
                const char NextCell=Tile(X+U,Y+V);
                const bool Ramp=NextCell=='+'&&Tile(X+2*U,Y+2*V)=='+';
                if(Ramp){PumpStair(P+Out*2560.,Out*(-1.));continue;}
                const char G=Tile(X,Y);
                if(NextCell=='g'&&(G=='A'||G=='B')){WindLip(P,Out,G=='A');continue;}
                const double Yaw=U==0?(Out.Y>0?90.:-90.):Out.X>0?0.:180.;
                PumpRail(P+Out*490.+FVector(0,0,512),Yaw);
                if(G=='H')
                {
                    Frame(P+Out*463.+FVector(0,0,512),Yaw);
                    Shape({0,0,90},{65,920,180},Panel|Solid);
                    Shape({0,0,181},{81,927,18},Stripe);
                    Shape({0,0,394},{77,881,102},Hull|Solid);
                    for(int S:{-1,1})Shape({0,S*307.,261},{71,70,176},Hull|Solid);
                    Shape({0,0,343},{68,611,13},Lamp);
                }
                const bool Arch=Walk(X+V,Y+U)&&Walk(X-V,Y-U)&&
                    Tile(X+U+V,Y+V+U)=='.'&&Tile(X+U-V,Y+V-U)=='.';
                if(Arch&&NextCell=='.')PumpArch(P+Out*458.,Yaw,(X+Y+Id+I)%4==0?1:0);
                if(NextCell=='.'&&((3*X+Y+Id+I)%4==0))
                    Cistern.Garlands.Emplace(FRotator(0,Yaw,0).Quaternion(),P+Out*484.+FVector(0,0,512),FVector(1.));
            }
        }
        WindCourts(North,Mirror);
    }
