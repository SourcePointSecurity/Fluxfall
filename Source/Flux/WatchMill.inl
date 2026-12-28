    void Mill()
    {
        // Raised orchard presses bookend a low crosswind lane. The outer
        // ramp of each opens behind cover, the inner ramp faces the hub.
        Deck(3,7,3,7);Deck(-7,-3,-7,-3);
        Ramp({1024,4608,0},0.);
        Ramp({6656,1024,0},90.);
        Ramp({-1024,-4608,0},180.);
        Ramp({-5632,-1024,0},-90.);
        Border(8,8,true);
        for(int I:{-1,1}){
            Liner({I*3072.,I*5120.,0},I<0?0.:180.,4);
            Liner({I*5120.,I*3072.,0},I<0?90.:-90.,4);
        }
        Cliffs();
        // The wind towers alternate through breaks in the line of stacks.
        Tower({10300,3300,-312},180.,1.27);
        Tower({-9970,-3760,-369},0.,1.14);
        Tower({3820,-10700,-875},90.,1.52);
        Tower({-2230,10500,-523},-90.,1.19);
        for(int I=0;I<9;++I){
            const double A=I*40.;
            Place(P::Sea,Spin(A,{12860.,0,-1340.}),A);
            Icon(P::Cliff,Spin(A+8.,{13140.,0,-3090.}),A+163.,.76);
            Icon(P::Shell,Spin(A,{13720.,0,669.}),A+180.,.64);
        }
        for(int I:{-1,1}){
            const double A=I==1?0.:180.;
            // Market village facing west, outer bollards at the crest.
            Stand(I*4990.,I*6170.,512.,A==0?-90.:90.);
            Tote(I*4450.,I*4000.,512.,A);
            TreeAt(I*6560.,I*6540.,512.,A+49.);
            Blockade(I*3510.,I*5730.,512.,A);
            for(int J=0;J<4;++J){
                Place(P::Wall,{I*7225.,I*(3584.+J*1024.),0},A,.91,.995,.42);
                Place(P::Wall,{I*(3584.+J*1024.),I*7225.,0},A+90.,.91,.995,.42);
            }
        }
        // South fishing shed, where the side path veers around the inlet.
        Stand(6660,-4990,0,180.);
        Stand(5540,-7240,0,90.);
        TreeAt(7770,-6900,0,67.);
        Pillar(4920,-4620,0);
        Blockade(2780,-3540,0,90.);
        Bundle(3920,-6930,0);
        TreeAt(7020,-2960,0,36.);
        Place(P::Lantern,{4920,-4620,1190});
        // The facing ferry stop is a shelter with two clear entrances.
        Stand(-4840,3650,0,0.);
        Stand(-6000,7210,0,-90.);
        TreeAt(-7630,3710,0,101.);
        TreeAt(-6420,5790,0,9.);
        Tote(-4770,6740,0);
        Blockade(-5650,5160,0,90.);
        Bundle(-2800,3210,0);
        Pillar(-4300,2170,0);
        Place(P::Lantern,{-4300,2170,1190});
        // Deliberately preserve a clear 28 m boss staging circle on east.
        Blockade(-2680.,-950,0.);
        Blockade(-355.,-3610.,0.,90.);
        Bundle(1240.,-5670.,0.);
        Tote(-5460.,1050.,0.);
        Tote(2030.,1690.,0.,90.);
        Tote(6780.,-1740.,0.);
        Blockade(-1890.,5660.,0.,90.);
        for(int I:{-1,1}){
            Icon(P::Depot,{I*8810.,I*5870.,-61.},I==1?180.:0.);
            Icon(P::Spire,{I*8720.,I*7270.,-430.},I==1?180.:0.);
            Motor(P::Swarm,{I*5420.,8230.*I,2500.},I==1?180.:0.);
        }
    }
