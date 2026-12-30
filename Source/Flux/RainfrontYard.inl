void RainPalette(FLinearColor* Palette)const
    {
        // Facade, tread, enamel, identifier, live strips. Separating the
        // ground values from the sky keeps weapon and pickup outlines legible.
        struct FGlaze { FLinearColor Wall,Ground,Edge,Ink,Glow; };
        static const FGlaze Kilns[]={
            {{.10f,.43f,.52f},{.078f,.23f,.29f},{.82f,.94f,.83f},{.79f,.34f,.105f},{.08f,1.66f,2.41f}},
            {{.37f,.086f,.058f},{.12f,.071f,.071f},{.89f,.51f,.16f},{.8f,.15f,.041f},{3.12f,.415f,.061f}},
            {{.139f,.319f,.207f},{.121f,.185f,.19f},{.911f,.761f,.48f},{.82f,.24f,.095f},{.287f,2.04f,1.51f}},
            {{.602f,.34f,.171f},{.288f,.186f,.123f},{.811f,.715f,.51f},{.060f,.418f,.471f},{2.71f,1.24f,.239f}},
            {{.26f,.408f,.62f},{.178f,.261f,.33f},{.818f,.929f,.984f},{.102f,.451f,.482f},{.251f,1.827f,2.71f}},
            {{.162f,.208f,.313f},{.061f,.154f,.20f},{.813f,.769f,.718f},{.797f,.104f,.147f},{.989f,1.73f,.192f}},
            {{.576f,.427f,.222f},{.203f,.154f,.086f},{.873f,.782f,.574f},{.346f,.106f,.208f},{2.471f,1.704f,.532f}},
            {{.171f,.20f,.42f},{.059f,.106f,.210f},{.471f,.813f,.812f},{.453f,.194f,.431f},{1.7f,.316f,2.53f}},
            {{.411f,.193f,.184f},{.083f,.159f,.207f},{.794f,.644f,.52f},{.037f,.406f,.429f},{2.41f,.246f,.681f}},
            {{.277f,.264f,.32f},{.152f,.117f,.164f},{.816f,.881f,.699f},{.282f,.452f,.251f},{1.019f,1.94f,.216f}}
        };
        const FGlaze& G=Kilns[Weatherworks.Belt()];
        Palette[Hull]=G.Wall;Palette[Deck]=G.Ground;Palette[Steel]=G.Ground*.641f;
        Palette[Panel]=G.Wall*.619f;Palette[Enamel]=G.Edge;Palette[Stripe]=G.Ink;
        Palette[Beacon]=G.Glow;Palette[Lumen]=G.Glow*.716f;
        Palette[Inlay]=G.Edge*.56f;Palette[Lamp]={1.92f,1.571f,1.22f};
    }

    void RainPlinth(FVector Site,double Yaw,int Lot)
    {
        auto& Atlas=Weatherworks;
        const int R=Atlas.Belt(),I=Atlas.Towers++;
        Atlas.Plinth[I]=Site;Atlas.Heading[I]=Yaw;
        const double H=184.+(Lot%3)*26.;
        Frame(Site,Yaw);
        Shape({0,0,H*.5},{632,632,H},Steel|Solid);
        Shape({0,0,H*.82},{663,663,14},Stripe);
        Shape({0,0,H+7},{674,674,14},Enamel);
        // The mast has a real collision core. Spinning orreries and other
        // openwork parts sit well above the player's head and never clip doors.
        const double Tall=R==5?1420.:R==6?1720.:R==3?1220.:1090.;
        Shape({0,0,(Tall+H)*.5},{134,134,Tall-H},Panel|Solid);
        Shape({0,0,Tall+22},{162,162,44},Beacon);
        for(int J=0;J<4;++J)
        {
            Frame(Site,Yaw+90.*J);
            Shape({-317,0,77},{16,218,78},Panel);
            Shape({-327,0,82},{7,168,10},Lumen);
            Shape({-72,0,(Tall+H)*.5},{12,68,Tall-H},Stripe);
            Shape({-81,0,H+104.},{8,32,173},Lumen);
            if(R==5||R==8)
            {
                Shape({-125,0,1040},{60,310,462},Hull);
                for(int N=0;N<4;++N)Shape({-159,0,894.+N*93.},{12,N%2?188.:227.,31},N==I?Lamp:Beacon);
            }
            else if(R==1||R==9)
            {
                const double Z=652.+63.*((I+J)%4);
                Shape({-189,-180,(Z+H)*.5},{106,106,Z-H},Steel|Round);
                Shape({-189,-180,Z},{138,138,54},Enamel|Round);
                Shape({-189,-180,Z+29},{87,87,17},Beacon|Round);
            }
        }
        for(int K:{-1,1})
        {
            Frame(Site,Yaw);
            Shape({-504.*K,584.*K,61},{450,156,122},Hull|Solid);
            Shape({-504.*K,584.*K,124},{466,170,15},Enamel);
        }
    }

    void RainPorch(FVector Site,double Yaw,int R,int Variant)
    {
        Frame(Site,Yaw);
        // Four-way covered loggia. Piers are outside both crossing lanes.
        const double Crown=R==6?747.:R==8?560.:R==2?597.:478.;
        Shape({0,0,Crown},{1572,1492,56},Hull|Solid);
        Shape({0,0,Crown+37},{1591,1514,18},Enamel);
        for(int K:{-1,1})
        {
            Shape({0,K*725.,Crown-42},{1521,53,31},Stripe);
            Shape({0,K*630.,Crown-36},{1233,45,9},Lamp);
            for(int S:{-1,1})
            {
                Shape({S*597.,K*584.,Crown*.5},{146,146,Crown},Panel|Solid);
                Shape({S*597.,K*584.,73},{197,197,146},Steel|Solid);
                Shape({S*597.,K*584.,Crown-35.},{203,203,117},Stripe);
                Shape({S*597.,K*503.,282},{68,16,189},Beacon);
                if(R==8||R==6)
                {
                    Shape({S*597.,K*584.,Crown+164},{76,76,240},Enamel);
                    Shape({S*597.,K*584.,Crown+283},{95,95,28},Beacon);
                }
            }
            if(R==2||R==4||R==7){
                // Cantilevered rain baffles lean away from the opening.
                Shape({0,K*443.,Crown+151},{1474,882,49},Panel,FRotator(0,0,K*14.));
                Shape({0,K*834.,Crown+62},{1540,57,47},Stripe);
            }
            else if(R==3||R==5){
                for(int J=0;J<4;++J)
                    Shape({0,K*(684.-J*151.),Crown+53.+43.*J},{1421,151,47.+J*50.},J%2?Enamel:Stripe);
            }
        }
        if(R==8||R==0||R==6)
        {
            for(int I=-2;I<=2;++I)
            {
                double Z=Crown-94.-(I%2==0?31.:0.);
                Shape({I*174.,0,Z+53.},{11,11,92},Carbon);
                Shape({I*174.,0,Z},{57,57,81},(I==0||R==0)?Lamp|Round:Beacon|Round);
                Shape({I*174.,0,Z-44.},{64,64,9},Stripe|Round);
            }
        }
        if(Variant%2==1)
        {
            for(int S:{-1,1})
            {
                Shape({538.*S,366.*S,58},{154,248,116},Steel|Solid);
                Shape({538.*S,366.*S,121},{159,260,12},Enamel);
            }
        }
    }
    void RainChannel(FVector Site,double Yaw)
    {
        auto& Atlas=Weatherworks;
        Atlas.Lake[Atlas.Waters++]=Site;
        Frame(Site,Yaw);
        // Nonblocking floor pans. The narrow hazard trim sits on the
        // actual contact radius, not the edge of the surrounding sill.
        Shape({0,0,1.1},{1176,1176,2.1},Steel|Round);
        Shape({0,0,2.4},{1126,1126,1.6},Stripe|Round);
        Shape({0,0,3.65},{1063,1063,1.3},Enamel|Round);
        Shape({0,0,4.6},{1024,1024,1.1},Panel|Round);
        for(int J=0;J<12;++J)
        {
            Frame(Site,Yaw+J*30.);
            Shape({503,0,6},{13,232,2.7},Lumen);
            Shape({554,0,4.74},{39,27,3.2},Carbon);
            if(J%3==0)Shape({604,0,3.55},{48,108,3.1},Stripe);
        }
        for(int K:{-1,1})
        {
            Frame(Site,Yaw);
            Shape({635.*K,630.*K,61},{201,244,122},Hull|Solid);
            Shape({635.*K,630.*K,121},{239,258,25},Enamel);
            Shape({635.*K,630.*K,141},{160,166,21},Beacon);
        }
    }

    void RainBreak(FVector Site,double Yaw,bool High)
    {
        Frame(Site,Yaw);
        for(int X:{-1,1})
        {
            const double H=High&&X>0?253.:108.;
            Shape({X*452.,X*428.,H*.5},{672,201,H},Panel|Solid);
            Shape({X*452.,X*428.,H},{701,212,19},Enamel);
            Shape({X*452.,X*532.,H*.7},{515,19,32},Stripe);
            for(int J:{-1,1})
            {
                Shape({X*452.+J*226.,X*313.,H*.5},{52,31,H},Steel);
                Shape({X*452.+J*226.,X*293.,H*.73},{43,18,18},Beacon);
            }
        }
    }

    void RainArc(bool Reverse)
    {
        // The entrance is the first map lesson. Inset lines lead from
        // the landing apron to one of the four channels on the live map.
        Frame({2000.,0,0},Reverse?180.:0.);
        for(int S:{-1,1})
        {
            Shape({0,S*792.,314},{186,158,628},Panel|Solid);
            Shape({0,S*792.,78},{242,197,156},Steel|Solid);
            Shape({0,S*703.,337},{137,29,331},Beacon);
            Shape({0,S*584.,606},{201,452,49},Stripe,FRotator(0,0,S*11.));
            Shape({0,S*637.,3.1},{1875,52,3.1},Stripe);
            Shape({0,S*594.,3.6},{1875,12,2.6},Lumen);
        }
        Shape({0,0,693},{201,1857,87},Hull|Solid);
        Shape({0,0,743},{242,1921,14},Enamel);
        Shape({0,0,645},{174,1275,16},Lamp);
        for(int K=0;K<=Weatherworks.Belt();++K)
        {
            const double Y=74.*(K-Weatherworks.Belt()*.5);
            for(int S:{-1,1})Shape({109.*S,Y,689},{17,43,49},K%2==0?Beacon:Enamel);
        }
    }

    void RainLayout()
    {
        Weatherworks.Id=District-Rainfront::First;
        const int R=Weatherworks.Belt();
        const double Mirror=Random.RandRange(0,1)?1.:-1.;
        const bool Reverse=Random.RandRange(0,1)!=0;
        const auto& Map=Rainfront::Atlas[Weatherworks.Id];
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Symbol=Map.Lots[Row][Col];
            if(Symbol=='S'||Symbol=='p')continue;
            const int Lot=Col+Row*9;
            const FVector Site((Col-4)*Parcel,(Row-4)*Parcel*Mirror,0);
            const double Yaw=90.*Random.RandRange(0,3);
            if(Symbol=='@'){Rally(Site,Yaw);continue;}
            if(Symbol=='F'){Overlook(Site+FVector(1000,0,0),0,Lot,false);continue;}
            if(Symbol=='B'){Overlook(Site+FVector(0,1000.*Mirror,0),90,Lot,false);continue;}
            if(Symbol=='f'||Symbol=='b')continue;
            if(Symbol=='P'){Hall(Site+FVector(1000,0,0),0,Lot);continue;}
            if(Symbol=='~'){RainChannel(Site,Yaw);continue;}
            if(Symbol=='>'||Symbol=='|'||Symbol=='-')
            {
                const double Axis=Symbol=='|'?90.:0.;
                Street(Site,Axis,false);
                Frame(Site,Axis);
                for(int D:{-1,1})
                {
                    const double W=(R==5?305.:R==3?480.:418.)*D;
                    Shape({0,W,1.75},{1998,23,.7},R==5?Enamel:Stripe);
                    if(R==0||R==7||R==2)
                    {
                        Shape({0,W*.88,2.12},{1998,15,.42},Inlay);
                        for(int J=-1;J<=1;++J)Shape({J*610.,W*.88,2.42},{191,10,.3},Lumen);
                    }
                    if(R==4||R==9)Shape({0,W*.91,1.96},{1998,53,.42},Enamel);
                }
                if(Symbol=='>')RainArc(Reverse);
                continue;
            }
            if((Lot+District)%3!=1)Surface(Site,Yaw);
            if(Symbol=='M')RainPlinth(Site,Yaw,Lot);
            else if(Symbol=='A')RainPorch(Site,Yaw,R,Lot);
            else if(Symbol=='Q')Vault(Site,Yaw);
            else if(Symbol=='T')Transit(Site,Yaw);
            else if(Symbol=='H'||Symbol=='V')
            {
                const double Axis=(Symbol=='V'?90.:0.)+(Yaw>=180.?180.:0.);
                if((Lot+R)%3==0)SideRoom(Site,Axis,Lot);
                else Building(Site,Axis,Lot);
            }
            else if(Symbol=='o')Grove(Site,Yaw);
            else if(Symbol=='D')Market(Site,Yaw);
            else if(Symbol=='L'&&Random.RandRange(0,5)==0)Market(Site,Yaw);
            else if(Symbol=='L'&&R==2)Grove(Site,Yaw);
            else RainBreak(Site,Yaw,Symbol=='L');
        }
        // Two ranks of beacons outside the playable perimeter give the
        // player a stable horizon from the loading bays and open squares.
        for(int I=0;I<4;++I)
        {
            const FRotator Rot(0,90.*I,0);
            for(int K:{-1,1})
            {
                const double Z=1560.+(District+I+(K+1)*5)%7*193.;
                Frame(Rot.RotateVector({11570.,K*4370.,0}),I*90.);
                Shape({0,0,Z*.5},{651,651,Z},Panel|Distant);
                Shape({0,0,Z-134.},{896,896,171},Hull|Distant);
                Shape({0,0,Z-71.},{899,910,26},Beacon|Distant);
                for(int J:{-1,1})Shape({0,J*269.,Z+181.},{94,94,469},Enamel|Distant);
                if(R==9||R==5)for(int J=0;J<3;++J)
                    Shape({-589,0,Z-132.},{54,86,992},Enamel|Distant|RotorBlade,FRotator(0,0,J*120.));
                else for(int J=0;J<5;++J)
                    Shape({-329,0,Z-317.-J*121.},{16,J%2?396.:289.,46},Lamp|Distant);
            }
        }
        ObjectiveSites();
    }
