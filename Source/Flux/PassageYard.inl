// Separate short sorties. The first two rise from a low forecourt. In
// the third the upper rooftops shelter a walkable two-entry service level.
namespace FluxArena::PassageSites
{
namespace P=PassagePlan;
struct FBuilder
{
    FYard& Y;
    P::FKit& Kit;
    P::FSite& S;
    int D,V;
    FBuilder(FYard& Yard,P::FKit& Target):Y(Yard),Kit(Target),S(Target.S),D(S.Destination()),V(S.Variant()){}

    void Place(P::EPiece Key,FVector At,double Angle=0.,double Wide=1.,double Long=1.,double Tall=1.)
    {
        Kit.Parts[Key].Emplace(FRotator(0,Angle,0).Quaternion(),At,FVector(Wide,Long,Tall));
    }
    void Motor(P::EMotion Key,FVector At,double Angle=0.,double Scale=1.)
    {
        Kit.Motors[Key].Emplace(FRotator(0,Angle,0).Quaternion(),At,FVector(Scale));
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
    void TreeAt(double X,double B,double Z,double Angle=0.)
    {
        Prop(P::Tree,X,B,Z,Angle,156,156,644);
        Place(P::Shrub,{X,B,Z},Angle+82.,.68,.79,.57);
    }
    void Cabin(double X,double B,double Z,double Angle)
    {
        Prop(P::House,X,B,Z,Angle,1100,1400,982);
        Place(P::Roof,{X,B,Z+946},Angle);
        const auto R=FRotator(0,Angle,0).Quaternion();
        const auto Front=FVector(X,B,Z)+R.RotateVector({556,0,0});
        Place(P::Window,Front+FVector(0,0,168),Angle);
        Place(P::Sign,Front+FVector(0,0,654),Angle);
        Motor(P::Flap,Front+R.RotateVector({57,480,822}),Angle,.79);
        Kit.Lamps.Add(Front+R.RotateVector({280,0,541}));
    }
    void Booth(double X,double B,double Z,double Angle){Prop(P::Wares,X,B,Z,Angle,380,862,305);}
    void Barrier(double X,double B,double Z,double Angle=0.){Prop(P::Barrier,X,B,Z,Angle,290,728,122);}
    void Crate(double X,double B,double Z,double Angle=0.){Prop(P::Crate,X,B,Z,Angle,280,356,149);}
    void Plinth(double X,double B,double Z,double Angle=0.){Prop(P::Column,X,B,Z,Angle,352,352,682);}
    void Seat(double X,double B,double Z,double Angle=0.){Prop(P::Bench,X,B,Z,Angle,256,580,101);}

    void Deck(int X0,int X1,int Y0,int Y1,bool Under=false)
    {
        // The solid fill stops players and AI falling under either plateau.
        // Rain Street has clear head height throughout its lower passage.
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
                Block(Side.X,Side.Y,0.,Facing==90.?68.:256.,Facing==90.?256.:68.,H,Steel);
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
                Place(P::Wall,O+Q.RotateVector({37,A,0}),Yaw,1.,Width/(N/4)/1024.,1.72);
            }
        }
    }
    void WallAlong(double X,double B,double Z,double Width,double Yaw,double H)
    {
        const bool E=Yaw==0||Yaw==180;
        Block(X,B,Z,E?136.:Width,E?Width:136.,H,D==2?Steel:Panel);
        const auto Q=FRotator(0,Yaw,0).Quaternion();
        const int N=FMath::Max(1,int((Width+980.)/1024.));
        for(int I=0;I<N;++I){
            auto At=FVector(X,B,Z)+Q.RotateVector({71,-Width*.5+(I+.5)*Width/N,0.});
            Place(P::Wall,At,Yaw,.30,Width/N/1024.,H/744.);
        }
    }
    void Gate(double Min,double Max)
    {
        const bool Across=D==0;
        const double Aim=Across?90.:0.;
        const auto Center=S.Gate;
        const double L=Across?Center.X:Center.Y;
        for(int I:{-1,1}){
            const double A=I<0?Min:L+512.,B=I<0?L-512.:Max;
            const int N=FMath::Max(1,int((B-A+950.)/1024.));
            const double W=(B-A)/N;
            for(int J=0;J<N;++J){
                const double Side=A+(J+.5)*W;
                const FVector Slot=Across?FVector(Side,Center.Y,0.):FVector(Center.X,Side,0.);
                const double NearGate=FMath::Abs(Side-L);
                const int Segment=I<0?N-J-1:J;
                const bool Tower=Segment==2||(Segment+V)%5==4;
                const double Height=Center.Z+(NearGate<1600.?1390.:Tower?1710.:
                     D==1&&Side>1100.?1620.:D==2?1060.:1110.+((J+V)%3)*103.);
                Block(Slot.X,Slot.Y,0.,Across?W:282.,Across?282.:W,Height,D==1?Hull:Steel);
                const auto Top=Slot+FVector(0,0,Height);
                Place(P::Lintel,Top,Aim,1.69,W/991.,1.);
                if(Tower&&D!=2)Place(P::Firepan,Top+FVector(0,0,61),Aim,1.16,1.16,1.24);
                for(int K:{-1,1}){
                    const double Yaw=Aim+(K<0?180.:0.);
                    const auto Q=FRotator(0,Yaw,0).Quaternion();
                    const auto Face=Slot+Q.RotateVector({151,0,0});
                    Place(P::Wall,Face,Yaw,1.,W/1024.,Height/744.);
                    if(NearGate>1460.){
                        if(Tower||Segment==1){
                            Place(P::Frieze,Face+Q.RotateVector({58.,0,Center.Z+(Height-Center.Z)*.53}),Yaw,.97,W/997.,.95);
                        }else if(Segment%2==0){
                            Place(P::Sign,Face+Q.RotateVector({52,0,Center.Z+(Height-Center.Z)*.56}),Yaw,.74,.77,.75);
                        }
                    }
                }
            }
        }
        if(Center.Z>0.)Block(Center.X,Center.Y,0.,Across?1032.:282.,Across?282.:1032.,Center.Z-36.,Steel);
        Block(Center.X,Center.Y,Center.Z+678.,Across?1032.:282.,Across?282.:1032.,790.,Steel);
        Place(P::Lintel,Center+FVector(0,0,1437),Aim,1.55,1.48,1.15);
        Place(P::Roofline,Center+FVector(0,0,1506),Aim+180.,1.25,1.39,1.22);
        for(int J:{-1,1}){
            const double Angle=Aim+(J<0?180.:0.);
            const auto Q=FRotator(0,Angle,0).Quaternion();
            auto Mount=Center+Q.RotateVector({151,0,0});
            Place(P::Portal,Mount,Angle);
            Place(P::Crest,Mount+FVector(0,0,1050.),Angle);
            Kit.Lamps.Add(Mount+Q.RotateVector({351.,0,575.}));
        }
    }


