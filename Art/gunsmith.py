"""Build a portable fitting planner using the actual Fluxfall receiver art,
socket transforms, part costs and progression gates. Run after arsenal.py.
No save file, local storage or remote server is required.
"""
from pathlib import Path
import base64
import gzip
import re
import json
import argparse
import struct
import numpy as np

ART = Path(__file__).resolve().parent
ROOT = ART.parent
CONTENT = ROOT / 'Content' / 'Models'
SRC = ROOT / 'Source' / 'Flux'
OUT = ROOT / 'Previews' / 'Gunsmith.html'
TIDE_SIZE = 2048
INK_SIZE = 256

def tide_ink(path):
    # Only the inlay mask goes into the portable planner. Average each 8x8
    # block of linear blue values so fine engraving remains visible at a distance.
    raw=path.read_bytes()
    header=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,TIDE_SIZE,TIDE_SIZE,32,40)
    assert len(raw)==len(header)+4*TIDE_SIZE*TIDE_SIZE and raw[:len(header)]==header,path
    assert TIDE_SIZE%INK_SIZE==0 and (INK_SIZE & (INK_SIZE-1))==0
    group=TIDE_SIZE//INK_SIZE
    tile=np.frombuffer(raw,dtype='u1',offset=len(header)).reshape(TIDE_SIZE,TIDE_SIZE,4)
    ink=np.rint(tile[:,:,0].reshape(INK_SIZE,group,INK_SIZE,group).mean(axis=(1,3))).astype('u1')
    assert .05<(ink>127).mean()<.42,path
    return base64.b64encode(ink.tobytes()).decode('ascii')

def cpp(s):return (SRC / s).read_text(encoding='utf-8-sig')
def block(s, label):return s.split(label, 1)[1].split('{', 1)[1].split('};', 1)[0]
def tags(s):return re.findall(r'TEXT\("([^"]*)"\)',s)
def names(s, label):return tags(block(s, label))
def numbers(s):return [float(x) for x in re.findall(r'-?\d+(?:\.\d+)?',s)]
def rows(s):
    return [(suffix.split()[1],numbers(body)) for row in cpp(s).splitlines()
            if row.lstrip().startswith('{') for body,suffix in [row.split('//')]]

def parts():
    s=cpp('BenchRules.h')
    desk=cpp('BenchDesk.cpp')
    glass=cpp('LensCatalog.cpp')
    charms=cpp('Keepsakes.cpp')
    symbols = re.findall(r'\w+',block(s,'enum EAxis'))[:-1]
    codes = re.findall(r'\w+',block(s,'enum EEvent'))[:-1]
    slots=names(desk,'Slot(int Id)')
    titles=names(desk,'Grade(int Tier)')
    perks=names(desk,'Event(BenchRules::EEvent Effect)')
    labels=names(desk,'Axis(BenchRules::EAxis Id)')
    assert (len(slots),len(symbols),len(codes),len(titles))==(18,8,len(perks),7)
    lenses=names(glass,'Description(int Id)')
    gates=list(map(int,numbers(block(s,'int RankGate[]'))))
    pieces=[]
    for title,cost,gain,bonus,loss,penalty,effect in re.findall(r'\{"([^"]+)",(\d+),(\w+),(\d+),(\w+),(\d+)(?:,(\w+))?\}',block(s,'constexpr FPart Guide')):
        pieces.append(dict(name=title,cost=int(cost),gain=symbols.index(gain),bonus=int(bonus),
                           loss=symbols.index(loss),penalty=int(penalty),perk=codes.index(effect or 'Plain')))
    assert len(pieces)==120
    slotspec=[[dict(name='Factory',cost=0)]+pieces[i:i+8] for i in range(0,len(pieces),8)]
    for extra in (names(glass,'Reticle(int Id)'),names(glass,'Tint(int Id)'),names(charms,'Token(int Id)')):
        assert len(extra)==9
        slotspec.append([dict(name=t,cost=0) for t in extra])
    assert [e['name'] for e in slotspec[6]]==names(glass,'Name(int Id)')
    charm_levels=list(map(int,numbers(block(cpp('KeepsakeRules.h'),'int Stage[]'))))
    assert len(lenses)==len(charm_levels)==len(gates)==9
    # Bounds are parsed from the native percentage multipliers, in enum order.
    ranges={}
    for a,low,high in re.findall(r'Raise\((\w+),([\d.]+)f,([\d.]+)f\)',s):
        ranges[a]=[float(low),float(high)]
    timing=int(re.search(r'PowerLimit=(\d+)',cpp('BenchTiming.h'))[1])
    rarity=names(cpp('Progress.cpp'),'UFluxSave::GradeText(int32 Grade)')
    swatches=[dict(name=name,body=[int(body[j:j+2],16) for j in (0,2,4)],
                   foil=[int(foil[j:j+2],16) for j in (0,2,4)],need=int(need)) for name,body,foil,need in
               re.findall(r'\{TEXT\("([^"]+)"\),0x([0-9A-F]{6}),0x([0-9A-F]{6}),(\d+)\}',block(cpp('Finish.h'),'FSwatch Coats[]'))]
    traders=names(cpp('Circuit.cpp'),'FCircuit::Trade(int R)')
    heroics=names(cpp('BenchShowroomView.cpp'),'const TCHAR* const Names[]')
    assert len(swatches)==24 and len(rarity)>=12 and len(traders)==len(heroics)==4
    cost=re.search(r'!Grade\?(\d+)\+(\d+)\*I:(\d+)\+Grade\*Grade\*(\d+)',s)
    assert cost,'Check changes to the crafting formula'
    craft=list(map(int,cost.groups()))
    return dict(slots=slots,tiers=titles,axes=labels,perks=perks,events=codes,timing=timing,parts=slotspec,gates=gates,
                rarity=rarity,swatches=swatches,craft=craft,traders=traders,heroics=heroics,
                charmLevels=charm_levels,lenses=lenses,limits=[ranges[a] for a in symbols])

