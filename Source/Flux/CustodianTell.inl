namespace PassageInk
{
static const TCHAR* Guidance(const FHostile& B)
{
    const auto& S=B.CrownFight->Beat;
    if(S.Play==SummitDuel::EPlay::Open)return TEXT("WHITE CORE    /    HIT FOR +46%");
    if(S.Play==SummitDuel::EPlay::Shift){
        if(S.Zone==0)return TEXT("ALTITUDE SHIFT    /    WATCH THE WINGS");
        if(S.Zone==1)return TEXT("DIAL SHIFT    /    FOLLOW THE ARROWS");
        return TEXT("STANCE SHIFT    /    WATCH BOTH BLADES");
    }
    if(!S.Live()&&!S.Lit())return TEXT("SHOOT GOLD PORTS TO INTERRUPT");
    const bool Reply=Custodian::Return(S)&&Custodian::CutAge(S)>=Custodian::Tail(S)-.61f;
    if(S.Zone==0){
        if(Reply)return TEXT("RETURN CABLE    /    JUMP");
        if(S.Move==4)return TEXT("DIVING WINGS    /    LEAVE THE LANES");
        return TEXT("LOW CABLE    /    JUMP AS IT PASSES");
    }
    if(S.Zone==1){
        if(Reply)return TEXT("REVERSE    /    JUMP OR USE CYAN HUB");
        return S.Move==4?TEXT("ECLIPSE    /    CYAN HUB IS SAFE"):TEXT("DIAL    /    JUMP OR USE CYAN HUB");
    }
    if(Reply)return TEXT("LOW ECHO    /    JUMP");
    return S.Move>=3?TEXT("CROSS CUT    /    LEAVE BOTH STRIPES"):TEXT("DRAW CUT    /    STEP OFF THE STRIPE");
}
static void Draw(const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& A=*B.CrownFight;
    const FVector Up=FVector::UpVector,Right=Up^A.Direction;
    const auto At=[&](Custodian::V V,float H){return A.Foot+A.Direction*V.X+Right*V.Y+Up*H;};
    Custodian::Paint(A.Beat,float((A.Foot-A.Center).Size2D()),
        [&](Custodian::V P,float H,Custodian::V Q,float Z,int Ink,float Width){
            Line(At(P,H),At(Q,Z),Ink,Width);
        });
    for(int Side=1;Side<=2;++Side)if(Side&A.Beat.Lit()){
        const FVector P=SummitVisual::Target(B,Side)+A.Direction*43.;
        const double Reach=64.-14.*A.Beat.U();
        for(const double S:{-1.,1.}){
            const FVector Tip=P+Right*(S*Reach);
            Line(Tip,Tip-Right*(18.*S)+Up*17.,3,5.);
            Line(Tip,Tip-Right*(18.*S)-Up*17.,3,5.);
        }
    }
}
}
