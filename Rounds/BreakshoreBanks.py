"""Check the coastal plants, bank impulses and editor replay evidence.

With no arguments this runs the small CPU study in Saved/Release14. The
procedural builder and update loop come from the game. Engine components,
rendering, collision and material lighting require the editor tests instead.
"""
from pathlib import Path
import argparse
from collections import Counter
from statistics import mean,median
import re

from BreakshoreCrossing import need, parse_fields, run_study

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
SOURCE=ROOT/'Source/Flux'

def build_study():
    code=(SOURCE/'BreakshoreBanks.cpp').read_text(encoding='utf8')
    start=code.index('namespace Breakshore::Banks')
    mesh=code[start:code.index('TSharedPtr<FGarden> Plant',start)]
    start=code.index('void Splash(FGarden*')
    mesh+=code[start:code.index('#if !UE_BUILD_SHIPPING\nbool Inspect',start)]+'}\n'
    need('void Row(' in mesh and 'void Wind(' in mesh and 'void Push(' in mesh,'shipping builder and impulse')
    yard=(SOURCE/'BreakshoreYard.inl').read_text(encoding='utf8')
    start=yard.index("Water&&C!='R'")
    test=yard[start:yard.index('){',start)]
    need('Row==4' in test and 'Delta' in test and 'Lot%5' in test,'shipping bank selection')
    offshore='}else if(Water==Breakshore::Offshore){'
    start=yard.index(offshore,yard.index('void BreakshoreBank('))+len(offshore)
    drums=yard[start:yard.index('}else{',start)]
    need('Steel|Round' in drums and 'Stripe' in drums and 'Shape' in drums,'shipping deck and striped drums')
    study=(HERE/'BreakshoreBanksStudy.cpp').read_text(encoding='utf8')
    need(all(study.count(tag)==1 for tag in ('// FLORA SOURCE','/* BANK TEST */','/* OFFSHORE DRUMS */')),'study anchors')
    return study.replace('// FLORA SOURCE',mesh).replace('/* BANK TEST */',test).replace('/* OFFSHORE DRUMS */',drums)

def study():
    run_study(SOURCE,build_study(),'BreakshoreBanks','banks',[])

def expected():
    cards=(SOURCE/'BreakshorePlans.h').read_text(encoding='utf8')
    layouts=re.findall(r'^\s*\{"([^"]+)",\{([^\}]+)\}\}',cards,re.M)
    need(len(layouts)==100,'district list')
    counts={}
    for i,(_,body) in enumerate(layouts):
        code=i%10
        if code not in (0,4,8):
            continue
        n=0
        for row,line in enumerate(re.findall('"(.*?)"',body)):
            for col,c in enumerate(line):
                if c in '>|-' and (code==4 or row==4 or col==8 or code==8 and (col==7 or row in (3,5)) or (9*row+col)%5==0):
                    n+=1
        counts[350+i]=n
    need(len(counts)==30 and sum(counts.values())==662,'actual channel inventory')
    return counts

def report(path,classic=False):
    rows=[]
    seen=Counter()
    inventory=expected()
    complete=False
    expected_rows=3 if classic else 30
    for line in path.read_text(encoding='utf8',errors='replace').splitlines():
        # The command line contains "-FluxBanksTrial" before the parameters.
        marker=re.search(r'\bBanksTrial (.*)$',line)
        if not marker:
            continue
        text=marker.group(1).strip()
        need('FAIL' not in text and not complete,text)
        r=parse_fields(text.replace('district=','site='))
        need(r['writes']==0,text)
        if text.startswith('sample '):
            need(len(rows)<expected_rows,text)
            group,habit=divmod(len(rows),3)
            key=350+group*10+habit*4
            need(r['site']==key and r['seats']==inventory[key] and r['habitat']==habit+1,text)
            need(r['sparse'] in (0,1),text)
            n=(6,3,5)[habit]
            if r['sparse']:n=(n+1)//2
            want=0 if classic else n*inventory[key]*2
            need(r['patches']==want and r['vertices']==want*69<=17700,text)
            need(r['faces']==(118 if habit==1 else 122)*want,text)
            if classic:
                need(all(r[k]==0 for k in ('height','gap','spray','stride','uploads','updates','us')),text)
            else:
                need(12.<=r['height']<=42. and 20.<=r['gap']<110.,text)
                need(3.<r['spray']<=14. and 9.<r['stride']<=15.,text)
                need(4<=r['uploads']<=22 and 0<r['updates']<=r['vertices']*r['uploads'],text)
                need(r['us']>=0.,text)
            rows.append(r)
            seen[habit+1]+=1
        elif text.startswith('complete PASS '):
            need(len(rows)==expected_rows and len(seen)==3,text)
            need(r['classic']==int(classic) and r['coasts']==expected_rows and r['habitats']==3,text)
            for k in ('contacts','recovered','meshes','steps','quiet','far'):
                need(r[k]==(0 if classic else expected_rows),text)
            need(r['retired']==(0 if classic else 29),text)
            need(r['photos']==9 and r['tests']>=len(rows)*10 and 0<r['elapsed']<120.,text)
            need(r['channels']==sum(v['seats'] for v in rows),text)
            need(r['peak']==max(v['vertices'] for v in rows),text)
            complete=True
        else:
            raise ValueError(('unknown BanksTrial record',text))
    need(complete,'missing BanksTrial completion')
    if not classic:
        samples=[v['us'] for v in rows]
        print(f"Recorded updates across {len(samples)} maps, median of map means {median(samples):.2f} us, "
              f"largest map mean {max(samples):.2f} us. These CPU samples end at mesh submission.")
        print(f"Peak {max(v['vertices'] for v in rows):,} vertices, maximum height {max(v['height'] for v in rows):.2f} cm, "
              f"minimum measured bank clearance {min(v['gap'] for v in rows):.2f} cm.")
    print(f"Banks trace PASS classic={int(classic)} maps={len(rows)} channels={sum(v['seats'] for v in rows)} "
          f"roots={sum(v['patches'] for v in rows)} writes=0")
    return rows