def guns():
    text=(ROOT/'Previews'/'Arsenal.html').read_text(encoding='utf8')
    guns=json.JSONDecoder().raw_decode(text.split('const guns=',1)[1])[0]
    meta=('name','cls','level','hit','pellets','mag','period','spread','reload','m','art','sig','behavior')
    assert len(guns)==1400 and len(set(x['m'] for x in guns))==168
    assert [g['id'] for g in guns]==list(range(len(guns)))
    return [{k:g[k] for k in meta} for g in guns]

def masks():
    s=cpp('ChasingCuts.inl')
    runs=[(int(a),int(b)) for a,b in re.findall(r'\{(\d+),(\d+)\}',block(s,'ExtraRuns[]'))]
    plan={}
    for count,offset,length,file in re.findall(r'\{\d+,\{(\d+),0x[0-9a-fA-F]+u,(\d+),(\d+),false,true\}\}, // (\w+)',block(s,'StudioCuts[]')):
        plan[file]=(int(count),runs[int(offset):int(offset)+int(length)])
    assert len(plan)>=50 and len(runs)>500
    return plan

def packet(key,cut):
    # Same material batching and complete iron-sight cut groups as the game.
    a=np.fromstring((CONTENT/(key+'.tri')).read_bytes(),sep=' ').reshape(-1,12)
    if key in cut:
        count,sections=cut[key]
        assert len(a)==count,(key,len(a),count)
        rgb=a[:,:3].astype(np.int64)@[65536,256,1]
        order=np.concatenate([np.flatnonzero(rgb==v) for v in dict.fromkeys(rgb.tolist())])
        keep=np.ones(len(a),dtype=bool)
        for first,last in sections:keep[order[first:last]]=False
        a=a[keep]
    assert np.isfinite(a).all() and a.shape[0] and a[:,:3].min()>=0 and a[:,:3].max()<256
    a[:,3:]*=1000 if key.startswith("tideplate_") else 100
    assert np.abs(a).max()<32767,key
    # Seals use normalized 0.001 units before fitting to a socket. Other
    # packets use 0.01 cm. Both decompress as signed little-endian integers.
    raw=np.rint(a).astype('<i2').tobytes()
    return base64.b64encode(gzip.compress(raw,compresslevel=5,mtime=0)).decode('ascii')