    // Promenade markings are inlaid under the player's toes. Avoid a
    // dashed trail across the boss court which might read as damage.
    void StripeRow(double X,double B,double Z,int N,double Angle)
    {
        const auto Q=FRotator(0,Angle,0).Quaternion();
        for(int I=0;I<N;++I){
            const auto At=FVector(X,B,Z+3.6)+Q.RotateVector({I*797.,0,0});
            Place(P::Runner,At,Angle);
            for(int Sgn:{-1,1})Place(P::Trace,At+Q.RotateVector({0,359.*Sgn,.6}),Angle);
        }
    }

    void Pediment(double X,double B,double Z,double Angle)
    {
        Prop(P::Shrine,X,B,Z,Angle,1190,1350,915);
        Place(P::Crest,FVector(X,B,Z+471)+FRotator(0,Angle,0).Quaternion().RotateVector({627,0,0}),Angle,1.09,1.09,1.06);
        Motor(P::Array,{X,B,Z+1642.},Angle);
        Motor(P::Rotor,{X,B,Z+(D==0?1274.:1642.)},Angle);
        Kit.Lamps.Add(FVector(X,B,Z+953)+FRotator(0,Angle,0).Quaternion().RotateVector({653,0,0}));
    }
    void Platform(double X,double B,double Z,double Angle)
    {
        const bool Cross=Angle==90.||Angle== -90.;
        Block(X,B,Z,Cross?1540.:1290.,Cross?1290.:1540.,836.,Panel|TicketProxy);
        Place(P::Station,{X,B,Z},Angle,.904,.978,1.);
        const auto Q=FRotator(0,Angle,0).Quaternion();
        const auto At=FVector(X,B,Z)+Q.RotateVector({604.,0,0});
        Place(P::Sign,At+FVector(0,0,600),Angle);
        Place(P::Axle,At+FVector(0,0,817),Angle);
        Motor(P::Spool,At+Q.RotateVector({132.,0,817.}),Angle);
        Kit.Lamps.Add(At+Q.RotateVector({364.,0,551.}));
    }

