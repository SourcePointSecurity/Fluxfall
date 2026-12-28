    Longreach::FPlan Polar;
    TArray<Longreach::FPort> Ribs;

    void Iceway(FVector Start,double Yaw)
    {
        Frame(Start,Yaw);
        const auto Axis=Facing.RotateVector({1,0,0});
        Polar.Lanes.Add({Start,Axis,Yaw});
        const double L=Whitecap::Length;
        const int Family=Polar.Family();
        Shape({L*.5,0,2.31},{L,704,.42},Panel|Distant);
        Shape({L*.5,0,2.62},{L,612,.18},Leaf|Distant);
        for(int S:{-1,1})
        {
            Shape({L*.5,286.*S,2.84},{L,13,.19},Lumen|Distant);
            Shape({L*.5,331.*S,2.83},{L,21,.19},Enamel|Distant);
            for(int K=0;K<12;++K)
            {
                const double X=143.+(L-286.)*K/11.;
                Shape({X,S*(163.+28.*(K%3)),2.96},{245,7,.2},K%4?Frond:Enamel,FRotator(0,12.*S,0));
                Shape({X+87.,S*273.,3.13},{132,18,.22},Beacon,FRotator(0,S*(K%2?36.:-36.),0));
            }
            // Side pockets supply cover with open entries between bollards.
            for(int K=0;K<4;++K)
            {
                const double X=433.+K*1320.;
                const double Y=S*736.;
                const double Z=K%2==Family%2?113.:251.;
                Shape({X,Y,Z*.5},{383,276,Z},Hull|Solid);
                Shape({X,Y,Z+7},{401,292,16},Enamel);
                Shape({X,Y,Z-25},{394,285,27},Stripe);
                if(K==0||K==3)
                {
                    Shape({X,Y,Z+244},{69,69,491},Steel|Round);
                    Shape({X,Y,Z+438},{87,87,158},Lumen|Round);
                    Shape({X,Y,Z+532},{115,115,38},Enamel|Round);
                    if(Family==3)
                    {
                        Shape({X,Y+S*75.,Z+411},{465,23,176},Hull,FRotator(0,0,-17.*S));
                        Shape({X,Y+S*114.,Z+359},{468,34,51},Stripe,FRotator(0,0,-17.*S));
                    }
                }
                else for(int I=-1;I<=1;++I)
                    Shape({X+114.*I,Y,Z+37},{109,217,83},I?Deck:Stripe);
            }
        }
        for(int K=0;K<3;++K)for(int S:{-1,1})
        {
            Shape({159.+K*119.,S*82.,3.13},{26,208,.25},Lumen,FRotator(0,-S*32.,0));
            Shape({L-159.-K*119.,S*82.,3.13},{26,208,.25},Lumen,FRotator(0,S*32.,0));
        }
    }

    void PolarMotor(FVector C,bool Near)
    {
        const int Family=Polar.Family();
        const double Heading=FMath::RadiansToDegrees(FMath::Atan2(-C.Y,-C.X))+(Family?0.:30.);
        if(Near)Polar.Near.Add({C+FVector(0,0,129),Heading});
        else Polar.Far.Add({C+FVector(0,0,129),Heading});
        Frame(C,0);
        Shape({0,0,64.5},{800,800,129},Steel|Solid);
        Shape({0,0,30},{833,833,51},Hull);
        Shape({0,0,105},{822,822,29},Stripe);
        Shape({0,0,328},{276,276,398},Deck|Solid|Round|TicketProxy);
        for(int K=0;K<4;++K)
        {
            Frame(C,K*90.);
            Shape({381,381,97},{157,157,194},Panel|Solid);
            Shape({381,381,197},{168,168,27},Enamel);
            for(int I=-1;I<=1;++I)Shape({I*178.,417,72},{105,17,20},Lamp);
            if(Family==0)
            {
                Shape({234,628,84},{557,182,168},Hull|Solid);
                for(int I=-1;I<=1;++I)Shape({234.+I*153.,628,163},{117,193,44},Enamel);
            }
            else if(Family==1)
            {
                Shape({381,381,518},{71,71,662},Steel|Round);
                Shape({381,381,833},{81,81,107},Beacon|Round);
                Shape({381,381,893},{129,129,22},Deck|Round);
            }
            else if(Family==2)
            {
                Shape({-125,574,87},{597,253,174},Carbon|Solid);
                for(int I=-1;I<=1;++I)
                {
                    Shape({-125.+I*177.,574,249},{151,151,176},Panel|Round);
                    Shape({-125.+I*177.,574,337},{128,128,24},Beacon|Round);
                }
            }
            else
            {
                Shape({381,381,310},{49,49,283},Hull|Round);
                Shape({381,381,441},{99,99,71},Beacon|Round);
            }
        }
    }

    // Polar expedition habitat. The main building has an axial public hall
    // and two parallel covered flanks connected at three transverse streets.
    // The long annex has a narrower service route with bays and side exits.
    void Hangar(FVector C,double Yaw,bool Main)
    {
        Frame(C,Yaw);
        const int Family=Polar.Family();
        const int Design=Polar.Id%4;
        const double W=Main?3736.:2720.,D=Main?1730.:753.;
        const double H=Main?923.+Family*76.+Design*34.:698.;
        GalleryBlocks.Add(Main?Galleria::EShell::Hangar:Galleria::EShell::Depot,Galleria::Region(District),C,Yaw,H);
        const double Bay=Main?2350.:1540.;
        Rects.Add({C,Facing.RotateVector({W,D,0}).GetAbs(),2});
        auto Port=[&](FVector P,double Dir){return Longreach::FPort{C+Facing.RotateVector(P),Dir+Yaw};};
        auto Wall=[&](double X,double Y,double DX,double DY,double Lo,double Hi,int Tint)
        {
            Shape({X,Y,(Lo+Hi)*.5},{DX,DY,Hi-Lo},Tint|Solid);
        };
        Shape({0,0,H+26},{2*W+190.,2*D+190.,52},Panel|Solid);
        Shape({0,0,H+82},{2*W+233.,2*D+226.,69},Hull);
        Shape({0,0,H+123},{2*W+273.,2*D+266.,18},Enamel);
        Shape({0,0,1.31},{W*2.,D*2.,.32},Steel|Distant);
        Shape({0,0,1.71},{W*2.,483,.24},Deck|Distant);
        MapKind=1;
        for(int S:{-1,1})
        {
            Wall(S*(W+32.),0,64,490,315,H,Hull);
            if(Main)Polar.Doors.Add(Port({S*(W+64.),0,0},S>0?0.:180.));
            Shape({S*(W+74.),0,471},{29,681,36},Beacon);
            Shape({S*(W-7.),0,366},{22,604,40},Lamp);
            for(int T:{-1,1})
            {
                Wall(S*(W+32.),T*(D+309.)*.5,64,D-181.,0,H,Hull);
                if(Main)Polar.Facades.Add(Port({S*(W+64.),T*1045.,0},S>0?0.:180.));
                // Six crossing doors. The rear central wall holds the case.
                Wall(Bay*T,S*(D+32.),490,64,315,H,Hull);
                Shape({Bay*T,S*(D+68.),351},{671,21,65},Stripe);
                Shape({Bay*T,S*(D+83.),374},{422,15,16},Beacon);
                Shape({Bay*T,0,2.26},{461,2*D,.20},Panel|Distant);
                for(int U:{-1,1})Shape({Bay*T+U*221.,0,2.56},{12,2*D,.21},Enamel);
                const double A=Bay+245.;
                Wall((W+A)*T*.5,S*(D+32.),W-A,64,0,H,Deck);
                const double Mid=Main&&S<0?575.:245.;
                const double B=Bay-245.;
                if(Design==0||T<0||!Main)
                    Wall((B+Mid)*T*.5,S*(D+32.),B-Mid,64,0,H,Hull);
                else
                {
                    Wall((B+Mid)*T*.5,S*(D+32.),B-Mid,64,0,123,Steel);
                    Wall((B+Mid)*T*.5,S*(D+32.),B-Mid,64,326,H,Hull);
                    Shape({(B+Mid)*T*.5,S*(D+32.),117},{B-Mid+46.,106,25},Stripe);
                    for(int I=0;I<3;++I)Shape({T*(Mid+(B-Mid)*(1+I)/4.),S*(D+17.),228},
                        {24,41,225},Panel|Solid);
                }
            }
            if(Main&&S<0)
            {
                Wall(0,S*(D+32.),1150,64,0,H,Panel);
                Polar.Story.Add(Port({0,-D,131},90.));
                Shape({0,-D+112.,63},{743,237,126},Hull|Solid);
                Shape({0,-D+112.,124},{793,246,14},Stripe);
                Shape({0,-D+114.,465},{782,237,48},Deck);
                Shape({0,-D+139.,438},{623,101,13},Lamp);
            }
            else
            {
                Wall(0,S*(D+32.),490,64,315,H,Panel);
                if(Main)Polar.Doors.Add(Port({0,S*(D+64.),0},S>0?90.:-90.));
                else Shape({0,S*(D+74.),362},{611,25,61},Stripe);
            }
            Shape({0,S*255.,2.89},{2*W,13,.18},Stripe);
            Shape({0,S*219.,2.98},{2*W,8,.15},Enamel);
            if(Main)for(double Spot:{1070.,3060.})
                Ribs.Add(Port({S*Spot,0,0},S>0?180.:0.));
        }
        // Crosswalls leave a full-height perimeter bypass at each end.
        for(int S:{-1,1})for(int T:{-1,1})
        {
            const double X=S*(Main?1274.:778.);
            const double Y=T*(Main?724.:501.);
            const double Z=Main?(Design==1||Design==3?285.:125.):134.;
            const double Across=Main?527.:243.;
            Shape({X,Y,Z*.5},{Main?717.:547.,Across,Z},Panel|Solid);
            Shape({X,Y,Z-13},{Main?747.:564.,Across+16.,19},Stripe);
            if(!Main)continue;
            Shape({X,Y,H-88},{729,Across+38.,178},Deck);
            Shape({X,Y,H-183},{550,153,22},Lamp);
            Shape({X,T*1281.,2.52},{1335,312,.19},Deck|Distant);
            if(Design==0)
            {
                for(int I=-1;I<=1;++I)
                {
                    Shape({X+212.*I,Y,Z+37},{184,362,79},Hull);
                    Shape({X+212.*I,Y,Z+68},{195,371,18},Enamel);
                }
            }
            if(Design==1)
            {
                Shape({X,Y,508},{117,117,471},Steel|Round);
                Shape({X,Y,511},{193,193,203},Beacon|Round);
                for(int I:{-1,1})Shape({X+I*191.,Y,517},{102,137,462},Deck);
            }
            if(Design==2)
            {
                Shape({X,Y,H-256},{339,339,163},Steel|Round);
                Shape({X,Y,H-333},{356,356,26},Beacon|Round);
            }
            if(Design==3)
            {
                for(int I=-1;I<=1;++I)Shape({X+I*192.,Y,H*.5},{107,397,H},I?Hull:Deck);
                Shape({X,Y,391},{578,420,28},Beacon);
            }
        }
        MapKind=0;
        if(!Main)return;
        Polar.Doors.Add(Port({-Bay,D+64.,0},90.));
        // Only the main hall gets the overhead exchanger and drain runs.
        // Keep the player capsule and the six crossing lanes untouched.
        // These parts reuse the authored trim and are never physics bodies.
        for(int WallSide:{-1,1})
        {
            const double S=double(WallSide),WallY=S*(D-4.);
            for(int Range:{-1,1})
            {
                // A vented cassette below the clerestory catches the rim light.
                // Stay above the lower glazing even on the windowed variants.
                const double X=Range*1335.;
                const double Z=491.+Family*21.;
                Shape({X,WallY,Z},{1280.,16.,238.},Steel|Distant);
                Shape({X,S*(D-17.),Z},{1262.,14.,207.},Panel|Distant);
                Shape({X,S*(D-26.),Z-103.},{1300.,29.,11.},Stripe|Distant);
                Shape({X,S*(D-28.),Z+104.},{1300.,34.,14.},Enamel|Distant);
                for(int Rib=-3;Rib<=3;++Rib)
                {
                    const double U=X+Rib*191.;
                    Shape({U,S*(D-32.),Z},{16.,27.,192.},Steel|Distant);
                    Shape({U+42.,S*(D-28.),Z+56.},{53.,13.,18.},Hull|Distant);
                    if((Rib+Family+4)%3==0)
                        Shape({U+42.,S*(D-39.),Z+56.},{34.,9.,5.},Beacon|Distant);
                }
                for(int L=0;L<4;++L)
                    Shape({X,S*(D-26.),Z-74.+L*24.},{1188.,13.,9.},Carbon|Distant);
                // Skirting and kick plates stop short of the active aperture.
                Shape({X,S*(D-5.),35.},{1432.,15.,68.},Panel|Distant);
                Shape({X,S*(D-16.),64.},{1432.,9.,5.},Inlay|Distant);
                for(int Rib=0;Rib<5;++Rib)
                    Shape({X-587.+Rib*293.,S*(D-13.),32.},{15.,11.,50.},Steel|Distant);
                // Repeated drain slots and dark gaskets give the floor a scale.
                const double Y=S*1325.;
                Shape({X,Y,2.78},{1152.,54.,.16},Carbon|Distant);
                for(int Cut=-9;Cut<=9;++Cut)
                    Shape({X+Cut*59.,Y,2.98},{44.,47.,.15},Steel|Distant,FRotator(0,S*7.,0));
                for(int J:{-1,1})
                    Shape({X,Y+J*33.,2.89},{1157.,6.,.12},Inlay|Distant);
            }
            // Insulated overhead feed, banded couplings and hanging service lamps.
            for(int P=0;P<2;++P)
            {
                const double Y=S*(451.+P*64.),Z=H-265.+P*57.;
                Shape({0,Y,Z},{W*2.-103.,38.,38.},(P?Hull:Steel)|Distant);
                for(int Tie=-4;Tie<=4;++Tie)
                {
                    const double X=Tie*827.;
                    Shape({X,Y,Z},{23.,53.,53.},(Tie%2?Stripe:Enamel)|Distant);
                    Shape({X+21.,Y,Z},{8.,48.,48.},Carbon|Distant);
                }
            }
            for(int Tie=-2;Tie<=2;++Tie)
            {
                const double X=Tie*1384.;
                Shape({X,S*480.,H-130.},{11.,19.,242.},Steel|Distant);
                Shape({X,S*480.,H-297.},{29.,157.,19.},Deck|Distant);
                Shape({X,S*474.,H-321.},{377.,72.,33.},Steel|Distant);
                Shape({X,S*474.,H-342.},{325.,48.,9.},Lamp|Distant);
                for(int K:{-1,1})Shape({X+K*161.,S*474.,H-324.},{16.,84.,38.},Stripe|Distant);
            }
            // A common boxed H over the heater lets players read both
            // stations from the center aisle even during the cold front.
            const double SignX=WallSide>0?461.:-Bay+461.;
            const double Y=S*(D-31.),SignZ=S>0.?454.:226.;
            Shape({SignX,Y,SignZ},{191.,34.,189.},Carbon|Distant);
            Shape({SignX,Y-S*21.,SignZ},{176.,11.,173.},Hull|Distant);
            for(int J:{-1,1})
            {
                Shape({SignX+J*35.,Y-S*30.,SignZ},{16.,7.,99.},Lamp|Distant);
                Shape({SignX+J*83.,Y-S*32.,SignZ},{6.,8.,164.},Inlay|Distant);
                Shape({SignX,Y-S*32.,SignZ+J*80.},{161.,8.,6.},Stripe|Distant);
            }
            Shape({SignX,Y-S*31.,SignZ},{63.,6.,15.},Lamp|Distant);
        }
        // A single archive bay. Angled illuminated hangers frame each of
        // the sixteen recovered machines without masking the moving object.
        for(int S:{-1,1})
        {
            Shape({S*411.,-D+73.,281.},{32.,131.,309.},Steel|Distant);
            Shape({S*424.,-D+137.,284.},{25.,35.,271.},Hull|Distant);
            Shape({S*424.,-D+158.,277.},{8.,9.,208.},Beacon|Distant);
            Shape({S*472.,-D+20.,319.},{28.,51.,469.},Inlay|Distant);
            Shape({S*311.,-D+250.,74.},{104.,16.,91.},Panel|Distant);
            for(int I=0;I<4;++I)
                Shape({S*311.,-D+263.,46.+I*15.},{86.,12.,6.},Steel|Distant);
        }
        Shape({0,-D+248.,77.},{477.,26.,69.},Panel|Distant);
        for(int I=0;I<4;++I)
        {
            const double X=-152.+I*101.;
            Shape({X,-D+267.,77.},{78.,15.,31.},Hull|Distant);
            Shape({X,-D+278.,77.},{62.,9.,9.},I==Design?Beacon|Distant:Enamel|Distant);
        }
        // Two thermal stations. Stand next to the lamp, not in its collision
        // cylinder. Recharging here carries shelter out onto the ice.
        for(int S:{-1,1})
        {
            const double X=S>0?461.:-Bay+461.;
            const double Y=S*(D-165.);
            const FVector At(X,Y,0);
            Polar.Consoles.Add(Port(At,180.));
            Shape({X,Y,72},{96,96,144},Steel|Solid|TicketProxy);
            Shape({X,Y,2.97},{112,112,4},Panel);
            for(int J=-3;J<=3;++J)
                Shape({X-256.+20.*J*J,Y+S*J*49.,4.3},{87,12,.26},Lamp,FRotator(0,S*J*17.,0));
        }
        for(int S:{-1,1})
        {
            Shape({S*1726.,0,H-56},{136,3428,93},Steel);
            Shape({S*1726.,0,H-115},{83,2683,41},Inlay);
            for(int I=-2;I<=2;++I)
            {
                const double X=I*1380.+(I%2?Design*75.:0.);
                const double Y=S*1037.;
                const double Z=H+130;
                if(Family==0)
                {
                    // Mooring cranes and hanging guide lines.
                    Shape({X,Y,Z+394},{183,266,853},Hull);
                    Shape({X,Y-339.*S,Z+818},{129,1318,132},Stripe);
                    Shape({X,Y-905.*S,Z+638},{24,24,356},Steel|Round);
                    Shape({X,Y-905.*S,Z+448},{144,134,72},Lamp);
                }
                if(Family==1)
                {
                    // Antenna fence on an elevated drum.
                    const double Tall=1210.-133.*I*I;
                    Shape({X,Y,Z+211},{528,528,462},Steel|Round);
                    Shape({X,Y,Z+422},{556,556,61},Beacon|Round);
                    for(int J=-2;J<=2;++J)
                    {
                        Shape({X+J*92.,Y,Z+441.+(Tall-51.*J*J)*.5},{52,66,Tall-51.*J*J},Enamel|Round);
                        Shape({X+J*92.,Y,Z+441.+Tall-51.*J*J},{63,74,84},Beacon|Round);
                    }
                }
                if(Family==2)
                {
                    const double Lift=444.+(I+2)*141.;
                    Shape({X,Y,Z+Lift*.5},{576,553,Lift},Steel|Round);
                    for(int J=0;J<3;++J)
                        Shape({X,Y,Z+Lift-J*95},{608,580,38},J==1?Beacon:Hull|Round);
                    Shape({X,Y,Z+Lift+63},{529,548,146},Panel|Round);
                    Shape({X,Y,Z+Lift+143},{372,380,39},Lamp|Round);
                }
                if(Family==3)
                {
                    // Swept sail ribs over the research station.
                    const double Tall=374.+211.*(2-FMath::Abs(I));
                    Shape({X,Y,Z+Tall*.5},{173,218,Tall},Steel);
                    Shape({X,Y*.5,Z+Tall},{846,1711,111},Hull,FRotator(5.,0,21.*S));
                    Shape({X-338.,Y*.5,Z+Tall-23},{95,1755,135},Enamel,FRotator(5.,0,21.*S));
                    Shape({X,Y,Z+Tall-149},{191,233,78},Lamp);
                }
            }
        }
        if (Owner)
        {
            Accent({0,-1204,436},{1,.46f,.17f});
            Accent({1719,411,566},{.21f,.79f,1});
            Accent({-1719,-441,517},{1,.6f,.28f});
        }
    }
    void PolarLot(FVector C,double Yaw,bool Tall)
    {
        Frame(C,Yaw);
        for(int S:{-1,1})
        {
            const double X=297.*S,Y=391.*S;
            const double Z=Tall?228.:107.;
            Shape({X,Y,Z*.5},{610,351,Z},Hull|Solid);
            Shape({X,Y,Z-25},{617,364,21},Stripe);
            Shape({X,Y,Z+6},{626,370,14},Enamel);
            if(!Tall)continue;
            for(int J=-2;J<=2;++J)
            {
                const double D=312.+53.*S*J;
                const double A=X+J*112.;
                if(Polar.Family()==2)
                {
                    Shape({A,Y,Z+D*.5},{101,127,D},Carbon|Round);
                    Shape({A,Y,Z+D},{112,139,41},Beacon|Round);
                }
                else
                {
                    Shape({A,Y,Z+D*.5},{102,165,D},J%2?Frond:Leaf,FRotator(J*8.,0,0));
                    Shape({A+J*12.,Y,Z+D},{106,169,16},Enamel);
                }
            }
        }
    }

    void PolarLayout()
    {
        static constexpr const char* Belts[Whitecap::Total][9]={
            {"tYFKYTLD.","NXTG...XC","t@L....LY","TtNFgh@NY","NTYXS>hXN","A..JIXR@Y","X@CL.X.Yt","tFLT.XLXL","D.XtW..Lt"},
            {"tXLXXKTLt","-ZG...ggg","@.....LXT","Y.YNXY@ht","D.LgS>-RX","YBhtIJL.Y","t.g@.Y@RX","X.tT.TF.t","TLLLCC-NY"},
            {"CCYKYE..C","XCR@CTX-L","hC.G...D.","LNC....@F","D.YYS>gT-","gYCJINA..","N@FC.@YtT","LTTF.Cggt","FhL-LCLLL"},
            {"YLX@KC@Rg","YhCCtth.Y","LLG...Lgt","XC....YRT","LtTXS>-.Z","BF-CIJtg.",".C-T.tLL.",".LY@.ghC@","Y-YXgD.gX"},
            {"-X@KY@XtF","LhtG...TL","tXC....-N","hhTLCTtLY","RYTCS>Lg-",".NTJI-A..","LhD..g-CL","t@-T.tW..","YhXLD.h@-"},
            {"NC-ChNT@F","TtG...KCR","RL....tt.",".@CNXCLLF","tCggS>Chh","LZD.IJCLX","N.CN.tLLB","t.tX.YhT.","FLg@NX@g."},
            {"E..-TY@gY","LKFTLXCRL","LNTG....Y","@FY....gC","tgYLS>XYT","D.CJIX@tL","hhCL.YFhC","XD.h.Lhhg","X@A..NhCg"},
            {"BTY@CXgXF",".gLCh@KLF",".RG...TgR","T.....Yg.","D.XgS>-Z-","LLNhIJC.X","T-h@.LL.L","tTCC.X@CC","L-XCtXYN-"},
            {"XLNLTNT@T","XX@G...LK","X-R....Yh","Xg.NCLCXL","tD.XS>T-X","N@LJILD.N","NCYC.hX@X","CLhX.A..Y","CTW..FCYT"},
            {"KgY@CD.tC","LtG...@tY","ZX....FYL",".N-hYXXTC",".NhRS>TCL","-@X.IJT@B","XLtL.YRC.","XhXN.Y.g.","CCYhgLXLL"},
            {"C@XE..KY@","LTD.XLCTX","FTFG...L-","CLT....Tt","XY-YS>YgF","L@CJIA..X","TND..XL-X","RCLL.@N-X",".XCgYFTXC"},
            {"@CLD.KY@F","YFtYXTTLC","tTG...XZX","BY....C.T",".gRLS>h.-",".Y.-IJttt","CTR@.CYLC","XX.h.-tL@","C-hL-XLLY"},
            {"TCD.Kt@LT","LNYG...CC","tYT....TL","tX@XXTttL","CtCtS>TgC","RhYJITLXT",".@XC.A..C","YD.L.ghYL","CLtW..X@X"},
            {"RtL@XLFKC",".TG...-CX","tL....gXC","gCT-tgL@R","-XXYS>YX.","ZCLBIJXFt",".D...LC@Y",".CX..CCCt","L@CCNL-Xg"},
            {"XtXFE..@t","XLKCCD.XL","LY@G...-L","XCT....-L","CYCYS>RYC","--YJIT.TN","YA...C@YC","X@LX.LNhC","hYD.LNNFY"},
            {"FgCKY@D.L","L@TCFNLFC","LLG...CZR","TC....Y..","CBCFS>F.T","T.XXIJYC-","T.tC.TLY@","CYT@.Rt-L","NLYtY.NCT"}
        };
        Polar.Id=District-Whitecap::First;
        bool Bank=false;
        const int Flip=Random.RandRange(0,1)?1:-1;
        Iceway({0,1110.*Flip,0},90.*Flip);
        for(int Row=0;Row<9;++Row)
        for(int Col=0;Col<9;++Col)
        {
            const char Tile=Belts[Polar.Id][Row][Col];
            const FVector C((Col-4)*2000.,(Row-4)*2000.*Flip,0);
            const double Heading=90.*Random.RandRange(0,3);
            const int Lot=Col+9*Row;
            switch(Tile)
            {
            case 'G':Hangar(C+FVector(3000,1000.*Flip,0),Flip>0?0.:180.,true);break;
            case 'A':Hangar(C+FVector(2000,0,0),0.,false);break;
            case 'B':Hangar(C+FVector(0,2000.*Flip,0),90.,false);break;
            case 'E':Iceway(C+FVector(-571.,0,0),0);break;
            case 'W':Iceway(C+FVector(4571.,0,0),180.);break;
            case 'Z':Iceway(C+FVector(0,-571.*Flip,0),90.*Flip);break;
            case 'J':case 'K':PolarMotor(C,Tile=='J');break;
            case 'D':Overlook(C+FVector(1000,0,0),0,Lot,false);break;
            case 'R':Overlook(C+FVector(0,1000.*Flip,0),90,Lot,false);break;
            case '@':Rally(C,Heading);break;
            case 'L':SideRoom(C,Heading,Lot);break;
            case 'X':case 'Y':Street(C,Tile=='X'?0.:90.,true);break;
            case 'h':case 'g':Infrastructure(C,Heading,Polar.Family()==1?'I':Polar.Family()==3?'Q':'R');break;
            case 'N':ServiceStreet(C,Heading);break;
            case 'F':Battery(C,Heading);break;
            case 'T':case 't':PolarLot(C,Heading,Tile=='T');break;
            case 'C':if(!Bank){Vault(C,Heading);Bank=true;break;}
                Frame(C+FVector(Random.RandRange(-119,119),Random.RandRange(-119,119),0),Heading);
                Cover(Random.RandRange(0,3));break;
            case '-':Frame(C,Heading);Cover(2);break;
            default:break;
            }
        }
        ObjectiveSites();
    }
