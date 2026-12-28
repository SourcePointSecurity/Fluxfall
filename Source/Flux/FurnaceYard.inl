    // North district covers 5 x 11 precise 1024 cm bridge modules. A + pair
    // is an incline, C marks the undercroft, V marks the upstairs pressure bed.
    char ArborTile(int U,int V)const
    {
        static constexpr const char* const Plates[Glasshouse::Total][5]={
            {".....+.....",".....+.....","..##VC###++","..#.....#..","++#######.."},
            {".++##...#++","....#...#..","....#C###..","....##.....","++###V....."},
            {"++#######..","........#..","..##VC#.#..","..#...#.#..","..#.++###.."},
            {".....+.....","..##.+.##++","..#.#C##...","..###..#...","++#....V#.."},
            {".+.....+...",".+.....+...",".####C###++","...#...#...",".##V####..."},
            {"..#++..#...","..#....#...","++###C###++",".....#.....","..#V#####.."},
            {"++#######++","....#.#....","....#C#....","....#.#....","..###V###++"},
            {"...+...+...","...+...+...","...##C##...","....#..#...","++##V###..."},
            {"++###..##++","....#..#...","..#.#C##...","..#.#......","..##V####++"},
            {"...+.......","...+..##V++","...##C#....","....#...#..","++#######.."},
            {"..#V#...#++","..#.#...#..","++#.#C#.#..","......#.#..","...++####.."},
            {".##V##.....",".#...#.....",".#.##C###++",".#.#...#...",".###...##++"},
        };
        return Plates[District-Glasshouse::First][V+2][U+5];
    }

    void GardenSky(int Kind)
    {
        const double North=Cistern.Sites[1].Y>0?1.:-1.;
        Frame(FVector::ZeroVector,0);
        // Plant lift on the near apron. The rails stay above every room roof
        // and the mobile baskets never enter the pawn or sight corridor.
        for(int S:{-1,1})
        {
            const double Y=North*(1540.+S*265.);
            Shape({0,Y,1920},{20900,50,48},Hull|Distant);
            Shape({0,Y,1951},{20900,69,17},Stripe|Distant);
            Shape({S*10450.,North*1540.,980},{294,558,1960},Steel|Distant);
            for(int K=-4;K<=4;++K)
            {
                const double X=K*2192.;
                Shape({X,Y,2020},{52,55,143},Steel|Distant);
                Shape({X,Y,2102},{129,113,74},Deck|Distant);
                if(S==1)
                {
                    Shape({X,North*1540.,2102},{63,548,47},Hull|Distant);
                    Shape({X,North*1540.,2071},{36,274,16},Lamp|Distant);
                }
            }
        }
        // The iron fanlights face the playing floor, with ribbed glass
        // above the windows and daylight through the intervening bays.
        if(Kind==0)for(int S:{-1,1})
        {
            Frame(FVector::ZeroVector,S<0?-90.:90.);
            for(int N=-5;N<=5;++N)
            {
                const double Y=N*1840.;
                const double Height=4950.-N*N*96.;
                Shape({10700,Y,Height*.5},{118,119,Height},Hull|Distant);
                Shape({10611,Y,Height*.5},{68,151,2450},Steel|Distant);
                Shape({10573,Y,1490},{28,42,720},Beacon|Distant);
                if(N==5)continue;
                const double Delta=(2.*N+1.)*(-96.);
                const double Theta=-FMath::RadiansToDegrees(FMath::Atan2(Delta,1840.));
                Shape({10700,Y+920.,Height+Delta*.5},{138,FMath::Sqrt(1840.*1840.+Delta*Delta)+61.,146},Enamel|Distant,FRotator(0,0,Theta));
                Shape({10669,Y+920.,1910},{132,1851,117},Stripe|Distant);
                for(int K=0;K<4;++K)
                {
                    const double Rise=Height+Delta*(K+.5)*.25-2090.;
                    Shape({10732,Y+230.+K*460.,1930.+Rise*.5},{33,406,Rise},K%2?Panel|Distant:Hull|Distant);
                    Shape({10672,Y+230.+K*460.,1483},{73,39,855},Steel|Distant);
                }
            }
        }
        // Four monumental roof lines: ventilated sawtooth lanterns, kiln
        // chimneys, tiled cupolas and the cable wheels of a citrus conveyor.
        for(int S:{-1,1})
        {
            Frame(FVector::ZeroVector,S<0?180.:0.);
            for(int I=0;I<8;++I)
            {
                const double Y=I*2800.-9800.;
                if(Kind==0)
                {
                    Shape({10880,Y,1150},{600,351,2300},Hull|Distant);
                    for(int J=0;J<4;++J)
                    {
                        const double Tilt=39.-J*11.;
                        const double X[]={9820,7670,5010,1750},Z[]={2870,4220,5070,5470},L[]={2430,2770,3020,3550};
                        Shape({X[J],Y,Z[J]},{L[J]+88.,138,143},Hull|Distant,FRotator(-Tilt,0,0));
                        if(I!=7)
                        {
                            Shape({X[J],Y+1400.,Z[J]+55.},{112,2810,124},Steel|Distant);
                            // A dashed highlight on the glazed coffer.
                            Shape({X[J],Y+1400.,Z[J]-11.},{82,1090,23},Beacon|Distant);
                        }
                    }
                }
                else if(Kind==1)
                {
                    const double Z=2060.+349.*((I+S+7)%4);
                    Shape({11000,Y,Z*.5},{910,910,Z},Steel|Round|Distant);
                    for(double Height:{Z*.61,Z*.87,Z})
                        Shape({11000,Y,Height},{990,990,128},Hull|Round|Distant);
                    Shape({11000,Y,Z+91.},{917,917,67},Lamp|Round|Distant);
                    Shape({11000,Y,Z+267.},{683,683,316},Deck|Round|Distant);
                    if(I!=7)for(int J=0;J<2;++J)
                        Shape({11000,Y+1400.,1520.+307.*J},{184,184,2820},J?Stripe|Distant|Round:Hull|Distant|Round,FRotator(0,0,90));
                }
                else if(Kind==2)
                {
                    for(int N=0;N<6;++N)
                    {
                        const double R=1820.-N*193;
                        Shape({11500,Y,1820.+N*217},{R,R,219},N%3?Enamel|Round|Distant:Hull|Round|Distant);
                    }
                    Shape({11500,Y,887},{1820,1820,1774},Panel|Distant|Round);
                    Shape({11500,Y,3150},{305,305,889},Stripe|Distant|Round);
                }
                else
                {
                    Shape({11100,Y,1150},{352,401,2300},Deck|Distant);
                    Shape({11100,Y,2310},{1140,670,192},Enamel|Distant);
                    for(int J:{-1,1})
                    {
                        Shape({11100.+J*373,Y,2534},{362,362,297},Hull|Distant|Round,FRotator(90,0,0));
                        if(I!=7)Shape({11100.+J*373,Y+1400.,2583},{64,2800,59},Steel|Distant);
                    }
                    if(I!=7)for(int K=0;K<2;++K)
                    {
                        const double Y2=Y+901.+1013.*K;
                        Shape({10727,Y2,2260},{41,84,651},Deck|Distant);
                        Shape({10727,Y2,1690},{578,760,503},Hull|Distant);
                        Shape({10423,Y2,1690},{32,664,217},Stripe|Distant);
                        Shape({10401,Y2,1690},{20,348,42},Lamp|Distant);
                    }
                }
            }
        }
    }

    void GardenCourts(double North,double Mirror)
    {
        const int Id=District-Glasshouse::First,Kind=Cistern.Cultivar();
        // The service aisle uses a separate 20 m parcel grid. H,V are
        // reserved for the through sheds and the central cross passage.
        static constexpr const char* const Markets[Glasshouse::Total][4]={
            {".CB.HB.L.","LRHHVHHCL","BBHH.HHBB","...CRBB.."},
            {"CB.RHL.BL","LLHHVHH.B","BBHH.HHCC","...LRR..."},
            {"B.BCH.C.B","BLLBCBLRB","C.HHLHH.C","..HHRHH.."},
            {"..B.H.B..","CLHHVHHLC","RLHH.HHLR","...BBB..."},
            {"BLL.H.BLB","CBHHVHHBC","BRHH.HHRB","..BLLLB.."},
            {"R.C.H.R.C","BLBB.LBBL","LRHHVHHLL","..HH.HH.."},
            {"CBL.H.BLC","L.HHVHH.L","B.HH.HH.B","..RBBCR.."},
            {"B.R.H.B.B","LLBR.BBCC","CBHHVHHLL","..HH.HH.."},
            {"LLC.H.RBB","RCBBCB.CB","CBHHVHHCC","..HH.HH.."},
            {"BCB.H.BCB","LCHHVHHCL","BLHH.HHLB","...BRB..."},
            {"LLB.H.BLL","LB.CBC.BL","LCHHVHHCL","..HH.HH.."},
            {"RBC.H.CBR","LBHHVHHBL","BLHH.HHLB","..CL.LC.."},
        };
        GardenSky(Kind);
        Sites.Add({2050,-165,0});
        for(int S:{-1,1})for(int T:{-1,1})Rally({S*7400.,T*7700.,0},0);
        Cistern.Hero={Mirror*4000.,-North*2000.,0};
        Frame(Cistern.Hero,0);
        Shape({0,0,21},{628,628,42},Deck|Round|Solid);
        Shape({0,0,452},{488,488,904},Carbon|Solid|Round|TicketProxy);
        Shape({0,0,44},{614,614,7},Stripe|Round);
        const bool Deep=Markets[Id][1][2]!='H';
        for(int S:{-1,1})
        {
            Frame({S*4000.,0,0},Random.RandRange(0,3)*90.);
            Cover(Random.RandRange(0,3));
            for(int J=1;J<=3;++J)
            {
                const FVector C(S*7870.,J*2000.*North,0);
                const double Yaw=90.*Random.RandRange(0,3);
                if(J==2||Random.RandRange(0,1))SideRoom(C,Yaw,2*J+S);
                else Street(C,90.,true);
            }
            SideRoom({S*6150.,0,0},90.*Random.RandRange(0,3),S+1);
            SideRoom({S*8250.,0,0},90.*Random.RandRange(0,3),S+3);
            SideRoom({S*4000.,North*8300.,0},90.*Random.RandRange(0,3),S+7);
            const double Far=Deep?8000.:6000.;
            const bool Reverse=(Id+S+2)%3==0;
            PumpHouse({S*3010.,-North*(Reverse?Far-2000.:Far),0},S==1?180.:0.,Id);
            Hall({S*3030.,-North*(Reverse?Far:Far-2000.),0},0,Id+S+2);
        }
        for(int J=1;J<=4;++J)for(int I=-4;I<=4;++I)
        {
            if(J==1&&I==2)continue;
            if(J==4&&FMath::Abs(I)>=3)continue;
            const char Cell=(J==2&&I==0)?'V':Markets[Id][J-1][I+4];
            const int K=I+J*9+4;
            const FVector C(I*2000.*Mirror,-North*J*2000.,0.);
            const double Heading=90.*Random.RandRange(0,3);
            if(Cell=='H'||Cell=='.')continue;
            if(Cell=='V')Vault(C,90);
            if(Cell=='L')SideRoom(C,Heading,K);
            if(Cell=='B')Battery(C,Heading);
            if(Cell=='R')Street(C,Heading,true);
            if(Cell!='C')continue;
            Frame(C,Heading);
            // Alternating long nursery benches obscure the legs but leave
            // waist-up shot lanes and 9 m of walkable cross aisle between.
            for(int S:{-1,1})
            {
                Shape({S*132.,S*502.,58},{1068,264,116},Hull|Solid);
                Shape({S*132.,S*502.,112},{1092,285,14},Enamel);
                Shape({S*132.,S*502.,118},{1040,235,11},Bark);
                for(int T=-2;T<=2;++T)
                {
                    const double X=S*132.+T*184.;
                    Shape({X,S*502.,133},{147,147,29},Leaf|Round);
                    Shape({X,S*502.,152},{83,86,55},T?Frond|Round:Stripe|Round);
                }
            }
        }
    }
