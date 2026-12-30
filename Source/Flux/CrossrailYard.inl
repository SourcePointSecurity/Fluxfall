    void CrossrailPalette(FLinearColor* Palette)const
    {
        const int R=Junction.Region();
        const FLinearColor Walls[]={{.63f,.137f,.059f},{.083f,.384f,.298f},{.148f,.242f,.476f}};
        const FLinearColor FloorTone[]={{.274f,.176f,.139f},{.086f,.239f,.241f},{.132f,.175f,.252f}};
        const FLinearColor Trim[]={{.87f,.497f,.117f},{.728f,.299f,.233f},{.829f,.188f,.076f}};
        const FLinearColor Ceramic[]={{.874f,.73f,.516f},{.778f,.89f,.646f},{.868f,.891f,.944f}};
        const FLinearColor Neon[]={{.169f,1.81f,2.14f},{1.991f,.486f,1.083f},{.331f,1.605f,2.289f}};
        Palette[Deck]=FloorTone[R];Palette[Panel]=FloorTone[R]*.68f;Palette[Steel]=FloorTone[R]*.37f;
        Palette[Hull]=Walls[R];Palette[Stripe]=Trim[R];Palette[Inlay]=Trim[R]*.74f;
        Palette[Beacon]=Neon[R];Palette[Enamel]=Ceramic[R];Palette[Lumen]=Neon[R]*.73f;
        Palette[Lamp]={2.28f,1.184f,.19f};
        if(R==1){Palette[Leaf]={.04f,.353f,.166f};Palette[Frond]={.48f,.705f,.197f};}
    }

    void CrossrailTower(FVector Site,double Yaw,bool DistantSite,int Variant)
    {
        const int R=Junction.Region();
        const int Base=DistantSite?Distant:Solid;
        const double H=DistantSite?1694.+Variant*263.:528.+56.*Variant;
        Frame(Site,Yaw);
        Shape({0,0,56},{784,776,112},Steel|Base);
        Shape({0,0,H*.5},{660,660,H},Hull|Base);
        Shape({0,0,H-38},{769,770,82},Panel);
        Shape({0,0,H+36},{811,814,68},Enamel);
        for(int S=0;S<4;++S)
        {
            Frame(Site,Yaw+90.*S);
            Shape({342,0,H*.54},{25,351,H*.56},Panel);
            for(int J=-1;J<=1;++J)
                Shape({359,102.*J,H*.54},{9,43,H*(J?.23:.43)},J?Stripe:Beacon);
            for(int K:{-1,1})Shape({342,279.*K,H*.47},{45,62,H*.85},Enamel);
        }
        Frame(Site,Yaw);
        if(R==0)
        {
            // Catenary towers with double insulated hangers and suspension rods.
            for(int K:{-1,1})
            {
                Shape({0,K*186.,H+421},{101,112,771},Steel);
                Shape({0,K*186.,H+702},{144,136,115},Stripe);
                Shape({0,K*329.,H+392},{77,54,515},Hull,FRotator(0,0,K*39.));
                for(int J=0;J<3;++J)
                {
                    const double Y=K*(288.+J*126.);
                    Shape({0,Y,H+722.},{32,32,194},Enamel|Round);
                    for(int N=0;N<3;++N)Shape({0,Y,H+649.+37.*N},{84,84,22},N==2?Lamp|Round:Panel|Round);
                }
            }
            Shape({0,0,H+829},{211,1288,67},Hull);
            Shape({0,0,H+881},{164,1223,39},Stripe);
        }
        else if(R==1)
        {
            // Central rain cistern and upturned petals with trailing drip lines.
            Shape({0,0,H+283},{368,368,421},Steel|Round);
            Shape({0,0,H+521},{401,401,100},Beacon|Round);
            Shape({0,0,H+654},{306,306,181},Enamel|Round);
            for(int J=0;J<12;++J)
            {
                Frame(Site,Yaw+J*30.);
                Shape({269,0,H+362},{551,137,78},J%2?Leaf:Frond,FRotator(31.+J%2*25.,0,0));
                Shape({492,0,H+529},{122,119,169},J%2?Stripe|Round:Enamel|Round);
                Shape({492,0,H+339},{10,10,225},Beacon);
            }
        }
        else
        {
            // Back-to-back microwave horns over a stepped rock retaining wall.
            Shape({0,0,H+512},{117,117,922},Steel|Round);
            for(int J=0;J<6;++J)
                Shape({0,0,H+152.+134.*J},{131,131,61},J%2?Enamel|Round:Stripe|Round);
            Shape({0,0,H+1011},{89,89,96},Lamp|Round);
            for(int S:{-1,1})
            {
                Frame(Site,Yaw+(S<0?180.:0.));
                const double Axis=H+525.+S*111.;
                for(int J=0;J<16;++J)
                {
                    const FRotator T(0,0,J*22.5);
                    Shape(FVector(143,0,Axis)+T.RotateVector({0,0,168}),{138,87,318},Enamel,T);
                }
                Shape({244,0,Axis},{243,58,58},Steel);
                Shape({381,0,Axis},{71,88,88},Beacon);
            }
        }
    }

    void CrossrailSiding(FVector Site,double Yaw)
    {
        Frame(Site,Yaw);
        const int R=Junction.Region();
        const double H=R==1?721.:581.;
        for(int S:{-1,1})
        {
            for(int K:{-1,1})
            {
                Shape({S*565.,K*648.,.5*H},{101,97,H},Steel|Solid);
                Shape({S*565.,K*648.,H-54},{124,118,82},Enamel);
                Shape({S*565.,K*595.,285},{48,19,302},Beacon);
            }
            Shape({S*277.,S*638.,67},{496,111,134},Hull|Solid);
            Shape({S*277.,S*638.,136},{511,123,18},Stripe);
            Shape({0,S*621.,H+39},{1530,234,77},Panel|Solid);
            for(int J=-2;J<=2;++J)
                Shape({269.*J,258.*S,H+163},{74,729,81},R==0?Hull:Enamel,FRotator(0,0,S*22.));
        }
        Shape({0,0,H+316},{1558,94,81},Stripe);
        if(R==1)
        {
            Shape({0,0,1.21},{1514,1219,.39},Inlay|Distant);
            for(int S:{-1,1})for(int J=0;J<6;++J)
                Shape({S*328.,(J-2.5)*167.,1.67},{547,52,.41},Panel|Distant);
        }
        else
        {
            Shape({0,0,H+73},{1514,1180,64},Deck|Solid);
            for(int J=-2;J<=2;++J)Shape({269.*J,0,H+35},{42,749,15},Lamp);
        }
    }

    void CrossrailFoyer(bool Reverse)
    {
        Frame(FVector::ZeroVector,0);
        for(int K:{-1,1})
        {
            const int Index=(K>0)!=Reverse?1:0;
            Junction.Pads[Index]=FVector(Crossrail::PadX,K*Crossrail::PadY,0);
            const int Tone=Index?Beacon:Lamp;
            Shape({Junction.Gate.X,K*831.,353},{122,122,706},Steel|Solid);
            Shape({Junction.Gate.X,K*831.,62},{153,153,124},Hull|Solid);
            for(int J=0;J<5;++J)
            {
                const double X=1050.+J*133.;
                Shape({X,K*(249.+J*72.),1.96},{81,19,.64},Tone,FRotator(0,K*32.,0));
            }
            for(int J=0;J<16;++J)
                Shape({-928.+J*260.,K*Crossrail::Side,1.76},{189,21,.37},Panel);
        }
        if(Owner)Accent({Junction.Gate.X,0,572},FLinearColor(.661f,.621f,.349f));
    }

    void CrossrailLayout()
    {
        Junction.Id=District-Crossrail::First;
        const int R=Junction.Region();
        const double Mirror=Random.RandRange(0,1)?1.:-1.;
        const bool Reverse=Random.RandRange(0,1)!=0;
        bool HasVault=false;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Code=Crossrail::Lots[Junction.Id][Row][Col];
            if(Code=='S'||Code=='p')continue;
            const int Lot=Col+Row*9;
            const FVector Site((Col-4)*Parcel,(Row-4)*Parcel*Mirror,0);
            const double Yaw=90.*Random.RandRange(0,3);
            if(Code=='@'){Rally(Site,Yaw);continue;}
            if(Code=='P'){Hall(Site+FVector(1000,0,0),0,Lot);continue;}
            if(Code=='-'||Code=='>'||Code=='|')
            {
                const double Axis=Code=='|'?90.:0.;
                Street(Site,Axis,false);
                Frame(Site,Axis);
                if(R==0)
                {
                    for(int K:{-1,1})
                    {
                        Shape({0,138.*K,1.75},{1999,36,.69},Steel);
                        Shape({0,138.*K,2.21},{1999,11,.31},Enamel);
                    }
                }
                if(Code=='>')CrossrailFoyer(Reverse);
                continue;
            }
            if(Lot%2==0)Surface(Site,Yaw);
            if(Code=='X')CrossrailTower(Site,Yaw,false,Lot%4);
            else if(Code=='D')CrossrailSiding(Site,(Lot%3)?90.:0.);
            else if(Code=='T')Transit(Site,Yaw);
            else if(Code=='H'||Code=='V')
            {
                const double Heading=(Code=='H'?0.:90.)+(Yaw>=180.?180.:0.);
                if((Lot+District)%3==0)SideRoom(Site,Heading,Lot);
                else Building(Site,Heading,Lot);
            }
            else if(Code=='o')Grove(Site,Yaw);
            else
            {
                const int Roll=HasVault?Random.RandRange(0,8):1;
                if(Roll==0)Market(Site,Yaw);
                else if(Roll==1){Vault(Site,Yaw);HasVault=true;}
                else if(Roll==2)Street(Site,Yaw,true);
                else if(Roll==3&&R==1)Grove(Site,Yaw);
                else if(Roll==4)CrossrailSiding(Site,Yaw);
                else
                {
                    // Offset packing pens leave four crossing approaches.
                    Frame(Site,Yaw);
                    for(int K:{-1,1})
                    {
                        const double H=Random.RandRange(89,182);
                        Shape({K*345.,K*455.,H*.5},{548,295,H},Panel|Solid);
                        Shape({K*345.,K*455.,H},{583,316,14},Enamel);
                        Shape({K*345.,K*297.,H*.64},{505,26,22},Stripe);
                    }
                }
            }
        }
        for(int I=0;I<4;++I)
        {
            const FRotator Rot(0,90.*I,0);
            for(int K:{-1,1})CrossrailTower(Rot.RotateVector({11540.,K*3710.,0}),I*90.,true,(I+K+3)%4);
        }
        ObjectiveSites();
    }
