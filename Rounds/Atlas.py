"""Bake one standalone Atlas.html using the installed 450-district verifier.
python -B Rounds/Atlas.py [optional-directory-for-native-coordinate-dump]
Uses MSVC or c++20. No engine, game profile or network required.
"""
import json, sys
from pathlib import Path
from collections import defaultdict, Counter
from math import hypot, isfinite

here=Path(__file__).resolve().parent
output=here.parent/'Previews'/'Atlas.html'
dump=Path(sys.argv[1]) if len(sys.argv)>1 else None
hook=r"""
  if(visits[yard.District]==1){
    std::ofstream out(std::string("plan")+std::to_string(yard.District)+".txt");
    out.precision(12);
    out<<s<<' '<<yard.District<<"\n";
    if(yard.District<BreakshoreLandmarks::Coverage){
       const auto site=BreakshoreLandmarks::Design(yard.District,0,false);
       out<<"north "<<site.Kind<<' '<<BreakshoreLandmarks::NorthX<<' '<<site.Offset<<' '
          <<site.Rise<<' '<<site.Half<<' '<<site.Ribs<<"\n";
    }
    auto dot=[&](char type,FVector p){out<<type<<' '<<p.X<<' '<<p.Y<<"\n";};
    auto lane=[&](char type,FVector a,FVector b,double width){
      out<<type<<' '<<a.X<<' '<<a.Y<<' '<<b.X<<' '<<b.Y<<' '<<width<<"\n";};
    for(auto& r:yard.Rects)
      out<<"R "<<int(r.Kind)<<' '<<r.Center.X<<' '<<r.Center.Y<<' '<<r.Half.X<<' '<<r.Half.Y<<"\n";
    for(auto& [style,set]:yard.Batches)
      if(style==(Bark|Round|Solid))for(auto& t:set)dot('G',t.P);
    for(auto& p:yard.Sites)dot('S',p);
    for(auto& p:placed)dot('C',p);
    for(auto& p:detours)dot('Q',p);
    for(auto& p:yard.Crosswinds.Pad)dot('n',p);
    out<<"s "<<int(Breakshore::Wind(yard.District))<<"\n";
    if(const int water=Breakshore::Coast(yard.District)){
      out<<"q "<<water<<"\n";
      for(const auto& arm:yard.Crosswinds.Channels)
        lane('o',arm.At(-Breakshore::Reach,0.),arm.At(Breakshore::Reach,0.),2.*Breakshore::Bank(water,1000.,0));
    }
    if(yard.Weatherworks.Active()){
      const auto& plan=yard.Weatherworks;
      for(auto p:plan.Lake)dot('h',p);
      for(auto p:plan.Plinth)dot('m',p);
      for(auto& slope:yard.Spans)lane('l',slope.At(-1760.,0.,0.),slope.At(1760.,0.,0.),1040.);
      out<<"u "<<int(plan.Flow())<<"\n";
    }
    if(yard.Isles.Active()){
      out<<"t "<<yard.Isles.Kind()<<"\n";
      for(auto& p:yard.Isles.Wells)dot('e',p);
      for(auto& obj:yard.Isles.Peaks)dot('p',obj.At);
      for(auto& ford:yard.Isles.Streams){
        const auto edge=FRotator(0,ford.Facing,0).Vector()*999.5;
        lane('w',ford.At-edge,ford.At+edge,914.);
      }
      for(auto& slope:yard.Spans)lane('y',slope.At(-1760.,0.,0.),slope.At(1760.,0.,0.),1040.);
    }
    if(yard.Belfries.Active()||yard.Junction.Active()){
      const auto& bell=yard.Belfries.Bells;
      if(yard.Belfries.Active())for(auto p:bell)dot('j',p);
      auto trace=[&](char kind,FVector a,FVector b){
        nav.Update(a);
        FBreadcrumbPath trail;
        check(trail.Build(nav,a,b,false),"bell route");
        for(int i=0;i<trail.Legs.Num();++i){
          auto point=trail.Legs[i];
          if(i)check(FBreadcrumbPath::Straight(nav,trail.Legs[i-1],point),"blocked bell leg");
          dot(kind,point);
        }
      };
      if(yard.Junction.Active()){
        const auto& pads=yard.Junction.Pads;
        for(const auto& pad:pads)dot('r',pad);
        dot('f',{Crossrail::West,-Crossrail::Side,0});dot('f',{Crossrail::East,Crossrail::Side,0});
        trace('a',{},pads[0]);trace('b',pads[0],{5000,0,0});
        trace('c',{},pads[1]);trace('d',pads[1],{5000,0,0});
      }else{
        trace('a',{},bell[0]);trace('b',bell[0],bell[1]);trace('c',bell[0],bell[2]);trace('d',bell[1],bell[2]);
      }
    }
    if(!yard.Cistern.Present())for(auto& slope:yard.Spans)dot('D',slope.At(0,0,Highline::Rise));
    if(yard.Service.Present()){
      auto& service=yard.Service;
      for(int i=0;i<180;i++)dot('V',service.Point(service.Length()*i/180.));
      for(int i=0;i<2;i++)dot('T',service.Station(i));
      out<<"E "<<service.Period()<<"\n";
    }
    if(yard.Basin.Present()){
      for(auto& r:yard.Basin.Runs)lane('L',r.At(-r.Half,0),r.At(r.Half,0),0);
      dot('H',yard.Basin.Stand);
      for(auto& p:yard.Basin.Doors)dot('O',p.At);
    }
    if(yard.Reach.Present()){
      for(auto& r:yard.Reach.Lanes){
        lane('W',r.At(0,0),r.At(3040,0),0);
        dot('P',r.At(0,0));
      }
      for(auto& p:yard.Reach.Near)dot('H',p.At);
      for(auto& p:yard.Reach.Far)dot('H',p.At);
      for(auto& p:yard.Reach.Doors)dot('O',p.At);
    }
    if(yard.Polar.Id>=0){
      for(auto& r:yard.Polar.Lanes)lane('I',r.At(0,0),r.At(Whitecap::Length,0),2*Whitecap::Half);
      for(auto& p:yard.Polar.Consoles)
        dot('B',p.At+FRotator(0,p.Yaw,0).RotateVector({49.,0.,110.}));
      for(auto& p:yard.Polar.Doors)dot('O',p.At);
    }
    if(yard.Cistern.Present()){
      auto& area=yard.Cistern;
      for(auto& r:area.Ramps)lane('U',r.Low,r.High,2*r.HalfWidth);
      for(auto& r:area.Pads)out<<"X "<<r.Center.X<<' '<<r.Center.Y<<' '<<r.Half.X<<' '<<r.Half.Y<<"\n";
      for(int i=0;i<3;i++){auto p=area.Sites[i];out<<"Z "<<p.X<<' '<<p.Y<<' '<<p.Z<<' '<<(area.Aerie()?0.:area.Yaw[i])<<"\n";}
      dot('Y',area.Hero);
      if(area.Aerie())lane('N',area.Air.Launch,area.Air.Land,576);
    }
    if(yard.SkyPlan.Present()){
      for(int i=0;i<4;++i)dot(i<2?'J':'K',yard.SkyPlan.Pad(i));
      for(auto& p:yard.SkyPlan.Doors)dot('O',p.At);
    }
    if(yard.RailPlan.Present()){
      auto& track=yard.RailPlan.Track;
      lane('A',track.At(-Railhead::HalfTrack,0),track.At(Railhead::HalfTrack,0),2*Railhead::HalfStrip);
      for(int i=0;i<2;++i)dot('F',yard.RailPlan.Pad(i));
      for(auto& p:yard.RailPlan.Doors)dot('O',p.At);
      for(auto& p:yard.RailPlan.Markers)dot('M',p.At);
    }
  }
"""

def survey():
    verifier=here/'VerifyFrontiers.py'
    code=verifier.read_text('utf-8-sig')
    anchor='    (target / "check.cpp").write_text(adapter'
    if code.count(anchor)!=1 or code.count('  int stairs=0;')!=1:
        raise RuntimeError('Check Atlas export hook against VerifyFrontiers.py')
    code=code.replace(anchor, '    main=main.replace("  int stairs=0;",hook+"  int stairs=0;")\n    (target / "check.cpp").write_text("#include <fstream>\\n"+landmark_include(root)+adapter')
    code+='\n    files=[(target/("plan"+str(n)+".txt")).read_text() for n in range(len(names))]\n'
    saved=sys.argv
    def landmark_include(root):
        return '#include "'+(root/'BreakshoreLandmarkRules.h').as_posix()+'"\n'
    ctx={'__file__':str(verifier),'__name__':'__main__','hook':hook,'landmark_include':landmark_include}
    try:
        sys.argv=[str(verifier),'1296','757','wildatlas']
        exec(compile(code,str(verifier),'exec'),ctx)
    finally:
        sys.argv=saved
    return ctx['names'],ctx['files']

COAST=('Lava Fields','Floodwater','Palm Island','Ochre Desert','Halo Stadium','Cloud Hills')

