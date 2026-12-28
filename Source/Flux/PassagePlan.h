#pragma once
#include "CoreMinimal.h"
class UWorld;
class AField;

namespace PassagePlan
{
struct FSpan { FVector Low{},High{}; };
struct FSite
{
    // Floor centimetres, yaw degrees. Points are stable for the whole run.
    int32 Id=-1;
    FVector Arrive{},Center{},Spawn[6]{},Switch[3]{},Secret{},Gate{},Landing{},FinalSpawn[6]{},Boss{},Chest{},Exit{};
    float Yaw[2]={};
    TArray<FVector> Tiles;
    TArray<FSpan> Ramps;
    int32 Destination() const {return Id>=0?Id/3:-1;}
    int32 Variant() const {return Id>=0?Id%3:-1;}
    void Dress(int32 Cut)
    {
        Id=Cut>=0&&Cut<=8?Cut:0;
        const int V=Variant();
        if(Destination()==0){
            // Bellweather. Two climbing tram streets to a cable summit.
            Arrive={-8390,-4608,0};Center={1650,-4270,512};
            Switch[0]={-3920,-4608,0};
            Switch[1]=V==1?FVector(2840,-7020,512):FVector(1050,-6520,512);
            Switch[2]=V==2?FVector(3890,-1960,512):FVector(6200,-2890,512);
            Secret={-8110,-1420,0};
            Gate={2560,0,512};Landing={2560,893,512};Yaw[1]=90.f;
            Spawn[0]={-5520,-7170,0};Spawn[1]={-4450,-980,0};
            Spawn[2]={-490,-2530,512};Spawn[3]={6220,-6840,512};
            Spawn[4]={7150,-1390,512};Spawn[5]={2180,-1210,512};
            Boss={2560,4820,512};Exit={2560,7580,512};Chest={3570,6660,512};
            FinalSpawn[0]={-1430,1240,512};FinalSpawn[1]={7110,1550,512};
            FinalSpawn[2]={-1970,4150,512};FinalSpawn[3]={7350,4540,512};
            FinalSpawn[4]={540,7200,512};FinalSpawn[5]={6060,7110,512};
        }else if(Destination()==1){
            // Ochre. Follow the two arms of the dig to the sun temple.
            Arrive={-7440,-4608,0};Center={-4250,2820,512};
            Switch[0]={-2820,-4608,0};
            Switch[1]=V==2?FVector(-1620,1830,512):FVector(-6790,1530,512);
            Switch[2]=V==1?FVector(-2380,6470,512):FVector(-5130,7060,512);
            Secret={-1220,-7340,0};
            Gate={0,3584,512};Landing={840,3584,512};
            Spawn[0]={-5480,-7230,0};Spawn[1]={-1270,-3670,0};
            Spawn[2]={-6840,-2620,0};Spawn[3]={-7140,6030,512};
            Spawn[4]={-1120,5070,512};Spawn[5]={-3280,1420,512};
            Boss={5050,3584,512};Exit={8360,3584,512};Chest={6670,2410,512};
            FinalSpawn[0]={1720,-760,512};FinalSpawn[1]={1710,7390,512};
            FinalSpawn[2]={4590,300,512};FinalSpawn[3]={4810,7690,512};
            FinalSpawn[4]={8100,-1190,512};FinalSpawn[5]={8000,6160,512};
        }else{
            // Neon. Descend from a training roof into a rain alley.
            Arrive={-8510,-3584,512};Center={-110,1510,0};
            Switch[0]={-4480,-3584,512};
            Switch[1]=V==1?FVector(-7790,6320,512):FVector(-4670,4460,512);
            Switch[2]=V==2?FVector(-2010,4930,0):FVector(-340,-5620,0);
            Secret={-7350,340,0};
            Gate={1024,-512,0};Landing={1840,-512,0};
            Spawn[0]={-5030,-7510,512};Spawn[1]={-7580,2180,512};
            Spawn[2]={-4410,6970,512};Spawn[3]={-1690,3670,0};
            Spawn[4]={-1270,-2660,0};Spawn[5]={130,7180,0};
            Boss={5680,-512,0};Exit={8410,-512,0};Chest={7340,600,0};
            FinalSpawn[0]={2370,-3940,0};FinalSpawn[1]={2340,3280,0};
            FinalSpawn[2]={5000,-5030,0};FinalSpawn[3]={5150,3580,0};
            FinalSpawn[4]={7940,-2980,0};FinalSpawn[5]={8390,3210,0};
        }
    }
};
const FSite* Read(UWorld* World);
const TCHAR* Name(int32 Destination);
// SwitchMask uses bits 0..2. A latched gate stays open until the map unloads.
// Call immediately after BuildArena for an instant checkpoint restore.
void Set(UWorld* World,int32 SwitchMask,bool Heroic,bool OpenGate,bool RewardReady);
bool Open(UWorld* World);
}
#if !UE_BUILD_SHIPPING
void FluxPassageViews(AField& F,float Previous);
#endif
