// Included inside SummitCombat alongside the other duel warnings.
namespace GardenInk
{
static const TCHAR* Guidance(const FHostile& B)
{
    const auto& C=B.CrownFight->Beat;
    if(C.Play==SummitDuel::EPlay::Open)return TEXT("WHITE HEART    /    HIT THE CORE    +46%");
    if(C.Play==SummitDuel::EPlay::Shift)return TEXT("REGROWING    /    WATCH BOTH BUDS");
    if(!C.Lit()&&!C.Live())return TEXT("SHOOT GOLD BUDS TO INTERRUPT");
    if(C.Zone==0)
        return C.Move==4?TEXT("DOUBLE WAKE    /    STEP OUT OF THE LANES"):
            TEXT("WATER HAMMER    /    JUMP OR SIDESTEP");
    if(C.Zone==1)
        return C.Move==4?TEXT("HOLLOW BLOOM    /    STAND IN THE BLUE EYE"):
            TEXT("FALLING NECTAR    /    LEAVE THE CIRCLES");
    if(C.Move==4)return TEXT("STORM RAKE    /    STAND BETWEEN THE BANDS");
    return C.Move==3?TEXT("FORK LIGHTNING    /    STEP CLEAR OF THE CROSS"):
        TEXT("THUNDER LINE    /    MOVE OFF THE STRIPE");
}
static void Draw(const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& A=*B.CrownFight;
    if(B.HP<=0||(!A.Beat.Lit()&&!A.Beat.Live()))return;
    const auto D=A.Direction,U=FVector::UpVector,R=U^D;
    auto Local=[&](int Slot)
    {
        const auto P=SummitVisual::Muzzle(B,Slot)-A.Center;
        return TideGarden::V{float(P|D),float(P|R),float(P.Z)};
    };
    auto WorldPoint=[&](TideGarden::V V){return A.Center+D*V.X+R*V.Y+U*V.Z;};
    TideGarden::Draw(A.Beat,float((A.Foot-A.Center).Size2D()),float(A.Foot.Z-A.Center.Z),Local(1),Local(2),
        [&](TideGarden::V P,TideGarden::V Q,int Color,float Width){Line(WorldPoint(P),WorldPoint(Q),Color,Width);});
    for(int K=1;K<=2;++K)if(K&A.Beat.Lit())
    {
        const FRotator Aim(0,B.Turn,0);
        const FVector Center=SummitVisual::Target(B,K)+Aim.Vector()*42.;
        const FVector Side=Aim.RotateVector(FVector(0,1,0));
        const double Extent=64.-9.*A.Beat.U();
        // Brackets deliberately leave the centre clear of the aim dot.
        for(int J=-1;J<=1;J+=2)
        {
            const auto End=Center+Side*(Extent*J);
            Line(End,End-Side*(11.*J)+U*15.,0,4);
            Line(End,End-Side*(11.*J)-U*15.,0,4);
        }
    }
}
}
