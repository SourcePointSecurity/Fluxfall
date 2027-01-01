"""Bake one offline Armorer.html from native rules, original rig and live TRI assets.

Build ArmorerPlanner.cpp as C++17 with Source/Flux on the include path.
Run python -B Art/ArmorerPlanner.py --probe PATH [--check] [--out PATH].
The planner contains no data from any profile or inventory.
"""
import argparse, base64, json, re, subprocess
from pathlib import Path
import numpy as np

DIR=Path(__file__).resolve().parent
ROOT=DIR.parent
SOURCE=ROOT/'Source'/'Flux'
MODELS=ROOT/'Content'/'Models'
DEFAULT=ROOT/'Saved'/'Release14'/'Insignia'/'ArmorerPlanner.exe'
TARGET=ROOT/'Previews'/'Armorer.html'

def catalog(probe):
    text=subprocess.check_output([str(probe.resolve()),'--catalog'],encoding='ascii')
    info={'items':[], 'list':[], 'gearUpgrade':[], 'ringUpgrade':[]}
    words={'slot','series','bands','finish','rarity','track','trackInfo','names','perk','amount','arts','cast'}
    for line in text.splitlines():
        key,*parts=line.split('\t')
        if key in words:
            info[key]=parts
        elif key=='joints':
            info[key]=list(map(float,parts))
        elif key in ('item','list','gearUpgrade','ringUpgrade'):
            target=info['items' if key=='item' else key]
            assert len(target)==int(parts[0])
            target.append(list(map(int,parts[1:])))
        else:
            info[key]=list(map(int,parts))
    assert len(info['items'])==320 and all(len(v)==1+6*12*8 for v in info['items'])
    assert all(len(v)==9 for v in info['gearUpgrade']+info['ringUpgrade'])
    assert len(info['list'])==len(info['slot'])==24 and len(info['budget'])==12
    assert info['list'][0]==list(range(8))+list(range(128,136))+list(range(256,260))
    assert info['list'][-1]==list(range(112,128))+list(range(240,256))+list(range(312,320))
    assert len(info['series'])==20 and len(info['cap'])==8 and len(info['arts'])==12 and len(info['hue'])==6
    return info

def bones(probe):
    packed=subprocess.check_output([str(probe.resolve()),'--poses'],encoding='ascii')
    values=np.fromstring(packed,sep=' ',dtype='<i2').reshape(60,32,39,7)
    assert np.max(np.abs(np.linalg.norm(values[:,:,:,3:].astype(float)/32000,axis=3)-1))<.00006
    return base64.b64encode(values.tobytes()).decode('ascii')

def array(text,key):
    part=re.search(r'\b'+key+r'\s*\[\s*(?:\d+)?\s*\]\s*=\s*\{([^;]+)\};',text,re.S)
    assert part,key
    return part[1]

def mantles():
    """Use the native recipes and actions even with earlier rig sampling probes."""
    book=(SOURCE/'MantleBook.h').read_text(encoding='utf-8-sig')
    isle=(SOURCE/'IsleRules.h').read_text(encoding='utf-8-sig')
    guardians=re.findall(r'"([^"]+)"',array(isle,'Names'))
    actions=re.search(r'enum class EAction:int\s*{([^}]+)}',book)[1].replace(' ','').split(',')
    verbs=re.findall(r'"([^"]+)"',book.split('constexpr const char* Verb',1)[1].split('}',1)[0])
    assert len(guardians)==3 and len(actions)==len(verbs)==4
    words={'EAction::'+k:v for k,v in zip(actions,verbs)}
    cards=[]
    for row in re.findall(r'{([^{}]+)}',array(book,'Catalog')):
        name,move,detail,reward,stronger,cue=re.findall(r'"([^"]*)"',row)
        wins,flag,paint,light,one,two,value,expert=row.rsplit('"',1)[1].replace('\n','').replace(' ','').lstrip(',').split(',')
        mark=int(flag)
        assert mark in (0,1,2,4,7)
        guard='all three Brass Isles guardians' if mark==7 else guardians[mark.bit_length()-1] if mark else ''
        cards.append(dict(name=name,move=move,detail=detail,reward=reward,stronger=stronger,
                          wins=int(wins),guardian=guard,paint=int(paint,16),light=int(light,16),
                          first=words[one],then=words[two]))
    assert len(cards)==6 and len({c['name'] for c in cards})==len(cards)
    keys=('Required','Advanced','AdvanceLevel','Window','RestTime')
    rules={name[0].lower()+name[1:]:int(re.search(r'\b'+name+r'=(\d+)(?:\.f)?\s*[,;]',book)[1]) for name in keys}
    return {'mantles':cards,'mantleRules':rules}

def rgb(src):
    linear=np.clip(np.array([float(v.strip().strip('f')) for v in src.split(',')]),0,1)
    assert len(linear)==3
    gamma=np.where(linear<.0031308,linear*12.92,1.055*linear**(1/2.4)-.055)
    return int(''.join('%02x'%round(v*255) for v in gamma),16)

