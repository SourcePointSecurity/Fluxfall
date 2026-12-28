namespace Detail
{
static void Sound(AField& F,const FHostile& B,int Cue,float Volume)
{
    FluxWorldSound(F.GetWorld(),(B.Type?633:628)+Cue,B.At(123),Volume,3250.f);
}
static void Spit(AField& F,FHostile& B,int Side)
{
    const FVector From=Eye(B);
    const FVector Right=FVector::UpVector^(B.Lock-From).GetSafeNormal2D();
    const FVector To=B.Lock+Right*(Side*141.);
    if(!FluxContact::Path(&F,B.At(98),From)||!FluxContact::Path(&F,From,To))return;
    F.Bolt(From,To,F.Opera.Hard()?1230.f:1060.f,Side?8.f:11.f);
    F.Flare(From,FLinearColor(.12f,1.3f,2.7f),68,.11f,1,.85f);
    if(!Side)Sound(F,B,2,.44f);
    if(B.Chorus->Volley==0&&Side)Sound(F,B,3,.29f);
}
}
FVector Eye(const FHostile& B)
{
    if(!B.Chorus)return B.At(148);
    const auto& P=B.Chorus->Pose.Target[0];
    return B.Pos+FRotator(0,B.Turn,0).RotateVector(FVector(P.X,P.Y,P.Z)*B.Scale);
}
void Raise(AField& F,FHostile& B)
{
    B.Wind=B.WindMax=B.Type?1.07f:.88f;
    Detail::Sound(F,B,1,.43f);
}
void Attack(AField& F,FHostile& B)
{
    B.Strike=.42f;B.Attack=B.Type?2.17f:1.54f;
    ++B.Pattern;
    if(B.Type)
    {
        B.Chorus->Volley=2;B.Chorus->Echo=.17f;
        Detail::Spit(F,B,0);
    }
    else
    {
        B.Dash=.32f;
        B.Lock=B.Pos+(B.Lock-B.Pos).GetClampedToMaxSize2D(472.);
        Detail::Sound(F,B,2,.48f);
    }
}
void Advance(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Chorus;
    if(B.Stun>0||B.Disrupt>0)
    {
        B.Dash=0;B.Wind=0;R.Volley=0;B.Attack=FMath::Max(B.Attack,.51f);return;
    }
    if(!R.Volley)return;
    R.Echo-=Dt;
    if(R.Echo<=0)
    {
        --R.Volley;R.Echo=.17f;
        Detail::Spit(F,B,(B.Pattern%2?1:-1)*(R.Volley?-1:1));
    }
}
void Pounce(AField& F,FHostile& B,float Dt)
{
    const FVector Start=B.Pos;
    const FVector Remaining=B.Lock-Start;
    const float Travel=FMath::Min(B.Dash,Dt);
    const FVector D=Remaining.GetSafeNormal2D()*FMath::Min(double(Travel)*1560.,Remaining.Size2D());
    B.Dash-=Travel;
    if(!D.IsNearlyZero()&&FluxContact::ClearStep(F.Nav,Start,D)&&FluxContact::GroundPath(&F,Start,Start+D))
        B.Pos=F.Nav.OnFloor(Start+D);
    else B.Dash=0;
    const FVector Here=F.GetActorLocation();
    const FVector Near=FMath::ClosestPointOnSegment(Here,Start,B.Pos);
    if(FVector::Dist2D(Here,Near)<113.&&FluxContact::MeleePath(&F,B,Here)&&FluxContact::GroundPath(&F,Start,Here))
    {
        if(F.Evade<=0)F.TakeHit(F.Opera.Hard()?17.f:14.f);
        B.Dash=0;
    }
    if(B.Dash<=0)Detail::Sound(F,B,3,.38f);
}
void Hurt(AField& F,FHostile& B,bool Crit)
{
    if(B.HP<=0){Detail::Sound(F,B,4,.45f);return;}
    if(Crit&&(B.Wind>0||B.Chorus->Volley>0))
    {
        B.Wind=0;B.Chorus->Volley=0;B.Attack=1.19f;
        B.Stun=FMath::Max(.45f,B.Stun);
        F.Flare(Eye(B),FLinearColor(.39f,1.1f,1.67f),72,.17f,1,1.19f);
    }
}
