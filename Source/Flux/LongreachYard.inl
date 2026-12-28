    Longreach::FPlan Reach;
    void WindStreet(FVector Base,double Yaw)
    {
        Frame(Base,Yaw);
        Reach.Lanes.Add({Base,Facing.RotateVector({1,0,0}),Yaw});
        const bool Intro=Reach.Lanes.Num()==1;
        const double Radius=Longreach::Width;
        const int Theme=Reach.Family();
        // The console sits outboard. A pawn can walk the whole flight path,
        // including the recovery stretch beyond the grapple landing marker.
        const int Side=Intro?1:-1;
        Reach.Consoles.Add({Base+Facing.RotateVector({0,Side*448.,0}),Yaw-90.*Side});
        Shape({0,Side*448.,72},{96,96,144},Steel|Solid|TicketProxy);
        Shape({0,Side*448.,2},{120,120,4},Panel);
        Shape({0,0,2.52},{488,488,.8},Steel|Round);
        Shape({0,0,3.12},{449,449,.28},Stripe|Round);
        Shape({0,0,3.40},{430,430,.22},Carbon|Round);
        Shape({0,0,3.68},{2*Radius,2*Radius,.18},Beacon|Round);
        Shape({0,0,3.96},{2*Radius-26,2*Radius-26,.22},Panel|Round);
        for(int S:{-1,1})
        {
            for(int J=-1;J<=1;++J)
                Shape({J*66.-15.,S*43.,4.27},{21,116,.22},J==1?Lamp:Enamel,FRotator(0,S*36.,0));
            Shape({1660,S*212.,2.06},{2790,12,.23},Stripe|Distant);
            Shape({1660,S*184.,2.11},{2692,6,.19},Enamel|Distant);
            for(int K=0;K<10;++K)
            {
                const double X=337.+K*287.;
                Shape({X,S*163.,2.43},{17,91,.23},K%3?Stripe:Beacon,FRotator(0,S*44.,0));
            }
            // Open colonnade with physical uprights. The last two arches
            // clear even the high grapple trajectory and its run-up.
            for(int K=0;K<3;++K)
            {
                const double X=523.+K*1270.;
                const double H=Theme==2?1160.:Theme?925.:984.;
                Shape({X,S*700.,H*.5},{103,120,H},Steel|Solid);
                Shape({X,S*700.,130},{160,187,260},Deck|Solid);
                Shape({X,S*700.,196},{171,194,54},Stripe);
                Shape({X,S*632.,520},{42,25,484},Hull);
                Shape({X,S*614.,542},{21,9,398},Beacon);
                Shape({X,S*700.,H-32},{196,246,91},Hull);
                if(Theme==0)
                {
                    Shape({X,S*436.,H},{156,550,74},Hull);
                    Shape({X,S*387.,H-42},{96,388,13},Stripe);
                    for(int T=0;T<4;++T)Shape({X+T*21.-42.,S*(295.+T*71.),H-79.-T*22.},{26,30,115.+T*38.},T==1?Beacon:Frond);
                }
                else if(Theme==1)
                {
                    Shape({X,S*478.,H-61},{69,571,95},Stripe,FRotator(0,0,-S*29.));
                    Shape({X,S*290.,H+28},{156,141,243},Panel);
                    for(int K2=0;K2<3;++K2)Shape({X+82.,S*292.,H-15.+K2*45},{13,102,16},Lamp);
                }
                else
                {
                    Shape({X,S*347.,H+134},{116,785,61},Hull,FRotator(0,0,-S*23.));
                    Shape({X,S*691.,H+84},{155,166,193},Stripe|Round);
                    Shape({X,S*690.,H+334},{46,46,383},Enamel|Round);
                }
            }
        }
        for(int S:{-1,1})for(int T:{-1,1})
        {
            const double X=2420.+S*394.;
            Shape({X,T*537.,64},{228,166,128},Hull|Solid);
            Shape({X,T*537.,112},{236,175,20},Stripe);
            Shape({X,T*448.,103},{150,11,14},Lamp);
        }
    }

    void TowerDrive(FVector C,double Yaw)
    {
        Frame(C,Yaw);
        const int Theme=Reach.Family();
        const double Face=FMath::RadiansToDegrees(FMath::Atan2(-C.Y,-C.X));
        Reach.Near.Add({C+FVector(0,0,148),Face+(Theme==1?90.:10.)});
        Shape({0,0,74},{800,800,148},Hull|Solid);
        Shape({0,0,22},{826,826,41},Steel);
        Shape({0,0,119},{822,822,28},Stripe);
        // The landmark lives behind its own cover. Keep shot collision on
        // the visible lower axis, not on the whole swept ornamental crown.
        Shape({0,0,409},{298,298,522},Panel|Round|Solid|TicketProxy);
        for(int I=0;I<4;++I)
        {
            Frame(C,Yaw+90*I);
            Shape({0,-405,99},{692,16,31},Carbon);
            for(int J=-1;J<=1;++J)
                Shape({J*186.,-416.,99},{96,11,12},Beacon);
            Shape({332,-333,180},{135,135,310},Steel|Round|Solid);
            Shape({332,-333,357},{164,164,62},Hull|Round);
            Shape({332,-333,329},{171,171,19},Lamp|Round);
            if(Theme==0)
            {
                Shape({-581,-264,67},{138,747,134},Hull|Solid);
                Shape({-581,-260,137},{124,713,9},Frond);
                Shape({-551,-333,273},{71,206,304},Leaf,FRotator(22,0,0));
            }
            else if(Theme==1)
            {
                Shape({-636,-319,118},{83,397,236},Steel|Solid);
                Shape({-636,-319,228},{115,417,39},Stripe);
            }
            else
            {
                Shape({-581,-285,48},{142,446,96},Hull|Solid);
                for(int J=-1;J<=1;++J)
                {
                    Shape({-581,-285.+126*J,195},{94,94,240.-J*31.},Deck|Round);
                    Shape({-581,-285.+126*J,287},{97,97,24},Lamp|Round);
                }
            }
        }
    }
    // A six-exit works with two parallel cross streets and a public prospect
    // into the high bay. All dimensions coincide with actual wall extents.
    void LongWorks(FVector C,double Yaw,int Lot)
    {
        Frame(C,Yaw);
        const int Theme=Reach.Family(),Variant=Reach.Id%4;
        const double H=1208.+Theme*47.+Variant*32.;
        GalleryBlocks.Add(Galleria::EShell::Wind,Galleria::Region(District),C,Yaw,H);
        Rects.Add({C,Facing.RotateVector({2700,1720,0}).GetAbs(),2});
        auto Port=[&](FVector Local,double Turn){return Longreach::FPort{C+Facing.RotateVector(Local),Yaw+Turn};};
        auto Wall=[&](double X,double Y,double SX,double SY,double Low,double High,int Skin)
        {
            Shape({X,Y,(Low+High)*.5},{SX,SY,High-Low},Skin|Solid);
        };
        Shape({0,0,1.23},{5389,3372,.3},Steel|Distant);
        Shape({0,0,1.68},{5392,464,.19},Panel|Distant);
        Shape({0,0,H+29},{5602,3578,58},Carbon|Solid);
        Shape({0,0,H+92},{5726,3632,73},Hull);
        Shape({0,0,H+56},{5772,3674,25},Stripe);
        MapKind=1;
        for(int S:{-1,1})
        {
            const double X=S*2732.,Y=S*1720.;
            for(int T:{-1,1})
            {
                Wall(X,T*998.5,64,1507,0,H,Hull);
                Reach.Facades.Add(Port({S*2764.,T*1034.,0},S>0?0.:180.));
                Shape({S*2771.,T*1050.,729},{34,1150,80},Deck);
                for(int K=0;K<4;++K)
                    Shape({S*2791.,T*(700.+K*213.),938.},{16,114,274},K==Variant?Lamp:Panel);
                // The two flanking bays each connect both sides of the room.
                Wall(T*1700.,Y,490,64,315,H,Hull);
                Wall(T*2322.5,Y,755,64,0,H,Hull);
                Wall(T*1127.5,Y,655,64,0,H,Deck);
                Shape({T*1700.,S*1756.,375},{734,22,64},Stripe);
                Shape({T*1700.,S*1772.,377},{389,13,19},Beacon);
                Shape({T*1700.,0,1.71},{431,3371,.21},Deck|Distant);
                if(S==1)Reach.Doors.Add(Port({T*1700.,S*1752.,0},90.));
                for(int K:{-1,1})
                {
                    Shape({T*1700.+K*232.,0,1.97},{9,3311,.17},Stripe|Distant);
                    Shape({T*1700.+K*290.,S*1682.,163},{22,15,324},Beacon);
                }
            }
            Wall(X,0,64,490,315,H,Hull);
            Reach.Doors.Add(Port({S*2764.,0,0},S>0?0.:180.));
            Shape({S*2774.,0,468},{89,775,73},Panel);
            Shape({S*2823.,0,469},{11,504,22},Lamp);
            Shape({S*2677.,0,349},{19,565,28},Beacon);
            if(S<0)Wall(0,Y,1600,64,0,H,Panel);
            else
            {
                Wall(0,Y,1600,64,0,93,Steel);
                Wall(0,Y,1600,64,712,H,Deck);
                Shape({0,Y,92},{1670,119,16},Stripe);
                Shape({0,Y,713},{1684,129,26},Carbon);
                for(int T:{-1,1})
                    Shape({T*802.,Y,403},{53,95,655},Steel);
            }
            for(int T:{-1,1})
            {
                Shape({S*1717.,T*261.,5.3},{532,14,4},Stripe);
                Shape({S*2276.,T*259.,5.4},{318,14,4},Stripe);
                Shape({S*2301.,T*969.,109},{340,1174,218},Deck|Solid);
                Shape({S*2301.,T*969.,223},{377,1184,22},Stripe);
                Shape({S*2301.,T*969.,193},{355,1188,24},Beacon);
            }
        }
        MapKind=0;
        Reach.Story.Add(Port({0,-1687,113},90.));
        Shape({0,-1588,56},{614,196,112},Steel|Solid);
        Shape({0,-1584,106},{633,202,14},Stripe);
        Reach.Far.Add(Port({0,800,157},(Theme==1?0.:-90.)));
        Shape({0,800,78.5},{800,800,157},Hull|Solid);
        Shape({0,800,114},{818,818,31},Stripe);
        Shape({0,800,373},{267,267,436},Panel|Solid|Round|TicketProxy);
        for(int K=0;K<4;++K)
        {
            const double X=-202.+K*131.;
            Shape({X,389,104},{85,21,19},Lamp);
        }

        // Room variants place low baffles and full-height vault columns in
        // different orders while leaving a clear sightline down each aisle.
        for(int S:{-1,1})
        for(int T:{-1,1})
        {
            const bool Tall=(S==T)^(Variant==1||Variant==3);
            const double X=S*(Variant<2?977.:840.),Y=T*(Tall?930.:736.);
            const double Top=Tall?H:Variant%2?179.:107.;
            Shape({X,Y,Top*.5},{300,471,Top},Tall?Steel|Solid:Hull|Solid);
            Shape({X,Y,77},{321,497,46},Stripe);
            if(Tall)
            {
                Shape({X,Y,H-183},{419,588,271},Deck);
                Shape({X,Y-T*240.,H*.47},{47,15,H*.56},Beacon);
                for(int J:{-1,1})Shape({X+J*139.,Y-T*242.,H*.53},{19,19,H*.68},Hull);
            }
            else
            {
                Shape({X,Y,Top+5},{324,503,12},Steel);
                Shape({X,Y-T*246.,Top-31},{213,23,21},Lamp);
            }
        }
        const double Rise=Theme==1?209.:343.;
        for(int J=-3;J<=3;++J)
        {
            const double X=J*773.;
            Shape({X,0,H-46.},{111,3432,92},Deck);
            Shape({X,0,H-105.},{43,1879,18},Lamp);
            for(int S:{-1,1})
            {
                Shape({X,S*1268.,H-195.},{97,986,71},Theme?Stripe:Hull,FRotator(0,0,-S*17.));
                Shape({X,S*1520.,H-Rise},{165,223,104},Steel);
            }
        }
        for(int S:{-1,1})
        {
            // Distinct long-distance silhouettes and close combat pockets.
            if(Theme==0)
            {
                Shape({0,S*1428.,H+225},{5465,342,210},Deck);
                Shape({0,S*1428.,H+335},{5431,252,19},Beacon);
                for(int K=-3;K<=3;++K)
                {
                    const double X=K*723.;
                    Shape({X,S*1470.,H+489},{186,358,677},Hull);
                    Shape({X,S*1291.,H+572},{88,35,339},Lamp);
                    Shape({X,S*1230.,H-439},{74,131,444},Frond,FRotator(0,0,8.*S));
                }
                for(int I=0;I<5;++I)
                    Shape({S*2310.,-1178.+I*465.,460},{221,319,475},I==Variant?Frond:Leaf,FRotator(4.*I,13.*I,0));
            }
            else if(Theme==1)
            {
                Shape({0,S*871.,H+234.},{5821,156,184},Steel);
                for(int K=-2;K<=2;++K)
                {
                    Shape({K*916.,S*871.,H+451.},{550,239,288},Hull,FRotator(0,0,S*17.));
                    Shape({K*916.,S*871.,H+593.},{482,239,54},Stripe);
                    Shape({K*916.,S*871.,H+619.},{378,170,17},Lamp);
                }
                Shape({S*2205.,0,H-325},{69,3036,61},Steel);
                for(int K=-3;K<=3;++K)
                {
                    Shape({S*2205.,K*412.,H-471.},{170,203,239},Panel);
                    Shape({S*2205.,K*412.,H-534.},{182,216,48},Stripe);
                }
            }
            else
            {
                for(int K=-2;K<=2;++K)
                {
                    const double X=K*1036.;
                    const double H2=580.-FMath::Abs(K)*153.;
                    Shape({X,S*1149.,H+92.+H2*.5},{430,534,H2},Panel|Round);
                    Shape({X,S*1149.,H+72.+H2},{495,580,73},Hull|Round);
                    Shape({X,S*1149.,H+78.+H2},{501,596,28},Stripe|Round);
                    Shape({X,S*1149.,H+306.+H2},{75,75,388},Steel|Round);
                }
                for(int K=0;K<6;++K)
                    Shape({S*2303.,-1271.+K*510.,442.},{197,197,509},Enamel|Round);
            }
        }
        if(Owner)
        {
            Accent({0,-980,385},Theme==2?FLinearColor(1,.61f,.28f):FLinearColor(.14f,.88f,1));
            Accent({0,793,624},FLinearColor(.92f,.54f,.19f));
        }
    }

    // Small outdoor nodes distribute the district's architecture between
    // large attractions and split line of sight at the edge of open lanes.
    void Verge(FVector C,double Yaw,int Sort)
    {
        Frame(C,Yaw);
        const int Theme=Reach.Family();
        for(int S:{-1,1})
        {
            const double X=S*314.,Y=S*(Sort?417.:294.);
            const double Z=Sort?263.:112.;
            Shape({X,Y,Z*.5},{341,449,Z},Steel|Solid);
            Shape({X,Y,Z-15},{359,472,24},Stripe);
            Shape({X,Y,47},{347,453,17},Hull);
            if(!Sort)continue;
            if(Theme==0)
            {
                Shape({X,Y,369},{299,409,225},Hull|Round);
                for(int J=-2;J<=2;++J)
                    Shape({X+J*43.,Y,611.-J*J*29.},{53,233,384.-J*J*51.},J%2?Leaf:Frond,FRotator(15.*J,0,0));
            }
            else if(Theme==1)
            {
                Shape({X,Y,464},{211,358,426},Hull,FRotator(-S*13.,0,0));
                Shape({X,Y,678},{287,378,75},Steel);
                Shape({X,Y,724},{288,376,18},Lamp);
            }
            else
            {
                for(int J=-1;J<=1;++J)
                {
                    const double H=492.+J*109.;
                    Shape({X,Y+J*121.,264.+H*.5},{95,95,H},Deck|Round);
                    Shape({X,Y+J*121.,250.+H},{111,111,52},Stripe|Round);
                    Shape({X,Y+J*121.,287.+H},{83,83,21},Beacon|Round);
                }
            }
        }
    }
    void LongLayout()
    {
        static constexpr const char* Provinces[Longreach::Total][9]={
            {"E..C-LtCL","XC-KC-Rr@","Y@hG...rB","LLg...J-.","tgFCS>tLg","tX-haBCtt","-@D.a.t@t","tCggTtQ..","H.rH.ChYT"},
            {"gLCtTtY-h","RrCgCV.@.",".@tCC..X.","H.JTg..-Z","hH.gS>hFt","Q..BatBY-","CrL.ar.-t","t@gLKt@D.","Lgh-XL-tg"},
            {"Lth-CKE..","L@gH.X-hR","Q..gttJ@.","thB-hLYFt","YC.rS>TH.","tG..aC-g-","X...aLgCC","@tTrtBD.C","-hrtC.-@L"},
            {"..WrrThLg","@tV.tC@F-","L-..BhXCh","-t...tD.t","tH.LS>RgY","H.XCaJ.-t","ggggaKt@C","B@hLgTQ..",".YtL--hCt"},
            {"TYE..BTH.","Ly@L-.R@-","TYTC-J.-L","Q..h-ChTC","hXTKS>--C","C-LCaLV.C","D.hTaB..h","h@-H....X","-h-KF-@-h"},
            {"-h-hCG..L","@T-.y...Y","D.T.CKC@C","ThLZL-CJX","RH.yS>TTh",".hXCaBhTL","Q..Ka.@CC","CF@TL-BYC","ChChH..-C"},
            {"TRKBTL..W","-.T.-G..F","TY@-C...@","hLJYhLD.y","hyH.S>C-h","H.KKaXCC-","T-@LaKCh-","Xhy--L@TB","C-Ty-Q..."},
            {"hTTLhT--K","-@-E..C@y","H.CH.-JhK","V.TCLXhR-","..LYS>F.T","..TYahQ..","-D.XaT@Th","-y@-hChBB","L-TLhCh.."},
            {"LF-..WRhh","g@XFLg.@T","LTTJrCCrF","Q..-Lr-Bt","YtrhS>T.L","-gh-aG..F","TXgTa...B","Y@D.hrC@.","-H.KrH.th"},
            {"r@t-tgQ..","t--FBT@FK","tD.t.BV.L","H.Jrr...F","g-tLS>..Y","RXtLaY-tT",".LFtaC-T-","-@-XtL@rT","E..CH.r-T"},
            {"BFhL-.r-h",".-@h-.L@-","G..L-ZgFr","...TYrJRC","KFXtS>L.-","Crrra-D.r","L@-Fa-@tT","Q..-BH.t-","H.rh.XY-C"},
            {"hgttYBE..","-r@-F.D.r","FBrTt-@hL","-.V.rTgFT","LK..S>H.L","LL..aJXtt","FFH.aFQ..","Rh@rFX@gY",".FhFttFhC"}
        };
        Reach.Id=District-Longreach::First;
        const int Flip=Random.RandRange(0,1)?1:-1;
        WindStreet({0,760.*Flip,0},90.*Flip);
        for(int Row=0;Row<9;++Row)
        for(int Col=0;Col<9;++Col)
        {
            const char Code=Provinces[Reach.Id][Row][Col];
            const FVector C((Col-4)*2000.,(Row-4)*2000.*Flip,0);
            const int Lot=Col+9*Row;
            const int Heading=90*Random.RandRange(0,3);
            switch(Code)
            {
            case 'G':case 'V':
            {
                const bool Vertical=Code=='V';
                const FVector Mid=C+(Vertical?FVector(1000,2000*Flip,0):FVector(2000,1000*Flip,0));
                LongWorks(Mid,Vertical?(Mid.X>0?90.:-90.):(Mid.Y>0?180.:0.),Lot);
                break;
            }
            case 'E':case 'W':case 'Z':
            {
                const double Yaw=Code=='Z'?-90.*Flip:Code=='E'?0.:180.;
                Frame(C,Yaw);
                WindStreet(C+Facing.RotateVector({-325.,0,0}),Yaw);
                break;
            }
            case 'J': TowerDrive(C,Heading);break;
            case 'H': Hall(C+FVector(1000,0,0),0,Lot);break;
            case 'B': Hall(C+FVector(0,1000*Flip,0),90,Lot);break;
            case 'D': case 'Q': Overlook(C+FVector(Code=='Q'?2000:1000,0,0),0,Lot,Code=='Q');break;
            case 'R': Overlook(C+FVector(0,1000*Flip,0),90,Lot,false);break;
            case '@': Rally(C,Heading);break;
            case 'T':case 't':Verge(C,Heading,Code=='T');break;
            case 'F':case 'h':case 'r':
                if(Reach.Family()==1)Battery(C,Heading);
                else if(Reach.Family()==2)Infrastructure(C,Heading,'I');
                else if(Code=='F')Grove(C,Heading);
                else Verge(C,Heading,1);
                break;
            case 'L': SideRoom(C,Heading,Lot);break;
            case 'X':case 'Y': Street(C,Code=='X'?0.:90.,true);break;
            case 'K': Vault(C,Heading);break;
            case 'g': Grove(C,Heading);break;
            case 'C':
                Frame(C+FVector(Random.RandRange(-140,140),Random.RandRange(-140,140),0),Heading);
                Cover(Random.RandRange(0,3));
                break;
            case '-':case 'y': ServiceStreet(C,Code=='-'?0.:90.);break;
            default:break;
            }
        }
        ObjectiveSites();
    }

