    void Dig()
    {
        Deck(-8,0,0,8);
        Deck(0,9,-2,9);
        const double West=V==2?-5632.:-6656.,East=V==1?-1536.:-2560.;
        Ramp({West,-2048,0},90.);
        Ramp({East,-2048,0},90.);
        Fence(-8192,0,true,16384.,0.,0.);
        Fence(-4096,-8192,false,8192.,0.,90.);
        Fence(-4096,8192,false,8192.,512.,-90.);
        Fence(4608,-2048,false,9216.,512.,90.);
        Fence(4608,9216,false,9216.,512.,-90.);
        Fence(9216,3584,true,11264.,512.,180.);
        Gate(-8192.,9216.);
        // The exposed trench. A pair of arms of a half-buried
        // observatory point at the stairheads. Strata in the cut show
        // the old height of the sediment.
        StripeRow(-7440,-4608,0,6,0.);
        for(int J=0;J<8;++J){
            const double X=-7680.+J*1024.;
            Place(P::Wall,{X,-15.,0},-90.,.62,1.,.68);
            Place(P::Skirt,{X,-8080.,-62},90.,.71,.92,.41);
            for(int I=0;I<8;++I)
                Place(P::Tile,{X,-7680.+I*1024.,1.4},90.*(I%4));
        }
        for(double X:{-7860.,V==2?-6680.:-5650.,-3500.,V==1?-2580.:-1580.,-710.}){
            Block(X,18.,512.,682.,74.,125.,Bark);
            for(int J=-1;J<=1;++J)Place(P::Rail,{X+J*226.,0.,512.},0.,.89,1.,1.);
        }
        // Dig walls and excavators create an irregular, porous first
        // room. The secret sits behind the abandoned excavator's mast.
        Platform(-3800,-7240,0.,90.);
        Cabin(-6760,-6990,0.,90.);
        Plinth(-1690.,-5960.,0.);
        if(V!=1)Booth(-1130.,-1660.,0.,180.);
        else Place(P::Frieze,{-225.,-1560.,696.},180.,1.,1.59,1.37);
        Plinth(-4640.,-2100.,0.);
        Plinth(-4760.,-3380.,0.);
        Plinth(-4750.,-5800.,0.);
        Crate(-7150.,-3430.,0.,90.);
        Crate(-2840.,-7370.,0.,90.);
        Seat(-3740.,-3250.,0.,0.);
        TreeAt(-7360.,-5580.,0.,60.);
        TreeAt(-780.,-5540.,0.,207.);
        // Only one of the three excavations is working each visit.
        Kit.Study=V==0?FVector(-6060,-3210,0):V==1?FVector(-3390,-5600,0):FVector(-1370,-4550,0);
        Place(P::Bus,Kit.Study,73.*V);
        if(V==0){Barrier(-6140.,-2990.,0.,90.);Barrier(-3380.,-6000.,0.,0.);}
        if(V==1){Barrier(-3180.,-5770.,0.,0.);Booth(-1170.,-4330.,0.,90.);}
        if(V==2){Barrier(-920.,-4710.,0.,0.);Plinth(-5500.,-5630.,0.);}
        // The excavator hauls rough glass to an elevated reflecting well.
        Kit.Left={-3850,-8720,3120};
        Kit.Right={-3850,9670,3710};
        Haul();
        for(int J=0;J<3;++J){
            const double X=-7380.+3200.*J;
            Y.Shape({X,-7990.,563.},{131,165,1255},Bark);
            Place(P::Flag,{X,-7970.,1130.},90.);
            Motor(P::Flap,{X,-7900.,1060.},90.);
        }
        // Abandoned azimuth gauge aligned on the first receiver. Its
        // position on the dividing wall orients the player in the dig.
        Y.Shape({0,-4608.,1730.},{338.,1910.,736.},Hull);
        Place(P::Lintel,{0,-4608.,2086.},180.,1.51,1.95,1.54);
        Place(P::Roofline,{0,-4608.,2160.},180.,1.3,1.84,1.47);
        Place(P::Crest,{-226.,-4608.,1167.},180.,1.41,1.71,1.71);
        for(int I:{-1,1}){
            const double B=-4608.+I*863.;
            Place(P::Column,{-114.,B,524.},180.,.93,1.21,2.26);
            Place(P::Firepan,{-114.,B,2079.},180.);
            Place(P::Horizon,{-24.,B,2122.},180.,1.,.89,1.04);
        }
        // A second aperture in the old nave lets the player pass the
        // observatory from the north flank even when the vault is shut.
        StripeRow(-3790,3584,512.,4,0.);
        Plinth(-5770.,1340.,512.);
        Plinth(-3440.,2110.,512.);
        Plinth(-5790.,4160.,512.);
        Plinth(-3250.,4520.,512.);
        Cabin(-6780.,7380.,512.,-90.);
        Booth(-3580.,5840.,512.,-90.);
        Cabin(-1270.,7310.,512.,-90.);
        Platform(-4700.,900.,512.,90.);
        TreeAt(-6040.,5700.,512.,95.);
        if(V==0){Booth(-6990.,3450.,512.,0.);Crate(-1270.,1790.,512.);}
        else if(V==1){Barrier(-5290.,5110.,512.,90.);Crate(-7340.,1810.,512.);}
        else {Barrier(-5370.,4820.,512.);Seat(-2670.,6300.,512.,90.);}
        for(int J=0;J<4;++J){
            const double X=-7480.+1770.*J;
            Place(P::Span,{X,4000.,1980.},0.,1.79,1.31,1.16);
            Place(P::Roof,{X,5720.,2040.},90.,2.91,1.32,.45);
            for(double B:{4000.,7350.}){
                const auto Height=B>5000.?221.:292.;
                Y.Shape({X,B,1990.},{168,231,Height},Steel);
            }
            Place(P::Span,{X,7350.,1980.},0.,1.79,1.31,1.22);
            Place(P::Lamp,{X,4130.,1760.},90.);
        }
        for(double B:{4000.,7350.}){
            Place(P::Span,{-713.,B,1979.},0.,1.82,1.31,1.15);
            Y.Shape({-300.,B,1950.},{449,276,433},Hull);
            Y.Shape({-8195.,B,1239.},{231,293,1852},Hull);
        }
        Kit.Lamps.Add({-5080.,5440.,1330.});
        // Bronze astronomical court. High plunging sand falls lie outside
        // the ring, leaving a clean view of the entire guardian.
        Pediment(8140.,7870.,512.,180.);
        Cabin(3130.,8100.,512.,-90.);
        Cabin(3100.,-1040.,512.,90.);
        TreeAt(8360.,4820.,512.,5.);
        TreeAt(1360.,5780.,512.,26.);
        Booth(6870.,-1100.,512.,90.);
        for(int J=0;J<3;++J){
            Plinth(1540.+J*2430.,1190.,512.);
            Plinth(1860.+J*2380.,5870.,512.);
            Place(P::Span,{2520.+J*2430.,1190.,1198.},0.,2.46,.88,.97);
            Place(P::Span,{3080.+J*2380.,5870.,1198.},0.,2.41,.92,.93);
        }
        if(V==0){Barrier(3070.,2040.,512.,0.);Barrier(6890.,5210.,512.,90.);}
        if(V==1){Barrier(2040.,5100.,512.,90.);Crate(6950.,1950.,512.,90.);}
        if(V==2){Barrier(2670.,4920.,512.,0.);Barrier(7220.,1510.,512.,90.);}
        Kit.Lamps.Add({6810.,8380.,1550.});
        for(int J=0;J<24;++J){
            const double A=15.*J;
            const auto Q=FRotator(0,A,0).Quaternion();
            Place(P::Range,Q.RotateVector({21000.,0,-1250.}),A+180.,5.2,4.42,5.+J%3*2.);
            Place(P::Skirt,Q.RotateVector({13900.,330.,-380.}),A+193.,4.,5.4,2.3);
            if(J%4!=2)Place(P::Needle,Q.RotateVector({16100.+J%4*720.,0.,-480.}),A+180.,2.8,2.1,3.+J%4);
            Place(P::Cliff,Q.RotateVector({14400.,1560.,-1820.}),A+160.,2.2,2.7,3.+J%2*1.1);
        }
        // Side cliffs close in to excavate a narrow, shadowed cut. The
        // east window opens beyond them onto a distant dune field.
        for(int J=0;J<9;++J){
            double B=-8800.+J*2120.;
            Place(P::Cliff,{-10150.-360.*(J%3),B,-1050.},0.,1.15,1.4,2.48+J%4*.6);
            if(J<5)Place(P::Cliff,{B,-10180.,-790.},90.,1.55,1.66,2.4+J%3*.44);
            Place(P::Stone,{-8780.,B,-90.},J*52.,1.31,1.32,1.13);
            Place(P::Shrub,{-8130.,B,35.},J*51.,1.,.68,.51);
        }
    }
