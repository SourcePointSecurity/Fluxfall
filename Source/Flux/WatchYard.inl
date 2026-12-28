namespace FluxArena::WatchSites
{
namespace P=WatchPlan;
struct FBuilder
{
    FYard& Y;
    P::FKit& Kit;
    P::FSite& S;
    int D;
    FBuilder(FYard& Yard,P::FKit& Target):Y(Yard),Kit(Target),S(Target.S),D(S.Id){}

    double Unit(P::EPiece Key) const
    {
        switch(Key){
            case P::Stack:return 9.2;
            case P::Sea:case P::Nimbus:case P::Needle:case P::Shell:case P::Cliff:case P::Skyline:return 8.;
            case P::Spire:return 6.;
            case P::Pylon:case P::Orbit:case P::Triumph:return 4.;
            case P::Works:return 3.;
            case P::Arch:case P::Bridge:case P::Balcony:return 3.;
            case P::Column:case P::Frame:return 2.;
            default:return 1.;
        }
    }
    void Place(P::EPiece Key,FVector At,double Angle=0.,double Wide=1.,double Long=1.,double Tall=1.)
    {
        Kit.Parts[Key].Emplace(FRotator(0,Angle,0).Quaternion(),At,FVector(Wide,Long,Tall)*Unit(Key));
    }
    void Motor(P::EMotion Key,FVector At,double Angle=0.,double Scale=1.)
    {
        Kit.Motors[Key].Emplace(FRotator(0,Angle,0).Quaternion(),At,FVector(Scale*(Key==P::Crown||Key==P::Drop||Key==P::Screen?2.:Key==P::Swarm?4.:1.)));
    }
    void Block(double X,double B,double Floor,double W,double L,double H,int Finish=Panel)
    {
        const FVector Center(X,B,Floor+.5*H);
        Y.Shape(Center,{W,L,H},Finish|Solid);
        if(H>90.&&Floor<899.&&!(Finish&HighDeck))
            Y.Rects.Add({Center,{W*.5,L*.5,H*.5},H>210.?1:0});
    }
    void Prop(P::EPiece Key,double X,double B,double Z,double Angle,double Width,double Len,double Height)
    {
        const bool Side=Angle==90.||Angle==-90.;
        Block(X,B,Z,Side?Len:Width,Side?Width:Len,Height,Panel|TicketProxy);
        Place(Key,{X,B,Z},Angle);
    }
    void Deck(int X0,int X1,int Y0,int Y1,bool Under=false)
    {
        // The solid fill stops players and AI falling under either plateau.
        // The north mine bridge has clear head height throughout its lower passage.
        if(!Under)Block((X0+X1)*512.,(Y0+Y1)*512.,0.,(X1-X0)*1024.-64.,(Y1-Y0)*1024.-64.,456.,D==0?Bark:Hull);
        for(int I=X0;I<X1;++I)for(int J=Y0;J<Y1;++J){
            FVector At(512.+1024.*I,512.+1024.*J,512);
            S.Tiles.Add(At);
            Highline::FSpan Span;Span.Layer=1;Span.Center=At;Y.Spans.Add(Span);
            Y.Shape(At-FVector(0,0,28),{1024,1024,56},(D==0?DeckTone():D==1?Panel:Steel)|Solid|HighDeck);
            Y.Roofs.Cover(At-FVector(0,0,28),{512,512,28});
            Place(P::Tile,At+FVector(0,0,1.4),90.*((I*I+J*J)%4));
            if(Under){
                Y.Shape(At-FVector(0,0,86),{93,1023,60},Steel);
                Y.Shape(At-FVector(0,0,86),{1023,81,60},Panel);
            }
        }
    }
    int DeckTone()const{return FluxArena::Deck;}
    void Ramp(FVector Low,double Facing)
    {
        // Solid-incline normal offsets keep both endpoints flush with
        // their walk surfaces. A +X, +Y or reversed climb spans 32 cells.
        const auto Q=FRotator(0,Facing,0).Quaternion();
        const auto Axis=Q.RotateVector({1,0,0});
        Highline::FSpan R;R.Layer=2;R.Center=Low;R.Axis=Axis;R.Width=448.;Y.Spans.Add(R);
        const FVector End=Low+Axis*2048.+FVector(0,0,512);
        S.Ramps.Add({Low,End});
        const double Slope=14.03624346792648,Length=std::sqrt(2048.*2048.+512.*512.);
        Y.Frame(Low,Facing);
        Y.Shape({1024.+556.*256./Length,0,256.-556.*1024./Length},{Length,920,556},
            DeckTone()|Solid|HighDeck,FRotator(Slope,0,0));
        for(int U:{-1,1})Y.Shape({1024.+731.*256./Length,U*468.,281.-731.*1024./Length},
            {Length,68,731},Steel,FRotator(Slope,0,0));
        Y.Frame(FVector::ZeroVector,0.);
        const auto Heading=Q*FRotator(Slope,0,0).Quaternion();
        auto At=[&](double X,double B,double Lift){return Low+Q.RotateVector({X,B,X*.25+Lift});};
        for(int I=0;I<8;++I){
            const double X=128.+I*256.;
            Kit.Parts[P::Tread].Emplace(Heading,At(X,0,2),FVector(1.03,1.,1.));
            if(I==1||I==5)Kit.Parts[P::Arrow].Emplace(Heading,At(X,0,5),FVector(1.,1.,1.));
            for(int Sign:{-1,1}){
                const auto Side=At(X,468.*Sign,0);
                const double H=Side.Z+108.;
                Block(Side.X,Side.Y,0.,(Facing==90.||Facing==-90.)?68.:256.,(Facing==90.||Facing==-90.)?256.:68.,H,Steel|TicketProxy);
                const auto PlateAt=At(X,508.*Sign,41.);
                Kit.Parts[P::Fillet].Emplace(FRotator(0,Facing+90.*Sign,Sign*Slope).Quaternion(),PlateAt,FVector(1.));
                Kit.Parts[P::Rail].Emplace(Heading,At(X,468.*Sign,19.),FVector(1.036,1.,1.));
                if(I%2==0)Place(P::Post,At(X-112.,468.*Sign,18.),Facing);
            }
        }
        for(int Sign:{-1,1}){
            const auto A=At(-333.,326.*Sign,0.);
            Place(P::Runner,{A.X,A.Y,2.},Facing,.67,.35,.66);
        }
    }

    // Deliberately high collision at the inaccessible horizon. Every
    // traversable contact has an opaque apron or a visible railing.
    void Fence(double X,double B,bool East,double Width,double Z,double Yaw,bool Parapet=true)
    {
        Block(X,B,0.,East?94.:Width,East?Width:94.,3400.,TicketProxy|Panel);
        const int N=int(Width/256.);
        const auto Q=FRotator(0,Yaw,0).Quaternion();
        const auto O=FVector(X,B,Z);
        if(Parapet){
            for(int I=0;I<N;++I){
                const double A=-Width*.5+(I+.5)*Width/N;
                Place(P::Rail,O+Q.RotateVector({50,A,0}),Yaw+90.,Width/N/255.,1.,1.);
                if(I%4==0)Place(P::Post,O+Q.RotateVector({50,A-109.,0}),Yaw);
            }
        }else{
            for(int I=0;I<N/4;++I){
                const double A=-Width*.5+(I+.5)*Width/(N/4);
                if(std::abs(A)<1310.){
                    Place(P::Rail,O+Q.RotateVector({46,A,0}),Yaw+90.,3.96,1.,1.);
                }else{
                    Place(P::Wall,O+Q.RotateVector({37,A,0}),Yaw,1.,Width/(N/4)/1024.,1.58);
                }
            }
        }
    }
    static FVector Spin(double Yaw,FVector At)
    {return FRotator(0,Yaw,0).Quaternion().RotateVector(At);}
    double Bearing(int I) const {return I*90.;}
    void Icon(P::EPiece Key,FVector At,double Yaw,double Scale=1.)
    {Place(Key,At,Yaw,Scale,Scale,Scale);}
    void Stand(double X,double B,double Z,double Angle)
    {
        Prop(P::Building,X,B,Z,Angle,1100.,1390.,835.);
        Place(P::Attic,{X,B,Z+827.},Angle);
        const FVector Face=FVector(X,B,Z+355.)+Spin(Angle,{541,0,0});
        Place(P::Window,Face,Angle);
        Place(P::Frieze,Face+FVector(0,0,326.),Angle);
        for(int I:{-1,1}){
            auto Hook=Face+Spin(Angle,{56,I*578.,459.});
            Motor(P::Banner,Hook,Angle,.66);
            Place(P::Lamp,Hook-FVector(0,0,312),Angle);
        }
    }
    void TreeAt(double X,double B,double Z,double Angle)
    {
        Prop(P::Tree,X,B,Z,Angle,224.,224.,771.);
        Place(P::Spray,{X,B,Z},Angle,.85,.85,.8);
    }
    void Pillar(double X,double B,double Z,double Angle=0.)
    {Prop(P::Column,X,B,Z,Angle,400.,400.,1190.);}
    void Blockade(double X,double B,double Z,double Angle=0.)
    {Prop(P::Barricade,X,B,Z,Angle,320.,816.,148.);}
    void Tote(double X,double B,double Z,double Angle=0.)
    {Prop(P::Chestnut,X,B,Z,Angle,376.,474.,205.);}
    void Bundle(double X,double B,double Z,double Angle=0.)
    {Prop(P::Sacks,X,B,Z,Angle,329.,395.,107.);}
    void Tower(FVector At,double Yaw,double Scale=1.)
    {
        // Kinetic landmarks are outside play. Sockets share the tower rotation.
        const auto Pin=At+Spin(Yaw,{428.*Scale,0,1620.*Scale});
        Icon(P::Pylon,At,Yaw,Scale);
        Icon(P::Axle,Pin,Yaw,Scale);
        Motor(P::Crown,Pin+Spin(Yaw,{152.*Scale,0,0}),Yaw,Scale);
        Motor(P::Bearing,Pin+Spin(Yaw,{244.*Scale,0,0}),Yaw,Scale);
        Motor(P::Drop,Pin+Spin(Yaw,{575.*Scale,0,-442.*Scale}),Yaw,Scale);
    }
    void Cliffs()
    {
        for(int I=0;I<22;++I){
            const double A=I*(360./22.)+6.;
            auto P0=Spin(A,{17600.+(I*433)%3881,0,-3790.});
            Place(P::Stack,P0,A+77.,.71+(I%4)*.19,.81+(I%3)*.15,.53+(I%5)*.117);
            auto P1=Spin(A+5.,{23870.+(I*641)%5021,0,-3700.});
            Icon(P::Skyline,P1,A+185.,.65+(I%4)*.17);
            if((I%3)!=1&&(D!=2||I%4==0)){
                const double R=23180.+((I+3)*1301)%8600;
                const auto Hook=Spin(A-8.,{R,0,4850.+((I+1)*1827)%9410});
                const double U=.71+.18*(I%4);
                if(D==0)Place(P::Nimbus,Hook,A+17.*(I%3),U,1.11,.8+.16*(I%4));
                else Icon(P::Nimbus,Hook,72.+A,.69+.18*(I%3));
            }
            if(I%2==0){
                P0=Spin(A+9.,{14650.,0,-2570.});
                Icon(P::Needle,P0,177.+A,.53+(I%4)*.12);
            }
        }
    }
    void Opening(int I,double Radius)
    {
        const double A=Bearing(I);
        const auto Portal=Spin(A,{Radius+330.,0,0});
        Place(P::Arch,Portal,A+180.);
        Motor(P::Screen,Portal+Spin(A,{419.,0,0}),A+180.);
        if(D!=1||I%2==0)Icon(P::Triumph,Portal+Spin(A,{D==1?3610.:1683.,0,-103.}),A+180.,D==1?1.32:1.);
        for(int K:{-1,1}){
            const auto At=Spin(A,{Radius+(D==1?1125.:821.),K*(D==0?6260.:D==2?6580.:3290.),D==1?583.:-83.});
            Icon(P::Works,At,A+180.,D==1?1.39:1.);
        }
        Place(P::Insignia,Portal+Spin(A,{-155.,0,1380.}),A+180.);
        const auto Top=Portal+Spin(A,{-514.,0,992.});
        Motor(P::Marquee,Top,A+180.);
        for(int Side:{-1,1}){
            const auto Post=Portal+Spin(A,{-523.,Side*1460.,0});
            Place(P::Frame,Post,A+180.);
            Motor(P::Lever,Post+FVector(0,0,663),A+180.);
            Motor(P::Signal,Post+Spin(A,{-69.,0,314.}),A+180.);
            Block(Post.X,Post.Y,0,232.,240.,1180.,TicketProxy|Steel);
            Kit.Lamps.Add(Post+Spin(A,{-214.,0,439.}));
        }
        // Four lane markings, with one through four vanes aiming out of the hub.
        for(int K=0;K<=I;++K)
            Place(P::Wedge,Spin(A,{1850.,(K-.5*I)*134.,2.8}),A);
        for(int K=0;K<5;++K){
            const auto Ground=Spin(A,{2250.+K*910.,0,1.75});
            Place(P::Course,Ground,A);
        }
        Place(P::Track,Spin(A,{Radius-567.,0,2.}),A+180.);
    }
    void Hub()
    {
        // Flush etched floor traces; no object blocks the generator, shop,
        // defenses or radial attacks here. The weapon station owns its models.
        Place(P::Plate,{0,0,2.},0.);
        for(int I=0;I<12;++I){
            const double A=I*30.;
            Place(P::Runner,Spin(A,{1100.,0,2.35}),A+90.,1.,.76,.91);
        }
        for(int I=0;I<4;++I)Icon(P::Orbit,{0,0,3.3},90.*I);
        for(int J=0;J<S.Springs;++J){
            const auto At=S.SpringAt[J];
            const double A=D==0?-135.+180.*J:D==1?-90.:142.65-180.*J;
            Motor(P::Pad,At+FVector(0,0,3.6),A);
            Motor(P::Brace,At+FVector(0,0,8.3),A);
        }
    }
    // Vertical inner-face liners. Flush with the actual deck solid,
    // with a continuous upper sill to identify a clean drop.
    void Liner(FVector AT,double Yaw,int N)
    {
        for(int K=0;K<N;++K)
            Icon(P::Strut,AT+Spin(Yaw,{0,(K-.5*(N-1))*1024.,0}),Yaw);
    }
    void Pave(int X0,int X1,int Y0,int Y1)
    {
        for(int I=X0;I<X1;++I)for(int J=Y0;J<Y1;++J){
            const FVector P0={512.+1024.*I,512.+1024.*J,.71};
            bool Show=true;
            for(const auto& T:S.Tiles)if(T.X==P0.X&&T.Y==P0.Y&&D!=1)Show=false;
            if(Show)Place(P::Tile,P0,90.*((I*I+J*J)%4));
        }
    }
    void Border(int X,int B,bool Sky)
    {
        const double W=1024.*X,H=1024.*B;
        Fence(W,0,true,H*2.,0.,180.,Sky);
        Fence(-W,0,true,H*2.,0.,0.,Sky);
        Fence(0,H,false,W*2.,0.,-90.,Sky);
        Fence(0,-H,false,W*2.,0.,90.,Sky);
        for(int I=0;I<4;++I)Opening(I,I%2?H:W);
        Pave(-X,X,-B,B);
    }
    #include "WatchMill.inl"
    #include "WatchJade.inl"
    #include "WatchBrass.inl"
    void Build()
    {
        Y.District=0;
        Y.ShrineId=0;Y.Garrison=D;Y.Mood=D==1?0:1;
        Y.Climate=D==0?Glacier:D==1?Orbital:Foundry;
        Y.Frame(FVector::ZeroVector,0.);
        Y.Shape({0,0,-3900},{132000,132000,128},Panel|Distant);
        Y.Shape({0,0,-85},{20060,20060,170},(D==0?DeckTone():D==1?Panel:Hull)|Solid);
        switch(D){
        case 0: Mill();break;
        case 1: Jade();break;
        default: Brass();break;
        }
        Hub();
        Y.Frame(FVector::ZeroVector,0.);
    }
};
static void Raise(FYard& Y,P::FKit& Kit,int Choice)
{
    Kit.S.Dress(Choice);
    FBuilder(Y,Kit).Build();
}
}
