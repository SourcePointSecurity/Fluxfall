// Included after PathActionDetail helpers. FPathAction holds the activation
// snapshot and the same actor identities used by the earlier path actions.
void FPathAction::OperatorImpact(AField& F,FHostile& B)
{
    using Bonus=OperatorFollow::EBonus;
    using Form=OperatorFollow::EShape;
    const auto Rule=OperatorFollow::Spec(Hero,OperatorAlternate);
    if(Rule.Shape==Form::Pull)PathActionDetail::Shift(F,B,At);
    if(Rule.Shape==Form::Push)
    {
        const auto Offset=(B.Pos-At).GetSafeNormal2D();
        PathActionDetail::Shift(F,B,B.Pos+(Offset.IsNearlyZero()?Heading:Offset)*280.);
    }
    if(Rule.Bonus==Bonus::Expose)B.Marked=FMath::Max(B.Marked,3.f);
    if(B.Boss()||B.StitchProtected)return;
    if(Rule.Bonus==Bonus::Stagger)PathActionDetail::Interrupt(B,.8f);
    if(Rule.Bonus==Bonus::Frost)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+2.f);
    if(Rule.Bonus==Bonus::Heat)
    {
        const float Heat=10.f+.48f*F.P->Level;
        if(B.Burn<=0||Heat>B.HeatDamage){B.HeatDamage=Heat;B.HeatSource=INDEX_NONE;}
        B.Burn=FMath::Max(B.Burn,2.f);
    }
}
void FPathAction::OperatorStroke(AField& F,const FVector& Hand)
{
    using namespace PathActionDetail;
    using Form=OperatorFollow::EShape;
    using Bonus=OperatorFollow::EBonus;
    const auto Rule=OperatorFollow::Spec(Hero,OperatorAlternate);
    const int Cap=OperatorFollow::Cap(Rule.Shape);
    const auto Up=FVector::UpVector;
    const auto Toward=(At-From).GetSafeNormal();
    const auto Normal=Toward.IsNearlyZero()?Heading:Toward;
    auto Beam=[&](FVector Start,FVector Ray,double Length,double Radius,float Amount)
    {
        const auto Tip=Clip(F,Start,Start+Ray*Length);
        Link(F,Start,Tip,Hero,3.1f);
        Sweep(F,Start,Tip,Radius,Cap,Amount);
    };
    if(Rule.Shape==Form::Spark)
    {
        Branch(F);
    }
    else if(Rule.Shape==Form::Needle)
    {
        for(int I=-1;I<=1;++I)Link(F,Hand+Across*(12.*I),At,Hero,I?1.8f:4.f);
        Affect(F,Main.Get(),1.81f);
    }
    else if(Rule.Shape==Form::Fan)
    {
        Beam(From,Normal,2400.,148.,1.03f);
        for(int Sign:{-1,1})Beam(From,Normal.RotateAngleAxis(Sign*14.,Up),2400.,148.,1.03f);
    }
    else if(Rule.Shape==Form::Line)Beam(From,Normal,2400.,149.,1.21f);
    else if(Rule.Shape==Form::Cross)
    {
        Link(F,Hand,At,Hero);
        for(int Sign:{-1,1})
        {
            const auto Ray=Heading.RotateAngleAxis(Sign*47.,Up);
            const auto Start=Clip(F,At,At-Ray*620.);
            Beam(Start,Ray,1240.,142.,1.1f);
        }
    }
    else
    {
        Link(F,Hand,At,Hero);
        const double R=Rule.Shape==Form::Ring?700.:Rule.Shape==Form::Burst?500.:550.;
        Ring(F,0,R,Cap,Rule.Shape==Form::Ring?.84f:1.04f);
        Wave(F,At,Hero,116.f);
        for(int I=0,N=Detail(F)?10:6;I<N;++I)
        {
            const auto Point=Clip(F,At,At+Heading.RotateAngleAxis(360.*I/N,Up)*R);
            if(Rule.Shape==Form::Pull)Link(F,Point,At,Hero);
            else Link(F,At,Point,Hero);
        }
    }
    if(Rule.Bonus==Bonus::Guard)Guard(F,.08f);
    if(Rule.Bonus==Bonus::Mend)F.HP=FMath::Min(F.P->MaxHP(),F.HP+.05f*F.P->MaxHP());
    if(Rule.Bonus==Bonus::Haste)F.Turbo=FMath::Max(F.Turbo,2.f);
    if(Rule.Bonus==Bonus::Mana)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+14.f);
    if(Rule.Bonus==Bonus::Rack)
    {
        const int Magazine=F.P->Magazine();
        F.Ammo=FMath::Min(Magazine,F.Ammo+FMath::CeilToInt(Magazine*.2f));
        F.Mags.Add(F.P->Equipped,F.Ammo);
    }
    Pulses=1;
}
