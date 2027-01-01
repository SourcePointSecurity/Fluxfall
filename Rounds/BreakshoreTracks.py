"""Replay the twenty escort species and check their registered heel contacts.

The standalone study reads the game's pose and contact paths into a small
MSVC or C++20 harness. No UE process or game save is opened. Use --logs to
verify PetEscortCheck, PartnerViewCheck and ShoreEscortCheck after rendering.
Use --crossing to review ShoreTracksCheck and --frames for camera coverage.
"""
import argparse
from pathlib import Path
from BreakshoreCrossing import need,parse_fields,run_study

HERE=Path(__file__).resolve().parent
SOURCE=HERE.parent/'Source'/'Flux'
LEGS=(0,4,6,0,0,4,4,4,0,4,0,4,0,4,0,6,0,6,0,4,0)

def source():
    def file(name):return (SOURCE/name).read_text(encoding='utf-8-sig')
    def body(unit,start,finish):
        i=unit.index(start)
        return unit[i:unit.index(finish,i)]
    def struct(path,key):
        code=file(path)
        i=code.index('struct '+key+'\n')
        return code[i:code.index('\n};',i)+3]
    pet=file('PetEscort.cpp')
    for tag in ('ShoreRig::Drive(*R.Shore,P,','GroundPet::Pose(*R.Ground,P,'):
        need(tag+'Draw?&F.Weatherline.Heels:nullptr)' in pet,'only sample shown rigs')
    shore=file('ShoreCompanions.cpp')
    drive=body(shore,'void Drive(FRig&','FVector Port(')
    regular=file('GroundPet.cpp')
    bits={
        '// POSE TYPE':struct('EscortRig.h','FEscortPose'),
        '// OUTPUT TYPE':struct('GroundPet.h','FHeels'),
        '// SHORE CROSSING':body(file('PetEscortTrial.cpp'),'namespace ShoreFootTest','// The regular escort trial')+'}',
        '// SHORE POSE':body(drive,'    if(Heels)Heels->Id=','    for(int J=0;J<2;'),
        '// SHORE HEELS':body(drive,'        if(Heels&&Body.Bone[J].Kind','\n    }\n    Rig.Low='),
        '// GROUND POSE':body(regular,'    if(R.Id<=0||P.Id!=R.Id','    for(int32 J=0;J<GroundKinetics::Count'),
    }
    text=(HERE/'BreakshoreTracksStudy.cpp').read_text(encoding='utf-8-sig')
    for tag,value in bits.items():
        need(text.count(tag)==1 and len(value)>96,tag)
        text=text.replace(tag,value)
    return text

def report(paths,complete=False):
    visited=set()
    total=0
    peak=0
    worst=0.
    for path in paths:
        ids=[]
        done=False
        for row in path.read_text(encoding='utf-8-sig',errors='replace').splitlines():
            if 'EscortPrints sample ' in row:
                need(not done,row)
                r=parse_fields(row.split('EscortPrints sample ',1)[1])
                pet=r['species']
                need(isinstance(pet,int) and 1<=pet<=20 and pet not in visited,row)
                n=LEGS[pet]
                need(n==r['legs'] and r['other']==0 and 0<=r['error']<=8.,row)
                need(isinstance(r['marks'],int) and (0<r['marks']<=51 if n else r['marks']==0),row)
                need(1<=r['queries']<=19,row)
                total+=r['marks']
                worst=max(worst,r['error'])
                peak=max(peak,r['queries'])
                ids.append(pet)
                visited.add(pet)
            if 'PetEscort complete ' in row:
                need(not done and 'PetEscort complete PASS ' in row,row)
                result=row.split('PetEscort complete PASS ',1)[1]
                need(' slope=' in result and ' tickUs=' in result,result)
                r=parse_fields(result.split(' slope=')[0]+' tickUs='+result.split(' tickUs=')[1])
                need(r['species']==len(ids)==r['walk']==r['strikes']==r['far'] and r['saves']==0,row)
                need(tuple(ids) in (tuple(range(1,6)),tuple(range(6,11)),tuple(range(11,21))),ids)
                done=True
        need(done,f'{path} missing escort result')
    if complete:need(visited==set(range(1,21)),'all three escort logs required')
    print(f'Escort contacts PASS pets={len(visited)} walkers={sum(bool(LEGS[i]) for i in visited)} '
          f'prints={total} maxHeelError={worst:.3f} cm peakQueries={peak} saves=0')

WALKERS=(11,13,15,17,19)

