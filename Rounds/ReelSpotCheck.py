"""Read-only reel QA. Validate metadata, contact markers, sampled frame clarity.
Decodes at most one in eight frames, including the exact RB/V pause image.
Reports source data only, never stages or rewrites a recording. --extra checks
a partial set of skill tapes during an ongoing recording.
"""
from pathlib import Path
import argparse,collections,json,math,re,struct
import cv2
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
DEFAULT=ROOT/'Content/Reels'
import StageReels
GROUPS=StageReels.LAYOUT
CUES={'path','skill','foe','echo','form','power','warden'}
cv2.setNumThreads(2)

def resolve():
    source=(ROOT/'Source/Flux/VocationArts.inl').read_text(encoding='utf-8')
    parts=re.split(r'\bPower\("',source)[1:]
    assert len(parts)==288
    # Only the original paths are delivered as recordings. The remaining
    # rehearsals are live in the game and the local WebAssembly viewer.
    parts=parts[:GROUPS['path']]
    events=[]
    for p in parts:
        title=p.split('"',1)[0]
        head=re.search(r'F::(\w+),T::\w+,\d+,[\d.f]+,[\d.f]+,([\d.]+)f,',p)
        rows=re.findall(r'E\(B::(\w+),S::(\w+),A::(\w+),',p)
        assert head and len(rows)==7,title
        events.append((title,head[1],float(head[2]),rows[1:]))
    return events

