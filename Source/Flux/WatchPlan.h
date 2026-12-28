#pragma once
#include "CoreMinimal.h"
class UWorld;
class AField;

namespace WatchPlan
{
struct FSpan { FVector Low{},High{}; };
struct FSite
{
    // Floor positions in cm. Player faces +X. Console and chest both face -Y.
    int32 Id=-1;
    FVector Player{-1050,0,0},Console{-1100,780,0},Chest{-1580,780,0},Center{0,0,0};
    FVector Defense[3]={{1420,0,0},{-780,1260,0},{-780,-1260,0}};
    FVector Spawn[8]{},Flank[4]{},Boss{},Exit{-1390,-520,0};
    int32 Springs=2;
    FVector SpringAt[2]{};
    TArray<FVector> Tiles;
    TArray<FSpan> Ramps;
    void Dress(int32 Arena)
    {
        Id=Arena>=0&&Arena<=2?Arena:0;
        // Lane bits 0,1,2,3 clockwise on the ground plane from +X.
        const double Range[3][4]={{7380,6710,6700,7310},{7730,7440,7430,7020},{6750,7490,7590,6480}};
        const double Spread[3][4]={{740,830,750,680},{780,820,690,770},{670,750,770,810}};
        for(int I=0;I<4;++I){
            const auto R=FRotator(0,I*90.,0).Quaternion();
            for(int J=0;J<2;++J)Spawn[2*I+J]=R.RotateVector({Range[Id][I],(2*J-1)*Spread[Id][I],0.});
        }
        Springs=Id==1?1:2;
        if(Id==0){
            SpringAt[0]={3300,3300,512};SpringAt[1]={-3300,-3300,512};
            Boss={4500,0,0};
            Flank[0]={6360,4390,512};Flank[1]={-3700,5570,0};
            Flank[2]={-5950,-4200,512};Flank[3]={3320,-5630,0};
        }else if(Id==1){
            SpringAt[0]={0,4340,512};
            Boss={0,-4500,0};
            Flank[0]={6150,-3920,0};Flank[1]={2630,4640,512};
            Flank[2]={-5800,4340,512};Flank[3]={-4130,-6220,0};
        }else{
            SpringAt[0]={4324,-3300,512};SpringAt[1]={-4324,3300,512};
            Boss={-4500,0,0};
            Flank[0]={5680,-3790,512};Flank[1]={3180,6140,0};
            Flank[2]={-6550,4320,512};Flank[3]={-3440,-5620,0};
        }
    }
};
const FSite* Read(UWorld* World);
const TCHAR* Name(int32 Arena);
// After the other movement powers. Use the existing jump edge, full player wish.
bool Spring(AField& F,FVector Wish);
// The mask accepts bits 0..3. Repeated calls with unchanged state are inert.
void Set(UWorld* World,int32 HotLaneMask,int32 Round,bool Armed,bool Victory);
}
#if !UE_BUILD_SHIPPING
void FluxWatchViews(AField& F,float Previous);
#endif
