    void Jade()
    {
        // Twin elevated balconies with a real open passage below. Enter
        // the north lane under the gallery or take the side aisles up.
        Deck(-7,7,4,6,true);
        Ramp({-6656,2048,0},90.);
        Ramp({5632,2048,0},90.);
        Border(9,8,false);
        for(int I:{-1,1}){
            Pillar(I*2750.,5580.,0);
            Pillar(I*3710.,4490.,0);
            Blockade(I*4590.,5260.,512.,90.);
            Icon(P::Shield,{I*3710.,4490.,1190},I<0?0.:180.);
            Icon(P::Shield,{I*2750.,5580.,1190},-90.);
        }
        // Clear circulation around the bridge mouth by cutting each pier
        // back from the player lane. Boss has the opposite dais.
        for(double X:{-6144.,-2048.,2048.,6144.})
            Place(P::Bridge,{X,4100.,512.},-90.);
        Place(P::Beam,{0,6110,454.},0.,6.12,1.,1.02);
        // Pin the underpass visually without introducing false cover.
        for(int J=0;J<6;++J)Place(P::Slat,{-5380.+J*2140.,4900.,385.},0.);
        for(int J:{-1,1}){
            // Set the bronze wheels in a deep stone recess beyond each lintel.
            Y.Shape({J*14600.,0,2610.},{1217.,30110.,9670.},Steel|Distant);
            Y.Shape({0,J*13700.,2530.},{29210.,1270.,9560.},Panel|Distant);
            for(int K:{-1,1}){
                Place(P::Cliff,{J*10100.,K*8970.,-110.},K*90.,1.25,1.31,1.37);
                Place(P::Works,{J*10200.,K*7490.,1157.},J>0?180.:0.,1.23,1.16,1.45);
            }
            Y.Shape({J*11840.,0,424.},{2770.,3761.,867.},Steel|Distant);
            Y.Shape({0,J*11120.,474.},{4160.,2920.,996.},Steel|Distant);
            Tower({J*11840.,0,801.},J<0?0.:180.,1.21);
            Tower({0,J*11120.,907.},J<0?90.:-90.,1.28);
            for(int K=-3;K<=3;++K){
                const double Y0=K*2470.;
                const auto U=FVector(J*10700.,Y0,-430.);
                if(K!=0){
                    Place(P::Cliff,U,J<0?0.:180.);
                    Place(P::Needle,{Y0,J*10200.,-278.},J<0?90.:-90.);
                    Place(P::Stack,{Y0,J*13160.,2330.},K*15.);
                    Place(P::Stack,{J*14220.,Y0,2610.},K*17.);
                }else{
                    Icon(P::Skyline,{J*17110.,0.,-1040.},J>0?0.:180.,1.16);
                    Icon(P::Skyline,{0,J*15850.,-1650.},J>0?90.:-90.,1.36);
                }
            }
        }
        // Vaulted canopy with a slit over the centre for the key light.
        for(int K=-4;K<=4;++K){
            const double X=K*2110.;
            if(K!=0){
                for(int J:{-1,1})Place(P::Beam,{X,J*4420.,3320},90.,8.65,1.4,1.6);
                if(std::abs(K)>1)for(int J:{-1,1})Place(P::Shell,{X,J*5540.,4690.},J*90.);
            }
            for(int J:{-1,1}){
                const double Z=(K+4)%2?2550.:2420.;
                if(K!=0){
                    Place(P::Spire,{X,J*7910.,Z+960},-90.*J);
                    Place(P::Nimbus,{X,J*9010.,Z+2110},90.);
                }
                if((K+4)%3==0){
                    Motor(P::Swarm,{X,J*6040.,1950.},-90.*J);
                    Icon(P::Lantern,{X,J*3670.,2860.},0.,1.7);
                }
            }
        }
        Stand(7690,-4780,0,180.);
        Stand(-7250,-5670,0,0.);
        TreeAt(-5930,-7050,0,90.);
        TreeAt(-7240,-3670,0,41.);
        TreeAt(8280,-3070,0,9.);
        TreeAt(4950,-7090,0,72.);
        Stand(7390,2960,0,180.);
        Stand(-8260,3980,0,0.);
        Tote(-4620,2200,0);
        Pillar(-3780,-3550,0);
        Pillar(4730,-5250,0);
        Blockade(-5260,-1370,0,90.);
        Blockade(2320,782,0);
        Bundle(-1200,2810,0,90.);
        Bundle(1990,3300,0);
        Tote(-2480,530,0);
        Blockade(5570,-831,0);
        Tote(2740,-2130,0);
        for(int I:{-1,1}){
            const double X=I*5040.;
            Icon(P::Depot,{X,8610,0},-90.);
            Icon(P::Sea,{X,-8770.,-91},0.);
            Icon(P::Triumph,{0,12900.*I,410.},-90.*I,1.44);
        }
    }