def pictures(directory,baseline):
    """Compare original captures in memory, with fixed screen-space masks.

    Image deltas do not measure FPS or isolate every pixel of the animation.
    Geometry and motion are checked in the editor stream. This pass checks
    that changes reach the intended view and leave the enemy readable.
    """
    import numpy as np
    from PIL import Image
    def load(folder,key):
        with Image.open(folder/key) as f:
            need(f.format=='PNG' and f.mode in ('RGB','RGBA') and f.width*9==f.height*16 and f.width>=1280,key)
            return np.asarray(f,dtype=np.int16)[:,:,:3]
    need(directory.resolve()!=baseline.resolve(),'two independent capture folders required')
    changes=[]
    still=[]
    shifts=[]
    for kind in range(1,4):
        resting=None
        for cue in ('Close','Bend','Combat'):
            key=f'Banks{kind}{cue}.png'
            a,b=load(directory,key),load(baseline,key)
            need(a.shape==b.shape,key)
            h,w=a.shape[:2]
            # A 32-level channel delta rejects most subpixel shading noise.
            changed=np.max(np.abs(a-b),axis=2)>=32
            def rate(x,y,u,v):
                return float(changed[round(y*h):round(v*h),round(x*w):round(u*w)].mean())
            panel=rate(.025,.04,.225,.15)
            need(panel<.03,f'{key} mismatched district or overlay {panel:.3f}')
            if cue=='Combat':
                # Aiming a little to the right keeps the sight off its eye.
                # Protect the eye, chest and left shoulder in this fixture.
                body=rate(.47,.409,.502,.544)
                need(body<.03,f'{key} check enemy silhouette {body:.3f}')
                still.append(1.-body)
                print(f'{key} standing silhouette retained={1.-body:.2%}')
            else:
                portion=rate(.345,.329,.59,.709)
                need(.002<portion<.65,f'{key} check bank visibility {portion:.3f}')
                changes.append(portion)
                print(f'{key} close-up region changed={portion:.2%}')
                # The ripple arrives from the left of the fixed camera.
                # Read only changed green or gold tips in the upper part
                # of the plant. The wet rim and unchanged reticle sit out.
                area=np.s_[round(h*.387):round(h*.535),round(w*.378):round(w*.524)]
                red,green,blue=a[area].transpose(2,0,1)
                if kind==2:
                    tips=(red-blue>22)&(green-blue>20)&(red>=70)&(green>62)
                else:
                    tips=(green-red>8)&(green-blue>14)&(green>50)
                xs=np.nonzero(changed[area]&tips)[1]
                need(len(xs)>w*h*.0001,f'{key} upper leaves absent, {len(xs)} samples')
                centre=float(xs.mean())/w
                if cue=='Close':
                    resting=centre
                else:
                    need(resting is not None and .0019<centre-resting<.05,
                         f'{key} check forward tilt from {resting} to {centre}')
                    shifts.append((centre-resting)*1920.)
                    print(f'{key} upper leaf shift={shifts[-1]:.2f} px at 1920 width')
    need(len(still)==3 and len(changes)==6 and len(shifts)==3,'expected all three habitats')
    print(f'Banks pictures PASS pairs=9 meanCloseChange={mean(changes):.2%} minimumBodyRetained={min(still):.2%} '
          f'minimumLeafShift1920={min(shifts):.2f}px')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--log',type=Path,help='BanksCheck.log')
    cli.add_argument('--classic',type=Path,help='ClassicBanksCheck.log')
    cli.add_argument('--frames',type=Path,help='BanksCheck/Saved/Screenshots')
    cli.add_argument('--baseline',type=Path,help='ClassicBanksCheck/Saved/Screenshots')
    args=cli.parse_args()
    if bool(args.frames)!=bool(args.baseline):
        cli.error('--frames and --baseline are paired')
    if args.log:report(args.log)
    if args.classic:report(args.classic,True)
    if args.frames:pictures(args.frames,args.baseline)
    if not any(vars(args).values()):study()