def measure(frame,last):
    h,w=frame.shape[:2]
    # Central 60% contains targets and the contact plate.
    roi=frame[h//5:4*h//5,w//5:4*w//5]
    gray=cv2.cvtColor(roi,cv2.COLOR_BGR2GRAY)
    small=cv2.resize(gray,(64,36),interpolation=cv2.INTER_AREA)
    detail=(np.abs(cv2.Laplacian(gray,cv2.CV_16S))>42).mean()
    clipped=(gray>247).mean()
    uniform=np.bincount(((roi[...,2]//32).astype(np.int32)*64+(roi[...,1]//32)*8+roi[...,0]//32).ravel(),
                         minlength=512).max()/gray.size
    return dict(Y=float(gray.mean()),detail=float(detail),white=float(clipped),
                flat=float(uniform),motion=0 if last is None else float(cv2.absdiff(last,small).mean())),small

def inspect(path,events):
    stem=path.stem
    group,number=re.fullmatch(r'([a-z]+)([0-9]+)',stem).groups()
    n=int(number)
    assert group in GROUPS and 0<=n<GROUPS[group] and stem in StageReels.expected(group),stem
    data=path.read_bytes()
    assert 150<len(data)<=24*1024*1024,stem
    tag,w,h,rate,total=struct.unpack_from('<5I',data)
    assert tag in (0x314c5246,0x324c5246) and 2<=total<=140 and w*9==h*16 and 6<=rate<=30,stem
    lengths=struct.unpack_from(f'<{total}I',data,20)
    assert min(lengths)>=128 and max(lengths)<=524288,stem
    offset=20+total*4
    marked=tag==0x324c5246
    assert marked==(group in CUES) and offset+sum(lengths)+(4 if marked else 0)==len(data),stem
    cue=struct.unpack_from('<i',data,len(data)-4)[0] if marked else -1
    info={'group':group,'size':[w,h],'rate':rate,'total':total,'cue':cue}
    if group in ('foe','warden'):
        assert 0<=cue<total-1,stem
        info['at']='Hostile attack' if group=='foe' else 'Warden attack'
        start=cue+1
    elif group in ('power','form','echo'):
        assert 0<=cue<total-1,stem
        start=cue+1
        info['at']={'power':'Class signature','form':'Alternate cast','echo':'Second press'}[group]
        if group=='power':
            src=(ROOT/'Source/Flux/SignatureMoments.h').read_text(encoding='utf-8-sig')
            chosen=re.findall(r'[{]FluxClasses::\w+,(\d+),',src)
            assert len(chosen)==96 and n<GROUPS['power'] and int(chosen[n])==start and rate==18 and total==84,stem
    elif marked:
        assert 0<=cue<total-1,stem
        index=n if group=='path' else 3*(n//18)+n%3
        row=0 if group=='path' else n%18//3
        name,form,span,actions=events[index]
        when,site,act=actions[row]
        assert act!='None' and when in ('Open','Impact','Half','End'),stem
        info.update(name=name,form=form,at=when,action=act,site=site,span=span)
        beat=dict(Open=0,Impact=None,Half=span*.5,End=span)[when]
        if beat is not None:
            # Skill takes splice out the middle of long charges.
            stamp=1.74 if group=='skill' and beat>1.78 else beat+.16
            info['error']=cue-math.ceil(rate*stamp)
        start=cue+1
    else:
        start=6 if group=='power' else total//3
    # A stable start at the actual highlight gives the same result as the UI.
    # For shorter takes keep the cue, omit a terminal sample instead.
    frames=sorted(sorted(range(start%8,total,8),key=lambda i:abs(start-i))[:total//8])
    assert start in frames,(stem,start,frames)
    samples=[]
    previous=None
    for i,size in enumerate(lengths):
        assert data[offset:offset+2]==b'\xff\xd8' and data[offset+size-2:offset+size]==b'\xff\xd9',stem
        if i in frames:
            f=cv2.imdecode(np.frombuffer(data,dtype='u1',count=size,offset=offset),cv2.IMREAD_COLOR)
            assert f is not None and f.shape[:2]==(h,w),stem
            metrics,previous=measure(f,previous)
            samples.append({'index':i,**{k:round(v,5) for k,v in metrics.items()}})
        offset+=size
    info['samples']=samples
    return info

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--folder',type=Path,default=DEFAULT)
    ap.add_argument('--extra',action='store_true')
    ap.add_argument('--partial',action='store_true')
    ap.add_argument('--keys',nargs='+')
    ap.add_argument('--groups',nargs='+',choices=list(GROUPS))
    ap.add_argument('--out',type=Path)
    args=ap.parse_args()
    events=resolve()
    groups=args.groups or (list(GROUPS) if args.extra else [k for k in GROUPS if k not in ('skill','foe')])
    paths=sorted(p for p in args.folder.glob('*.ffr') if (p.stem in args.keys if args.keys else re.sub(r'\d+$','',p.stem) in groups))
    assert paths
    rows={p.stem:inspect(p,events) for p in paths}
    counts=collections.Counter(r['group'] for r in rows.values())
    if args.keys:assert set(rows)==set(args.keys)
    elif not args.partial:assert counts=={k:GROUPS[k] for k in groups},counts
    if args.out:
        assert args.out.resolve().is_relative_to(ROOT/'Saved')
        args.out.write_text(json.dumps(rows,indent=1),encoding='utf-8')
    sampled=[(k,s) for k,r in rows.items() for s in r['samples']]
    total=sum(r['total'] for r in rows.values())
    print(f'Sampled {len(sampled):,}/{total:,} frames in {len(rows)} reels',dict(counts))
    for metric,descending in [('detail',False),('Y',True),('white',True),('flat',True),('motion',True)]:
        order=sorted(sampled,key=lambda row:row[1][metric],reverse=descending)[:5]
        print(metric,' '.join(f'{k}@{s["index"]}={s[metric]:.3f}' for k,s in order))
    print('Marker events',dict(collections.Counter(r.get('at','Unmarked') for r in rows.values())))
    suspect=[(key,row['error']) for key,row in rows.items() if abs(row.get('error',0))>2]
    if suspect:print('Timing needs review',suspect[:24])
    else:print('PASS fixed contact windows')
    static=[key for key,row in rows.items() if max(s['motion'] for s in row['samples'])<2.2]
    if static:print('Little movement',static[:24])
if __name__=='__main__':main()

