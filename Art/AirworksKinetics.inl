// Runs without UObjects. Everything exercised here calls the runtime's
// actual layout/governor functions. All lengths are centimetres.
#include "AirworksMotion.h"
#include <array>
#include <chrono>

static FStock Turn(const FStock& Q,const FRoom& R)
{
    return {R.X+R.Cos*Q.X-R.Sin*Q.Y,R.Y+R.Sin*Q.X+R.Cos*Q.Y,R.Z+Q.Z,
            R.Cos?Q.U:Q.V,R.Cos?Q.V:Q.U,Q.H,Q.Wall};
}
static void Negative(const FSurvey& S)
{
    // Marginal casing cannot straddle adjacent returns or float within a window.
    const double H=S.HalfHeight()+8.,W=S.HalfWidth()+6.;
    FStock Whole{S.X-25.*S.NX,S.Y-25.*S.NY,S.Z,S.NX?25.:W,S.NY?25.:W,H,true};
    assert(Test(S,Whole)==ECheck::Wall);
    FStock Short=Whole;
    Short.H-=8.2;
    assert(Test(S,Short)!=ECheck::Wall);
    Whole.Wall=false;
    assert(Test(S,Whole)!=ECheck::Wall);
    Whole.Wall=true;
    Whole.X-=.1*S.NX;Whole.Y-=.1*S.NY;
    assert(Test(S,Whole)!=ECheck::Wall);
    Whole.X+=.1*S.NX;Whole.Y+=.1*S.NY;
    FStock Gap=Whole;
    Gap.H=18.;
    Gap.Z+=45.;
    FStock Below=Gap;Below.Z-=90.;
    assert(!Supported(S,Stock{Gap,Below}));
    const FStock Wire{S.X+17.*S.NX,S.Y+17.*S.NY,S.Z,1.,1.,1.,false};
    assert(!Supported(S,Stock{Whole,Wire}));
    const double Width=S.HalfWidth();
    assert(S.Size>0.&&S.Depth()<=1.&&S.Depth()>0.);
    // Check the true worst corners (see Blender's quantised bounds).
    for(double X:{0.,15.51})for(double Y:{-150.3,S.Long?415.:154.5})
    {
        const double x=S.BaseX()-S.NY*Y*S.Size+S.NX*S.Depth()*X;
        const double y=S.BaseY()+S.NX*Y*S.Size+S.NY*S.Depth()*X;
        assert(std::abs((y-S.Y)*S.NX-(x-S.X)*S.NY)<Width);
        const double Depth=(x-S.X)*S.NX+(y-S.Y)*S.NY;
        assert(Depth>-.0001&&Depth<=15.511);
    }
}
static void ClockTest()
{
    int MaxWrites=0,MaxLamps=0,TotalFanCalls=0,TotalLightCalls=0,TotalFrames=0;
    FSchedule G;
    G.Count=Limit;
    for(int I=0;I<Limit;++I)
        G.Slots[I]={600.+87.*I,(I-5)*120.,206.,-1,0,1.,EBank(I%3),false,false};
    for(double Hz:{15.,24.,30.,60.,90.,120.,144.,240.})
    {
        FGovernor P;
        P.Start(G);
        std::array<int,LampCount> Active{-1,-1};
        std::array<double,LampCount> Power{};
        bool HadPeak=false;
        const double Dt=1./Hz;
        for(int Frame=0;Frame<90.*Hz;++Frame)
        {
            ++TotalFrames;
            int Writes=0,Glints=0;
            const double T=Frame*Dt;
            const bool FlashOff=T>=42.&&T<47.,Stop=T>=10.&&T<19.;
            const FView Eye=T>=73.?FView{9.e5,1.,190.,-1.,0.,0.}:
                      FView{240.*std::sin(T*1.6),751.*std::sin(T*.36),192.,std::cos(T*.44),std::sin(T*.44),0.};
            FDrive Before[Limit];
            std::copy(P.Fans,P.Fans+Limit,Before);
            P.Advance(G,Eye,Dt,!Stop,FlashOff?0.:1.,[&](int I,double Angle){
                assert(!Stop&&I>=0&&I<G.Count&&Angle>=0.&&Angle<360.);
                assert(P.Fans[I].Working);
                ++Writes;
            },[&](int K,int I,double Value){
                assert(K>=0&&K<LampCount&&I>=0&&I<G.Count&&Value>=0.&&Value<=1.);
                if(Active[K]!=I)assert(Power[K]==0.);
                assert(std::abs(Power[K]-Value)<=3.25*Dt+.0001);
                Active[K]=I;Power[K]=Value;
                ++Glints;
            });
            int ActiveFans=0,ActiveLights=0;
            for(int I=0;I<G.Count;++I)
            {
                if(P.Fans[I].Working)++ActiveFans;
                if(Stop)assert(Before[I].Angle==P.Fans[I].Angle);
            }
            for(double A:Power)if(A>.0)++ActiveLights;
            if(ActiveLights==LampCount)
            {
                assert(Active[0]!=Active[1]);
                HadPeak=true;
            }
            if(T>=74.)assert(!ActiveFans&&!ActiveLights&&!Writes&&!Glints);
            if(T>=43.&&T<47.)assert(!ActiveLights);
            assert(ActiveFans<=FullRate&&Writes<=FullRate&&ActiveLights<=LampCount&&Glints<=LampCount);
            MaxWrites=std::max(MaxWrites,Writes);
            MaxLamps=std::max(MaxLamps,ActiveLights);
            TotalFanCalls+=Writes;TotalLightCalls+=Glints;
        }
        assert(HadPeak);
        FSchedule Single;
        Single.Count=1;
        for(int K=0;K<3;++K)
        {
            Single.Slots[0]={1000.,0.,150.,-1,0,1.,EBank(K),false,false};
            P.Start(Single);
            const double Start=P.Fans[0].Angle;
            for(int J=0;J<int(Hz*20.);++J)P.Advance(Single,{0.,0.,150.,1.,0.,0.},Dt,true,0.,
                                                        [](int,double){},[](int,int,double){});
            const double Rate[]={49.,-35.,24.};
            assert(std::abs(std::remainder(P.Fans[0].Angle-Start-20.*Rate[K],360.))<1.e-6);
        }
        Single.Slots[0]={2570.,0.,150.,-1,0,1.,EBank::Smelter,false,false};
        P.Start(Single);
        int Far=0;
        for(int J=0;J<int(Hz*10.);++J)P.Advance(Single,{0.,0.,150.,1.,0.,0.},Dt,true,0.,
                                                    [&](int,double){++Far;},[](int,int,double){});
        assert(Far<=201&&Far>=101);
    }
    std::printf("PASS %d frames 15-240 Hz, max %d fan writes, %d pooled lights, average %.3f / %.3f writes\n",
          TotalFrames,MaxWrites,MaxLamps,double(TotalFanCalls)/TotalFrames,double(TotalLightCalls)/TotalFrames);
}
static void BuildingTest()
{
    const double H[]={527.,504.,638.,642.,883.,693.,768.,1208.,923.,698.};
    const int Districts[]={2,12,15,29,36,42,44,52,64,64};
    const int Style[]={0,0,0,5,2,1,0,0,0,0};
    int MaxSeats=0,MaxTriangles=0,Placed=0,Rotations=0,Resets=0;
    double MaxTime=0.;
    for(int K=0;K<40;++K)
    {
        Stock All;
        std::vector<FRoom> Rooms;
        for(int I=0;I<12;++I)
        {
            const int A=(K+I)%4;
            const int X[]={1,0,-1,0},Y[]={0,1,0,-1};
            const int Type=(K/4+I)%10;
            FRoom R{{Type,I%4,Districts[Type],I%4,I,H[Type]},8900.*(I%4-2),6700.*(I/4-1),512.*(I%2),X[A],Y[A]};
            Rooms.push_back(R);
            Stock Local=WallField(R.Place,Style[Type]);
            for(const auto& B:Local)All.push_back(Turn(B,R));
            for(int Pass=0;Pass<6;++Pass)
                Choose(R.Place,Pass,[&](const FSurvey& S){
                   const auto U=R.Locate(S);
                   assert(Supported(S,Local)==Supported(U,All));
                   Negative(U);++Rotations;
                   return Supported(S,Local);
                });
        }
        std::sort(Rooms.begin(),Rooms.end(),Airworks::Before);
        // Including a sea of unrelated panels bounds the setup path even
        // on a much more detailed arena. Time below only includes seating.
        for(int J=0;J<6400;++J)All.push_back({67827.,-.2,236.,24.,501.,224.,true});
        FSchedule A;
        const auto First=std::chrono::steady_clock::now();
        A.Fit(Rooms.data(),int(Rooms.size()),All);
        const auto Last=std::chrono::steady_clock::now();
        const double Elapsed=std::chrono::duration<double,std::milli>(Last-First).count();
        MaxTime=std::max(MaxTime,Elapsed);
        assert(A.Count<=Limit&&A.Count>=8&&A.Triangles<=FaceBudget);
        FSchedule Again;
        std::reverse(All.begin(),All.end());
        Again.Fit(Rooms.data(),int(Rooms.size()),All);
        assert(Again.Count==A.Count&&Again.Triangles==A.Triangles);
        int Cost=0;
        for(int J=0;J<A.Count;++J)
        {
            const FSurvey& Site=A.Slots[J];
            assert(Supported(Site,All));
            assert(Again.Slots[J].X==Site.X&&Again.Slots[J].Y==Site.Y&&Again.Slots[J].Bank==Site.Bank);
            for(int U=0;U<J;++U)assert(Test(Site,Reserved(A.Slots[U]))==ECheck::Away);
            Cost+=Faces(Site.Bank,Site.Long);
        }
        assert(Cost==A.Triangles);
        Placed+=A.Count;
        MaxSeats=std::max(MaxSeats,A.Count);MaxTriangles=std::max(MaxTriangles,Cost);
        A.Fit(nullptr,0,All);
        assert(!A.Count&&!A.Triangles);
        ++Resets;
    }
    std::printf("PASS %d rotations, %d multibuilding mounts, %d rebuilds. High water %d cabinets / %d tris. Worst fit %.3f ms *host only*\n",
        Rotations,Placed,Resets,MaxSeats,MaxTriangles,MaxTime);
}
