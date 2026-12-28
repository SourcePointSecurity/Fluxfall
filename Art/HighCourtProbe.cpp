// Portable tests of the real project parser, shader classification, stamp and
// attachment transforms. Compile via Bench.py. No Unreal headers or game code run.
#include "HighCourtGenerated.inl"
#include <set>

static constexpr const char* Names[]={"sol","anvil","seer"};
static constexpr const char* Legacy[]={"pharaoh","forge","oracle"};
static constexpr const char* Types[]={"body","leg","arm","off","core"};
static constexpr double Degrees=3.141592653589793/180.;
static constexpr double Scale[]={1.8,2.,1.65};
static int Negative=0,Reads=0,FacesRead=0,Projected=0;
static FPattern Library[Styles][Shapes];
static std::wstring file(const std::string& name)
{
    std::ifstream in(name,std::ios::binary);
    assert(in.good());
    std::string s((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    assert(!s.empty()&&s.size()<=786432);
    return {s.begin(),s.end()};
}
static std::string path(int style,int shape,bool classic=false)
{
    std::string folder=classic?LEGACY_DIR:"Content/Models/reg_";
    return folder+(classic?Legacy:Names)[style]+"_"+Types[classic&&shape==Other?Main:shape]+".tri";
}
static bool parse(FPattern& piece,int i,int p,std::wstring input)
{
    ++Reads;
    return piece.Decode(i,p,input.data(),int(input.size()));
}
static void reject(int i,int p,const std::wstring& w)
{
    FPattern obj;
    assert(!parse(obj,i,p,w));
    assert(obj.Stamps.empty());
    ++Negative;
}
static void decode(int i,int p)
{
    const auto src=file(path(i,p));
    reject(i,p,{});
    reject(i,p,L"bad");
    reject(i,p,src.substr(0,src.size()/2));
    reject(i,p,src.substr(0,src.size()-10));
    reject(i,p,src+L"\n"+src.substr(0,src.find(L'\n')));
    const auto tail=src.substr(src.find(L'\n'));
    for(auto h:{L"0 0 0 500 3 2 2 0 2 0 1 1",L"0 0 0 nan 0 0 1 0 1 0 1 0",L"266 1 1 1 0 0 0 1 0 0 0 1",
                L"255 22 87 1 0 0 0 1 0 0 0 1",L"0 0 0 0 0 0 0 0 0 0 0 0"})
        reject(i,p,h+tail);
    if(Dynamic(p))
    {
        auto a=src;
        for(size_t j=0;(j=a.find(L"255 53 92 ",j))!=std::wstring::npos;)a[j+2]=L'2';
        reject(i,p,a);
    }
    auto& piece=Library[i][p];
    assert(parse(piece,i,p,src));
    assert(piece.Stamps.Num()==Faces[i][p]);
    FacesRead+=piece.Stamps.Num();
}
static void coating(int i)
{
    int total=0,verts=0,draws=0,old=0,groups=0;
    for(int k=0;k<Joints;++k)
    {
        const int shape=Piece[k];
        FCoating slabs[Layers];
        const auto& piece=Library[i][shape];
        for(const auto& f:piece.Stamps)slabs[f.Layer()].Add(f);
        for(int j=0;j<Layers;++j)
        {
            const auto& s=slabs[j].Data;
            const auto& v=s.ProcVertexBuffer;
            const auto& ids=s.ProcIndexBuffer;
            assert(ids.Num()==piece.Counts[j]*3);
            if(!v.Num())continue;
            ++draws;
            verts+=v.Num();
            const double tile=j==Alloy||j==ColorPlate?25.:61.;
            for(int t=0;t<ids.Num();t+=3)
            {
                ++total;
                const auto& a=v.at(ids.at(t));
                const auto& b=v.at(ids.at(t+1));
                const auto& c=v.at(ids.at(t+2));
                const auto n=((c.Position-a.Position)^(b.Position-a.Position)).GetSafeNormal();
                for(int q=0;q<3;++q)
                {
                    const auto& x=v.at(ids.at(t+q));
                    const auto& y=v.at(ids.at(t+(q+1)%3));
                    assert(x.Normal.Equals(n,1.e-6));
                    const auto axis=x.Tangent.TangentX;
                    assert(!x.Tangent.Flip&&abs(axis.SizeSquared()-1.)<1.e-6&&abs(FVector::DotProduct(n,axis))<1.e-6);
                    const auto e=x.Position-y.Position;
                    const double du=(x.UV0.X-y.UV0.X)*tile,dv=(x.UV0.Y-y.UV0.Y)*tile;
                    assert(abs(e.SizeSquared()-du*du-dv*dv)<1.e-5*(1.+e.SizeSquared()));
                }
            }
        }
        auto w=file(path(i,shape,true));std::set<uint32> mats;
        assert(FluxShapeData::ForEachFace(w.data(),int(w.size()),[&](FColor C,const FVector*)
        {
            ++old;mats.emplace(uint32(C.R)*65536+C.G*256+C.B);
            return true;
        }));
        groups+=int(mats.size());
    }
    assert(total==Assembled(i)&&draws<groups&&draws<=21&&total<19000);
    std::printf("%s legacy %d/%d new %d/%d vertices %d\n",Names[i],old,groups,total,draws,verts);
    for(int t=0;t<=100;++t)
    {
        float w=t*.01f;
        auto On=Light(i,false,w,0,0,false);
        auto Idle=Light(i,false,0,0,0,false);
        auto Eye=Light(i,true,w,0,0,false);
        auto Break=Light(i,false,w,0,0,true);
        assert(Eye.R>Eye.G*4&&Eye.R>2.6f);
        assert(Break.B<.25f&&On.R+On.G+On.B>=Idle.R+Idle.G+Idle.B);
        if(t==100)assert(On.R+On.G+On.B>6*(Idle.R+Idle.G+Idle.B));
    }
}
static FVector turn(FVector p,double pitch,double roll)
{
    const double a=Degrees*pitch,b=Degrees*roll;
    const double z=p.Z*cos(b)-p.Y*sin(b);
    return {p.X*cos(a)-z*sin(a),p.Y*cos(b)+p.Z*sin(b),p.X*sin(a)+z*cos(a)};
}
struct FScreen
{
    struct FPoint {double u,v,d;};
    static constexpr int Edge=680;
    static constexpr double Focal=895.214;
    std::vector<double> depth;
    std::vector<int> layer;
    FVector eye,aim,x,y,z;
    FScreen():depth(Edge*Edge),layer(Edge*Edge){}
    void setup(FVector at,FVector focus)
    {
        eye=at;aim=focus;
        x=(aim-eye).GetSafeNormal();y=(x^FVector::UpVector).GetSafeNormal();z=y^x;
        std::fill(depth.begin(),depth.end(),0.);
        std::fill(layer.begin(),layer.end(),0);
    }
    FPoint project(FVector p)const
    {
        auto d=p-eye;
        double inv=1./FVector::DotProduct(d,x);
        assert(inv>0);
        return {Edge*.5+inv*Focal*FVector::DotProduct(d,y),Edge*.5+inv*Focal*FVector::DotProduct(d,z),inv};
    }
    // Opaque one-sided coverage at 1920x1080, HFOV 94. Central 680-square crop.
    void add(const FVector (&v)[3],int code)
    {
        if(FVector::DotProduct((v[2]-v[0])^(v[1]-v[0]),eye-v[0])<=0.)return;
        auto a=project(v[0]),b=project(v[1]),c=project(v[2]);
        int left=std::max(0,int(std::floor(std::min({a.u,b.u,c.u}))));
        int right=std::min(Edge-1,int(std::ceil(std::max({a.u,b.u,c.u}))));
        int bottom=std::max(0,int(std::floor(std::min({a.v,b.v,c.v}))));
        int top=std::min(Edge-1,int(std::ceil(std::max({a.v,b.v,c.v}))));
        double ub=b.u-a.u,vb=b.v-a.v,uc=c.u-a.u,vc=c.v-a.v;
        double den=ub*vc-vb*uc;
        if(abs(den)<1.e-9)return;
        for(int j=bottom;j<=top;++j)for(int i=left;i<=right;++i)
        {
            const double u=i+.5-a.u,h=j+.5-a.v;
            const double f=(u*vc-h*uc)/den,g=(h*ub-u*vb)/den;
            if(f<0.||g<0.||f+g>1.)continue;
            const double d=a.d+(b.d-a.d)*f+(c.d-a.d)*g;
            const int id=i+j*Edge;
            if(depth[id]<d){depth[id]=d;layer[id]=code;}
        }
    }
};
struct FPose{double t,w,h,move,phase;};
static FScreen Frame;
static int Worst=1000000,Missing=0,Cover=0;
static void distance(int i,double size,double distance,double az,const FPose& pose,FILE* log)
{
    auto [age,W,H,M,phase]=pose;
    auto S=size*Scale[i];
    auto Fly=i==2;
    double swing=M*sin(phase)*29.,lift=Fly?(78+sin(age*3.4+phase*.15)*24+M*8+W*17-H*21):0.;
    double bob=abs(swing)*.15+sin(age*3+phase)*1.3;
    double lean=-6*M+12*W-15*H;
    auto world=[&](FVector p){return turn(p,lean,swing*.11)*S+FVector(0.,0.,85*S+lift+bob-7*H);};
    Frame.setup({distance*cos(az*Degrees),distance*sin(az*Degrees),166.},world(Anchor<FVector>(Core)));
    for(int k=0;k<Joints;++k)
    {
        auto loc=Anchor<FVector>(k);double pitch=0,roll=0,scale=1.;
        const double side=k%2?1:-1;
        if(k<2)
        {
            if(Fly){pitch=-17+sin(age*4)*6-M*16+W*24;roll=side*W*16;}
            else
            {
                double rise=std::pow(std::max(0.,side*cos(phase)),2)*M;
                pitch=side*swing;
                loc=loc+FVector(-5*rise,0.,15*rise-bob/S);
            }
        }
        else if(k<4)
        {
            pitch=-side*swing+W*93+H*39;
            roll=-side*(i==1?(6+W*22):(22+W*52+sin(age*3)*10));
        }
        else if(k==Core){roll=age*95+W*90;scale=1+.29*W;}
        const auto& p=Library[i][Piece[k]];
        for(const auto& tri:p.Stamps)
        {
            FVector v[3];
            for(int n=0;n<3;++n)v[n]=world(loc+turn(FVector(tri.V[n])*scale,pitch,roll));
            Frame.add(v,k==Core?(tri.Layer()==Signal||tri.Fill.A==208?2:3):
                (tri.Layer()==Signal?(k==2?4:5):1));
        }
    }
    ++Projected;
    int px[6]={};
    for(int code:Frame.layer)++px[code];
    int core=Frame.layer[(Frame.Edge/2)*(Frame.Edge+1)];
    if(core!=2)++Missing;
    if(distance>1200&&W>.9&&abs(az)<1)
    {
        Worst=std::min({Worst,px[4],px[5]});
        if(px[4]<8||px[5]<8)++Cover;
    }
    std::fprintf(log,"%s,%.1f,%.0f,%.0f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d\n",Names[i],size,distance,az,age,W,H,M,core==2,px[2],px[2]+px[3],px[4],px[5]);
}
int main()
{
    static_assert(sizeof(FStamp)==40);
    FILE* log=nullptr;
    #if defined(_MSC_VER)
    assert(!fopen_s(&log,"Art/HighCourtSight.csv","w"));
#else
    log=std::fopen("Art/HighCourtSight.csv","w");assert(log);
#endif
    std::fprintf(log,"warden,size,distance,angle,age,tell,strike,stride,center,coreLit,coreVisible,leftLit,rightLit\n");
    const FPose poses[]={{1.8,0,0,0,.56},{1.45,.38,0,0,.56},{2.18,.83,0,0,.56},{2.57,.996,0,0,.56},{2.61,0,.997,0,.56},{3.16,0,0,.91,1.54},{3.76,0,0,.93,4.6},{3.6,1,0,.48,2.7}};
    for(int i=0;i<Styles;++i)
    {
        for(int p=0;p<Shapes;++p)decode(i,p);
        coating(i);
        for(double size:{1.,.8})for(double d:{480.,830.,1350.,1900.,2950.})
        for(double a:{-28.,-16.,0.,16.,28.})for(auto pose:poses)distance(i,size,d,a,pose,log);
    }
    std::fclose(log);
    std::printf("Loaded %d triangles / %zu bytes cache, %d malformed cases. %d projected views, missed center %d, attack minimum %d px, weak tells %d\n",FacesRead,FacesRead*sizeof(FStamp),Negative,Projected,Missing,Worst,Cover);
    return Missing||Cover;
}