def art_info():
    heroes=(SOURCE/'Hero.h').read_text(encoding='utf-8-sig')
    labels=re.findall(r'TEXT\("([A-Z]+)"\)',array(heroes,'N'))
    assert len(labels)==len(set(labels))==60
    fill=heroes[heroes.index('FLinearColor Color(int H)'):heroes.index('inline int Rank(')]
    base=[rgb(s) for s in re.findall(r'FLinearColor\(([^()]+)\)',fill)]
    assert len(base)==3
    hues={i:v for i,v in enumerate(base)}
    for identifier,raw in re.findall(r'if\(H==(\w+)\)return \{([^}]+)\}',fill):
        i=int(identifier) if identifier.isdigit() else labels.index(identifier.upper())
        hues[i]=rgb(raw)
    assert len(hues)==22
    more=[rgb(row) for row in re.findall(r'\{([^}]+)\}',array(heroes,'Dye'))]
    hues.update(enumerate(more,start=len(hues)))
    assert len(hues)==len(labels)
    suit=(SOURCE/'FieldSuit.cpp').read_text(encoding='utf-8-sig')
    gear=(SOURCE/'Attire.cpp').read_text(encoding='utf-8-sig')
    triggers=(SOURCE/'AttireRules.h').read_text(encoding='utf-8-sig')
    heads=[[float(v) for v in s.split(',')] for s in re.findall(r'\{([^}]+)\}',array(suit,'Ratios'))]
    enamel=[int(v,16) for v in array(suit,'Enamel').split(',')]
    starter=[int(v) for v in array(gear,'Starter').split(',')]
    cooldowns=[float(v.strip().strip('f')) for v in array(triggers,'Cooldowns').split(',')]
    joints='Pelvis Spine Chest Neck Head UpperL ForeL PalmL UpperR ForeR PalmR ThighL CalfL FootL ThighR CalfR FootR Cloak Chain'.split()
    mount=[joints.index(name) for name in re.findall('R::(\\w+)',array(suit,'Mounts'))]
    targets=[[float(v) for v in s.split(',')] for s in re.findall(r'\{([^}]+)\}',array(suit,'Aim'))]
    zoom=[float(v.strip().strip('f')) for v in array(suit,'Span').split(',')]
    assert len(heads)==len(labels) and len(enamel)==len(cooldowns)==20 and len(starter)==len(mount)==len(zoom)==len(targets)==14
    return dict(heroes=[name.title() for name in labels],colors=[hues[i] for i in range(len(labels))],
                heads=heads,enamel=enamel,starter=starter,gap=cooldowns,mount=mount,target=targets,zoom=zoom)

def load_mesh(name):
    file=MODELS/(name+'.tri')
    data=np.loadtxt(file,dtype=np.float64)
    assert data.ndim==2 and data.shape[1]==12 and np.isfinite(data).all(),file
    colors,index=np.unique(data[:,:3].astype(np.int32),axis=0,return_inverse=True)
    colors=colors[:,0]*65536+colors[:,1]*256+colors[:,2]
    xyz=data[:,3:].reshape(-1,3)
    # Retain the exact part pivots. A quantization step below 0.05 mm also
    # resolves the raised rank bars on the smallest finger band.
    assert np.abs(xyz).max()<127
    quantized=np.rint(xyz*256.).astype('<i2')
    vertices,remap=np.unique(quantized,axis=0,return_inverse=True)
    assert len(vertices)<65536 and len(colors)<256
    remap=remap.reshape(-1,3)
    faces=np.column_stack([remap,index.reshape(-1)]).astype('<u2')
    raw=vertices.tobytes()+faces.tobytes()
    result=[len(vertices),colors.tolist(),base64.b64encode(raw).decode('ascii')]
    return result,len(faces)

def models(meta):
    names=['suit_'+s for s in 'hips spine chest neck upper fore palm thigh calf foot digit tip stage'.split()]
    names+=['suit_pilot_%02d'%i for i in range(len(meta['heroes']))]
    names+=[('deck_' if i<12 else '')+label.lower()+'_head' for i,label in enumerate(meta['heroes'])]
    names+=['suit_gear_%03d'%i for i in range(320)]
    assert len(names)==len(set(names))==453
    parts=['%02d'%i for i in range(14)]+['crown','fin','dial']
    names+=['victor_%02d_%s'%(n,s) for n in range(1,len(meta['mantles'])) for s in parts]
    assert len(names)==len(set(names))==538
    total=0
    result=[]
    for name in names:
        mesh,count=load_mesh(name)
        if 'suit_gear_' in name or (name.startswith('victor_') and name[-2:].isdigit()):
            assert {0x1655dd,0xff355c,0xe61933,0x21ef4a,0xbd25eb}.issubset(mesh[1]),name
        if name.startswith('victor_'):
            assert 0xff355c in mesh[1] and len(mesh[1])<=64,name
        result.append(mesh)
        total+=count
    print('Read',len(result),'meshes,',total,'source triangles')
    return result

def bake(probe):
    data=catalog(probe)
    data.update(art_info())
    data.update(mantles())
    data['rig']=bones(probe)
    data['meshes']=models(data)
    page=(DIR/'ArmorerPlanner.html.in').read_text(encoding='utf8')
    for tag,file in [('STYLE','ArmorerPlanner.css'),('VIEW','ArmorerPlannerView.js'),('APP','ArmorerPlanner.js')]:
        page=page.replace('%%'+tag+'%%',(DIR/file).read_text(encoding='utf8'))
    page=page.replace('%%DATA%%',json.dumps(data,separators=(',',':')).replace('<',r'\u003c'))
    assert '%%' not in page
    return page.encode('utf8')

if __name__=='__main__':
    config=argparse.ArgumentParser(description=__doc__)
    config.add_argument('--probe',type=Path,default=DEFAULT)
    config.add_argument('--out',type=Path,default=TARGET)
    config.add_argument('--check',action='store_true')
    args=config.parse_args()
    output=bake(args.probe)
    if args.check:
        assert args.out.read_bytes()==output,'Rebuild Armorer.html with the latest models and native probe'
    else:
        args.out.parent.mkdir(parents=True,exist_ok=True)
        args.out.write_bytes(output)
    print('Armorer · 60 operators, 24 locations, 320 pieces, 9 finishes, 6 tiers, 39 joints, 5 Victory Mantles',len(output),'bytes')