def catalog():
    result=parts()
    result['guns']=guns()
    frames=rows('WorkshopSeats.inl')
    sights=rows('OpticFits.inl')
    pendants=rows('TrinketSeats.inl')
    moving=rows('FiringSeats.inl')
    assert len(moving)==168 and all(k==frames[i][0] and len(v)==20 for i,(k,v) in enumerate(moving))
    result['moving']=[v for _,v in moving]
    assert len(frames)==len(pendants)==168 and len(sights)==62
    assert all(len(v)==30 for _,v in frames)
    assert all(len(v)==25 for _,v in sights) and all(len(v)==4 for _,v in pendants)
    result['seats']=[v for _,v in frames]
    from ArsenalDesign import SOCKETS
    socket=(58,59,60,61,58,60)+tuple(i+5 for i in SOCKETS)
    result['rail']=[sights[m if m<39 else m+5 if m<57 else m+1 if m<61 else socket[m-61]][1][:9] for m in range(168)]
    for m in range(61,168):
        assert frames[m][0]+'_preview' in masks(),frames[m][0]
        assert result['rail'][m]==result['rail'][socket[m-61]-5]
    result['hooks']=[v for _,v in pendants]
    plates={row.split('"')[1]:numbers(row.split('"),')[1]) for row in cpp('TideplateFit.inl').splitlines() if '{TEXT(' in row}
    result['plates']=[plates[key] for key,_ in frames]
    assert len(plates)==173 and all(len(x)==10 for x in result['plates'])
    for name,(x,y,z,r,d,u,v,w,a,b) in plates.items():
        assert y<0<v and min(r,d,a,b)>0 and np.isfinite(plates[name]).all(),name
    # Match the registration in TideplateMaterial.py. The native coating
    # uses the same scale, shear and pattern offset as the receiver family.
    profiles=block(cpp('SurfaceFinish.h'),'FProfile Families[]')
    cuts=[[float(token.strip().removesuffix('f')) for token in m.split(',')]
          for m in re.findall(r'\{([^{}]+)\}',profiles)]
    assert len(cuts)==len(frames) and all(len(c)==3 for c in cuts)
    assert all(.5<scale<1.5 and abs(skew)<1 for scale,skew,_ in cuts)
    result['registration']=[[round(.91+.09*scale,6),round(.052*skew,6),
                             round(.25+.093*((i*17)%31)*.135,6),front]
                            for i,(scale,skew,front) in enumerate(cuts)]
    guardians=re.findall(r'"([^"]+)"',block(cpp('IsleRules.h'),'const char* Names[]'))
    assert len(guardians)==3
    result['guardians']=guardians+['all three Brass Isles guardians']
    data=re.findall(r'{(\d+),(\d+),0x([a-fA-F0-9]+)u}',cpp('TideplateBook.h'))
    assert len(data)==4
    for j,(win,mask,wire) in enumerate(data):
        row=result['swatches'][20+j]
        assert int(win)==row['need'] and int(mask)==[1,2,4,7][j]
        row['wire']=list(bytes.fromhex(wire))
    keys=[]
    cut=masks()
    for key,_ in frames:
        base=key+'_preview'
        chased='chased_'+base
        keys.append(chased if chased in cut else base)
    keys.extend(['fanlight_sunspoke_preview','stoker_counterflow_preview','cicada_lockwing_preview'])
    assert max(g['art'] for g in result['guns'])==len(keys)-1
    assets={f'g{i}':name for i,name in enumerate(keys)}
    result['inkSize']=INK_SIZE
    for index,kind in enumerate(('Hart','Crab','Drake','Chart'),20):
        assets['seal'+str(index)]='tideplate_'+kind.lower()
        result['swatches'][index]['ink']=tide_ink(ART/('T_Tide_'+kind+'.tga'))
    assert len({s['ink'] for s in result['swatches'][20:]})==4
    for s,key in enumerate(('muzzle','barrel','grip','mag','stock','laser')):
        for i in range(1,9):assets[f'f{s}_{i}']=f'fit_{key}_{i}'
    for s in range(5):
        for i in range(1,9):assets[f'f{10+s}_{i}']=f'fit_motion_{s}_{i}'
    assets['sleeve']='fit_grip_sleeve'
    for k in ('quay','beacon','zenith','shoe','iron','reflex','point','scout','range','nocturne','marksman','sniper'):
        assets[k]='optic_'+k
    assets['pin']='trinket_pin'
    for i in range(1,9):
        for j in range(1,4):assets[f'c{i}_{j}']=f'trinket_{i}_{j}'
    result['meshes']={k:packet(name,cut) for k,name in assets.items()}
    assert len(result['meshes'])==len(frames)+133
    return result

def generate(dest):
    data=catalog()
    page=(ART/'Gunsmith.html.in').read_text(encoding='utf8')
    for k in ('js','css'):
        page=page.replace('%%'+k.upper()+'%%',(ART/('Gunsmith.'+k)).read_text(encoding='utf8'))
    blob=json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    page=page.replace('%%DATA%%',blob)
    assert '%%' not in page
    dest.write_bytes(page.encode('utf8'))
    print('Gunsmith',len(data['guns']),'weapons,',len(data['meshes']),'meshes,',dest.stat().st_size,'bytes')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',type=Path,default=OUT)
    p.add_argument('--check-assets',action='store_true')
    args=p.parse_args()
    if args.check_assets:
        result=catalog()
        print('Verified',len(result['meshes']),'embedded mesh packets')
    else: generate(args.out)
