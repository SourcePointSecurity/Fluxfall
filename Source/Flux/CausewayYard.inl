void CausewayPalette(FLinearColor* Palette)const
    {
        const int R=Belfries.Region();
        const FLinearColor Walls[]={{.67f,.303f,.074f},{.096f,.34f,.39f},{.31f,.125f,.209f}};
        const FLinearColor Tiles[]={{.285f,.193f,.124f},{.152f,.254f,.306f},{.176f,.117f,.182f}};
        const FLinearColor DetailTone[]={{.065f,.494f,.471f},{.949f,.552f,.148f},{.855f,.213f,.308f}};
        const FLinearColor Paper[]={{.947f,.79f,.533f},{.728f,.874f,.794f},{.901f,.687f,.487f}};
        const FLinearColor Light[]={{.061f,2.77f,2.02f},{.376f,2.065f,2.644f},{2.106f,.314f,.771f}};
        Palette[Hull]=Walls[R];Palette[Enamel]=Paper[R];Palette[Deck]=Tiles[R];
        Palette[Panel]=Tiles[R]*.77f;Palette[Steel]=Tiles[R]*.42f;
        Palette[Inlay]=DetailTone[R]*.76f;Palette[Stripe]=DetailTone[R];
        Palette[Beacon]=Light[R];Palette[Lumen]=Light[R]*.67f;Palette[Lamp]={2.46f,1.326f,.48f};
        if(R==2){Palette[Leaf]={.036f,.304f,.225f};Palette[Frond]={.335f,.673f,.395f};}
    }

    // The same silhouette language is used on the local masonry and on
    // larger distant buildings. Only the local bases carry collision.
    void CausewayTower(FVector P,double Yaw,bool Remote,int Variant)
    {
        Frame(P,Yaw);
        const int R=Belfries.Region(),Shell=Remote?Distant:Solid;
        const double H=Remote?1870.+170.*Variant:487.+67.*Variant;
        Shape({0,0,H*.5},{668,668,H},Steel|Shell);
        Shape({0,0,57},{772,772,114},Deck|Shell);
        Shape({0,0,124},{744,744,22},Stripe);
        Shape({0,0,H-30},{784,784,97},Hull);
        Shape({0,0,H+39},{833,833,42},Enamel);
        const double Magnify=Remote?1.45:1.;
        for(int I=0;I<4;++I)
        {
            Frame(P,Yaw+I*90.);
            Shape({341,0,H*.53},{22,312,H*.54},Hull);
            Shape({358,0,H*.53},{14,59,H*.52},Beacon);
            for(int S:{-1,1})
                Shape({353,267.*S,H*.49},{49,61,H*.78},Panel);
        }
        Frame(P,Yaw);
        if(R==0)
        {
            // A hollow sun lens in a row of folded copper sails.
            for(int S:{-1,1})
            {
                Shape({0,235.*S,H+260},{151,83,458},Panel);
                for(int I=0;I<5;++I)
                {
                    const double Y=S*(299.+I*63.)*Magnify;
                    Shape({0,Y,H+446.-I*28.},{63,50,713.-68.*I},I%2?Stripe:Hull,FRotator(0,0,13.*S));
                }
            }
            for(int I=0;I<24;++I)
            {
                const FRotator Rot(0,0,I*15.);
                const FVector Center=FVector(0,0,H+562.)+Rot.RotateVector({0,0,314});
                Shape(Center,{96,88,34},Enamel,Rot);
                Shape(Center+FVector(-52,0,0),{12,69,14},Lamp,Rot);
            }
            for(int J=0;J<3;++J)
                Shape({0,0,H+556},{33,27,451},Beacon|RotorBlade|Distant,FRotator(0,0,J*120.));
        }
        else if(R==1)
        {
            // Open spillways pipe down under stacked bell housings.
            for(int I=-1;I<=1;++I)
            {
                const double Rise=I?428.:887.;
                const double X=I*248.;
                Shape({X,0,H+Rise*.5},{225,225,Rise},Hull|Round);
                for(int J=0;J<4;++J)
                    Shape({X,0,H+126.+J*(Rise-120.)/3.},{248,248,J==3?82.:24.},J==3?Stripe|Round:Enamel|Round);
                Shape({X,0,H+Rise+51},{134,134,57},Beacon|Round);
            }
            for(int S:{-1,1})for(int J=-2;J<=2;++J)
                Shape({J*127.,S*272.,H+202.},{98,98,286.+FMath::Abs(J)*58},Steel|Round);
        }
        else
        {
            Shape({0,0,H+266},{231,231,489},Bark|Round);
            for(int I=0;I<12;++I)
            {
                Frame(P,Yaw+I*137.5);
                const double D=I%3*102.;
                Shape({215,0,H+318.+D},{531,81,67},Bark,FRotator(29,0,0));
                Shape({346,0,H+439.+D},{677,321,127},I%2?Frond:Leaf,FRotator(11*I%28,0,0));
                Shape({429,0,H+293.+D},{11,11,216},Stripe);
                Shape({429,0,H+164.+D},{83,83,133},I%2?Lamp|Round:Hull|Round);
            }
        }
    }

    void CausewayCourt(FVector P,double Yaw,int Id)
    {
        Frame(P,Yaw);
        const int R=Belfries.Region();
        Shape({0,0,1.2},{1532,1580,.46},Panel|Distant);
        if(Id>=0)
        {
            Belfries.Bells[Id]=P;
            Belfries.Yaw[Id]=Yaw;
            // These posts fit the Blender casing. The clear opening
            // reaches 10 m across and retains both flanking approaches.
            for(int S:{-1,1})
            {
                Shape({0,S*612.,355},{120,120,710},Steel|Solid);
                Shape({0,S*612.,63},{150,150,126},Steel|Solid);
                for(int J=-1;J<=1;++J)
                    Shape({400.*J,S*427.,1.75},{247,25,.41},Stripe);
            }
            for(int S:{-1,1})for(int J=0;J<3;++J)for(int K:{-1,1})
                Shape({S*(412.+J*138.),54.*K,2.},{31,141,.72},Enamel,FRotator(0,S*K*41.,0));
            if(Owner)Accent({0,0,411},R==2?FLinearColor(.93f,.14f,.47f):FLinearColor(.06f,.8f,.83f));
            return;
        }
        // Four open corners frame a sheltered arcade. The central axes
        // stay free for pursuit, with chest-high parapets off the lanes.
        for(int S:{-1,1})for(int K:{-1,1})
        {
            Shape({S*574.,K*539.,291},{154,154,582},Hull|Solid);
            Shape({S*574.,K*539.,106},{166,166,36},Stripe);
            Shape({S*574.,K*539.,535},{222,222,86},Panel);
            Shape({S*492.,K*539.,350},{14,38,268},Beacon);
            Shape({S*574.,K*539.,673},{109,109,199},Enamel|Round);
            Shape({S*574.,K*539.,789},{112,112,43},Lamp|Round);
        }
        Shape({0,0,601},{1539,1443,52},Panel|Solid);
        Shape({0,0,642},{1602,1478,31},Stripe);
        Shape({0,0,557},{343,343,42},Lamp|Round);
        for(int S:{-1,1})
        {
            Shape({328.*S,539.*S,58},{338,125,116},Deck|Solid);
            Shape({328.*S,539.*S,122},{354,144,17},Enamel);
            Shape({0,0,692},{1240,450,81},Hull,FRotator(0,S*37.,0));
        }
    }

    void CausewayLayout()
    {
        Belfries.Id=District-Causeway::First;
        const int R=Belfries.Region();
        const double Mirror=Random.RandRange(0,1)?1.:-1.;
        const bool Reverse=Random.RandRange(0,1)>0;
        bool HasVault=false;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Code=Causeway::Lots[Belfries.Id][Row][Col];
            if(Code=='S'||Code=='p')continue;
            const int Lot=Col+Row*9;
            const FVector Site((Col-4)*Parcel,(Row-4)*Parcel*Mirror,0);
            const double Yaw=90.*Random.RandRange(0,3);
            if(Code=='@'){Rally(Site,Yaw);continue;}
            if(Code=='P'){Hall(Site+FVector(1000,0,0),0,Lot);continue;}
            if(Code=='-'||Code=='>'||Code=='|'){Street(Site,Code=='|'?90.:0.,false);continue;}
            if(Lot%2==0)Surface(Site,Yaw);
            if(Code>='1'&&Code<='3')
            {
                int Index=Code-'1';
                if(Reverse&&Index)Index=3-Index;
                CausewayCourt(Site,FMath::Abs(Site.X)>=FMath::Abs(Site.Y)?0.:90.,Index);
            }
            else if(Code=='X')CausewayTower(Site,Yaw,false,Lot%4);
            else if(Code=='B')CausewayCourt(Site,Yaw,-1);
            else if(Code=='T')Transit(Site,Yaw);
            else if(Code=='H'||Code=='V')
            {
                const double FacingAngle=(Code=='H'?0.:90.)+(Yaw>=180.?180.:0.);
                if((Lot+District)%4==0)SideRoom(Site,FacingAngle,Lot);
                else Building(Site,FacingAngle,Lot);
            }
            else if(Code=='o')Grove(Site,Yaw);
            else
            {
                const int Roll=HasVault?Random.RandRange(0,6):1;
                if(Roll==0)Market(Site,Yaw);
                else if(Roll==1){Vault(Site,Yaw);HasVault=true;}
                else if(Roll==2)Street(Site,Yaw,true);
                else if(Roll==3&&R==2)Grove(Site,Yaw);
                else
                {
                    // Mirrored service bunkers leave a 5.8 m central lane.
                    const double X=Random.RandRange(106,367);
                    Frame(Site,Yaw);
                    for(int S:{-1,1})
                    {
                        const double Z=Random.RandRange(93,183);
                        Shape({S*X,461.*S,Z*.5},{626,267,Z},Hull|Solid);
                        Shape({S*X,461.*S,Z},{642,278,16},Enamel);
                        Shape({S*X,321.*S,Z-31},{473,22,21},Stripe);
                    }
                }
            }
        }
        for(int I=0;I<4;++I)
        {
            const FRotator Rota(0,90.*I,0);
            for(int K:{-1,1})CausewayTower(Rota.RotateVector({11740.,K*4710.,0}),I*90.,true,(I+K+3)%4);
        }
        ObjectiveSites();
    }
