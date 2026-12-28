#include "SummitCombat.h"
#include "TideDrawing.h"
#include "CustodianDrawing.h"
#include "OpalScore.h"
#include "Field.h"
#include "Keeper.h"
#include "Engine/World.h"

namespace SummitCombat
{
#include "CustodianTell.inl"
#include "OpalTell.inl"
#include "TideTell.inl"
const TCHAR* Hint(const FHostile& B)
{
    if(B.CrownFight&&B.CrownFight->Passage)return PassageInk::Guidance(B);
    if(B.CrownFight&&B.CrownFight->Cantor)return OpalInk::Guidance(B);
    if(B.CrownFight&&B.CrownFight->Estuary)return GardenInk::Guidance(B);
    if(B.CrownFight&&B.CrownFight->Keeper)return BellKeeper::Hint(B);
    const auto& S=B.CrownFight->Beat;
    using SummitDuel::EPlay;
    if(S.Play==EPlay::Open)return S.CutOpen?TEXT("INTERRUPTED    /    WHITE CORE    +46%"):TEXT("EXHAUSTED    /    WHITE CORE    +46%");
    if(S.Play==EPlay::Shift)return TEXT("CHANGING POSITION    /    KEEP MOVING");
    if(S.Move==4&&(S.Danger()||S.Lit()))
    {
        if(S.Zone==0)return TEXT("SALT RING    /    JUMP OR TAKE THE GAP");
        if(S.Zone==1)return TEXT("HAMMER FALL    /    LEAVE THE THREE CIRCLES");
        return TEXT("CROSSING THREADS    /    MOVE BEHIND");
    }
    if(S.Lit()==3)return TEXT("TWO CHARGES    /    BREAK BOTH GOLD SOCKETS");
    if(S.Lit())return TEXT("SHOOT THE GOLD SOCKET TO INTERRUPT");
    return S.Live()?TEXT("VOLLEY    /    EVADE OR USE COVER"):TEXT("WATCH THE SIDE SOCKETS");
}

// The HUD may be hidden. Silhouettes and direction marks communicate the
// same warning in-world, using no collision components or separate timers.
void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    if(B.CrownFight&&B.CrownFight->Keeper){BellKeeper::Telegraph(B,Line);return;}
    if(!B.CrownFight||B.HP<=0)return;
    const auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const FVector Up(0.,0.,1.),D=A.Direction,R=Up^D;
    const bool Danger=S.Danger();
    const int Live=Danger?S.Live():S.Lit();
    const float U=S.U();
    const auto Ring=[&](FVector Center,FVector X,FVector Y,double Radius,int Pieces,int Color,double Width)
    {
        FVector Last=Center+Radius*X;
        for(int I=1;I<=Pieces;++I)
        {
            const double Theta=6.283185307179586*I/Pieces;
            const FVector At=Center+(X*FMath::Cos(Theta)+Y*FMath::Sin(Theta))*Radius;
            Line(Last,At,Color,Width);Last=At;
        }
    };
    auto Clip=[&](FVector Start,FVector Dest)
    {
        FHitResult Hit;
        return F.GetWorld()->LineTraceSingleByChannel(Hit,Start,Dest,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))?
            FVector(Hit.ImpactPoint):Dest;
    };
    const FVector Across=Up^FRotator(0,B.Turn,0).Vector();
    const FVector Forward=FRotator(0,B.Turn,0).Vector();
    if(B.CrownOpen>0)
    {
        const FVector P=SummitVisual::Target(B,0)+Forward*28.;
        Ring(P,Across,Up,(55.+4.*FMath::Sin(F.Age*13.))*B.Scale,16,1,3.6);
        return;
    }
    if(S.Play==SummitDuel::EPlay::Shift)
    {
        Ring(A.Dest+Up*6.,D,R,325.-52.*U,20,1,4.5);
        return;
    }
    if(A.Passage){PassageInk::Draw(B,Line);return;}
    if(A.Cantor){OpalInk::Draw(B,Line);return;}
    if(A.Estuary){GardenInk::Draw(B,Line);return;}
    if(!Live)return;
    if(S.Lit())for(int Side=1;Side<=2;++Side)if(Side&Live)
    {
        const FVector At=SummitVisual::Target(B,Side)+Forward*32.;
        const double Span=(63.-U*18.)*B.Scale;
        for(int I=0;I<4;++I)
        {
            const double T=I*1.570796327+U*1.56;
            const FVector V=(Across*FMath::Cos(T)+Up*FMath::Sin(T));
            const FVector W=Forward^V;
            const FVector Tip=At+V*Span;
            Line(Tip,Tip+W*15.+V*9.,3,4.);
            Line(Tip,Tip-W*15.+V*9.,3,4.);
        }
        if(S.Move<4)
        {
            const FVector Gun=SummitVisual::Muzzle(B,Side);
            const FVector End=Clip(Gun,A.Aim);
            const double Range=FVector::Dist(Gun,End);
            if(Range>280.)
                Line(Gun,Gun+(End-Gun).GetSafeNormal()*(Range-260.)*(.23+.75*U),3,1.2+1.3*U);
        }
    }
    if(S.Move!=4)return;
    if(S.Zone==0)
    {
        const double Radius=Danger?SummitDuel::Ring(U):FMath::Max(530.,FVector::Dist2D(A.Center,F.GetActorLocation()));
        const double Gate=SummitDuel::Gate(S.Broken,S.Turn),Gap=SummitDuel::Gap(S.Broken);
        const FVector Pivot=A.Center+Up*(Danger?37.:9.);
        FVector Last{};
        // Follow the arc ends independently so that the safe wedge is never
        // bridged by a line when a side breaks near the end of its tell.
        for(int I=0;I<=48;++I)
        {
            const double Theta=Gate+Gap+I*((360.-Gap*2.)/48.);
            const FVector Ray=D.RotateAngleAxis(Theta,Up);
            const FVector Here=Clip(Pivot,Pivot+Ray*Radius);
            if(I&&FVector::DistSquared(Last,Here)<FMath::Square(Radius*.19))
                Line(Last,Here,Danger?2:3,Danger?13.:3.+U*4.);
            Last=Here;
        }
        for(int Sign:{-1,1})
        {
            const FVector Ray=D.RotateAngleAxis(Gate+Gap*Sign,Up);
            const FVector End=Clip(Pivot,Pivot+Ray*(Radius+148.));
            Line(Pivot+Ray*125.,End,1,5.);
            Line(End,End+Up*98.,1,6.);
        }
    }
    else if(S.Zone==1)
    {
        for(int I=0;I<3;++I)
        {
            if(!(SummitDuel::Hammer(I)&Live)||(A.Pulse&(1<<I)))continue;
            const FVector P=A.Foot+D*SummitDuel::SlamX(I)+Up*7.;
            const double Radius=SummitDuel::SlamRadius(I);
            const int Tint=Danger?2:3;
            const float Fall=Danger?FMath::Clamp((SummitDuel::SlamAge(I)-S.Length*U)/.5f,0.f,1.f):1.f;
            Ring(P,D,R,Radius,14,Tint,Danger?8.:4.+U*2.);
            for(int J=0;J<3;++J)
            {
                const FVector Ray=D.RotateAngleAxis(J*120.+I*35.,Up);
                Line(P+Ray*Radius*.36,P+Ray*Radius*.8,Tint,5.);
            }
            Line(P,P+Up*(22.+Fall*225.),Tint,6.);
        }
    }
    else
    {
        for(int I=1;I<=2;++I)if(Live&I)
        {
            const FVector P=A.Center+Up*106.;
            const float Angle=SummitDuel::Weave(Danger?U:0.f,I);
            const FVector Ray=D.RotateAngleAxis(Angle,Up);
            const FVector Start=P+Ray*185.;
            const FVector End=Clip(P,P+Ray*5020.);
            const int Tint=Danger?2:3;
            if((End-P).SizeSquared()>185.*185.)
            {
                Line(Start,End,Tint,Danger?11.:3.+2.*U);
                Line(Start-Up*93.,End-Up*93.,Tint,Danger?5.:2.);
                if(Danger)Line(SummitVisual::Muzzle(B,I),Start,Tint,5.);
            }
            const float C=I==1?-1.f:1.f;
            const FVector V=(Up^Ray)*C;
            for(double Reach:{860.,1600.,2430.,3400.,4290.})if((End-P).SizeSquared()>Reach*Reach)
            {
                const FVector Tip=P+Ray*Reach-Up*91.+V*135.;
                Line(Tip,Tip-V*96.+Ray*46.,Tint,6.);
                Line(Tip,Tip-V*96.-Ray*46.,Tint,6.);
            }
            if(!Danger)
            {
                const FVector Last=D.RotateAngleAxis(SummitDuel::Weave(1.f,I),Up);
                Line(A.Center+Last*210.+Up*7.,Clip(A.Center+Up*7.,A.Center+Last*5000.+Up*7.),3,3.);
            }
        }
    }
}
}
