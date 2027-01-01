#pragma once

// Include after BreadcrumbPath.h. A full 86 m transfer at 660 cm/s
// leaves 2.62 s to turn, slow down and aim after the final .35 s lock.
namespace BreakshorePosts
{
inline constexpr double LinkBudget=8600.;

inline bool ShortLink(const FFluxNav& Nav,const TArray<FVector>& A,const TArray<FVector>& B)
{
    // Swarm can start a surge on the far side of the district. Both
    // existing paths run back to the player. Connect their last few
    // corners instead of spending the budget on that shared detour.
    // Try at most 36 direct joins, then a few central intersections.
    // These are grid checks and never modify the enemy flow field.
    double Left=0.;
    for(int I=A.Num()-1;I>=0&&I>=A.Num()-6;--I){
        if(I+1<A.Num())Left+=(A[I+1]-A[I]).Size2D();
        if(Left>LinkBudget)break;
        double Right=0.;
        for(int J=B.Num()-1;J>=0&&J>=B.Num()-6;--J){
            if(J+1<B.Num())Right+=(B[J+1]-B[J]).Size2D();
            if(Left+Right>LinkBudget)break;
            if(Left+Right+(A[I]-B[J]).Size2D()<=LinkBudget&&
                FBreadcrumbPath::Straight(Nav,A[I],B[J]))return true;
        }
    }
    // A remote flow can lead both points out of the courtyard and away
    // from one another. A clear two-leg route can still cross the middle.
    if(!A.Num()||!B.Num())return false;
    const auto& From=A[A.Num()-1];
    const auto& To=B[B.Num()-1];
    const auto Through=[&](double X,double Y){
        const auto Corner=Nav.OnFloor(FVector(X,Y,0.));
        return (From-Corner).Size2D()+(To-Corner).Size2D()<=LinkBudget&&
            Nav.Walkable(Corner)&&FBreadcrumbPath::Straight(Nav,From,Corner)&&
            FBreadcrumbPath::Straight(Nav,Corner,To);
    };
    if(Through(From.X,To.Y)||Through(To.X,From.Y))return true;
    for(double X:{0.,-1260.,1260.})for(double Y:{0.,-1260.,1260.})
        if(Through(X,Y))return true;
    return false;
}
}