    // The lines share piers, but counter-run on separate haul ropes.
    // No invisible collisions, passengers or moving navigation surfaces.
    void Haul()
    {
        const auto Path=Kit.Right-Kit.Left;
        const double Length=Path.Size2D();
        const double Angle=D==0?0.:90.;
        const auto Q=FRotator(0,Angle,0).Quaternion();
        const double Gap=P::FClock::Spread;
        for(int J=0;J<2;++J){
            const auto Head=J==0?Kit.Left:Kit.Right;
            const double H=Head.Z+107.;
            Y.Shape(Head+FVector(0,0,93),{194,1126,127},Bark,FRotator(0,Angle,0));
            for(int Side:{-1,1}){
                const auto Foot=Head+Q.RotateVector({0,462.*Side,0});
                Y.Shape({Foot.X,Foot.Y,H*.5-1120.},{129,114,H+2240.},Steel);
                for(int K=0;K<3;++K)
                    Y.Shape(Foot+FVector(0,0,-626.*K-130.),{170,151,51},Stripe);
                Place(P::Lamp,Foot+FVector(0,0,155.),Angle+180.*J);
            }
            const double Offset=J==0?-Gap:Gap;
            auto Cable=[&](double A){return Kit.Left+Path*A+Q.RotateVector({0,Offset,-P::FClock::Sag(D,A)});};
            const int N=D==2?1:24;
            for(int K=0;K<N;++K){
                const auto A=Cable(double(K)/N),B=Cable((K+1.)/N);
                const double Slope=P::FClock::Grade(D,(K+.5)/N,Length,Path.Z);
                const double W=D==2?66.:12.;
                Y.Shape((A+B)*.5,{(B-A).Size()+2.,W,W},D==2?Steel:Bark,FRotator(Slope,Angle,0));
                if(D==2)Y.Shape((A+B)*.5+FVector(0,0,-28),{(B-A).Size(),74,16},Beacon,FRotator(0,Angle,0));
            }
            Motor(P::Vehicle,Cable(P::FClock::Trip(D,2.+V,J)),Angle+J*180.);
        }
    }

    #include "PassagePeak.inl"
    #include "PassageDig.inl"
    #include "PassageNight.inl"

    void Build()
    {
        Y.District=0;Y.ShrineId=0;Y.Play=D;Y.Mood=V;
        Y.Climate=D==0?Glacier:D==1?Foundry:Orbital;
        Y.Frame(FVector::ZeroVector,0.);
        Y.Shape({0,0,-2360},{132000,132000,128},Panel|Distant);
        Y.Shape({0,0,-64},{20060,20060,128},(D==0?DeckTone():D==1?Hull:Panel)|Solid);
        switch(D){
        case 0:Peak();break;
        case 1:Dig();break;
        default:Night();break;
        }
        for(int I=0;I<3;++I){
            const auto P0=S.Switch[I];
            for(int J=0;J<=I;++J){
                const auto At=P0+FVector(0,J*47.-23.5*I,4.);
                Place(P::Trace,At+FVector(-167.,0,0),0.,.115,.65,.75);
            }
            Place(P::Edge,P0+FVector(0,0,4.),0.,.66,.66,.55);
        }
        Place(P::Edge,S.Secret+FVector(0,0,4.),0.,.66,.66,.55);
        Place(P::Edge,S.Exit+FVector(0,0,4.),0.,.88,.88,.81);
        Place(P::Edge,S.Center+FVector(0,0,3.1),0.,1.8,1.8,.81);
        for(int I=0;I<16;++I){
            const auto Q=FRotator(0,I*22.5,0).Quaternion();
            Place(P::Trace,S.Boss+Q.RotateVector({1660.,0,4.}),I*22.5+90.,.69,.78,.71);
        }
        Y.Frame(FVector::ZeroVector,0.);
    }
};
static void Raise(FYard& Y,P::FKit& G,int Cut)
{
    G.S.Dress(Cut);
    FBuilder(Y,G).Build();
}
}
