#pragma once

#include "CoreMinimal.h"

// The incoming vector is frozen at impact, never looked up on an enemy.
// The player may turn while the arc fades. There is no tracking through cover.
namespace ImpactCue
{
    enum class EKind:uint8 { Other,Bolt,Melee,Beam,Blast,Quake,Charge,Pattern,Fall };
    struct FAttack
    {
        EKind Kind=EKind::Other;
        FVector Toward=FVector::ZeroVector;
    };
    struct FReport
    {
        EKind Kind=EKind::Other;
        FVector Toward=FVector::ZeroVector;
        bool Boss=false,ShieldOnly=false,Protected=false,Lethal=false;
        float Lost=0,Blocked=0,PriorHP=0,PriorShield=0;
        void Record(const FAttack& From,bool BossStrike,float Before,float After,float Absorbed,bool Saved,float ShieldLeft=0.f)
        {
            *this=FReport{};
            if(Before<=0.f||(After>=Before&&Absorbed<=0.f))return;
            Kind=From.Kind;
            Boss=BossStrike;
            ShieldOnly=After>=Before&&Absorbed>0.f;
            Lethal=After<=0.f;
            Protected=Saved&&!Lethal;
            Lost=FMath::Clamp(Before-After,0.f,Before);
            Blocked=FMath::Max(0.f,Absorbed);
            PriorHP=Before;
            PriorShield=FMath::Max(0.f,ShieldLeft)+Blocked;
            if(!From.Toward.ContainsNaN()&&From.Toward.SizeSquared2D()>1.e-6)
                Toward=From.Toward.GetSafeNormal2D();
        }
        bool Visible(float SinceHit)const
        {
            return SinceHit>=0.f&&SinceHit<.84f&&!Lethal&&!Toward.IsNearlyZero();
        }
        FVector2D Bearing(double YawDegrees)const
        {
            double S,C;
            FMath::SinCos(&S,&C,FMath::DegreesToRadians(YawDegrees));
            return {C*Toward.Y-S*Toward.X,-C*Toward.X-S*Toward.Y};
        }
        const TCHAR* Cause()const
        {
            switch(Kind)
            {
            case EKind::Bolt:    return TEXT("PROJECTILE");
            case EKind::Melee:   return TEXT("MELEE");
            case EKind::Beam:    return TEXT("BEAM");
            case EKind::Blast:   return TEXT("BLAST");
            case EKind::Quake:   return TEXT("SHOCKWAVE");
            case EKind::Charge:  return TEXT("CHARGE");
            case EKind::Pattern: return TEXT("STRIKE");
            case EKind::Fall:    return TEXT("OFF THE EDGE");
            default:             return TEXT("HIT");
            }
        }
        const TCHAR* Advice()const
        {
            switch(Kind)
            {
            case EKind::Fall:    return TEXT("Line up the jump from flat ground.");
            case EKind::Quake:   return TEXT("Jump as the ring reaches you.");
            case EKind::Beam:    return TEXT("Move behind solid cover.");
            case EKind::Charge:  return TEXT("Dash across its path.");
            case EKind::Melee:   return TEXT("Dash past the swing.");
            case EKind::Blast:   return TEXT("Leave the marked area before it fires.");
            case EKind::Bolt:    return TEXT("Strafe across the line of fire.");
            default:             return Boss?TEXT("Heal to 80% to rearm Last Stand."):TEXT("Move to cover before healing.");
            }
        }
    };

    // The normal, hit-confirm and kill reticles fit inside this band.
    // Rear threat warnings start at 78. The inner arc tapers with time.
    // Shield-only hits have a split arc and bosses a central diamond.
    template<typename Stroke>
    void Draw(const FReport& Hit,float Age,double Yaw,bool Quiet,Stroke Line)
    {
        if(!Hit.Visible(Age))return;
        const auto N=Hit.Bearing(Yaw);
        const FVector2D R(-N.Y,N.X);
        const float Opacity=(Quiet?.83f:1.f)*FMath::Clamp((.84f-Age)/.45f,0.f,1.f);
        const double Reach=(Quiet?.29:.42)*(1.-.36*Age/.84);
        const FLinearColor Shade(.002f,.009f,.019f,.94f*Opacity);
        const FLinearColor Tint=Hit.ShieldOnly?FLinearColor(.16f,.95f,1,Opacity):
            Hit.Protected?FLinearColor(1,.64f,.12f,Opacity):FLinearColor(1,.105f,.06f,Opacity);
        const FLinearColor Tip(.98f,.99f,1,Opacity);
        const auto At=[&](double Tangent,double Radius){return N*Radius+R*Tangent;};
        const auto Arc=[&](double T)
        {
            const double Angle=T*Reach;
            return At(FMath::Sin(Angle)*59.,FMath::Cos(Angle)*59.);
        };
        // One dark silhouette under the entire face avoids seams on bright skies.
        for(int Pass=0;Pass<2;++Pass)
        for(int Side:{-1,1})
        {
            const int First=Hit.ShieldOnly||Hit.Boss?1:0;
            for(int I=First;I<5;++I)
            {
                const float Width=(Quiet?3.4f:4.6f)-I*.48f;
                Line(Arc(.2*I*Side),Arc(.2*(I+1)*Side),Pass?Tint:Shade,Width+(Pass?0.f:3.2f));
            }
            if(Hit.Boss)
            {
                const auto Mid=At(Side*5.,59.);
                Line(At(0.,53.),Mid,Pass?Tip:Shade,Pass?2.6f:5.f);
                Line(At(0.,65.),Mid,Pass?Tip:Shade,Pass?2.6f:5.f);
            }
            else if(Hit.ShieldOnly)
                Line(At(Side*5.,55.),At(Side*5.,63.),Pass?Tip:Shade,Pass?2.f:4.f);
        }
    }
}