def zone(n):
    if n<44:
        return next(t for lim,t in [(24,'Foundations'),(32,'Breakline'),(36,'Highline'),(40,'Drift'),(44,'Relayfall')] if n<lim)
    if n<52:return ['Abyssal Reach','Salt Expanse','Bloom Caverns','Caldera Rim'][(n-44)//2]
    if n<64:return ['Canopy Aqueduct','Mountain Driver','Summit Monastery'][(n-52)//4]
    if n<80:return ['Floe Harbor','Aurora Array','Thermal Rift','Kite Stations'][(n-64)//4]
    if n>=350:return ['Sailmaker Strand','Sulphur Barrens','Kelp Ice','Thunder Opera','Pelican Reaches','Vermilion Glaze','Night Parliament','Shiver Orchards','Spindle Delta','Radio Heights'][(n-350)%10]
    if n>=192:return ['Azure Baths','Rift Kilns','Monsoon Steps','Sunveil Dunes','Blueglass Dam','Skyhook League','Helios Abbey','Midnight Shoal','Rain Bazaar','Lodestone Range'][(n-192)%10]
    if n>=180:return ['Switchback Depot','Glassfen','Signal Cliffs'][(n-180)//4]
    if n>=162:return ['Solar Cloisters','Tidal Machines','Night Orchard'][(n-162)//6]
    if n>=150:return ['Mother-of-Pearl Gardens','Red Kite Reach','Verdigris Works'][(n-150)//4]
    if n>=138:return ['Glass Palms','Copper Bloom','Ceramic Kilns','Citrus Gantries'][(n-138)//3]
    if n>=128:return ['Tidal Reservoir','Water Clock'][(n-128)//5]
    if n>=104:return ['Vermilion Fair','Limestone Baths','Cloud Orchard','Ink Observatory'][(n-104)//6]
    return ['Verdant Terraces','Wreck Salt','Scriptorium Deep','Eventide Array'][(n-80)//6]

def convert(i,name,raw):
    first,*rows=raw.splitlines()
    wave,idx=map(int,first.split())
    assert idx==i
    groups=defaultdict(list)
    for row in rows:
        k,*s=row.split()
        vals=list(map(float,s))
        assert all(map(isfinite,vals))
        groups[k].append([int(x) if x.is_integer() else round(x,2) for x in vals])
    for k,size in [('n',4),('s',1),('C',8),('e',3*int(i<24)),('t',int(i<24)),('Z',3*int(128<=i<162)),('Y',int(128<=i<162)),('j',3*int(162<=i<180)),('r',2*int(180<=i<192)),('f',2*int(180<=i<192)),('h',4*int(192<=i<350)),('m',4*int(192<=i<350)),('u',int(192<=i<350)),('l',2*int(192<=i<350)),('S',5),('Q',3),('A',int(80<=i<104)),('F',2*int(80<=i<104)),('J',2*int(104<=i<128)),('K',2*int(104<=i<128)),
                   ('B',2*int(64<=i<80)),('I',2*int(64<=i<80)),('V',180*int(40<=i<44))]:
        assert len(groups.get(k,[]))==size,(i,k,len(groups[k]))
    assert 0<=groups['s'][0][0]<=3
    assert bool(groups.get('north'))==(i<350)
    if i>=350:assert len(groups['D'])==3
    if i>=350 and i%10 in (0,4,8):
        assert groups['q']==[[i%10//4+1]]
        assert len(groups['o'])>=5 and all(abs(hypot(x-u,y-v)-2000)<.02 for x,y,u,v,_ in groups['o'])
    else:assert 'q' not in groups and 'o' not in groups
    if 180<=i<192:
        one,two=groups['r']
        for key,start,finish in [('a',[0,0],one),('b',one,[5000,0]),('c',[0,0],two),('d',two,[5000,0])]:
            assert groups[key][0]==start and groups[key][-1]==finish
    if 162<=i<180:
        one,two,three=groups['j']
        for key,start,finish in [('a',[0,0],one),('b',one,two),('c',one,three),('d',two,three)]:
            assert groups[key][0]==start and groups[key][-1]==finish
    if 128<=i<162:
        assert len(groups['U'])>=2 and len(groups['X'])>=2
        assert [s[2] for s in groups['Z']]==([512]*3 if i>=150 else [0,0,512])
        assert all(hypot(x-u,y-v)==2048 and width==896 for x,y,u,v,width in groups['U'])
        assert all((a,b)==(512,512) or (i>=150 and sorted((a,b))==[112,512]) for x,y,a,b in groups['X'])
        if i>=150:
            assert len(groups['N'])==1
            x,y,u,v,gap=groups['N'][0]
            assert gap==576 and hypot(x-u,y-v)==976
    assert all(r[0] in range(4) for r in groups['R'])
    if i<24:
        assert len(groups['p'])>=2 and len(groups['y'])>=2
        assert 0<=groups['t'][0][0]<6
    route='WELLS' if i<24 else 'PAIR' if i>=350 else 'FLOW' if i>=192 else 'PADS' if i>=180 else 'BELLS' if i>=162 else 'WIND' if i>=150 else 'E' if i>=138 else next((k for k in 'UJAIVWLD' if groups.get(k)),'N')
    return dict(id=i,name=name,sector=wave,zone=COAST[groups['t'][0][0]] if i<24 else zone(i),route=route,g=groups)

def data():
    names,files=survey()
    if dump:
        dump.mkdir(exist_ok=True,parents=True)
        for n,f in enumerate(files):(dump/f'plan{n}.txt').write_bytes(f.encode())
    plans=[convert(i,label,raw) for i,(label,raw) in enumerate(zip(names,files))]
    assert len(plans)==450 and sorted(p['sector'] for p in plans)==list(range(1,451))
    assert {p['g']['north'][0][0] for p in plans[:350]}==set(range(12))
    assert len({tuple(p['g']['north'][0][2:]) for p in plans[:350]})==350
    print('Route groups:',Counter(p['route'] for p in plans))
    print('Grove trunks:',sum(len(p['g'].get('G',[])) for p in plans))
    return json.dumps(plans,separators=(',',':')).replace('<','\\u003c')

if __name__=='__main__':
    template=r'''<!doctype html><html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:">
<title>Fluxfall · District Atlas</title><style>
*{box-sizing:border-box}html{color-scheme:dark;--a:#67f5d4;--mut:#a6bbc9;--line:#284356;--panel:#101f2d;color:#edf6f6;background:#08121c;font:15px/1.4 'Segoe UI',system-ui,sans-serif}body{margin:auto;padding:0 2vw 12px;max-width:1870px}
button,select,input{font:inherit;color:inherit;background:#13293a;border:1px solid #375365;border-radius:6px;min-height:37px;padding:6px 11px;min-width:0}button,select,input[type=range]{cursor:pointer}button:hover,select:hover{border-color:#88cbcf;background:#203a48}button:disabled{opacity:.4;cursor:default}:focus-visible{outline:3px solid #ffcb74;outline-offset:-3px}button[aria-pressed=true],.prime{background:var(--a);color:#09222a;border-color:transparent;font-weight:650}
header,.row,.tools,.filters,.sub,.legend,.actions,footer,.key,.clock{display:flex;align-items:center;gap:8px}header,.sub,footer{justify-content:space-between}header{height:69px}h1,h2,h3,p{margin:0}h1{font-size:23px;letter-spacing:-.55px}h2{font-size:clamp(21px,1.8vw,30px);line-height:1.12;letter-spacing:-.5px}.mark{width:31px;height:34px;color:var(--a);margin-right:4px}small,.eyebrow,.num,.sub{font:650 12px/1.35 Consolas,monospace;letter-spacing:1.25px;text-transform:uppercase;color:var(--mut)}.eyebrow{color:var(--a)}.tag{border-left:1px solid var(--line);padding-left:14px;margin-left:6px}main{display:grid;grid-template-columns:clamp(247px,20vw,315px) minmax(0,1fr);gap:14px}
aside,.card{background:var(--panel);border:1px solid var(--line);border-radius:11px;min-width:0}aside{display:flex;flex-direction:column;overflow:hidden;height:clamp(530px,calc(100dvh - 139px),1060px)}
.filters{display:grid;grid-template-columns:1fr 1fr;padding:12px;gap:7px}.filters>*{width:100%;font-size:14px;padding:7px}.filters input,.filters #zone{grid-column:1/-1}input::placeholder{color:#adc0ce}.sub{border-block:1px solid var(--line);padding:5px 14px;background:#0d1c28}.sub button{color:var(--a);background:none;padding:3px 0;border:none;min-height:24px}#index{overflow:auto;scrollbar-color:#507083 #0f2030;flex:1}.entry{display:grid;grid-template-columns:37px auto;border:none;background:none;border-radius:0;padding:11px 8px;text-align:left;width:100%;border-bottom:1px solid #1d3546;align-items:center}.entry small{display:block;margin-top:3px;text-transform:none;font:13px 'Segoe UI',sans-serif;letter-spacing:0}.entry[aria-current=true]{background:#174146;box-shadow:inset 4px 0 var(--a);color:#fff}.entry[aria-current=true] .num,.entry[aria-current=true] small{color:var(--a)}.entry:hover{background:#223c4a}.num{text-align:center}.entry b{font-weight:600}#work{min-width:0}.tools{justify-content:space-between;margin-bottom:10px;flex-wrap:wrap}.tools button{min-width:37px}.tools .row{gap:5px}#zoom{width:79px;font-variant-numeric:tabular-nums}#cards{display:grid;grid-template-columns:minmax(0,1fr);gap:12px}#cards.double{grid-template-columns:repeat(2,minmax(0,1fr))}.card{display:grid;grid-template-columns:minmax(0,1fr) clamp(265px,21vw,354px);overflow:hidden}
.plot{position:relative;background:radial-gradient(ellipse at 50% 40%,#112739,#08131f);min-width:0;overflow:hidden;display:grid;place-items:center}.chart{width:100%;height:clamp(426px,calc(100dvh - 253px),886px);display:block;touch-action:none;cursor:grab;user-select:none}.chart:active{cursor:grabbing}.heading{position:absolute;right:9px;top:8px;color:#b1cbdc;font:12px Consolas,monospace;pointer-events:none}.detail{border-left:1px solid var(--line);padding:clamp(12px,1.3vw,24px);display:flex;flex-direction:column;gap:13px}.detail .eyebrow{font-size:12px;letter-spacing:1px}.detail h2{margin:4px 0}.region,.note,footer{color:var(--mut);font-size:14px}.metrics{display:grid;grid-template-columns:1fr 1fr;border-block:1px solid var(--line);padding:10px 0;gap:9px}.metrics b{display:block;font-size:20px;font-weight:550;line-height:1.2}.metrics small{font:13px 'Segoe UI',sans-serif;text-transform:none;letter-spacing:0}.flag{font-size:14px;font-weight:650;color:#ffc16b}.tip{font-size:15px;line-height:1.45}.tip b{color:var(--a)}.tip p{margin-top:5px}.legend{padding:8px 0;flex-wrap:wrap;gap:6px}.legend button,.key{font-size:14px;display:inline-flex;align-items:center;gap:6px}.legend button{background:#122333;color:#acc0ce;padding:6px 9px}.legend button[aria-pressed=true]{color:#edf6f6;font-weight:500;border:1px solid #486779}.legend button[aria-pressed=false]{text-decoration:line-through}.legend button[aria-pressed=false] i{color:#95a3af!important}i{font:700 18px/1 'Segoe UI Symbol',sans-serif}.key{flex-wrap:wrap;gap:4px 9px;color:#c4d8df}.item{white-space:nowrap}.key i{vertical-align:middle;margin-right:4px}
footer{padding-top:10px;border-top:1px solid var(--line);gap:16px;font-size:13px;flex-wrap:wrap}kbd{background:#19364a;border-radius:4px;padding:2px 5px;color:white;font:13px Consolas,monospace}.clock{background:#0a1721;border-radius:7px;display:grid;grid-template-columns:1fr auto;gap:4px;padding:10px;font-size:14px}.clock input{grid-column:1/-1;width:100%;accent-color:var(--a);margin:0;padding:0;min-height:25px}.clock output{font:14px Consolas,monospace}.clock button{min-height:29px;font-size:13px;padding:4px 8px}.phase{font-weight:600;color:#fcdb95}.empty{padding:28px}.empty p{margin:12px 0}.double .card{display:block}.double .detail{display:grid;grid-template-columns:1fr;gap:9px;border-left:0;border-top:1px solid var(--line);padding:12px 16px}.double .chart{height:clamp(300px,min(48dvh,33vw),660px)}.double .detail h2{font-size:21px}.double .metrics{display:flex;justify-content:space-between;padding:5px 0}.double .metrics b{display:inline;font-size:16px;margin-right:5px}.double .note{display:none}.double .clock{display:flex;flex-wrap:wrap}.double .clock input{flex:1;min-width:83px}.double .clock .phase{width:100%}.double .detail>div:first-child{grid-row:1}.double .card{display:flex;flex-direction:column}.double .plot{order:2}.double .detail{display:contents}.double .detail>*{margin:5px 13px}.double .detail>div:first-child{order:1;margin:12px 13px}.double .detail>div:not(:first-child){order:3}.double .detail>div:last-child{margin-bottom:14px}.double .region{font-size:13px}
[hidden]{display:none!important}dialog{color:inherit;background:#132637;border:1px solid #548497;width:min(590px,92%);border-radius:12px;padding:22px}dialog::backdrop{background:#030912dc}dialog p{margin:12px 0;color:#d0dee5}dialog h3{margin-top:17px;color:var(--a);font-size:16px}.empty button,#clear{font:inherit}.sr{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
@media(max-height:780px) and (min-width:901px){header{height:56px}.detail{gap:9px;padding:12px}.tip{font-size:14px}.chart{height:clamp(425px,calc(100dvh - 202px),570px)}aside{height:calc(100dvh - 108px)}.tools{margin-bottom:7px}.legend{padding:6px 0}.metrics{padding:6px 0}}
@media(max-width:1100px){.tag{display:none}main{grid-template-columns:230px minmax(0,1fr);gap:9px}.card{grid-template-columns:minmax(0,1fr) 241px}.detail{padding:11px;gap:10px}.tools button{padding:6px 8px}.tip{font-size:14px}.heading{display:none}.filters{padding:8px}.entry{grid-template-columns:34px auto;font-size:14px}.entry small{font-size:12px}.filters select{font-size:13px}}
@media(max-width:900px){main{display:flex;flex-direction:column}aside{height:auto}.filters{display:flex;padding:8px}#index{display:flex;min-height:65px;max-height:90px}.entry{min-width:210px;border-right:1px solid var(--line)}.entry[aria-current=true]{box-shadow:inset 0 3px var(--a)}.chart{height:min(65vw,550px)}.sub{padding-block:0}.tools{gap:5px}.region{font-size:13px}}
@media(max-width:700px){.card{display:block}.detail{border-left:none;border-top:1px solid var(--line);padding:14px}.chart,.double .chart{height:min(95vw,520px)}#cards.double{grid-template-columns:1fr}.filters{display:grid}.filters #zone,.filters input{grid-column:auto}.filters input{font-size:14px}header{height:55px}h1{font-size:19px}.mark{display:none}.actions button{padding:5px 8px;font-size:13px}.tools,.tools .row{gap:4px}.tools button{min-height:36px;padding:5px 8px;font-size:14px}.legend{gap:4px}.legend button{padding:6px}.row{flex-wrap:wrap}#zoom{width:60px}.tools .row:last-child{flex:1;justify-content:flex-end}#hint{display:none}.filters>*{padding:6px}footer{gap:8px}.eyebrow{font-size:11px}.actions{gap:5px}.num{font-size:11px}#pin{font-size:13px}}
@media(max-width:430px){header .eyebrow{display:none}.tools{justify-content:center}#prev,#next{min-width:34px}.tools .row:last-child{justify-content:flex-start}.tools #zoom{width:56px}h1{font-size:17px}.actions button{font-size:12px}.tools button{font-size:13px;min-width:32px}.actions{gap:3px}.legend button{font-size:13px}}
.entry.pinned .num{color:#ffc067}.entry.pinned .num:before{content:'◆';display:block;font-size:10px}.clock .note{display:block}.sub span{white-space:nowrap}#clear{letter-spacing:0}.clock .phase{font-size:13px;line-height:1.25}.clock button{min-width:65px}
@media(min-width:901px) and (max-height:780px){.detail{gap:8px}.clock{padding:8px}.legend button{min-height:33px}.detail .note{font-size:13px}.double .detail .clock{order:2!important}.double .detail .tip{order:4!important}}
.clock .reverse{padding:4px 6px}.clock .reverse[aria-pressed=true]::before{content:"✓ "}.double .clock{gap:5px}.clock .reverse[aria-pressed=true]{font-weight:550}.fine{visibility:hidden}.fine.on{visibility:visible}.decks{display:grid;grid-template-columns:auto auto auto;padding:4px;width:100%;gap:3px;align-items:center;margin-top:10px;font-size:14px;border-color:#448d8a;background:#0c1c28}.decks span{border-radius:3px;padding:4px 0}.decks[aria-pressed=false] span:first-child,.decks[aria-pressed=true] span:nth-child(2){background:#66fbee;color:#091e2c;font-weight:bold}.decks small{font-size:12px;letter-spacing:0}.tip em{color:#66fbee;font-weight:bold;font-style:normal}.tip strong{color:#c9b3ff}.tip p:nth-child(3) strong{color:#ffcb6b}
[data-top=false] [data-z="512"],[data-top=true] [data-z="0"],[data-top=true] [data-group="S"],[data-top=true] [data-group="C"],[data-top=true] [data-group="Q"],[data-top=true] [data-group="G"],[data-top=true] .metrics,[data-top=true] .start{display:none}
[data-top=false] [data-k=X]{fill-opacity:.1}[data-top=false] .rim{stroke-dasharray:126 116;stroke-opacity:.85}[data-top=true] [data-kind]{opacity:.1}[data-top=true] [data-k=Y]{opacity:.35}
[data-k=U]{stroke:#ffbc46;opacity:.82}[data-k=U]+path{stroke:#503715;stroke-width:69}[data-k=U]+path+path{fill:#2a1705;stroke:#ffe188;stroke-width:32}
button.decks[aria-pressed]{background:#0c1c28;color:#dfeaf2;border-color:#448d8a;font-weight:500}button.decks[aria-pressed]:hover{border-color:#66fbee}
.northjump{display:flex;align-items:center;text-align:left;gap:9px;padding:7px 9px;min-width:0;width:100%;border:1px solid #5a523e;background:#24292d;color:#ffe4ad}
.double .detail .northjump{order:2;width:auto}
.northjump:hover,.northjump[aria-pressed=true]{background:#403627;border-color:#ffc470;color:#fff0d1}
.northjump svg{width:36px;height:36px;color:#ffc470;flex:none}
.northjump strong,.northjump small{display:block;white-space:normal;line-height:1.35;letter-spacing:0;text-transform:none}
.northjump strong{font-size:15px}.northjump small{color:#efd3a1;font-size:12px}
.plot.located .heading{top:auto;bottom:6px;right:6px;color:#bad2e3;padding:3px 6px;border-radius:4px;background:#0c1a29d9}
</style></head>
<body><header><div class="row"><svg class="mark" viewBox="0 0 32 34" aria-hidden="true"><path fill="currentColor" d="M16 0 31 32 16 23 1 32Z"/><path fill="#102534" d="M16 9 21 23 16 20 11 23Z"/></svg><div><span class="eyebrow">Fluxfall &nbsp;/&nbsp; Far Shore</span><h1>District Atlas</h1></div><div class="tag"><small>Field survey &nbsp; 757</small><div class="note">450 districts · Offline</div></div></div>
<div class="actions"><button id="help">Controls</button><button class="prime" id="pin">Compare +</button></div></header>
<main><aside aria-label="District index"><div class="filters"><input id="q" type="search" placeholder="District or sector" aria-label="Search district, region or sector"><select id="zone" aria-label="Region"><option value="">All regions</option></select><select id="route" aria-label="Feature"><option value="">All routes</option></select><select id="order" aria-label="Sort"><option value="wave">Sector no.</option><option value="key">A to Z</option><option value="near">Cache dist.</option><option value="scan">Scan dist.</option></select></div>
<div class="sub"><span id="results" aria-live="polite"></span><button id="clear">Clear filters</button></div><nav id="index" aria-label="Choose district"></nav></aside>
<section id="work" aria-label="Survey desk"><div class="tools" id="toolbar"><div class="row"><button id="prev" aria-label="Previous district">←</button><button id="next" aria-label="Next district">→</button><span class="note" id="hint">Browse</span></div>
<div class="row"><button id="less" aria-label="Zoom out">−</button><button id="zoom" title="Reset zoom and center">1×</button><button id="more" aria-label="Zoom in">+</button><button id="home">Reset view</button></div></div>
<div id="empty" class="empty card" hidden><div><h2>No matching district</h2><p>Try a shorter name or clear the route and region filters.</p><button id="restart">Show all 450</button></div></div>
<div id="cards"></div>
<div class="legend" id="layers" aria-label="Map layers"></div>
<div id="announce" role="status" class="sr"></div></section></main>
<footer><span id="keys"><kbd>← →</kbd> Browse &nbsp; <kbd>C</kbd> Compare &nbsp; <kbd>+/−</kbd> Zoom &nbsp; Drag to pan</span><span>Seed 757 · Sample sectors and straight-line distances. Other campaigns vary.</span></footer>
<dialog id="guide"><div class="row" style="justify-content:space-between"><h2>Field controls</h2><button id="close">Close</button></div>
<h3>Find a district</h3><p>Search by district, region or sector number. <kbd>/</kbd> focuses search. Arrow keys browse. <kbd>C</kbd> pins the current plan beside another, even across filters. Select the pinned row to swap sides. Press C again to close comparison. Both maps share a scale and center.</p>
<h3>Explore</h3><p>Drag or use <kbd>W A S D</kbd> to pan after zooming. Use the wheel or <kbd>+ −</kbd> to zoom, <kbd>0</kbd> to center, <kbd>1–6</kbd> for layers. Scrub a time slider or use <kbd>[ ]</kbd> on the active map. <kbd>Esc</kbd> backs out.</p>
<h3>Standard gamepad</h3><p>Press a button to connect. Use the right stick to scroll this guide. D-pad left/right browses, up/down changes route filter. A compares, B backs out. Triggers zoom, right stick pans, R3 centers. X cycles layer presets, Y resets filters, bumpers step the active timeline. L3 previews a reversed rail sweep. Menu opens this guide. Browser gamepad support varies.</p>
<h3>North wall</h3><p>The 350 earlier districts have a gold landmark beyond the north wall and a letter on each gate. Match the silhouette on the map to the object above the wall. Select the landmark in the side panel or press G or View to zoom in. Repeat to return. The two maps stay at the same scale in Compare.</p>
<h3>Field stations</h3><p>In Campaign, Expedition and Swarm, press D-pad right or M to find the A and B stations on a live district map. These sites depend on space around the current pickups and objectives. Stand within 3.5 m and aim at the emblem with LT or right mouse. Hold for one perk, or release after the chime and aim at the other emblem within 16 seconds to link both. Guard catches bolts, Spotter marks enemies and Stride refunds a dash.</p>
<h3>Wildcoast wells</h3><p>In the field, press right on the D-pad or M to locate three wells marked W. Numbered squares are survey sites. In this preview the wells have numbers so you can follow each pulse. Enter each blue ring in any order. A narrowing amber ring gives 2.4 seconds of warning. Dodge the red pulse or stay outside it. Each well has its own 14-second cycle. Scrub the preview to see all three together. The timer pauses while your in-game map is open.</p>
<h3>Rainfront currents</h3><p>Four pools pulse at different speeds. Follow the small rings or scrub the first 45 seconds to plan your opening. Step inside a bright ring while your feet are on the ground. You can claim one bonus per pool per pulse. The twin raised walks still provide cover between bursts.</p>
<h3>Foyer tactics</h3><p>Crossrail starts with two pads. Pick one per wave by stepping inside its ring. Use V or L3 to preview the other choice. The colored box marks where the effect works. The route continues into the four-door hall where the field ends.</p>
<h3>Waybell routes</h3><p>In the three Causeway regions, the numbered rings restore combat resources. Use the preview to follow a walkable path. The distance includes turns. Playback is accelerated. Swap order with V or L3 to reach the shield before the heal.</p>
<h3>Reading the survey</h3><p>White arrow marks the start, facing up (+X). Grid spacing is 20 m, with 5 m subdivisions above 2× zoom. Pale walls, slate cover and shaded interiors come from the tactical map. Icons are enlarged for clarity. Doors and trees show selected landmarks only. Distances ignore walls. Scan stops appear from campaign sector 3 until claimed. Stand near one for 0.65 s, then use Map → LB or Q to claim.</p>
<h3>Gyres</h3><p>In Expedition, climb to the gallery and jump through the three rings. The dashed gold gap is an optional sprint jump. Follow the rim to walk around it.</p><h3>Seed beds</h3><p>Aim and jump on an S to fire. Move out of the amber ring before it vents.</p><h3>Twin valves</h3><p>Press <kbd>N</kbd> or L3 here to change floors. Dashes outline the gallery overhead. Gold arrows point uphill. Caches and scan sites are downstairs. In combat open the map with D-pad right or M. R3 or N cycles floors. D-pad up or U pins the next valve. Approach its front, release aim and hold LT or right mouse while still. Both rewards share one choice each sector. Capped gains can convert to alloy or Sparks.</p>
<h3>Sky Circuit</h3><p>Squares mark ground launchers. Stars mark decks 3.6 m above ground. Power-land on each deck once in a sector, in either order. Walk the ramps whenever you like. Only powered landings earn credit. Check progress on the map. Find unlocked finishes in Armory → Skins.</p>
<p>The sample uses centered launches at normal gravity and both fast windows. The first 0.51 s of every 2.4 s cycle gives a quicker flight. Pads work at any time. Use Other side or <kbd>V</kbd> to see the opposite starting point. Search by finish name to find all six routes in its region.</p>
<h3>Rail safety</h3><p>The preview shows two standard 16 s runs. Warning at 4–8 s, sweep at 8–11 s. On first deployment only, the warning opens early at 1.25 s. Travel alternates. <kbd>V</kbd> or Reversed previews a successful sprint switch. This shows the maximum stun width, 13.5 m on each side. Walls block the pulse. Bosses and airborne targets resist it.</p>
<p>Sampled from a fresh seed 757 campaign. Placement and sector order can change. Time previews are relative to each cycle’s start. No network, profile access or stored choices.</p></dialog>
<script id="native" type="application/json">@@DATA@@</script>
<script>
'use strict';

const $=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)];
const data=JSON.parse($('#native').textContent), fmt=n=>String(n).padStart(2,'0');
const routes={FLOW:'Pulsing pools',U:'Twin valves',E:'Seed beds',WIND:'Gyres',BELLS:'Waybells',PADS:'Foyer tactics',J:'Sky Circuit',A:'Rail sweep',I:'Ice lanes',V:'Shield transit',W:'Wind streets',L:'Pressure lanes',D:'Overlooks',N:'Street level',WELLS:'Wildcoast wells',PAIR:'Wind relays'};
const trophies=[['Festival Kite','1.2 s off evade'],['Pearl Tide','6% shield up to 15%'],['Sun Pear','10 mana'],['Orbits in Ink','1.5 s off your longest spell timer']];
const prize=p=>trophies[Math.floor((p.id-104)/6)];
const flows=[
 ['Water','#55e9ef','Recover 18 mana. Lightning jumps from wet targets, frost can freeze them and fire releases steam.'],
 ['Ember','#ff9662','Take 1.55 seconds off your signature cooldown and draw lighter enemies into the flames.'],
 ['Frost','#99c4ff','Raise your shield to at least 15.5% of maximum health and chill enemies.'],
 ['Gale','#b6f889','Refresh dodge immediately. The pulse staggers lighter enemies, so dash out and counter.']
];
const coasts=['','Beach · Run across a breaking wave to recover dodge.','Open ocean · Pass a lit buoy pair for at least 12% shield.','Tidal channels · Follow the current arrows for 2.1 s of haste.'];
const winds=[
 ['Spray','refresh dodge and soak nearby enemies'],
 ['Heat','trim 2.85 s from the hero timer and mark nearby enemies'],
 ['Frost','raise shields to at least 17% and chill nearby enemies'],
 ['Charge','recover up to 23 mana and prime nearby enemies for lightning']
];
const family=i=>i>=350?'Breakshore':i<24?'Wildcoast':i>=192?'Rainfront':i>=180?'Crossrail':i>=162?'Causeway':i>=150?'Zephyr':i>=138?'Furnace':i>=128?'Cistern':i>=104?'Skyvault':i>=80?'Railhead':i>=64?'Whitecap':i>=52?'Longreach':i>=44?'Undertow':'';
const nearest=points=>Math.min(...points.map(([x,y])=>Math.hypot(x,y)/100));
for(const p of data){
 p.near=nearest(p.g.C);p.scan=p.sector<3?Infinity:nearest(p.g.Q);
 const shore=p.g.q?['','sandbar beach surf ocean','open ocean rig atoll buoys','water tidal channel currents'][p.g.q[0][0]]:'';
 p.words=[p.name,p.zone,shore,family(p.id),routes[p.route],...(prize(p)||[]),p.id<24?'mana shield pulse hazard bridges ramps '+['lava volcanic','water flood','island palms','desert dunes','stadium arena','hills pine'][p.g.t[0][0]]:p.id>=350?'haste pair high streets wind relays '+winds[p.g.s[0][0]].join(' '):p.id>=192?'pools flow towers channels overpass '+flows[p.g.u[0][0]].join(' '):p.id>=180?'crossrail switchback pads slow screen shield bolt foyer suppress gate':p.id>=162?'causeway bells waybells mana dodge shield health recharge':p.id>=150?'aerial gyres wind seals rings upper lower gallery ramp sprint jump flight':p.id>=138?'seed bed pellets harvest pressure upper lower canopy furnace glasshouse aim jump shield mana':p.g.U?'inlet gilded pearl tome spell starshard alloy gun weapon upper lower ramp sluice':''].join(' ').toLowerCase();
}
const key={
 o:['≈','Tidal route','#64e3f1'],
 n:['»','Relays','#ffde7b'],
 h:['1234','Pools','#80f5dd'],m:['◆','Towers','#ffa858'],l:['━','Walks','#d3bc68'],
 e:['123','Wells','#8de4ff'],p:['◆','Landmarks','#92c5c7'],w:['≈','Shallows','#58d9eb'],y:['━','Ridges','#d6ba83'],
 r:['12','Tactic pads','#ffcf88'],
 j:['123','Waybells','#ffd37d'],
 U:['↗','Up ramp','#ffc46a'],X:['▱','Gallery','#60f4dc'],Y:['◇','Landmark','#a9c3d6'],
 J:['★','Upper pad','#ffcf78'],K:['□','Launch pad','#63f7ec'],
 C:['●','Caches','#d79fff'],S:['◇','Objectives','#ffb653'],Q:['✚','Scans','#60f4dc'],
 D:['△','High decks','#f4ee89'],G:['♣','Grove trunks','#83d88d'],R:['⇄','Routes','#81c9ff'],
 F:['◎','Switch pad','#76ffc2'],M:['▪','Plinth','#bbd1e6'],O:['•','Entry','#ff9c9b'],H:['◉','Landmark','#ff9c9b'],
 T:['◎','Bolt shield','#80e6ff'],B:['◎','Heat lamp','#ffb169'],P:['□','Launch','#95ffce'],
 A:['━','Sweep strip','#ff9264'],I:['━','Ice','#7adcff'],V:['╌','Transit loop','#80e6ff'],L:['→','Pressure','#7af5c7'],W:['→','Wind','#7af5c7']
};
const sets=['C','S','Q','D','G','R'];
const glyph=k=>'<i aria-hidden="true" style="color:'+key[k][2]+'">'+key[k][0]+'</i>'+key[k][1];
let focus=data.find(p=>p.sector===1).id,pin=null,items=[],mag=1,cx=0,cy=0,preset=0;
let off=new Set(),clocks={},held=null,reversed={};
const stage=$('#cards'),guide=$('#guide');
const attr=(n,key,val)=>n.setAttribute(key,String(val));
const text=(q,v)=>$(q).textContent=v;
const add=(sel,k,v)=>$(sel).add(new Option(v,k));
for(const z of new Set(data.map(p=>p.zone)))add('#zone',z,z);
for(const [k,v] of Object.entries(routes))add('#route',k,v);
add('#route','G','Groves');
$('#layers').innerHTML=sets.map((k,i)=>'<button data-layer="'+k+'" title="'+(i+1)+' · Toggle '+key[k][1]+'" aria-pressed="true">'+glyph(k)+'</button>').join('');
function filter(reset=true){
 const q=$('#q').value.trim().toLowerCase(),z=$('#zone').value,k=$('#route').value,order=$('#order').value;
 const sector=/^(?:sector\s*|#)?(\d+)$/.exec(q);
 items=data.filter(p=>(!q||(sector?+sector[1]===p.sector:p.words.includes(q)))&&(!z||z===p.zone)&&(!k||(k==='G'?p.g.G:p.route===k)));
 items.sort((a,b)=>(order==='key'?a.name.localeCompare(b.name):order==='wave'?0:a[order]-b[order])||a.sector-b.sector);
 if(!items.some(p=>p.id===focus)||reset||(focus===pin&&items.length>1))focus=(items.find(p=>p.id!==pin)||items[0])?.id??null;
 text('#results',items.length+' / '+data.length);
 $('#index').innerHTML=items.map(p=>'<button class="entry" data-id="'+p.id+'"><span class="num">'+fmt(p.sector)+'</span><span><b>'+p.name+'</b><small>'+p.zone+'</small></span></button>').join('');
 render();
}
function browse(d){
 if(!items.length)return;
 const i=items.findIndex(p=>p.id===focus);
 for(let j=1;j<=items.length;j++){
   const n=items[(i+d*j+items.length)%items.length].id;
   if(n!==pin||items.length===1){focus=n;break}
 }
 render();
}
function clearFilters(){
 $('#q').value=$('#zone').value=$('#route').value='';$('#order').value='wave';filter(false)
}
function compare(){
 if(pin!==null){pin=null;render();return}
 if(focus===null)return;
 pin=focus;if(items.length<2)clearFilters();browse(1)
}
function layer(k){
 off.has(k)?off.delete(k):off.add(k);updateLayers()
}
function updateLayers(){
 all('[data-layer]').forEach(b=>attr(b,'aria-pressed',!off.has(b.dataset.layer)));
 all('[data-group]').forEach(g=>g.style.display=off.has(g.dataset.group)?'none':'');
}
// The northern structure stands outside the playable wall. Leave a narrow
// margin in both views during comparisons to keep their scales identical.
function radius(){return stage.querySelector('[data-landmark]')?11850:10500}
// Leave space for the N plate even in a square 320 px phone viewport.
function northCenter(p){return p.g.north[0][2]*.82}
function recenter(){mag=1;cx=cy=0;project()}
function onNorth(p){
 if(!p?.g.north)return false;
 return mag===2.4&&Math.abs(cx-northCenter(p))<.1&&Math.abs(cy+radius()*(1-1/mag))<.1
}
function seekNorth(id=focus){
 const p=data[id];if(!p?.g.north)return;
 if(onNorth(p)){recenter();return}
 mag=2.4;cx=northCenter(p);cy=-radius();project();
 const map=$('article[data-plan="'+id+'"] .plot');
 if(map)map.scrollIntoView({block:'nearest'});
 text('#announce',p.name+' · '+northNames[p.g.north[0][0]]+' · north wall')
}
function project(){
 const edge=radius(),s=edge/mag,lim=edge-s;
 cx=Math.min(lim,Math.max(-lim,cx));cy=Math.min(lim,Math.max(-lim,cy));
 all('.chart').forEach(el=>{el.querySelector('.fine').classList.toggle('on',mag>2);attr(el,'viewBox',[cx-s,cy-s,2*s,2*s].join(' '));
   el.style.setProperty('--scale',Math.max(.32,1/Math.pow(mag,.75)));
   const plot=el.closest('.plot'),site=el.querySelector('[data-landmark]');
   plot.classList.toggle('located',!!site);
   plot.querySelector('.heading').textContent=(site?'':'↑ NORTH  ·  ')+(mag>2?'5':'20')+' m GRID';
 });
 for(const b of all('.northjump'))attr(b,'aria-pressed',onNorth(data[+b.closest('article').dataset.plan]));
 text('#zoom',Number(mag.toFixed(2))+'×');$('#less').disabled=mag<=1;$('#more').disabled=mag>=5;
}
function zoom(by,sx=0,sy=0){
 const edge=radius(),before=edge/mag;
 mag=Math.min(5,Math.max(1,mag*by));if(mag<1.001)mag=1;
 cx+=sx*(before-edge/mag);cy+=sy*(before-edge/mag);project()
}
const decks=new Set();
function swapFloor(id=focus){
 const item=data[id];
 if(!item?.g.U)return;
 decks.has(id)?decks.delete(id):decks.add(id);
 const up=decks.has(id),c=$('article[data-plan="'+id+'"]'),b=c.querySelector('.decks');
 attr(c,'data-top',up);attr(b,'aria-pressed',up);
 const description=up?'Upper gallery, Pearl tome':'Lower floor, inlet and Gilded weapon';
 attr(c.querySelector('svg'),'aria-label',item.name+', '+description);
 text('#announce',item.name+' · '+description);
}
function plate(p){
 const cells=p.g.X;
 let borders='',base='';
 for(const [x,y,a,b] of cells){
  base+='M'+(y-b)+' '+(-x-a)+'h'+(b*2)+'v'+(a*2)+'h'+(-2*b)+'z';
  for(const [dx,dy] of [[1,0],[-1,0],[0,1],[0,-1]]){
   if(cells.some(([u,v,c,d])=>Math.abs(x+(a+c)*dx-u)<1&&Math.abs(y+(b+d)*dy-v)<1))continue;
   borders+='M'+point([x+a*(dx+dy),y+b*(dy-dx)])+'L'+point([x+a*(dx-dy),y+b*(dy+dx)]);
  }
 }
 return '<g data-group="D"><path data-k="X" fill="#1b5a62" d="'+base+'"/><path class="rim" fill="none" stroke="#69dacd" stroke-width="46" d="'+borders+'"/></g>';
}
function valves(p){
 const sky=p.id>=150,bed=p.id>=138,names=sky?['Gyre','Gyre','Gyre']:bed?['Entry bed','Undercroft bed','Upper bed']:['Inlet','Gilded','Pearl'],marks=sky?['1','2','3']:bed?['S','S','S']:['I','G','P'],inks=bed?['#66fbee','#66fbee','#66fbee']:['#66fbee','#ffcb6b','#c9b3ff'];
 let s='<g data-group="R">';
 if(sky){
  const [a,b,x,y]=p.g.N[0],d='M'+point([a,b])+'L'+point([x,y]);
  s+='<g data-z="512"><title>Optional sprint jump over 5.76 m</title><path d="'+d+'" stroke="#172731" stroke-width="160"/><path d="'+d+'" stroke="#ffc36a" stroke-width="93" stroke-dasharray="142 82"/></g>';
 }
 for(const [i,xy] of p.g.Z.entries()){
    const z=xy[2];
    s+='<g data-k="Z" data-z="'+z+'" transform="translate('+point(xy)+')"><title>'+names[i]+' · '+(z?'Gallery at +5.12 m':'Lower level')+'</title><g style="transform:scale(var(--scale))">';
    s+='<rect x="-364" y="-364" height="728" width="728" rx="110" fill="'+inks[i]+'" stroke="#071420" stroke-width="62"/>';
    s+='<text y="210" text-anchor="middle" fill="#10212e" font-family="Segoe UI, sans-serif" font-size="596" font-weight="bold">'+marks[i]+'</text></g></g>';
 }
 return s+'</g>';
}
const point=([a,b])=>b+','+(-a);
const sym={
 n:'<circle r="274" fill="#352617" stroke-width="50"/><path d="M-154 96 0-47 154 96 M-154-76 0-219 154-76" stroke-width="56" fill="none"/>',
 p:'<path d="M0-209 181-104 181 104 0 209 -181 104 -181-104Z" fill="#17313b"/><path d="M-78 0H78"/>',
 Y:'<path d="M0-254 254 0 0 254 -254 0Z" fill="#122b35"/>',
 J:'<path d="M0-300 81-96 301-96 126 50 185 270 0 142 -185 270 -126 50 -301-96 -81-96Z" stroke="#201614" stroke-width="44" fill="currentColor"/>',
 K:'<rect x="-151" y="-151" width="302" height="302" fill="#06262c"/>',
 C:'<circle r="180" fill="currentColor"/>',D:'<path d="M0-234 221 162H-221Z" fill="none"/>',
 Q:'<path d="M-245 0H245M0-245V245" stroke-width="133"/>',
 S:'<path d="M0-230 230 0 0 230 -230 0Z" fill="none"/>',
 G:'<circle r="125" fill="#418966"/><circle r="31" fill="currentColor"/>',
 O:'<circle r="99" fill="currentColor"/>',M:'<rect x="-117" y="-117" width="234" height="234"/>',
 P:'<rect x="-180" y="-180" width="360" height="360" fill="none"/>'
};
function marker(k,xy){
 const icon=sym[k]||'<circle r="219" fill="#122b35"/><circle r="65" fill="currentColor"/>';
 return '<g data-k="'+k+'" transform="translate('+point(xy)+')" color="'+key[k][2]+'"><title>'+key[k][1]+' · '+nearest([xy]).toFixed(1)+' m from start</title><g style="transform:scale(var(--scale))" stroke="currentColor" stroke-width="71" fill="currentColor" stroke-linejoin="round">'+icon+'</g></g>'
}
const northNames=['Sun observatory','Skiff gantry','Sluice tower','Rooftop garden','Train bridge','Triple chimney','Belfry','Wind chimes','Tracking dish','Winged arch','Moon dial','Glass spire'];
const northOutlines=[
 'M2 15H30M16 1V26M8 7L24 23M24 7L8 23M27 15A11 11 0 1 0 5 15A11 11 0 0 0 27 15M9 29H23',
 'M3 29V8L16 4L29 8V29M9 7V18M23 7V18M6 18H26L22 23H11ZM16 18V2H22',
 'M3 29V9L6 3L9 9V29M23 29V9L26 3L29 9V29M9 11H23M9 27H23M16 16V23M12 19.5H20M20 19.5A4 4 0 1 0 12 19.5A4 4 0 0 0 20 19.5',
 'M2 12L16 4L30 12M5 10V28H27V10M16 28V19M16 24Q9 24 9 16Q16 16 16 24M16 20Q16 12 24 12Q24 20 16 20',
 'M2 18H30M6 18V29M26 18V29M6 27L14 18M26 27L18 18M3 15V7H14L19 15ZM22 15V7H29V15ZM7 10H11',
 'M2 29H30M5 29V12H10V29M14 29V4H19V29M23 29V12H28V29M3 12H12M12 4H21M21 12H30M3 20H29',
 'M3 10L16 3L29 10ZM6 11V28M26 11V28M12 15Q16 9 20 15L22 22H10ZM15 25H17',
 'M4 27V13M10 24V8M16 29V3M22 24V8M28 27V13M3 13H6M8 8H12M14 3H18M20 8H24M26 13H29M3 29H29',
 'M4 6A12 12 0 0 0 28 6ZM16 6V2M16 18V25M8 29L16 24L24 29ZM8 10H24',
 'M3 28V14L16 6L29 14V28M8 28V19A8 8 0 0 1 24 19V28M4 28H11M21 28H28M4 5L12 9M28 5L20 9',
 'M22 4A12 12 0 1 0 26 22M10 17A8 8 0 1 0 26 17A8 8 0 1 0 10 17M18 17L23 8M18 17L12 22',
 'M16 2L24 11L16 21L8 11ZM16 2V21M8 11H24M4 10L7 28H25L28 10M9 24H23'
];
function profile(kind){
 return '<path stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" fill="none" d="'+northOutlines[kind]+'"/>'
}
function northBadge(p){
 if(!p.g.north)return '';
 const [kind,,y]=p.g.north[0],side=y<0?'west':'east';
 const label='Locate '+northNames[kind]+', '+Math.abs(y/100).toFixed(1)+' metres '+side+' of the north gate';
 return '<button class="northjump" aria-pressed="false" title="'+label+' · G or View" aria-label="'+label+'"><svg aria-hidden="true" viewBox="0 0 32 32">'+profile(kind)+'</svg><span><strong>'+northNames[kind]+'</strong><small>North wall · G / View</small></span></button>'
}
function crowns(p){
 if(!p.g.north)return '';
 const [kind,x,y]=p.g.north[0];
 const points=[[0,-11174],[11174,0],[0,11174],[-11174,0]];
 const gates=points.map(([a,b],i)=>'<text data-gate="'+'NESW'[i]+'" x="'+a+'" y="'+b+'" text-anchor="middle" dominant-baseline="central" style="font-size:940px;font-weight:800" fill="'+(i?'#bcd4e6':'#ffcd7c')+'">'+'NESW'[i]+'</text>').join('');
 return '<g data-compass="">'+gates+'<g data-landmark="'+kind+'" color="#ffd48a" transform="translate('+y+' '+(-x)+')"><title>North wall · '+northNames[kind]+'</title><circle r="575" stroke="#ceab6d" fill="#2c2930" stroke-width="47"/><g transform="translate(-445 -445) scale(27.8125)">'+profile(kind)+'</g></g></g>'
}
function chart(p){
 const id=p.id,g=p.g;
 let out='<svg class="chart" tabindex="0" role="img" aria-label="'+p.name+', plan facing north" viewBox="-10500 -10500 21000 21000"><defs><pattern id="grid'+id+'" width="2000" height="2000" patternUnits="userSpaceOnUse"><path d="M0 2000V0H2000" fill="none" stroke="#416179" stroke-width="26"/></pattern><pattern id="fine'+id+'" width="500" height="500" patternUnits="userSpaceOnUse"><path d="M0 500V0H500" fill="none" stroke="#29495e" stroke-width="12"/></pattern></defs>';
 out+='<rect class="fine" x="-10500" y="-10500" width="21000" height="21000" fill="url(#fine'+id+')"/><rect x="-10500" y="-10500" width="21000" height="21000" fill="url(#grid'+id+')"/>';
 for(const t of [2,3,1,0]){
  let d='';
  for(const [kind,x,y,w,h] of g.R)if(kind===t)d+='M'+(y-h)+' '+(-x-w)+'h'+2*h+'v'+2*w+'h'+(-2*h)+'z';
  out+='<path data-kind="'+t+'" fill="'+['#7693a8','#c6dce9','#23506a','#2c354b'][t]+'" d="'+d+'"/>';
 }
 if(g.U)out+=plate(p);
 if(g.J)out+='<g data-group="D">'+g.D.map(xy=>marker('D',xy)).join('')+'</g>';
 out+='<g data-group="R">';
 for(const k of 'ULWIAo')for(const [x,y,a,b,width] of (g[k]||[])){
   const d='M'+point([x,y])+'L'+point([a,b]),ink=key[k][2];
   const deg=Math.atan2(x-a,b-y)*180/Math.PI;
   out+='<path data-k="'+k+'" d="'+d+'" stroke="'+ink+'" stroke-width="'+(width||350)+'" opacity=".38"/><path d="'+d+'" stroke="'+ink+'" stroke-width="66" stroke-dasharray="144 108"/>';
   if(k==='o'&&g.q[0][0]!==3)continue;
   if(k==='A'||k==='I')out+='<g transform="translate('+point([x,y])+') rotate('+deg+')" stroke="'+ink+'" stroke-width="35"><path d="M0 '+width/2+'h'+Math.hypot(x-a,y-b)+'M0 '+(-width/2)+'h'+Math.hypot(x-a,y-b)+'"/></g>';
   else out+='<path transform="translate('+point([a,b])+') rotate('+deg+')" d="M0 0 -380 -178V178Z" fill="'+ink+'"/>';
 }
 if(g.e){
   for(const [x,y,a,b,width] of g.w||[]){
     const ink=g.t[0][0]===0?'#f6814c':'#42d0e6';
     out+='<path data-k="w" d="M'+point([x,y])+'L'+point([a,b])+'" stroke="'+ink+'" stroke-width="'+width+'" opacity=".47"/>';
   }
   for(const [x,y,a,b,width] of g.y){
     const d='M'+point([x,y])+'L'+point([a,b]);
     out+='<path data-k="y" d="'+d+'" stroke="#ddbd80" stroke-width="'+width+'" opacity=".23"/><path d="'+d+'" stroke="#e3c785" stroke-dasharray="48 125" stroke-width="558"/>';
   }
   for(const xy of g.p)out+=marker('p',xy);
 }
 if(g.V)out+='<polygon data-k="V" points="'+g.V.map(point).join(' ')+'" fill="none" stroke="#80deff" stroke-width="70" stroke-dasharray="205 155"/>';
 if(g.J)out+='<path d="M'+point(g.J[0])+'L'+point(g.J[1])+'" stroke="#ffcf78" stroke-dasharray="115 95" stroke-width="50"/>';
 for(const k of 'MOPHTBFKJYn')for(const xy of g[k]||[])out+=marker(k,xy);
 out+='<g class="moving"></g></g>';
 for(const k of 'GDSCQ'){
   if(k==='D'&&g.J)continue;
   if(!g[k]||(k==='Q'&&!isFinite(p.scan)))continue;
   out+='<g data-group="'+k+'">'+g[k].map(xy=>marker(k,xy)).join('')+'</g>'
 }
 if(g.Z)out+=valves(p);
 if(g.h){
   out+='<g data-group="R">';
   const hue=flows[g.u[0][0]][1];
   for(const [x,y,u,v,w] of g.l)out+='<path data-k="l" stroke="#d3bc68" stroke-opacity=".24" stroke-width="'+w+'" d="M'+point([x,y])+'L'+point([u,v])+'"/>';
   g.m.forEach((xy,i)=>{
     out+='<g data-k="m" transform="translate('+point(xy)+')"><title>Cover tower '+(i+1)+'</title><path d="M0 -249L249 0L0 249L-249 0Z" stroke="#ffd28a" stroke-width="41" fill="#443b32"/></g>';
   });
   g.h.forEach((xy,i)=>{
     out+='<g data-k="h" transform="translate('+point(xy)+')"><title>'+flows[g.u[0][0]][0]+' pool '+(i+1)+'</title><circle r="512" stroke="'+hue+'" stroke-width="40" fill="#10222f"/><g style="transform:scale(var(--scale))"><text text-anchor="middle" y="159" font-weight="800" style="font-size:450px" fill="#ffffff">'+(i+1)+'</text></g></g>';
   });
   out+='</g>';
 }
 if(g.r){
   out+='<g data-group="R">';
   g.r.forEach((xy,i)=>{
     const hue=i?'#64dcff':'#ffc570',what=i?'2   Screen':'1   Slow';
     out+='<g data-k="r" transform="translate('+point(xy)+')"><title>'+what+'</title><g style="transform:scale(var(--scale))"><circle r="314" fill="#101d29" stroke="'+hue+'" stroke-width="61"/><text text-anchor="middle" y="163" font-weight="800" style="font-size:460px" fill="'+hue+'">'+(i+1)+'</text></g></g>';
   });
   out+='</g>'
 }
 if(g.e){
   out+='<g data-group="R">';
   g.e.forEach((xy,i)=>{
     out+='<g data-k="e" transform="translate('+point(xy)+')"><title>Well '+(i+1)+'</title><g style="transform:scale(var(--scale))"><circle r="311" fill="#0b2330" stroke="#94ecff" stroke-width="56"/><text text-anchor="middle" y="165" font-weight="800" style="font-size:464px" fill="#c5f9ff">'+(i+1)+'</text></g></g>';
   });
   out+='</g>';
 }
 if(g.j){
   out+='<g data-group="R">';
   g.j.forEach((xy,i)=>{
     const hue=['#64dcff','#68ffa2','#ffd37a'][i],what=['Mana and dodge','Heal','Shield and power'][i];
     out+='<g data-k="j" transform="translate('+point(xy)+')"><title>'+what+'</title><g style="transform:scale(var(--scale))"><circle r="323" fill="#101d29" stroke="'+hue+'" stroke-width="62"/><text text-anchor="middle" y="163" font-weight="800" style="font-size:460px" fill="'+hue+'">'+(i+1)+'</text></g></g>';
   });
   out+='</g>'
 }
 return out+crowns(p)+'<path class="start" d="M0 -342L274 230 0 142 -274 230Z" stroke="#071521" stroke-width="68" fill="white" stroke-linejoin="round" style="transform:scale(var(--scale))"/></svg>'
}
function wells(p){
 const gifts=['4 s off Nova','4 s off Heal','9% health','a ready dodge','5 s off your hero timer','5 s off your pet timer'];
 return '<b>Bank three blue wells</b><p>Enter any blue ring for 22 mana and '+gifts[p.g.t[0][0]]+'. Visit all three for a shield. They recharge after 25 kills.</p><p>Leave on amber. Dodge the red pulse to save 12 mana.</p>';
}
function reward(p){
 const [skin,effect]=prize(p);
 return '<b>'+skin+'</b><p>Face a star from a square and press A or Space. Launch again to cross. Each deck gives 30 weapon XP and '+effect+' once per sector. Finish two different '+p.zone+' routes for this skin.</p>'
}
const tips={
 PADS:['Choose a foyer defense','Cross 1 to slow regular enemies. Cross 2 to stop eight ordinary bolts aimed at you. Stay in the box to use your screen. Each effect lasts up to 24 seconds. Select a new pad next wave. V or L3 changes your preview.'],
 BELLS:['Ring all three waybells','Cross 1 for 30 mana and a ready dodge. Take 2 for 25% health or 3 for a shield and 6 s off power recovery. Finish both for full mana. The bells reset after 30 more kills. Preview either route with V or L3.'],
 WIND:['Find three gyres','In Expedition, take the ramps and jump through each marked ring. Sprint and jump across the gold dashes, or follow the longer gallery. All three are reachable on foot.'],
 E:['Release a seed volley','Find an S on either level. Stand on it and aim as you jump to send five seeds toward enemies. Clear the amber ring within 2.56 seconds or lose up to 18 shield, then mana if needed. Each bed recharges in 15 seconds.'],
 A:['Turn the sweep','Sprint through either green ring on warning to stun exposed ground troops. Jump the sweep to avoid a 0.65 s slowdown. First warning starts early.'],
 I:['Ride the ice','Sprint along the blue lanes. Aim or push back to brake. Take shelter during the front, or stay beside a visible heat lamp for 0.55 s to carry 5.25 s of warmth.'],
 V:['Meet the train','The elevated loop passes two stops. Enter a glowing ring for bolt cover during its 4.4 s shield window. Watch the closing cue.'],
 W:['Find a launch','Jump from a square pad facing along the lane. Check the far end for threats before committing to the crossing.'],
 L:['Read the current','Three pressure lanes cross the district. Look for a covered exit near a marked entry before stepping into an exposed lane.'],
 D:['Check the high line','Look for the yellow triangles. Use the stairs to gain a longer sightline and identify a second way down.'],
 N:['Route the block','Look for breaks between pale walls. Plan a route past a cache, using shaded buildings to separate sightlines.']
};
function flowTip(p){
 const [type,tone,detail]=flows[p.g.u[0][0]];
 return '<b style="color:'+tone+'">'+type+' · 1.8 s pulse</b><p>'+detail+'</p><p>Cross a lit pool on foot. One charge per pulse.</p>';
}
function selector(p){
 if(!p.g.U)return '';
 return '<button class="decks" title="Switch floor · N or L3" aria-label="View upper floor of '+p.name+'" aria-pressed="'+decks.has(p.id)+'"><span>Lower</span><span>Upper +5.12 m</span><small>N / L3</small></button>';
}
function sluice(){
 return '<b>Two valves, one reward</b><p>Start at <em>I · Inlet</em> downstairs. To turn a wheel, stand still and hold aim for 1.1 s.</p><p><strong>G · Lower</strong> gives your gun 180–450 XP and 12 alloy.</p><p><strong>P · Upper</strong> grants a legendary tome, +4 rank and 80–200 XP for your left spell.</p>';
}
function windTip(p){
 const [type,reward]=winds[p.g.s[0][0]];
 const sea=p.g.q?'<p>'+coasts[p.g.q[0][0]]+'</p>':'';
 return '<b>'+type+' · Pair two wind relays</b>'+sea+'<p>Run through a ring for 2.4 s of haste. Reach a gold ring within 14 s to '+reward+'.</p><p>Leave and return after 8 s to reuse a ring.</p>';
}
function card(p,fixed){
 const g=p.g,k=p.route,period=k==='FLOW'?45:k==='WELLS'?14:k==='PADS'?6:k==='BELLS'?9:k==='J'?4.8:k==='A'?32:k==='I'?22:k==='V'?g.E[0][0]:0;
 const head=(fixed?'PINNED':'SECTOR')+' '+fmt(p.sector)+' &nbsp;/&nbsp; '+routes[k];
 const familyName=family(p.id),sub=(familyName?familyName+' · ':'')+p.zone;
 const legend=[...'onhmlepwyrjUXYJKAIVLWFPTBHOM'].filter(t=>g[t]).map(t=>'<span class="item">'+(t==='w'&&g.t[0][0]===0?'<i aria-hidden="true" style="color:#f6814c">≈</i>Lava grates':glyph(t))+'</span>').join('');
 let clock='';
 if(period){
  if(clocks[p.id]===undefined)clocks[p.id]=k==='FLOW'||k==='WELLS'||k==='BELLS'||k==='PADS'?0:k==='J'?0.1:k==='A'?6:k==='I'?13:5;
  clock='<div class="clock"><span class="phase"></span><output></output><input type="range" min="0" max="'+(period-.1).toFixed(1)+'" step=".1" value="'+clocks[p.id]+'" aria-label="'+p.name+' cycle in seconds"><button class="play">Play</button>'+(k==='A'||k==='J'||k==='BELLS'||k==='PADS'?'<button class="reverse" aria-pressed="'+!!reversed[p.id]+'" title="Switch direction">'+(k==='PADS'?'Other pad':k==='BELLS'?'Swap order':k==='J'?'Other side':'Reversed')+'</button>':'<span class="note">Loop '+period+' s</span>')+'</div>'
 }
 return '<article class="card" data-top="'+decks.has(p.id)+'" data-plan="'+p.id+'"><div class="plot">'+chart(p)+'<span class="heading"></span></div><div class="detail"><div><span class="eyebrow">'+head+'</span><h2>'+p.name+'</h2><p class="region">'+sub+'</p>'+selector(p)+'</div>'+northBadge(p)+'<div class="metrics"><span><b>'+p.near.toFixed(1)+' m</b><small>Nearest cache</small></span><span><b>'+(isFinite(p.scan)?p.scan.toFixed(1)+' m':'From S3')+'</b><small>Nearest scan</small></span></div><div class="tip">'+(k==='PAIR'?windTip(p):k==='FLOW'?flowTip(p):k==='U'?sluice():k==='WELLS'?wells(p):k==='J'?reward(p):'<b>'+tips[k][0]+'</b><p>'+tips[k][1]+'</p>')+'</div>'+clock+'<div class="key">'+legend+'</div><div class="note">▲ Start faces north &nbsp; · &nbsp; 20 m main grid<br>Pale walls &nbsp; · &nbsp; Shaded rooms</div></div></article>'
}
function render(){
 const none=focus===null,dual=pin!==null&&pin!==focus&&!none;
 $('#empty').hidden=!none;$('#toolbar').hidden=none;$('#layers').hidden=none;
 $('#pin').disabled=none&&pin===null;text('#pin',pin===null?'Compare +':'End compare');attr($('#pin'),'aria-pressed',pin!==null);
 stage.classList.toggle('double',dual);
 stage.innerHTML=none?'':(dual?card(data[pin],true):'')+card(data[focus],false);
 text('#announce',none?'No matching district':(dual?data[pin].name+' and ':'')+data[focus].name);
 text('#hint',dual?'Linked maps':pin!==null?'Pinned · browse to compare':'Browse');
 for(const b of all('.entry')){attr(b,'aria-current',+b.dataset.id===focus);b.tabIndex=+b.dataset.id===focus?0:-1;b.classList.toggle('pinned',+b.dataset.id===pin)};
 keepSelectedInView();
 for(const b of all('.decks'))b.onclick=()=>swapFloor(+b.closest('article').dataset.plan);
 for(const b of all('.northjump'))b.onclick=()=>seekNorth(+b.closest('article').dataset.plan);
 for(const c of all('.clock')){const toggle=c.querySelector('.reverse');if(toggle)toggle.onclick=()=>flip(c)}
 setupClocks();
 for(const svg of all('.chart'))bindPan(svg);
 project();updateLayers()
}
function keepSelectedInView(){
 const row=$('.entry[aria-current=true]');
 if(row){
  if(document.activeElement?.classList.contains('entry'))row.focus({preventScroll:true});
  const box=$('#index'),a=row.getBoundingClientRect(),b=box.getBoundingClientRect();
  if(a.top<b.top||a.bottom>b.bottom)box.scrollTop+=a.top-b.top-(b.height-a.height)/2;
  if(a.left<b.left||a.right>b.right)box.scrollLeft+=a.left-b.left-(b.width-a.width)/2
 }
}
window.addEventListener('resize',keepSelectedInView);
function setupClocks(){
 for(const c of all('.clock')){
  const r=c.querySelector('input'),play=c.querySelector('button');
  r.oninput=()=>{play.textContent='Play';tick(c,+r.value)};
  play.onclick=()=>play.textContent=play.textContent==='Play'?'Pause':'Play';
  tick(c,+r.value)
 }
}

function flip(c){
 if(!c?.querySelector('.reverse'))return;
 const id=c.closest('article').dataset.plan;
 reversed[id]=!reversed[id];attr(c.querySelector('.reverse'),'aria-pressed',reversed[id]);
 const time=clocks[id];
 if(['J','BELLS','PADS','FLOW'].includes(data[id].route)){tick(c,time);return}
 tick(c,time%16>=8&&time%16<11?time:time>=16?25.5:9.5)
}
function tick(c,s){
 const a=c.closest('article'),p=data[a.dataset.plan],g=p.g,k=p.route,r=c.querySelector('input');
 const period=Number(r.max)+.1,t=Math.round((((s%period)+period)%period)*1e8)/1e8;
 clocks[p.id]=t;r.value=t;
 c.querySelector('output').textContent=t.toFixed(1)+' s';
 const ring=(xy,r,color)=>'<circle cx="'+xy[1]+'" cy="'+(-xy[0])+'" r="'+r+'" fill="'+color+'" fill-opacity=".24" stroke="'+color+'" stroke-width="54"/>';
 let status='',svg='';
 if(k==='FLOW'){
   const wave=p.id-192,live=[],color=flows[g.u[0][0]][1];
   let soon=20,lead=0;
   g.h.forEach((xy,i)=>{
     const duration=8.5+.5*((wave+i)%4);
     const tau=Math.round(((t+1.85*i+.29*(wave%7))%duration)*1e6)/1e6%duration;
     const entry=a.querySelectorAll('[data-k="h"]')[i];
     const open=tau<1.8;
     entry.dataset.open=open?'1':'0';
     entry.querySelector('circle').setAttribute('fill',open?color:'#142b36');
     entry.querySelector('text').setAttribute('fill',open?'#06141f':color);
     if(open){svg+=ring(xy,560+123*tau,color);live.push(i+1)}
     else if(tau>duration-1.55)svg+=ring(xy,625+180*(duration-tau),'#ffdb72');
     if(duration-tau<soon){soon=duration-tau;lead=i+1}
   });
   status=live.length?'Open · '+live.join(' + '):'Pool '+lead+' in '+soon.toFixed(1)+' s';
 }else if(k==='WELLS'){
   const cues=[];
   g.e.forEach((xy,i)=>{
     const tau=(t+period*i/3)%period,alert=tau>=10-1e-7,red=tau>=12.4-1e-7;
     const tone=red?'#ff6241':alert?'#ffd06a':'#81eaff';
     const node=a.querySelectorAll('[data-k=e]')[i];
     node.querySelector('circle').setAttribute('stroke',tone);
     const marker=node.querySelector('text');marker.setAttribute('fill',tone);
     marker.textContent=red?'×':alert?'!':String(i+1);
     const warning=Math.min(1,Math.max(0,(tau-10)/2.4));
     svg+=ring(xy,red?610:alert?760-warning*289:422,tone);
     if(alert)cues.push((i+1)+(red?' · Dodge':' · Exit in '+Math.max(0,12.4-tau).toFixed(1)+' s'));
   });
   status=cues[0]||'All wells blue';
 }else if(k==='BELLS'||k==='PADS'){
   const pads=k==='PADS',rev=!!reversed[p.id];
   const legs=pads?(rev?[g.c,g.d]:[g.a,g.b]):[g.a,rev?g.c:g.b,rev?[...g.d].reverse():g.d];
   const distance=(u,v)=>Math.hypot(v[0]-u[0],v[1]-u[1]);
   const length=list=>list.slice(1).reduce((v,to,i)=>v+distance(list[i],to),0);
   const index=Math.floor(t/3),line=legs[index];
   let offset=length(line)*Math.min(1,(t%3)/2.45),travel=offset;
   status=['1   Mana',rev?'3   Shield':'2   Heal',rev?'2   Heal':'3   Shield'][index];
   if(pads){
     status=rev?'2   Screen':'1   Slow';
     const [[west,left],[east,right]]=g.f,hue=rev?'#64dcff':'#ffc570';
     svg+='<rect data-foyer="true" x="'+left+'" y="'+(-east)+'" width="'+(right-left)+'" height="'+(east-west)+'" stroke="'+hue+'" fill="'+hue+'" fill-opacity="'+(t>2.45?'.21':'.06')+'" stroke-width="68" stroke-dasharray="104 57"/>';
   }
   for(let i=0;i<legs.length;i++){
     const active=i===index,ink=active?'#ffdf94':i<index?'#77ffc3':'#a0bfd4';
     if(i<index)travel+=length(legs[i]);
     svg+='<polyline fill="none" stroke-width="'+(active?101:57)+'" stroke="'+ink+'" stroke-dasharray="'+(active?'none':'134 94')+'" points="'+legs[i].map(point).join(' ')+'"/>';
   }
   for(let i=1;i<line.length;i++){
     const a=line[i-1],b=line[i],d=distance(a,b);
     if(offset>d&&i<line.length-1){offset-=d;continue}
     svg+=ring(a.map((v,j)=>v+(b[j]-v)*Math.min(1,offset/Math.max(d,.001))),195,'#ffffff');break
   }
   c.querySelector('output').textContent=(travel/100).toFixed(0)+' m';
 }else if(k==='J'){
   const from=reversed[p.id]?1:0,leg=t>=2.4,phase=t%2.4,span=Math.sqrt(8*388/980);
   const start=leg?g.J[from]:g.K[from],finish=g.J[leg?1-from:from],pos=Math.min(1,phase/span);
   status=phase<.51?(leg?'Launch across':'Launch to deck'):pos<1?(leg?'Crossing':'Ascending'):leg?'Route complete':'Turn to cross';
   svg='<path d="M'+point(start)+'L'+point(finish)+'" stroke="#64fce4" stroke-width="62"/>'+ring(finish,380,'#ffe397')+ring(start.map((v,i)=>v+(finish[i]-v)*pos),160,'#ffffff');
  }else if(k==='A'){
   const time=t%16,returning=t>=16,switched=reversed[p.id];
   status=(returning?'Return':'Outbound')+' · '+(time<4||time>=11?'Clear':time<8?'Sprint to switch':'Sweep');
   if(time>=4&&time<8)svg=g.F.map(x=>ring(x,360,'#67ffd6')).join('');
   if(time>=8&&time<11){
     const [x,y,u,v,w]=g.A[0],f=returning?(11-time)/3:(time-8)/3;
     const px=x+(u-x)*f,py=y+(v-y)*f,deg=Math.atan2(x-u,v-y)*180/Math.PI;
     if(switched)status='Stun · up to 13.5 m';
     svg='<path class="bar" transform="translate('+point([px,py])+') rotate('+deg+')" d="'+(switched?'M0 -1350V1350':'M0 -460V460')+'" stroke="'+(switched?'#80ffbc':'#fff2a8')+'" stroke-width="162"/>'
   }
 }else if(k==='I'){
   status=t<12?'Clear sky':t<16?'Front warning':'Front · seek cover';
   if(t>=12)svg=g.B.map(x=>ring(x,542,'#ffa562')).join('')
 }else{
   status='In transit';
   g.T.forEach((xy,i)=>{
     const elapsed=Math.round(((t-4.2-i*period/2+period)%period)*1e8)/1e8;
     if(elapsed<4.4||elapsed>=period-2.6){
       const live=elapsed<4.4;
       status=(i?'Lower':'Upper')+(live?' · shield':' · arriving');
       svg+=ring(xy,390,live?'#78fcff':'#ffde87')
     }
   });
   const n=g.V.length,i=((t-5.2+period)%period)/period*n,idx=Math.floor(i)%n,a=g.V[idx],b=g.V[(idx+1)%n];
   svg+=ring(a.map((v,j)=>v+(b[j]-v)*(i-Math.floor(i))),180,'#ffffff')
 }
 c.querySelector('.phase').textContent=status;
 a.querySelector('.moving').innerHTML=svg;
}
function stepClock(d){
 const c=$('article:last-child .clock');if(!c)return;
 c.querySelector('button').textContent='Play';tick(c,Math.round((clocks[focus]+d)*10)/10)
}
function bindPan(svg){
 svg.onpointerdown=e=>{if(e.button!==0)return;held=[e.clientX,e.clientY,e.pointerId];svg.setPointerCapture(e.pointerId)};
 svg.onlostpointercapture=()=>held=null;
 svg.onpointermove=e=>{
  if(!held||e.pointerId!==held[2]||!svg.hasPointerCapture(e.pointerId))return;
  const mul=2*radius()/mag/Math.min(svg.clientWidth,svg.clientHeight);
  cx+=(held[0]-e.clientX)*mul;cy+=(held[1]-e.clientY)*mul;
  held=[e.clientX,e.clientY,e.pointerId];project()
 };
 svg.addEventListener('wheel',e=>{
  if(e.ctrlKey||!e.deltaY)return;
  const b=svg.getBoundingClientRect(),s=Math.min(b.width,b.height);
  const x=(e.clientX-b.x-b.width/2)*2/s,y=(e.clientY-b.y-b.height/2)*2/s;
  if(Math.abs(x)>1||Math.abs(y)>1)return;
  e.preventDefault();zoom(e.deltaY<0?1.25:.8,x,y)
 },{passive:false})
}
function pan(dx,dy){cx+=dx*2*radius()/mag;cy+=dy*2*radius()/mag;project()}
function back(){if(guide.open)guide.close();else if(mag>1)recenter();else if(pin!==null)compare();else clearFilters()}
function help(){if(guide.open)guide.close();else guide.showModal()}
$('#help').onclick=$('#close').onclick=help;
$('#pin').onclick=compare;$('#prev').onclick=()=>browse(-1);$('#next').onclick=()=>browse(1);
$('#home').onclick=$('#zoom').onclick=recenter;$('#more').onclick=()=>zoom(1.5);$('#less').onclick=()=>zoom(2/3);
$('#clear').onclick=$('#restart').onclick=clearFilters;
$('#index').onclick=e=>{const b=e.target.closest('.entry');if(b){if(+b.dataset.id===pin&&items.length>1){const old=focus;focus=pin;pin=old}else focus=+b.dataset.id;render()}};
$('#layers').onclick=e=>{const b=e.target.closest('button');if(b)layer(b.dataset.layer)};
$('#q').oninput=()=>filter();
$('#zone').onchange=$('#route').onchange=()=>filter();$('#order').onchange=()=>filter(false);
document.addEventListener('keydown',e=>{
 if(guide.open||e.altKey||e.ctrlKey||e.metaKey||e.isComposing)return;
 const k=e.key.toLowerCase();
 if(e.target.matches('input,select')){
  if(k==='escape'||k==='enter'){e.target.blur();e.preventDefault()}
  return
 }
 const actions={arrowleft:()=>browse(-1),arrowright:()=>browse(1),arrowup:()=>browse(-1),arrowdown:()=>browse(1),
 n:()=>swapFloor(),v:()=>flip($('article:last-child .clock')),c:compare,escape:back,'+':()=>zoom(1.25),'=':()=>zoom(1.25),'-':()=>zoom(.8),'0':recenter,'/':()=>$('#q').focus(),
 w:()=>pan(0,-.12),s:()=>pan(0,.12),a:()=>pan(-.12,0),d:()=>pan(.12,0),'[':()=>stepClock(-.5),']':()=>stepClock(.5),'?':help};
 actions.g=()=>seekNorth();
 if(actions[k]){e.preventDefault();if(!e.repeat||!['n','c','escape','g'].includes(k))actions[k]()}
 if(/^[1-6]$/.test(k)&&!e.repeat)layer(sets[k-1]);
});
function route(d){
 const el=$('#route');el.selectedIndex=(el.selectedIndex+d+el.length)%el.length;
 $('#q').value=$('#zone').value='';filter()
}
function cycle(){
 preset=(preset+1)%4;off=new Set(['','SDG','CSQG','CQSGD'][preset].split(''));updateLayers()
}
const padMap={0:compare,1:back,2:cycle,3:clearFilters,4:()=>stepClock(-.5),5:()=>stepClock(.5),6:()=>zoom(.8),7:()=>zoom(1.25),9:help,10:()=>data[focus]?.g.U?swapFloor():flip($('article:last-child .clock')),11:recenter,12:()=>route(-1),13:()=>route(1),14:()=>browse(-1),15:()=>browse(1)};
padMap[8]=()=>seekNorth();
let last=0,device=null,repeat={},arm=false;
function pad(time,dt){
 const gp=Array.from(navigator.getGamepads?.()||[]).find(g=>g?.connected&&g.mapping==='standard');
 if(!gp){if(device!==null){device=null;$('#keys').innerHTML=keyboard}return}
 if(device!==gp.index){
  device=gp.index;arm=false;repeat={};
  text('#keys','D-pad browse / routes · A compare · B back · X layers · LT/RT zoom · RS pan · View north · Menu help')
 }
 const down=Object.keys(padMap).filter(i=>gp.buttons[i]?.pressed);
 const x=gp.axes[2]||0,y=gp.axes[3]||0,len=Math.hypot(x,y);
 if(!arm){arm=!down.length&&len<.24;return}
 for(const i of Object.keys(repeat))if(!down.includes(i))delete repeat[i];
 if(down.length>1){for(const i of down)repeat[i]=Infinity;return}
 for(const i of down)if(!(i in repeat)||time>=repeat[i]){
  const edge=!(i in repeat);
  repeat[i]=[4,5,6,7,12,13,14,15].includes(+i)?time+(edge?400:145):Infinity;
  if(!guide.open||i==='9'||i==='1'){padMap[i]();if(!guide.open&&[4,5,10].includes(+i))$('article:last-child .clock')?.scrollIntoView({block:'nearest'});else if(!guide.open&&[0,12,13,14,15].includes(+i))$('#toolbar').scrollIntoView({block:'nearest'})}
 }
 if(guide.open&&len>.24)guide.scrollTop+=y*dt*460;
 if(!guide.open&&len>.24&&mag>1){
   const speed=dt*(Math.min(len,1)-.24)*1.25/len;
   pan(x*speed,y*speed)
 }
}
const keyboard=$('#keys').innerHTML;
let readPad=true;
function frame(t){
 const dt=Math.min(.07,(t-last)/1000);last=t;
 if(!document.hidden){
  if(readPad)try{pad(t,dt)}catch(e){readPad=false;console.warn('Gamepad unavailable',e)}
  if(!guide.open)for(const c of all('.clock'))if(c.querySelector('button').textContent==='Pause')tick(c,clocks[c.closest('article').dataset.plan]+dt)
 }else arm=false;
 requestAnimationFrame(frame)
}
document.addEventListener('visibilitychange',()=>arm=false);
filter(false);requestAnimationFrame(frame);
</script></body></html>
'''
    output.parent.mkdir(exist_ok=True,parents=True)
    output.write_bytes(template.replace('@@DATA@@',data()).encode())
    print('Atlas 450 · wrote',output)