def crossing(path,photos=False):
    rows=[]
    done=None
    for line in path.read_text(encoding='utf-8-sig',errors='replace').splitlines():
        if 'ShoreTracks ' not in line:continue
        text=line.split('ShoreTracks ',1)[1].strip()
        if text.startswith('-'):continue # command line
        need(not done and 'FAIL' not in text,text)
        r=parse_fields(text)
        need(r['writes']==0 and all(isinstance(v,int) for k,v in r.items() if k!='heel'),text)
        if text.startswith('sample '):
            need(len(rows)<5 and r['species']==WALKERS[len(rows)] and r['legs']==LEGS[r['species']],text)
            need(0<=r['heel']<=8. and 1<=r['rays']<=19 and 4<=r['cards']<=96,text)
            for foot,total in (('Boots',4),('Paws',9)):
                wet,dry=r['wet'+foot],r['carry'+foot]
                need(wet>=1 and dry>=2 and 1<=r['seen'+foot]<=dry,text)
                need(wet+dry==r[foot.lower()]<=total,text)
            need(r['seenBoots']+r['seenPaws']<=r['cards'],text)
            rows.append(r)
        elif text.startswith('complete PASS '):
            need(r['walkers']==r['pairs']==r['faded']==len(rows)==5,text)
            need(r['checks']>0 and r['photos'] in ((5,) if photos else (0,5)),text)
            need(max(v['cards'] for v in rows)<=r['peak']<=96,text)
            for key in ('boots','paws'):need(r[key]==sum(v[key] for v in rows),text)
            done=r
        else:raise ValueError(text)
    need(done,f'{path} missing close-up result')
    hits=[sum(r['carry'+k] for r in rows) for k in ('Boots','Paws')]
    print('ShoreTracks editor PASS checks={checks} pairs={pairs} boots={boots} paws={paws} '
          'carried={}/{} peak={peak} photos={photos} writes=0'.format(*hits,**done))
    return rows

def study():
    path=HERE.parent/'Saved'/'Release14'/'BreakshoreTracks'/'projections.txt'
    run_study(SOURCE,source(),'BreakshoreTracks','tracks',[str(HERE.parent/'Content'/'Models'),str(path)])
    return path

def pictures(folder,projection):
    """Compare projected dark cores with neighbouring sand in original captures."""
    from PIL import Image
    import numpy as np
    profiles={i:[] for i in WALKERS}
    for line in projection.read_text().splitlines():
        parts=line.split()
        pet,owner=map(int,parts[:2])
        need(len(parts)==9 and owner in (0,pet) and pet in profiles,line)
        values=np.asarray(parts[2:],dtype=float)
        need(np.all(np.isfinite(values)) and .04<=values[0]<=.70,line)
        profiles[pet].append((int(owner!=0),values[1:].reshape(3,2)))
    size=None
    signatures=set()
    from hashlib import sha256
    for pet,marks in profiles.items():
        frame=folder/f'ShoreTracks{pet:02d}.png'
        with Image.open(frame) as raw:
            need(raw.format=='PNG',frame)
            if size is None:size=raw.size
            w,h=size
            need(w>=640 and h>=360 and abs(w*9-h*16)<=16 and raw.size==size,frame)
            rgb=np.asarray(raw.convert('RGB'))
        signature=sha256(rgb.tobytes()).digest()
        need(signature not in signatures,f'duplicate image {frame}')
        signatures.add(signature)
        ink=[[],[]]
        for who,axes in marks:
            center,u,v=axes*w+np.array([w*.5,h*.5])
            basis=np.stack([u-center,v-center])
            extent=np.ceil(1.95*np.abs(basis).sum(axis=0)).astype(int)
            lo=np.floor(center-extent).astype(int)
            hi=np.ceil(center+extent).astype(int)
            need((lo>=0).all() and (hi<=[w,h]).all() and abs(np.linalg.det(basis))>1.,frame)
            yy,xx=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]
            rel=np.stack([xx+.5,yy+.5],axis=-1)-center
            radius=np.abs(rel@np.linalg.inv(basis)).max(axis=-1)
            y=rgb[yy,xx] @ np.array([.2126,.7152,.0722])
            inside=y[radius<=.91]
            outside=y[(radius>=1.24)&(radius<=1.83)]
            need(min(len(inside),len(outside))>=8,frame)
            ink[who].append(float(np.percentile(outside,45)-np.percentile(inside,20)))
        need(len(ink[0])==2 and 2<=len(ink[1])<=4,frame)
        print('ShoreTracks image',pet,'boot/paw local luma drop',
              ' '.join('/'.join(f'{v:.1f}' for v in values) for values in ink))
        need(min(max(values) for values in ink)>=8.,f'inspect sole contrast in {frame}')
    print(f'ShoreTracks captures PASS count={len(signatures)} resolution={size[0]}x{size[1]}')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--logs',type=Path,nargs='+',help='one or more original editor logs')
    parser.add_argument('--all',action='store_true',help='require editor traces for all 20 species')
    parser.add_argument('--crossing',type=Path,help='ShoreTracksCheck editor log')
    parser.add_argument('--frames',type=Path,help='ShoreTracksCheck/Saved/Screenshots, requires --crossing')
    options=parser.parse_args()
    if options.logs:report(options.logs,options.all)
    elif options.all:parser.error('--all requires --logs')
    if options.frames and not options.crossing:parser.error('--frames requires --crossing')
    if options.crossing:crossing(options.crossing,bool(options.frames))
    if options.frames:pictures(options.frames,study())
    if not(options.logs or options.crossing):study()
