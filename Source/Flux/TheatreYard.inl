// The Flooded Theatre. The ramp seams are exact multiples of a navigation
// cell, and every valve stays on its own side of the sealed partition.
namespace FluxArena
{
static void RaiseTheatre(FYard& Y,TheatrePlan::FGallery& G,int Variant)
{
    namespace T=TheatrePlan;
    auto& P=G.S;
    P.Dress(Variant);
    Y.District=0;Y.ShrineId=0;Y.Coast=true;Y.Opera=true;Y.Mood=0;Y.Climate=Orbital;
    Y.Frame(FVector::ZeroVector,0.);
    auto Boxed=[&](FVector C,FVector D,int Kind){Y.Shape(C,D,Kind);};
    auto Kit=[&](T::EKit K,FVector C,double Angle=0.,double SX=1.,double SY=1.,double SZ=1.){
        G.Parts[K].Emplace(FRotator(0,Angle,0).Quaternion(),C,FVector(SX,SY,SZ));
    };
    auto Wall=[&](double X,double A,double Top,double D,double W,double H,int K=Panel){
        const FVector Center(X,A,Top+H*.5);
        Boxed(Center,{D,W,H},K|Solid);
        if(Top>190.)Y.Rects.Add({Center,{D*.5,W*.5,H*.5},H>248.?1:0});
    };
    auto Slab=[&](int I,int J,bool Upper){
        const FVector C(512.+I*1024.,512.+J*1024.,Upper?1024.:512.);
        P.Tiles.Add(C);
        Highline::FSpan S;S.Center=C;S.Layer=Upper?3:1;Y.Spans.Add(S);
        Boxed(C-FVector(0,0,32),{1024,1024,64},(Upper&&I>=0?Steel:Deck)|Solid|HighDeck);
        Y.Roofs.Cover(C-FVector(0,0,32),{512,512,32});
        for(int Jt:{-1,1}){
            Boxed(C+FVector(252.*Jt,0,.4),{8,1019,.38},Panel);
            Boxed(C+FVector(0,252.*Jt,.9),{1019,8,.41},Panel);
        }
        if(Upper&&I>=0){
            Boxed(C-FVector(0,0,83),{92,1024,46},Steel);
            Boxed(C-FVector(0,0,83),{1024,78,39},Panel);
        }
    };
    auto Incline=[&](FVector Low,bool Across,bool Upper){
        const FVector Axis=Across?FVector(1,0,0):FVector(0,1,0);
        const auto High=Low+Axis*2048.+FVector(0,0,512);
        P.Ramps.Add({Low,High});
        Highline::FSpan R;
        R.Layer=Upper?4:2;R.Center=Low;R.Axis=Axis;R.Width=448;
        Y.Spans.Add(R);
        const double Angle=Across?0.:90.;
        Y.Frame(Low,Angle);
        const double Long=FMath::Sqrt(2048.*2048.+512.*512.);
        const double Pitch=14.03624346792648;
        const double Depth=Upper?64.:556.;
        Y.Shape({1024.+Depth*256./Long,0,256.-Depth*1024./Long},{Long,924,Depth},
            Deck|HighDeck|Solid,FRotator(Pitch,0,0));
        for(int S:{-1,1}){
            Y.Shape({1024.,476.*S,266.},{2047,68,502},Steel|Solid);
            Y.Shape({1024.,414.*S,264.},{Long,32,18},Stripe,FRotator(Pitch,0,0));
        }
        for(int J=0;J<8;++J){
            const double X=128.+J*256.;
            auto At=[&](double V,double Z){return Low+Axis*X+FVector(-Axis.Y,Axis.X,0)*V+FVector(0,0,X*.25+Z);};
            const auto Q=Y.Facing*FRotator(Pitch,0,0).Quaternion();
            G.Parts[T::Steps].Emplace(Q,At(0.,1.),FVector(1.,1.,1.));
            if(J%3==1)G.Parts[T::Traction].Emplace(Q,At(0.,3.),FVector(1.,1.,1.));
            for(int S:{-1,1}){
                G.Parts[T::Rail].Emplace(Q,At(S*448.,17.),FVector(1.0308,1,1));
                if(J%2==0)Kit(T::Finial,At(S*448.,18.),Angle);
            }
        }
        Y.Frame(FVector::ZeroVector,0.);
    };
    Boxed({0,0,-1540},{115000,115000,82},Panel|Distant);
    Boxed({0,0,-65},{21000,21000,130},Deck|Solid);
    for(int I=0;I<9;++I)for(int J=-9;J<=-3;++J)Slab(I,J,false);
    for(int I=-9;I<9;++I)for(int J=0;J<9;++J){
        if(I==8&&J>=1&&J<=5)continue;
        if(((I>=1&&I<=2)||(I>=6&&I<=7))&&(J==2||J==3||J==6))continue;
        Slab(I,J,true);
    }
    Slab(8,3,false);
    Incline({-2048,-5120,0},true,false);
    Incline({5120,-2048,512},false,true);
    Incline({8704,1024,0},false,false);
    Incline({8704,4096,512},false,true);

    // Continuous chamber dividers and the high water line. The walls rise
    // well above every movement ability. The three moving slabs fill the
    // only openings. Do not let a player skip an act via the service pit.
    Wall(-10240,-5120,0,448,10500,3020,TicketProxy|Steel);
    Wall(-6144,-9920,0,8420,368,2940,TicketProxy|Steel);
    Wall(-6064,-160,0,8360,320,4260,Hull);
    Wall(-2560,-7792,0,320,4352,2520,Panel);
    Wall(-2560,-2224,0,320,4784,2520,Panel);
    Wall(-2560,-5120,680,320,1036,1840,Panel);
    // Blind ramp cheeks. The lower deck cannot be accessed from the side.
    for(int S:{-1,1})Wall(-1180,-5120+S*564.,0,2384,202,1960,Panel);
    Wall(-64,-7616,0,144,3936,3060,Panel);
    Wall(-64,-2070,0,144,5060,3060,Panel);
    Wall(4680,-9280,0,9520,144,3040,Panel);
    Wall(9280,-5340,0,164,8320,3100,Panel);
    Wall(2312,-2560,0,4640,192,2850,Panel);
    Wall(7468,-2560,0,3728,192,2850,Panel);
    Wall(5120,-2560,1192,1036,192,1658,Panel);
    // Under-stair surfaces and floor-edge seals stop diagonal blink skips.
    for(int S:{-1,1})Wall(5120+S*565.,-1160,0,200,2360,2520,Steel);
    Wall(2312,0,0,4640,180,4070,Panel);
    Wall(7468,0,0,3728,180,4070,Panel);
    Wall(5120,-72,0,1064,144,968,Steel);
    Wall(5120,-60,1720,1036,120,2350,Steel);
    Wall(0,2320,0,190,4640,4050,Steel);
    Wall(0,7470,0,190,3720,4050,Steel);
    Wall(0,5120,0,190,1050,978,Panel);
    Wall(0,5120,1704,190,1050,2346,Steel);
    Wall(-4680,9296,0,9550,196,4110,Panel);
    Wall(4660,9280,0,9640,200,3320,Panel);
    Wall(9276,4550,0,180,9260,3320,Panel);
    Wall(-9276,4550,0,180,9260,4110,Panel);
    // Upper gallery maintenance landing. Minimise collision seams under
    // the stair. A knee-wall is enough to describe the accessible edges.
    Wall(8208,2112,0,96,2176,1220,Steel);
    Wall(8208,4096,0,96,1792,1190,Steel);
    Wall(8208,5568,932,96,1152,240,Steel);
    Wall(8704,3090,0,960,90,474,Steel|HighDeck);
    Wall(8704,1010,985,1008,84,194,Steel);
    // Mark the openings with manganese edging. A break in each parapet
    // permits a deliberate hop for the storage tunnel and its fast return.
    for(int I:{1,6})for(int J:{2,6}){
        const double X=(I+1)*1024.,Y0=1024.*J,Y1=Y0+(J==2?2048.:1024.);
        for(int S:{-1,1}){
            const double Yp=S<0?Y0:Y1;
            for(int Tn:{-1,1}){
                Wall(X+Tn*639.,Yp,1024.,762.,76,95,Steel);
                for(int N=0;N<3;++N)Kit(T::Rail,{X+Tn*(383.+N*254.),Yp,1024},0.);
            }
            Wall(X+S*1024.,(Y0+Y1)*.5,1024.,68.,Y1-Y0,94,Steel);
            for(int N=0;N<(J==2?8:4);++N)Kit(T::Rail,{X+1024.*S,Y0+128.+256.*N,1024},90.);
            for(double Yp2:{Y0,Y1})Kit(T::Finial,{X+1024.*S,Yp2,1024},0.);
        }
    }
    #include "TheatreRooms.inl"
    #include "TheatreTrim.inl"
    Y.Frame(FVector::ZeroVector,0.);
}
}
