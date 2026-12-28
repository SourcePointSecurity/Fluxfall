#include "BasinDecor.h"
#include "Field.h"

// Render in the existing 548-square map window. The two decks never share
// XY with each other. Transparent fill preserves the freight routes below.
void BasinPlan::Chart(AFluxHUD& H,const AField& F,float A,float M,float U)
{
    const FGrove* G=Locate(F.GetWorld());
    if(!G)return;
    const FSite& P=G->Site;
    const float Scale=548.f/(FluxWorldHalf*2.f);
    const FLinearColor Ink(.012f,.026f,.045f),Gold(1.f,.65f,.18f),Mint(.28f,1.f,.76f);
    const FLinearColor White(.94f,.97f,1.f),Risk(1.f,.48f,.82f),Quiet(.39f,.56f,.69f);
    const FVector Player=F.GetActorLocation()-FVector(0,0,95);
    auto X=[&](FVector V){return A+float(V.Y)*Scale;};
    auto Y=[&](FVector V){return M-float(V.X)*Scale;};
    auto Dot=[&](float L,float T,float W,float D,FLinearColor C){H.DrawRect(C,(L-W*.5f)*U,(T-D*.5f)*U,W*U,D*U);};
    auto Line=[&](FVector B,FVector E,float Size,FLinearColor C){
        H.DrawLine(X(B)*U,Y(B)*U,X(E)*U,Y(E)*U,C,Size*U);
    };
    for(auto T:P.Tiles){
        const bool Current=FMath::Abs(Player.Z-T.Z)<271.;
        Dot(X(T),Y(T),1024.f*Scale+.2f,1024.f*Scale+.2f,
            T.Z>800.?FLinearColor(.48f,.37f,.81f,Current?.44f:.19f):FLinearColor(.06f,.67f,.57f,Current?.46f:.19f));
        for(auto N:{FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)}){
            const auto Edge=T+N*512.;
            if(P.Tiles.ContainsByPredicate([&](const FVector& Tile){return (T+N*1024.-Tile).SizeSquared()<.25;}))continue;
            if(P.Ramps.ContainsByPredicate([&](const FSpan& R){return (R.High-Edge).SizeSquared()<.25||(R.Low-Edge).SizeSquared()<.25;}))continue;
            const auto Along=FVector(-N.Y,N.X,0)*512.;
            Line(Edge-Along,Edge+Along,Current?1.7f:1.f,Current?White:Quiet);
        }
    }
    for(auto R:P.Ramps){
        const auto N=(R.High-R.Low).GetSafeNormal2D(),V=FVector(-N.Y,N.X,0);
        Line(R.Low,R.High,17.f,Ink);
        for(int S:{-1,1}){
            Line(R.Low+V*(287.*S),R.High+V*(287.*S),1.2f,Quiet);
            for(int I=0;I<3;++I){
                const FVector Tip=R.Low+N*(610.+I*586.);
                Line(Tip,Tip-N*180.+V*(155.*S),2.f,Gold);
            }
        }
    }
    auto Diamond=[&](FVector Where,float R,FLinearColor C){
        const float L=X(Where),T=Y(Where);
        for(int S:{-1,1})for(int K:{-1,1})
            H.DrawLine((L+R*S)*U,T*U,L*U,(T+R*K)*U,C,2.35f*U);
    };
    for(int J=0;J<6;++J)if(G->Secrets&(1<<J))Diamond(P.Secret[J],4.f,Mint);
    for(int I=0;I<3;++I){
        const auto& W=P.Ward[I];
        const bool Work=G->Active==I;
        const bool Complete=(G->Cleared&(1<<I))!=0;
        const auto C=Work?Gold:Complete?Mint:White;
        Diamond(P.Vista[I],6.f,(G->Vistas&(1<<I))?Mint:White);
        Dot(X(P.Vista[I]),Y(P.Vista[I]),4.f,4.f,Ink);
        if(Work){
            if(G->Reward){
                Dot(X(W.Chest),Y(W.Chest),20.f,16.f,Ink);Dot(X(W.Chest),Y(W.Chest),16.f,10.f,Gold);
                Dot(X(W.Chest),Y(W.Chest),4.f,6.f,Ink);
            }else{
                for(int K=0;K<3;++K){
                    const auto Pos=W.Goal[K];
                    const float Wd=K==G->Done?13.f:8.f;
                    Dot(X(Pos),Y(Pos),Wd,Wd,Ink);
                    Dot(X(Pos),Y(Pos),Wd-4,Wd-4,K==G->Done?Gold:K<G->Done?Mint:Quiet);
                }
                if(G->Heroic==1){
                    Diamond(W.Risk,10.f,Ink);Diamond(W.Risk,8.f,Risk);
                    Dot(X(W.Risk),Y(W.Risk),4,4,Risk);
                }
            }
        }
        const float L=X(W.Start),T=Y(W.Start);
        Dot(L,T,23,23,Ink);Dot(L,T-10,23,3,C);
        if(!I)Dot(L,T+1,3,13,C);
        else{
            for(int S:{-1,0,1})Dot(L,T+1+S*6,10,2.2f,C);
            Dot(L+4,T-2,2,6,C);
            Dot(L+(I==1?-4:4),T+4,2,6,C);
        }
    }
    const float L=X(P.Departure),T=Y(P.Departure);
    Dot(L,T,17,17,Ink);Dot(L-4,T,2,12,Mint);
    Dot(L,T,10,2,Mint);
    for(int S:{-1,1})H.DrawLine((L+2)*U,(T+4*S)*U,(L+6)*U,T*U,Mint,2*U);
}
