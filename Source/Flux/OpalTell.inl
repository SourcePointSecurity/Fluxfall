namespace OpalInk
{
static const TCHAR* Guidance(const FHostile& B)
{
    const auto& C=B.CrownFight->Beat;
    if(C.Play==SummitDuel::EPlay::Open)return TEXT("PEARL OPEN    /    HIT THE HEART    +46%");
    if(C.Play==SummitDuel::EPlay::Shift)
        return C.Stage==2?TEXT("FINAL ACT    /    THREE PULSES"):TEXT("SECOND ACT    /    TWO PULSES");
    if(!C.Lit()&&!C.Live())return TEXT("BREAK GOLD BATONS TO INTERRUPT");
    const int K=OpalScore::Showing(C);
    if(C.Move==4)
    {
        if(K==1)return TEXT("RETURN    /    INSIDE THE CYAN CIRCLE");
        if(K==2)return TEXT("FINALE    /    OUT OF THE RED CIRCLE");
        return C.Stage?TEXT("REFRAIN    /    STEP OUT THEN BACK IN"):TEXT("REFRAIN    /    LEAVE THE CIRCLE");
    }
    if(C.Move==3)
        return K==1?TEXT("TURN    /    MOVE FORWARD OR BACK"):TEXT("DUET    /    SIDESTEP THE DIAMOND");
    return TEXT("RIPTIDE    /    JUMP OR SIDESTEP EACH LINE");
}
static void Draw(const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& A=*B.CrownFight;
    if(!A.Beat.Lit()&&!A.Beat.Live())return;
    const FVector U=FVector::UpVector,R=U^A.Direction;
    auto At=[&](OpalScore::XY P,float Height){return A.Foot+A.Direction*P.X+R*P.Y+U*Height;};
    OpalScore::Draw(A.Beat,[&](OpalScore::XY P,float H,OpalScore::XY Q,float Z,int Color,float Width)
    {
        Line(At(P,H),At(Q,Z),Color,Width);
    });
    for(int K=1;K<=2;++K)if(A.Beat.Lit()&K)
    {
        const FVector Pin=SummitVisual::Target(B,K)+A.Direction*44.;
        for(int D:{-1,1})
        {
            const FVector End=Pin+R*(D*(64.-11.*A.Beat.U()));
            Line(End,End-R*(D*12.)+U*15.,0,4);
            Line(End,End-R*(D*12.)-U*15.,0,4);
        }
    }
}
}
