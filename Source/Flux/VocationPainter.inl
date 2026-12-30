// Small, frame-local triangle renderer for muted gallery rehearsals.
// World coordinates are metres. Positive X is downrange. The near edge of
// the deck is -Y and the sky is +Z. Colors are packed sRGB.
using Ink=std::uint32_t;
constexpr float Circle=6.28318530718f;
constexpr Ink Ice=0xdffff8,Gold=0xffbf62,Steel=0x33465e,Navy=0x112136,Red=0xff624d,Blue=0x43e1fa;
inline float Unit(float Value){return Value<=0?0.f:Value>=1?1.f:Value;}
inline float Ease(float Start,float End,float T){
 const float U=Unit((T-Start)/(End-Start));
 return U*U*(3-2*U);
}
inline float Bell(float X){
 const float U=Unit(X);
 return 4*U*(1-U);
}
inline float Abs(float V){return V<0?-V:V;}
inline int Channel(Ink Color,int Shift){return int((Color>>Shift)&255u);}
inline int Byte(float Value){return Value>=255?255:Value<=0?0:int(Value+.5f);}
inline Ink RGB(int R,int G,int B){return 0xff000000u|(Ink(R)<<16)|(Ink(G)<<8)|Ink(B);}
inline Ink Blend(Ink A,Ink B,float W){
 const float K=Unit(W);
 return RGB(Byte(Channel(A,16)*(1-K)+Channel(B,16)*K),
            Byte(Channel(A,8)*(1-K)+Channel(B,8)*K),
            Byte(Channel(A,0)*(1-K)+Channel(B,0)*K));
}
inline Ink Lit(Ink Color,float Power){
 return RGB(Byte(Channel(Color,16)*Power),Byte(Channel(Color,8)*Power),Byte(Channel(Color,0)*Power));
}
struct V
{
 float X=0,Y=0,Z=0;
 constexpr V operator+(V P)const{return {X+P.X,Y+P.Y,Z+P.Z};}
 constexpr V operator-(V P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
 constexpr V operator*(float F)const{return {X*F,Y*F,Z*F};}
 constexpr float Dot(V P)const{return X*P.X+Y*P.Y+Z*P.Z;}
 constexpr V Cross(V P)const{return {Y*P.Z-Z*P.Y,Z*P.X-X*P.Z,X*P.Y-Y*P.X};}
 float Length()const{return std::sqrt(Dot(*this));}
 V Axis()const{
  const float L=Length();
  return L>.00001f?(*this)*(1/L):V{};
 }
};
constexpr V East{1,0,0},North{0,1,0},Up{0,0,1};
inline V Between(V P,V Q,float T){return P+(Q-P)*T;}
inline V Spin(V X,V Y,float Angle){return X*std::cos(Angle)+Y*std::sin(Angle);}
inline V Anchor(float Angle){return Spin(East,North,Angle);}
struct FPoint {float X,Y,Z;};
struct FStage
{
 int Wide,Tall;
 std::uint8_t* Pixels;
 std::vector<float> Depth;
 V Eye,Ahead,Across,High;
 float Lens=738;
 explicit FStage(void* BGRA,float U,bool Large):
  Wide(Large?Width:TileWidth),Tall(Large?Height:TileHeight),Pixels(static_cast<std::uint8_t*>(BGRA)),Depth(Wide*Tall,0.f){
  const float Swing=std::sin(Circle*U);
  Eye={-3.35f+.40f*Swing,-9.46f+.19f*std::cos(Circle*U),3.42f+.09f*Swing};
  Ahead=(V{.12f,0,1.36f}-Eye).Axis();
  Across=Ahead.Cross(Up).Axis();
  High=Across.Cross(Ahead);
  Lens=(Lens+13*Bell(U))*float(Wide)/TileWidth;
 }
 FPoint Screen(V P)const{
  const V Relative=P-Eye;
  const float Z=Relative.Dot(Ahead);
  if(Z<.15f)return {0,0,-1};
  const float D=1/Z;
  return {Wide*.5f+Lens*D*Relative.Dot(Across),Tall*.5f-Lens*D*Relative.Dot(High),D};
 }
 void Put(int At,Ink Color){
  Color|=0xff000000u;
  std::memcpy(Pixels+4*At,&Color,4);
 }
 Ink Read(int At)const{
  Ink Result;
  std::memcpy(&Result,Pixels+4*At,4);
  return Result;
 }
 // Draw only the covered span of each row. This avoids scanning a full
 // bounding box for long diagonal beams, ribbons and the floor triangles.
 void Face(FPoint A,FPoint B,FPoint C,Ink Color){
  if(A.Z<=0||B.Z<=0||C.Z<=0)return;
  if(B.Y<A.Y)std::swap(A,B);
  if(C.Y<B.Y)std::swap(B,C);
  if(B.Y<A.Y)std::swap(A,B);
  if(C.Y<=.5f||A.Y>Tall-.5f||C.Y-A.Y<.0001f)return;
  const float DX=B.X-A.X,DY=B.Y-A.Y,SX=C.X-A.X,SY=C.Y-A.Y;
  const float Area=DX*SY-DY*SX;
  if(Abs(Area)<.03f)return;
  const float DZ=B.Z-A.Z,CZ=C.Z-A.Z;
  const float U=(DZ*SY-CZ*DY)/Area,W=(CZ*DX-DZ*SX)/Area;
  const float BaseX=SX/SY,TopX=DY>.00001f?DX/DY:0,BottomX=C.Y-B.Y>.00001f?(C.X-B.X)/(C.Y-B.Y):0;
  const int First=std::max(0,int(std::ceil(A.Y-.5f)));
  const int End=std::min(Tall,int(std::ceil(C.Y-.5f)));
  for(int J=First;J<End;++J){
   const float Row=J+.5f;
   const float M=A.X+(Row-A.Y)*BaseX;
   const float N=Row<B.Y?A.X+(Row-A.Y)*TopX:B.X+(Row-B.Y)*BottomX;
   const int Start=std::max(0,int(std::ceil(std::min(M,N)-.5001f)));
   const int Finish=std::min(Wide,int(std::ceil(std::max(M,N)-.4999f)));
   int Pixel=J*Wide+Start;
   float Near=A.Z+(Row-A.Y)*W+(Start+.5f-A.X)*U;
   for(int I=Start;I<Finish;++I,++Pixel,Near+=U){
    if(Near<Depth[Pixel])continue;
    Depth[Pixel]=Near;Put(Pixel,Color);
   }
  }
 }
 void Tri(V A,V B,V C,Ink Color){Face(Screen(A),Screen(B),Screen(C),Color);}
 void Quad(V A,V B,V C,V D,Ink Color){
  const auto A0=Screen(A),B0=Screen(B),C0=Screen(C),D0=Screen(D);
  Face(A0,B0,C0,Color);Face(A0,C0,D0,Color);
 }
 void Glow(V Center,float Radius,Ink Color,float Gain){
  if(Radius<=0||Gain<=0)return;
  const auto P=Screen(Center);
  if(P.Z<=0)return;
  const float Range=std::min(155.f*Wide/TileWidth,Lens*Radius*P.Z);
  if(Range<1)return;
  const int X0=std::max(0,int(P.X-Range)),X1=std::min(Wide-1,int(P.X+Range));
  const int Y0=std::max(0,int(P.Y-Range)),Y1=std::min(Tall-1,int(P.Y+Range));
  const float K=1/(Range*Range);
  const float Red0=Channel(Color,16)*Gain,Green0=Channel(Color,8)*Gain,Blue0=Channel(Color,0)*Gain;
  for(int J=Y0;J<=Y1;++J)for(int I=X0;I<=X1;++I){
   const float X=I+.5f-P.X,Y=J+.5f-P.Y;
   const float Weight=1-(X*X+Y*Y)*K;
   if(Weight<=0)continue;
   const int Pixel=J*Wide+I;
   if(P.Z+Radius*P.Z*P.Z*.55f<Depth[Pixel])continue;
   const float L=Weight*Weight*Weight;
   const auto Base=Read(Pixel);
   Put(Pixel,RGB(Byte(Channel(Base,16)+Red0*L),Byte(Channel(Base,8)+Green0*L),Byte(Channel(Base,0)+Blue0*L)));
  }
 }
 void Box(V Center,V X,V Y,V Z,Ink Color){
  const V A=Center-X-Y-Z,B=Center+X-Y-Z,C=Center+X+Y-Z,D=Center-X+Y-Z;
  const V E=A+Z*2,F=B+Z*2,G=C+Z*2,H=D+Z*2;
  Quad(A,B,C,D,Lit(Color,.54f));
  Quad(A,B,F,E,Lit(Color,.86f));Quad(B,C,G,F,Lit(Color,.69f));
  Quad(C,D,H,G,Lit(Color,.66f));Quad(D,A,E,H,Lit(Color,.75f));
  Quad(E,F,G,H,Lit(Color,1.14f));
 }
 void Crate(V Center,float X,float Y,float Z,Ink Color){
  Box(Center,East*(X*.5f),North*(Y*.5f),Up*(Z*.5f),Color);
 }
 void Tube(V Start,V End,float Tail,float Tip,Ink Color,int Sides=7,float Phase=.18f){
  const V N=(End-Start).Axis();
  const V X=N.Cross(Abs(N.Z)>.83f?North:Up).Axis(),Y=N.Cross(X);
  const auto Light=(V{-.32f,-.56f,.76f}).Axis();
  const float Step=Circle/float(Sides);
  V Left=Spin(X,Y,Phase);
  for(int I=0;I<Sides;++I){
   const V Right=Spin(X,Y,Phase+(I+1)*Step);
   const V A=Start+Left*Tail,B=Start+Right*Tail,C=End+Right*Tip,D=End+Left*Tip;
   const float Shade=.78f+.228f*(Left+Right).Dot(Light);
   Quad(A,B,C,D,Lit(Color,Shade));
   if(Tail>.001f)Tri(A,B,Start,Lit(Color,.73f-.3f*N.Z));
   if(Tip>.001f)Tri(C,D,End,Lit(Color,.88f+.32f*N.Z));
   Left=Right;
  }
 }
 void Cut(V A,V B,float Radius,Ink Color){
  const V X=(B-A).Cross(Ahead).Axis()*Radius;
  Quad(A-X,A+X,B+X,B-X,Color);
 }
 void Spark(V A,V B,float Radius,Ink Color){
  const V Tilt=Ahead*(-.009f);
  Cut(A,B,Radius,Color);
  Cut(A+Tilt,B+Tilt,std::max(.006f,Radius*.38f),Blend(Color,Ice,.86f));
 }
 void Loop(V Center,V X,V Y,float Radius,float Thick,Ink Color,int Count=20,float Offset=0,float Span=Circle){
  if(Radius<=0||Thick<=0)return;
  V Left=Spin(X,Y,Offset);
  for(int I=0;I<Count;++I){
   const V Right=Spin(X,Y,Offset+(I+1)*Span/Count);
   Quad(Center+Left*(Radius-Thick),Center+Left*(Radius+Thick),Center+Right*(Radius+Thick),Center+Right*(Radius-Thick),Color);
   Left=Right;
  }
 }
 void Plate(V Center,V X,V Y,float Radius,Ink Color,int Sides=14){
  V Old=Center+X*Radius;
  for(int J=1;J<=Sides;++J){
   V Edge=Center+Spin(X,Y,Circle*J/Sides)*Radius;
   Tri(Center,Old,Edge,Color);Old=Edge;
  }
 }
 void Jewel(V At,float Radius,Ink Color){
  Tube(At,At+High*Radius,Radius*.76f,0,Color,5);
  Tube(At,At-High*.93f*Radius,Radius*.76f,0,Lit(Color,.81f),5);
 }
 void Halo(V At,float Radius,Ink Color){
  Loop(At,Across,High,Radius,.022f,Color);
  Loop(At,Across,High,Radius*.74f,.011f,Blend(Color,Ice,.62f));
  Glow(At,Radius*1.34f,Color,.29f);
 }
};
