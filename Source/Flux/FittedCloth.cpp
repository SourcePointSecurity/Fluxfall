#include "FittedCloth.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FittedCloth
{
void Finish(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic* Gem,int32 Garment,bool Woven)
{
 if(!FApp::CanEverRender()||FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))||
    FParse::Param(FCommandLine::Get(),TEXT("PlainCapeFlight")))return;
 UMaterialInterface* Metal=nullptr;
 UMaterialInterface* Textile=nullptr;
 for(int32 K=0;K<Mesh.GetNumSections();++K){
  const auto* Base=Mesh.GetProcMeshSection(K);
  const auto* Prior=Mesh.GetMaterial(K);
  if(!Base||!Prior||Prior==Gem||Base->ProcVertexBuffer.IsEmpty())continue;
  if(const auto* Plain=Cast<UMaterialInstanceDynamic>(Prior);Plain&&Plain->GetOuter()==&Mesh)continue;
  if(Woven){
   if(!Textile)Textile=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Filament.M_Filament"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(Textile){
    auto Out=*Base;
    for(auto& V:Out.ProcVertexBuffer){
     const auto& P=V.Position;
     V.UV0=FVector2D(.5+P.Y/69.,-P.Z/85.);
     auto Width=(FVector::RightVector-V.Normal*V.Normal.Y).GetSafeNormal();
     if(!Width.IsNearlyZero())V.Tangent=FProcMeshTangent(Width,V.Normal.X>0.);
    }
    Mesh.SetProcMeshSection(K,Out);
    Mesh.SetMaterial(K,Textile);
   }
  }else{
   if(!Metal)Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Coinsmith.M_Coinsmith"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Metal)continue;
   if(Garment>=0){
    auto Out=*Base;
    const FVector2D Offset(.037*.5*(Garment%23),.071*.5*(Garment%13));
    for(auto& V:Out.ProcVertexBuffer)V.UV0+=Offset;
    Mesh.SetProcMeshSection(K,Out);
   }
   Mesh.SetMaterial(K,Metal);
  }
 }
}
void FSilk::Set(UProceduralMeshComponent& Mesh,float Turn)
{
 Twin.Reset();Cloth=&Mesh;
 LastTurn=Turn;Step=Max=Tail=0;Orders=0;InMotion=false;
 for(auto& N:Nodes)N=FVector2f::ZeroVector;
 for(auto& N:Speed)N=FVector2f::ZeroVector;
 FBox Bounds(ForceInit);
 Layers.Reset();
 Layers.SetNum(Mesh.GetNumSections());
 for(int32 K=0;K<Layers.Num();++K){
  const auto* Origin=Mesh.GetProcMeshSection(K);
  if(!Origin)continue;
  auto& Part=Layers[K];
  const int32 Len=Origin->ProcVertexBuffer.Num();
  Part.Source.Reserve(Len);Part.UV.Reserve(Len);Part.Color.Reserve(Len);
  Part.Normals.Reserve(Len);Part.Tangents.Reserve(Len);
  for(const auto& V:Origin->ProcVertexBuffer){
   Bounds+=V.Position;
   Part.Source.Add(V.Position);Part.UV.Add(V.UV0);Part.Color.Add(V.Color);
   Part.Normals.Add(V.Normal);Part.Tangents.Add(V.Tangent);
   Tail=FMath::Max(Tail,-float(V.Position.Z));
  }
  Part.Points=Part.Source;
  Part.RestNormals=Part.Normals;Part.RestTangents=Part.Tangents;
 }
 Tail=FMath::Max(47.f,Tail);
 RestCenter=Bounds.IsValid?Bounds.GetCenter():FVector::ZeroVector;
 double Radius2=0.;
 for(const auto& Layer:Layers)for(const auto& P:Layer.Source)
  Radius2=FMath::Max(Radius2,FVector::DistSquared(P,RestCenter));
 RestRadius=FMath::Sqrt(Radius2);
}
void FSilk::Solve(float S,float Dt,float Turn)
{
 // Centimetres, radians, seconds. Pinned yoke and three fixed substeps per
 // 30 Hz frame. Strain limits prevent neighboring panels inverting during
 // an abrupt 180 degree turn. The inner stop keeps the cloth behind the legs.
 const float Advance=FMath::Clamp(FMath::FindDeltaAngleDegrees(LastTurn,Turn),-15.f,15.f);
 LastTurn=Turn;
 constexpr float H=1.f/90.f;
 const int Substeps=FMath::Clamp(FMath::CeilToInt(Dt/H),1,8);
 const float Sub=FMath::Min(H,Dt/Substeps);
 for(int Tick=0;Tick<Substeps;++Tick){
  for(int Y=1;Y<Height;++Y){
   const float Drop=float(Y)/(Height-1);
   const float Weight=FMath::SmoothStep(.11f,1.f,Drop);
   const float Gust=S*2.76f-Drop*3.81f;
   for(int X=0;X<Width;++X){
    const int Id=Y*Width+X;
    const float Along=X*2.f/(Width-1)-1.f;
    const auto Pos=Nodes[Id];
    const auto Left=Nodes[X>0?Id-1:Id];
    const auto Right=Nodes[X+1<Width?Id+1:Id];
    const auto Above=Nodes[Id-Width];
    const auto Below=Nodes[Y+1<Height?Id+Width:Id];
    const auto Lap=Left+Right+Above+Below-4.f*Pos;
    const float Stream=FMath::Sin(Gust+Along*2.1f);
    const float Cross=FMath::Sin(Gust*.75f+Along);
    const FVector2f Wind(-4.96f+2.8f*Stream-.23f*FMath::Abs(Advance),2.72f*Cross+.94f*Advance);
    const auto Force=(Wind*Weight-Pos)*39.f+Lap*161.f-Speed[Id]*9.23f;
    Speed[Id]+=Force*Sub;
   }
  }
  for(int Y=1;Y<Height;++Y){
   for(int X=0;X<Width;++X){
    const int Id=Y*Width+X;
    const auto Up=Nodes[Id-Width];
    auto& Out=Nodes[Id];Out+=Speed[Id]*Sub;
    const float Gap=FMath::Min(1.65f,Y*.31f);
    Out.X=FMath::Clamp(Out.X,FMath::Max(-11.f,Up.X-Gap),FMath::Min(.35f,Up.X+Gap));
    Out.Y=FMath::Clamp(Out.Y,FMath::Max(-10.f,Up.Y-Gap),FMath::Min(10.f,Up.Y+Gap));
    Max=FMath::Max(Max,Out.Size());
   }
  }
 }
}
void FSilk::Frame(float Time,float Dt,float Turn,bool Enabled)
{
 auto* C=Cloth.Get();
 if(!C||!C->IsVisible()||C->GetNumSections()!=Layers.Num()||!FApp::CanEverRender())return;
 if(!Enabled&&!InMotion){LastTurn=Turn;return;}
 if(Enabled){
  Step=FMath::Min(.085f,Step+Dt);
  if(Step<.032f)return;
  Solve(Time,Step,Turn);Step=0;
 }else{
  for(auto& N:Nodes)N=FVector2f::ZeroVector;
  for(auto& N:Speed)N=FVector2f::ZeroVector;
  LastTurn=Turn;
 }
 InMotion=Enabled;
 auto* Copy=Twin.Get();
 if(Copy&&Copy->GetNumSections()!=Layers.Num())Copy=nullptr;
 // Interpolate slopes, not just displacements. Central differences at
 // the nodes prevent a highlight breaking along every cell boundary.
 FVector2f Crosswise[Count],Down[Count];
 for(int J=0;J<Count;++J){
  const int X=J%Width,Y=J/Width;
  const int Left=X?J-1:J,Right=X+1<Width?J+1:J;
  const int Top=Y?J-Width:J,Bottom=Y+1<Height?J+Width:J;
  Crosswise[J]=(Nodes[Right]-Nodes[Left])*(float(Width-1)/(69.f*(Right-Left)));
  Down[J]=(Nodes[Bottom]-Nodes[Top])*(-float(Height-1)/((Tail-12.f)*((Bottom-Top)/Width)));
 }
 for(int K=0;K<Layers.Num();++K){
  auto& L=Layers[K];
  if(!L.Source.Num()||C->GetProcMeshSection(K)->ProcVertexBuffer.Num()!=L.Source.Num())continue;
  for(int N=0;N<L.Source.Num();++N){
   const auto Point=L.Source[N];
   const float U=FMath::Clamp(.5f+float(Point.Y)/69.f,0.f,1.f)*(Width-1);
   const float V=FMath::Clamp((-float(Point.Z)-12.f)/(Tail-12.f),0.f,1.f)*(Height-1);
   const int A=FMath::Min(int(U),Width-2),B=FMath::Min(int(V),Height-2),J=B*Width+A;
   auto Sample=[&](const FVector2f* Field){
    return FMath::Lerp(FMath::Lerp(Field[J],Field[J+1],U-A),
      FMath::Lerp(Field[J+Width],Field[J+Width+1],U-A),V-B);
   };
   const auto Shift=Sample(Nodes);
   L.Points[N]=Point+FVector(Shift.X,Shift.Y,Shift.SizeSquared()*.021f);
   const auto& Normal=L.RestNormals[N];
   const auto& Tangent=L.RestTangents[N];
   if(!Enabled||Point.Z>=-12.){
    L.Normals[N]=Normal;L.Tangents[N]=Tangent;
    continue;
   }
   // The third displacement component is the small lift of the hem.
   // Transform the tangent by the Jacobian, the normal by its cofactor.
   const auto DY=FMath::Abs(Point.Y)<34.5?Sample(Crosswise):FVector2f::ZeroVector;
   const auto DZ=Sample(Down);
   const FVector X=FVector::ForwardVector;
   const FVector Y(DY.X,1.+DY.Y,.042*(Shift|DY));
   const FVector Z(DZ.X,DZ.Y,1.+.042*(Shift|DZ));
   const auto Face=((Y^Z)*Normal.X+(Z^X)*Normal.Y+(X^Y)*Normal.Z).GetSafeNormal();
   const auto U0=Tangent.TangentX;
   const auto Warp=X*U0.X+Y*U0.Y+Z*U0.Z;
   const auto U1=(Warp-Face*(Warp|Face)).GetSafeNormal();
   L.Normals[N]=Face.IsNearlyZero()?Normal:Face;
   L.Tangents[N]=U1.IsNearlyZero()?Tangent:FProcMeshTangent(U1,Tangent.bFlipTangentY);
  }
  C->UpdateMeshSection(K,L.Points,L.Normals,L.UV,{},{},{},L.Color,L.Tangents);
  if(Copy&&Copy->GetProcMeshSection(K)->ProcVertexBuffer.Num()==L.Source.Num())
   Copy->UpdateMeshSection(K,L.Points,L.Normals,L.UV,{},{},{},L.Color,L.Tangents);
 }
 ++Orders;
}
}
