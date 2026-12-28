// Portable checks for KerbworksLayout and the exact in-game tokenizer, reader,
// swatch conversion and stamp code. Launch with KerbworksNative.py.
#include "KerbProbe.inl"
static FTemplate Stock[Units];
static int MaxVertices=0,MaxFaces=0,MaxGroups=0;
static int64_t VerticesChecked=0,FacesChecked=0;
static void assets()
{
    const char* keys[]={"brake","cargo","drum","box","conduit","tray","bank","strut","coil","sled","desk"};
    int rows=0;
    for(int k=0;k<Units;++k)
    {
        std::ifstream input(std::string("Content/Models/kerb_")+keys[k]+".tri");
        assert(bool(input));
        Text data;
        for(char c;input.get(c);)data.push_back(c);
        assert(!data.empty()&&data.size()<131072);
        auto& t=Stock[k];
        assert(!t.Load(k,Text{}));
        Text bad=data;bad.resize(data.size()/2);assert(!t.Load(k,bad));
        bad=data;bad[0]='Q';assert(!t.Load(k,bad));
        bad=data;bad.replace(0,bad.find(L' '),L"255");assert(!t.Load(k,bad));
        const size_t start=data.find(L' ',data.find(L' ',data.find(L' ')+1)+1)+1;
        bad=data;bad.insert(start,L"899919");assert(!t.Load(k,bad));
        bad=data;bad.append(data,0,data.find(L'\n')+1);assert(!t.Load(k,bad));
        bad=data;bad[data.size()/3]=0;assert(!t.Load(k,bad));
        bad=data;bad.replace(start,bad.find(L'\n')-start,L"0 0 0 0 0 0 0 0 0");assert(!t.Load(k,bad));
        assert(t.Load(k,data));rows+=t.Faces.Num();
    }
    std::printf("read %d templates / %d faces / %d bytes packed positions and swatches, %d damage cases\n",
                Units,rows,int(sizeof(FFace))*rows,Units*8);
}
static void verify(EPad type,const FVector& p)
{
    const double x=std::abs(p.X),y=std::abs(p.Y),z=p.Z,r=std::hypot(x,y);
    assert(z>=8.49);
    switch(type)
    {
    case EPad::Brake:assert(x<213&&y<58&&z<=114.35+.5);break;
    // The sign wraps only the long faces, never either endplate at x>233 cm.
    case EPad::Cargo:assert(x<240.5&&y<116&&z<235.5&&(x>230||std::abs(z-182)>21.05));break;
    case EPad::Drum:assert(r>120&&r<132&&z>91.99&&z<241);break;
    case EPad::Box:assert(x<96&&y<96&&z<141);break;
    case EPad::Through:assert(x<591&&y>513.4&&y<680&&z<350);break;
    case EPad::Tram:assert(x<227&&y>555&&y<667&&z<=106.85);break;
    case EPad::Counter:assert(std::abs(p.X-(p.Y>0?204:-204))<331&&y>451&&y<627&&z<=119.85);break;
    case EPad::Step:assert(x<308&&y>274.7&&y<614&&z<=104.35);break;
    case EPad::Orbital:assert(r<130&&z>154&&z<302);break;
    case EPad::Forge:assert(r<129&&z>37&&z<223);break;
    case EPad::Glacier:assert(x<161&&y<85&&z<115);break;
    case EPad::Ward:assert(x<113&&y<74&&z<239);break;
    default:assert(false);
    }
}
static void checkStamp(const FSite& site,int climate)
{
    const FSwatches paint(climate,{.5f,.29f,.18f},{.92f,.41f,.085f},{.35f,.26f,.44f});
    FCluster cluster;
    for(int j=0;j<site.Halves();++j)
        cluster.Stamp(Stock[site.Part()],site,j,paint);
    const auto& verts=cluster.Section.ProcVertexBuffer;
    const auto& idx=cluster.Section.ProcIndexBuffer;
    assert(idx.Num()==site.Cost()*3&&verts.Num()<=idx.Num()&&verts.Num()>0);
    for(auto& v:verts)
    {
        const FVector& n=v.Normal;
        const FVector& u=v.Tangent.TangentX;
        assert(std::abs(n.SizeSquared()-1.)<1.e-8&&std::abs(u.SizeSquared()-1.)<1.e-8);
        assert(std::abs(FVector::DotProduct(n,u))<1.e-7&&std::isfinite(v.UV0.X+v.UV0.Y));
        assert(v.Color.A==14||v.Color.A==24);
        const FVector a=v.Position-FVector(site.X,site.Y,site.Z);
        verify(site.Pad,{a.X*site.C+a.Y*site.S,-a.X*site.S+a.Y*site.C,a.Z});
    }
    for(int j=0;j<idx.Num();j+=3)
    {
        const auto& a=verts.at(idx[j]);const auto& b=verts.at(idx[j+1]);const auto& c=verts.at(idx[j+2]);
        const FVector d=b.Position-a.Position,e=c.Position-a.Position;
        assert((e^d).GetSafeNormal().Equals(a.Normal,1.e-7));
        assert(a.Color==b.Color&&b.Color==c.Color);
        const double scale=150.*std::hypot(a.UV0.X-b.UV0.X,a.UV0.Y-b.UV0.Y);
        assert(std::abs(scale-std::sqrt(d.SizeSquared()))<.0001);
    }
    VerticesChecked+=verts.Num();FacesChecked+=site.Cost();
}
static void stress()
{
    // Economical layout fixtures covering every class and a deliberately
    // saturated block. These exercise the art budget, not campaign logic.
    for(int style=0;style<4;++style)
    for(int sample=0;sample<138;++sample)
    {
        std::vector<FSite> v;
        v.push_back({EPad::Brake,-650,673,0,0,1});
        v.push_back({EPad::Brake,-650,-673,0,0,1});
        v.push_back({EPad(int(EPad::Orbital)+style),650,673,0,0,1});
        for(int j=0;j<sample%71+12;++j)
        {
            int slot=(j*13+sample)%81;
            if(slot==40||slot==41)continue;
            v.push_back({EPad((j*7+sample)%12),(slot%9-4)*2000.,(slot/9-4)*2000.,0,1,0});
        }
        std::sort(v.begin(),v.end());
        const int goal=Plan(v.data(),int(v.size()));
        auto replay=v;
        assert(Plan(replay.data(),int(replay.size()))==goal);
        int tri=0,groups=0,nv=0,front=0;
        int n[Cells]={};
        for(size_t j=0;j<v.size();++j)
        {
            const auto& q=v[j];
            assert(q.Selected==replay[j].Selected);
            if(q.X==650)assert(!q.Selected);
            if(!q.Selected)continue;
            if(q.X== -650)++front;
            assert(q.Clear()&&q.Cell()>=0&&q.Cell()<Cells);
            n[q.Cell()]+=q.Cost();tri+=q.Cost();
            FCluster b;
            const FSwatches sw(style,{.5f,.6f,.7f},{.8f,.3f,.5f},{.2f,.4f,.7f});
            for(int k=0;k<q.Halves();++k)b.Stamp(Stock[q.Part()],q,k,sw);
            nv+=b.Section.ProcVertexBuffer.Num();
        }
        for(int k:n)groups+=(k!=0);
        assert(tri==goal&&tri<=TriangleLimit&&groups>=1&&groups<=Cells&&front==2);
        MaxVertices=std::max(MaxVertices,nv);MaxFaces=std::max(MaxFaces,tri);MaxGroups=std::max(MaxGroups,groups);
    }
}
int main()
{
    assets();
    for(int k=0;k<int(EPad::Count);++k)
        for(double degrees:{0.,90.,180.,270.,11.7,-26.,341.2})
            for(int style=0;style<4;++style)
            {
                const double r=degrees*3.141592653589793/180.;
                checkStamp({EPad(k),8000.,-4000.,0,std::cos(r),std::sin(r)},style);
            }
    stress();
    std::printf("PASS 336 stamp assemblies / %lld indexed faces / %lld vertices; 552 synthetic budgets, max %d tris / %d verts / %d sections\n",
            (long long)FacesChecked,(long long)VerticesChecked,MaxFaces,MaxVertices,MaxGroups);
}
