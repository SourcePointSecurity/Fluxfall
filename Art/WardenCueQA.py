"""Check all 54 Warden calls over the actual sky and arena backgrounds.

Capture the HighcourtCheck group at 1920x1080 as documented in Rounds/Production.md.
The analyzer reads the original PNGs. The challenge runs on arrays in memory.
"""
from pathlib import Path
import argparse
import hashlib
import numpy as np
from PIL import Image

GOLD=np.asarray([255,186,97],dtype='float32')
VARIANTS=('Chassis','Trace')
NAMES=[f"Highcourt{i:02}_{k}.png" for i in range(54) for k in VARIANTS]


def require(ok,msg):
    if not ok:raise ValueError(msg)


def light(rgb):
    s=rgb.astype('float32')/255.
    return np.where(s<=.04045,s/12.92,((s+.055)/1.055)**2.4)@np.array([.2126,.7152,.0722])


def inspect(rgb):
    # Logical coordinates of the shaded prompt are x=399..881, y=96..128.
    # Exclude the moving meter above that strip and the receipt below it.
    panel=rgb[150:191,600:1320,:3]
    bright=np.abs(panel-GOLD).max(axis=2)<=5
    yy,xx=np.nonzero(bright)
    require(len(xx)>900 and xx.max()-xx.min()>=215,'missing action and countdown')
    require(xx.min()>24 and xx.max()<696 and yy.min()>0 and yy.max()<33,
            'prompt clips the panel edge')
    require(abs(int(xx.min())+int(xx.max())-719)<23,'prompt not centered')
    # The bottom edge and both side margins are solid backdrop. A partial
    # height card fails here even if the sky happens to be dark behind it.
    ground=np.concatenate([panel[:,:18].reshape(-1,3),panel[:,-18:].reshape(-1,3),
                           panel[33:].reshape(-1,3)])
    fg=float(np.percentile(light(panel[bright]),5))
    bg=float(np.percentile(light(ground),99))
    contrast=(fg+.05)/(bg+.05)
    require(contrast>=5.5 and np.percentile(ground.max(axis=1),98)<=91,'unshielded boss prompt')
    return round(contrast,3),int(len(xx))


def audit(path,challenge=False):
    require(sorted(p.name for p in path.glob('*.png'))==NAMES,'expected two views per Warden')
    unique=set()
    results=[]
    rejected=0
    for name in NAMES:
        p=path/name
        require(not p.is_symlink() and p.resolve()==p,'unexpected capture path')
        sha=hashlib.sha256(p.read_bytes()).hexdigest()
        require(sha not in unique,'repeated shot '+name)
        unique.add(sha)
        with Image.open(p) as im:
            require(im.size==(1920,1080) and im.format=='PNG' and im.mode in ('RGBA','RGB'),'wrong size or format')
            pixels=np.asarray(im)
            if im.mode=='RGBA':require(pixels[:,:,3].min()==255,'transparent image')
            try:c,count=inspect(pixels)
            except ValueError as e:raise ValueError(name+' '+str(e)) from e
            results.append(dict(name=name,sha256=sha,contrast=c,ink=count))
            if not challenge:continue
            for region,value in [(np.s_[150:191,600:1320,:3],(20,30,42)),
                                 (np.s_[183:191,600:1320,:3],(231,211,169))]:
                sample=pixels.copy()
                sample[region]=value
                try:inspect(sample)
                except ValueError:rejected+=1;continue
                raise ValueError('accepted covered instruction or missing backdrop '+name)
    minimum=min(row['contrast'] for row in results)
    print('PASS',len(results),'unique 1080p Warden frames, minimum sampled contrast',minimum,
          'rejected',rejected,'missing prompts or panels')
    return results


def review(group):
    import sys
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Rounds'))
    import FarShoreFrames as native
    require(group.parent==native.VERIFY/'Visuals' and group.resolve()==group,'expected an isolated group')
    directory=group/'HighcourtCheck'
    log=directory/'Editor.log'
    require(log.resolve()==log and log.is_file(),'missing original Editor log')
    shots=native.verify_log('HighcourtCheck',directory,log,native.FULL)
    txt=log.read_text('utf8',errors='replace')
    require('Highcourt complete PASS foes=54 signatures=54 guards=54 impacts=54 counters=54' in txt
            and 'views=108' in txt and 'writes=0' in txt,'incomplete Warden exercise')
    require(all(('Tracing Screenshot "'+Path(n).stem+'" taken with size: 1920 x 1080') in txt
                and (shots/n).stat().st_mtime_ns>=native.MODULE.stat().st_mtime_ns for n in NAMES),
            'wrong images or an old editor')
    rows=audit(shots,True)
    return dict(minContrast=min(item['contrast'] for item in rows),frames=rows,negatives=2*len(rows),
                logSha256=native.sha(log),editorSha256=native.sha(native.MODULE))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory',type=Path)
    cli.add_argument('--challenge',action='store_true')
    opts=cli.parse_args()
    audit(opts.directory.resolve(),opts.challenge)
