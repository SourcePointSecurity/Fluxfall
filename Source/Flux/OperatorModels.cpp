#include "OperatorModels.h"
#include "OperatorKinetics.h"
#include "AfterimageRig.h"
#include "Engine/Texture2D.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace OperatorModels
{
#include "OperatorModels.inl"
#include "KeelModels.inl"
static_assert(UE_ARRAY_COUNT(Keels)==12&&UE_ARRAY_COUNT(KeelSignals)==12&&UE_ARRAY_COUNT(Keels[0])==21);
static_assert(UE_ARRAY_COUNT(Keys)==Faces&&UE_ARRAY_COUNT(Signals)==Faces&&UE_ARRAY_COUNT(Complexion)==Faces);
static_assert(OperatorKinetics::First==Start&&OperatorKinetics::Last==Last);
static_assert(OperatorKinetics::Joints==int(Afterimage::JointCount));
const TCHAR* Key(int Pilot,int Piece)
{
    if(!Has(Pilot)||Piece<0||Piece>=21)return TEXT("");
    return FirstWatch(Pilot)?Keels[Pilot][Piece]:Keys[Pilot-Start][Piece];
}
int ModelId(const FString& Name)
{
    if(Name.IsEmpty()||Name.Len()>17)return INDEX_NONE;
    if(Name.StartsWith(TEXT("keel"),ESearchCase::CaseSensitive)&&Name.Len()>=8&&Name[6]==TCHAR('_')&&
       FChar::IsDigit(Name[4])&&FChar::IsDigit(Name[5])){
        const int Id=int(Name[4]-TCHAR('0'))*10+int(Name[5]-TCHAR('0'));
        if(FirstWatch(Id)){
            for(const TCHAR* Part:Keels[Id])if(Name.Equals(Part,ESearchCase::CaseSensitive))return Id;
        }
        return INDEX_NONE;
    }
    const bool Deck=Name.StartsWith(TEXT("deck_"),ESearchCase::CaseSensitive);
    const int Skip=Deck?5:0;
    const int N=Name.Len()-Skip;
    const TCHAR* Value=*Name+Skip;
    if(N<3)return INDEX_NONE;
    for(int J=0;J<Faces;++J)
    {
        const TCHAR* K=Keys[J][19];
        if(K[0]!=Value[0])continue;
        const int W=FCString::Strlen(K);
        if((N==W||(!Deck&&N>W&&Value[W]==TCHAR('_')))&&FCString::Strncmp(K,Value,W)==0)return Start+J;
    }
    return INDEX_NONE;
}
static uint32 InkId(FColor C){return (uint32(C.R)<<16)|(uint32(C.G)<<8)|uint32(C.B);}
bool Signal(int Hero,FColor Ink)
{
    const auto Code=InkId(Ink);
    return Has(Hero)&&(Code==0xfff3ce||Code==(FirstWatch(Hero)?KeelSignals[Hero]:Signals[Hero-Start]));
}
bool FaceInk(int Hero,FColor Ink)
{
    if(!Has(Hero))return false;
    const auto Code=InkId(Ink);
    if(!FirstWatch(Hero))for(const uint32 C:Complexion[Hero-Start])if(Code==C)return true;
    return Code==0xe6dfd1||Code==0x0b1120||Code==0x14313f;
}
static void PoseRig(const OperatorKinetics::FFrame& Pose,FTransform* Result)
{
    for(int J=0;J<OperatorKinetics::Joints;++J)
    {
        const auto& [Parent,A,B]=Pose.Local[J];
        const FTransform Part(FQuat(B.X,B.Y,B.Z,B.W).GetNormalized(),FVector(A.X,A.Y,A.Z));
        Result[J]=Parent<0?Part:Part*Result[Parent];
    }
}
void Animate(int Hero,int Move,float Seconds,FTransform* Result)
{
    PoseRig(OperatorKinetics::Sample(Hero,Move,Seconds),Result);
}
double Performance(int Hero,float Seconds,float Inspect,float Zoom,FTransform* Out,double& Floor)
{
    const auto Preview=OperatorKinetics::Preview(Hero,Seconds,Inspect,Zoom);
    PoseRig(Preview.Rig,Out);
    Floor=Preview.Floor;
    const auto Torso=Out[0];
    for(int J=1;J<OperatorKinetics::Joints;++J)Out[J]=Out[J].GetRelativeTransform(Torso);
    return Preview.Act;
}
UTexture2D* Cloth(int Id,bool Inspect)
{
    static const TCHAR* const Tiles[]={TEXT("Weave"),TEXT("Cerulean"),TEXT("Gilt"),TEXT("Mangrove"),TEXT("Arcadia"),TEXT("Kintsugi"),TEXT("Ember")};
    static TWeakObjectPtr<UTexture2D> Images[UE_ARRAY_COUNT(Tiles)];
    static bool Missing[UE_ARRAY_COUNT(Tiles)]={};
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicThread"));
    if((Classic&&!Inspect)||!FApp::CanEverRender()||Id<0||Id>=int(UE_ARRAY_COUNT(Tiles))||Missing[Id])return nullptr;
    if(!Images[Id].IsValid())
    {
        const FString Path=FString::Printf(TEXT("/Game/Finish/T_Op%s.T_Op%s"),Tiles[Id],Tiles[Id]);
        auto* T=LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
        if(T)T->BlockOnAnyAsyncBuild();
#endif
        const int Width=Id?2048:4096;
        if(!T||T->GetSizeX()!=Width||T->GetSizeY()!=Width||T->SRGB||T->VirtualTextureStreaming)
        {
            Missing[Id]=true;
            UE_LOG(LogTemp,Display,TEXT("Operator finish %s unavailable. Retaining the standard material."),Tiles[Id]);
            return nullptr;
        }
        T->bForceMiplevelsToBeResident=true;
        Images[Id]=T;
    }
    return Images[Id].Get();
}
}
