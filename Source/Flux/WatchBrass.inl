    void Brass()
    {
        // Two short slipways let players pivot from the low docks to
        // the crane rails above them. Clear west approach for the carrier.
        Deck(4,8,-6,-3);Deck(-8,-4,3,6);
        Ramp({2048,-4608,0},0.);
        Ramp({-2048,4608,0},180.);
        Ramp({6656,-1024,0},-90.);
        Ramp({-6656,1024,0},90.);
        Border(9,8,true);
        for(int I:{-1,1}){
            Liner({I*4096.,-I*4608.,0},I<0?0.:180.,3);
        }
        Cliffs();
        for(int I:{-1,1}){
            const double A=I<0?0.:180.;
            for(int J=0;J<6;++J){
                const double Y0=I*(-5330.+J*2067.);
                Place(P::Cliff,{11420.*I,Y0,-1940.},A);
                Place(P::Sea,{Y0,11290.*I,-850.},A+90.);
                if(J%2==0)Place(P::Needle,{Y0,-13650.*I,-1260.},A-90.);
            }
            Tower({10750.*I,-4190.*I,-73.},A,1.55);
            Tower({4460.*I,11820.*I,-180.},A+90.,1.38);
            Icon(P::Shell,{8520.*I,6070.*I,0.},A,1.46);
            Icon(P::Spire,{9700.*I,7580.*I,-916.},A,1.82);
            Icon(P::Depot,{5580.*I,-8800.*I,-504.},A-90.,1.31);
            Icon(P::Skyline,{I*11360.,-9490.*I,-157.},A);
            Motor(P::Swarm,{I*780.,6400.*I,5010.},A+90.);
            // Paired yard cranes straddling each high firing platform.
            for(double Q:{4770.,7830.}){
                Pillar(Q*I,-5690.*I,512.);
                Place(P::Gallery,{Q*I,-5690.*I,1702.},A);
                Place(P::Lamp,{Q*I,-5470.*I,1450.},A-90.);
                Place(P::Axle,{Q*I,-5690.*I,1960.},A-90.,.51,.5,.5);
                Motor(P::Banner,{Q*I,-5450.*I,1710.},A-90.);
            }
            Place(P::Beam,{6300.*I,-5690.*I,1734.},0.,3.11,1.7,1.52);
            Place(P::Beam,{6300.*I,-5690.*I,1950.},0.,3.11,1.7,1.52);
            Place(P::Frieze,{6300.*I,-5560.*I,1840.},A-90.);
            Blockade(5380.*I,-5360.*I,512.,90.);
            Bundle(7840.*I,-3650.*I,512.);
            Icon(P::Balcony,{6144.*I,-3060.*I,512.},A-90.);
            Icon(P::Balcony,{6144.*I,-6150.*I,512.},A+90.);
        }
        // Walkable breezeway through the dry dock. The upper room is a
        // suspended loading bay above two broad flanking passages.
        Stand(6170,6940,0,-90.);
        Stand(7340,3910,0,180.);
        Stand(-7130,-3740,0,0.);
        Stand(-6630,-6910,0,90.);
        Pillar(4560,4220,0);
        Pillar(-4650,-6630,0);
        Pillar(5220,6750,0);
        Pillar(-4860,-3940,0);
        for(int I:{-1,1}){
            for(int J=0;J<3;++J){
                const FVector Lane(I*5860.,I*(4320.+1160.*J),920.);
                Place(P::Beam,Lane,0.,3.12,1.6,1.2);
                Place(P::Wall,Lane+FVector(0,0,188),90.,.79,3.12,.32);
                Place(P::Slat,Lane-FVector(0,0,136),0.,1.31,1.,1.);
            }
            Place(P::Attic,{I*5860.,I*5480.,1240.},90.,2.84,2.49,.88);
            Place(P::Lamp,{I*4320.,I*4140.,610.},I<0?0.:180.);
            Kit.Lamps.Add({3960.*I,4280.*I,512.});
            Icon(P::Basket,{I*4910.,I*5220.,693.},90.);
        }
        Tote(2710,850,0);
        Blockade(3690,-2320,0,90.);
        Blockade(-1620,-2490,0,90.);
        Blockade(3740,3270,0);
        Bundle(-2060,3560,0);
        Bundle(5590,1990,0);
        Tote(-2770,1050,0);
        Tote(1130,5210,0);
        Tote(6100,-7060,0);
        TreeAt(-8220,-6220,0,0.);
        TreeAt(8110,5980,0,70.);

    }
