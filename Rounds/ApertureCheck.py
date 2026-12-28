"""Compare matching Aperture pictures and timings without a game launch."""
import argparse
import json
import re
from pathlib import Path
import numpy as np
from PIL import Image

NAMES = 'Snow Relay Nimbus Core Plant Wall Copper Skyline Night Overlook'.split()
# Compare the same anti-aliasing in 20/30 for an isolated fog measurement.
SETS = ['00','11','20','30','33']
PACES = ['00','11','20','30','33']

def read(file):
    b = file.read_bytes()
    return b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig', errors='replace')

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def collect(file, code, pacing):
    s = read(file)
    require(s.count('FluxLight complete PASS mask=7 shots=10') == 1, file)
    require(not re.search('complete FAIL|Fatal error|Ensure condition failed|Failed to compile Material',s),file)
    require('-FluxAperture' in s and '-RenderOffscreen' in s and '-FluxTrial' in s, 'trial flags missing')
    records = re.findall(r'FluxLight count mask=7 shot=(\w+) (.+)', s)
    views = re.findall(r'FluxLight shot Aperture'+code+r'(\w+) save=\d+ (.+)',s)
    require([k for k,_ in records]==[k for k,_ in views]==NAMES, file)
    optics = re.findall(r'Aperture trial (\w+) grade=(\d+) aa=(\d+) fog=([\d-]+) close=([\d-]+)',s)
    require([v[0] for v in optics]==NAMES,file)
    for name,grade,aa,fog,contact in optics:
        require(grade == code[0] and aa == {'0':'2','1':'1','2':'2','3':'4'}[code[1]],
                (file,name,grade,aa))
        require((grade!='3' or int(fog)>0) and (grade<'2' or int(contact)>0), (name,fog,contact))
    timing = {}
    if pacing:
        for k,v in re.findall(r'FluxLight wallMs mask=7 shot=(\w+) (.+)',s):
            data = dict(re.findall(r'(\w+)=([.\d]+)',v))
            require(int(data['samples'])>=160,(k,v))
            timing[k] = {'WallMs':data}
        require(list(timing)==NAMES,file)
        for k,c,v in re.findall(r'FluxTiming trial=Light mode=7 shot=(\w+) counter=(\w+) (.+)',s):
            data = dict(re.findall(r'(\w+)=([.\d]+)',v))
            require(int(data['samples'])>=160,(k,v))
            timing[k][c] = data
        for k,info in timing.items():
            require(len(info)==6,(k,list(info)))
    return [records,views],timing

def details(file):
    with Image.open(file) as im:
        a = np.asarray(im.convert('RGB'),dtype=np.float32)
    h,w = a.shape[:2]
    require(h>=540 and w>=960,file)
    # Avoid text along the outside, keep edge contrast around the reticle.
    m = a[h//4:3*h//4,w//4:3*w//4]
    l = m[:,:,0]*.2126+m[:,:,1]*.7152+m[:,:,2]*.0722
    def stat(x):
        return float(np.round(x,4))
    d = dict(mean=stat(l.mean()),std=stat(l.std()),highlight=stat((l>250).mean()),
             shadow=stat((l<4).mean()),edge=stat(np.abs(np.diff(l,axis=0)).mean()),
             p05=stat(np.percentile(l,5)),p95=stat(np.percentile(l,95)))
    require(d['std']>5 and d['highlight']<.5 and d['shadow']<.5, (file,d))
    return d,l,(w,h)

def run(folder, pace=False):
    reference = None
    report = {'pictures':{},'timings':{},'review':[]}
    for code in SETS:
        values,_ = collect(folder/(code+'.log'),code,False)
        if reference is None:
            reference = values
        require(values==reference,code+' camera, actor count, material or layout changed')
        if pace and code in PACES:
            more,timings = collect(folder/(code+'-profile.log'),code,True)
            require(more==reference,code+' timing scene differs')
            report['timings'][code] = timings
            for signal in ['WallMs','GpuMs','DrawCalls']:
                ok = [float(t[signal]['p50']) for t in timings.values() if not int(t[signal].get('unavailable',0))]
                print(code,signal,'median of scene medians',round(float(np.median(ok)),3) if ok else 'unreported',
                      'valid scenes',len(ok))
    seen = None
    for view in NAMES:
        item = report['pictures'][view] = {}
        frames = {}
        for code in SETS:
            item[code],frames[code],size = details(folder/'Saved'/'Screenshots'/('Aperture'+code+view+'.png'))
            if seen is None:
                seen = size
            require(size==seen,(size,seen))
            item[code]['mad']=round(float(np.mean(np.abs(frames[code]-frames['00']))),3)
            base,other = item['00'],item[code]
            if (other['std']<.72*base['std'] or other['highlight']>base['highlight']+.03 or
                other['shadow']>base['shadow']+.035 or abs(other['mean']-base['mean'])>22):
                report['review'].append((view,code))
        delta = round(float(np.abs(frames['30']-frames['20']).mean()),3)
        item['fog_delta'] = delta
        print(view,'mean luma',*(item[v]['mean'] for v in SETS),'fog change',delta)
    report['size'] = seen
    print('For closer visual review',report['review'])
    require(any(v['fog_delta']>.20 for v in report['pictures'].values()),'No measurable lighting change')
    (folder/'Aperture.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    print('PASS 50 matched views at',seen,'plus',len(report['timings'])*10,'timing windows')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('--paced',action='store_true')
    a=parser.parse_args()
    run(a.folder,a.paced)
