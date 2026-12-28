    void Peak()
    {
        Deck(-1,8,-8,0);
        Deck(-3,8,0,8);
        const double South=V==2?-5632.:-6656.,North=V==1?-1536.:-2560.;
        Ramp({-3072,South,0},0.);
        Ramp({-3072,North,0},0.);
        Fence(-9216,-4096,true,8192.,0.,0.);
        Fence(-512,-8192,false,17408.,0.,90.);
        Fence(8192,0,true,16384.,512.,180.);
        Fence(-3072,4096,true,8192.,512.,0.);
        Fence(2560,8192,false,11264.,512.,-90.);
        Gate(-9216.,8192.);
        // A downhill view into the empty tram exchange, with the second
        // centreline station silhouetted high above the direct approach.
        for(int J=0;J<8;++J)for(int I=0;I<8;++I)
            Place(P::Tile,{-8704.+1024.*I,-7680.+1024.*J,1.4},90.*((I+J)%4));
        StripeRow(-8490,-4608,0,7,0.);
        StripeRow(2560,-4060,512,5,90.);
        for(int I=0;I<6;++I){
            Place(P::Wall,{-1040.,-7550.+I*1380.,0},180.,.79,1.36,.671);
        }
        // First court. The travellers' inn and a pair of stables leave
        // long flanks behind the left side and a tighter riverside cut.
        Cabin(-7400,-6650,0,90.);
        Cabin(-6460,-1980,0,-90.);
        Cabin(-4720,-2090,0,0.);
        Booth(-5180.,-3580.,0,-90.);
        Crate(-8430,-2370,0,0);
        TreeAt(-8550,-7310,0,21.);
        TreeAt(-5920,-6600,0,117.);
        TreeAt(-7930,-3310,0,65.);
        Barrier(-5540,-5630,0,90.);
        Barrier(-8100,-540.,0,90.);
        if(V==0)Booth(-3620.,-7360.,0,90.);
        if(V==1)Cabin(-4550.,-7720.,0,90.);
        if(V==2)Booth(-4500.,-3360.,0,0.);
        for(int I=0;I<9;++I){
            Place(P::Skirt,{-1280.,-7670.+I*900.,-56.},180.,.72,.95,.43);
            if(I==1||I==6)continue;
            Place(P::Shrub,{-9170.,-7240.+I*860.,4.},I*45.,.73,.61,.64);
        }
        // Two real descents back to the lower platforms. Short openings
        // in the fence are deliberate walk-offs with wide landings.
        for(double B:{-7760.,V==2?-6800.:-5650.,-3670.,V==1?-2540.:-1390.,-570.}){
            Block(-1015.,B,512.,67.,703.,104.,Bark);
            for(int J=-1;J<=1;++J)Place(P::Rail,{-1015.,B+J*232.,512.},90.,.912,1.,1.);
            Place(P::Post,{-1015.,B-344.,512.});
        }
        // The cable rides above a staffed platform, fully outside play.
        Platform(4660,-7290,512.,90.);
        Kit.Left={-10380,-6910,3140};
        Kit.Right={8950,-6910,3420};
        Haul();
        Cabin(7410,-4608,512.,180.);
        Cabin(4420,V==1?-742.:-959.,512.,-90.);
        Booth(350,-1210,512.,-90.);
        Booth(4540,-4720,512.,180.);
        TreeAt(2020,-7620,512.,198.);
        TreeAt(1240,-3250,512.,130.);
        TreeAt(6630,-960,512.,74.);
        Crate(5190,-2260,512.,90.);
        for(int J=0;J<4;++J){
            const double X=1670.+1260.*J;
            Y.Shape({X,-193.,1640.},{131,213,551},Bark);
            Place(P::Flag,{X,-248.,1860.},-90.);
            Motor(P::Flap,{X,-301.,1780.},-90.);
        }
        if(V==0){Barrier(3990,-3190,512.,90.);Seat(6680,-6480,512.,0.);}
        if(V==1){Barrier(5510,-4960,512.,0.);Crate(1370,-5670,512.,0.);}
        if(V==2){Booth(5480,-3420,512.,90.);Seat(1560,-5490,512.,90.);}
        Kit.Study={1200,-5480,512.};
        Place(P::Bus,Kit.Study,180.);
        // Snow watch at the northern edge of the plateau. The halo of
        // bells stands behind the fight, framed by two cable spans.
        Pediment(4970,7450,512.,-90.);
        Platform(-2240,5940,512.,0.);
        Cabin(-2100,2980,512.,0.);
        Cabin(7330,5860,512.,180.);
        for(int J=0;J<6;++J){
            const double B=832.+1320.*J;
            if(J!=2&&J!=4)TreeAt(7950.,B,512.,J*66.);
            if(J!=4&&J!=3)Place(P::Stone,{-2800.,B,512.},J*43.,.76,.68,.48);
        }
        TreeAt(-1670.,7360.,512.,11.);
        Crate(890.,1760.,512.);
        Crate(4380.,1550.,512.,90.);
        Barrier(-640.,4610.,512.,0.);
        Barrier(5800.,3870.,512.,0.);
        if(V==0){Barrier(5880.,5960.,512.,90.);Seat(750.,6630.,512.,90.);}
        else if(V==1){Booth(-720.,6230.,512.,0.);Booth(5770.,2260.,512.,90.);}
        else {Barrier(3960.,2590.,512.,90.);Barrier(-410.,2390.,512.,90.);}
        // A full mountain horizon, with a cloud shelf far below.
        for(int J=0;J<28;++J){
            const double Angle=J*360./28.;
            const auto Q=FRotator(0,Angle,0).Quaternion();
            const auto At=Q.RotateVector({18800.+(J%5)*1180.,0,-2020});
            Place(P::Range,At,Angle+169.,4.1+J%2,5.4,6.5+J%5);
            Place(P::Needle,Q.RotateVector({15500.+J%4*680.,1350.,-1640.}),Angle+94.,2.6,3.7,3.3+J%4);
            Place(P::Skirt,Q.RotateVector({13980.,120.,-1160.}),Angle+150.,5.6,5.36,1.21);
        }
        for(int I=0;I<14;++I){
            const double X=-10500.+1640.*I;
            Place(P::Cliff,{X,-11600.,-1965.},90.,2.,2.36,2.2+I%4*.09);
            Place(P::Horizon,{X,9360.+(I%2)*720.,-525.},I*17.,1.44,1.4,1.4+I%3*.61);
            Place(P::Horizon,{-10960.,X,-760.},I*42.,1.8,1.7,1.7+I%2*.83);
        }
        for(int J=0;J<7;++J){
            const double B=-7480.+J*2340.;
            Place(P::Cliff,{10550.,B,-2150.},180.,1.5,1.88,2.33+J%3*.61);
            Place(P::Horizon,{10171.,B+138.,-110.},J*82.,1.76,1.52,2.+J%2*.49);
            if(J%2==1){
                Place(P::House,{11450.,B,480.},180.,1.48,1.48,1.48);
                Place(P::Roof,{11450.,B,1879.},180.,1.48,1.48,1.48);
            }
        }
        for(int J=0;J<8;++J){
            const double X=-8910.+J*2360.;
            const double Foot=J==2||J==6?533.:J%2? -270.:-131.;
            const double Size=.82+(J%3)*.16;
            const double Aim=90.+(J%2?13.:-9.);
            Place(P::House,{X,-12100.,Foot},Aim,Size,Size,Size);
            Place(P::Roof,{X,-12100.,Foot+944.*Size},Aim,Size,Size,Size);
            if(J==2||J==6)Place(P::Roofline,{X,-12100.,Foot+1313.*Size},Aim,.63,.61,.69);
            if(J!=3)Place(P::Horizon,{X-845.,-11330.,Foot-68.},J*72.,1.42,1.61,1.75+J%3*.42);
        }
    }
