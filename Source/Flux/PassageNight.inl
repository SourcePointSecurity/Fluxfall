    void Night()
    {
        Deck(-9,-3,-8,8,true);
        const double South=V==1?-4608.:-5632.,Middle=V==2?512.:1536.;
        Ramp({-1024,South,0},180.);
        Ramp({-1024,Middle,0},180.);
        Ramp({-1024,6656,0},180.);
        Fence(-9216,0,true,16384.,512.,0.,false);
        Fence(-4096,-8192,false,10240.,512.,90.);
        Fence(-4096,8192,false,10240.,512.,-90.);
        Fence(5120,-6144,false,8192.,0.,90.);
        Fence(5120,5120,false,8192.,0.,-90.);
        Fence(9216,-512,true,11264.,0.,180.);
        Gate(-8192.,8192.);
        for(int I=-3;I<9;++I){
            for(int J=I<1?-8:-6;J<(I<1?8:5);++J)
                Place(P::Tile,{512.+I*1024.,512.+J*1024.,1.3},90.*(I%4));
        }
        // The old delivery tunnel is still walkable. Two shuttered stores
        // leave passages on the south and north. The bright fishmonger's
        // mural can also be seen from the upper landing across the lane.
        Block(-6144.,-5410.,0.,6048.,5564.,451.,Steel);
        Block(-6144.,6840.,0.,6048.,2704.,451.,Steel);
        Block(-8540.,1560.,0.,1352.,8288.,451.,Steel);
        Block(-4850.,1010.,0.,3450.,2628.,451.,Steel);
        WallAlong(-5528.,-2336.,0.,4800.,90.,399.);
        WallAlong(-5544.,5190.,0.,4800.,-90.,399.);
        WallAlong(-7842.,1100.,0.,7670.,0.,410.);
        WallAlong(-4830.,-344.,0.,3500.,-90.,405.);
        WallAlong(-4830.,2480.,0.,3500.,90.,405.);
        StripeRow(-7240.,-1460.,0.,5,0.);
        StripeRow(-7240.,3690.,0.,5,0.);
        for(int J=0;J<4;++J){
            const double X=-3550.-J*871.;
            for(int I:{-1,1}){
                const double B=I>0?2548.:-413.;
                Place(P::Window,{X,B,57.},I>0?90.:-90.,.27,.71,.54);
                Place(P::Sign,{X,B+I*23.,291.},I>0?90.:-90.,.49,.52,.35);
                Place(P::Lamp,{X+394.,B+I*31.,224.},I>0?90.:-90.,.47,.49,.47);
            }
        }
        Kit.Lamps.Add({-4610.,-1230.,259.});Kit.Lamps.Add({-7280.,940.,268.});
        Kit.Lamps.Add({-6150.,3590.,224.});
        Place(P::Crest,{-7660.,1140.,154.},0.,.38,.38,.38);
        // Three ramps give the roof circuit far and near routes. The fins
        // at street level identify both hidden entrances in silhouette.
        // Small illuminated tiles lead around the service corner into
        // a cut-through. Stay above the capsule while filling the soffit.
        for(int J=0;J<5;++J){
            Y.Shape({-7210.,-1760.+J*1540.,339.},{703.,41.,23.},Beacon);
            Y.Shape({-7520.,-1760.+J*1540.,380.},{76.,77.,131.},Steel);
            Place(P::Frieze,{-7731.,-1540.+J*1350.,162.},0.,.37,.91,.48);
        }
        for(int Side:{-1,1}){
            const double B=Side==1?1860.:92.;
            Place(P::Frieze,{-6578.,B,273.},180.,.29,.72,.29);
        }
        for(double B:{-7580.,V==1?-5730.:-4750.,-3750.,-2820.,V==2?1510.:541.,2410.,5610.,7730.}){
            Block(-3080.,B,512.,74.,606.,101.,Steel);
            for(int J=-1;J<=1;++J)Place(P::Rail,{-3080.,B+195.*J,512.},90.,.78,1.,1.);
        }
        for(double B:{-7150.,-4210.,870.,3730.,6140.})
            Place(P::Trace,{-113.,B,3.1},90.,.9,1.,1.);
        StripeRow(-8170,-3584,512.,6,0.);
        StripeRow(-4080,-2190,512.,8,90.);
        // A rooftop alley between air handlers. Changing which shop is
        // open alters the skyline and angle of approach to the north rim.
        Cabin(-7970.,-6500.,512.,0.);
        Cabin(-5880.,-813.,512.,-90.);
        Cabin(-8300.,4180.,512.,0.);
        Cabin(-5960.,7210.,512.,-90.);
        Booth(-6950.,-5080.,512.,90.);
        Booth(-5210.,2660.,512.,180.);
        Barrier(-7320.,-1900.,512.,90.);
        Barrier(-6170.,4560.,512.,0.);
        TreeAt(-8390.,5660.,512.,45.);
        Crate(-5550.,-5070.,512.);
        TreeAt(-8520.,-970.,512.,15.);
        if(V==0){Booth(-6950.,640.,512.,90.);Crate(-6330.,-7110.,512.);}
        if(V==1){Barrier(-7030.,-4280.,512.,90.);Booth(-6390.,1360.,512.,0.);}
        if(V==2){Crate(-5800.,1250.,512.,90.);Booth(-4520.,-7240.,512.,0.);}
        Kit.Study=FVector(-5150.,-2310.,512.);
        Place(P::Bus,Kit.Study,78.*V);
        // Only cosmetic vehicles use the suspended violet rail. The
        // player and combatants never share its volume.
        Platform(-7530.,7430.,512.,-90.);
        Kit.Left={-4900,-8770,2800};
        Kit.Right={-4900,8750,2800};
        Haul();
        for(int I=0;I<6;++I){
            const double B=-7260.+I*2650.;
            Place(P::Span,{-1960.,B,1613.},0.,2.23,1.,1.);
            Place(P::Span,{91.,B,1613.},0.,1.86,1.,1.);
            Y.Shape({853.,B,1311.},{145.,155.,978.},Steel);
            Y.Shape({853.,B,1748.},{226.,205.,68.},Stripe);
            Y.Shape({568.,B,1477.},{650.,111.,89.},Steel,FRotator(-29.,0,0));
            if(I%2==1)Place(P::Roofline,{-1340.,B,1767.},-90.,.79,.92,.87);
            Place(P::Flag,{-1340.,B,1600.},-90.);
            Motor(P::Flap,{-1300.,B-59.,1530.},-90.);
            Place(P::Sign,{-2240.,B-44.,1660.},-90.,.8,.82,.81);
            if(I%2==0)Kit.Lamps.Add({-859.,B+120.,830.});
        }
        for(double B:{-7310.,-4150.,2540.,5560.}){
            const auto Where=FVector(807.,B,130.);
            Place(P::Window,Where,180.);
            Place(P::Frieze,Where+FVector(0,0,772.),180.,.67,1.41,.71);
            Place(P::Sign,Where+FVector(0,0,364.),180.);
        }
        // Long-range roof court. Cover moves forward and back between
        // visits. No unmarked solids in the central square.
        Pediment(8070.,-4900.,0.,180.);
        Platform(7670.,4200.,0.,-90.);
        Cabin(3520.,4270.,0.,-90.);
        Cabin(3310.,-5280.,0.,90.);
        Plinth(3220.,-2760.,0.);
        Plinth(3200.,1930.,0.);
        Plinth(7430.,2040.,0.);
        Plinth(7030.,-3340.,0.);
        for(int I=0;I<3;++I){
            Place(P::Span,{3600.+I*1950.,1930.,670.},0.,1.99,.88,.81);
            Place(P::Span,{3600.+I*1950.,-2760.,670.},0.,1.99,.88,.81);
        }
        Crate(4270.,-2360.,0.,90.);
        if(V==0){Barrier(2210.,-2280.,0.,0.);Barrier(6430.,3070.,0.,90.);}
        if(V==1){Booth(2490.,1410.,0.,90.);Barrier(5570.,-3750.,0.,90.);}
        if(V==2){Crate(7310.,-2170.,0.);Barrier(4000.,1460.,0.,90.);}
        for(int J=0;J<13;++J){
            const double B=-5400.+J*825.;
            Place(P::Wall,{9110.,B,0.},180.,.87,.811,1.4);
            Place(P::Sign,{9020.,B,445.},180.,1.,.71,.87);
            if(J%3==0)Place(P::Lamp,{8870.,B,87.},180.);
        }
        for(int I=0;I<4;++I){
            const double B=-4560.+2350.*I;
            Place(P::Roofline,{9100.,B,1011.},180.,.83,.99,.98);
        }
        for(int I=0;I<26;++I){
            const double B=360.*I/26.;
            const auto Q=FRotator(0,B,0).Quaternion();
            Place(P::Range,Q.RotateVector({21600.,1450.,-2340.}),B+168.,4.36,4.92,6.2+I%5);
            Place(P::Needle,Q.RotateVector({17450.+1570.*(I%4),0,-1470.}),B+180.,3.2,3.42,5.14+I%7);
            Place(P::Skirt,Q.RotateVector({14450.,1110.,-1220.}),B+172.,3.2,4.8,3.);
        }
        for(int I=0;I<9;++I){
            const double B=-8610.+2160.*I;
            for(int Side:{-1,1}){
                const double X=Side*11010.;
                const double Face=Side>0?180.:0.;
                Place(P::Cliff,{X,B,-1200.},Face,1.47,1.71,4.+((I+Side)%3)*.59);
                Place(P::Horizon,{X-850.*Side,B,1180.},Face,1.7,1.7,1.5);
                Place(P::Sign,{X-870.*Side,B,2010.},Face,1.49,1.74,1.63);
                Place(P::Stone,{B,X,-1550.},-90.*Side,2.59,3.11,7.13);
                Place(P::Shrub,{B,Side*9450.,-260.},-90.*Side,1.65,2.31,3.2);
            }
        }
    }
