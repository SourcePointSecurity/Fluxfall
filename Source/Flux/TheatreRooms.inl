    // ACT I. Battered concert posters and twin box offices frame the
    // first sightline from the jetty. Twin wing doors admit a long flank.
    const int Cut=P.Variant;
    auto Furniture=[&](T::EKit K,double X,double V,double Z,double Yaw,double D,double W,double H){
        const bool Side=Yaw==90.||Yaw==-90.;
        Wall(X,V,Z,Side?W:D,Side?D:W,H,Steel|TicketProxy);
        Kit(K,{X,V,Z},Yaw);
    };
    // Keep the view through the entrance, to the prompter's circle.
    for(int S:{-1,1}){
        const double D=-5120.+S*1020.;
        Wall(-7660,D,0,354,904,1840,Hull);
        Wall(-7660,-5120.+S*3500.,0,354,2130,1840,Hull);
        Wall(-7660,-5120.+S*1960.,564,354,1030,1276,Panel);
        Kit(T::Entrance,{-7850,-5120.+S*1960.,0},180.);
        Furniture(T::Kiosk,-7060,D,0,0,536,598,434);
        Furniture(T::Bench,-5830,-5120.+S*1070.,0,90.,116,584,119);
        Furniture(T::Stand,-4420,-5120.+S*1310.,0,-90.*S,398,516,272);
        Furniture(T::Box,-3420,-5120.+S*2030.,0,0,304,408,159);
        Kit(T::Pilaster,{-7845,D,0},180.);
        Wall(-7910,-5120.+S*711.,0,256,260,860,TicketProxy|Panel);
        for(int J=0;J<4;++J)Kit(T::Corbel,{-7792,D+J*141.-209.,1022.},180.);
    }
    Wall(-7660,-5120,842,354,1280,998,Hull);
    Kit(T::Marquee,{-7910,-5120,0},180.);
    // The boards above the water are solid and dry. The lagoon is
    // visible from the rails, outside the player route.
    for(int S:{-1,1}){
        const double A=S<0?-9220.:-880.;
        Wall(-8950,A,0,2250,135,92,Steel);
        for(int J=0;J<8;++J)Kit(T::Rail,{-9880.+J*256.,A,0});
        Kit(T::Ship,{-8840,A+S*440.,-100.},S>0?0.:180.);
        for(int J=0;J<3;++J){
            const double X=-7920.-850.*J;
            Kit(T::Pier,{X,A,0.});Kit(T::Buoy,{X,A+S*131.,-33.});
        }
        const double N=-5120.+S*1630.;
        Furniture(T::Pier,-9320,N,0,0,148,148,378);
        Furniture(T::Pier,-8280,N,0,0,148,148,378);
        Kit(T::Cord,{-8800,N,213.},0.,1.06,1.,1.);
    }
    Wall(-9950,-5120,0,130,8580,103,Panel);
    for(int J=0;J<32;++J)Kit(T::Rail,{-9950,-9090.+J*256.,0},90.);
    for(int J=0;J<8;++J)Kit(T::Finial,{-9950,-8834.+J*1024.,0},90.);
    for(int J=0;J<12;++J){
        const double V=-9340.+J*774.;
        Boxed({-8910,V,.65},{2120,17,.75},Bark);
        for(int K=0;K<6;++K)Boxed({-8910,V+K*128.,1.3},{2120,4,.8},Steel);
    }
    // Removable touring crates occupy one approach each performance.
    if(Cut==1){
        Furniture(T::Box,-5640,-2590,0,90,304,408,159);
        Furniture(T::Bench,-5010,-7600,0,90,116,584,119);
    }else if(Cut==2){
        Furniture(T::Box,-6480,-2040,0,0,304,408,159);
        Furniture(T::Box,-5220,-8140,0,0,304,408,159);
    }else{
        Furniture(T::Stand,-5100,-8580,0,90,398,516,272);
        Furniture(T::Box,-4720,-1880,0,0,304,408,159);
    }

    // ACT II. Two routes through angled banks of face stations. The
    // scissor room and the crimson wardrobe exchange which side is open.
    auto Screen=[&](double X,double Lo,double Hi,int Side){
        Wall(X,(Lo+Hi)*.5,512.,185,Hi-Lo,755,Hull);
        for(int I=0;I<3;++I)Kit(T::Partition,{X,(Lo+Hi)*.5,512.+238*I},0.,1.,(Hi-Lo)/1000.,1.);
        const int N=int((Hi-Lo)/756.);
        for(int I=0;I<N;++I){
            const double V=Lo+(I+.5)*(Hi-Lo)/N;
            // Framed disguises on the entry side, illuminated lesser mirrors
            // at hand height on the far side, projecting just 30 cm at eye level.
            if(Side==1){
                Kit(T::Mirror,{X+106.,V,574.},0.,.37,1.,1.);
                Kit(T::Roll,{X+106.,V,929.},0.,.53,.49,.36);
            }else{
                if(I%2==0)Kit(T::Mask,{X-108.,V,697.},180.,.76,.91,.92);
                else Kit(T::Relief,{X-109.,V,894.},180.,.59,.88,.88);
                Kit(T::Moulding,{X-110.,V,542.},180.,.32,.71,.47);
            }
        }
        Kit(T::Pilaster,{X,Lo+80.,512},-90.,.84,.84,.66);
        Kit(T::Pilaster,{X,Hi-80.,512},90.,.84,.84,.66);
    };
    Screen(2140,-6730,-4240,-1);
    Screen(3950,-9180,-6040,1);
    Screen(6200,-5740,-2770,-1);
    if(Cut==0)Screen(6770,-9140,-6930,1);
    if(Cut==1)Screen(5780,-9180,-7160,-1);
    if(Cut==2)Screen(6970,-7640,-6190,1);
    Furniture(T::Vanity,2710,-4910,512,0,182,622,280);
    Furniture(T::Wardrobe,1010,-6870,512,90,272,577,445);
    Furniture(T::Rack,4980,-6280,512,90,182,824,238);
    Furniture(T::Box,3450,-3350+(Cut==2?-750:0),512,0,304,408,159);
    Furniture(T::Bench,8160,-6610,512,0,116,584,119);
    Furniture(T::Wardrobe,8060,-9110+244,512,90,272,577,445);
    Furniture(T::Vanity,8840,-5060,512,180,182,622,280);
    Furniture(T::Rack,750,-2960,512,-90,182,824,238);
    Furniture(T::Box,4340,-3670,512,0,304,408,159);
    for(int J=0;J<4;++J){
        const double X=1010.+J*2140.;
        G.Banners.Emplace(FRotator(0,J%2?0.:180.,0).Quaternion(),FVector(X,-7470.,1510.),FVector(1.,1.,1.));
        Boxed({X,-5880,1550},{97,6580,119},Bark);
        G.Lanterns.Add({X,-7050,1110});
    }
    Wall(4608,-5760,1632,9520,7020,86,Steel);
    for(int I=0;I<8;++I)Kit(T::Vault,{550.+I*1152.,-5770,1464},90.,1.,1.1,1.);
    // Shelves full of spare faces point toward the manager's trunk.
    for(int J=0;J<3;++J)Kit(T::Mask,{2420.+J*421.,-9105,604},90.,.64,.64,.78);

    // ACT III. Fly bridges split around real open wells. The walkable
    // service galleries below return by the double flight on the east wall.
    for(double X:{2048.,7168.})for(double V:{3072.,6656.}){
        // Silver coaming below the catwalk, braced to the sides of the well.
        for(int S:{-1,1}){
            const double Left=X+S*914.;
            for(int J:{-1,1}){
                const double End=V+J*(V==3072.?914.:411.);
                Furniture(T::Support,Left,End,0,0,207,220,971);
            }
        }
    }
    for(int I=0;I<5;++I){
        Kit(T::Crawl,{640.+I*1670.,8500,0.},-90.);
        Kit(T::Pipe,{640.+I*1670.,140.,0.},90.);
    }
    Furniture(T::Rack,3450,1720,0,0,182,824,238);
    Furniture(T::Box,4850,6910,0,0,304,408,159);
    Furniture(T::Winch,5200,2880,0,0,498,438,541);
    for(int J=0;J<4;++J){
        const double D=1180.+2100.*J;
        Boxed({D,5240,6},{20,5000,6},Stripe);
        Boxed({D+33,5240,4},{24,5000,6},Steel);
        G.Lanterns.Add({D,5210,576});
    }
    Boxed({8704,631,4},{591,180,5},Stripe);
    for(int S:{-1,1}){
        Kit(T::Traction,{8704.+160.*S,620.,9.},90.,1.,.38,1.);
        Kit(T::Traction,{8040.,450.+185.*S,4.},0.,1.,.38,1.);
    }
    const double Car=Cut==1?3430.:4670.;
    Furniture(T::Winch,Car,2970,1024,0,498,438,541);
    Furniture(T::Winch,Cut==2?5650:4140,6510,1024,180,498,438,541);
    Furniture(T::Box,6620,1430,1024,0,304,408,159);
    Furniture(T::Box,1570,5680,1024,90,304,408,159);
    Furniture(T::Box,6760,7690,1024,90,304,408,159);
    for(int J=0;J<3;++J){
        const double V=1870.+J*2770.;
        Boxed({4630,V,2545},{9420,147,216},Bark);
        for(int S:{-1,1}){
            const double X=4860.+S*2950.;
            Kit(T::Rope,{X,V,1700});
            G.Drums.Emplace(FRotator(0,0,0).Quaternion(),FVector(X,V,2260),FVector(1.,1.,1.));
        }
    }
    // FINALE. The middle of the orchestra is the warden's hunting floor.
    // Dry side aisles let a player move between alcoves behind sight breaks.
    for(int S:{-1,1}){
        const double A=5120.+S*(Cut==1?2630.:2160.);
        const double B=5120.+S*(Cut==2?2690.:1970.);
        Furniture(T::Tribune,-2810,A,1024,0,348,1010,134);
        Furniture(T::Tribune,-6980,B,1024,180,348,1010,134);
        Furniture(T::Stand,-1140,5120.+S*1780.,1024,180,398,516,272);
        Furniture(T::Choir,-5970,5120.+S*3140.,1024,0,558,576,833);
        Furniture(T::Choir,-3310,5120.+S*3140.,1024,180,558,576,833);
    }
    Kit(T::Roundel,P.Boss+FVector(0,0,4));
    for(int J=0;J<16;++J){
        const auto R=FRotator(0,J*22.5,0).Quaternion();
        Kit(T::Score,P.Boss+R.RotateVector({2010.,0.,4.}),J*22.5);
    }
