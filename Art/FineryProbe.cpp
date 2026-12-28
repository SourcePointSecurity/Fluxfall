// Independent C++17 loader and coverage test for Filigree. No engine or device access.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace FineryProbe {
static void Require(bool ok,const char* what) { if(!ok) throw std::runtime_error(what); }
struct Vector {
    float x,y,z;
    Vector operator+(Vector b)const{return {x+b.x,y+b.y,z+b.z};}
    Vector operator-(Vector b)const{return {x-b.x,y-b.y,z-b.z};}
    Vector operator*(float k)const{return {x*k,y*k,z*k};}
    float Dot(Vector b)const{return x*b.x+y*b.y+z*b.z;}
    Vector Cross(Vector b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    bool operator<(Vector b)const{return std::tie(x,y,z)<std::tie(b.x,b.y,b.z);}
};
struct Face {
    unsigned pigment;
    Vector a,b,c;
};
constexpr unsigned pulse=0xff355c;
struct Decoder {
    std::string bytes;
    size_t p=0;
    bool White()const{ return p<bytes.size()&&(bytes[p]==' '||bytes[p]=='\r'||bytes[p]=='\n'||bytes[p]=='\t'); }
    void Skip(){while(White())++p;}
    bool Digit()const{return p<bytes.size()&&bytes[p]>='0'&&bytes[p]<='9';}
    float Number(){
        Skip();bool neg=(p<bytes.size() && bytes[p]=='-'); if(neg)++p;
        Require(Digit(),"digit expected");
        int v=0,d=1;
        while(Digit()){
            v=v*10+bytes[p++]-'0';Require(v<=1024,"RailArt integral magnitude");
        }
        if(p<bytes.size() && bytes[p]=='.'){
            ++p;Require(Digit(),"empty fraction");
            while(Digit()){
                Require(d<1000,"RailArt precision");
                v=v*10+bytes[p++]-'0';d*=10;
            }
        }
        Require(p==bytes.size()||White(),"invalid separator");
        return float(neg?-v:v)/float(d);
    }
    std::vector<Face> Read(){
        Require(!bytes.empty()&&bytes.size()<=1024u*1024u,"RailArt byte limit");
        std::vector<Face> mesh;Skip();
        while(p<bytes.size()){
            Require(mesh.size()<9300,"RailArt face limit");
            unsigned rgb=0;
            for(int i=0;i<3;++i){
                float v=Number();
                Require(v>=0.f&&v<=255.f&&int(v)==v,"integer color");
                rgb=(rgb<<8)|unsigned(v);
            }
            Require((rgb>>16)!=255||rgb==pulse,"signal mask");
            auto Point=[&](){return Vector{Number(),Number(),Number()};};
            Vector a=Point(),b=Point(),c=Point();
            Vector normal=(c-a).Cross(b-a);
            Require(normal.Dot(normal)>1.e-8f,"degenerate normal");
            mesh.push_back({rgb,a,c,b});Skip();
        }
        Require(!mesh.empty(),"no faces");return mesh;
    }
};
struct Shape {
    Vector lo{999,999,999},hi{-999,-999,-999};
    void Add(Vector v){
        lo={std::min(v.x,lo.x),std::min(v.y,lo.y),std::min(v.z,lo.z)};
        hi={std::max(v.x,hi.x),std::max(v.y,hi.y),std::max(v.z,hi.z)};
    }
    float MaxSide()const{Vector d=hi-lo;return std::max({d.x,d.y,d.z});}
};
static int Raster(const std::vector<Face>& mesh,float azimuth,float elevation){
    constexpr int N=240;
    const float a=.01745329252f*azimuth,t=.01745329252f*elevation;
    const Vector right{-std::sin(a),std::cos(a),0},out{std::cos(a)*std::cos(t),std::sin(a)*std::cos(t),std::sin(t)};
    const Vector up=out.Cross(right);
    auto Turn=[&](Vector v){return Vector{v.Dot(right),v.Dot(up),v.Dot(out)};};
    Shape box;for(auto& q:mesh)for(auto v:{q.a,q.b,q.c})box.Add(Turn(v));
    const auto size=box.hi-box.lo;
    const float k=N*.87f/std::max(size.x,size.y);
    auto Screen=[&](Vector v){return (Turn(v)-(box.hi+box.lo)*.5f)*k+Vector{N*.5f,N*.5f,0};};
    std::vector<float> depth(N*N,-9999.f);
    std::vector<unsigned> hit(N*N,0);
    for(auto& q:mesh){
        Vector a0=Screen(q.a),b=Screen(q.b),c=Screen(q.c);
        Vector e=b-a0,f=c-a0;float den=e.Cross(f).z;
        if(den<=.00001f)continue;
        auto y0=int(std::min({a0.y,b.y,c.y})),y1=int(std::max({a0.y,b.y,c.y}));
        auto x0=int(std::min({a0.x,b.x,c.x})),x1=int(std::max({a0.x,b.x,c.x}));
        Require(y0>6&&x0>6&&y1<N-6&&x1<N-6,"image margin");
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            Vector d=Vector{x+.5f,y+.5f,0}-a0;
            float u=d.Cross(f).z/den,v=e.Cross(d).z/den;
            if(u<0||v<0||u+v>1)continue;
            int index=y*N+x;
            float z=a0.z+e.z*u+f.z*v;
            if(z>depth[index]){depth[index]=z;hit[index]=q.pigment;}
        }
    }
    Require(std::count(hit.begin(),hit.end(),0u)<N*N*95/100,"empty projection");
    return int(std::count(hit.begin(),hit.end(),pulse));
}
static void Check(int id,const std::string& dir) {
    const std::string file=dir+"/inlay"+std::to_string(id)+".tri";
    std::ifstream f(file,std::ios::binary);
    Require(f.good(),"missing mesh");
    Decoder d{std::string(std::istreambuf_iterator<char>(f),{})};
    auto mesh=d.Read();
    Shape box;double volume=0;
    std::set<unsigned> colors;
    std::map<std::pair<Vector,Vector>,int> edges;
    std::set<std::array<Vector,3>> triangles;
    for(const auto& q:mesh){
        colors.insert(q.pigment);
        std::array<Vector,3> pts={q.a,q.b,q.c};
        for(int k=0;k<3;++k){
            auto p=pts[k],r=pts[(k+1)%3];
            box.Add(p);
            if(p<r)edges[{p,r}]++;
            else edges[{r,p}]--;
        }
        volume+=q.a.Dot(q.b.Cross(q.c))/6.;
        std::sort(pts.begin(),pts.end());
        Require(triangles.insert(pts).second,"coplanar duplicate");
    }
    for(auto& e:edges)Require(!e.second,"open or flipped seam");
    Require(volume>2.0,"inverted geometry");
    Require(colors.count(pulse)==1 && colors.size()<=10,"limited palette");
    auto center=(box.lo+box.hi)*.5f;
    Require(center.Dot(center)<.000001f,"off pivot");
    const float low[]={8,10,25,29},high[]={13,17,36,37};
    Require(box.MaxSide()>low[id%4]&&box.MaxSide()<high[id%4],"body scale");
    int minLamp=100000;
    for(int a=-180;a<180;a+=15){
        int lit=Raster(mesh,float(a),18.f);
        if(std::abs(a)<=30)minLamp=std::min(minLamp,lit);
    }
    Require(minLamp>9,"occluded signal");
    Vector b=box.hi-box.lo;
    std::cout<<id<<','<<mesh.size()<<','<<d.bytes.size()<<','<<colors.size()<<','<<std::fixed<<std::setprecision(3)<<b.x<<','<<b.y<<','<<b.z<<','<<minLamp<<'\n';
}
}
int main(int argc,char** argv){
    std::cout<<"id,faces,bytes,colors,x,y,z,min_visible_lamp_pixels\n";
    for(int i=0;i<24;++i){
        try{FineryProbe::Check(i,argc>1?argv[1]:"../Content/Models");}
        catch(const std::exception& e){std::cerr<<"inlay"<<i<<" "<<e.what()<<'\n';return 1;}
    }
    return 0;
}
