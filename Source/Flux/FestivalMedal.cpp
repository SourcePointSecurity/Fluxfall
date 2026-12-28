#include "FestivalMedal.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace FestivalMedal
{
    static UTexture2D* Plates()
    {
        static TStrongObjectPtr<UTexture2D> Texture;
        static bool Tried=false;
        if(!Tried)
        {
            Tried=true;
            const FString File=FPaths::ProjectContentDir()/TEXT("Portraits/Festival.png");
            if(FPaths::FileExists(File))
            {
                UTexture2D* Image=FImageUtils::ImportFileAsTexture2D(File);
                if(Image&&Image->GetSizeX()==1024&&Image->GetSizeY()==1024)Texture.Reset(Image);
            }
        }
        return Texture.Get();
    }

    static float Ease(float T)
    {
        T=FMath::Clamp(T,0.f,1.f);
        return T*T*(3.f-2.f*T);
    }

    // The squares are inset by the renderer. Draw the whole cell so each part
    // shares the same pixel grid, including the break between index quadrants.
    struct FPlate
    {
        UCanvas* Canvas;
        UTexture2D* Image;
        FVector2D Corner;
        float D;
        void Piece(int32 X,int32 Y,int32 W,int32 H,float Left,float Top,
                   float Width,float Height,float Alpha=1.f,float Tint=1.f)const
        {
            if(Alpha<=0.f)return;
            const FVector2D Position=Corner+FVector2D(D*Left,D*Top);
            Canvas->K2_DrawTexture(Image,Position,FVector2D(D*Width,D*Height),
                FVector2D(X/1024.f,Y/1024.f),FVector2D(W/1024.f,H/1024.f),
                FLinearColor(Tint,Tint,Tint,Alpha),BLEND_Translucent);
        }
        void StaticFace(int32 Activity,int32 Stamps)const
        {
            if(D<=64.f)
            {
                const int32 K=Activity+Stamps*7;
                Piece(K<6?672+56*K:56*(K-6),K<6?848:960,56,56,0,0,1,1);
            }
            else Piece(Activity*112,512+Stamps*112,112,112,0,0,1,1);
        }
        void Pennant(int32 Side,bool Set,float Travel,float Light)const
        {
            // The new tail begins behind the die. Its overshoot uses three pixels of the bottom gutter.
            const float Offset=(1.f-Travel);
            const float X=(48.f+80.f*Side+(Side==0?22.f:-22.f)*Offset)/256.f;
            const float Y=(164.f-58.f*Offset)/256.f;
            Piece(792+94*Side,Set?621:512,80,88,X,Y,80/256.f,88/256.f,1.f,Light);
        }
        void Die(int32 Activity,bool Card,float Light)const
        {
            if(Card)
            {
                const int32 X=Activity<5?112*Activity:792+112*(Activity-5);
                Piece(X,Activity<5?848:730,112,112,0,0,1,1,1.f,Light);
            }
            else Piece((Activity%4)*256,(Activity/4)*256,256,256,0,0,1,1,1.f,Light);
        }
        void Index(int32 Side,float T,bool Card)const
        {
            // The machined dial center is at (128,108) in its 256 px tile.
            const int32 W=Card?56:128;
            const int32 Size=W*2;
            const int32 X=Side*W;
            for(int32 Step=0;Step<2;++Step)
            {
                const bool Bottom=Step==Side;
                const int32 Middle=Card?47:108;
                const int32 Y=Bottom?Middle:0;
                const int32 H=Bottom?Size-Middle:Middle;
                const float U=T-.12f*Step;
                const float Light=1.f+.14f*(Ease(U/.13f)-Ease((U-.13f)/.24f));
                Piece((Card?560:768)+X,(Card?848:256)+Y,W,H,
                      Side*.5f,float(Y)/Size,.5f,float(H)/Size,Ease(U/.17f),Light);
            }
        }
    };

    bool Draw(UCanvas* Canvas,FVector2D Center,float Diameter,int32 Activity,int32 Stamps,float Age,bool Reduced)
    {
        if(!Canvas||Activity<0||Activity>=7||!FMath::IsFinite(Diameter)||Diameter<=0.f||
           !FMath::IsFinite(Center.X)||!FMath::IsFinite(Center.Y))return false;
        auto* Image=Plates();
        if(!Image)return false;
        Stamps=FMath::Clamp(Stamps,0,2);
        const bool Animate=Stamps>0&&!Reduced&&FMath::IsFinite(Age)&&Age>=0.f&&Age<1.18f&&Diameter>64.f;
        FPlate Medal{Canvas,Image,Center-FVector2D(Diameter*.5f,Diameter*.5f),Diameter};
        if(!Animate&&Diameter<=128.f)
        {
            Medal.StaticFace(Activity,Stamps);
            return true;
        }
        if(Stamps==0)
        {
            Medal.StaticFace(Activity,0);
            return true;
        }
        // A second win preserves the first stamp throughout. Only the new one seats.
        const float T=Animate?Age:2.f;
        const float Dock=Ease((T-.32f)/.33f);
        const float Seat=Dock+.055f*(Ease((T-.57f)/.11f)-Ease((T-.68f)/.18f));
        const float Shine=Ease((T-.48f)/.22f)-Ease((T-.70f)/.43f);
        const float Scale=.936f+.064f*Ease(T/.30f);
        Medal.D=Diameter*Scale;
        Medal.Corner=Center-FVector2D(Medal.D*.5f,Medal.D*.5f);
        for(int32 Side=0;Side<2;++Side)
        {
            if(Side!=Stamps-1)Medal.Pennant(Side,Side<Stamps,1.f,1.f);
            else Medal.Pennant(Side,true,Seat,1.f+.19f*Shine);
        }
        const bool Card=Diameter<=128.f;
        Medal.Die(Activity,Card,1.f+.068f*Shine);
        Medal.Index(0,Stamps==1?T-.14f:2.f,Card);
        if(Stamps==2)Medal.Index(1,T-.14f,Card);
        return true;
    }
}
