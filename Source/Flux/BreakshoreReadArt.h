#pragma once
#include "BreakshoreReadRules.h"
#include <initializer_list>

// Single opaque section. A shape has a dark edge and a separate three-part
// timing strip. None of the distinctions depend on hue or motion.
namespace BreakshoreReads
{
struct FPip {double X,Z;};
struct FDye {unsigned RGB;int Emission;};
struct FFace
{
    FPip Point[4];
    FDye Color;
    int Depth;
};
constexpr int MarkQuads=16,HitQuads=12,Capacity=Slots*MarkQuads+HitQuads;
constexpr unsigned Accent[]={0xffbd7c,0xffe2a7,0xffb58a,0xffd15d,0x75ffdd,0xffc6fb};
static_assert(sizeof(Accent)/sizeof(Accent[0])==Shapes);

template<class TSink> struct TDrawing
{
    TSink& Out;
    void Panel(FPip A,FPip B,FPip C,FPip D,FDye Dye,int Depth=1)
    {
        Out.Add(FFace{{A,B,C,D},Dye,Depth});
    }
    void Block(double X,double Z,double W,double H,FDye Dye,int Depth=1)
    {
        W*=.5;H*=.5;
        Panel({X-W,Z-H},{X+W,Z-H},{X+W,Z+H},{X-W,Z+H},Dye,Depth);
    }
    void Line(double X,double Z,double U,double V,double Width,FDye Dye,int Depth=1)
    {
        const double A=U-X,B=V-Z;
        const double Half=.5*Width/std::sqrt(A*A+B*B);
        const double DX=B*Half,DZ=-A*Half;
        Panel({X+DX,Z+DZ},{U+DX,V+DZ},{U-DX,V-DZ},{X-DX,Z-DZ},Dye,Depth);
    }
    void Insignia(const FRow& Row,bool Still,int Light)
    {
        if(Row.Sign==ESign::None)return;
        const FDye Slate={0x091220,0},AccentInk={Accent[int(Row.Sign)],Light};
        const FDye Milk={0xfff3cc,Light},Rest={0x435264,0};
        // Clipped corners keep the perimeter identifiable over white sand,
        // bare concrete or a dark interior. No transparent fill or camera FX.
        Block(0.,0.,.97,.684,Slate,0);
        Panel({-.485,.342},{.485,.342},{.325,.492},{-.325,.492},Slate,0);
        Panel({-.315,-.492},{.315,-.492},{.485,-.342},{-.485,-.342},Slate,0);
        const double Closing=Still?0.:.032*(1.-Ease(Row.Progress));
        const double X=.395+Closing;
        Line(-X,.253,-X+.071,.332,.049,AccentInk);
        Line(X,.253,X-.071,.332,.049,AccentInk);
        const int Lit=Row.Segments();
        for(int I=0;I<3;++I){
            const double H=I<Lit?.085:.05;
            Block((I-1)*.217,-.338,.167,H,I<Lit?AccentInk:Rest);
        }
        switch(Row.Sign){
            case ESign::Slash:
                Panel({-.135,-.011},{-.064,-.09},{.244,.221},{.253,.325},AccentInk);
                Line(-.126,-.038,-.253,-.173,.085,Milk);
                Line(-.257,.02,-.049,-.186,.083,Milk,2);
                Line(.086,.257,.245,.321,.041,AccentInk);
                break;
            case ESign::Dart:
                Line(-.215,.295,.238,.077,.088,AccentInk);
                Line(-.215,-.143,.238,.077,.088,AccentInk);
                Line(-.225,.309,-.095,.042,.078,Milk,2);
                Line(-.225,-.15,-.095,.11,.078,Milk,2);
                Block(.046,.078,.377,.103,Milk,3);
                break;
            case ESign::Rush:
                for(int I=0;I<2;++I){
                    const double S=I?.029:-.252;
                    const auto Color=I?Milk:AccentInk;
                    Line(S,.267,S+.184,.046,.107,Color);
                    Line(S,-.14,S+.184,.081,.107,Color);
                }
                break;
            case ESign::Blast:
                Block(0.,.074,.137,.137,Milk,2);
                Line(-.247,.071,.026,.31,.068,AccentInk);
                Line(-.022,.31,.247,.071,.068,AccentInk);
                Line(.243,.094,-.025,-.154,.068,AccentInk);
                Line(.025,-.154,-.243,.094,.068,AccentInk);
                break;
            case ESign::Aid:
                Block(0.,.08,.161,.525,AccentInk);
                Block(0.,.08,.523,.161,AccentInk);
                Block(0.,.08,.129,.129,Milk,2);
                break;
            case ESign::Warden:
                for(double S:{-1.,1.}){
                    Line(S*.246,.255,S*.195,-.057,.089,AccentInk);
                    Line(S*.237,.235,S*.109,.048,.074,AccentInk);
                    Line(S*.117,.037,0.,.288,.082,Milk,2);
                }
                Block(0.,-.101,.474,.092,AccentInk);
                break;
            default:break;
        }
    }
    // An impact sheds two small splinters outside the host. A critical hit
    // sheds one extra tine per side. Keep the center and leading edge clear.
    void Splinter(double Side,double Force,bool Critical,bool Still,int Light)
    {
        const FDye Dark={0x121723,0},Metal={Critical?0xfff4cdU:0xffb875U,Light};
        const double K=Still?.77:Clip(Force);
        for(int I=0;I<(Critical?3:2);++I){
            const double Here=I==0?.035:I==1?-.094:.133;
            const double Tip=I==0?.166:I==1?-.25:.394;
            const double Edge=I==0?.405:I==1?.314:.16;
            const double Start=Side*(K*.21-.2),End=Start+Side*Edge*(.56+.55*K);
            // Enough dark metal remains at both edges to read over the
            // sky, bright water and the illuminated faces of armor plates.
            Line(Start,Here,End,Tip,.146,Dark,0);
            Line(Start,Here,End,Tip,.062,Metal,1);
        }
    }
};
}
